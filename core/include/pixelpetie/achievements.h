#pragma once
#include <cstdint>

#include "pixelpetie/item_data.h"
#include "pixelpetie/pet_state.h"

namespace pixelpetie {

// Append only: the numeric value is the bit index stored in saves and maps 1:1
// to Steam / Game Center achievement API names and to items::BadgeId.
enum class AchievementId : uint8_t {
  HelloPetie = 0,  // 初次见面
  FirstBite,       // 第一口
  Gourmet,         // 小吃货: 50 meals
  FoodCritic,      // 美食家: taste every food
  ThousandTaps,    // 千次敲击
  KeyboardMaster,  // 键盘大师: 10,000 inputs
  DeepFocus,       // 心流时刻: one >= 25 min session
  FocusMarathon,   // 专注马拉松: 600 focus minutes
  PomodoroSet,     // 番茄四连: finish a full cycle
  StreakThree,     // 三日不辍
  StreakSeven,     // 七日坚持
  LevelTen,        // 茁壮成长
  LevelThirty,     // 枝繁叶茂
  OneWeek,         // 一周相伴
  OneMonth,        // 满月之约
  Fashionista,     // 时尚达人: own 6 accessories
  Decorator,       // 小小设计师: redecorate 10 times
  PetLover,        // 摸摸头: pet 100 times
  PiggyBank,       // 小金库: hold 500 coins
  Shapeshifter,    // 百变星君: wear 5 different species
  MemeLord,        // 表情包大师: see 15 different expressions
  Globetrotter,    // 环游世界: visit 10 scenes
  Count
};

struct AchievementInfo {
  AchievementId id;
  const char* apiName;  // stable id for Steam / Game Center
  const char* titleZh;
  const char* descZh;
  uint16_t rewardCoins;
  items::BadgeId badge;
};

const AchievementInfo& achievementInfo(AchievementId id);

inline bool hasAchievement(const PetState& s, AchievementId id) {
  return (s.achievements >> static_cast<uint8_t>(id)) & 1u;
}

// Progress toward an achievement, for the achievements page ("37/50").
struct Progress {
  uint32_t current, target;
};
Progress achievementProgress(const PetState& s, AchievementId id, uint32_t nowUnix);

int achievementsUnlocked(const PetState& s);

}  // namespace pixelpetie
