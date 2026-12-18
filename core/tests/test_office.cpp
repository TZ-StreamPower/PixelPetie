// Unit tests for the Cubiclings work economy (core/include/pixelpetie/office.h).
#include <cstdio>
#include <cstring>

#include "pixelpetie/office.h"
#include "pixelpetie/office_c.h"
#include "pixelpetie/sprite_data.h"

using namespace pixelpetie;
using namespace pixelpetie::office;

static int g_failures = 0;
#define CHECK(cond)                                               \
  do {                                                            \
    if (!(cond)) {                                                \
      std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
      ++g_failures;                                               \
    }                                                             \
  } while (0)

static const uint32_t T0 = 1765296000;  // 2025-12-09 16:00 UTC

static Now at(uint32_t sec) { return Now{sec, sec * 1000}; }

static void test_tables() {
  CHECK(kBaseCoworkerCount == sprites::kSpeciesCount);
  int freeCount = 0;
  for (const CoworkerDef& c : kCoworkers) freeCount += c.free ? 1 : 0;
  for (int i = 0; i < kCoworkerCount; ++i) {
    CHECK((kCoworkers[i].pack == 0) == (i < kBaseCoworkerCount));  // packs come after the base cast
    CHECK(!(kCoworkers[i].pack && kCoworkers[i].free));
    CHECK(kCoworkers[i].rarity != Rarity::SSR || kCoworkers[i].pack == 0);
    for (int j = 0; j < i; ++j) CHECK(std::strcmp(kCoworkers[i].id, kCoworkers[j].id) != 0);
  }
  CHECK(freeCount == 3);
  CHECK(kCoworkers[kMochi].free && kCoworkers[kOfficeCat].free && kCoworkers[kLazyBear].free);
  CHECK(kCoworkers[kOfficeCat].style == WorkStyle::Grinder);
  CHECK(kCoworkers[kLazyBear].style == WorkStyle::Slacker);
  for (int i = 1; i < kCompanyCount; ++i) {
    CHECK(kCompanies[i].desks > kCompanies[i - 1].desks);
    CHECK(kCompanies[i].multiplier > kCompanies[i - 1].multiplier);
  }
  CHECK(kCompanies[kCompanyCount - 1].desks <= kMaxDesks);
  CHECK(Office::monthOfDay(Office::localDay(T0, 0)) == 2025 * 12 + 11);  // December 2025
}

static void test_start() {
  Office o;
  o.start(at(T0), 42);
  CHECK(o.state().desks[0] == kMochi);
  CHECK(o.state().level[kMochi] == 1);
  CHECK(o.deskCount() == 3);
  CHECK(o.freeDesk() == 1);
  CHECK(o.state().walletMilli == 0);
}

static void test_focus_pays_per_minute() {
  Office o;
  o.start(at(T0), 1);
  CHECK(o.focusRateMilli() == 1000);  // Petie: N balanced = 1 coin/min
  CHECK(o.startFocus(at(T0), 25));
  o.settle(at(T0 + 59));
  CHECK(o.state().walletMilli == 0);
  o.settle(at(T0 + 10 * 60 + 30));
  CHECK(o.state().walletMilli == 10 * 1000);
  CHECK(o.focusRemainingSec(at(T0 + 10 * 60)) == 15 * 60);
  const uint64_t earned = o.endFocus(at(T0 + 25 * 60));
  // 25 minutes + 10% perfect bonus.
  CHECK(earned == 25 * 1000 + 2500);
  CHECK(o.state().walletMilli == 27500);
  CHECK(o.state().todayFocusMin == 25);
  CHECK(o.state().todaySessions == 1);
}

