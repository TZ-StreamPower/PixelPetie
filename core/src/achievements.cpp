#include "pixelpetie/achievements.h"

namespace pixelpetie {

namespace {
using B = items::BadgeId;
const AchievementInfo kAchievements[] = {
    {AchievementId::HelloPetie, "ACH_HELLO_PETIE", "初次见面", "迎接你的 Petie", 10, B::HelloPetie},
    {AchievementId::FirstBite, "ACH_FIRST_BITE", "第一口", "第一次喂食", 10, B::FirstBite},
    {AchievementId::Gourmet, "ACH_GOURMET", "小吃货", "累计喂食 50 次", 50, B::Gourmet},
    {AchievementId::FoodCritic, "ACH_FOOD_CRITIC", "美食家", "尝遍所有种类的食物", 80, B::FoodCritic},
    {AchievementId::ThousandTaps, "ACH_THOUSAND_TAPS", "千次敲击", "累计 1,000 次键盘/鼠标输入", 30, B::ThousandTaps},
    {AchievementId::KeyboardMaster, "ACH_KEYBOARD_MASTER", "键盘大师", "累计 10,000 次键盘/鼠标输入", 100, B::KeyboardMaster},
    {AchievementId::DeepFocus, "ACH_DEEP_FOCUS", "心流时刻", "完成一次 25 分钟以上的专注", 20, B::DeepFocus},
    {AchievementId::FocusMarathon, "ACH_FOCUS_MARATHON", "专注马拉松", "累计专注 600 分钟", 100, B::FocusMarathon},
    {AchievementId::PomodoroSet, "ACH_POMODORO_SET", "番茄四连", "完成一整轮番茄钟（含长休息前的全部专注）", 40, B::PomodoroSet},
    {AchievementId::StreakThree, "ACH_STREAK_3", "三日不辍", "连续 3 天完成专注", 30, B::StreakThree},
    {AchievementId::StreakSeven, "ACH_STREAK_7", "七日坚持", "连续 7 天完成专注", 80, B::StreakSeven},
    {AchievementId::LevelTen, "ACH_LEVEL_10", "茁壮成长", "达到 10 级", 50, B::LevelTen},
    {AchievementId::LevelThirty, "ACH_LEVEL_30", "枝繁叶茂", "达到 30 级", 150, B::LevelThirty},
    {AchievementId::OneWeek, "ACH_ONE_WEEK", "一周相伴", "Petie 满 7 天", 30, B::OneWeek},
    {AchievementId::OneMonth, "ACH_ONE_MONTH", "满月之约", "Petie 满 30 天", 100, B::OneMonth},
    {AchievementId::Fashionista, "ACH_FASHIONISTA", "时尚达人", "拥有 6 件配饰", 60, B::Fashionista},
    {AchievementId::Decorator, "ACH_DECORATOR", "小小设计师", "布置家居 10 次", 40, B::Decorator},
    {AchievementId::PetLover, "ACH_PET_LOVER", "摸摸头", "摸摸 Petie 100 次", 30, B::PetLover},
    {AchievementId::PiggyBank, "ACH_PIGGY_BANK", "小金库", "同时持有 500 金币", 50, B::PiggyBank},
    {AchievementId::Shapeshifter, "ACH_SHAPESHIFTER", "百变星君", "换上 5 种不同的物种形象", 60, B::Shapeshifter},
    {AchievementId::MemeLord, "ACH_MEME_LORD", "表情包大师", "见过 15 种不同的表情", 60, B::MemeLord},
    {AchievementId::Globetrotter, "ACH_GLOBETROTTER", "环游世界", "去过 10 个不同的场景", 80, B::Globetrotter},
};
static_assert(sizeof(kAchievements) / sizeof(kAchievements[0]) == static_cast<int>(AchievementId::Count),
              "every AchievementId needs an entry");
static_assert(static_cast<int>(items::BadgeId::Count) == static_cast<int>(AchievementId::Count),
              "every achievement needs a badge in assets/items");

int popcount(uint32_t v) {
  int n = 0;
  for (; v; v &= v - 1) ++n;
  return n;
}
}  // namespace

const AchievementInfo& achievementInfo(AchievementId id) { return kAchievements[static_cast<int>(id)]; }

int achievementsUnlocked(const PetState& s) { return popcount(s.achievements); }

Progress achievementProgress(const PetState& s, AchievementId id, uint32_t nowUnix) {
  auto cap = [](uint32_t v, uint32_t t) { return Progress{v < t ? v : t, t}; };
  switch (id) {
    case AchievementId::HelloPetie: return cap(1, 1);
    case AchievementId::FirstBite: return cap(s.totalFeeds, 1);
    case AchievementId::Gourmet: return cap(s.totalFeeds, 50);
    case AchievementId::FoodCritic: return cap(static_cast<uint32_t>(popcount(s.foodsTasted)), kFoodCount);
    case AchievementId::ThousandTaps: return cap(s.totalInputs, 1000);
    case AchievementId::KeyboardMaster: return cap(s.totalInputs, 10000);
    case AchievementId::DeepFocus: return cap(hasAchievement(s, id) ? 1 : 0, 1);
    case AchievementId::FocusMarathon: return cap(s.focusMinutes, 600);
    case AchievementId::PomodoroSet: return cap(hasAchievement(s, id) ? s.cycleLength : s.cycleProgress, s.cycleLength);
    case AchievementId::StreakThree: return cap(s.bestStreak, 3);
    case AchievementId::StreakSeven: return cap(s.bestStreak, 7);
    case AchievementId::LevelTen: return cap(s.level, 10);
    case AchievementId::LevelThirty: return cap(s.level, 30);
    case AchievementId::OneWeek: return cap(ageDays(s, nowUnix), 7);
    case AchievementId::OneMonth: return cap(ageDays(s, nowUnix), 30);
    case AchievementId::Fashionista: {
      // Real purchases only (sandbox ownership doesn't count); bit 0 = None.
      const int owned = countBits(s.ownedAccessories, kAccessoryBytes) - (testBit(s.ownedAccessories, 0) ? 1 : 0);
      return cap(static_cast<uint32_t>(owned), 6);
    }
    case AchievementId::Decorator: return cap(s.decorChanges, 10);
    case AchievementId::PetLover: return cap(s.totalPets, 100);
    case AchievementId::PiggyBank: return cap(s.sandbox ? 0 : s.coins, 500);
    case AchievementId::Shapeshifter: return cap(static_cast<uint32_t>(countBits(s.speciesTried, kSpeciesBytes)), 5);
    case AchievementId::MemeLord: return cap(static_cast<uint32_t>(countBits(s.expressionsSeen, kFrameBytes)), 15);
    case AchievementId::Globetrotter: return cap(static_cast<uint32_t>(countBits(s.scenesVisited, kSceneBytes)), 10);
    default: return Progress{0, 1};
  }
}

}  // namespace pixelpetie
