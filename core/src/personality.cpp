// Personality & mood system: see pixelpetie/personality.h for the overview.
// Implemented as PetEngine members so it shares the engine's state, reactions
// and event queue; tables (traits, lines, activities, festivals) live here.
#include <cstdio>
#include <cstring>

#include "pixelpetie/pet_engine.h"

namespace pixelpetie {

using sprites::FrameId;

namespace {

uint32_t mix(uint32_t x) {
  x ^= x >> 16;
  x *= 0x7feb352dU;
  x ^= x >> 15;
  x *= 0x846ca68bU;
  x ^= x >> 16;
  return x;
}

uint8_t clamp100(int v) { return static_cast<uint8_t>(v < 0 ? 0 : (v > 100 ? 100 : v)); }
uint8_t clampMood(uint8_t v, int d) { return clamp100(static_cast<int>(v) + d); }

constexpr uint32_t bit(Mood m) { return 1u << static_cast<int>(m); }
constexpr uint32_t kAnyMood = 0;

// ------------------------------------------------------------ temperament
//                                   playful clingy lazy curious temper
constexpr Traits kSpeciesTraits[] = {
    {60, 70, 40, 60, 20},  // Mochi       麻薯：黏黏的乖宝宝
    {40, 60, 60, 40, 25},  // Daifuku     大福：慢悠悠
    {55, 75, 35, 55, 20},  // Sakuramochi 樱饼：最粘人
    {55, 30, 60, 80, 60},  // Cat         猫猫：好奇又傲娇
    {85, 90, 25, 70, 20},  // Dog         狗子：热情过头
    {50, 40, 30, 90, 40},  // Mouse       鼠鼠：到处张望
    {60, 65, 35, 60, 30},  // Bunny
    {70, 35, 50, 55, 35},  // Frog
    {50, 55, 40, 50, 30},  // Penguin
    {75, 50, 40, 50, 45},  // Duck
    {60, 55, 45, 70, 30},  // Ghost
    {35, 40, 50, 40, 65},  // OfficeCat   打工喵：上班气很重
    {25, 50, 95, 25, 30},  // LazyBear    躺平熊：能躺绝不坐
    {50, 30, 30, 40, 95},  // RageFace    爆表脸：一点就着
    {40, 45, 50, 60, 50},  // Jinx        倒霉蛋
    {90, 60, 30, 50, 15},  // SillyBean   憨憨豆
    {50, 50, 80, 35, 25},  // Panda
    {30, 40, 75, 20, 5},   // Capybara    卡皮巴拉：情绪稳定
};
static_assert(sizeof(kSpeciesTraits) / sizeof(kSpeciesTraits[0]) == sprites::kSpeciesCount, "traits per species");

// ------------------------------------------------------------ lines
struct LineDef {
  const char* zh;
};
constexpr LineDef kLines[] = {
    {"早上好！今天也一起加油"},
    {"中午啦，记得吃饭"},
    {"下午好，来杯下午茶？"},
    {"晚上好，今天辛苦啦"},
    {"这么晚还在忙呀…"},
    {"很晚了，早点睡吧，我也困了"},
    {"已经连续忙了 %u 分钟，起来伸个懒腰吧"},
    {"今天已经忙了 %u 小时，辛苦啦"},
    {"肚子咕咕叫了…"},
    {"你在忙吗？理理我嘛"},
    {"看这里看这里！"},
    {"哼，现在才想起我"},
    {"好吧，原谅你了"},
    {"你终于理我啦！"},
    {"外面在下雨，记得带伞"},
    {"打雷了…有点怕"},
    {"下雪啦！想去堆雪人"},
    {"外面 %d°C，热化了…"},
    {"外面才 %d°C，多穿点"},
    {"今天天气真好"},
    {"元旦快乐！新的一年也请多指教"},
    {"除夕啦，一起守岁吧"},
    {"新年快乐！恭喜发财，红包拿来"},
    {"元宵节快乐，吃汤圆了吗？"},
    {"情人节快乐，最喜欢你啦"},
    {"520！今天也超喜欢你"},
    {"端午安康，粽子吃甜的还是咸的？"},
    {"七夕快乐，喜鹊都去搭桥啦"},
    {"中秋快乐，月亮好圆呀"},
    {"国庆快乐，出去玩吗？"},
    {"不给糖就捣蛋！"},
    {"圣诞快乐！有礼物吗？"},
    {"今天是我的生日！谢谢你一直陪着我"},
    {"捡到 %u 枚金币！"},
    {"阿嚏！"},
    {"在想你哦"},
    {"有虫子！"},
    {"好想吃%s…"},
    {"就是这个味道！"},
    {"嗝…"},
    {"今晚星星好多"},
    {"有只蝴蝶飞过去了"},
    {"飞咯～"},
    {"哇！放我下来"},
    {"晕…晕了"},
    {"呼，安全着陆"},
    {"好好玩，再来！"},
    {"咚！撞到了"},
    {"哈哈好痒"},
    {"哈哈哈停下停下"},
    {"抱抱～好温暖"},
    {"抱太久啦，放开我"},
    {"耶！击掌"},
    {"别闹，懒得动"},
    {"唔…醒了"},
    {"我陪你专注"},
    {"周五啦！再坚持一下"},
    {"我们更亲近了！现在是「%s」"},
};
static_assert(sizeof(kLines) / sizeof(kLines[0]) == static_cast<int>(LineId::Count), "one line per LineId");

// ------------------------------------------------------------ own business
enum Cond : uint8_t {
  kNone = 0,
  kWet = 1,          // rain / storm / snow
  kNight = 2,        // 19:00 - 5:00
  kOwnerBusy = 4,    // owner is typing / clicking
  kHot = 8,
  kCold = 16,
  kDayClear = 32,    // daytime and not raining
};

struct Activity {
  const char* nameZh;
  FrameId f[4];
  uint16_t ms[4];
  Bubble bubble;
  uint32_t moods;  // kAnyMood = fits every mood, else only these
  int8_t trait;    // index into Traits that makes it more likely, -1 none
  uint8_t cond;
};

constexpr int kTraitPlayful = 0, kTraitClingy = 1, kTraitLazy = 2, kTraitCurious = 3, kTraitTemper = 4;
constexpr uint32_t kCalm = bit(Mood::Content) | bit(Mood::Happy) | bit(Mood::Bored) | bit(Mood::Cozy);

constexpr Activity kActivities[] = {
    {"东张西望", {FrameId::LookLeft, FrameId::IdleOpen, FrameId::LookRight, FrameId::IdleOpen}, {700, 300, 700, 300},
     Bubble::Question, kCalm | bit(Mood::Playful), kTraitCurious, kNone},
    {"哼小曲", {FrameId::Happy, FrameId::Wink, FrameId::Happy, FrameId::Laugh}, {600, 500, 600, 500}, Bubble::Note,
     bit(Mood::Content) | bit(Mood::Happy) | bit(Mood::Playful) | bit(Mood::Festive) | bit(Mood::Cozy), kTraitPlayful,
     kNone},
    {"伸懒腰", {FrameId::Yawn, FrameId::Sleepy, FrameId::IdleBlink, FrameId::IdleOpen}, {900, 900, 200, 200},
     Bubble::None, kAnyMood, kTraitLazy, kNone},
    {"打个小盹", {FrameId::Sleepy, FrameId::Sleep, FrameId::Sleep, FrameId::Sleepy}, {800, 1400, 1400, 600}, Bubble::Zzz,
     bit(Mood::Content) | bit(Mood::Sleepy) | bit(Mood::Cozy) | bit(Mood::Bored), kTraitLazy, kNone},
    {"发呆", {FrameId::Speechless, FrameId::IdleBlink, FrameId::Speechless, FrameId::IdleOpen}, {1500, 200, 900, 200},
     Bubble::Dots, bit(Mood::Content) | bit(Mood::Bored), -1, kNone},
    {"偷偷看你", {FrameId::LookRight, FrameId::Shy, FrameId::LookLeft, FrameId::IdleOpen}, {600, 900, 500, 200},
     Bubble::Heart, kCalm | bit(Mood::Lonely), kTraitClingy, kNone},
    {"臭美", {FrameId::Smug, FrameId::Wink, FrameId::Smug, FrameId::IdleOpen}, {900, 600, 600, 200}, Bubble::Star,
     bit(Mood::Content) | bit(Mood::Happy) | bit(Mood::Festive), -1, kNone},
    {"自己跳舞", {FrameId::TapLeft, FrameId::TapRight, FrameId::TapLeft, FrameId::Laugh}, {260, 260, 260, 800},
     Bubble::Note, bit(Mood::Playful) | bit(Mood::Happy) | bit(Mood::Festive), kTraitPlayful, kNone},
    {"听雨", {FrameId::Sleepy, FrameId::LookLeft, FrameId::Happy, FrameId::IdleOpen}, {1100, 900, 700, 200}, Bubble::Rain,
     bit(Mood::Cozy) | bit(Mood::Content), -1, kWet},
    {"数星星", {FrameId::Starry, FrameId::LookLeft, FrameId::Starry, FrameId::IdleOpen}, {1200, 600, 900, 200},
     Bubble::Star, kCalm | bit(Mood::Sleepy), kTraitCurious, kNight},
    {"陪你打工", {FrameId::WorkLeft, FrameId::WorkRight, FrameId::WorkLeft, FrameId::WorkRight}, {300, 300, 300, 300},
     Bubble::None, kCalm | bit(Mood::Worried), -1, kOwnerBusy},
    {"叹气", {FrameId::Sad, FrameId::Pout, FrameId::IdleBlink, FrameId::IdleOpen}, {1000, 900, 200, 200}, Bubble::Dots,
     bit(Mood::Lonely) | bit(Mood::Sulky) | bit(Mood::Grumpy), -1, kNone},
    {"想吃的", {FrameId::Hungry, FrameId::LookLeft, FrameId::Hungry, FrameId::IdleOpen}, {900, 500, 900, 200},
     Bubble::Food, bit(Mood::Hungry), -1, kNone},
    {"招手求关注", {FrameId::Wave, FrameId::LookRight, FrameId::Wave, FrameId::IdleOpen}, {900, 600, 900, 200},
     Bubble::Exclaim, bit(Mood::Lonely) | bit(Mood::Bored), kTraitClingy, kOwnerBusy},
    {"担心你", {FrameId::LookRight, FrameId::Sweat, FrameId::Pout, FrameId::IdleOpen}, {700, 900, 700, 200},
     Bubble::Sweat, bit(Mood::Worried), -1, kNone},
    {"热到融化", {FrameId::Sweat, FrameId::Sleepy, FrameId::Sweat, FrameId::IdleOpen}, {900, 800, 700, 200}, Bubble::Sun,
     bit(Mood::Grumpy) | bit(Mood::Content) | bit(Mood::Bored), -1, kHot},
    {"冷得发抖", {FrameId::Shock, FrameId::TapLeft, FrameId::TapRight, FrameId::Sad}, {250, 150, 150, 800},
     Bubble::Snow, kCalm | bit(Mood::Grumpy), -1, kCold},
    {"扭头不理你", {FrameId::LookLeft, FrameId::Pout, FrameId::LookLeft, FrameId::IdleOpen}, {900, 800, 700, 200},
     Bubble::Anger, bit(Mood::Sulky), kTraitTemper, kNone},
    {"看蝴蝶", {FrameId::LookLeft, FrameId::LookRight, FrameId::Starry, FrameId::Laugh}, {600, 600, 700, 600},
     Bubble::Question, kCalm | bit(Mood::Playful), kTraitCurious, kDayClear},
};
constexpr int kActivityCount = sizeof(kActivities) / sizeof(kActivities[0]);
constexpr uint8_t kButterfly = kActivityCount - 1;

uint8_t traitAt(const Traits& t, int i) {
  switch (i) {
    case kTraitPlayful: return t.playful;
    case kTraitClingy: return t.clingy;
    case kTraitLazy: return t.lazy;
    case kTraitCurious: return t.curious;
    default: return t.temper;
  }
}

// ------------------------------------------------------------ calendar
// Lunar festivals (Gregorian month*100+day) for 2025..2035:
// Spring Festival, Lantern, Dragon Boat, Qixi, Mid-Autumn.
constexpr uint16_t kLunar[][5] = {
    {129, 212, 531, 829, 1006},  // 2025
    {217, 303, 619, 819, 925},   // 2026
    {206, 220, 609, 808, 915},   // 2027
    {126, 209, 528, 826, 1003},  // 2028
    {213, 227, 616, 816, 922},   // 2029
    {203, 217, 605, 805, 912},   // 2030
    {123, 206, 624, 824, 1001},  // 2031
    {211, 225, 612, 812, 919},   // 2032
    {131, 214, 601, 801, 908},   // 2033
    {219, 305, 620, 820, 927},   // 2034
    {208, 222, 610, 810, 916},   // 2035
};
constexpr int kLunarFirstYear = 2025;
constexpr int kLunarYears = sizeof(kLunar) / sizeof(kLunar[0]);

uint16_t dayBefore(uint16_t md) {
  static constexpr uint8_t kDays[] = {0, 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
  const int m = md / 100, d = md % 100;
  if (d > 1) return static_cast<uint16_t>(md - 1);
  const int pm = m == 1 ? 12 : m - 1;
  return static_cast<uint16_t>(pm * 100 + kDays[pm]);
}

}  // namespace

// ================================================================ free helpers
uint8_t affectionTier(uint16_t a) {
  if (a >= 900) return 4;
  if (a >= 600) return 3;
  if (a >= 300) return 2;
  if (a >= 100) return 1;
  return 0;
}

const char* affectionTierNameZh(uint8_t tier) {
  static constexpr const char* kNames[] = {"初识", "熟悉", "亲近", "挚友", "家人"};
  return kNames[tier > 4 ? 4 : tier];
}

const char* moodNameZh(Mood m) {
  static constexpr const char* kNames[] = {"平静", "开心", "想玩", "无聊", "寂寞", "闹别扭", "困了",
                                           "担心你", "惬意", "过节", "饿了", "烦躁", "专注中"};
  static_assert(sizeof(kNames) / sizeof(kNames[0]) == static_cast<int>(Mood::Count), "mood names");
  return m < Mood::Count ? kNames[static_cast<int>(m)] : "";
}

const char* moodReasonZh(MoodReason r) {
  static constexpr const char* kNames[] = {"",         "肚子饿",   "夜深了",   "你忙太久了", "好久没理我",
                                           "一直没理我", "今天过节", "天气不好", "下雨天",     "好热",
                                           "好冷",     "心情低落", "心情很好", "没事做",     "番茄钟进行中"};
  static_assert(sizeof(kNames) / sizeof(kNames[0]) == static_cast<int>(MoodReason::Count), "reason names");
  return r < MoodReason::Count ? kNames[static_cast<int>(r)] : "";
}

Bubble moodBubble(Mood m) {
  switch (m) {
    case Mood::Happy: return Bubble::Note;
    case Mood::Playful: return Bubble::Star;
    case Mood::Bored: return Bubble::Dots;
    case Mood::Lonely: return Bubble::Dots;
    case Mood::Sulky: return Bubble::Anger;
    case Mood::Sleepy: return Bubble::Zzz;
    case Mood::Worried: return Bubble::Sweat;
    case Mood::Cozy: return Bubble::Rain;
    case Mood::Festive: return Bubble::Star;
    case Mood::Hungry: return Bubble::Food;
    case Mood::Grumpy: return Bubble::Anger;
    default: return Bubble::None;
  }
}

const char* weatherNameZh(WeatherKind w) {
  static constexpr const char* kNames[] = {"未知", "晴", "多云", "雨", "雷雨", "雪", "雾"};
  return w < WeatherKind::Count ? kNames[static_cast<int>(w)] : "";
}

const char* festivalNameZh(Festival f) {
  static constexpr const char* kNames[] = {"",     "元旦", "除夕", "春节", "元宵节", "情人节", "520",
                                           "端午", "七夕", "中秋", "国庆", "万圣节", "圣诞节", "生日"};
  static_assert(sizeof(kNames) / sizeof(kNames[0]) == static_cast<int>(Festival::Count), "festival names");
  return f < Festival::Count ? kNames[static_cast<int>(f)] : "";
}

const char* traitNameZh(int i) {
  static constexpr const char* kNames[] = {"爱玩", "粘人", "慵懒", "好奇", "脾气"};
  return i >= 0 && i < 5 ? kNames[i] : "";
}

void formatLine(LineId id, uint32_t value, char* out, int size) {
  if (!out || size <= 0) return;
  if (id >= LineId::Count) {
    out[0] = '\0';
    return;
  }
  const char* fmt = kLines[static_cast<int>(id)].zh;
  switch (id) {
    case LineId::HotOutside:
    case LineId::ColdOutside:
      std::snprintf(out, size_t(size), fmt, static_cast<int>(static_cast<int8_t>(value & 0xFF)));
      break;
    case LineId::Craving:
      std::snprintf(out, size_t(size), fmt,
                    value < static_cast<uint32_t>(items::FoodId::Count) ? items::kFoods[value].nameZh : "好吃的");
      break;
    case LineId::AffectionUp:
      std::snprintf(out, size_t(size), fmt, affectionTierNameZh(static_cast<uint8_t>(value)));
      break;
    default:
      std::snprintf(out, size_t(size), fmt, static_cast<unsigned>(value));
      break;
  }
}

LocalDate localDate(uint32_t unixSec, int32_t utcOffsetSeconds) {
  int64_t t = static_cast<int64_t>(unixSec) + utcOffsetSeconds;
  if (t < 0) t = 0;
  const int64_t days = t / 86400;
  const int64_t secs = t % 86400;
  // Civil-from-days (Howard Hinnant), valid for the unix era.
  const int64_t z = days + 719468;
  const int64_t era = z / 146097;
  const int64_t doe = z - era * 146097;
  const int64_t yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
  int64_t y = yoe + era * 400;
  const int64_t doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
  const int64_t mp = (5 * doy + 2) / 153;
  const int64_t d = doy - (153 * mp + 2) / 5 + 1;
  const int64_t m = mp + (mp < 10 ? 3 : -9);
  if (m <= 2) ++y;
  LocalDate out{};
  out.year = static_cast<uint16_t>(y);
  out.month = static_cast<uint8_t>(m);
  out.day = static_cast<uint8_t>(d);
  out.weekday = static_cast<uint8_t>((days + 4) % 7);  // 1970-01-01 was a Thursday
  out.hour = static_cast<uint8_t>(secs / 3600);
  out.minute = static_cast<uint8_t>((secs / 60) % 60);
  return out;
}

Festival festivalOn(const LocalDate& d, const LocalDate* birthday) {
  const uint16_t md = static_cast<uint16_t>(d.month * 100 + d.day);
  if (birthday && birthday->month == d.month && birthday->day == d.day && d.year > birthday->year)
    return Festival::PetBirthday;
  const int li = d.year - kLunarFirstYear;
  if (li >= 0 && li < kLunarYears) {
    const uint16_t* l = kLunar[li];
    if (md == dayBefore(l[0])) return Festival::SpringEve;
    if (md == l[0]) return Festival::SpringFestival;
    if (md == l[1]) return Festival::Lantern;
    if (md == l[2]) return Festival::DragonBoat;
    if (md == l[3]) return Festival::Qixi;
    if (md == l[4]) return Festival::MidAutumn;
  }
  switch (md) {
    case 101: return Festival::NewYear;
    case 214: return Festival::Valentine;
    case 520: return Festival::Day520;
    case 1001: return Festival::NationalDay;
    case 1031: return Festival::Halloween;
    case 1225: return Festival::Christmas;
    default: return Festival::None;
  }
}

Traits speciesTraits(sprites::SpeciesId sp) {
  return sp < sprites::SpeciesId::Count ? kSpeciesTraits[static_cast<int>(sp)] : Traits{50, 50, 50, 50, 50};
}

// ================================================================ engine side
uint32_t PetEngine::rand32() {
  // xorshift32; seeded from the pet's birth time so each pet has its own rhythm.
  rng_ ^= rng_ << 13;
  rng_ ^= rng_ >> 17;
  rng_ ^= rng_ << 5;
  return rng_;
}

void PetEngine::initPersonality(const Now& now) {
  rng_ = mix(s_.bornAt ^ 0x9e3779b9u) | 1u;
  lastInputSec_ = 0;
  stretchStartSec_ = now.sec;
  // A new session starts with a clean slate: nobody has been "ignored" yet.
  s_.lastAttentionUnix = now.sec;
  nextEvalMs_ = now.ms;
  evalStarted_ = false;
  nextActivityMs_ = now.ms + 8000;
  activity_ = 0xFF;
  mood_ = Mood::Content;
  moodReason_ = MoodReason::None;
  sulkForgiveLeft_ = 0;
  wasSulky_ = false;
  lastTickSec_ = now.sec;
  // Species temperament + a personal twist from the birth time (±10).
  const Traits base = speciesTraits(species());
  auto twist = [&](int i) { return clamp100(int(traitAt(base, i)) + int(mix(s_.bornAt + 77u * uint32_t(i)) % 21u) - 10); };
  traits_ = Traits{twist(0), twist(1), twist(2), twist(3), twist(4)};
  traitsSpecies_ = species();
}

void PetEngine::onOwnerActive(const Now& now) {
  // Work stretches end after a 5-minute gap.
  if (lastInputSec_ == 0 || now.sec >= lastInputSec_ + rules_.workBreakSeconds) stretchStartSec_ = now.sec;
  lastInputSec_ = now.sec;
}

uint32_t PetEngine::workStretchMinutes(const Now& now) const {
  if (lastInputSec_ == 0 || now.sec >= lastInputSec_ + rules_.ownerAwaySeconds) return 0;
  return now.sec > stretchStartSec_ ? (now.sec - stretchStartSec_) / 60u : 0u;
}

uint16_t PetEngine::workMinutesToday(const Now& now) const {
  return s_.workDay == dayIndex(now.sec) ? s_.workMinutesToday : 0;
}

uint32_t PetEngine::ignoredMinutes(const Now& now) const {
  return now.sec > s_.lastAttentionUnix ? (now.sec - s_.lastAttentionUnix) / 60u : 0u;
}

bool PetEngine::asleep(const Now& now) const {
  return focusPhase() == FocusPhase::Idle && now.sec >= s_.lastInteractionUnix + rules_.sleepAfterIdleSeconds;
}

void PetEngine::say(LineId id, uint32_t value) {
  push(GameEventKind::Say, static_cast<uint32_t>(id) | (value << 8));
}

void PetEngine::showBubble(Bubble b, uint32_t ms, uint8_t food) {
  bubble_ = b;
  bubbleFood_ = food;
  bubbleUntilMs_ = clockMs_ + ms;
}

void PetEngine::attention(const Now& now, int amount) {
  s_.lastAttentionUnix = now.sec;
  if (amount <= 0) return;
  const uint32_t day = dayIndex(now.sec);
  if (s_.affectionDay != day) {
    s_.affectionDay = day;
    s_.affectionToday = 0;
  }
  if (s_.affectionToday >= rules_.dailyAffectionCap || s_.affection >= kAffectionMax) return;
  const uint8_t before = affectionTier(s_.affection);
  const int room = int(rules_.dailyAffectionCap) - int(s_.affectionToday);
  const int add = amount < room ? amount : room;
  s_.affectionToday = static_cast<uint16_t>(s_.affectionToday + add);
  s_.affection = static_cast<uint16_t>(s_.affection + add > kAffectionMax ? kAffectionMax : s_.affection + add);
  const uint8_t after = affectionTier(s_.affection);
  if (after > before) {
    say(LineId::AffectionUp, after);
    showBubble(Bubble::Heart, 2500);
  }
  dirty_ = true;
}

void PetEngine::tickPersonality(const Now& now) {
  if (traitsSpecies_ != species()) {  // changed species: new temperament, same history
    const uint32_t keepAttention = s_.lastAttentionUnix;
    const uint32_t keepInput = lastInputSec_, keepStretch = stretchStartSec_;
    initPersonality(now);
    s_.lastAttentionUnix = keepAttention;
    lastInputSec_ = keepInput;
    stretchStartSec_ = keepStretch;
  }
  // Owner activity -> minutes worked today.
  if (now.sec > lastTickSec_) {
    const uint32_t dt = now.sec - lastTickSec_;
    lastTickSec_ = now.sec;
    if (lastInputSec_ != 0 && now.sec < lastInputSec_ + rules_.ownerAwaySeconds && dt < 600) {
      const uint32_t day = dayIndex(now.sec);
      if (s_.workDay != day) {
        s_.workDay = day;
        s_.workMinutesToday = 0;
      }
      workAccumSec_ += dt;
      while (workAccumSec_ >= 60) {
        workAccumSec_ -= 60;
        if (s_.workMinutesToday < 24 * 60) s_.workMinutesToday++;
        dirty_ = true;
      }
    }
  }
  // Own business: every so often, when nothing else is going on.
  if (now.ms >= nextActivityMs_) {
    bool active = false;
    activityFrame(now, active);
    const bool free = !active && !dragging_ && now.ms >= reactionUntilMs_ && focusPhase() == FocusPhase::Idle &&
                      !asleep(now);
    uint32_t gap = 7000u + traits_.lazy * 80u + rand32() % 8000u;
    if (mood_ == Mood::Bored || mood_ == Mood::Playful || mood_ == Mood::Lonely) gap /= 2;
    nextActivityMs_ = now.ms + gap;
    if (free) startActivity(now);
  }
  if (evalStarted_ && now.ms < nextEvalMs_) return;
  evalStarted_ = true;
  nextEvalMs_ = now.ms + rules_.moodEvalMs;
  evaluateMood(now);
  greetIfNewDay(now);
  maybeNag(now);
  maybeRandomEvent(now);
}

void PetEngine::evaluateMood(const Now& now) {
  const LocalDate d = localDate(now.sec, rules_.utcOffsetSeconds);
  const LocalDate born = localDate(s_.bornAt, rules_.utcOffsetSeconds);
  festival_ = festivalOn(d, s_.bornAt ? &born : nullptr);

  const bool ownerBusy = lastInputSec_ != 0 && now.sec < lastInputSec_ + rules_.ownerAwaySeconds;
  const uint32_t ignored = ignoredMinutes(now);
  const int lonelyAfter = int(rules_.lonelyAfterMin) - traits_.clingy / 5 + 10;  // clingy 100 -> 20 min sooner
  const int sulkAfter = int(rules_.sulkAfterMin) - traits_.temper / 4 + 12;
  const bool late = d.hour >= rules_.bedtimeHour || d.hour < 5;
  const bool wet = world_.weather == WeatherKind::Rain || world_.weather == WeatherKind::Snow;
  const bool storm = world_.weather == WeatherKind::Storm;
  const int temp = world_.temperatureC;
  const bool hot = temp != kNoTemperature && temp >= 31;
  const bool cold = temp != kNoTemperature && temp <= 2;

  Mood m = Mood::Content;
  MoodReason r = MoodReason::None;
  if (s_.satiety < rules_.hungryBelow) m = Mood::Hungry, r = MoodReason::LowSatiety;
  else if (focusPhase() == FocusPhase::Focus) m = Mood::Focused, r = MoodReason::Focus;
  else if (ownerBusy && workStretchMinutes(now) >= rules_.overworkMin && focusPhase() == FocusPhase::Idle)
    m = Mood::Worried, r = MoodReason::Overwork;
  else if (late && (ownerBusy || traits_.lazy >= 50)) m = Mood::Sleepy, r = MoodReason::LateNight;
  else if (ownerBusy && int(ignored) >= sulkAfter) m = Mood::Sulky, r = MoodReason::LongIgnored;
  else if (ownerBusy && int(ignored) >= lonelyAfter) m = Mood::Lonely, r = MoodReason::Ignored;
  else if (festival_ != Festival::None) m = Mood::Festive, r = MoodReason::Festival;
  else if (storm) m = traits_.temper >= 60 ? Mood::Grumpy : Mood::Cozy, r = MoodReason::BadWeather;
  else if (hot) m = Mood::Grumpy, r = MoodReason::HotDay;
  else if (wet) m = Mood::Cozy, r = MoodReason::CozyWeather;
  else if (cold) m = Mood::Cozy, r = MoodReason::ColdDay;
  else if (s_.mood < 35) m = Mood::Grumpy, r = MoodReason::LowMood;
  else if (s_.mood >= 85) m = traits_.playful >= 60 ? Mood::Playful : Mood::Happy, r = MoodReason::HighMood;
  else if (ownerBusy && int(ignored) >= 12 && traits_.playful >= 50) m = Mood::Bored, r = MoodReason::NothingToDo;

  if (m == mood_) {
    moodReason_ = r;
    return;
  }
  const Mood prev = mood_;
  mood_ = m;
  moodReason_ = r;
  moodSinceSec_ = now.sec;
  push(GameEventKind::MoodChanged, static_cast<uint32_t>(m));

  if (m == Mood::Sulky && !wasSulky_) {
    wasSulky_ = true;
    sulkForgiveLeft_ = static_cast<uint8_t>(1 + traits_.temper / 34 - (traits_.clingy > 60 ? 1 : 0));
    if (sulkForgiveLeft_ == 0) sulkForgiveLeft_ = 1;
  }
  if (m != Mood::Sulky && prev != Mood::Sulky && m != Mood::Lonely) wasSulky_ = false;
  // Entering a mood with something to say: say it right away (rate-limited by maybeNag).
  if (m == Mood::Focused) say(LineId::Focusing);
}

void PetEngine::greetIfNewDay(const Now& now) {
  if (asleep(now)) return;
  const bool ownerBusy = lastInputSec_ != 0 && now.sec < lastInputSec_ + rules_.ownerAwaySeconds;
  if (!ownerBusy && s_.greetedDay != 0) return;  // wait until someone is there
  const uint32_t day = dayIndex(now.sec);
  if (s_.greetedDay == day) return;
  s_.greetedDay = day;
  dirty_ = true;
  const LocalDate d = localDate(now.sec, rules_.utcOffsetSeconds);
  LineId hi = LineId::EveningHi;
  if (d.hour >= 5 && d.hour < 11) hi = LineId::MorningHi;
  else if (d.hour < 13 && d.hour >= 11) hi = LineId::NoonHi;
  else if (d.hour >= 13 && d.hour < 18) hi = LineId::AfternoonHi;
  else if (d.hour >= 23 || d.hour < 5) hi = LineId::NightHi;
  say(hi);
  react(FrameId::Wave, 1600, now);
  if (festival_ != Festival::None && s_.festivalDay != day) {
    s_.festivalDay = day;
    say(static_cast<LineId>(static_cast<int>(LineId::FestNewYear) + static_cast<int>(festival_) - 1));
    celebratePending_ = true;
    showBubble(Bubble::Star, 3000);
    s_.mood = clampMood(s_.mood, 10);
  }
  if (d.weekday == 5 && d.hour >= 9) say(LineId::FridayYay);
  if (!world_.doNotDisturb) {
    const int temp = world_.temperatureC;
    if (world_.weather == WeatherKind::Storm) say(LineId::StormOutside);
    else if (world_.weather == WeatherKind::Rain) say(LineId::RainOutside);
    else if (world_.weather == WeatherKind::Snow) say(LineId::SnowOutside);
    else if (temp != kNoTemperature && temp >= 31) say(LineId::HotOutside, static_cast<uint8_t>(temp));
    else if (temp != kNoTemperature && temp <= 2) say(LineId::ColdOutside, static_cast<uint8_t>(temp));
    else if (world_.weather == WeatherKind::Clear) say(LineId::NiceWeather);
  }
}

void PetEngine::maybeNag(const Now& now) {
  if (world_.doNotDisturb || !world_.reminders || asleep(now)) return;
  if (focusPhase() == FocusPhase::Focus) return;  // never interrupt a focus session
  const uint32_t gap = uint32_t(rules_.nagEveryMin) * 60u;
  auto due = [&](int kind) {
    if (lastNagSec_[kind] != 0 && now.sec < lastNagSec_[kind] + gap) return false;
    lastNagSec_[kind] = now.sec;
    return true;
  };
  switch (mood_) {
    case Mood::Worried:
      if (due(0)) {
        say(LineId::TakeABreak, workStretchMinutes(now));
        react(FrameId::Sweat, 1200, now);
        showBubble(Bubble::Sweat, 2500);
      }
      break;
    case Mood::Sleepy:
      if (due(1)) {
        say(LineId::GoToBed);
        react(FrameId::Yawn, 1500, now);
        showBubble(Bubble::Zzz, 2500);
      }
      break;
    case Mood::Lonely:
    case Mood::Sulky:
      if (due(2)) {
        say(mood_ == Mood::Lonely ? (chance(50) ? LineId::Lonely : LineId::SeeMe) : LineId::SulkHmph);
        startActivity(now);
      }
      break;
    case Mood::Hungry:
      if (due(3)) {
        say(LineId::Hungry);
        showBubble(Bubble::Food, 2500, static_cast<uint8_t>(favoriteFood()));
      }
      break;
    default:
      break;
  }
  // Long day: once when crossing the threshold.
  const uint16_t worked = workMinutesToday(now);
  if (worked >= rules_.longDayMin && longDayToldDay_ != s_.workDay) {
    longDayToldDay_ = s_.workDay;
    say(LineId::LongWorkDay, worked / 60u);
  }
}

void PetEngine::maybeRandomEvent(const Now& now) {
  if (rules_.randomEventsPerHour == 0 || asleep(now) || focusPhase() != FocusPhase::Idle) return;
  if (now.ms < reactionUntilMs_) return;
  // Probability per evaluation = events/hour * evalMs / 1 h.
  const uint32_t perMillion = uint32_t(rules_.randomEventsPerHour) * rules_.moodEvalMs * 10u / 36u;
  if (rand32() % 1000000u >= perMillion) return;
  const LocalDate d = localDate(now.sec, rules_.utcOffsetSeconds);
  const bool night = d.hour >= 19 || d.hour < 5;
  const bool cold = world_.temperatureC != kNoTemperature && world_.temperatureC <= 8;
  switch (rand32() % 8) {
    case 0: {
      const uint32_t coins = 1 + rand32() % 5;
      addCoins(coins);
      react(FrameId::Starry, 1400, now);
      showBubble(Bubble::Coin, 2000);
      say(LineId::FoundCoin, coins);
      break;
    }
    case 1:
      react(FrameId::Shock, 500, now);
      showBubble(Bubble::Exclaim, 900);
      say(cold || world_.weather == WeatherKind::Rain ? LineId::Sneeze : LineId::Hiccup);
      break;
    case 2:
      if (affectionTier(s_.affection) >= 1) {
        react(FrameId::Love, 1600, now);
        showBubble(Bubble::Heart, 2000);
        say(LineId::Daydream);
      }
      break;
    case 3:
      if (traits_.curious < 70) {
        react(FrameId::Shock, 900, now);
        showBubble(Bubble::Exclaim, 1200);
        say(LineId::BugScare);
      }
      break;
    case 4:
      cravingFood_ = static_cast<uint8_t>(favoriteFood());
      cravingUntilSec_ = now.sec + 15 * 60;
      react(FrameId::Hungry, 1400, now);
      showBubble(Bubble::Food, 3000, cravingFood_);
      say(LineId::Craving, cravingFood_);
      break;
    case 5:
      if (night) {
        react(FrameId::Starry, 2000, now);
        showBubble(Bubble::Star, 2000);
        say(LineId::Stargaze);
      }
      break;
    case 6:
      if (!night && world_.weather != WeatherKind::Rain && world_.weather != WeatherKind::Storm) {
        activity_ = kButterfly;
        activityStartMs_ = now.ms;
        say(LineId::Butterfly);
      }
      break;
    default:
      startActivity(now);
      break;
  }
}

void PetEngine::startActivity(const Now& now) {
  const LocalDate d = localDate(now.sec, rules_.utcOffsetSeconds);
  const bool night = d.hour >= 19 || d.hour < 5;
  const bool wet = world_.weather == WeatherKind::Rain || world_.weather == WeatherKind::Snow ||
                   world_.weather == WeatherKind::Storm;
  const bool busy = lastInputSec_ != 0 && now.sec < lastInputSec_ + rules_.ownerAwaySeconds;
  const int temp = world_.temperatureC;
  const bool hot = temp != kNoTemperature && temp >= 31;
  const bool cold = temp != kNoTemperature && temp <= 2;

  uint32_t weights[kActivityCount];
  uint32_t total = 0;
  for (int i = 0; i < kActivityCount; ++i) {
    const Activity& a = kActivities[i];
    uint32_t w = 10;
    if (a.moods != kAnyMood) w = (a.moods & bit(mood_)) ? 30 : 0;
    if (a.trait >= 0) w = w * (20u + traitAt(traits_, a.trait)) / 70u;
    if ((a.cond & kWet) && !wet) w = 0;
    if ((a.cond & kNight) && !night) w = 0;
    if ((a.cond & kOwnerBusy) && !busy) w = 0;
    if ((a.cond & kHot) && !hot) w = 0;
    if ((a.cond & kCold) && !cold) w = 0;
    if ((a.cond & kDayClear) && (night || wet)) w = 0;
    if (a.cond & (kWet | kHot | kCold)) w *= 2;  // weather-specific ones are the point when they apply
    weights[i] = w;
    total += w;
  }
  if (total == 0) return;
  uint32_t pick = rand32() % total;
  for (int i = 0; i < kActivityCount; ++i) {
    if (pick < weights[i]) {
      activity_ = static_cast<uint8_t>(i);
      activityStartMs_ = now.ms;
      return;
    }
    pick -= weights[i];
  }
}

FrameId PetEngine::activityFrame(const Now& now, bool& active) const {
  active = false;
  if (activity_ >= kActivityCount) return FrameId::IdleOpen;
  const Activity& a = kActivities[activity_];
  uint32_t t = now.ms - activityStartMs_;
  for (int i = 0; i < 4; ++i) {
    if (t < a.ms[i]) {
      active = true;
      return a.f[i];
    }
    t -= a.ms[i];
  }
  return FrameId::IdleOpen;
}

const char* PetEngine::activityNameZh(const Now& now) const {
  bool active = false;
  activityFrame(now, active);
  return active ? kActivities[activity_].nameZh : nullptr;
}

BubbleView PetEngine::bubble(const Now& now) const {
  BubbleView v;
  v.phase = static_cast<uint8_t>((now.ms / 450) % 2);
  if (now.ms < bubbleUntilMs_) {
    v.id = bubble_;
    v.food = bubbleFood_;
    return v;
  }
  if (now.ms < reactionUntilMs_) return v;  // reactions speak for themselves
  if (asleep(now)) {
    v.id = Bubble::Zzz;
    return v;
  }
  bool active = false;
  activityFrame(now, active);
  if (active) {
    v.id = kActivities[activity_].bubble;
    if (v.id == Bubble::Food) v.food = static_cast<uint8_t>(favoriteFood());
    if (v.id == Bubble::Rain && world_.weather == WeatherKind::Snow) v.id = Bubble::Snow;
    return v;
  }
  // Ambient mood hint: a short bubble every ~9 s.
  if (now.ms % 9000 < 1600) {
    v.id = moodBubble(mood_);
    if (v.id == Bubble::Food) v.food = static_cast<uint8_t>(favoriteFood());
    if (mood_ == Mood::Cozy && world_.weather == WeatherKind::Snow) v.id = Bubble::Snow;
    if (mood_ == Mood::Cozy && moodReason_ == MoodReason::ColdDay) v.id = Bubble::Snow;
    if (mood_ == Mood::Grumpy && moodReason_ == MoodReason::HotDay) v.id = Bubble::Sun;
  }
  return v;
}

// ---------------------------------------------------------------- gestures
void PetEngine::onGesture(const GestureEvent& g, const Now& now) {
  clockMs_ = now.ms;
  if (g.kind >= Gesture::Count) return;
  const int gi = static_cast<int>(g.kind);
  auto cooled = [&](uint32_t ms) {
    if (now.ms < gestureCooldownMs_[gi]) return false;
    gestureCooldownMs_[gi] = now.ms + ms;
    return true;
  };
  // Lines are rate-limited separately so repeated gestures don't spam toasts.
  auto line = [&](LineId id, uint32_t value = 0) {
    static_assert(static_cast<int>(LineId::Count) <= 64, "line cooldown table");
    if (now.ms < lineCooldownMs_[static_cast<int>(id)]) return;
    lineCooldownMs_[static_cast<int>(id)] = now.ms + 30000;
    say(id, value);
  };
  const bool sleeping = asleep(now);
  const Traits& t = traits_;
  const bool wake = g.kind != Gesture::Gaze && g.kind != Gesture::HoverLeave && g.kind != Gesture::HoverEnter &&
                    g.kind != Gesture::Startle;
  if (wake) {
    s_.lastInteractionUnix = now.sec;
    activity_ = 0xFF;
  }

  switch (g.kind) {
    case Gesture::Gaze:
      if (sleeping || now.ms < reactionUntilMs_) break;
      if (t.curious < 30 && !chance(40)) break;
      gazeDir_ = g.dir < 0 ? -1 : (g.dir > 0 ? 1 : 0);
      gazeUntilMs_ = now.ms + 1200 + t.curious * 10u;
      break;

    case Gesture::HoverEnter:
      if (!cooled(5000)) break;
      if (sleeping) {
        if (t.curious >= 60) react(FrameId::Sleepy, 800, now);  // one eye open
        break;
      }
      if (mood_ == Mood::Sulky && sulkForgiveLeft_ > 0) {
        react(FrameId::LookLeft, 900, now);  // turns away
        showBubble(Bubble::Anger, 1200);
      } else if (t.clingy >= 60) {
        react(FrameId::Happy, 700, now);
        showBubble(Bubble::Heart, 1000);
      } else if (t.curious >= 60) {
        react(g.dir < 0 ? FrameId::LookLeft : FrameId::LookRight, 700, now);
        showBubble(Bubble::Question, 900);
      } else {
        react(FrameId::Wink, 500, now);
      }
      break;

    case Gesture::HoverStay:
      if (sleeping || !cooled(10000)) break;
      attention(now, 1);
      if (mood_ == Mood::Sulky && sulkForgiveLeft_ > 0) {
        react(FrameId::Pout, 900, now);
      } else if (t.clingy >= 50) {
        react(FrameId::Shy, 1000, now);
        showBubble(Bubble::Heart, 1200);
      } else {
        react(FrameId::Happy, 700, now);
      }
      break;

    case Gesture::HoverLeave:
      if (sleeping || !cooled(6000)) break;
      if (t.clingy >= 65 && affectionTier(s_.affection) >= 2) react(FrameId::Sad, 600, now);
      else if (t.curious >= 50) react(g.dir < 0 ? FrameId::LookLeft : FrameId::LookRight, 600, now);
      break;

    case Gesture::Rub:
      if (sleeping) {
        react(FrameId::Sleepy, 1000, now);
        showBubble(Bubble::Zzz, 900);
        line(LineId::WakeGently);
        break;
      }
      if (t.temper >= 75 && g.strength > 24) {
        react(FrameId::Angry, 800, now);
        showBubble(Bubble::Anger, 900);
        break;
      }
      onPat(now);
      if (now.ms - lastPatGestureMs_ > 2000) {
        lastPatGestureMs_ = now.ms;
        attention(now, 1);
      }
      if (patAccumMs_ > 1000) showBubble(Bubble::Heart, 600);
      break;

    case Gesture::DoubleClick:
      if (!cooled(500)) break;
      if (tapsInWindow_ > 0) tapsInWindow_--;  // the first click already counted as a tap
      if (sulkForgiveLeft_ > 0) break;          // still sulking: the Touch handled it
      attention(now, 2);
      if (t.lazy >= 70 && chance(50)) {
        react(FrameId::Yawn, 1000, now);
        line(LineId::LazyNo);
      } else {
        react(FrameId::Laugh, 1000, now);
        showBubble(Bubble::Star, 1000);
        line(LineId::HighFive);
        s_.mood = clampMood(s_.mood, 2);
      }
      break;

    case Gesture::LongPressStart:
      holdMs_ = 0;
      if (sleeping) {
        react(FrameId::Shock, 600, now);
        break;
      }
      react(FrameId::Pat, 500, now);
      attention(now, 0);
      break;

    case Gesture::LongPressHold: {
      const uint32_t held = uint32_t(g.strength) * 100u;
      const bool crossed3s = holdMs_ < 3000 && held >= 3000;
      const bool crossed7s = holdMs_ < 7000 && held >= 7000;
      holdMs_ = held;
      if (t.temper >= 65 && held >= 7000) {
        if (crossed7s) {
          line(LineId::HugLetGo);
          showBubble(Bubble::Anger, 1500);
        }
        react(FrameId::Angry, 400, now);
        break;
      }
      if (held >= 3000) {
        if (crossed3s) {
          attention(now, 3);
          line(LineId::HugLong);
          s_.mood = clampMood(s_.mood, 3);
        }
        react(FrameId::Love, 400, now);
        showBubble(Bubble::Heart, 500);
      } else {
        onPat(now);
      }
      break;
    }

    case Gesture::LongPressEnd:
      if (holdMs_ >= 3000 && !(t.temper >= 65 && holdMs_ >= 7000)) react(FrameId::Happy, 800, now);
      holdMs_ = 0;
      break;

    case Gesture::DragStart:
      dragging_ = true;
      shaken_ = false;
      attention(now, 0);
      if (t.playful >= 60) {
        react(FrameId::Laugh, 700, now);
        line(LineId::DragWhee);
      } else {
        react(FrameId::Shock, 700, now);
        showBubble(Bubble::Exclaim, 900);
        if (!sleeping) line(LineId::DragScared);
      }
      break;

    case Gesture::DragShake:
      if (!cooled(400)) break;
      shaken_ = true;
      react(FrameId::Dizzy, 900, now);
      showBubble(Bubble::Spiral, 900);
      if (g.strength >= 3) line(LineId::DragDizzy);
      break;

    case Gesture::DragEnd:
      dragging_ = false;
      if (shaken_) {
        react(FrameId::Dizzy, 1100, now);
        showBubble(Bubble::Spiral, 1100);
      } else if (t.playful >= 60) {
        react(FrameId::Happy, 700, now);
      } else {
        react(FrameId::Sweat, 800, now);
        line(LineId::PutDown);
      }
      shaken_ = false;
      break;

    case Gesture::Fling:
      dragging_ = false;
      shaken_ = false;
      if (t.temper >= 75) {
        react(FrameId::Angry, 1200, now);
        showBubble(Bubble::Anger, 1200);
      } else if (t.playful >= 55) {
        react(FrameId::Laugh, 1400, now);
        showBubble(Bubble::Star, 1200);
        line(LineId::FlingAgain);
        attention(now, 1);
      } else {
        react(FrameId::Shock, 1200, now);
        showBubble(Bubble::Exclaim, 1200);
      }
      break;

    case Gesture::Bump:
      if (!cooled(300)) break;
      react(FrameId::Dizzy, 700, now);
      showBubble(Bubble::Spiral, 700);
      line(LineId::Bonk);
      break;

    case Gesture::Tickle:
      if (sleeping) {
        react(FrameId::Sleepy, 800, now);
        break;
      }
      if (now.ms - tickleWindowMs_ > 2000) tickles_ = 0;
      tickleWindowMs_ = now.ms;
      ++tickles_;
      if (tickles_ >= 14) {
        react(FrameId::Dizzy, 900, now);
        line(LineId::TickleStop);
      } else {
        react(FrameId::Laugh, 600, now);
        showBubble(Bubble::Note, 600);
        if (tickles_ == 3) line(LineId::TickleLaugh);
        if (tickles_ % 4 == 0) attention(now, 1);
      }
      break;

    case Gesture::Startle:
      if (sleeping || now.ms < reactionUntilMs_ || !cooled(15000)) break;
      if (chance(100u - t.curious)) {
        react(FrameId::Shock, 700, now);
        showBubble(Bubble::Exclaim, 800);
      }
      break;

    default:
      break;
  }
  dirty_ = true;
}

}  // namespace pixelpetie
