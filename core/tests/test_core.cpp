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
  CHECK(e2.frame({T0 + 15 * 60 * 30, 1000}) == FrameId::Wave);   // welcome back
  CHECK(e2.frame({T0 + 15 * 60 * 30, 5000}) == FrameId::Sleep);  // then back to sleep: idle for hours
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
        sv.decor = empty;
        drawSceneLayer(bare, sv, scenes::Layer::Back, 0, 0, 4);
        drawSceneEffects(fx, sv, 1234, 0, 0, 4);
        bool hasBackDefault = false;
        const scenes::Scene& sc = scenes::kScenes[s];
        for (int i = sc.firstSlot; i < sc.firstSlot + sc.slotCount; ++i)
          hasBackDefault |= scenes::kSlots[i].layer == scenes::Layer::Back && scenes::kSlots[i].defaultDecor != scenes::kNoDecor;
        CHECK(hasBackDefault ? full.calls > bare.calls : full.calls >= bare.calls);
        const Rect r = petRectInScene(sv, 0, 0, 4);
        CHECK(r.x >= 0 && r.y >= 0 && r.x + r.w <= scenes::kWidth * 4 && r.y + r.h <= scenes::kHeight * 4);
      }
}

static void test_species_and_sandbox() {
  using sprites::SkinId;
  using sprites::SpeciesId;
  PetEngine e;
  e.hatch({T0, 0});
  CHECK(!e.sandbox());
  CHECK(e.species() == SpeciesId::Mochi);
  CHECK(e.equipSpecies(SpeciesId::Cat));  // orange cat is free at level 1
  CHECK(e.state().outfit.skin == SkinId::OrangeCat);
  CHECK(!e.equipSpecies(SpeciesId::Ghost));  // first ghost skin needs level 2
  CHECK(e.buySkin(SkinId::BossCat) == ShopResult::Locked);
  // Every species has the full expression set with distinct pixels per frame.
  for (int sp = 0; sp < sprites::kSpeciesCount; ++sp)
    CHECK(std::memcmp(sprites::kFrames[sp][0], sprites::kFrames[sp][static_cast<int>(FrameId::Angry)],
                      sprites::kWidth * sprites::kHeight) != 0);

  e.setSandbox(true);
  CHECK(ownsSkin(e.state(), SkinId::BossCat) && ownsDecor(e.state(), scenes::DecorId::Aquarium));
  CHECK(e.equipSpecies(SpeciesId::Ghost));
  const uint32_t coins = e.state().coins;
  e.update({T0 + 100, 0});
  CHECK(e.feed({T0 + 100, 0}, FoodId::Crayfish) == FeedResult::Ok);  // locked & not in bag, fine in sandbox
  CHECK(e.feed({T0 + 101, 0}, FoodId::Apple) == FeedResult::Ok);     // no cooldown either
  CHECK(e.state().coins >= coins);
  e.setSandbox(false);
  CHECK(!ownsSkin(e.state(), SkinId::BossCat));
}

static void test_reactions() {
  PetEngine e;
  e.hatch({T0, 0});
  e.update({T0, 5000});
  // Tap frenzy escalates to dizzy, then angry.
  for (int i = 0; i < 12; ++i) e.onInput({InputKind::Touch}, {T0 + 1, uint32_t(10000 + i * 100)});
  CHECK(e.frame({T0 + 1, 11200}) == FrameId::Dizzy);
  for (int i = 12; i < 18; ++i) e.onInput({InputKind::Touch}, {T0 + 1, uint32_t(10000 + i * 100)});
  CHECK(e.frame({T0 + 1, 11800}) == FrameId::Angry);
  for (int i = 18; i < 23; ++i) e.onInput({InputKind::Touch}, {T0 + 1, uint32_t(10000 + i * 100)});
  CHECK(e.frame({T0 + 1, 12300}) == FrameId::Rage);
  // Poking a sleeping pet startles it.
  e.onInput({InputKind::Touch}, {T0 + 3600, 50000});
  CHECK(e.frame({T0 + 3600, 50100}) == FrameId::Shock);
  // Feeding when full -> speechless; giving up focus -> sad.
  PetState full = e.state();
  full.satiety = 100;
  full.lastUpdateUnix = T0 + 3600;
  PetEngine f;
  f.load(full, {T0 + 3600, 60000});
  CHECK(f.feed({T0 + 3600, 61000}, FoodId::RiceBall) == FeedResult::Full);
  CHECK(f.frame({T0 + 3600, 61100}) == FrameId::Speechless);
  f.focusStart({T0 + 3600, 62000});
  f.focusStop({T0 + 3700, 63000});
  CHECK(f.frame({T0 + 3700, 63100}) == FrameId::Sad);
  CHECK(testBit(f.state().expressionsSeen, static_cast<int>(FrameId::Dizzy)));
  // Visiting a new scene counts toward the travel achievement.
  f.setHomeScene(2);
  CHECK(testBit(f.state().scenesVisited, 2));
}

