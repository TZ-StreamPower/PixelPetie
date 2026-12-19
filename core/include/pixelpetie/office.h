#pragma once
// Cubiclings (卷王小崽) work economy: focus time becomes your coworkers' wages.
// See docs/prd/cubiclings-ios-v1.md. Platform-independent and deterministic:
// every call takes "now" from the platform, nothing here reads a clock.
//
// Money is kept in milli-coins (1 coin = 1000) so per-second idle income and
// percentage bonuses never lose fractions.
#include <cstddef>
#include <cstdint>

#include "pixelpetie/clock.h"

namespace pixelpetie {
namespace office {

constexpr int kCoworkerCount = 24;   // 18 base (one per species, sprites::SpeciesId order) + packs
constexpr int kBaseCoworkerCount = 18;
constexpr int kCompanyCount = 5;
constexpr int kMaxDesks = 12;
constexpr uint8_t kNone = 0xFF;      // empty desk / no coworker
constexpr uint64_t kMilli = 1000;

enum class WorkStyle : uint8_t { Grinder, Balanced, Slacker, Count };  // 卷王 / 均衡 / 摸鱼
enum class Rarity : uint8_t { N, R, SR, SSR, Count };

struct CoworkerDef {
  const char* id;
  const char* jobEn;
  const char* jobZhHant;
  WorkStyle style;
  Rarity rarity;
  bool free;     // available without the full-game unlock
  uint8_t pack;  // 0 = base game; otherwise needs that coworker pack (see packEntitlement)
};

struct CompanyDef {
  const char* id;
  const char* nameEn;
  const char* nameZhHant;
  uint8_t desks;
  uint16_t multiplier;  // wages and prices scale by this
  uint32_t hopCost;     // coins needed to job-hop to the next company (0 = last)
  Rarity reqRarity;     // ...plus this many coworkers at desks of at least this rarity
  uint8_t reqCount;
};

extern const CoworkerDef kCoworkers[kCoworkerCount];
extern const CompanyDef kCompanies[kCompanyCount];

// Coworker indices that the code refers to by name.
enum : uint8_t { kMochi = 0, kOfficeCat = 11, kLazyBear = 12 };

// Store entitlements, set by the platform after it verifies a purchase.
enum Entitlement : uint8_t { kFullGame = 1u << 0, kSupporter = 1u << 1, kPack1 = 1u << 2, kPack2 = 1u << 3 };

// Entitlement bit that unlocks a coworker pack (pack 1 = "Pantry Pals", pack 2 = "Remote Crew").
constexpr uint8_t packEntitlement(uint8_t pack) { return pack == 1 ? kPack1 : pack == 2 ? kPack2 : 0; }

// All balancing numbers. Tests and tools/office_sim.cpp read from here.
struct Economy {
  uint32_t wageMilli[static_cast<int>(Rarity::Count)] = {1000, 3000, 8000, 20000};  // per work-minute
  uint16_t focusPct[static_cast<int>(WorkStyle::Count)] = {150, 100, 70};
  uint16_t idlePct[static_cast<int>(WorkStyle::Count)] = {0, 10, 20};
  uint32_t offlineCapSec = 8 * 3600;
  uint16_t hirePriceMinutes = 60;  // hire price = this many minutes of the coworker's base wage
  uint8_t levelBonusPct = 10;      // per level above 1
  uint8_t maxLevel = 10;
  uint8_t perfectBonusPct = 10;    // finishing a full focus session
  uint32_t candidateIntervalSec = 90;
  uint16_t rarityWeight[static_cast<int>(Rarity::Count)] = {70, 22, 7, 1};
  uint8_t minFocusMin = 1;
  uint8_t maxFocusMin = 120;
  // Work orders (工单): closing a to-do pays this many minutes of the current
  // focus rate, for the first few each local day. More can be closed; they just don't pay.
  uint8_t orderBonusMinutes = 5;
  uint8_t ordersPerDay = 3;
};

struct OfficeState {
  uint16_t version = 1;
  uint8_t company = 0;
  uint8_t entitlements = 0;
  uint8_t tutorialHireUsed = 0;
  uint32_t seed = 0x5EED1234u;
  int32_t utcOffsetSec = 0;  // the platform keeps this current

  uint64_t walletMilli = 0;    // spendable; reset on a job hop
  uint64_t lifetimeMilli = 0;  // never reset
  uint32_t hops = 0;

  uint8_t desks[kMaxDesks];         // coworker index or kNone
  uint8_t level[kCoworkerCount];    // 0 = never hired; kept across job hops
  uint64_t earnedMilli[kCoworkerCount];  // lifetime per coworker

  // Idle / offline settlement.
  uint32_t lastSettleSec = 0;

  // Focus session (wall clock based; survives the app being killed).
  uint8_t focusing = 0;
  uint8_t paused = 0;
  uint32_t focusStartSec = 0;
  uint32_t focusPlannedSec = 0;
  uint32_t pausedAtSec = 0;
  uint32_t pausedTotalSec = 0;
  uint32_t creditedMin = 0;
  uint64_t sessionMilli = 0;

