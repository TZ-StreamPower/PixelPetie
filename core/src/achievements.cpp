#include "pixelpetie/achievements.h"

namespace pixelpetie {

namespace {
const AchievementInfo kAchievements[] = {
    {AchievementId::HelloPetie, "ACH_HELLO_PETIE", "初次见面", "迎接你的 Petie"},
    {AchievementId::FirstBite, "ACH_FIRST_BITE", "第一口", "第一次喂食"},
    {AchievementId::ThousandTaps, "ACH_THOUSAND_TAPS", "千次敲击", "累计 1000 次键盘/鼠标输入（解锁耳机）"},
    {AchievementId::DeepFocus, "ACH_DEEP_FOCUS", "心流时刻", "完成一次 25 分钟以上的专注"},
    {AchievementId::LevelTen, "ACH_LEVEL_TEN", "茁壮成长", "达到 10 级（解锁抹茶皮肤）"},
    {AchievementId::OneWeekTogether, "ACH_ONE_WEEK", "一周相伴", "Petie 满 7 天"},
};
static_assert(sizeof(kAchievements) / sizeof(kAchievements[0]) ==
                  static_cast<int>(AchievementId::Count),
              "every AchievementId needs an entry");
}  // namespace

const AchievementInfo& achievementInfo(AchievementId id) {
  return kAchievements[static_cast<int>(id)];
}

}  // namespace pixelpetie
