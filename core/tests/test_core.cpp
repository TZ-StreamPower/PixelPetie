// Dependency-free unit tests for the shared core. Run via `ctest`.
#include <cstdio>
#include <cstring>

#include "pixelpetie/pixelpetie.h"

using namespace pixelpetie;
using items::FoodId;
using sprites::FrameId;
using sprites::OverlayId;
using sprites::SkinId;

static int g_failures = 0;
#define CHECK(cond)                                                \
  do {                                                             \
    if (!(cond)) {                                                 \
      std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);  \
      ++g_failures;                                                \
    }                                                              \
  } while (0)

static const uint32_t T0 = 1765296000;  // 2025-12-09 16:00 UTC

static void drain(PetEngine& e) {
  GameEvent ev;
  while (e.pollEvent(ev)) {}
}

static void test_hatch() {
  PetEngine e;
  e.hatch({T0, 0}, "Mochi");
  const PetState& s = e.state();
  CHECK(std::strcmp(s.name, "Mochi") == 0);
  CHECK(s.level == 1);
  CHECK(hasAchievement(s, AchievementId::HelloPetie));
  CHECK(s.coins == 50 + achievementInfo(AchievementId::HelloPetie).rewardCoins);
  CHECK(s.food[static_cast<int>(FoodId::RiceBall)] == 3);
  CHECK(ownsSkin(s, SkinId::Mochi) && !ownsSkin(s, SkinId::Starry));
  CHECK(ownsAccessory(s, OverlayId::Headphones));  // free at level 1
  for (int i = 0; i < kDecorSlots; ++i) CHECK(s.decor[i] == scenes::kSlots[i].defaultDecor);
  CHECK(ownsDecor(s, scenes::DecorId::StringLights));
  GameEvent ev;
  CHECK(e.pollEvent(ev) && ev.kind == GameEventKind::AchievementUnlocked);
}

static void test_input_xp_and_cap() {
  Rules r;
  r.inputsPerXp = 2;
  r.dailyInputXpCap = 3;
  PetEngine e(r);
  e.hatch({T0, 0});
  for (int i = 0; i < 20; ++i) e.onInput({InputKind::KeyDown}, {T0, uint32_t(i * 10)});
  CHECK(e.state().totalInputs == 20);
  CHECK(e.state().totalXp == 3);
  for (int i = 0; i < 2; ++i) e.onInput({InputKind::KeyDown}, {T0 + 86400, 0});
  CHECK(e.state().totalXp == 4);
}

static void test_level_up_rewards() {
  Rules big;
  big.touchXp = 250;
  PetEngine e(big);
  e.hatch({T0, 0});
  const uint32_t coins = e.state().coins;
  e.onInput({InputKind::Touch}, {T0, 0});
  CHECK(e.state().level == 3);  // 100 + 120 = 220, 30 left
  CHECK(e.state().xp == 30);
  CHECK(e.state().coins == coins + 2 * big.levelUpCoins);
}

static void test_food() {
  PetEngine e;
  e.hatch({T0, 0});
  CHECK(e.feed({T0, 0}, FoodId::Apple) == FeedResult::NoFood);
  CHECK(e.feed({T0, 0}, FoodId::RiceBall) == FeedResult::Ok);
  CHECK(e.state().food[0] == 2);
  CHECK(e.state().weightGrams == 3000 + items::kFoods[0].weightGrams);
  CHECK(e.eatingFood({T0, 100}) == 0);
  CHECK(e.frame({T0, 100}) == FrameId::Eat);
  CHECK(e.feed({T0 + 10, 0}, FoodId::RiceBall) == FeedResult::Cooldown);
  CHECK(e.state().foodsTasted == 1u);
  // Shop
  CHECK(e.buyFood(FoodId::Cake) == ShopResult::Locked);
  const uint32_t coins = e.state().coins;
  CHECK(e.buyFood(FoodId::Apple, 2) == ShopResult::Ok);
  CHECK(e.state().coins == coins - 2u * items::kFoods[static_cast<int>(FoodId::Apple)].price);
  CHECK(e.state().food[static_cast<int>(FoodId::Apple)] == 2);
  CHECK(e.firstOwnedFood() == FoodId::RiceBall);
}