static void test_save_v2_migration() {
  // v0.2 stored ownership as 32-bit masks and had fewer decor slots.
  const char* v2 =
      "name=Old\nsaveVersion=2\nlevel=9\nskin=5\nownedSkins=63\nownedAccessories=7\n"
      "ownedDecorLo=4294967295\nownedDecorHi=3\ndecor=0,1,2\n";
  PetState s;
  CHECK(decodeSave(v2, s));
  CHECK(s.saveVersion == 3);
  CHECK(testBit(s.ownedSkins, 5) && !testBit(s.ownedSkins, 6));
  CHECK(testBit(s.ownedAccessories, 2) && !testBit(s.ownedAccessories, 3));
  CHECK(testBit(s.ownedDecor, 33) && !testBit(s.ownedDecor, 34));
  CHECK(s.decor[1] == 1);
  CHECK(s.decor[kDecorSlots - 1] == scenes::kSlots[kDecorSlots - 1].defaultDecor);  // new slot -> default
  CHECK(!s.sandboxDecided);
  Rules r;
  r.sandboxDefault = true;
  PetEngine e(r);
  e.load(s, {T0, 0});
  CHECK(e.sandbox());  // a test build turns sandbox on once
}

// ---------------------------------------------------------------- personality
static Rules calmRules() {
  Rules r;
  r.randomEventsPerHour = 0;  // deterministic
  r.utcOffsetSeconds = 0;     // T0 is 16:00 local: not bedtime
  return r;
}

static bool saidLine(PetEngine& e, LineId id, uint32_t* value = nullptr) {
  GameEvent ev;
  bool found = false;
  while (e.pollEvent(ev))
    if (ev.kind == GameEventKind::Say && (ev.value & 0xFF) == static_cast<uint32_t>(id)) {
      found = true;
      if (value) *value = ev.value >> 8;
    }
  return found;
}

static void test_calendar() {
  LocalDate d = localDate(T0, 0);  // 2025-12-09 16:00 UTC, a Tuesday
  CHECK(d.year == 2025 && d.month == 12 && d.day == 9 && d.hour == 16 && d.weekday == 2);
  d = localDate(T0, 8 * 3600);  // Beijing: past midnight
  CHECK(d.day == 10 && d.hour == 0 && d.weekday == 3);
  LocalDate x{2026, 2, 17, 2, 10, 0};
  CHECK(festivalOn(x, nullptr) == Festival::SpringFestival);
  x.day = 16;
  CHECK(festivalOn(x, nullptr) == Festival::SpringEve);
  x = LocalDate{2027, 12, 25, 6, 10, 0};
  CHECK(festivalOn(x, nullptr) == Festival::Christmas);
  x = LocalDate{2026, 9, 25, 5, 10, 0};
  CHECK(festivalOn(x, nullptr) == Festival::MidAutumn);
  const LocalDate born{2025, 6, 1, 0, 0, 0};
  x = LocalDate{2026, 6, 1, 1, 9, 0};
  CHECK(festivalOn(x, &born) == Festival::PetBirthday);
  x.year = 2025;
  CHECK(festivalOn(x, &born) == Festival::None);  // not on the hatch day itself
  char buf[96];
  formatLine(LineId::ColdOutside, static_cast<uint8_t>(int8_t(-3)), buf, sizeof(buf));
  CHECK(std::strstr(buf, "-3") != nullptr);
  formatLine(LineId::Craving, static_cast<uint32_t>(FoodId::Cheese), buf, sizeof(buf));
  CHECK(std::strstr(buf, items::kFoods[static_cast<int>(FoodId::Cheese)].nameZh) != nullptr);
}