static void test_focus_survives_kill_and_clock_jumps() {
  Office o;
  o.start(at(T0), 1);
  o.startFocus(at(T0), 25);
  // App is killed; the save is reloaded 25 minutes later.
  char buf[kOfficeSaveSize];
  CHECK(encodeOffice(o.state(), buf, sizeof(buf)) > 0);
  OfficeState s;
  CHECK(decodeOffice(buf, s));
  Office o2;
  o2.load(s);
  o2.settle(at(T0 + 25 * 60));
  CHECK(o2.state().todayFocusMin == 25);
  CHECK(!o2.focusing());  // finished sessions close themselves
  CHECK(o2.state().todaySessions == 1);

  // Pushing the clock 3 hours ahead never pays more than the planned length.
  Office o3;
  o3.start(at(T0), 1);
  o3.startFocus(at(T0), 25);
  o3.settle(at(T0 + 3 * 3600));
  CHECK(o3.state().todayFocusMin == 25);

  // Moving the clock backwards pays nothing.
  Office o4;
  o4.start(at(T0), 1);
  o4.startFocus(at(T0), 25);
  o4.settle(at(T0 - 3600));
  CHECK(o4.state().walletMilli == 0);
}

static void test_early_end_and_pause() {
  Office o;
  o.start(at(T0), 1);
  o.startFocus(at(T0), 25);
  o.pauseFocus(at(T0 + 5 * 60));
  o.settle(at(T0 + 60 * 60));  // paused for 55 min: nothing accrues
  CHECK(o.state().todayFocusMin == 5);
  o.resumeFocus(at(T0 + 60 * 60));
  const uint64_t earned = o.endFocus(at(T0 + 63 * 60));
  CHECK(earned == 8 * 1000);  // no perfect bonus when ending early
  CHECK(o.state().todaySessions == 0);
}

static void test_idle_income_and_cap() {
  Office o;
  o.start(at(T0), 1);
  // Petie is balanced: 10% idle -> 0.1 coin per minute.
  o.settle(at(T0 + 60 * 60));
  CHECK(o.state().walletMilli == 60 * 100);
  // A long absence is capped at 8 hours.
  o.settle(at(T0 + 60 * 60 + 48 * 3600));
  CHECK(o.state().walletMilli == 60 * 100 + 8 * 60 * 100);
}

static void test_tutorial_hire_and_conveyor() {
  Office o;
  o.start(at(T0), 7);
  Candidate c = o.candidate(at(T0));
  CHECK(c.coworker == kOfficeCat);
  CHECK(c.priceMilli == 0);
  CHECK(o.hire(at(T0)) == HireResult::Hired);
  CHECK(o.state().desks[1] == kOfficeCat);
  CHECK(o.hire(at(T0)) == HireResult::Gone);  // same slot cannot be hired twice
  // Grinder focus: 1 * 150% = 1.5; total with Petie = 2.5 coins/min.
  CHECK(o.focusRateMilli() == 2500);

  // Free players only ever get the three free coworkers; others are locked.
  int locked = 0, unlocked = 0;
  for (uint32_t slot = 1; slot < 400; ++slot) {
    Candidate k = o.candidate(at(T0 + slot * 90));
    CHECK(k.coworker < kCoworkerCount);
    if (k.locked) {
      ++locked;
      CHECK(!kCoworkers[k.coworker].free);
    } else {
      ++unlocked;
      CHECK(kCoworkers[k.coworker].free);
    }
    CHECK(kCoworkers[k.coworker].rarity != Rarity::SSR);  // SSR only at the last company
  }
  CHECK(locked > 50 && unlocked > 150);
}

static uint32_t findSlot(Office& o, uint32_t from, bool (*want)(const Candidate&)) {
  for (uint32_t t = from; t < from + 90 * 5000; t += 90)
    if (want(o.candidate(at(t)))) return t;
  return 0;
}

