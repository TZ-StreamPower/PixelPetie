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
constexpr int kSkinBytes = (static_cast<int>(sprites::SkinId::Count) + 7) / 8;
constexpr int kAccessoryBytes = (static_cast<int>(sprites::OverlayId::Count) + 7) / 8;
constexpr int kDecorBytes = (static_cast<int>(scenes::DecorId::Count) + 7) / 8;
constexpr int kSceneBytes = (static_cast<int>(scenes::SceneId::Count) + 7) / 8;
constexpr int kSpeciesBytes = (static_cast<int>(sprites::SpeciesId::Count) + 7) / 8;
constexpr int kFrameBytes = (static_cast<int>(sprites::FrameId::Count) + 7) / 8;

inline bool testBit(const uint8_t* bits, int i) { return (bits[i >> 3] >> (i & 7)) & 1u; }
inline void setBit(uint8_t* bits, int i) { bits[i >> 3] = static_cast<uint8_t>(bits[i >> 3] | (1u << (i & 7))); }
inline int countBits(const uint8_t* bits, int bytes) {
  int n = 0;
  for (int i = 0; i < bytes; ++i)
    for (uint8_t v = bits[i]; v; v = static_cast<uint8_t>(v & (v - 1))) ++n;
  return n;
}

// What Petie is wearing.
struct Outfit {
  sprites::SkinId skin = sprites::SkinId::Mochi;
  sprites::OverlayId slots[kOutfitSlots] = {};  // per sprites::Slot, OverlayId::None = empty
};

enum class FocusPhase : uint8_t { Idle, Focus, ShortBreak, LongBreak };

// Everything that is persisted. Plain data so it serialises trivially on every
// target (text file on desktop, NVS on ESP32, iCloud / Steam Cloud later).
struct PetState {
  uint16_t saveVersion = 3;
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
  uint8_t ownedSkins[kSkinBytes] = {};             // bit per SkinId
  uint8_t ownedAccessories[kAccessoryBytes] = {};  // bit per OverlayId

  // Home
  uint8_t homeScene = 0;  // scenes::SceneId
  uint8_t decor[kDecorSlots] = {};  // per scenes::SlotId: DecorId or kNoDecor (filled on hatch)
  uint8_t ownedDecor[kDecorBytes] = {};  // bit per DecorId

  // Collections (achievements): which species were worn, expressions seen, scenes visited.
  uint8_t speciesTried[kSpeciesBytes] = {};
  uint8_t expressionsSeen[kFrameBytes] = {};
  uint8_t scenesVisited[kSceneBytes] = {};

  // Test mode: unlimited coins, everything unlocked and owned, food never runs out.
  uint8_t sandbox = 0;
  uint8_t sandboxDecided = 0;  // the build's default has been applied once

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

  // Personality (v0.4). Older saves simply lack these keys and start fresh.
  uint16_t affection = 0;          // 亲密度 0..kAffectionMax
  uint32_t lastAttentionUnix = 0;  // last time the owner paid attention (click, pat, feed, hover)
  uint32_t workDay = 0;            // local day index of workMinutesToday
  uint16_t workMinutesToday = 0;   // minutes with keyboard / mouse activity today
  uint32_t greetedDay = 0;         // day the first-of-the-day greeting was said
  uint32_t festivalDay = 0;        // day the festival was celebrated
  uint32_t affectionDay = 0;       // day of affectionToday
  uint16_t affectionToday = 0;     // daily cap so auto-clickers can't farm affection
};

inline uint32_t ageDays(const PetState& s, uint32_t nowUnix) {
  return nowUnix > s.bornAt ? (nowUnix - s.bornAt) / 86400u : 0u;
}

// Ownership. In sandbox (test) mode everything counts as owned.
inline bool ownsDecor(const PetState& s, scenes::DecorId id) {
  return id < scenes::DecorId::Count && (s.sandbox || testBit(s.ownedDecor, static_cast<int>(id)));
}
inline bool ownsSkin(const PetState& s, sprites::SkinId id) {
  return id < sprites::SkinId::Count && (s.sandbox || testBit(s.ownedSkins, static_cast<int>(id)));
}
inline bool ownsAccessory(const PetState& s, sprites::OverlayId id) {
  return id < sprites::OverlayId::Count && (s.sandbox || testBit(s.ownedAccessories, static_cast<int>(id)));
}
inline sprites::SpeciesId speciesOf(sprites::SkinId skin) {
  return sprites::kSkins[static_cast<int>(skin)].species;
}

}  // namespace pixelpetie
