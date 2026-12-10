#pragma once
#include <cstdint>

namespace pixelpetie {

// All balancing numbers in one place. Tweak freely; tests read from here too.
struct Rules {
  // Local time zone, used for "today" (daily caps, focus goal, streaks).
  int32_t utcOffsetSeconds = 8 * 3600;

  // XP
  uint32_t inputsPerXp = 20;       // every N key/mouse inputs -> 1 XP
  uint32_t dailyInputXpCap = 300;  // anti auto-clicker: input XP per day is capped
  uint32_t touchXp = 1;
  uint32_t focusXpPerMinute = 2;

  // Coins
  uint32_t focusCoinsPerMinute = 1;
  uint32_t focusSessionBonusCoins = 5;
  uint32_t levelUpCoins = 20;

  // Needs
  uint32_t satietyDecaySeconds = 15 * 60;  // -1 satiety every N seconds
  uint32_t feedCooldownSeconds = 60;
  uint32_t starveWeightLossGrams = 20;     // per decay tick while satiety == 0
  uint32_t minWeightGrams = 1500;
  uint32_t maxWeightGrams = 20000;

  // Animation / behaviour
  uint32_t pawDownMs = 110;
  uint32_t blinkEveryMs = 3500;
  uint32_t blinkMs = 140;
  uint32_t eatMs = 1400;
  uint32_t celebrateMs = 2200;
  uint32_t sleepAfterIdleSeconds = 5 * 60;
  uint8_t hungryBelow = 25;

  // Test mode (unlimited coins, everything unlocked) for new pets / the first
  // boot of a build. Apps set this from PIXELPETIE_SANDBOX while the game is
  // being tuned; players can still toggle it.
  bool sandboxDefault = false;
};

// XP needed to go from `level` to `level + 1`.
inline uint32_t xpToNextLevel(uint16_t level) { return 100u + 20u * (level - 1u); }

}  // namespace pixelpetie
