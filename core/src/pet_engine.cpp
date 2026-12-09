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
void setDecorBit(PetState& s, uint32_t i) { setDecorOwned(s, i); }
}  // namespace

void applyStarterDefaults(PetState& s) {
  for (int i = 0; i < kDecorSlots; ++i) s.decor[i] = scenes::kSlots[i].defaultDecor;
  setSkinOwned(s, static_cast<uint32_t>(sprites::SkinId::Mochi));
  s.ownedAccessories |= 1u;  // "None"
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
  grantFreeItems();
  unlock(AchievementId::HelloPetie);
  dirty_ = true;
}

void PetEngine::load(const PetState& state, const Now& now) {
  s_ = state;
  if (s_.level < 1) s_.level = 1;
  if (s_.lastUpdateUnix == 0 || s_.lastUpdateUnix > now.sec) s_.lastUpdateUnix = now.sec;
  applyElapsed(now.sec);
  grantFreeItems();
  // A focus phase that ended while we were off still counts.
  update(now);
}

void PetEngine::grantFreeItems() {
  for (int i = 0; i < static_cast<int>(sprites::SkinId::Count); ++i)
    if (sprites::kSkins[i].price == 0 && s_.level >= sprites::kSkins[i].level) setSkinOwned(s_, static_cast<uint32_t>(i));
  for (int i = 1; i < static_cast<int>(sprites::OverlayId::Count); ++i)
    if (sprites::kOverlays[i].price == 0 && s_.level >= sprites::kOverlays[i].level)
      s_.ownedAccessories |= 1u << i;
  for (int i = 0; i < static_cast<int>(scenes::DecorId::Count); ++i)
    if (scenes::kDecor[i].price == 0 && s_.level >= scenes::kDecor[i].level) setDecorBit(s_, i);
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
  applyElapsed(now.sec);
  if (focusPhase() != FocusPhase::Idle && !focusPaused() &&
      now.sec >= s_.phaseStartUnix + s_.phaseDurationSec)
    completePhase(now);
  checkAchievements(now);
  if (celebratePending_) {
    celebratePending_ = false;
    react(FrameId::Celebrate, rules_.celebrateMs, now);
  } else if (pendingReact_) {
    pendingReact_ = false;
    react(pendingFrame_, pendingMs_, now);
  }
}

void PetEngine::reactLater(FrameId f, uint32_t durationMs) {
  pendingReact_ = true;
  pendingFrame_ = f;
  pendingMs_ = durationMs;
}

bool PetEngine::spend(uint32_t price) {
  if (testMode_) return true;
  if (s_.coins < price) {
    reactLater(FrameId::Sweat, 1100);
    return false;
  }
  s_.coins -= price;
  return true;
}

bool PetEngine::sleeping(const Now& now) const {
  return focusPhase() == FocusPhase::Idle && now.sec >= s_.lastInteractionUnix + rules_.sleepAfterIdleSeconds;
}

void PetEngine::express(FrameId f, const Now& now) {
  if (f >= FrameId::Count) return;
  react(f, 1800, now);
  s_.lastInteractionUnix = now.sec;
  if (now.ms - lastExpressMs_ > 3000) {  // a little mood for playing together, not farmable
    s_.mood = clampAdd(s_.mood, 1);
    lastExpressMs_ = now.ms;
  }
  dirty_ = true;
}

// ---------------------------------------------------------------- interaction
void PetEngine::react(FrameId f, uint32_t durationMs, const Now& now) {
  reaction_ = f;
  reactionUntilMs_ = now.ms + durationMs;
}