static void test_wardrobe() {
  PetEngine e;
  e.hatch({T0, 0});
  CHECK(e.buySkin(SkinId::Starry) == ShopResult::Locked);
  CHECK(!e.equipSkin(SkinId::Peach));
  CHECK(e.toggleAccessory(OverlayId::Headphones));
  CHECK(e.state().outfit.slots[static_cast<int>(sprites::Slot::Head)] == OverlayId::Headphones);
  CHECK(e.buyAccessory(OverlayId::FlowerClip) == ShopResult::Ok);  // level 1, 15 coins
  CHECK(e.toggleAccessory(OverlayId::FlowerClip));               // same slot: replaces
  CHECK(e.state().outfit.slots[static_cast<int>(sprites::Slot::Head)] == OverlayId::FlowerClip);
  CHECK(e.toggleAccessory(OverlayId::FlowerClip));               // again: take off
  CHECK(e.state().outfit.slots[static_cast<int>(sprites::Slot::Head)] == OverlayId::None);
  CHECK(e.buyAccessory(OverlayId::FlowerClip) == ShopResult::AlreadyOwned);
}

static void test_decor() {
  PetEngine e;
  e.hatch({T0, 0});
  const auto wall = scenes::SlotId::InWallA;
  CHECK(!e.placeDecor(wall, static_cast<uint8_t>(scenes::DecorId::Rug)));       // wrong kind
  CHECK(!e.placeDecor(wall, static_cast<uint8_t>(scenes::DecorId::WallClock)));  // not owned
  CHECK(e.buyDecor(scenes::DecorId::WallClock) == ShopResult::Locked);           // level 2
  CHECK(e.placeDecor(wall, static_cast<uint8_t>(scenes::DecorId::Shelf)));       // owned default
  CHECK(e.placeDecor(wall, scenes::kNoDecor));
  CHECK(e.state().decorChanges == 2);
}

static void test_hunger_decay_offline() {
  PetEngine e;
  e.hatch({T0, 0});
  PetState saved = e.state();
  saved.satiety = 10;
  PetEngine e2;
  e2.load(saved, {T0 + 15 * 60 * 30, 0});
  CHECK(e2.state().satiety == 0);
  CHECK(e2.state().weightGrams == 3000 - 20 * 20);
  CHECK(e2.frame({T0 + 15 * 60 * 30, 1000}) == FrameId::Sleep);  // idle for hours
}

static void test_animation() {
  PetEngine e;
  e.hatch({T0, 0});
  e.onInput({InputKind::KeyDown}, {T0, 1000});
  CHECK(e.frame({T0, 1050}) == FrameId::TapLeft);
  e.onInput({InputKind::KeyDown}, {T0, 1200});
  CHECK(e.frame({T0, 1250}) == FrameId::TapRight);
  e.onInput({InputKind::Touch}, {T0, 5000});
  CHECK(e.frame({T0, 5100}) == FrameId::Happy);
  for (int i = 0; i < 5; ++i) e.onInput({InputKind::Touch}, {T0, uint32_t(6000 + i * 100)});
  CHECK(e.frame({T0, 6600}) == FrameId::Love);
  for (uint32_t t = 0; t <= 2100; t += 100) e.onPat({T0, 10000 + t});
  CHECK(e.frame({T0, 12150}) == FrameId::Pat);
  CHECK(e.frame({T0 + 10 * 60, 90000}) == FrameId::Sleep);
}