static void test_traits() {
  PetEngine e(calmRules());
  e.hatch({T0, 0});
  const Traits base = speciesTraits(sprites::SpeciesId::Mochi);
  auto near = [](int a, int b) { return a - b <= 10 && b - a <= 10; };
  CHECK(near(e.traits().clingy, base.clingy) && near(e.traits().temper, base.temper));
  e.setSandbox(true);
  CHECK(e.equipSpecies(sprites::SpeciesId::RageFace));
  e.update({T0, 100});
  CHECK(e.traits().temper >= 85);  // temperament follows the species
}

static void test_mood_overwork_and_lonely() {
  Rules r = calmRules();
  PetEngine e(r);
  e.hatch({T0, 0});
  e.update({T0, 0});
  drain(e);
  // Owner types every 30 s for an hour without touching the pet.
  uint32_t ms = 1000;
  for (uint32_t t = 0; t <= 60 * 60; t += 30, ms += 30000) {
    e.onInput({InputKind::KeyDown}, {T0 + t, ms});
    e.update({T0 + t, ms + 10});
  }
  const Now n{T0 + 3600, ms};
  CHECK(e.workStretchMinutes(n) >= 59);
  CHECK(e.workMinutesToday(n) >= 59);
  CHECK(e.mood() == Mood::Worried);
  uint32_t mins = 0;
  CHECK(saidLine(e, LineId::TakeABreak, &mins) && mins >= 55);  // said when it became worried
  // A 6-minute break resets the stretch; still ignored -> lonely, then sulky.
  const uint32_t back = T0 + 3600 + 6 * 60;
  e.onInput({InputKind::KeyDown}, {back, ms + 400000});
  e.update({back, ms + 400010});
  CHECK(e.workStretchMinutes({back, ms + 400010}) == 0);
  CHECK(e.mood() == Mood::Sulky || e.mood() == Mood::Lonely);
}

static void test_sulk_and_forgive() {
  Rules r = calmRules();
  r.overworkMin = 1000;  // only test being ignored
  PetEngine e(r);
  e.hatch({T0, 0});
  uint32_t ms = 1000;
  for (uint32_t t = 0; t <= 2 * 3600; t += 60, ms += 60000) {
    e.onInput({InputKind::KeyDown}, {T0 + t, ms});
    e.update({T0 + t, ms + 10});
  }
  CHECK(e.mood() == Mood::Sulky);
  drain(e);
  // Clicks: "hmph" until forgiven.
  int clicks = 0;
  const uint32_t t = T0 + 2 * 3600;
  while (e.mood() == Mood::Sulky && clicks < 6) {
    e.onInput({InputKind::Touch}, {t, ms + 2000u * uint32_t(++clicks)});
  }
  CHECK(clicks >= 1 && clicks <= 4);
  CHECK(e.mood() != Mood::Sulky);
  CHECK(e.frame({t, ms + 2000u * uint32_t(clicks) + 100}) == FrameId::Love);
  CHECK(e.state().affection > 0);
}

static void test_gestures() {
  PetEngine e(calmRules());
  e.hatch({T0, 0});
  e.update({T0, 0});
  const uint16_t a0 = e.state().affection;
  // Long press: patting, then a hug after 3 s.
  e.onGesture({Gesture::LongPressStart}, {T0, 1000});
  for (uint16_t h = 1; h <= 35; ++h) e.onGesture({Gesture::LongPressHold, 0, h}, {T0, 1000u + h * 100u});
  CHECK(e.frame({T0, 4550}) == FrameId::Love);
  CHECK(e.bubble({T0, 4550}).id == Bubble::Heart);
  CHECK(e.state().affection > a0);
  e.onGesture({Gesture::LongPressEnd}, {T0, 4600});
  // Drag: dangling frame while held, dizzy after shaking.
  e.onGesture({Gesture::DragStart}, {T0, 8000});
  const FrameId held = e.frame({T0, 9000});
  CHECK(held == FrameId::Happy || held == FrameId::Sweat);
  e.onGesture({Gesture::DragShake, 0, 4}, {T0, 9100});
  e.onGesture({Gesture::DragEnd}, {T0, 9200});
  CHECK(e.frame({T0, 9300}) == FrameId::Dizzy);
  // Wheel tickles: laugh, then too much.
  for (int i = 0; i < 16; ++i) e.onGesture({Gesture::Tickle}, {T0, uint32_t(12000 + i * 100)});
  CHECK(e.frame({T0, 13600}) == FrameId::Dizzy);
  // Gaze: eyes follow the cursor when idle.
  e.onGesture({Gesture::Gaze, -1}, {T0, 20000});
  const FrameId g = e.frame({T0, 20100});
  CHECK(g == FrameId::LookLeft || g == FrameId::IdleBlink || g == FrameId::IdleOpen);
  // Double click: high five (or a lazy yawn).
  e.onInput({InputKind::Touch}, {T0, 30000});
  e.onGesture({Gesture::DoubleClick}, {T0, 30200});
  const FrameId dc = e.frame({T0, 30300});
  CHECK(dc == FrameId::Laugh || dc == FrameId::Yawn);
}

