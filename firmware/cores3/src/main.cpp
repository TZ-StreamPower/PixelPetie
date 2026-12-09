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
  return r;
}

M5Canvas canvas(&M5.Display);
PetEngine engine(makeRules());

#ifndef PIXELPETIE_TEST_MODE
#define PIXELPETIE_TEST_MODE 0
#endif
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
//   S <0-1>      switch scene (indoor/outdoor)
//   C <n>        debug: add coins          D       print display size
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
    } else if (line.startsWith("X ")) {  // test mode: unlimited coins, everything unlocked
      engine.setTestMode(argNum != 0);
      Serial.printf("OK test mode %s\n", engine.testMode() ? "on" : "off");
    } else if (line.startsWith("E ")) {  // play expression n (index into the emote list)
      if (argNum >= 0 && argNum < sprites::kEmoteCount) engine.express(sprites::kEmotes[argNum].frame, now());
      Serial.println("OK emote");
    } else if (line.startsWith("K ")) {  // wear skin n (test helper)
      if (argNum >= 0 && argNum < static_cast<int>(sprites::SkinId::Count)) {
        engine.buySkin(static_cast<sprites::SkinId>(argNum));
        engine.equipSkin(static_cast<sprites::SkinId>(argNum));
      }
      Serial.println("OK skin");
    } else if (line.startsWith("G ")) {  // switch tab (0 = home ... 5 = achievements), 9 = scene picker
      if (argNum == 9) gui.openScenePicker();
      else gui.setPage(argNum);
      Serial.println("OK page");
    } else if (line == "P") {  // screenshot: "SHOT w h" then w*h*3 bytes of RGB
      const int w = canvas.width(), h = canvas.height();
      Serial.printf("SHOT %d %d\n", w, h);
      static uint8_t row[320 * 3];
      for (int y = 0; y < h; ++y) {
        for (int x = 0; x < w && x < 320; ++x) {
          const uint32_t c = canvas.readPixelValue(x, y);
          const uint16_t v = static_cast<uint16_t>((c >> 8) | (c << 8));
          row[x * 3] = ((v >> 11) & 31) << 3;
          row[x * 3 + 1] = ((v >> 5) & 63) << 2;
          row[x * 3 + 2] = (v & 31) << 3;
        }
        Serial.write(row, w * 3);
        Serial.flush();  // USB CDC drops data if the TX buffer overruns
      }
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

  engine.setTestMode(PIXELPETIE_TEST_MODE != 0);
  Serial.printf("[pixelpetie] test mode %s\n", engine.testMode() ? "on (unlimited coins)" : "off");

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