static void test_hire_levels_and_desks() {
  Office o;
  o.start(at(T0), 3);
  o.hire(at(T0));  // tutorial office cat
  OfficeState s = o.state();
  s.walletMilli = 1000000 * kMilli;
  o.load(s);
  // Hire the lazy bear into the last desk.
  uint32_t t = findSlot(o, T0 + 90, [](const Candidate& c) { return c.coworker == kLazyBear; });
  CHECK(t != 0);
  CHECK(o.hire(at(t)) == HireResult::Hired);
  CHECK(o.freeDesk() == -1);
  // Meeting the office cat again levels them up.
  t = findSlot(o, t + 90, [](const Candidate& c) { return c.coworker == kOfficeCat; });
  const uint64_t before = o.coworkerRateMilli(kOfficeCat, true);
  CHECK(o.hire(at(t)) == HireResult::LeveledUp);
  CHECK(o.state().level[kOfficeCat] == 2);
  CHECK(o.coworkerRateMilli(kOfficeCat, true) == before * 110 / 100);
  // Locked coworkers for free players.
  t = findSlot(o, t + 90, [](const Candidate& c) { return c.locked; });
  CHECK(o.hire(at(t)) == HireResult::Locked);
  // Full game: a non-free coworker with no free desk.
  o.setEntitlements(kFullGame);
  t = findSlot(o, t + 90, [](const Candidate& c) { return !c.atDesk && !c.rehire; });
  CHECK(o.hire(at(t)) == HireResult::NoDesk);
  CHECK(o.dismiss(2));  // lazy bear goes home, keeps level 1
  CHECK(o.state().level[kLazyBear] == 1);
  CHECK(o.hire(at(t)) == HireResult::Hired);
  // Too poor.
  s = o.state();
  s.walletMilli = 0;
  o.load(s);
  o.dismiss(2);
  t = findSlot(o, t + 90, [](const Candidate& c) { return !c.atDesk && c.priceMilli > 0; });
  CHECK(o.hire(at(t)) == HireResult::TooPoor);
}

static void test_job_hop() {
  Office o;
  o.start(at(T0), 5);
  o.hire(at(T0));
  OfficeState s = o.state();
  s.walletMilli = 600 * kMilli;
  o.load(s);
  CHECK(o.canHop() == HopResult::Locked);  // free players stay in the workshop
  o.setEntitlements(kFullGame);
  CHECK(o.canHop() == HopResult::MissingCoworkers);  // needs one R at a desk
  s = o.state();
  s.desks[2] = 3;  // cat, R
  s.level[3] = 1;
  o.load(s);
  CHECK(o.canHop() == HopResult::Hopped);
  s.walletMilli = 599 * kMilli;
  o.load(s);
  CHECK(o.canHop() == HopResult::TooPoor);
  s.walletMilli = 700 * kMilli;
  o.load(s);
  CHECK(o.hop() == HopResult::Hopped);
  CHECK(o.state().company == 1);
  CHECK(o.state().walletMilli == 0);
  CHECK(o.deskCount() == 5);
  CHECK(o.state().desks[0] == kMochi && o.state().desks[1] == kNone);
  CHECK(o.state().level[3] == 1);  // levels survive the hop
  CHECK(o.focusRateMilli() == 2000);  // Petie at x2
  s = o.state();
  s.company = kCompanyCount - 1;
  o.load(s);
  CHECK(o.canHop() == HopResult::LastCompany);
}

static void test_payslip_and_calendar() {
  Office o;
  o.setUtcOffset(0);
  o.start(at(T0), 9);
  o.hire(at(T0));
  o.startFocus(at(T0), 30);
  o.endFocus(at(T0 + 30 * 60));
  Payslip p = o.payslip();
  CHECK(p.focusMin == 30);
  CHECK(p.sessions == 1);
  CHECK(p.bestToday == kOfficeCat);  // 1.5/min beats Petie's 1/min (+ bonus 7.5)
  CHECK(p.earnedMilli == 30 * 2500 + 7500);
  // Next day resets today's numbers but not the month.
  o.settle(at(T0 + 86400));
  p = o.payslip();
  CHECK(p.focusMin == 0 && p.sessions == 0);
  CHECK(p.bestMonth != kNone);
  CHECK(o.state().monthByMilli[kOfficeCat] == 30 * 1500);  // the month keeps yesterday
}