static void test_affection_cap_and_save() {
  Rules r = calmRules();
  r.dailyAffectionCap = 10;
  PetEngine e(r);
  e.hatch({T0, 0});
  for (int i = 0; i < 40; ++i) e.onInput({InputKind::Touch}, {T0, uint32_t(i * 3000)});
  CHECK(e.state().affection == 10);
  e.onInput({InputKind::Touch}, {T0 + 86400, 200000});
  CHECK(e.state().affection == 11);
  char buf[kSaveBufferSize];
  CHECK(encodeSave(e.state(), buf, sizeof(buf)) > 0);
  PetState back;
  CHECK(decodeSave(buf, back));
  CHECK(back.affection == 11);
}

static void test_greeting_and_festival() {
  Rules r = calmRules();
  r.utcOffsetSeconds = 8 * 3600;
  PetEngine e(r);
  // 2026-12-25 09:00 Beijing (01:00 UTC)
  const uint32_t xmas = 1798160400u;
  e.hatch({xmas - 86400 * 30, 0});
  drain(e);
  e.onInput({InputKind::KeyDown}, {xmas, 100});
  e.update({xmas, 200});
  CHECK(e.festivalToday() == Festival::Christmas);
  GameEvent ev;
  bool hi = false, fest = false;
  while (e.pollEvent(ev)) {
    if (ev.kind != GameEventKind::Say) continue;
    hi |= (ev.value & 0xFF) == static_cast<uint32_t>(LineId::MorningHi);
    fest |= (ev.value & 0xFF) == static_cast<uint32_t>(LineId::FestChristmas);
  }
  CHECK(hi && fest);
  // Only once a day.
  e.update({xmas + 600, 600000});
  CHECK(!saidLine(e, LineId::FestChristmas));
}

static void test_weather_and_activities() {
  PetEngine e(calmRules());
  e.hatch({T0, 0});
  WorldInfo w;
  w.weather = WeatherKind::Rain;
  w.temperatureC = 12;
  e.setWorld(w);
  e.onInput({InputKind::KeyDown}, {T0, 100});
  e.update({T0, 200});
  CHECK(e.mood() == Mood::Cozy);
  // Within a minute of quiet the pet starts doing its own thing.
  bool sawActivity = false;
  for (uint32_t ms = 1000; ms < 60000; ms += 250) {
    e.update({T0 + ms / 1000, ms});
    if (e.activityNameZh({T0 + ms / 1000, ms})) sawActivity = true;
  }
  CHECK(sawActivity);
  w.temperatureC = 35;
  w.weather = WeatherKind::Clear;
  e.setWorld(w);
  e.update({T0 + 61, 61000});
  e.update({T0 + 66, 66000});
  CHECK(e.mood() == Mood::Grumpy && e.moodReason() == MoodReason::HotDay);
  CountingCanvas c;
  drawBubble(c, BubbleView{Bubble::Heart, 0, 1}, 0, 0, 2);
  const int heart = c.calls;
  CHECK(heart > 10);
  drawBubble(c, BubbleView{Bubble::Food, 3, 0}, 0, 0, 2);
  CHECK(c.calls > heart);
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
  test_species_and_sandbox();
  test_reactions();
  test_save_v2_migration();
  test_calendar();
  test_traits();
  test_mood_overwork_and_lonely();
  test_sulk_and_forgive();
  test_gestures();
  test_affection_cap_and_save();
  test_greeting_and_festival();
  test_weather_and_activities();
  if (g_failures == 0) std::printf("all core tests passed\n");
  return g_failures == 0 ? 0 : 1;
}
