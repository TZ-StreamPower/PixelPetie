// Balancing simulator for the Cubiclings work economy, using the real core.
//
//   cmake --build build --target pixelpetie_office_sim
//   ./build/core/pixelpetie_office_sim            # 30-day summary for each player type
//   ./build/core/pixelpetie_office_sim --daily    # plus a line per day
//
// Player model: starts at 09:00 local, focuses in 25-minute sessions with
// 5-minute breaks until the daily target, opens the app for 3 minutes after
// each session and 5 minutes in the morning, and plays greedily: hire into a
// free desk, swap out the weakest coworker for a better one, level up when
// cheap, job-hop as soon as allowed. Away time pays idle income.
#include <cstdio>
#include <cstring>

#include "pixelpetie/office.h"

using namespace pixelpetie;
using namespace pixelpetie::office;

namespace {

struct Profile {
  const char* name;
  uint32_t focusMinPerDay;
  bool paid;
};

struct Result {
  int fullDeskDay = -1;
  int hopDay[kCompanyCount] = {-1, -1, -1, -1, -1};
  double coinsDay30 = 0;
};

Now at(uint32_t sec) { return Now{sec, 0}; }

void visit(Office& o, uint32_t from, uint32_t seconds) {
  for (uint32_t t = from; t < from + seconds; t += o.economy().candidateIntervalSec) {
    o.settle(at(t));
    const Candidate c = o.candidate(at(t));
    if (c.coworker == kNone || c.locked) continue;
    const uint64_t wallet = o.state().walletMilli;
    if (c.atDesk) {
      // Level up only when it is cheap relative to savings (keep saving for the hop).
      if (c.priceMilli * 3 <= wallet) o.hire(at(t));
    } else if (o.freeDesk() >= 0) {
      if (c.priceMilli <= wallet) o.hire(at(t));
    } else if (c.priceMilli <= wallet) {
      int worst = -1;
      uint64_t worstRate = ~0ull;
      for (int d = 0; d < o.deskCount(); ++d) {
        const uint8_t w = o.state().desks[d];
        if (w == kMochi) continue;  // Petie never leaves
        const uint64_t r = o.coworkerRateMilli(w, true);
        if (r < worstRate) worstRate = r, worst = d;
      }
      if (worst >= 0 && o.coworkerRateMilli(c.coworker, true) > worstRate) {
        o.dismiss(static_cast<uint8_t>(worst));
        o.hire(at(t));
      }
    }
    if (o.canHop() == HopResult::Hopped) o.hop();
  }
}

Result run(const Profile& p, bool daily) {
  Office o;
  const uint32_t day0 = 1767225600;  // 2026-01-01 00:00 UTC
  o.setUtcOffset(0);
  o.setEntitlements(p.paid ? kFullGame : 0);
  o.start(at(day0 + 9 * 3600), 12345);
  Result r;
  for (int day = 0; day < 30; ++day) {
    uint32_t t = day0 + day * 86400 + 9 * 3600;
    visit(o, t, 5 * 60);
    t += 5 * 60;
    uint32_t left = p.focusMinPerDay;
    while (left > 0) {
      const uint32_t len = left < 25 ? left : 25;
      o.startFocus(at(t), static_cast<uint8_t>(len));
      t += len * 60;
      o.endFocus(at(t));
      left -= len;
      visit(o, t, 3 * 60);
      t += 5 * 60;
    }
    const uint8_t company = o.state().company;
    if (r.hopDay[company] < 0) r.hopDay[company] = day + 1;
    if (r.fullDeskDay < 0 && o.freeDesk() < 0 && company == 0) r.fullDeskDay = day + 1;
    if (daily) {
      int staff = 0;
      for (int d = 0; d < o.deskCount(); ++d) staff += o.state().desks[d] != kNone;
      std::printf("  day %2d  company %d  staff %2d/%2d  wallet %10.0f  rate %8.1f/min\n", day + 1, company + 1,
                  staff, o.deskCount(), o.state().walletMilli / 1000.0, o.focusRateMilli() / 1000.0);
    }
  }
  r.coinsDay30 = o.state().lifetimeMilli / 1000.0;
  return r;
}

}  // namespace

int main(int argc, char** argv) {
  const bool daily = argc > 1 && std::strcmp(argv[1], "--daily") == 0;
  const Profile profiles[] = {
      {"free, 30 min/day", 30, false},  {"free, 60 min/day", 60, false},  {"paid, 30 min/day", 30, true},
      {"paid, 60 min/day", 60, true},   {"paid, 120 min/day", 120, true},
  };
  std::printf("%-20s %10s %8s %8s %8s %8s %14s\n", "player", "3 desks", "co.2", "co.3", "co.4", "co.5",
              "lifetime coins");
  for (const Profile& p : profiles) {
    if (daily) std::printf("%s\n", p.name);
    const Result r = run(p, daily);
    auto d = [](int v) {
      static char b[6][16];
      static int i = 0;
      i = (i + 1) % 6;
      if (v < 0)
        std::snprintf(b[i], sizeof(b[i]), "-");
      else
        std::snprintf(b[i], sizeof(b[i]), "day %d", v);
      return b[i];
    };
    std::printf("%-20s %10s %8s %8s %8s %8s %14.0f\n", p.name, d(r.fullDeskDay), d(r.hopDay[1]), d(r.hopDay[2]),
                d(r.hopDay[3]), d(r.hopDay[4]), r.coinsDay30);
  }
  return 0;
}