static void test_save_roundtrip() {
  Office o;
  o.setUtcOffset(8 * 3600);
  o.start(at(T0), 11);
  o.setEntitlements(kFullGame | kSupporter);
  o.hire(at(T0));
  o.startFocus(at(T0), 45);
  o.settle(at(T0 + 600));
  char buf[kOfficeSaveSize];
  const size_t n = encodeOffice(o.state(), buf, sizeof(buf));
  CHECK(n > 0 && n < sizeof(buf));
  OfficeState s;
  CHECK(decodeOffice(buf, s));
  CHECK(std::memcmp(s.desks, o.state().desks, sizeof(s.desks)) == 0);
  CHECK(std::memcmp(s.level, o.state().level, sizeof(s.level)) == 0);
  CHECK(std::memcmp(s.earnedMilli, o.state().earnedMilli, sizeof(s.earnedMilli)) == 0);
  CHECK(s.walletMilli == o.state().walletMilli);
  CHECK(s.utcOffsetSec == 8 * 3600);
  CHECK(s.entitlements == (kFullGame | kSupporter));
  CHECK(s.focusing == 1 && s.focusPlannedSec == 45 * 60);
  CHECK(s.lastHiredSlot == o.state().lastHiredSlot);
  // Garbage and out-of-range values are rejected or clamped.
  CHECK(!decodeOffice("hello", s));
  CHECK(decodeOffice("company=99\ndesks=200,1,2\n", s));
  CHECK(s.company == kCompanyCount - 1);
  CHECK(s.desks[0] == kNone && s.desks[1] == 1);
  // Too small a buffer fails cleanly.
  CHECK(encodeOffice(o.state(), buf, 16) == 0);
}

static void test_work_orders() {
  Office o;
  o.setUtcOffset(0);
  o.start(at(T0), 21);
  // Petie alone: 1 coin/min, so an order pays 5 coins.
  CHECK(o.orderBonusMilli() == 5 * 1000);
  CHECK(o.ordersLeftToday(at(T0)) == 3);
  CHECK(o.completeOrder(at(T0)) == 5000);
  CHECK(o.state().walletMilli == 5000 && o.state().todayMilli == 5000);
  CHECK(o.state().earnedMilli[kMochi] == 0);  // the team's bonus, not Petie's
  o.hire(at(T0));                              // Office Cat (free tutorial hire): +1.5/min
  CHECK(o.orderBonusMilli() == 5 * 2500);
  CHECK(o.completeOrder(at(T0 + 10)) == 12500);
  // Works while focusing, without disturbing the session.
  CHECK(o.startFocus(at(T0 + 20), 25));
  CHECK(o.completeOrder(at(T0 + 80)) == 12500);
  CHECK(o.focusing() && o.sessionMilli() == 2500);
  // The fourth order of the day pays nothing.
  CHECK(o.ordersLeftToday(at(T0 + 90)) == 0);
  CHECK(o.completeOrder(at(T0 + 90)) == 0);
  o.endFocus(at(T0 + 20 + 25 * 60));
  CHECK(o.payslip().orders == 3);
  // Next local day: three more.
  CHECK(o.ordersLeftToday(at(T0 + 86400)) == 3);
  CHECK(o.completeOrder(at(T0 + 86400)) > 0);
  CHECK(o.payslip().orders == 1);
  // Kept in the save.
  char buf[kOfficeSaveSize];
  CHECK(encodeOffice(o.state(), buf, sizeof(buf)) > 0);
  OfficeState s;
  CHECK(decodeOffice(buf, s) && s.todayOrders == 1);
  // An empty office still pays one N minute per order, times the company.
  Office e;
  e.start(at(T0), 1);
  e.dismiss(0);
  CHECK(e.focusRateMilli() == 0 && e.orderBonusMilli() == 5 * 1000);
}

