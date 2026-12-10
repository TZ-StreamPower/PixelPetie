// PixelPetie on M5Stack CoreS3 — the pet's home.
//  - Tab bar: 家 / 喂食 / 专注 / 装扮 / 成就 (see ui.cpp).
//  - Scene (indoor / outdoor) at 80x45 logical px, 4x -> 320x180, lit by local
//    time of day and the weather of the day; decor slots chosen by the player.
//  - USB serial bridge: a desktop helper can forward keyboard activity so the pet
//    reacts to your real typing (protocol in docs/ARCHITECTURE.md).
#include <M5Unified.h>
#include <Preferences.h>

#include "pixelpetie/pixelpetie.h"
#include "ui.h"

using namespace pixelpetie;

namespace {

// ---- configuration ----------------------------------------------------------
constexpr int kTzOffsetHours = 8;                // local time zone (UTC+8)
constexpr uint32_t kFallbackEpoch = 1765238400;  // 2025-12-09, used if the RTC was never set
constexpr uint32_t kSaveEveryMs = 60000;         // NVS wear: at most once a minute

Rules makeRules() {
  Rules r;
  r.utcOffsetSeconds = kTzOffsetHours * 3600;
#if defined(PIXELPETIE_SANDBOX) && PIXELPETIE_SANDBOX
  r.sandboxDefault = true;  // test build: unlimited coins, everything unlocked
#endif
  return r;
}

M5Canvas canvas(&M5.Display);
PetEngine engine(makeRules());
ui::Ui gui(canvas);
Preferences prefs;

int weatherOverride = -1;  // -1 = weather of the day
uint32_t lastSaveMs = 0;
uint32_t epochAtBoot = 0;

// ---- display ------------------------------------------------------------------
// Different M5Unified / panel revisions report the CoreS3 panel in different
// native orientations. Pick whichever rotation gives a 320x240 landscape screen
// instead of hard-coding one (a portrait panel cut off the right side and the
// bottom of the UI on some units). Start at 0 so the board's own landscape
// default wins; trying 1 first landed on 2 (upside down) on a real CoreS3.
void setupDisplay() {
  for (int r = 0; r < 4; ++r) {
    M5.Display.setRotation(r);
    if (M5.Display.width() > M5.Display.height()) break;
  }
  Serial.printf("[display] %dx%d rotation=%d\n", M5.Display.width(), M5.Display.height(),
                M5.Display.getRotation());
}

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
  return daysFromCivil(dt.date.year, dt.date.month, dt.date.date) * 86400u + dt.time.hours * 3600u +
         dt.time.minutes * 60u + dt.time.seconds;
}

Now now() {
  const uint32_t ms = millis();
  return Now{epochAtBoot + ms / 1000u, ms};
}

SceneView currentView(const Now& n) {
  SceneView v;
  const PetState& s = engine.state();
  v.scene = static_cast<scenes::SceneId>(s.homeScene);
  const uint32_t local = n.sec + kTzOffsetHours * 3600;
  const int hour = static_cast<int>((local / 3600u) % 24u);
  v.lighting = gui.lightingOverride() >= 0 ? static_cast<scenes::LightingId>(gui.lightingOverride())
                                           : lightingForHour(hour);
  v.weather = weatherOverride >= 0 ? static_cast<Weather>(weatherOverride) : weatherForDay(local / 86400u);
  v.decor = s.decor;
  return v;
}

// ---- persistence ------------------------------------------------------------
bool loadPet(PetState& out) {
  if (!prefs.isKey("save")) return false;
  const String text = prefs.getString("save", "");
  return text.length() > 0 && decodeSave(text.c_str(), out);
}

void savePet() {
  static char buf[kSaveBufferSize];
  if (encodeSave(engine.state(), buf, sizeof(buf)) > 0) {
    prefs.putString("save", buf);
    engine.markSaved();
  }
}

