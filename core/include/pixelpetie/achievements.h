#pragma once
#include <cstdint>

#include "pixelpetie/pet_state.h"

namespace pixelpetie {

// Append only: the numeric value is the bit index stored in saves and
// will be mapped 1:1 to Steam / Game Center achievement API names.
enum class AchievementId : uint8_t {
  HelloPetie = 0,    // 初次见面
  FirstBite,         // 第一口
  ThousandTaps,      // 千次敲击
  DeepFocus,         // 心流时刻: finish a >= 25 min focus session
  LevelTen,          // 茁壮成长
  OneWeekTogether,   // 一周相伴
  Count
};

struct AchievementInfo {
  AchievementId id;
  const char* apiName;  // stable id for Steam / Game Center
  const char* titleZh;
  const char* descZh;
};

const AchievementInfo& achievementInfo(AchievementId id);

inline bool hasAchievement(const PetState& s, AchievementId id) {
  return (s.achievements >> static_cast<uint8_t>(id)) & 1u;
}

}  // namespace pixelpetie