static int SpeciesIndexOfBean() { return static_cast<int>(sprites::SpeciesId::SillyBean); }

static void test_coworker_pack() {
  Office o;
  o.start(at(T0), 5);
  const uint8_t barista = kBaseCoworkerCount;
  CHECK(std::strcmp(kCoworkers[barista].id, "barista") == 0);
  // The full game does not include the pack; the pack works without the full game.
  o.setEntitlements(kFullGame);
  CHECK(o.available(kOfficeCat + 1) && !o.available(barista));
  o.setEntitlements(kPack1);
  CHECK(o.available(barista) && o.available(kMochi) && !o.available(kOfficeCat + 2));
  CHECK(o.hire(at(T0)) == HireResult::Hired);  // use up the tutorial hire
  // Without the pack, its coworkers only walk past now and then (locked);
  // with it they show up like anyone else of their rarity.
  int teased = 0, seen = 0;
  for (int owned = 0; owned < 2; ++owned) {
    o.setEntitlements(owned ? (kFullGame | kPack1) : kFullGame);
    for (uint32_t slot = 1; slot < 3000; ++slot) {
      Candidate k = o.candidate(at(T0 + slot * 90));
      if (k.coworker == kNone || kCoworkers[k.coworker].pack != 1) continue;
      CHECK(k.locked == !owned);
      (owned ? seen : teased) += 1;
    }
  }
  CHECK(teased > 0 && seen > teased * 4);
  // A save from before the pack (18-entry arrays) still loads; pack coworkers start unmet.
  OfficeState s;
  CHECK(decodeOffice("level=1,0,0,0,0,0,0,0,0,0,0,2,0,0,0,0,0,0\nentitlements=1\n", s));
  CHECK(s.level[kOfficeCat] == 2 && s.level[barista] == 0 && s.level[kCoworkerCount - 1] == 0);
  // Pack coworkers render in their own skin and work clothes.
  static uint8_t a[16 * 16 * 4], b[16 * 16 * 4];
  ppo_render_coworker(barista, 0, 1, 0, a);
  ppo_render_coworker(static_cast<uint8_t>(SpeciesIndexOfBean()), 0, 1, 0, b);
  CHECK(std::memcmp(a, b, sizeof a) != 0);
  CHECK(ppo_coworker(barista).pack == 1 && ppo_coworker(kMochi).pack == 0);
}

static void test_coworker_pack2() {
  Office o;
  o.start(at(T0), 5);
  const uint8_t nomad = kBaseCoworkerCount + 3;
  CHECK(std::strcmp(kCoworkers[nomad].id, "nomad_husky") == 0);
  for (int i = kBaseCoworkerCount; i < kCoworkerCount; ++i)
    CHECK(kCoworkers[i].pack == (i < kBaseCoworkerCount + 3 ? 1 : 2));
  CHECK(packEntitlement(1) == kPack1 && packEntitlement(2) == kPack2 && packEntitlement(3) == 0);
  // Each pack unlocks only its own coworkers, with or without the full game.
  o.setEntitlements(kPack1);
  CHECK(o.available(kBaseCoworkerCount) && !o.available(nomad));
  o.setEntitlements(kPack2);
  CHECK(o.available(nomad) && o.available(kCoworkerCount - 1) && !o.available(kBaseCoworkerCount));
  o.setEntitlements(kFullGame | kPack1);
  CHECK(!o.available(nomad));
  CHECK(o.hire(at(T0)) == HireResult::Hired);  // use up the tutorial hire
  // Owning pack 1 does not make pack 2 show up as hireable.
  o.setEntitlements(kFullGame | kPack1);
  int pack2Seen = 0;
  for (uint32_t slot = 1; slot < 3000; ++slot) {
    Candidate k = o.candidate(at(T0 + slot * 90));
    if (k.coworker == kNone || kCoworkers[k.coworker].pack != 2) continue;
    CHECK(k.locked);
    ++pack2Seen;
  }
  CHECK(pack2Seen > 0);
  // A save from the Pantry Pals era (21-entry arrays) still loads; Remote Crew starts unmet.
  OfficeState s;
  CHECK(decodeOffice("level=1,0,0,0,0,0,0,0,0,0,0,2,0,0,0,0,0,0,3,0,0\nentitlements=5\n", s));
  CHECK(s.level[kBaseCoworkerCount] == 3 && s.level[nomad] == 0 && s.entitlements == (kFullGame | kPack1));
  // Each Remote Crew coworker looks different from its base species.
  static uint8_t a[16 * 16 * 4], b[16 * 16 * 4];
  const int species[3] = {static_cast<int>(sprites::SpeciesId::Dog), static_cast<int>(sprites::SpeciesId::Ghost),
                          static_cast<int>(sprites::SpeciesId::LazyBear)};
  for (int i = 0; i < 3; ++i) {
    ppo_render_coworker(static_cast<uint8_t>(nomad + i), 0, 1, 0, a);
    ppo_render_coworker(static_cast<uint8_t>(species[i]), 0, 1, 0, b);
    CHECK(std::memcmp(a, b, sizeof a) != 0);
    CHECK(ppo_coworker(static_cast<uint8_t>(nomad + i)).pack == 2);
  }
}