static void test_pomodoro() {
  PetEngine e;
  e.hatch({T0, 0});
  drain(e);
  e.setFocusLength(25);
  const uint32_t coins = e.state().coins;
  e.focusStart({T0, 0});
  CHECK(e.focusPhase() == FocusPhase::Focus);
  CHECK(e.frame({T0 + 60, 70000}) == FrameId::WorkLeft || e.frame({T0 + 60, 70000}) == FrameId::WorkRight);
  // pause 10 minutes in the middle
  e.focusPause({T0 + 600, 0});
  CHECK(e.focusRemaining({T0 + 1000, 0}) == 900);
  e.focusResume({T0 + 1200, 0});
  e.update({T0 + 1200 + 899, 0});
  CHECK(e.focusPhase() == FocusPhase::Focus);
  e.update({T0 + 1200 + 900, 0});
  CHECK(e.focusPhase() == FocusPhase::ShortBreak);
  CHECK(e.state().focusSessions == 1 && e.state().focusMinutes == 25);
  CHECK(e.state().coins >= coins + 25 + e.rules().focusSessionBonusCoins);
  CHECK(e.focusMinutesToday({T0 + 2200, 0}) == 25);
  CHECK(e.state().streakDays == 1);
  CHECK(hasAchievement(e.state(), AchievementId::DeepFocus));
  // break ends -> idle
  e.update({T0 + 2100 + 5 * 60, 0});
  CHECK(e.focusPhase() == FocusPhase::Idle);
  // three more sessions -> long break + achievement
  uint32_t t = T0 + 4000;
  for (int i = 0; i < 3; ++i) {
    e.focusStart({t, 0});
    t += 25 * 60;
    e.update({t, 0});
    if (i < 2) e.focusSkip({t, 0});  // skip the short breaks
  }
  CHECK(e.focusPhase() == FocusPhase::LongBreak);
  CHECK(hasAchievement(e.state(), AchievementId::PomodoroSet));
  // a session tomorrow continues the streak
  e.focusStop({t, 0});
  e.setFocusLength(1);
  e.focusStart({T0 + 86400, 0});
  e.update({T0 + 86400 + 60, 0});
  CHECK(e.state().streakDays == 2);
}

static void test_achievement_progress() {
  PetEngine e;
  e.hatch({T0, 0});
  const Progress p = achievementProgress(e.state(), AchievementId::Gourmet, T0);
  CHECK(p.current == 0 && p.target == 50);
  CHECK(achievementsUnlocked(e.state()) == 1);
  PetState s = e.state();
  s.totalPets = 100;
  PetEngine e2;
  e2.load(s, {T0, 0});
  CHECK(hasAchievement(e2.state(), AchievementId::PetLover));
}

static void test_save_roundtrip() {
  PetEngine e;
  e.hatch({T0, 0}, "小芽");
  e.feed({T0, 0}, FoodId::RiceBall);
  e.toggleAccessory(OverlayId::Headphones);
  e.placeDecor(scenes::SlotId::InFrontR, scenes::kNoDecor);
  e.setHomeScene(1);
  e.focusStart({T0, 0});
  char buf[kSaveBufferSize];
  const size_t n = encodeSave(e.state(), buf, sizeof(buf));
  CHECK(n > 0);
  PetState back;
  CHECK(decodeSave(buf, back));
  CHECK(std::strcmp(back.name, "小芽") == 0);
  CHECK(std::memcmp(back.food, e.state().food, sizeof(back.food)) == 0);
  CHECK(std::memcmp(back.decor, e.state().decor, sizeof(back.decor)) == 0);
  CHECK(back.outfit.slots[0] == OverlayId::Headphones);
  CHECK(back.homeScene == 1);
  CHECK(back.focusPhase == static_cast<uint8_t>(FocusPhase::Focus));
  CHECK(back.coins == e.state().coins);
  CHECK(encodeSave(e.state(), buf, 64) == 0);
  CHECK(!decodeSave("garbage", back));
  // v1 save (no decor/outfit) migrates to defaults
  CHECK(decodeSave("name=Old\nlevel=4\nskin=0\n", back));
  CHECK(back.level == 4 && back.decor[0] == scenes::kSlots[0].defaultDecor);
}

struct CountingCanvas : Canvas {
  int calls = 0;
  void fillRect(int, int, int, int, Rgb) override { ++calls; }
};

