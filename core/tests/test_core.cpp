// Dependency-free unit tests for the shared core. Run via `ctest`.
#include <cstdio>
#include <cstring>

#include "pixelpetie/pixelpetie.h"

using namespace pixelpetie;

static int g_failures = 0;
#define CHECK(cond)                                                    \
  do {                                                                 \
    if (!(cond)) {                                                     \
      std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);      \
      ++g_failures;                                                    \
    }                                                                  \
  } while (0)

static const uint32_t T0 = 1765296000;  // 2025-12-09 16:00 UTC

static void test_hatch() {
  PetEngine e;
  e.hatch({T0, 0}, "Mochi");
  CHECK(std::strcmp(e.state().name, "Mochi") == 0);
  CHECK(e.state().level == 1);
  CHECK(hasAchievement(e.state(), AchievementId::HelloPetie));
  GameEvent ev;
  CHECK(e.pollEvent(ev) && ev.kind == GameEventKind::AchievementUnlocked);
  CHECK(!e.pollEvent(ev));
}

static void test_input_xp_and_cap() {
  Rules r;
  r.inputsPerXp = 2;
  r.dailyInputXpCap = 3;
  PetEngine e(r);
  e.hatch({T0, 0});
  for (int i = 0; i < 20; ++i) e.onInput({InputKind::KeyDown}, {T0, uint32_t(i * 10)});
  CHECK(e.state().totalInputs == 20);
  CHECK(e.state().totalXp == 3);  // capped
  // next day the cap resets
  for (int i = 0; i < 2; ++i) e.onInput({InputKind::KeyDown}, {T0 + 86400, 0});
  CHECK(e.state().totalXp == 4);
}

static void test_level_up() {
  PetEngine e;
  e.hatch({T0, 0});
  GameEvent ev;
  while (e.pollEvent(ev)) {}
  int ok = 0;
  for (uint32_t h = 0; h < 12; ++h) {
    const Now now{T0 + h * 3600, 0};
    e.update(now);  // hunger decays between meals
    if (e.feed(now) == FeedResult::Ok) ++ok;
  }
  CHECK(ok >= 3);
  CHECK(e.state().totalXp == uint32_t(ok) * e.rules().feedXp);
  Rules big;
  big.touchXp = 250;
  PetEngine e3(big);
  e3.hatch({T0, 0});
  e3.onInput({InputKind::Touch}, {T0, 0});
  // 100 to L2, 120 to L3 -> 220 used, 30 left in L3
  CHECK(e3.state().level == 3);
  CHECK(e3.state().xp == 30);
}

static void test_feed_rules() {
  PetEngine e;
  e.hatch({T0, 0});
  CHECK(e.feed({T0, 0}) == FeedResult::Ok);
  CHECK(e.state().weightGrams == 3060);
  CHECK(e.feed({T0 + 60, 0}) == FeedResult::Cooldown);
  CHECK(hasAchievement(e.state(), AchievementId::FirstBite));
  CHECK(e.frame({T0, 100}) == sprites::FrameId::Eat);
}

static void test_hunger_decay_offline() {
  PetEngine e;
  e.hatch({T0, 0});
  PetState saved = e.state();
  saved.satiety = 10;
  PetEngine e2;
  e2.load(saved, {T0 + 15 * 60 * 30, 0});  // 30 decay ticks offline
  CHECK(e2.state().satiety == 0);
  CHECK(e2.state().weightGrams == 3000 - 20 * 20);
}

static void test_paws_alternate_and_sleep() {
  PetEngine e;
  e.hatch({T0, 0});
  e.onInput({InputKind::KeyDown}, {T0, 1000});
  CHECK(e.frame({T0, 1050}) == sprites::FrameId::TapLeft);
  e.onInput({InputKind::KeyDown}, {T0, 1200});
  CHECK(e.frame({T0, 1250}) == sprites::FrameId::TapRight);
  CHECK(e.frame({T0 + 10 * 60, 9000}) == sprites::FrameId::Sleep);
}

