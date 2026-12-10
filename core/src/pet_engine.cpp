#include "pixelpetie/pet_engine.h"

#include <cstring>

namespace pixelpetie {

using sprites::FrameId;

namespace {
uint8_t clampAdd(uint8_t v, int delta) {
  const int r = static_cast<int>(v) + delta;
  return static_cast<uint8_t>(r < 0 ? 0 : (r > 100 ? 100 : r));
}
uint32_t hash32(uint32_t x) {
  x ^= x >> 16;
  x *= 0x7feb352dU;
  x ^= x >> 15;
  x *= 0x846ca68bU;
  x ^= x >> 16;
  return x;
}
// Favourite food per species (same order as sprites::SpeciesId).
items::FoodId favoriteOf(sprites::SpeciesId sp) {
  using F = items::FoodId;
  using S = sprites::SpeciesId;
  switch (sp) {
    case S::Mochi: return F::Dango;
    case S::Daifuku: return F::Cake;
    case S::Sakuramochi: return F::Dango;
    case S::Cat: return F::DriedFish;
    case S::Dog: return F::BoneBiscuit;
    case S::Mouse: return F::Cheese;
    case S::Bunny: return F::Carrot;
    case S::Frog: return F::Honey;
    case S::Penguin: return F::DriedFish;
    case S::Duck: return F::RiceBall;
    case S::Ghost: return F::Milk;
    case S::OfficeCat: return F::BubbleTea;
    case S::LazyBear: return F::Honey;
    case S::RageFace: return F::SpicyStrip;
    case S::Jinx: return F::Dumpling;
    case S::SillyBean: return F::Crayfish;
    default: return F::RiceBall;
  }
}
}  // namespace

void applyStarterDefaults(PetState& s) {
  for (int i = 0; i < kDecorSlots; ++i) s.decor[i] = scenes::kSlots[i].defaultDecor;
  setBit(s.ownedSkins, static_cast<int>(sprites::SkinId::Mochi));
  setBit(s.ownedAccessories, 0);  // "None"
  setBit(s.speciesTried, static_cast<int>(sprites::SpeciesId::Mochi));
  setBit(s.scenesVisited, 0);
}

// ---------------------------------------------------------------- lifecycle
void PetEngine::hatch(const Now& now, const char* name) {
  s_ = PetState{};
  std::strncpy(s_.name, name, sizeof(s_.name) - 1);
  s_.name[sizeof(s_.name) - 1] = '\0';
  s_.bornAt = now.sec;
  s_.lastUpdateUnix = now.sec;
  s_.lastInteractionUnix = now.sec;
  applyStarterDefaults(s_);
  s_.sandbox = rules_.sandboxDefault ? 1 : 0;
  s_.sandboxDecided = 1;
  grantFreeItems();
  unlock(AchievementId::HelloPetie);
  greetPending_ = true;
  initPersonality(now);
  dirty_ = true;
}

void PetEngine::load(const PetState& state, const Now& now) {
  s_ = state;
  if (s_.level < 1) s_.level = 1;
  if (s_.lastUpdateUnix == 0 || s_.lastUpdateUnix > now.sec) s_.lastUpdateUnix = now.sec;
  if (!s_.sandboxDecided) {  // first boot of a build with a sandbox default
    s_.sandbox = rules_.sandboxDefault ? 1 : 0;
    s_.sandboxDecided = 1;
    dirty_ = true;
  }
  // Coming back after a while: say hello.
  greetPending_ = now.sec >= s_.lastInteractionUnix + 3600u;
  initPersonality(now);
  applyElapsed(now.sec);
  grantFreeItems();
  // A focus phase that ended while we were off still counts.
  update(now);
}

void PetEngine::grantFreeItems() {
  for (int i = 0; i < static_cast<int>(sprites::SkinId::Count); ++i)
    if (sprites::kSkins[i].price == 0 && s_.level >= sprites::kSkins[i].level) setBit(s_.ownedSkins, i);
  for (int i = 1; i < static_cast<int>(sprites::OverlayId::Count); ++i)
    if (sprites::kOverlays[i].price == 0 && s_.level >= sprites::kOverlays[i].level) setBit(s_.ownedAccessories, i);
  for (int i = 0; i < static_cast<int>(scenes::DecorId::Count); ++i)
    if (scenes::kDecor[i].price == 0 && s_.level >= scenes::kDecor[i].level) setBit(s_.ownedDecor, i);
}

uint32_t PetEngine::dayIndex(uint32_t unixSec) const {
  const int64_t local = static_cast<int64_t>(unixSec) + rules_.utcOffsetSeconds;
  return local > 0 ? static_cast<uint32_t>(local / 86400) : 0u;
}

void PetEngine::applyElapsed(uint32_t nowUnix) {
  if (nowUnix <= s_.lastUpdateUnix) return;
  const uint32_t ticks = (nowUnix - s_.lastUpdateUnix) / rules_.satietyDecaySeconds;
  if (ticks == 0) return;
  s_.lastUpdateUnix += ticks * rules_.satietyDecaySeconds;

  const uint32_t fromFood = ticks < s_.satiety ? ticks : s_.satiety;
  s_.satiety = static_cast<uint8_t>(s_.satiety - fromFood);
  const uint32_t starving = ticks - fromFood;
  if (starving > 0) {
    const uint32_t loss = starving * rules_.starveWeightLossGrams;
    const uint32_t room = s_.weightGrams > rules_.minWeightGrams ? s_.weightGrams - rules_.minWeightGrams : 0;
    s_.weightGrams -= loss < room ? loss : room;
  }
  const int target = s_.satiety >= 30 ? 70 : 30;
  const int step = static_cast<int>(ticks > 20 ? 20 : ticks);
  if (s_.mood > target) s_.mood = clampAdd(s_.mood, -(step < s_.mood - target ? step : s_.mood - target));
  else if (s_.mood < target) s_.mood = clampAdd(s_.mood, step < target - s_.mood ? step : target - s_.mood);
  dirty_ = true;
}

void PetEngine::update(const Now& now) {
  clockMs_ = now.ms;
  applyElapsed(now.sec);
  if (greetPending_) {
    greetPending_ = false;
    react(FrameId::Wave, 1800, now);
  }
  if (celebrateAfterEat_ && now.ms >= reactionUntilMs_) {
    celebrateAfterEat_ = false;
    react(FrameId::Love, 1400, now);
  }
  if (focusPhase() != FocusPhase::Idle && !focusPaused() &&
      now.sec >= s_.phaseStartUnix + s_.phaseDurationSec)
    completePhase(now);
  checkAchievements(now);
  tickPersonality(now);
  if (celebratePending_) {
    celebratePending_ = false;
    react(FrameId::Celebrate, rules_.celebrateMs, now);
  }
}

// ---------------------------------------------------------------- interaction
void PetEngine::react(FrameId f, uint32_t durationMs, const Now& now) {
  clockMs_ = now.ms;
  react(f, durationMs);
}

void PetEngine::react(FrameId f, uint32_t durationMs) {
  reaction_ = f;
  reactionUntilMs_ = clockMs_ + durationMs;
  const int bit = static_cast<int>(f);
  if (!testBit(s_.expressionsSeen, bit)) {
    setBit(s_.expressionsSeen, bit);
    dirty_ = true;
  }
}

void PetEngine::reactShop(ShopResult r) {
  switch (r) {
    case ShopResult::Ok: react(FrameId::Starry, 1400); break;
    case ShopResult::NotEnoughCoins: react(FrameId::Sad, 1400); break;
    case ShopResult::Locked: react(FrameId::Speechless, 1400); break;
    default: break;
  }
}

void PetEngine::playExpression(FrameId f, const Now& now, uint32_t durationMs) {
  if (f >= FrameId::Count) return;
  s_.lastInteractionUnix = now.sec;
  react(f, durationMs, now);
}

void PetEngine::setSandbox(bool on) {
  s_.sandbox = on ? 1 : 0;
  s_.sandboxDecided = 1;
  dirty_ = true;
}

void PetEngine::onInput(const InputEvent& ev, const Now& now) {
  clockMs_ = now.ms;
  const bool wasAsleep = focusPhase() == FocusPhase::Idle &&
                         now.sec >= s_.lastInteractionUnix + rules_.sleepAfterIdleSeconds;
  s_.lastInteractionUnix = now.sec;
  dirty_ = true;

  if (ev.kind == InputKind::Touch) {
    activity_ = 0xFF;  // touching the pet interrupts its own business
    s_.totalPets++;
    s_.mood = clampAdd(s_.mood, 1);
    addXp(rules_.touchXp);
    const Mood before = mood_;
    attention(now, 1);
    if (wasAsleep) {  // poked awake
      tapsInWindow_ = 0;
      react(FrameId::Shock, 900, now);
      return;
    }
    // Sulking: a few clicks of "hmph" before it forgives you.
    if (sulkForgiveLeft_ > 0) {
      if (--sulkForgiveLeft_ > 0) {
        react(FrameId::Pout, 900, now);
        showBubble(Bubble::Anger, 900);
        if (now.ms >= lineCooldownMs_[static_cast<int>(LineId::SulkHmph)]) {
          lineCooldownMs_[static_cast<int>(LineId::SulkHmph)] = now.ms + 20000;
          say(LineId::SulkHmph);
        }
      } else {
        react(FrameId::Love, 1500, now);
        showBubble(Bubble::Heart, 1500);
        say(LineId::SulkForgive);
        wasSulky_ = false;
        attention(now, 3);
        evaluateMood(now);
      }
      tapsInWindow_ = 0;
      return;
    }
    if (before == Mood::Lonely || before == Mood::Bored) {  // finally!
      react(FrameId::Love, 1400, now);
      showBubble(Bubble::Heart, 1400);
      say(LineId::MissedYou);
      wasSulky_ = false;
      evaluateMood(now);
      tapsInWindow_ = 0;
      return;
    }
    // Taps close together escalate: happy -> love -> dizzy -> angry.
    if (now.ms - tapWindowStartMs_ > 1500 || tapsInWindow_ == 0) {
      tapWindowStartMs_ = now.ms;
      tapsInWindow_ = 0;
    } else {
      tapWindowStartMs_ = now.ms;  // window slides while tapping continues
    }
    const uint8_t n = ++tapsInWindow_;
    if (n >= 22) {
      react(FrameId::Rage, 1800, now);
    } else if (n >= 16) {
      react(FrameId::Angry, 1500, now);
    } else if (n >= 10) {
      react(FrameId::Dizzy, 1300, now);
    } else if (n >= 5) {
      react(FrameId::Love, 1600, now);
      s_.mood = clampAdd(s_.mood, 3);
    } else {
      static constexpr FrameId kSingle[] = {FrameId::Happy, FrameId::Laugh, FrameId::Happy, FrameId::Shy};
      const FrameId f = s_.mood < 30 ? FrameId::Sad : kSingle[(s_.totalPets + n) % 4];
      react(f, 800, now);
    }
    return;
  }

  // Typing burst: more than 12 inputs in a second makes Petie sweat.
  if (now.ms - burstStartMs_ > 1000) {
    burstStartMs_ = now.ms;
    burstInputs_ = 0;
  }
  if (++burstInputs_ > 12 && now.ms >= burstCooldownUntilMs_) {
    burstCooldownUntilMs_ = now.ms + 8000;
    react(FrameId::Sweat, 700, now);
  }

  onOwnerActive(now);

  s_.totalInputs++;
  bool left;
  switch (ev.side) {
    case InputSide::Left: left = true; break;
    case InputSide::Right: left = false; break;
    default: left = nextPawLeft_; nextPawLeft_ = !nextPawLeft_; break;
  }
  lastPawLeft_ = left;
  pawDownUntilMs_ = now.ms + rules_.pawDownMs;

  const uint32_t day = dayIndex(now.sec);
  if (day != s_.inputXpDay) {
    s_.inputXpDay = day;
    s_.inputXpToday = 0;
  }
  if (++s_.inputRemainder >= rules_.inputsPerXp) {
    s_.inputRemainder = 0;
    if (s_.inputXpToday < rules_.dailyInputXpCap) {
      s_.inputXpToday++;
      addXp(1);
    }
  }
}

void PetEngine::onPat(const Now& now) {
  if (now.ms - lastPatMs_ < 200) patAccumMs_ += now.ms - lastPatMs_;
  lastPatMs_ = now.ms;
  s_.lastInteractionUnix = now.sec;
  // Long, continuous patting turns into shyness for a moment.
  react(patAccumMs_ > 1400 ? FrameId::Shy : FrameId::Pat, 400, now);
  if (patAccumMs_ >= 2000) {  // every 2 s of patting
    patAccumMs_ = 0;
    s_.mood = clampAdd(s_.mood, 2);
    s_.totalPets++;
    attention(now, 1);
    dirty_ = true;
  }
}

// ---------------------------------------------------------------- food & shop
bool PetEngine::foodUnlocked(items::FoodId f) const {
  return f < items::FoodId::Count && (sandbox() || s_.level >= items::kFoods[static_cast<int>(f)].level);
}

items::FoodId PetEngine::firstOwnedFood() const {
  for (int i = 0; i < kFoodCount; ++i)
    if (s_.food[i] > 0) return static_cast<items::FoodId>(i);
  return items::FoodId::Count;
}

items::FoodId PetEngine::favoriteFood() const { return favoriteOf(species()); }

FeedResult PetEngine::feed(const Now& now, items::FoodId f) {
  clockMs_ = now.ms;
  if (f >= items::FoodId::Count || (!sandbox() && s_.food[static_cast<int>(f)] == 0)) {
    react(FrameId::Sad, 1000, now);
    return FeedResult::NoFood;
  }
  if (s_.lastFedUnix != 0 && now.sec < s_.lastFedUnix + rules_.feedCooldownSeconds && !sandbox()) {
    react(FrameId::Pout, 1000, now);
    return FeedResult::Cooldown;
  }
  if (s_.satiety >= 100) {
    react(FrameId::Speechless, 1200, now);
    return FeedResult::Full;
  }
  const items::Food& food = items::kFoods[static_cast<int>(f)];
  const bool favourite = f == favoriteFood();
  if (!sandbox()) s_.food[static_cast<int>(f)]--;
  s_.satiety = clampAdd(s_.satiety, food.satiety);
  s_.mood = clampAdd(s_.mood, food.mood + (favourite ? 10 : 0));
  s_.weightGrams += food.weightGrams;
  if (s_.weightGrams > rules_.maxWeightGrams) s_.weightGrams = rules_.maxWeightGrams;
  s_.lastFedUnix = now.sec;
  s_.lastInteractionUnix = now.sec;
  s_.totalFeeds++;
  s_.foodsTasted |= 1u << static_cast<int>(f);
  eatingFood_ = static_cast<int>(f);
  react(FrameId::Eat, rules_.eatMs, now);
  if (favourite) celebrateAfterEat_ = true;
  attention(now, favourite ? 4 : 2);
  if (cravingUntilSec_ > now.sec && static_cast<uint8_t>(f) == cravingFood_) {
    cravingUntilSec_ = 0;
    s_.mood = clampAdd(s_.mood, 8);
    attention(now, 3);
    say(LineId::CravingMet);
  }
  activity_ = 0xFF;
  push(GameEventKind::Fed, static_cast<uint32_t>(f));
  addXp(food.xp);
  unlock(AchievementId::FirstBite);
  dirty_ = true;
  return FeedResult::Ok;
}

ShopResult PetEngine::buyFood(items::FoodId f, uint8_t count) {
  if (!foodUnlocked(f)) return reactShop(ShopResult::Locked), ShopResult::Locked;
  const uint32_t cost = sandbox() ? 0 : static_cast<uint32_t>(items::kFoods[static_cast<int>(f)].price) * count;
  if (s_.coins < cost) return reactShop(ShopResult::NotEnoughCoins), ShopResult::NotEnoughCoins;
  uint8_t& slot = s_.food[static_cast<int>(f)];
  slot = static_cast<uint8_t>(slot + count > 99 ? 99 : slot + count);
  s_.coins -= cost;
  dirty_ = true;
  return ShopResult::Ok;
}

// ---------------------------------------------------------------- wardrobe
bool PetEngine::skinUnlocked(sprites::SkinId k) const {
  return k < sprites::SkinId::Count && (sandbox() || s_.level >= sprites::kSkins[static_cast<int>(k)].level);
}
bool PetEngine::accessoryUnlocked(sprites::OverlayId a) const {
  return a < sprites::OverlayId::Count && (sandbox() || s_.level >= sprites::kOverlays[static_cast<int>(a)].level);
}

ShopResult PetEngine::buySkin(sprites::SkinId k) {
  ShopResult r = ShopResult::Ok;
  if (!skinUnlocked(k)) r = ShopResult::Locked;
  else if (ownsSkin(s_, k)) return ShopResult::AlreadyOwned;
  else if (s_.coins < sprites::kSkins[static_cast<int>(k)].price) r = ShopResult::NotEnoughCoins;
  if (r == ShopResult::Ok) {
    s_.coins -= sprites::kSkins[static_cast<int>(k)].price;
    setBit(s_.ownedSkins, static_cast<int>(k));
    dirty_ = true;
  }
  reactShop(r);
  return r;
}

ShopResult PetEngine::buyAccessory(sprites::OverlayId a) {
  ShopResult r = ShopResult::Ok;
  if (!accessoryUnlocked(a)) r = ShopResult::Locked;
  else if (ownsAccessory(s_, a)) return ShopResult::AlreadyOwned;
  else if (s_.coins < sprites::kOverlays[static_cast<int>(a)].price) r = ShopResult::NotEnoughCoins;
  if (r == ShopResult::Ok) {
    s_.coins -= sprites::kOverlays[static_cast<int>(a)].price;
    setBit(s_.ownedAccessories, static_cast<int>(a));
    dirty_ = true;
  }
  reactShop(r);
  return r;
}

bool PetEngine::equipSkin(sprites::SkinId k) {
  if (k >= sprites::SkinId::Count || !ownsSkin(s_, k)) return false;
  const bool newSpecies = speciesOf(k) != species();
  s_.outfit.skin = k;
  setBit(s_.speciesTried, static_cast<int>(speciesOf(k)));
  react(newSpecies ? FrameId::Wave : FrameId::Wink, 1400);
  dirty_ = true;
  return true;
}

bool PetEngine::equipSpecies(sprites::SpeciesId sp) {
  if (sp >= sprites::SpeciesId::Count) return false;
  if (sp == species()) return true;
  const sprites::Species& info = sprites::kSpecies[static_cast<int>(sp)];
  for (int i = 0; i < info.skinCount; ++i) {
    const auto k = static_cast<sprites::SkinId>(static_cast<int>(info.firstSkin) + i);
    if (ownsSkin(s_, k)) return equipSkin(k);
  }
  return false;
}

bool PetEngine::toggleAccessory(sprites::OverlayId a) {
  if (a == sprites::OverlayId::None || a >= sprites::OverlayId::Count || !ownsAccessory(s_, a)) return false;
  sprites::OverlayId& slot = s_.outfit.slots[static_cast<int>(sprites::kOverlays[static_cast<int>(a)].slot)];
  slot = slot == a ? sprites::OverlayId::None : a;
  if (slot == a) react(FrameId::Smug, 1200);
  dirty_ = true;
  return true;
}

// ---------------------------------------------------------------- home
void PetEngine::setHomeScene(uint8_t scene) {
  if (scene >= static_cast<uint8_t>(scenes::SceneId::Count)) return;
  if (scene != s_.homeScene) react(FrameId::LookLeft, 900);
  s_.homeScene = scene;
  if (!testBit(s_.scenesVisited, scene)) {
    setBit(s_.scenesVisited, scene);
    react(FrameId::Shock, 900);  // a new place!
  }
  dirty_ = true;
}

bool PetEngine::decorUnlocked(scenes::DecorId d) const {
  return d < scenes::DecorId::Count && (sandbox() || s_.level >= scenes::kDecor[static_cast<int>(d)].level);
}

ShopResult PetEngine::buyDecor(scenes::DecorId d) {
  ShopResult r = ShopResult::Ok;
  if (!decorUnlocked(d)) r = ShopResult::Locked;
  else if (ownsDecor(s_, d)) return ShopResult::AlreadyOwned;
  else if (s_.coins < scenes::kDecor[static_cast<int>(d)].price) r = ShopResult::NotEnoughCoins;
  if (r == ShopResult::Ok) {
    s_.coins -= scenes::kDecor[static_cast<int>(d)].price;
    setBit(s_.ownedDecor, static_cast<int>(d));
    dirty_ = true;
  }
  reactShop(r);
  return r;
}

bool PetEngine::placeDecor(scenes::SlotId slot, uint8_t decor) {
  if (slot >= scenes::SlotId::Count) return false;
  if (decor != scenes::kNoDecor) {
    const auto id = static_cast<scenes::DecorId>(decor);
    if (id >= scenes::DecorId::Count || !ownsDecor(s_, id)) return false;
    if (scenes::kDecor[decor].kind != scenes::kSlots[static_cast<int>(slot)].kind) return false;
  }
  uint8_t& cur = s_.decor[static_cast<int>(slot)];
  if (cur == decor) return true;
  cur = decor;
  s_.decorChanges++;
  dirty_ = true;
  return true;
}

// ---------------------------------------------------------------- focus
void PetEngine::startPhase(FocusPhase phase, uint32_t minutes, const Now& now) {
  s_.focusPhase = static_cast<uint8_t>(phase);
  s_.focusPaused = 0;
  s_.phaseStartUnix = now.sec;
  s_.phaseDurationSec = minutes * 60u;
  s_.lastInteractionUnix = now.sec;
  dirty_ = true;
}

void PetEngine::focusStart(const Now& now) {
  if (focusPhase() == FocusPhase::Focus) return;
  startPhase(FocusPhase::Focus, s_.focusLengthMin, now);
  react(FrameId::Wave, 1000, now);
}

void PetEngine::focusPause(const Now& now) {
  if (focusPhase() == FocusPhase::Idle || focusPaused()) return;
  s_.pausedRemainingSec = focusRemaining(now);
  s_.focusPaused = 1;
  dirty_ = true;
}

void PetEngine::focusResume(const Now& now) {
  if (!focusPaused()) return;
  // Shift the start so that the remaining time is preserved.
  s_.phaseStartUnix = now.sec + s_.pausedRemainingSec - s_.phaseDurationSec;
  s_.focusPaused = 0;
  dirty_ = true;
}

void PetEngine::focusSkip(const Now& now) {
  switch (focusPhase()) {
    case FocusPhase::Focus: {
      // Skipping focus: go to a short break, no reward.
      startPhase(FocusPhase::ShortBreak, s_.shortBreakMin, now);
      react(FrameId::Sweat, 1200, now);
      break;
    }
    case FocusPhase::ShortBreak:
    case FocusPhase::LongBreak:
      s_.focusPhase = static_cast<uint8_t>(FocusPhase::Idle);
      s_.focusPaused = 0;
      dirty_ = true;
      break;
    default: break;
  }
}

void PetEngine::focusStop(const Now& now) {
  if (focusPhase() == FocusPhase::Focus) react(FrameId::Sad, 1500, now);  // gave up mid-focus
  s_.focusPhase = static_cast<uint8_t>(FocusPhase::Idle);
  s_.focusPaused = 0;
  dirty_ = true;
}

void PetEngine::setFocusLength(uint8_t minutes) {
  if (minutes >= 1 && minutes <= 120) {
    s_.focusLengthMin = minutes;
    dirty_ = true;
  }
}

void PetEngine::setDailyGoal(uint16_t minutes) {
  if (minutes >= 10 && minutes <= 600) {
    s_.dailyGoalMin = minutes;
    dirty_ = true;
  }
}

uint32_t PetEngine::focusRemaining(const Now& now) const {
  if (focusPhase() == FocusPhase::Idle) return 0;
  if (focusPaused()) return s_.pausedRemainingSec;
  const uint32_t end = s_.phaseStartUnix + s_.phaseDurationSec;
  return now.sec >= end ? 0 : end - now.sec;
}

uint16_t PetEngine::focusMinutesToday(const Now& now) const {
  return s_.focusDay == dayIndex(now.sec) ? s_.focusMinutesToday : 0;
}

void PetEngine::completePhase(const Now& now) {
  const FocusPhase phase = focusPhase();
  // Completion time is the scheduled end, even if we only notice later.
  const Now end{s_.phaseStartUnix + s_.phaseDurationSec, now.ms};
  if (phase != FocusPhase::Focus) {
    s_.focusPhase = static_cast<uint8_t>(FocusPhase::Idle);
    react(FrameId::Wave, 1500, now);
    push(GameEventKind::BreakCompleted, 0);
    dirty_ = true;
    return;
  }
  const uint32_t minutes = s_.phaseDurationSec / 60u;
  const uint32_t day = dayIndex(end.sec);
  if (s_.focusDay != day) {
    s_.focusDay = day;
    s_.focusMinutesToday = 0;
  }
  s_.focusMinutesToday = static_cast<uint16_t>(s_.focusMinutesToday + minutes);
  if (s_.lastSessionDay + 1 == day) s_.streakDays++;
  else if (s_.lastSessionDay != day) s_.streakDays = 1;
  s_.lastSessionDay = day;
  if (s_.streakDays > s_.bestStreak) s_.bestStreak = s_.streakDays;

  s_.focusSessions++;
  s_.focusMinutes += minutes;
  s_.mood = clampAdd(s_.mood, 10);
  push(GameEventKind::FocusCompleted, minutes);
  addXp(minutes * rules_.focusXpPerMinute);
  addCoins(minutes * rules_.focusCoinsPerMinute + rules_.focusSessionBonusCoins);
  if (minutes >= 25) unlock(AchievementId::DeepFocus);
  attention(now, 3);
  react(FrameId::Celebrate, rules_.celebrateMs, now);

  if (++s_.cycleProgress >= s_.cycleLength) {
    s_.cycleProgress = 0;
    unlock(AchievementId::PomodoroSet);
    startPhase(FocusPhase::LongBreak, s_.longBreakMin, end);
  } else {
    startPhase(FocusPhase::ShortBreak, s_.shortBreakMin, end);
  }
}

// ---------------------------------------------------------------- animation
sprites::FrameId PetEngine::frame(const Now& now) const {
  if (now.ms < reactionUntilMs_) return reaction_;
  if (now.ms < pawDownUntilMs_) return lastPawLeft_ ? FrameId::TapLeft : FrameId::TapRight;

  const FocusPhase phase = focusPhase();
  if (phase == FocusPhase::Focus && !focusPaused())
    return (now.ms / 280) % 2 ? FrameId::WorkLeft : FrameId::WorkRight;
  if ((phase == FocusPhase::ShortBreak || phase == FocusPhase::LongBreak) && now.ms % 8000 < 1500)
    return FrameId::Yawn;
  if (phase == FocusPhase::Idle && now.sec >= s_.lastInteractionUnix + rules_.sleepAfterIdleSeconds)
    return FrameId::Sleep;
  if (dragging_) return traits_.playful >= 60 ? FrameId::Happy : FrameId::Sweat;  // dangling in the air
  // Minding its own business.
  bool busy = false;
  const FrameId act = activityFrame(now, busy);
  if (busy) return act;
  // Eyes follow the cursor for a moment.
  if (now.ms < gazeUntilMs_ && gazeDir_ != 0) {
    if (now.ms % rules_.blinkEveryMs < rules_.blinkMs) return FrameId::IdleBlink;
    return gazeDir_ < 0 ? FrameId::LookLeft : FrameId::LookRight;
  }
  // Dozing off during the last 40% before sleep.
  if (phase == FocusPhase::Idle &&
      now.sec >= s_.lastInteractionUnix + rules_.sleepAfterIdleSeconds * 3 / 5 && now.ms % 9000 < 4000)
    return FrameId::Sleepy;
  const uint32_t slot = now.ms / 6000, inSlot = now.ms % 6000;
  if (s_.satiety < 10 && inSlot < 1500 && hash32(slot) % 3 == 0) return FrameId::Cry;
  if (s_.satiety < rules_.hungryBelow) return now.ms % rules_.blinkEveryMs < rules_.blinkMs ? FrameId::IdleBlink : FrameId::Hungry;

  // Idle behaviours: every 6 s slot may start a short action.
  if (inSlot < 1300) {
    switch (hash32(slot) % 10) {
      case 0: return FrameId::LookLeft;
      case 1: return FrameId::LookRight;
      case 2: if (s_.mood >= 70) return FrameId::Happy; break;
      case 3: if (now.sec >= s_.lastInteractionUnix + 120) return FrameId::Yawn; break;
      case 4: if (s_.mood < 30) return (slot & 1) ? FrameId::Sad : FrameId::Pout; break;
      case 5: if (s_.mood >= 90) return (slot & 1) ? FrameId::Smug : FrameId::Wink; break;
      case 6: if (now.sec >= s_.lastInteractionUnix + 600) return FrameId::Speechless; break;
      default: break;
    }
  }
  if (now.ms % rules_.blinkEveryMs < rules_.blinkMs) return FrameId::IdleBlink;
  return FrameId::IdleOpen;
}

int PetEngine::eatingFood(const Now& now) const {
  return (reaction_ == FrameId::Eat && now.ms < reactionUntilMs_) ? eatingFood_ : -1;
}

// ---------------------------------------------------------------- rewards
void PetEngine::addXp(uint32_t amount) {
  if (amount == 0 || s_.level >= kMaxLevel) return;
  s_.totalXp += amount;
  s_.xp += amount;
  while (s_.level < kMaxLevel && s_.xp >= xpToNextLevel(s_.level)) {
    s_.xp -= xpToNextLevel(s_.level);
    s_.level++;
    push(GameEventKind::LevelUp, s_.level);
    celebratePending_ = true;
    addCoins(rules_.levelUpCoins);
    grantFreeItems();
  }
  if (s_.level >= kMaxLevel) s_.xp = 0;
  dirty_ = true;
}

void PetEngine::addCoins(uint32_t amount) {
  if (amount == 0) return;
  s_.coins += amount;
  s_.coinsEarned += amount;
  push(GameEventKind::CoinsEarned, amount);
  dirty_ = true;
}

void PetEngine::unlock(AchievementId id) {
  const uint32_t bit = 1u << static_cast<uint8_t>(id);
  if (s_.achievements & bit) return;
  s_.achievements |= bit;
  push(GameEventKind::AchievementUnlocked, static_cast<uint32_t>(id));
  addCoins(achievementInfo(id).rewardCoins);
  dirty_ = true;
}

void PetEngine::checkAchievements(const Now& now) {
  const uint32_t before = s_.achievements;
  for (int i = 0; i < static_cast<int>(AchievementId::Count); ++i) {
    const auto id = static_cast<AchievementId>(i);
    if (hasAchievement(s_, id)) continue;
    // Event-driven ones are unlocked where they happen.
    if (id == AchievementId::DeepFocus || id == AchievementId::PomodoroSet || id == AchievementId::HelloPetie)
      continue;
    const Progress p = achievementProgress(s_, id, now.sec);
    if (p.current >= p.target) unlock(id);
  }
  if (s_.achievements != before) react(FrameId::Celebrate, rules_.celebrateMs, now);
}

void PetEngine::push(GameEventKind kind, uint32_t value) {
  if (qLen_ == kQueueSize) {  // drop oldest
    qHead_ = (qHead_ + 1) % kQueueSize;
    qLen_--;
  }
  queue_[(qHead_ + qLen_) % kQueueSize] = GameEvent{kind, value};
  qLen_++;
}

bool PetEngine::pollEvent(GameEvent& out) {
  if (qLen_ == 0) return false;
  out = queue_[qHead_];
  qHead_ = (qHead_ + 1) % kQueueSize;
  qLen_--;
  return true;
}

}  // namespace pixelpetie
