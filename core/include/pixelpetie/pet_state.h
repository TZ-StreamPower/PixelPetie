#pragma once
#include <cstdint>

#include "pixelpetie/item_data.h"
#include "pixelpetie/scene_data.h"
#include "pixelpetie/sprite_data.h"

namespace pixelpetie {

constexpr uint16_t kMaxLevel = 100;
constexpr int kFoodCount = static_cast<int>(items::FoodId::Count);
constexpr int kOutfitSlots = static_cast<int>(sprites::Slot::Count);
constexpr int kDecorSlots = static_cast<int>(scenes::SlotId::Count);

// What Petie is wearing.
struct Outfit {
  sprites::SkinId skin = sprites::SkinId::Mochi;
  sprites::OverlayId slots[kOutfitSlots] = {};  // per sprites::Slot, OverlayId::None = empty
};

enum class FocusPhase : uint8_t { Idle, Focus, ShortBreak, LongBreak };

// Everything that is persisted. Plain data so it serialises trivially on every
// target (text file on desktop, NVS on ESP32, iCloud / Steam Cloud later).
struct PetState {
  uint16_t saveVersion = 2;
  char name[24] = "Petie";

  // Progression & economy
  uint16_t level = 1;
  uint32_t xp = 0;  // XP inside the current level
  uint32_t totalXp = 0;
  uint32_t coins = 50;
  uint32_t coinsEarned = 0;

  // Body
  uint32_t bornAt = 0;          // unix seconds
  uint32_t weightGrams = 3000;  // shown as kg with one decimal
  uint8_t satiety = 80;         // 0 = starving, 100 = full
  uint8_t mood = 80;            // 0..100

  // Bookkeeping
  uint32_t lastUpdateUnix = 0;
  uint32_t lastFedUnix = 0;
  uint32_t lastInteractionUnix = 0;
  uint32_t inputXpDay = 0;
  uint32_t inputXpToday = 0;
  uint32_t inputRemainder = 0;

  // Lifetime counters (achievements, stats page)
  uint32_t totalInputs = 0;
  uint32_t totalFeeds = 0;
  uint32_t totalPets = 0;
  uint32_t focusSessions = 0;
  uint32_t focusMinutes = 0;
  uint32_t decorChanges = 0;

  // Food
  uint8_t food[kFoodCount] = {3};  // inventory per items::FoodId (3 rice balls to start)
  uint32_t foodsTasted = 0;        // bit per FoodId

  // Wardrobe
  Outfit outfit{};
  uint32_t ownedSkins = 0;        // bit per SkinId (0-31)
  uint32_t ownedSkinsHi = 0;      // bit per SkinId (32-63)
  uint32_t ownedAccessories = 0;  // bit per OverlayId

  // Home
  uint8_t homeScene = 0;  // scenes::SceneId
  uint8_t decor[kDecorSlots] = {};  // per scenes::SlotId: DecorId or kNoDecor (filled on hatch)
  uint32_t ownedDecorLo = 0, ownedDecorHi = 0;  // bit per DecorId (0-63)
  uint32_t ownedDecor2 = 0, ownedDecor3 = 0;    // bit per DecorId (64-127)

  uint32_t achievements = 0;  // bit per AchievementId

  // Focus (pomodoro). Settings + live timer so a reboot doesn't lose a session.
  uint8_t focusLengthMin = 25;
  uint8_t shortBreakMin = 5;
  uint8_t longBreakMin = 15;
  uint8_t cycleLength = 4;  // focus sessions before a long break
  uint16_t dailyGoalMin = 100;
  uint8_t cycleProgress = 0;
  uint8_t focusPhase = 0;  // FocusPhase
  uint8_t focusPaused = 0;
  uint32_t phaseStartUnix = 0;
  uint32_t phaseDurationSec = 0;
  uint32_t pausedRemainingSec = 0;
  uint32_t focusDay = 0;  // local day index of focusMinutesToday
  uint16_t focusMinutesToday = 0;
  uint32_t lastSessionDay = 0;
  uint16_t streakDays = 0;
  uint16_t bestStreak = 0;
};

inline uint32_t ageDays(const PetState& s, uint32_t nowUnix) {
  return nowUnix > s.bornAt ? (nowUnix - s.bornAt) / 86400u : 0u;
}

static_assert(static_cast<int>(sprites::SkinId::Count) <= 64, "ownedSkins holds 64 bits");
static_assert(static_cast<int>(scenes::DecorId::Count) <= 128, "ownedDecor holds 128 bits");
static_assert(static_cast<int>(sprites::OverlayId::Count) <= 32, "ownedAccessories holds 32 bits");

inline uint32_t* decorWord(PetState& s, uint32_t i) {
  uint32_t* w[] = {&s.ownedDecorLo, &s.ownedDecorHi, &s.ownedDecor2, &s.ownedDecor3};
  return w[(i / 32) & 3];
}
inline uint32_t decorWord(const PetState& s, uint32_t i) {
  const uint32_t w[] = {s.ownedDecorLo, s.ownedDecorHi, s.ownedDecor2, s.ownedDecor3};
  return w[(i / 32) & 3];
}
inline bool ownsDecor(const PetState& s, scenes::DecorId id) {
  const auto i = static_cast<uint32_t>(id);
  return (decorWord(s, i) >> (i % 32)) & 1u;
}
inline void setDecorOwned(PetState& s, uint32_t i) { *decorWord(s, i) |= 1u << (i % 32); }
inline bool ownsSkin(const PetState& s, sprites::SkinId id) {
  const auto i = static_cast<uint32_t>(id);
  return i < 32 ? (s.ownedSkins >> i) & 1u : (s.ownedSkinsHi >> (i - 32)) & 1u;
}
inline void setSkinOwned(PetState& s, uint32_t i) {
  if (i < 32) s.ownedSkins |= 1u << i;
  else s.ownedSkinsHi |= 1u << (i - 32);
}
inline bool ownsAccessory(const PetState& s, sprites::OverlayId id) {
  return (s.ownedAccessories >> static_cast<uint32_t>(id)) & 1u;
}

}  // namespace pixelpetie