static void test_focus() {
  PetEngine e;
  e.hatch({T0, 0});
  e.startFocus({T0, 0}, 25);
  e.update({T0 + 24 * 60, 0});
  CHECK(e.focus().running());
  e.update({T0 + 25 * 60, 0});
  CHECK(!e.focus().running());
  CHECK(e.state().focusSessions == 1);
  CHECK(hasAchievement(e.state(), AchievementId::DeepFocus));
}

static void test_save_roundtrip() {
  PetEngine e;
  e.hatch({T0, 0}, "小芽");
  e.feed({T0, 0});
  for (int i = 0; i < 50; ++i) e.onInput({InputKind::MouseClick}, {T0, 0});
  char buf[kSaveBufferSize];
  const size_t n = encodeSave(e.state(), buf, sizeof(buf));
  CHECK(n > 0);
  PetState back;
  CHECK(decodeSave(buf, back));
  CHECK(std::strcmp(back.name, "小芽") == 0);
  CHECK(back.totalInputs == e.state().totalInputs);
  CHECK(back.weightGrams == e.state().weightGrams);
  CHECK(back.achievements == e.state().achievements);
  PetState withHome = e.state();
  withHome.homeScene = 1;
  CHECK(encodeSave(withHome, buf, sizeof(buf)) > 0 && decodeSave(buf, back) && back.homeScene == 1);
  CHECK(encodeSave(e.state(), buf, 16) == 0);  // too small
  CHECK(!decodeSave("garbage", back));
}

struct CountingCanvas : Canvas {
  int calls = 0;
  void fillRect(int, int, int, int, Rgb) override { ++calls; }
};

static void test_sprites() {
  CountingCanvas c;
  drawPet(c, sprites::FrameId::IdleOpen, sprites::SkinId::Mochi, sprites::OverlayId::Headphones, 0, 0, 4);
  CHECK(c.calls > 0 && c.calls < 256);
  CHECK(toRgb565({255, 255, 255}) == 0xFFFF);
  CHECK(std::strcmp(sprites::kFrameNames[0], "idle_open") == 0);
}

static void test_scenes() {
  using scenes::LightingId;
  CHECK(lightingForHour(6) == LightingId::Dawn);
  CHECK(lightingForHour(12) == LightingId::Day);
  CHECK(lightingForHour(18) == LightingId::Dusk);
  CHECK(lightingForHour(23) == LightingId::Night);
  CHECK(lightingForHour(2) == LightingId::Night);
  CHECK(weatherForDay(100) == weatherForDay(100));  // deterministic

  SceneView v{scenes::SceneId::Outdoor, LightingId::Night, Weather::Clear};
  const Rgb t = sceneTint(v);
  CHECK(t.r < 128 && t.b > t.r);  // night is dark and blue
  v.lighting = LightingId::Day;
  CHECK(sceneTint(v).r == 255);

  for (int s = 0; s < static_cast<int>(scenes::SceneId::Count); ++s)
    for (int l = 0; l < static_cast<int>(LightingId::Count); ++l)
      for (int w = 0; w < static_cast<int>(Weather::Count); ++w) {
        SceneView sv{static_cast<scenes::SceneId>(s), static_cast<LightingId>(l), static_cast<Weather>(w)};
        CountingCanvas back, fx, front;
        drawSceneLayer(back, sv, scenes::Layer::Back, 0, 0, 4);
        drawSceneEffects(fx, sv, 1234, 0, 0, 4);
        drawSceneLayer(front, sv, scenes::Layer::Front, 0, 0, 4);
        CHECK(back.calls > 100);
        CHECK(front.calls > 0);
        const Rect r = petRectInScene(sv, 0, 0, 4);
        CHECK(r.x >= 0 && r.y >= 0 && r.x + r.w <= scenes::kWidth * 4 && r.y + r.h <= scenes::kHeight * 4);
      }
}

int main() {
  test_scenes();
  test_hatch();
  test_input_xp_and_cap();
  test_level_up();
  test_feed_rules();
  test_hunger_decay_offline();
  test_paws_alternate_and_sleep();
  test_focus();
  test_save_roundtrip();
  test_sprites();
  if (g_failures == 0) std::printf("all core tests passed\n");
  return g_failures == 0 ? 0 : 1;
}