static void test_drawing() {
  CountingCanvas c;
  Outfit o;
  o.slots[static_cast<int>(sprites::Slot::Back)] = OverlayId::Wings;
  o.slots[static_cast<int>(sprites::Slot::Head)] = OverlayId::Crown;
  drawPet(c, FrameId::IdleOpen, o, 0, 0, 4);
  CHECK(c.calls > 0);
  CountingCanvas icons;
  for (int i = 0; i < kFoodCount; ++i) drawFoodIcon(icons, static_cast<FoodId>(i), 0, 0, 4);
  for (int i = 0; i < static_cast<int>(items::BadgeId::Count); ++i)
    drawBadge(icons, static_cast<items::BadgeId>(i), 0, 0, 3, true);
  for (int i = 0; i < static_cast<int>(scenes::DecorId::Count); ++i)
    drawDecorIcon(icons, static_cast<scenes::DecorId>(i), 0, 0, 1);
  CHECK(icons.calls > 100);
  CHECK(toRgb565({255, 255, 255}) == 0xFFFF);
}

static void test_scenes() {
  using scenes::LightingId;
  CHECK(lightingForHour(6) == LightingId::Dawn);
  CHECK(lightingForHour(12) == LightingId::Day);
  CHECK(lightingForHour(18) == LightingId::Dusk);
  CHECK(lightingForHour(23) == LightingId::Night);
  CHECK(weatherForDay(100) == weatherForDay(100));
  SceneView v{scenes::SceneId::Outdoor, LightingId::Night, Weather::Clear, nullptr};
  const Rgb t = sceneTint(v);
  CHECK(t.r < 128 && t.b > t.r);
  // every slot belongs to its scene's range
  for (int s = 0; s < static_cast<int>(scenes::SceneId::Count); ++s) {
    const scenes::Scene& sc = scenes::kScenes[s];
    for (int i = sc.firstSlot; i < sc.firstSlot + sc.slotCount; ++i)
      CHECK(static_cast<int>(scenes::kSlots[i].scene) == s);
  }
  uint8_t empty[kDecorSlots];
  std::memset(empty, scenes::kNoDecor, sizeof(empty));
  for (int s = 0; s < static_cast<int>(scenes::SceneId::Count); ++s)
    for (int l = 0; l < static_cast<int>(LightingId::Count); ++l)
      for (int w = 0; w < static_cast<int>(Weather::Count); ++w) {
        SceneView sv{static_cast<scenes::SceneId>(s), static_cast<LightingId>(l), static_cast<Weather>(w), nullptr};
        CountingCanvas full, bare, fx;
        drawSceneLayer(full, sv, scenes::Layer::Back, 0, 0, 4);
        drawSceneLayer(full, sv, scenes::Layer::Front, 0, 0, 4);
        sv.decor = empty;
        drawSceneLayer(bare, sv, scenes::Layer::Back, 0, 0, 4);
        drawSceneLayer(bare, sv, scenes::Layer::Front, 0, 0, 4);
        drawSceneEffects(fx, sv, 1234, 0, 0, 4);
        CHECK(full.calls > bare.calls);
        const Rect r = petRectInScene(sv, 0, 0, 4);
        CHECK(r.x >= 0 && r.y >= 0 && r.x + r.w <= scenes::kWidth * 4 && r.y + r.h <= scenes::kHeight * 4);
      }
}


// ---- v0.3: species, expressions, test mode --------------------------------------
static void test_species_frames() {
  using sprites::SpeciesId;
  CHECK(static_cast<int>(SpeciesId::Count) >= 9);
  CHECK(static_cast<int>(SkinId::Count) > 32);  // needs the second ownership word
  for (int sp = 0; sp < static_cast<int>(SpeciesId::Count); ++sp)
    for (int f = 0; f < static_cast<int>(FrameId::Count); ++f) CHECK(sprites::kFrames[sp][f] != nullptr);
  // every skin draws with its own species' frames
  int catSkin = -1;
  for (int k = 0; k < static_cast<int>(SkinId::Count); ++k)
    if (sprites::kSkins[k].species != SpeciesId::Mochi) {
      catSkin = k;
      break;
    }
  CHECK(catSkin > 0);
  CHECK(sprites::framePixels(static_cast<SkinId>(catSkin), FrameId::IdleOpen) !=
        sprites::framePixels(SkinId::Mochi, FrameId::IdleOpen));
  // expressions differ from the neutral face for every species
  for (int i = 0; i < sprites::kEmoteCount; ++i) {
    const FrameId f = sprites::kEmotes[i].frame;
    CHECK(std::memcmp(sprites::kFrames[1][static_cast<int>(f)], sprites::kFrames[1][0],
                      sprites::kWidth * sprites::kHeight) != 0);
  }
}