void PetEngine::onInput(const InputEvent& ev, const Now& now) {
  const bool wasAsleep = sleeping(now);
  s_.lastInteractionUnix = now.sec;
  dirty_ = true;

  if (ev.kind == InputKind::Touch) {
    s_.totalPets++;
    addXp(rules_.touchXp);
    if (wasAsleep) {  // woken up
      react(FrameId::Surprised, 1000, now);
      return;
    }
    if (now.ms - tapWindowStartMs_ > 3000) {
      tapWindowStartMs_ = now.ms;
      tapsInWindow_ = 0;
    }
    ++tapsInWindow_;
    // Gentle taps make Petie happy; a tapping frenzy makes it dizzy, then mad.
    if (tapsInWindow_ >= 14) {
      react(FrameId::Rage, 1600, now);
      s_.mood = clampAdd(s_.mood, -2);
    } else if (tapsInWindow_ >= 10) {
      react(FrameId::Dizzy, 1400, now);
    } else if (tapsInWindow_ >= 7) {
      react(FrameId::Angry, 900, now);
    } else if (tapsInWindow_ >= 4) {
      react(FrameId::Love, 1400, now);
      s_.mood = clampAdd(s_.mood, 2);
    } else {
      react(tapsInWindow_ == 2 ? FrameId::Laugh : FrameId::Happy, 700, now);
      s_.mood = clampAdd(s_.mood, 1);
    }
    return;
  }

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
  react((patAccumMs_ / 1500) % 3 == 2 ? FrameId::Shy : FrameId::Pat, 400, now);
  if (patAccumMs_ >= 4500) {  // every 4.5 s of patting
    patAccumMs_ = 0;
    s_.mood = clampAdd(s_.mood, 2);
    s_.totalPets++;
    dirty_ = true;
  }
}

// ---------------------------------------------------------------- food & shop
bool PetEngine::foodUnlocked(items::FoodId f) const {
  return f < items::FoodId::Count && (testMode_ || s_.level >= items::kFoods[static_cast<int>(f)].level);
}

items::FoodId PetEngine::firstOwnedFood() const {
  for (int i = 0; i < kFoodCount; ++i)
    if (s_.food[i] > 0) return static_cast<items::FoodId>(i);
  return items::FoodId::Count;
}

FeedResult PetEngine::feed(const Now& now, items::FoodId f) {
  if (f >= items::FoodId::Count) return FeedResult::NoFood;
  if (s_.food[static_cast<int>(f)] == 0) {
    if (!testMode_) return FeedResult::NoFood;
    s_.food[static_cast<int>(f)] = 1;  // test mode: the fridge is never empty
  }
  if (!testMode_ && s_.lastFedUnix != 0 && now.sec < s_.lastFedUnix + rules_.feedCooldownSeconds) {
    react(FrameId::Pout, 1000, now);
    return FeedResult::Cooldown;
  }
  if (s_.satiety >= 100) {
    react(FrameId::Deadpan, 1200, now);
    return FeedResult::Full;
  }
  const items::Food& food = items::kFoods[static_cast<int>(f)];
  s_.food[static_cast<int>(f)]--;
  s_.satiety = clampAdd(s_.satiety, food.satiety);
  s_.mood = clampAdd(s_.mood, food.mood);
  s_.weightGrams += food.weightGrams;
  if (s_.weightGrams > rules_.maxWeightGrams) s_.weightGrams = rules_.maxWeightGrams;
  s_.lastFedUnix = now.sec;
  s_.lastInteractionUnix = now.sec;
  s_.totalFeeds++;
  s_.foodsTasted |= 1u << static_cast<int>(f);
  eatingFood_ = static_cast<int>(f);
  react(FrameId::Eat, rules_.eatMs, now);
  push(GameEventKind::Fed, static_cast<uint32_t>(f));
  addXp(food.xp);
  unlock(AchievementId::FirstBite);
  dirty_ = true;
  return FeedResult::Ok;
}

ShopResult PetEngine::buyFood(items::FoodId f, uint8_t count) {
  if (!foodUnlocked(f)) return ShopResult::Locked;
  const uint32_t cost = static_cast<uint32_t>(items::kFoods[static_cast<int>(f)].price) * count;
  if (!spend(cost)) return ShopResult::NotEnoughCoins;
  uint8_t& slot = s_.food[static_cast<int>(f)];
  slot = static_cast<uint8_t>(slot + count > 99 ? 99 : slot + count);
  dirty_ = true;
  return ShopResult::Ok;
}

// ---------------------------------------------------------------- wardrobe
bool PetEngine::skinUnlocked(sprites::SkinId k) const {
  return k < sprites::SkinId::Count && (testMode_ || s_.level >= sprites::kSkins[static_cast<int>(k)].level);
}
bool PetEngine::accessoryUnlocked(sprites::OverlayId a) const {
  return a < sprites::OverlayId::Count && (testMode_ || s_.level >= sprites::kOverlays[static_cast<int>(a)].level);
}

