// PixelPetie on M5Stack CoreS3 — the pet's home.
//  - Scene (indoor / outdoor) at 80x45 logical px, 4x -> 320x180, lit by the
//    local time of day (dawn / day / dusk / night) and the weather of the day.
//  - Tap the pet to pet it. Buttons: 喂食 / 专注 / 形象 / 场景 (hold 场景 = cycle lighting).
//  - USB serial bridge: a desktop helper can forward keyboard activity so the pet
//    reacts to your real typing, BongoCat style (protocol in docs/ARCHITECTURE.md).
#include <M5Unified.h>
#include <Preferences.h>

#include "m5_canvas_adapter.h"
#include "pixelpetie/pixelpetie.h"

using namespace pixelpetie;

namespace {

// ---- configuration ----------------------------------------------------------
constexpr int kTzOffsetHours = 8;                // local time zone (UTC+8)
constexpr uint32_t kFallbackEpoch = 1765238400;  // 2025-12-09, used if the RTC was never set
constexpr uint32_t kSaveEveryMs = 120000;        // NVS wear: don't save more often

// ---- layout -----------------------------------------------------------------
constexpr int kW = 320, kH = 240;
constexpr int kScale = 4;  // scene + pet share one pixel grid
constexpr int kSceneW = scenes::kWidth * kScale;   // 320
constexpr int kSceneH = scenes::kHeight * kScale;  // 180
constexpr int kBtnY = kSceneH + 6, kBtnH = 48, kBtnW = 74, kBtnGap = 4;
constexpr uint16_t kTransparent = 0xF81F;  // colour key for the front layer
constexpr uint16_t kBarBg = 0xEF5D;
constexpr uint16_t kInk = 0x2104;
constexpr uint16_t kPanel = 0xFFDF;
constexpr uint16_t kBtnBg = 0xDEFB;

M5Canvas canvas(&M5.Display);  // full frame, pushed once per loop
M5Canvas bgLayer(&canvas);     // cached: sky + back props
M5Canvas fgLayer(&canvas);     // cached: front props (colour-keyed)
PetEngine engine;
Preferences prefs;

SceneView cachedView{};
bool cacheValid = false;
int lightingOverride = -1;  // -1 = follow the clock
int weatherOverride = -1;   // -1 = weather of the day

uint32_t lastSaveMs = 0;
uint32_t epochAtBoot = 0;
String toastText;
uint32_t toastUntil = 0;

const char* const kButtonLabels[] = {"喂食", "专注", "形象", "场景"};
constexpr int kButtonCount = 4;
int buttonX(int i) { return kBtnGap + i * (kBtnW + kBtnGap); }

// ---- time -------------------------------------------------------------------
uint32_t daysFromCivil(int y, unsigned m, unsigned d) {
  y -= m <= 2;
  const int era = (y >= 0 ? y : y - 399) / 400;
  const unsigned yoe = static_cast<unsigned>(y - era * 400);
  const unsigned doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
  const unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
  return static_cast<uint32_t>(era * 146097 + static_cast<int>(doe) - 719468);
}

uint32_t readRtcEpoch() {
  if (!M5.Rtc.isEnabled()) return 0;
  const auto dt = M5.Rtc.getDateTime();
  if (dt.date.year < 2025) return 0;  // never set
  return daysFromCivil(dt.date.year, dt.date.month, dt.date.date) * 86400u +
         dt.time.hours * 3600u + dt.time.minutes * 60u + dt.time.seconds;
}

Now now() {
  const uint32_t ms = millis();
  return Now{epochAtBoot + ms / 1000u, ms};
}

uint32_t localSeconds(uint32_t utc) { return utc + kTzOffsetHours * 3600; }

SceneView currentView(const Now& n) {
  SceneView v;
  const uint8_t home = engine.state().homeScene;
  v.scene = home < static_cast<uint8_t>(scenes::SceneId::Count) ? static_cast<scenes::SceneId>(home)
                                                               : scenes::SceneId::Indoor;
  const int hour = static_cast<int>((localSeconds(n.sec) / 3600u) % 24u);
  v.lighting = lightingOverride >= 0 ? static_cast<scenes::LightingId>(lightingOverride)
                                     : lightingForHour(hour);
  v.weather = weatherOverride >= 0 ? static_cast<Weather>(weatherOverride)
                                   : weatherForDay(localSeconds(n.sec) / 86400u);
  return v;
}

// ---- persistence ------------------------------------------------------------
bool loadPet(PetState& out) {
  const String text = prefs.getString("save", "");
  return text.length() > 0 && decodeSave(text.c_str(), out);
}

void savePet() {
  char buf[kSaveBufferSize];
  if (encodeSave(engine.state(), buf, sizeof(buf)) > 0) {
    prefs.putString("save", buf);
    engine.markSaved();
  }
}

// ---- rendering --------------------------------------------------------------
void rebuildSceneCache(const SceneView& v) {
  M5CanvasAdapter bg(bgLayer);
  drawSceneLayer(bg, v, scenes::Layer::Back, 0, 0, kScale);
  fgLayer.fillScreen(kTransparent);
  M5CanvasAdapter fg(fgLayer);
  drawSceneLayer(fg, v, scenes::Layer::Front, 0, 0, kScale);
  cachedView = v;
  cacheValid = true;
}

void toast(const String& t) {
  toastText = t;
  toastUntil = millis() + 2500;
}

void drawBar(int x, int y, int w, int h, float frac, uint16_t fill) {
  canvas.fillRoundRect(x, y, w, h, h / 2, kBarBg);
  const int fw = static_cast<int>(w * (frac < 0 ? 0 : frac > 1 ? 1 : frac));
  if (fw > 0) canvas.fillRoundRect(x, y, fw, h, h / 2, fill);
}

void drawHud(const Now& n, const SceneView& v) {
  const PetState& s = engine.state();
  // left panel: name + level + XP
  canvas.fillRoundRect(4, 4, 124, 32, 8, kPanel);
  canvas.setTextColor(kInk);
  canvas.setTextDatum(top_left);
  canvas.drawString(String(s.name) + " Lv." + s.level, 10, 7);
  drawBar(10, 26, 112, 5, float(s.xp) / float(xpToNextLevel(s.level)), 0x7D88);
  // right panel: age / weight / satiety, plus current lighting
  canvas.fillRoundRect(kW - 128, 4, 124, 32, 8, kPanel);
  canvas.setTextDatum(top_right);
  canvas.drawString(String(ageDays(s, n.sec)) + "天 " + String(s.weightGrams / 1000.0f, 1) + "kg " +
                        scenes::kLightings[static_cast<int>(v.lighting)].nameZh,
                    kW - 10, 7);
  drawBar(kW - 122, 26, 112, 5, s.satiety / 100.0f, 0xF534);

  // status line: toast or focus countdown
  String status;
  if (millis() < toastUntil) {
    status = toastText;
  } else if (engine.focus().running()) {
    const uint32_t left = engine.focus().remainingSeconds(n.sec);
    char buf[24];
    snprintf(buf, sizeof(buf), "专注中 %02u:%02u", unsigned(left / 60), unsigned(left % 60));
    status = buf;
  }
  if (status.length()) {
    const int w = canvas.textWidth(status.c_str()) + 20;
    canvas.fillRoundRect((kW - w) / 2, kSceneH - 30, w, 24, 10, kPanel);
    canvas.setTextDatum(middle_center);
    canvas.drawString(status, kW / 2, kSceneH - 18);
  }
}

void render() {
  const Now n = now();
  const SceneView v = currentView(n);
  if (!cacheValid || v.scene != cachedView.scene || v.lighting != cachedView.lighting ||
      v.weather != cachedView.weather)
    rebuildSceneCache(v);

  canvas.fillScreen(TFT_WHITE);
  bgLayer.pushSprite(0, 0);
  M5CanvasAdapter adapter(canvas);
  drawSceneEffects(adapter, v, n.ms, 0, 0, kScale);
  const PetState& s = engine.state();
  drawPetInScene(adapter, v, engine.frame(n), s.skin, s.accessory, 0, 0, kScale);
  fgLayer.pushSprite(0, 0, kTransparent);
  drawHud(n, v);

  canvas.setTextDatum(middle_center);
  canvas.setTextColor(kInk);
  for (int i = 0; i < kButtonCount; ++i) {
    canvas.fillRoundRect(buttonX(i), kBtnY, kBtnW, kBtnH, 14, kBtnBg);
    canvas.drawString(kButtonLabels[i], buttonX(i) + kBtnW / 2, kBtnY + kBtnH / 2);
  }
  canvas.pushSprite(0, 0);
}

// ---- actions ----------------------------------------------------------------
void cycleLighting() {
  // auto -> dawn -> day -> dusk -> night -> auto
  lightingOverride = lightingOverride + 1 >= static_cast<int>(scenes::LightingId::Count)
                         ? -1
                         : lightingOverride + 1;
  toast(lightingOverride < 0 ? String("光照: 跟随时间")
                             : String("光照: ") + scenes::kLightings[lightingOverride].nameZh);
}

void onButton(int index, bool hold) {
  const Now n = now();
  switch (index) {
    case 0:
      switch (engine.feed(n)) {
        case FeedResult::Ok: toast("好吃!"); break;
        case FeedResult::Full: toast("吃饱啦"); break;
        case FeedResult::Cooldown: toast("等会儿再吃"); break;
      }
      break;
    case 1:
      if (engine.focus().running()) {
        engine.cancelFocus();
        toast("专注已取消");
      } else {
        engine.startFocus(n, 25);
        toast("开始专注 25 分钟");
      }
      break;
    case 2: {
      const int count = static_cast<int>(sprites::SkinId::Count);
      const int cur = static_cast<int>(engine.state().skin);
      for (int i = 1; i <= count; ++i)
        if (engine.equipSkin(static_cast<sprites::SkinId>((cur + i) % count))) break;
      toast(sprites::kSkins[static_cast<int>(engine.state().skin)].nameZh);
      break;
    }
    case 3:
      if (hold) {
        cycleLighting();
      } else {
        const uint8_t next = (engine.state().homeScene + 1) % static_cast<uint8_t>(scenes::SceneId::Count);
        engine.setHomeScene(next);
        toast(scenes::kScenes[next].nameZh);
      }
      break;
  }
}

void handleTouch() {
  const auto t = M5.Touch.getDetail();
  if (t.y >= kSceneH) {
    if (!t.wasClicked() && !t.wasHold()) return;
    for (int i = 0; i < kButtonCount; ++i)
      if (t.x >= buttonX(i) && t.x < buttonX(i) + kBtnW) onButton(i, t.wasHold());
    return;
  }
  if (!t.wasPressed()) return;
  const Now n = now();
  const Rect pet = petRectInScene(currentView(n), 0, 0, kScale);
  if (t.x >= pet.x && t.x < pet.x + pet.w && t.y >= pet.y && t.y < pet.y + pet.h) {
    const InputSide side = t.x < pet.x + pet.w / 2 ? InputSide::Left : InputSide::Right;
    engine.onInput({InputKind::Touch, side}, n);
  }
}

// Serial bridge, one command per line:
//   K            key press            M          mouse click
//   T <unix>     set the RTC / clock
//   L <0-3|a>    lighting override (dawn/day/dusk/night) or auto
//   W <0-2|a>    weather override (clear/rain/snow) or auto
//   S <0-1>      switch scene (indoor/outdoor)
void handleSerial() {
  static String line;
  while (Serial.available()) {
    const char c = static_cast<char>(Serial.read());
    if (c != '\n') {
      if (line.length() < 32) line += c;
      continue;
    }
    line.trim();
    const char* arg = line.length() > 2 ? line.c_str() + 2 : "";
    const int argNum = arg[0] == 'a' ? -1 : atoi(arg);
    if (line == "K") {
      engine.onInput({InputKind::KeyDown}, now());
    } else if (line == "M") {
      engine.onInput({InputKind::MouseClick}, now());
    } else if (line.startsWith("T ")) {
      const uint32_t t = strtoul(arg, nullptr, 10);
      epochAtBoot = t - millis() / 1000u;
      const time_t tt = t;
      M5.Rtc.setDateTime(gmtime(&tt));
      Serial.println("OK time");
    } else if (line.startsWith("L ")) {
      lightingOverride = argNum < static_cast<int>(scenes::LightingId::Count) ? argNum : -1;
      Serial.println("OK lighting");
    } else if (line.startsWith("W ")) {
      weatherOverride = argNum < static_cast<int>(Weather::Count) ? argNum : -1;
      Serial.println("OK weather");
    } else if (line.startsWith("S ")) {
      if (argNum >= 0 && argNum < static_cast<int>(scenes::SceneId::Count))
        engine.setHomeScene(static_cast<uint8_t>(argNum));
      Serial.println("OK scene");
    }
    line = "";
  }
}

void drainEvents() {
  GameEvent ev;
  while (engine.pollEvent(ev)) {
    if (ev.kind == GameEventKind::LevelUp) toast(String("升级! Lv.") + ev.value);
    if (ev.kind == GameEventKind::AchievementUnlocked)
      toast(String("成就: ") + achievementInfo(static_cast<AchievementId>(ev.value)).titleZh);
    if (ev.kind == GameEventKind::FocusCompleted) {
      toast("专注完成!");
      M5.Speaker.tone(1760, 120);
    }
  }
}

}  // namespace

void setup() {
  auto cfg = M5.config();
  M5.begin(cfg);
  Serial.begin(115200);
  M5.Display.setRotation(1);
  for (M5Canvas* c : {&canvas, &bgLayer, &fgLayer}) {
    c->setColorDepth(16);
    c->setPsram(true);
  }
  canvas.createSprite(kW, kH);
  bgLayer.createSprite(kSceneW, kSceneH);
  fgLayer.createSprite(kSceneW, kSceneH);
  canvas.setFont(&fonts::efontCN_12);

  const uint32_t rtc = readRtcEpoch();
  epochAtBoot = rtc ? rtc : kFallbackEpoch;

  prefs.begin("pixelpetie", false);
  PetState saved;
  if (loadPet(saved)) {
    engine.load(saved, now());
  } else {
    engine.hatch(now());
    savePet();
  }
}

void loop() {
  M5.update();
  handleTouch();
  handleSerial();
  engine.update(now());
  drainEvents();

  if (engine.dirty() && millis() - lastSaveMs > kSaveEveryMs) {
    savePet();
    lastSaveMs = millis();
  }
  render();
  delay(16);
}
