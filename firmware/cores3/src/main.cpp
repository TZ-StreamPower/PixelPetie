// PixelPetie on M5Stack CoreS3.
//  - Tap the pet to pet it, tap buttons to feed / focus / change look.
//  - USB serial bridge: a desktop helper can forward activity so the pet reacts
//    to your real keyboard, BongoCat style (protocol in docs/ARCHITECTURE.md).
#include <M5Unified.h>
#include <Preferences.h>

#include "m5_canvas_adapter.h"
#include "pixelpetie/pixelpetie.h"

using namespace pixelpetie;

namespace {

constexpr int kW = 320, kH = 240;
constexpr int kScale = 8;  // 16px sprite -> 128px
constexpr int kPetSize = sprites::kWidth * kScale;
constexpr int kPetX = (kW - kPetSize) / 2;
constexpr int kPetY = 34;
constexpr int kBtnY = 184, kBtnH = 48, kBtnW = 96, kBtnGap = 8;
constexpr uint32_t kSaveEveryMs = 120000;  // NVS wear: don't save more often
constexpr uint32_t kFallbackEpoch = 1765238400;  // 2025-12-09, used if the RTC was never set

constexpr uint16_t kBg = 0xF79E;     // light grey, like a card UI
constexpr uint16_t kInk = 0x2104;
constexpr uint16_t kBtnBg = 0xE73C;

M5Canvas canvas(&M5.Display);
PetEngine engine;
Preferences prefs;
uint32_t lastSaveMs = 0;
uint32_t epochAtBoot = 0;
String toastText;
uint32_t toastUntil = 0;

struct Button {
  const char* label;
  int x;
};
const Button kButtons[] = {
    {"喂食", kBtnGap},
    {"专注", kBtnGap * 2 + kBtnW},
    {"形象", kBtnGap * 3 + kBtnW * 2},
};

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

// ---- UI ---------------------------------------------------------------------
void toast(const String& t) {
  toastText = t;
  toastUntil = millis() + 2500;
}

void drawBar(int x, int y, int w, int h, float frac, uint16_t fill) {
  canvas.fillRoundRect(x, y, w, h, h / 2, 0xC618);
  const int fw = static_cast<int>(w * (frac < 0 ? 0 : frac > 1 ? 1 : frac));
  if (fw > 0) canvas.fillRoundRect(x, y, fw, h, h / 2, fill);
}

void render() {
  const Now n = now();
  const PetState& s = engine.state();
  canvas.fillScreen(kBg);

  // Header: name, level, XP bar
  canvas.setTextColor(kInk);
  canvas.setTextDatum(top_left);
  canvas.drawString(s.name, 8, 6);
  canvas.setTextDatum(top_right);
  canvas.drawString(String("Lv.") + s.level, kW - 8, 6);
  drawBar(8, 26, kW - 16, 5, float(s.xp) / float(xpToNextLevel(s.level)), 0x7D88);

  // Pet
  M5CanvasAdapter adapter(canvas);
  drawPet(adapter, engine.frame(n), s.skin, s.accessory, kPetX, kPetY, kScale);

  // Side stats
  canvas.setTextDatum(top_left);
  canvas.drawString(String(ageDays(s, n.sec)) + "天", 8, 70);
  canvas.drawString(String(s.weightGrams / 1000.0f, 1) + "kg", 8, 92);
  canvas.drawString("饱腹", kW - 72, 70);
  drawBar(kW - 72, 94, 64, 6, s.satiety / 100.0f, 0xF534);

  // Status line (toast or focus timer)
  canvas.setTextDatum(middle_center);
  if (millis() < toastUntil) {
    canvas.drawString(toastText, kW / 2, kBtnY - 14);
  } else if (engine.focus().running()) {
    const uint32_t left = engine.focus().remainingSeconds(n.sec);
    char buf[24];
    snprintf(buf, sizeof(buf), "专注中 %02u:%02u", unsigned(left / 60), unsigned(left % 60));
    canvas.drawString(buf, kW / 2, kBtnY - 14);
  }

  // Buttons
  for (const auto& b : kButtons) {
    canvas.fillRoundRect(b.x, kBtnY, kBtnW, kBtnH, 14, kBtnBg);
    canvas.drawString(b.label, b.x + kBtnW / 2, kBtnY + kBtnH / 2);
  }
  canvas.pushSprite(0, 0);
}

// ---- actions ----------------------------------------------------------------
void onButton(int index) {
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
  }
}

void handleTouch() {
  const auto t = M5.Touch.getDetail();
  if (!t.wasPressed()) return;
  if (t.y >= kBtnY) {
    for (int i = 0; i < 3; ++i)
      if (t.x >= kButtons[i].x && t.x < kButtons[i].x + kBtnW) onButton(i);
    return;
  }
  const InputSide side = t.x < kW / 2 ? InputSide::Left : InputSide::Right;
  engine.onInput({InputKind::Touch, side}, now());
}

// Serial bridge, one command per line:
//   K        key press      M   mouse click
//   T <unix> set the RTC / clock
void handleSerial() {
  static String line;
  while (Serial.available()) {
    const char c = static_cast<char>(Serial.read());
    if (c != '\n') {
      if (line.length() < 32) line += c;
      continue;
    }
    line.trim();
    if (line == "K") {
      engine.onInput({InputKind::KeyDown}, now());
    } else if (line == "M") {
      engine.onInput({InputKind::MouseClick}, now());
    } else if (line.startsWith("T ")) {
      const uint32_t t = strtoul(line.c_str() + 2, nullptr, 10);
      epochAtBoot = t - millis() / 1000u;
      const time_t tt = t;
      M5.Rtc.setDateTime(gmtime(&tt));
      Serial.println("OK time");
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
  canvas.setColorDepth(16);
  canvas.setPsram(true);
  canvas.createSprite(kW, kH);
  canvas.setFont(&fonts::efontCN_14);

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
