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

  // Personality (see personality.h). Minutes unless noted.
  uint32_t moodEvalMs = 4000;          // how often the mood is re-evaluated
  uint32_t ownerAwaySeconds = 120;     // no input for this long = owner is away
  uint32_t workBreakSeconds = 5 * 60;  // a gap this long resets the work stretch
  uint16_t lonelyAfterMin = 30;        // ignored while owner is busy (clingy pets sooner)
  uint16_t sulkAfterMin = 75;
  uint16_t overworkMin = 55;           // continuous work before "take a break"
  uint16_t longDayMin = 8 * 60;
  uint8_t bedtimeHour = 23;            // late-night nudges from here to 5:00
  uint16_t nagEveryMin = 20;           // min spacing of reminders of one kind
  uint16_t randomEventsPerHour = 3;    // 0 disables random events (tests)
  uint16_t dailyAffectionCap = 60;

  // Test mode (unlimited coins, everything unlocked) for new pets / the first
  // boot of a build. Apps set this from PIXELPETIE_SANDBOX while the game is
  // being tuned; players can still toggle it.
  bool sandboxDefault = false;
};

// XP needed to go from `level` to `level + 1`.
inline uint32_t xpToNextLevel(uint16_t level) { return 100u + 20u * (level - 1u); }

}  // namespace pixelpetie