// ---- serial bridge ------------------------------------------------------------
//   K            key press            M          mouse click
//   T <unix>     set the RTC / clock
//   L <0-3|a>    lighting override (dawn/day/dusk/night) or auto
//   W <0-2|a>    weather override (clear/rain/snow) or auto
//   S <n>        switch scene (0 = indoor, 1 = garden, see assets/scenes/home.scene)
//   C <n>        debug: add coins          D       print display size
//   U            toggle sandbox (unlimited coins / everything unlocked)
//   E <n>        play expression n (FrameId)
//   P <n>        switch species n (SpeciesId)
//   R            reset the pet (new save)
void handleSerial() {
  static String line;
  while (Serial.available()) {
    const char ch = static_cast<char>(Serial.read());
    if (ch != '\n') {
      if (line.length() < 32) line += ch;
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
      gui.setLightingOverride(argNum < static_cast<int>(scenes::LightingId::Count) ? argNum : -1);
      Serial.println("OK lighting");
    } else if (line.startsWith("W ")) {
      weatherOverride = argNum < static_cast<int>(Weather::Count) ? argNum : -1;
      Serial.println("OK weather");
    } else if (line.startsWith("S ")) {
      engine.setHomeScene(static_cast<uint8_t>(argNum));
      Serial.println("OK scene");
    } else if (line.startsWith("C ")) {
      PetState s = engine.state();
      s.coins += static_cast<uint32_t>(argNum);
      engine.load(s, now());
      Serial.println("OK coins");
    } else if (line == "R") {
      engine.hatch(now());
      savePet();
      Serial.println("OK reset");
    } else if (line == "U") {
      engine.setSandbox(!engine.sandbox());
      gui.toast(engine.sandbox() ? "测试模式：无限金币" : "测试模式已关闭");
      Serial.println(engine.sandbox() ? "OK sandbox on" : "OK sandbox off");
    } else if (line.startsWith("E ")) {
      engine.playExpression(static_cast<sprites::FrameId>(argNum), now());
      Serial.println("OK expression");
    } else if (line.startsWith("P ")) {
      Serial.println(engine.equipSpecies(static_cast<sprites::SpeciesId>(argNum)) ? "OK species" : "ERR species");
    } else if (line == "D") {
      Serial.printf("[display] %dx%d rotation=%d\n", M5.Display.width(), M5.Display.height(),
                    M5.Display.getRotation());
    }
    line = "";
  }
}

void drainEvents() {
  GameEvent ev;
  while (engine.pollEvent(ev)) {
    switch (ev.kind) {
      case GameEventKind::LevelUp:
        gui.toast(String("升级啦！Lv.") + ev.value + " +" + engine.rules().levelUpCoins + "金");
        M5.Speaker.tone(1320, 80);
        break;
      case GameEventKind::AchievementUnlocked: {
        const auto& info = achievementInfo(static_cast<AchievementId>(ev.value));
        gui.toast(String("成就达成：") + info.titleZh + " +" + info.rewardCoins + "金", 3500);
        M5.Speaker.tone(1760, 120);
        break;
      }
      case GameEventKind::FocusCompleted:
        gui.toast(String("专注完成 ") + ev.value + " 分钟！休息一下吧", 4000);
        M5.Speaker.tone(1568, 150);
        break;
      case GameEventKind::BreakCompleted:
        gui.toast("休息结束，准备下一轮专注", 4000);
        M5.Speaker.tone(1046, 150);
        break;
      case GameEventKind::Say: {
        char line[96];
        formatLine(static_cast<LineId>(ev.value & 0xFF), ev.value >> 8, line, sizeof(line));
        gui.toast(line, 3000);
        break;
      }
      default:
        break;
    }
  }
}

}  // namespace

void setup() {
  auto cfg = M5.config();
  M5.begin(cfg);
  Serial.begin(115200);
  setupDisplay();
  M5.Speaker.setVolume(96);

  const int w = M5.Display.width(), h = M5.Display.height();
  canvas.setColorDepth(16);
  canvas.setPsram(true);
  if (!canvas.createSprite(w, h)) {
    Serial.println("[display] frame buffer in PSRAM failed, retrying in internal RAM");
    canvas.setPsram(false);
    canvas.createSprite(w, h);
  }
  gui.begin(w, h);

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
  ui::Context ctx{engine, currentView(now()), now()};
  gui.handleTouch(ctx, M5.Touch.getDetail());
  handleSerial();
  {
    // The personality system reads the same weather the home scene shows.
    WorldInfo w;
    switch (ctx.view.weather) {
      case Weather::Rain: w.weather = WeatherKind::Rain; break;
      case Weather::Snow: w.weather = WeatherKind::Snow; break;
      default: w.weather = WeatherKind::Clear; break;
    }
    engine.setWorld(w);
  }
  engine.update(now());
  drainEvents();

  if (engine.dirty() && millis() - lastSaveMs > kSaveEveryMs) {
    savePet();
    lastSaveMs = millis();
  }
  ctx.view = currentView(now());
  ctx.now = now();
  gui.render(ctx);
  delay(10);
}