static void test_test_mode_and_expressions() {
  PetEngine e;
  e.hatch({T0, 0});
  e.setTestMode(true);
  const uint32_t coins = e.state().coins;
  const auto last = static_cast<SkinId>(static_cast<int>(SkinId::Count) - 1);
  CHECK(e.skinUnlocked(last));
  CHECK(e.buySkin(last) == ShopResult::Ok);
  CHECK(ownsSkin(e.state(), last) && e.equipSkin(last));
  CHECK(e.state().coins == coins);  // nothing spent
  CHECK(e.feed({T0, 0}, FoodId::Count) == FeedResult::NoFood);
  // feeding works even with an empty fridge
  const auto cake = static_cast<FoodId>(static_cast<int>(FoodId::Count) - 1);
  CHECK(e.feed({T0, 1000}, cake) == FeedResult::Ok);
  e.update({T0, 1100});
  e.express(FrameId::Rage, {T0, 5000});
  CHECK(e.frame({T0, 5100}) == FrameId::Rage);
  CHECK(e.frame({T0, 9000}) != FrameId::Rage);
  // a tapping frenzy escalates: happy -> love -> angry -> dizzy -> rage
  PetEngine t;
  t.hatch({T0, 0});
  FrameId seen[16];
  for (int i = 0; i < 16; ++i) {
    t.onInput({InputKind::Touch}, {T0 + 1, uint32_t(10000 + i * 100)});
    seen[i] = t.frame({T0 + 1, uint32_t(10000 + i * 100 + 10)});
  }
  CHECK(seen[0] == FrameId::Happy);
  CHECK(seen[4] == FrameId::Love);
  CHECK(seen[10] == FrameId::Dizzy);
  CHECK(seen[15] == FrameId::Rage);
  // without test mode the shop still charges
  PetEngine n;
  n.hatch({T0, 0});
  CHECK(n.buySkin(last) == ShopResult::Locked || n.buySkin(last) == ShopResult::NotEnoughCoins);
}

static void test_save_v03() {
  PetEngine e;
  e.hatch({T0, 0});
  e.setTestMode(true);
  const auto last = static_cast<SkinId>(static_cast<int>(SkinId::Count) - 1);
  e.buySkin(last);
  e.equipSkin(last);
  char buf[kSaveBufferSize];
  CHECK(encodeSave(e.state(), buf, sizeof(buf)) > 0);
  PetState back;
  CHECK(decodeSave(buf, back));
  CHECK(ownsSkin(back, last) && back.outfit.skin == last);
  // an older save that lists fewer decor slots keeps defaults for the new ones
  PetState old;
  CHECK(decodeSave("level=3\ndecor=0,1\n", old));
  for (int i = 2; i < kDecorSlots; ++i) CHECK(old.decor[i] == scenes::kSlots[i].defaultDecor);
}

int main() {
  test_hatch();
  test_input_xp_and_cap();
  test_level_up_rewards();
  test_food();
  test_wardrobe();
  test_decor();
  test_hunger_decay_offline();
  test_animation();
  test_pomodoro();
  test_achievement_progress();
  test_save_roundtrip();
  test_drawing();
  test_scenes();
  test_species_frames();
  test_test_mode_and_expressions();
  test_save_v03();
  if (g_failures == 0) std::printf("all core tests passed\n");
  return g_failures == 0 ? 0 : 1;
}
