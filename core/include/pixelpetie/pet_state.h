#pragma once
#include <cstdint>

#include "pixelpetie/sprite_data.h"

namespace pixelpetie {

constexpr uint16_t kMaxLevel = 100;

// Everything that is persisted. Keep it plain data so it is trivially
// serialisable on every target (file on desktop, NVS on ESP32, iCloud later).
struct PetState {
  uint16_t saveVersion = 1;
  char name[24] = "Petie";

  // Progression
  uint16_t level = 1;
  uint32_t xp = 0;        // XP inside the current level
  uint32_t totalXp = 0;

  // Body
  uint32_t bornAt = 0;          // unix seconds
  uint32_t weightGrams = 3000;  // shown as kg with one decimal
  uint8_t satiety = 80;         // 0 = starving, 100 = full
  uint8_t mood = 80;            // 0..100

  // Bookkeeping
  uint32_t lastUpdateUnix = 0;
  uint32_t lastFedUnix = 0;
  uint32_t lastInteractionUnix = 0;
  uint32_t inputXpDay = 0;      // unix day index for the daily input-XP cap
  uint32_t inputXpToday = 0;
  uint32_t inputRemainder = 0;  // inputs not yet converted to XP

  // Lifetime counters (drive achievements and stats page)
  uint32_t totalInputs = 0;
  uint32_t totalFeeds = 0;
  uint32_t focusSessions = 0;
  uint32_t focusMinutes = 0;

  // Cosmetics
  sprites::SkinId skin = sprites::SkinId::Mochi;
  sprites::OverlayId accessory = sprites::OverlayId::None;
  uint32_t unlockedSkins = 1u;        // bit per SkinId
  uint32_t unlockedAccessories = 1u;  // bit per OverlayId (bit 0 = None)

  uint32_t achievements = 0;  // bit per AchievementId

  // Home (CoreS3 scene): index into scenes::SceneId
  uint8_t homeScene = 0;
};

// Age in whole days, as shown in the UI ("13 天").
inline uint32_t ageDays(const PetState& s, uint32_t nowUnix) {
  return nowUnix > s.bornAt ? (nowUnix - s.bornAt) / 86400u : 0u;
}

}  // namespace pixelpetie
