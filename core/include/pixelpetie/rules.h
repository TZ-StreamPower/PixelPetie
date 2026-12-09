#pragma once
#include <cstdint>

namespace pixelpetie {

// All balancing numbers in one place. Tweak freely; tests read from here too.
struct Rules {
  // XP
  uint32_t inputsPerXp = 20;        // every N key/mouse inputs -> 1 XP
  uint32_t dailyInputXpCap = 300;   // anti auto-clicker: input XP per day is capped
  uint32_t touchXp = 1;             // petting the pet directly
  uint32_t feedXp = 10;
  uint32_t focusXpPerMinute = 2;

  // Needs
  uint32_t satietyDecaySeconds = 15 * 60;  // -1 satiety every N seconds
  uint8_t feedSatiety = 25;
  uint32_t feedCooldownSeconds = 10 * 60;
  uint32_t feedWeightGrams = 60;
  uint32_t starveWeightLossGrams = 20;     // per decay tick while satiety == 0
  uint32_t minWeightGrams = 1500;
  uint32_t maxWeightGrams = 20000;

  // Animation / behaviour
  uint32_t pawDownMs = 110;           // how long a paw stays down after an input
  uint32_t blinkEveryMs = 3500;
  uint32_t blinkMs = 140;
  uint32_t eatMs = 1200;
  uint32_t sleepAfterIdleSeconds = 5 * 60;
};

// XP needed to go from `level` to `level + 1`.
inline uint32_t xpToNextLevel(uint16_t level) { return 100u + 20u * (level - 1u); }

}  // namespace pixelpetie