  // Conveyor: the slot whose candidate was already hired (no double hiring).
  uint32_t lastHiredSlot = 0xFFFFFFFFu;

  // Today (local day) for the payslip.
  uint32_t day = 0;
  uint32_t todayFocusMin = 0;
  uint16_t todaySessions = 0;
  uint8_t todayOrders = 0;  // work orders that paid a bonus today
  uint64_t todayMilli = 0;
  uint64_t todayByMilli[kCoworkerCount];
  // This month (local), for "employee of the month".
  uint32_t month = 0;  // year * 12 + (month - 1)
  uint64_t monthByMilli[kCoworkerCount];

  OfficeState();
};

struct Candidate {
  uint32_t slot = 0;          // conveyor slot (now / interval)
  uint8_t coworker = kNone;
  bool locked = false;        // needs the full game; shown as a silhouette
  bool rehire = false;        // hired before (level is kept)
  bool atDesk = false;        // already working here: hiring levels them up
  uint64_t priceMilli = 0;
  uint32_t secondsLeft = 0;   // until the next candidate walks in
};

enum class HireResult : uint8_t { Hired, LeveledUp, Rehired, Gone, Locked, NoDesk, TooPoor, MaxLevel };
enum class HopResult : uint8_t { Hopped, LastCompany, Locked, TooPoor, MissingCoworkers };

struct Payslip {
  uint32_t day;  // local days since 1970-01-01
  uint32_t focusMin;
  uint16_t sessions;
  uint8_t orders;  // work orders closed with a bonus
  uint64_t earnedMilli;
  uint8_t bestToday;   // kNone if nobody earned
  uint8_t bestMonth;
  uint8_t company;
  uint64_t lifetimeMilli;
};

class Office {
 public:
  explicit Office(const Economy& econ = Economy());

  // A new player: Petie sits at the first desk.
  void start(Now now, uint32_t seed);
  void load(const OfficeState& s) { s_ = s; }
  const OfficeState& state() const { return s_; }
  const Economy& economy() const { return econ_; }

  void setUtcOffset(int32_t sec) { s_.utcOffsetSec = sec; }
  void setEntitlements(uint8_t bits) { s_.entitlements = bits; }
  bool fullGame() const { return (s_.entitlements & kFullGame) != 0; }
  // Whether this coworker can be hired with the current entitlements.
  bool available(uint8_t coworker) const;

  // Call on launch, on resume and every few seconds while visible. Pays idle
  // income (capped), credits focus minutes, and rolls the day/month.
  void settle(Now now);

  // Focus timer.
  bool startFocus(Now now, uint8_t minutes);
  void pauseFocus(Now now);
  void resumeFocus(Now now);
  // Ends the session early or after it is done; returns the coins it earned.
  uint64_t endFocus(Now now);
  bool focusing() const { return s_.focusing != 0; }
  uint32_t focusRemainingSec(Now now) const;
  uint64_t sessionMilli() const { return s_.sessionMilli; }

  // Income per work-minute right now (all desks, company multiplier).
  uint64_t focusRateMilli() const;
  uint64_t idleRateMilliPerMin() const;
  uint64_t coworkerRateMilli(uint8_t coworker, bool focus) const;

  // Conveyor.
  Candidate candidate(Now now) const;
  HireResult hire(Now now);
  uint64_t priceMilli(uint8_t coworker) const;
  bool dismiss(uint8_t desk);  // frees a desk; the coworker keeps their level

  // Job hop.
  HopResult canHop() const;
  HopResult hop();

  int deskCount() const { return kCompanies[s_.company].desks; }
  int freeDesk() const;
  int deskOf(uint8_t coworker) const;

  // Work orders. The platform keeps the to-do list (titles never reach the
  // core); it calls completeOrder when one is ticked off. Returns the bonus
  // paid, 0 once today's paid orders are used up.
  uint64_t orderBonusMilli() const;
  uint64_t completeOrder(Now now);
  int ordersLeftToday(Now now) const;

  Payslip payslip() const;

  static uint32_t localDay(uint32_t unixSec, int32_t utcOffsetSec);
  static uint32_t monthOfDay(uint32_t day);

 private:
  void rollCalendar(Now now);
  void pay(uint64_t perCoworker[kCoworkerCount]);
  void creditFocus(Now now);
  uint32_t focusElapsedSec(Now now) const;

  Economy econ_;
  OfficeState s_;
};

// Save format: "key=value\n", unknown keys ignored, missing keys keep defaults.
size_t encodeOffice(const OfficeState& s, char* buf, size_t size);
bool decodeOffice(const char* text, OfficeState& out);
constexpr size_t kOfficeSaveSize = 4096;

}  // namespace office
}  // namespace pixelpetie
