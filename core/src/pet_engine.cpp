#include "pixelpetie/pet_engine.h"

#include <cstring>

namespace pixelpetie {

namespace {
uint8_t clampAdd(uint8_t v, int delta) {
  int r = static_cast<int>(v) + delta;
  return static_cast<uint8_t>(r < 0 ? 0 : (r > 100 ? 100 : r));
}
}  // namespace

void PetEngine::hatch(const Now& now, const char* name) {
  s_ = PetState{};
  std::strncpy(s_.name, name, sizeof(s_.name) - 1);
  s_.name[sizeof(s_.name) - 1] = '\0';
  s_.bornAt = now.sec;
  s_.lastUpdateUnix = now.sec;
  s_.lastInteractionUnix = now.sec;
  focus_.cancel();
  unlock(AchievementId::HelloPetie);
  dirty_ = true;
}

void PetEngine::load(const PetState& state, const Now& now) {
  s_ = state;
  if (s_.level < 1) s_.level = 1;
  if (s_.lastUpdateUnix == 0 || s_.lastUpdateUnix > now.sec) s_.lastUpdateUnix = now.sec;
  applyElapsed(now.sec);
  checkAchievements(now);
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
    const uint32_t room = s_.weightGrams - rules_.minWeightGrams;
    s_.weightGrams -= loss < room ? loss : room;
  }
  // Mood drifts toward how well fed the pet is.
  const int target = s_.satiety >= 30 ? 70 : 30;
  const int step = static_cast<int>(ticks > 20 ? 20 : ticks);
  if (s_.mood > target) s_.mood = clampAdd(s_.mood, -(step < s_.mood - target ? step : s_.mood - target));
  else if (s_.mood < target) s_.mood = clampAdd(s_.mood, step < target - s_.mood ? step : target - s_.mood);
  dirty_ = true;
}

void PetEngine::update(const Now& now) {
  applyElapsed(now.sec);
  if (focus_.pollCompleted(now.sec)) {
    const uint32_t minutes = focus_.durationSeconds() / 60u;
    s_.focusSessions++;
    s_.focusMinutes += minutes;
    s_.mood = clampAdd(s_.mood, 10);
    push(GameEventKind::FocusCompleted, minutes);
    addXp(minutes * rules_.focusXpPerMinute);
    if (minutes >= 25) unlock(AchievementId::DeepFocus);
    dirty_ = true;
  }
  checkAchievements(now);
}

void PetEngine::onInput(const InputEvent& ev, const Now& now) {
  s_.lastInteractionUnix = now.sec;
  s_.totalInputs++;
  dirty_ = true;

  bool left;
  switch (ev.side) {
    case InputSide::Left: left = true; break;
    case InputSide::Right: left = false; break;
    default: left = nextPawLeft_; nextPawLeft_ = !nextPawLeft_; break;
  }
  lastPawLeft_ = left;
  pawDownUntilMs_ = now.ms + rules_.pawDownMs;

  if (ev.kind == InputKind::Touch) {
    s_.mood = clampAdd(s_.mood, 1);
    addXp(rules_.touchXp);
    return;
  }

  // Key / mouse: convert to XP with a daily cap.
  const uint32_t day = now.sec / 86400u;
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

FeedResult PetEngine::feed(const Now& now) {
  if (s_.lastFedUnix != 0 && now.sec < s_.lastFedUnix + rules_.feedCooldownSeconds)
    return FeedResult::Cooldown;
  if (s_.satiety >= 100) return FeedResult::Full;
  s_.satiety = clampAdd(s_.satiety, rules_.feedSatiety);
  s_.mood = clampAdd(s_.mood, 5);
  s_.weightGrams += rules_.feedWeightGrams;
  if (s_.weightGrams > rules_.maxWeightGrams) s_.weightGrams = rules_.maxWeightGrams;
  s_.lastFedUnix = now.sec;
  s_.lastInteractionUnix = now.sec;
  s_.totalFeeds++;
  eatUntilMs_ = now.ms + rules_.eatMs;
  push(GameEventKind::Fed, 0);
  addXp(rules_.feedXp);
  unlock(AchievementId::FirstBite);
  dirty_ = true;
  return FeedResult::Ok;
}

void PetEngine::startFocus(const Now& now, uint32_t minutes) {
  focus_.start(now.sec, minutes * 60u);
  s_.lastInteractionUnix = now.sec;
}

bool PetEngine::equipSkin(sprites::SkinId skin) {
  const auto i = static_cast<uint32_t>(skin);
  if (skin >= sprites::SkinId::Count || !((s_.unlockedSkins >> i) & 1u)) return false;
  s_.skin = skin;
  dirty_ = true;
  return true;
}

bool PetEngine::equipAccessory(sprites::OverlayId acc) {
  const auto i = static_cast<uint32_t>(acc);
  if (acc >= sprites::OverlayId::Count || !((s_.unlockedAccessories >> i) & 1u)) return false;
  s_.accessory = acc;
  dirty_ = true;
  return true;
}

sprites::FrameId PetEngine::frame(const Now& now) const {
  using sprites::FrameId;
  if (now.ms < eatUntilMs_) return FrameId::Eat;
  if (now.ms < pawDownUntilMs_) return lastPawLeft_ ? FrameId::TapLeft : FrameId::TapRight;
  if (!focus_.running() && now.sec >= s_.lastInteractionUnix + rules_.sleepAfterIdleSeconds)
    return FrameId::Sleep;
  if (now.ms % rules_.blinkEveryMs < rules_.blinkMs) return FrameId::IdleBlink;
  return FrameId::IdleOpen;
}

void PetEngine::addXp(uint32_t amount) {
  if (amount == 0 || s_.level >= kMaxLevel) return;
  s_.totalXp += amount;
  s_.xp += amount;
  while (s_.level < kMaxLevel && s_.xp >= xpToNextLevel(s_.level)) {
    s_.xp -= xpToNextLevel(s_.level);
    s_.level++;
    push(GameEventKind::LevelUp, s_.level);
  }
  if (s_.level >= kMaxLevel) s_.xp = 0;
  dirty_ = true;
}

void PetEngine::unlock(AchievementId id) {
  const uint32_t bit = 1u << static_cast<uint8_t>(id);
  if (s_.achievements & bit) return;
  s_.achievements |= bit;
  push(GameEventKind::AchievementUnlocked, static_cast<uint32_t>(id));
  // Example reward wiring: some achievements unlock cosmetics.
  if (id == AchievementId::ThousandTaps)
    s_.unlockedAccessories |= 1u << static_cast<uint8_t>(sprites::OverlayId::Headphones);
  if (id == AchievementId::LevelTen)
    s_.unlockedSkins |= 1u << static_cast<uint8_t>(sprites::SkinId::Matcha);
  dirty_ = true;
}

void PetEngine::checkAchievements(const Now& now) {
  if (s_.totalInputs >= 1000) unlock(AchievementId::ThousandTaps);
  if (s_.level >= 10) unlock(AchievementId::LevelTen);
  if (ageDays(s_, now.sec) >= 7) unlock(AchievementId::OneWeekTogether);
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
