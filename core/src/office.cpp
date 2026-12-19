#include "pixelpetie/office.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace pixelpetie {
namespace office {

using W = WorkStyle;
using R = Rarity;

// Index < kBaseCoworkerCount = sprites::SpeciesId. Style follows the temperament table in
// personality.cpp (lazy >= 60 -> slacker) with a few role-flavoured picks.
const CoworkerDef kCoworkers[kCoworkerCount] = {
    {"mochi", "Intern", "實習生", W::Balanced, R::N, true, 0},
    {"daifuku", "Receptionist", "前台", W::Slacker, R::N, false, 0},
    {"sakuramochi", "Copywriter", "文案", W::Balanced, R::N, false, 0},
    {"cat", "Designer", "設計師", W::Slacker, R::R, false, 0},
    {"dog", "Sales", "業務", W::Grinder, R::R, false, 0},
    {"mouse", "Accountant", "會計", W::Grinder, R::R, false, 0},
    {"bunny", "Office Admin", "行政", W::Balanced, R::N, false, 0},
    {"frog", "Support", "客服", W::Grinder, R::N, false, 0},
    {"penguin", "DevOps", "維運", W::Balanced, R::R, false, 0},
    {"duck", "QA (rubber duck)", "測試（小黃鴨除錯法）", W::Balanced, R::R, false, 0},
    {"ghost", "Night Shift", "夜班", W::Grinder, R::SR, false, 0},
    {"office_cat", "Programmer", "工程師", W::Grinder, R::N, true, 0},
    {"lazy_bear", "Chief Slacking Officer", "帶薪摸魚專員", W::Slacker, R::N, true, 0},
    {"rage_face", "Product Manager", "產品經理", W::Grinder, R::SR, false, 0},
    {"jinx", "Scapegoat", "背鍋俠", W::Balanced, R::R, false, 0},
    {"silly_bean", "The Boss", "老闆", W::Balanced, R::SSR, false, 0},
    {"panda", "Team Lead", "主管", W::Slacker, R::SR, false, 0},
    {"capybara", "HR", "人資", W::Slacker, R::SR, false, 0},
    // Pack 1 "Pantry Pals" (茶水間): alternate skins of base species, see office_c.cpp.
    {"barista", "Barista", "咖啡師", W::Grinder, R::R, false, 1},
    {"friday_cat", "Events Planner", "活動企劃", W::Slacker, R::SR, false, 1},
    {"onsen_capybara", "Wellness Coach", "健康顧問", W::Balanced, R::SR, false, 1},
    // Pack 2 "Remote Crew" (遠端小組): work from anywhere, also alternate skins.
    {"nomad_husky", "Digital Nomad", "數位遊牧", W::Balanced, R::R, false, 2},
    {"timezone_ghost", "Overseas Engineer", "海外工程師", W::Grinder, R::SR, false, 2},
    {"pajama_bear", "Remote Worker", "居家辦公", W::Slacker, R::R, false, 2},
};

const CompanyDef kCompanies[kCompanyCount] = {
    {"workshop", "Garage Workshop", "小作坊", 3, 1, 600, R::R, 1},
    {"startup", "Startup", "新創公司", 5, 2, 4000, R::R, 2},
    {"bigtech", "Big Tech", "大廠", 7, 4, 40000, R::SR, 1},
    {"public", "Listed Company", "上市公司", 9, 8, 300000, R::SR, 2},
    {"own", "Your Own Company", "自己當老闆", 12, 16, 0, R::N, 0},
};

namespace {

uint32_t mix(uint32_t x) {
  x ^= x >> 16;
  x *= 0x7feb352dU;
  x ^= x >> 15;
  x *= 0x846ca68bU;
  x ^= x >> 16;
  return x;
}

int ri(Rarity r) { return static_cast<int>(r); }
int si(WorkStyle w) { return static_cast<int>(w); }

}  // namespace

OfficeState::OfficeState() {
  std::memset(desks, kNone, sizeof(desks));
  std::memset(level, 0, sizeof(level));
  std::memset(earnedMilli, 0, sizeof(earnedMilli));
  std::memset(todayByMilli, 0, sizeof(todayByMilli));
  std::memset(monthByMilli, 0, sizeof(monthByMilli));
}

Office::Office(const Economy& econ) : econ_(econ) {}

uint32_t Office::localDay(uint32_t unixSec, int32_t utcOffsetSec) {
  const int64_t t = static_cast<int64_t>(unixSec) + utcOffsetSec;
  return t <= 0 ? 0 : static_cast<uint32_t>(t / 86400);
}

uint32_t Office::monthOfDay(uint32_t day) {
  // Civil-from-days (Howard Hinnant), enough for year * 12 + month.
  int64_t z = static_cast<int64_t>(day) + 719468;
  const int64_t era = z / 146097;
  const int64_t doe = z - era * 146097;
  const int64_t yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
  int64_t y = yoe + era * 400;
  const int64_t doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
  const int64_t mp = (5 * doy + 2) / 153;
  const int64_t m = mp + (mp < 10 ? 3 : -9);
  if (m <= 2) ++y;
  return static_cast<uint32_t>(y * 12 + (m - 1));
}

void Office::start(Now now, uint32_t seed) {
  const int32_t tz = s_.utcOffsetSec;
  const uint8_t ent = s_.entitlements;
  s_ = OfficeState();
  s_.utcOffsetSec = tz;
  s_.entitlements = ent;
  s_.seed = seed ? seed : 0x5EED1234u;
  s_.desks[0] = kMochi;
  s_.level[kMochi] = 1;
  s_.lastSettleSec = now.sec;
  s_.day = localDay(now.sec, tz);
  s_.month = monthOfDay(s_.day);
}

void Office::rollCalendar(Now now) {
  const uint32_t d = localDay(now.sec, s_.utcOffsetSec);
  if (d != s_.day) {
    s_.day = d;
    s_.todayFocusMin = 0;
    s_.todaySessions = 0;
    s_.todayOrders = 0;
    s_.todayMilli = 0;
    std::memset(s_.todayByMilli, 0, sizeof(s_.todayByMilli));
  }
  const uint32_t m = monthOfDay(d);
  if (m != s_.month) {
    s_.month = m;
    std::memset(s_.monthByMilli, 0, sizeof(s_.monthByMilli));
  }
}

uint64_t Office::coworkerRateMilli(uint8_t c, bool focus) const {
  if (c >= kCoworkerCount) return 0;
  const CoworkerDef& d = kCoworkers[c];
  const uint32_t lv = s_.level[c] ? s_.level[c] : 1;
  uint64_t r = econ_.wageMilli[ri(d.rarity)];
  r = r * (100 + econ_.levelBonusPct * (lv - 1)) / 100;
  r = r * (focus ? econ_.focusPct[si(d.style)] : econ_.idlePct[si(d.style)]) / 100;
  return r * kCompanies[s_.company].multiplier;
}

uint64_t Office::focusRateMilli() const {
  uint64_t sum = 0;
  for (int i = 0; i < deskCount(); ++i) sum += coworkerRateMilli(s_.desks[i], true);
  return sum;
}

uint64_t Office::idleRateMilliPerMin() const {
  uint64_t sum = 0;
  for (int i = 0; i < deskCount(); ++i) sum += coworkerRateMilli(s_.desks[i], false);
  return sum;
}

void Office::pay(uint64_t per[kCoworkerCount]) {
  for (int c = 0; c < kCoworkerCount; ++c) {
    if (!per[c]) continue;
    s_.walletMilli += per[c];
    s_.lifetimeMilli += per[c];
    s_.todayMilli += per[c];
    s_.earnedMilli[c] += per[c];
    s_.todayByMilli[c] += per[c];
    s_.monthByMilli[c] += per[c];
  }
}

uint32_t Office::focusElapsedSec(Now now) const {
  if (!s_.focusing) return 0;
  const uint32_t end = s_.paused ? s_.pausedAtSec : now.sec;
  if (end <= s_.focusStartSec) return 0;
  uint32_t e = end - s_.focusStartSec;
  e = e > s_.pausedTotalSec ? e - s_.pausedTotalSec : 0;
  return e > s_.focusPlannedSec ? s_.focusPlannedSec : e;
}

void Office::creditFocus(Now now) {
  if (!s_.focusing) return;
  const uint32_t mins = focusElapsedSec(now) / 60;
  if (mins <= s_.creditedMin) return;
  const uint32_t add = mins - s_.creditedMin;
  uint64_t per[kCoworkerCount] = {};
  for (int i = 0; i < deskCount(); ++i) {
    const uint8_t c = s_.desks[i];
    if (c < kCoworkerCount) per[c] += coworkerRateMilli(c, true) * add;
  }
  for (int c = 0; c < kCoworkerCount; ++c) s_.sessionMilli += per[c];
  pay(per);
  s_.creditedMin = mins;
  s_.todayFocusMin += add;
}

void Office::settle(Now now) {
  creditFocus(now);
  if (s_.focusing && !s_.paused && focusElapsedSec(now) >= s_.focusPlannedSec) {
    // The session finished while we were away: close it at its real end time
    // so idle income resumes from there.
    const uint32_t end = s_.focusStartSec + s_.pausedTotalSec + s_.focusPlannedSec;
    endFocus(now);
    s_.lastSettleSec = end < now.sec ? end : now.sec;
  }
  if (now.sec <= s_.lastSettleSec || s_.focusing) {
    // Clock moved back, or the focus session pays instead of idle income.
    if (now.sec < s_.lastSettleSec || s_.focusing) s_.lastSettleSec = now.sec;
    rollCalendar(now);
    return;
  }
  uint32_t idle = now.sec - s_.lastSettleSec;
  if (idle > econ_.offlineCapSec) idle = econ_.offlineCapSec;
  uint64_t per[kCoworkerCount] = {};
  for (int i = 0; i < deskCount(); ++i) {
    const uint8_t c = s_.desks[i];
    if (c < kCoworkerCount) per[c] += coworkerRateMilli(c, false) * idle / 60;
  }
  // Idle income lands on the day it is settled; good enough for a payslip.
  rollCalendar(now);
  pay(per);
  s_.lastSettleSec = now.sec;
}

bool Office::startFocus(Now now, uint8_t minutes) {
  if (s_.focusing) return false;
  if (minutes < econ_.minFocusMin) minutes = econ_.minFocusMin;
  if (minutes > econ_.maxFocusMin) minutes = econ_.maxFocusMin;
  settle(now);  // pay idle income up to now first
  s_.focusing = 1;
  s_.paused = 0;
  s_.focusStartSec = now.sec;
  s_.focusPlannedSec = static_cast<uint32_t>(minutes) * 60;
  s_.pausedAtSec = 0;
  s_.pausedTotalSec = 0;
  s_.creditedMin = 0;
  s_.sessionMilli = 0;
  return true;
}

void Office::pauseFocus(Now now) {
  if (!s_.focusing || s_.paused) return;
  creditFocus(now);
  s_.paused = 1;
  s_.pausedAtSec = now.sec < s_.focusStartSec ? s_.focusStartSec : now.sec;
}

void Office::resumeFocus(Now now) {
  if (!s_.focusing || !s_.paused) return;
  if (now.sec > s_.pausedAtSec) s_.pausedTotalSec += now.sec - s_.pausedAtSec;
  s_.paused = 0;
}

uint32_t Office::focusRemainingSec(Now now) const {
  if (!s_.focusing) return 0;
  return s_.focusPlannedSec - focusElapsedSec(now);
}

uint64_t Office::endFocus(Now now) {
  if (!s_.focusing) return 0;
  creditFocus(now);
  const bool complete = focusElapsedSec(now) >= s_.focusPlannedSec;
  if (complete) {
    uint64_t per[kCoworkerCount] = {};
    // The bonus goes to Petie's line on the payslip as "the team".
    per[kMochi] = s_.sessionMilli * econ_.perfectBonusPct / 100;
    s_.sessionMilli += per[kMochi];
    pay(per);
    ++s_.todaySessions;
  }
  const uint64_t earned = s_.sessionMilli;
  s_.focusing = 0;
  s_.paused = 0;
  s_.lastSettleSec = now.sec;
  return earned;
}

bool Office::available(uint8_t c) const {
  if (c >= kCoworkerCount) return false;
  const CoworkerDef& d = kCoworkers[c];
  if (d.pack) return (s_.entitlements & packEntitlement(d.pack)) != 0;  // a pack works on its own
  return fullGame() || d.free;
}

int Office::freeDesk() const {
  for (int i = 0; i < deskCount(); ++i)
    if (s_.desks[i] == kNone) return i;
  return -1;
}

int Office::deskOf(uint8_t c) const {
  for (int i = 0; i < deskCount(); ++i)
    if (s_.desks[i] == c) return i;
  return -1;
}

uint64_t Office::priceMilli(uint8_t c) const {
  if (c >= kCoworkerCount) return 0;
  const uint32_t lv = s_.level[c] ? s_.level[c] : 1;
  const uint64_t base = static_cast<uint64_t>(econ_.wageMilli[ri(kCoworkers[c].rarity)]) * econ_.hirePriceMinutes;
  // Levelling up costs a bit more each level.
  const uint64_t levelled = base * (100 + 25 * (lv - 1)) / 100;
  return levelled * kCompanies[s_.company].multiplier;
}

Candidate Office::candidate(Now now) const {
  Candidate c;
  const uint32_t interval = econ_.candidateIntervalSec ? econ_.candidateIntervalSec : 1;
  c.slot = now.sec / interval;
  c.secondsLeft = interval - now.sec % interval;
  if (!s_.tutorialHireUsed && s_.level[kOfficeCat] == 0) {
    c.coworker = kOfficeCat;
    c.priceMilli = 0;
    return c;
  }
  // Pick a rarity, then a coworker of that rarity. SSR only at the last company.
  uint32_t h = mix(s_.seed ^ mix(c.slot * 2654435761u) ^ (s_.company * 0x9E3779B9u));
  uint32_t weights[static_cast<int>(Rarity::Count)];
  uint32_t total = 0;
  for (int r = 0; r < static_cast<int>(Rarity::Count); ++r) {
    const bool allowed = r != ri(Rarity::SSR) || s_.company == kCompanyCount - 1;
    weights[r] = allowed ? econ_.rarityWeight[r] : 0;
    total += weights[r];
  }
  uint32_t roll = total ? h % total : 0;
  int rarity = 0;
  while (rarity < static_cast<int>(Rarity::Count) - 1 && roll >= weights[rarity]) roll -= weights[rarity++];
  // Free players mostly meet the free coworkers; others walk past as silhouettes.
  uint8_t pool[kCoworkerCount];
  int n = 0;
  h = mix(h + 0x68E31DA4u);
  const bool freePick = !fullGame() && (h % 100) < 60;
  // Pack coworkers you don't own only walk past now and then, as a teaser.
  const bool teaser = (mix(h + 0x2545F491u) % 100) < 10;
  for (int i = 0; i < kCoworkerCount; ++i) {
    const CoworkerDef& d = kCoworkers[i];
    if (d.pack && !available(static_cast<uint8_t>(i)) && !teaser) continue;
    if (freePick ? (d.free || (d.pack && available(static_cast<uint8_t>(i)))) : ri(d.rarity) == rarity)
      pool[n++] = static_cast<uint8_t>(i);
  }
  if (n == 0) return c;
  c.coworker = pool[mix(h) % n];
  c.locked = !available(c.coworker);
  c.atDesk = deskOf(c.coworker) >= 0;
  c.rehire = !c.atDesk && s_.level[c.coworker] > 0;
  c.priceMilli = priceMilli(c.coworker);
  return c;
}

HireResult Office::hire(Now now) {
  const Candidate c = candidate(now);
  if (c.coworker == kNone || c.slot == s_.lastHiredSlot) return HireResult::Gone;
  if (c.locked) return HireResult::Locked;
  if (c.atDesk && s_.level[c.coworker] >= econ_.maxLevel) return HireResult::MaxLevel;
  const int desk = c.atDesk ? deskOf(c.coworker) : freeDesk();
  if (desk < 0) return HireResult::NoDesk;
  if (s_.walletMilli < c.priceMilli) return HireResult::TooPoor;
  settle(now);  // wages up to now are earned at the old rate
  s_.walletMilli -= c.priceMilli;
  s_.lastHiredSlot = c.slot;
  if (c.coworker == kOfficeCat && !s_.tutorialHireUsed) s_.tutorialHireUsed = 1;
  if (c.atDesk) {
    ++s_.level[c.coworker];
    return HireResult::LeveledUp;
  }
  s_.desks[desk] = c.coworker;
  if (s_.level[c.coworker] == 0) {
    s_.level[c.coworker] = 1;
    return HireResult::Hired;
  }
  return HireResult::Rehired;
}

bool Office::dismiss(uint8_t desk) {
  if (desk >= deskCount() || s_.desks[desk] == kNone) return false;
  s_.desks[desk] = kNone;
  return true;
}

HopResult Office::canHop() const {
  const CompanyDef& co = kCompanies[s_.company];
  if (s_.company >= kCompanyCount - 1) return HopResult::LastCompany;
  if (!fullGame()) return HopResult::Locked;
  if (s_.walletMilli < static_cast<uint64_t>(co.hopCost) * kMilli) return HopResult::TooPoor;
  int have = 0;
  for (int i = 0; i < deskCount(); ++i)
    if (s_.desks[i] < kCoworkerCount && kCoworkers[s_.desks[i]].rarity >= co.reqRarity) ++have;
  return have >= co.reqCount ? HopResult::Hopped : HopResult::MissingCoworkers;
}

HopResult Office::hop() {
  const HopResult r = canHop();
  if (r != HopResult::Hopped) return r;
  ++s_.company;
  ++s_.hops;
  s_.walletMilli = 0;
  std::memset(s_.desks, kNone, sizeof(s_.desks));
  s_.desks[0] = kMochi;  // Petie always comes along
  return r;
}

uint64_t Office::orderBonusMilli() const {
  // Scales with the team and company like focus does; an empty office still
  // pays one N coworker's minute so the first orders are worth something.
  uint64_t rate = focusRateMilli();
  const uint64_t floor = econ_.wageMilli[ri(Rarity::N)] * kCompanies[s_.company].multiplier;
  if (rate < floor) rate = floor;
  return rate * econ_.orderBonusMinutes;
}

int Office::ordersLeftToday(Now now) const {
  const bool sameDay = localDay(now.sec, s_.utcOffsetSec) == s_.day;
  const int used = sameDay ? s_.todayOrders : 0;
  return used < econ_.ordersPerDay ? econ_.ordersPerDay - used : 0;
}

uint64_t Office::completeOrder(Now now) {
  settle(now);  // idle income and the day roll first
  if (s_.todayOrders >= econ_.ordersPerDay) return 0;
  const uint64_t bonus = orderBonusMilli();
  // Paid to the office as a whole: it doesn't count toward any coworker's
  // employee-of-the-month total.
  s_.walletMilli += bonus;
  s_.lifetimeMilli += bonus;
  s_.todayMilli += bonus;
  ++s_.todayOrders;
  return bonus;
}

Payslip Office::payslip() const {
  Payslip p{};
  p.day = s_.day;
  p.focusMin = s_.todayFocusMin;
  p.sessions = s_.todaySessions;
  p.orders = s_.todayOrders;
  p.earnedMilli = s_.todayMilli;
  p.company = s_.company;
  p.lifetimeMilli = s_.lifetimeMilli;
  p.bestToday = p.bestMonth = kNone;
  uint64_t bt = 0, bm = 0;
  for (int c = 0; c < kCoworkerCount; ++c) {
    if (s_.todayByMilli[c] > bt) bt = s_.todayByMilli[c], p.bestToday = static_cast<uint8_t>(c);
    if (s_.monthByMilli[c] > bm) bm = s_.monthByMilli[c], p.bestMonth = static_cast<uint8_t>(c);
  }
  return p;
}

// ------------------------------------------------------------------ save

namespace {

enum class FT : uint8_t { U8, U16, U32, I32, U64, U8Arr, U64Arr };
struct Field {
  const char* key;
  FT type;
  size_t offset;
  uint8_t count;
};
#define OF(key, m, t) {key, FT::t, offsetof(OfficeState, m), 1}
#define OA(key, m, t, n) {key, FT::t, offsetof(OfficeState, m), static_cast<uint8_t>(n)}
const Field kFields[] = {
    OF("version", version, U16),
    OF("company", company, U8),
    OF("entitlements", entitlements, U8),
    OF("tutorialHireUsed", tutorialHireUsed, U8),
    OF("seed", seed, U32),
    OF("utcOffsetSec", utcOffsetSec, I32),
    OF("wallet", walletMilli, U64),
    OF("lifetime", lifetimeMilli, U64),
    OF("hops", hops, U32),
    OA("desks", desks, U8Arr, kMaxDesks),
    OA("level", level, U8Arr, kCoworkerCount),
    OA("earned", earnedMilli, U64Arr, kCoworkerCount),
    OF("lastSettle", lastSettleSec, U32),
    OF("focusing", focusing, U8),
    OF("paused", paused, U8),
    OF("focusStart", focusStartSec, U32),
    OF("focusPlanned", focusPlannedSec, U32),
    OF("pausedAt", pausedAtSec, U32),
    OF("pausedTotal", pausedTotalSec, U32),
    OF("creditedMin", creditedMin, U32),
    OF("session", sessionMilli, U64),
    OF("lastHiredSlot", lastHiredSlot, U32),
    OF("day", day, U32),
    OF("todayFocusMin", todayFocusMin, U32),
    OF("todaySessions", todaySessions, U16),
    OF("todayOrders", todayOrders, U8),
    OF("today", todayMilli, U64),
    OA("todayBy", todayByMilli, U64Arr, kCoworkerCount),
    OF("month", month, U32),
    OA("monthBy", monthByMilli, U64Arr, kCoworkerCount),
};
#undef OF
#undef OA

}  // namespace

size_t encodeOffice(const OfficeState& s, char* buf, size_t size) {
  size_t pos = 0;
  auto put = [&](const char* fmt, auto... args) {
    if (pos >= size) return false;
    const int n = std::snprintf(buf + pos, size - pos, fmt, args...);
    if (n < 0 || static_cast<size_t>(n) >= size - pos) {
      pos = size;
      return false;
    }
    pos += static_cast<size_t>(n);
    return true;
  };
  const char* base = reinterpret_cast<const char*>(&s);
  for (const Field& f : kFields) {
    const char* p = base + f.offset;
    switch (f.type) {
      case FT::U8: put("%s=%u\n", f.key, unsigned(*reinterpret_cast<const uint8_t*>(p))); break;
      case FT::U16: put("%s=%u\n", f.key, unsigned(*reinterpret_cast<const uint16_t*>(p))); break;
      case FT::U32: put("%s=%lu\n", f.key, static_cast<unsigned long>(*reinterpret_cast<const uint32_t*>(p))); break;
      case FT::I32: put("%s=%ld\n", f.key, static_cast<long>(*reinterpret_cast<const int32_t*>(p))); break;
      case FT::U64:
        put("%s=%llu\n", f.key, static_cast<unsigned long long>(*reinterpret_cast<const uint64_t*>(p)));
        break;
      case FT::U8Arr:
        put("%s=", f.key);
        for (int i = 0; i < f.count; ++i) put(i ? ",%u" : "%u", unsigned(reinterpret_cast<const uint8_t*>(p)[i]));
        put("%s", "\n");
        break;
      case FT::U64Arr:
        put("%s=", f.key);
        for (int i = 0; i < f.count; ++i)
          put(i ? ",%llu" : "%llu", static_cast<unsigned long long>(reinterpret_cast<const uint64_t*>(p)[i]));
        put("%s", "\n");
        break;
    }
  }
  return pos >= size ? 0 : pos;
}

bool decodeOffice(const char* text, OfficeState& out) {
  if (!text) return false;
  OfficeState s;
  char* base = reinterpret_cast<char*>(&s);
  bool any = false;
  const char* line = text;
  while (*line) {
    const char* eol = std::strchr(line, '\n');
    const size_t len = eol ? static_cast<size_t>(eol - line) : std::strlen(line);
    const char* eq = static_cast<const char*>(std::memchr(line, '=', len));
    if (eq) {
      const size_t klen = static_cast<size_t>(eq - line);
      for (const Field& f : kFields) {
        if (std::strlen(f.key) != klen || std::strncmp(f.key, line, klen) != 0) continue;
        char tmp[1024];
        const size_t vlen = len - klen - 1;
        if (vlen >= sizeof(tmp)) break;
        std::memcpy(tmp, eq + 1, vlen);
        tmp[vlen] = '\0';
        char* p = base + f.offset;
        switch (f.type) {
          case FT::U8: *reinterpret_cast<uint8_t*>(p) = static_cast<uint8_t>(std::strtoul(tmp, nullptr, 10)); break;
          case FT::U16: *reinterpret_cast<uint16_t*>(p) = static_cast<uint16_t>(std::strtoul(tmp, nullptr, 10)); break;
          case FT::U32: *reinterpret_cast<uint32_t*>(p) = static_cast<uint32_t>(std::strtoul(tmp, nullptr, 10)); break;
          case FT::I32: *reinterpret_cast<int32_t*>(p) = static_cast<int32_t>(std::strtol(tmp, nullptr, 10)); break;
          case FT::U64: *reinterpret_cast<uint64_t*>(p) = std::strtoull(tmp, nullptr, 10); break;
          case FT::U8Arr:
          case FT::U64Arr: {
            char* cur = tmp;
            for (int i = 0; i < f.count && *cur; ++i) {
              char* end = nullptr;
              const unsigned long long v = std::strtoull(cur, &end, 10);
              if (end == cur) break;
              if (f.type == FT::U8Arr)
                reinterpret_cast<uint8_t*>(p)[i] = static_cast<uint8_t>(v);
              else
                reinterpret_cast<uint64_t*>(p)[i] = v;
              cur = (*end == ',') ? end + 1 : end;
            }
            break;
          }
        }
        any = true;
        break;
      }
    }
    if (!eol) break;
    line = eol + 1;
  }
  if (!any) return false;
  // Never trust a save to point outside the tables.
  if (s.company >= kCompanyCount) s.company = kCompanyCount - 1;
  for (uint8_t& d : s.desks)
    if (d >= kCoworkerCount) d = kNone;
  out = s;
  return true;
}

}  // namespace office
}  // namespace pixelpetie
