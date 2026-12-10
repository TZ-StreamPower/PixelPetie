#pragma once
#include <cstdint>

#include "pixelpetie/item_data.h"
#include "pixelpetie/sprite_data.h"

// Personality & mood system: the pet reads the real world (time of day,
// weather, special dates), how long its owner has been working, how long it
// has been ignored, random little events and its own species temperament,
// and turns that into a mood, idle "own business" activities, speech lines
// and the way it answers mouse / touch gestures.
//
// Everything here is platform-neutral data; the logic lives in PetEngine
// (personality.cpp) so desktop, CoreS3 and iOS behave identically.
namespace pixelpetie {

// ---------------------------------------------------------------- world input
enum class WeatherKind : uint8_t { Unknown, Clear, Cloudy, Rain, Storm, Snow, Fog, Count };
constexpr int8_t kNoTemperature = -128;

// What the platform knows about the outside world. Refresh whenever you like.
struct WorldInfo {
  WeatherKind weather = WeatherKind::Unknown;
  int8_t temperatureC = kNoTemperature;
  bool doNotDisturb = false;  // user setting / fullscreen app: no reminders, no attention seeking
  bool reminders = true;      // "take a break" / "go to bed" nudges
};

// ---------------------------------------------------------------- temperament
// 0..100 each. Species give the base, every pet gets a small personal twist.
struct Traits {
  uint8_t playful;  // 爱玩：more games, likes being flung around
  uint8_t clingy;   // 粘人：gets lonely sooner, forgives faster, loves hovering
  uint8_t lazy;     // 慵懒：naps, yawns, fewer own-business activities
  uint8_t curious;  // 好奇：follows the cursor, looks around, rarely startled
  uint8_t temper;   // 脾气：sulks longer, dislikes rough handling
};

enum class Mood : uint8_t {
  Content,  // 平静
  Happy,    // 开心
  Playful,  // 想玩
  Bored,    // 无聊
  Lonely,   // 寂寞：ignored while the owner is busy
  Sulky,    // 闹别扭：ignored for a long time
  Sleepy,   // 困了：late night
  Worried,  // 担心你：owner has worked too long without a break
  Cozy,     // 惬意：rain / snow / cold outside
  Festive,  // 过节
  Hungry,   // 饿了
  Grumpy,   // 烦躁：low mood, heat wave, storm
  Focused,  // 陪你专注：pomodoro running
  Count
};

// Why the current mood was chosen (shown under the mood in the menu).
enum class MoodReason : uint8_t {
  None, LowSatiety, LateNight, Overwork, Ignored, LongIgnored, Festival, BadWeather, CozyWeather, HotDay, ColdDay,
  LowMood, HighMood, NothingToDo, Focus, Count
};

// Little pixel icons that float next to the pet's head.
enum class Bubble : uint8_t {
  None, Heart, Note, Zzz, Exclaim, Question, Dots, Anger, Sweat, Rain, Sun, Snow, Star, Coin, Food, Spiral, Count
};

struct BubbleView {
  Bubble id = Bubble::None;
  uint8_t food = 0;   // FoodId when id == Food
  uint8_t phase = 0;  // 0/1 bob animation
};

// Special days (local calendar). Lunar festivals use a table for 2025-2035.
enum class Festival : uint8_t {
  None, NewYear, SpringEve, SpringFestival, Lantern, Valentine, Day520, DragonBoat, Qixi, MidAutumn, NationalDay,
  Halloween, Christmas, PetBirthday, Count
};

// ---------------------------------------------------------------- gestures
// Lightweight mouse / touch gestures recognised by the platform layer.
enum class Gesture : uint8_t {
  HoverEnter,      // cursor moved onto the pet
  HoverStay,       // cursor rested on the pet for a while
  HoverLeave,      // cursor left; dir = -1 left / +1 right
  Rub,             // cursor moved back and forth over the pet (no button)
  DoubleClick,     // second click of a double click (the first one is a normal Touch)
  LongPressStart,  // button held still on the pet
  LongPressHold,   // repeated while held; strength = held time in 100 ms
  LongPressEnd,
  DragStart,       // picked up
  DragShake,       // shaken while held; strength = shake intensity
  DragEnd,         // put down gently
  Fling,           // thrown; strength = speed in px/100 ms
  Bump,            // hit a screen edge after a fling
  Tickle,          // mouse wheel over the pet
  Startle,         // cursor rushed at the pet from afar
  Gaze,            // cursor is somewhere to the left / right; dir = -1 / +1
  Count
};

struct GestureEvent {
  Gesture kind;
  int8_t dir = 0;
  uint16_t strength = 0;
};

// ---------------------------------------------------------------- speech
// Short lines the pet says (UI shows them as a toast / speech bubble).
// GameEventKind::Say carries the LineId; some lines take a number (minutes).
enum class LineId : uint8_t {
  MorningHi, NoonHi, AfternoonHi, EveningHi, NightHi,
  GoToBed, TakeABreak, LongWorkDay, Hungry, Lonely, SeeMe, SulkHmph, SulkForgive, MissedYou,
  RainOutside, StormOutside, SnowOutside, HotOutside, ColdOutside, NiceWeather,
  FestNewYear, FestSpringEve, FestSpring, FestLantern, FestValentine, Fest520, FestDragonBoat, FestQixi,
  FestMidAutumn, FestNational, FestHalloween, FestChristmas, FestBirthday,
  FoundCoin, Sneeze, Daydream, BugScare, Craving, CravingMet, Hiccup, Stargaze, Butterfly,
  DragWhee, DragScared, DragDizzy, PutDown, FlingAgain, Bonk, TickleLaugh, TickleStop, HugLong, HugLetGo,
  HighFive, LazyNo, WakeGently, Focusing, FridayYay, AffectionUp,
  Count
};

// Affection (亲密度) tiers.
constexpr uint16_t kAffectionMax = 1000;
uint8_t affectionTier(uint16_t affection);  // 0..4
const char* affectionTierNameZh(uint8_t tier);

const char* moodNameZh(Mood m);
const char* moodReasonZh(MoodReason r);
Bubble moodBubble(Mood m);
const char* weatherNameZh(WeatherKind w);
const char* festivalNameZh(Festival f);
const char* traitNameZh(int index);  // 0..4 in Traits order
// Line text; `value` fills a %u in lines that take a number.
void formatLine(LineId id, uint32_t value, char* out, int size);

// Calendar helpers (exposed for tests / UI).
struct LocalDate {
  uint16_t year;
  uint8_t month, day, weekday;  // weekday 0 = Sunday
  uint8_t hour, minute;
};
LocalDate localDate(uint32_t unixSec, int32_t utcOffsetSeconds);
Festival festivalOn(const LocalDate& d, const LocalDate* birthday);

Traits speciesTraits(sprites::SpeciesId sp);

}  // namespace pixelpetie