ShopResult PetEngine::buySkin(sprites::SkinId k) {
  if (!skinUnlocked(k)) return ShopResult::Locked;
  if (ownsSkin(s_, k)) return ShopResult::AlreadyOwned;
  if (!spend(sprites::kSkins[static_cast<int>(k)].price)) return ShopResult::NotEnoughCoins;
  setSkinOwned(s_, static_cast<uint32_t>(k));
  reactLater(FrameId::Starry, 1300);
  dirty_ = true;
  return ShopResult::Ok;
}

ShopResult PetEngine::buyAccessory(sprites::OverlayId a) {
  if (!accessoryUnlocked(a)) return ShopResult::Locked;
  if (ownsAccessory(s_, a)) return ShopResult::AlreadyOwned;
  if (!spend(sprites::kOverlays[static_cast<int>(a)].price)) return ShopResult::NotEnoughCoins;
  s_.ownedAccessories |= 1u << static_cast<int>(a);
  reactLater(FrameId::Starry, 1300);
  dirty_ = true;
  return ShopResult::Ok;
}

bool PetEngine::equipSkin(sprites::SkinId k) {
  if (k >= sprites::SkinId::Count || !ownsSkin(s_, k)) return false;
  s_.outfit.skin = k;
  dirty_ = true;
  return true;
}

bool PetEngine::toggleAccessory(sprites::OverlayId a) {
  if (a == sprites::OverlayId::None || a >= sprites::OverlayId::Count || !ownsAccessory(s_, a)) return false;
  sprites::OverlayId& slot = s_.outfit.slots[static_cast<int>(sprites::kOverlays[static_cast<int>(a)].slot)];
  slot = slot == a ? sprites::OverlayId::None : a;
  dirty_ = true;
  return true;
}

// ---------------------------------------------------------------- home
void PetEngine::setHomeScene(uint8_t scene) {
  if (scene >= static_cast<uint8_t>(scenes::SceneId::Count)) return;
  s_.homeScene = scene;
  dirty_ = true;
}

bool PetEngine::decorUnlocked(scenes::DecorId d) const {
  return d < scenes::DecorId::Count && (testMode_ || s_.level >= scenes::kDecor[static_cast<int>(d)].level);
}

ShopResult PetEngine::buyDecor(scenes::DecorId d) {
  if (!decorUnlocked(d)) return ShopResult::Locked;
  if (ownsDecor(s_, d)) return ShopResult::AlreadyOwned;
  if (!spend(scenes::kDecor[static_cast<int>(d)].price)) return ShopResult::NotEnoughCoins;
  setDecorBit(s_, static_cast<uint32_t>(d));
  reactLater(FrameId::Smug, 1200);
  dirty_ = true;
  return ShopResult::Ok;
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
  if (focusPhase() == FocusPhase::Focus) react(FrameId::Cry, 1500, now);  // gave up mid-focus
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
    return (now.ms / 900) % 4 == 3 ? FrameId::Sleepy : FrameId::Sleep;
  if (phase == FocusPhase::Idle && now.sec >= s_.lastInteractionUnix + rules_.sleepAfterIdleSeconds * 3 / 5 &&
      now.ms % 5000 < 2500)
    return FrameId::Sleepy;  // dozing off
  if (s_.satiety < 10) return (now.ms / 1500) % 2 ? FrameId::Cry : FrameId::Hungry;
  if (s_.satiety < rules_.hungryBelow) return now.ms % rules_.blinkEveryMs < rules_.blinkMs ? FrameId::IdleBlink : FrameId::Hungry;

  // Idle behaviours: every 6 s slot may start a short action; mood picks the repertoire.
  const uint32_t slot = now.ms / 6000, inSlot = now.ms % 6000;
  if (inSlot < 1300) {
    switch (hash32(slot) % 11) {
      case 0: return FrameId::LookLeft;
      case 1: return FrameId::LookRight;
      case 2: if (s_.mood >= 70) return FrameId::Happy; break;
      case 3: if (now.sec >= s_.lastInteractionUnix + 120) return FrameId::Yawn; break;
      case 4: if (s_.mood >= 60) return FrameId::Smug; break;
      case 5: if (s_.mood >= 75) return FrameId::Wink; break;
      case 6: if (s_.mood >= 85) return FrameId::Laugh; break;
      case 7: if (s_.mood < 40) return FrameId::Deadpan; break;
      case 8: if (s_.mood < 30) return FrameId::Pout; break;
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