static void test_c_api() {
  ppo_office* o = ppo_create();
  ppo_set_utc_offset(o, 0);
  ppo_start(o, T0, 3);
  CHECK(ppo_desk_count(o) == 3 && ppo_desk(o, 0) == kMochi);
  CHECK(ppo_tutorial_pending(o));
  ppo_candidate c = ppo_get_candidate(o, T0);
  CHECK(c.coworker == kOfficeCat && c.price == 0.0);
  CHECK(ppo_hire(o, T0) == PPO_HIRED);
  CHECK(!ppo_tutorial_pending(o));
  CHECK(ppo_start_focus(o, T0, 10));
  CHECK(ppo_end_focus(o, T0 + 600) == 27.5);  // 10 min * 2.5 + 10%
  char buf[4096];
  CHECK(ppo_save(o, buf, sizeof(buf)) > 0);
  ppo_office* o2 = ppo_create();
  CHECK(ppo_load(o2, buf));
  CHECK(ppo_wallet(o2) == 27.5);
  CHECK(ppo_orders_per_day(o2) == 3 && ppo_orders_left_today(o2, T0 + 700) == 3);
  CHECK(ppo_order_bonus(o2) == 12.5);
  CHECK(ppo_complete_order(o2, T0 + 700) == 12.5);
  CHECK(ppo_get_payslip(o2).orders == 1);
  CHECK(std::strcmp(ppo_coworker(kLazyBear).id, "lazy_bear") == 0);
  CHECK(ppo_company_info_at(4).desks == 12);
  static uint8_t px[32 * 32 * 4];
  ppo_render_coworker(kMochi, 0, 2, 0, px);
  int opaque = 0;
  for (int i = 0; i < 32 * 32; ++i) opaque += px[i * 4 + 3] == 255;
  CHECK(opaque > 100 && opaque < 32 * 32);
  ppo_destroy(o);
  ppo_destroy(o2);
}

int main() {
  test_tables();
  test_start();
  test_focus_pays_per_minute();
  test_focus_survives_kill_and_clock_jumps();
  test_early_end_and_pause();
  test_idle_income_and_cap();
  test_tutorial_hire_and_conveyor();
  test_hire_levels_and_desks();
  test_job_hop();
  test_payslip_and_calendar();
  test_save_roundtrip();
  test_work_orders();
  test_coworker_pack();
  test_coworker_pack2();
  test_c_api();
  if (g_failures == 0) std::printf("all office tests passed\n");
  return g_failures == 0 ? 0 : 1;
}
