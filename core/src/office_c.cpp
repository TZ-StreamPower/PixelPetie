#include "pixelpetie/office_c.h"

#include <cstring>

#include "pixelpetie/canvas.h"
#include "pixelpetie/office.h"
#include "pixelpetie/pet_state.h"
#include "pixelpetie/sprite_data.h"

using namespace pixelpetie;
using namespace pixelpetie::office;

struct ppo_office {
  Office office;
};

namespace {
Now at(uint32_t sec) { return Now{sec, 0}; }
double coins(uint64_t milli) { return static_cast<double>(milli) / static_cast<double>(kMilli); }

class RgbaCanvas : public Canvas {
 public:
  RgbaCanvas(uint8_t* px, int w, int h) : px_(px), w_(w), h_(h) {}
  void fillRect(int x, int y, int w, int h, Rgb c) override {
    for (int yy = y < 0 ? 0 : y; yy < y + h && yy < h_; ++yy)
      for (int xx = x < 0 ? 0 : x; xx < x + w && xx < w_; ++xx) {
        uint8_t* p = px_ + (static_cast<size_t>(yy) * w_ + xx) * 4;
        p[0] = c.r, p[1] = c.g, p[2] = c.b, p[3] = 255;
      }
  }

 private:
  uint8_t* px_;
  int w_, h_;
};

// Base coworkers wear their species' first skin; pack coworkers wear an alternate skin.
sprites::SkinId coworkerSkin(uint8_t c) {
  using K = sprites::SkinId;
  static const K kPackSkins[kCoworkerCount - kBaseCoworkerCount] = {
      K::CoffeeBean, K::FridayCat, K::OnsenCapybara,  // pack 1: Pantry Pals
      K::Husky, K::GlowGhost, K::HoneyBear,           // pack 2: Remote Crew
  };
  return c < kBaseCoworkerCount ? sprites::kSpecies[c].firstSkin : kPackSkins[c - kBaseCoworkerCount];
}

// Each coworker's work clothes: one accessory that says what they do (see office.cpp for jobs).
Outfit workOutfit(uint8_t c) {
  using O = sprites::OverlayId;
  using S = sprites::Slot;
  struct Item { S slot; O id; };
  static const Item kWork[kCoworkerCount][2] = {
      {{S::Neck, O::WorkBadge}, {S::Back, O::None}},     // mochi: intern
      {{S::Face, O::FlowerClip}, {S::Back, O::None}},    // daifuku: receptionist
      {{S::Neck, O::Scarf}, {S::Back, O::None}},         // sakuramochi: copywriter
      {{S::Head, O::Beanie}, {S::Back, O::None}},        // cat: designer
      {{S::Neck, O::BowTie}, {S::Back, O::None}},        // dog: sales
      {{S::Face, O::RoundGlasses}, {S::Back, O::None}},  // mouse: accountant
      {{S::Neck, O::StarNecklace}, {S::Back, O::None}},  // bunny: office admin
      {{S::Head, O::Headphones}, {S::Back, O::None}},    // frog: support
      {{S::Head, O::HardHat}, {S::Back, O::None}},       // penguin: devops
      {{S::Face, O::PixelShades}, {S::Back, O::None}},   // duck: QA
      {{S::Head, O::Halo}, {S::Back, O::None}},          // ghost: night shift
      {{S::Neck, O::None}, {S::Back, O::None}},          // office cat: already wears a tie
      {{S::Back, O::SaltedFish}, {S::Neck, O::None}},    // lazy bear: chief slacking officer
      {{S::Head, O::Headband}, {S::Back, O::None}},      // rage face: product manager
      {{S::Back, O::Backpack}, {S::Neck, O::None}},      // jinx: scapegoat ("carries the wok")
      {{S::Head, O::Crown}, {S::Back, O::Cape}},         // silly bean: the boss
      {{S::Face, O::Sunglasses}, {S::Back, O::None}},    // panda: team lead
      {{S::Neck, O::PearlNecklace}, {S::Back, O::None}}, // capybara: HR
      {{S::Neck, O::Bib}, {S::Back, O::None}},           // barista: apron
      {{S::Head, O::PartyHat}, {S::Back, O::Balloon}},   // friday cat: events planner
      {{S::Head, O::FlowerCrown}, {S::Back, O::None}},   // onsen capybara: wellness coach
      {{S::Head, O::StrawHat}, {S::Back, O::Backpack}},  // nomad husky: digital nomad
      {{S::Head, O::Headphones}, {S::Face, O::RoundGlasses}}, // timezone ghost: always on a call
      {{S::Head, O::Beanie}, {S::Neck, O::Scarf}},       // pajama bear: works from the duvet
  };
  Outfit o;
  o.skin = coworkerSkin(c);
  for (const Item& it : kWork[c]) o.slots[static_cast<int>(it.slot)] = it.id;
  return o;
}
}  // namespace

extern "C" {

ppo_office* ppo_create(void) { return new ppo_office(); }
void ppo_destroy(ppo_office* o) { delete o; }

void ppo_start(ppo_office* o, uint32_t now, uint32_t seed) { o->office.start(at(now), seed); }
int ppo_load(ppo_office* o, const char* text) {
  OfficeState s;
  if (!decodeOffice(text, s)) return 0;
  o->office.load(s);
  return 1;
}
size_t ppo_save(const ppo_office* o, char* buf, size_t size) { return encodeOffice(o->office.state(), buf, size); }
size_t ppo_save_size(void) { return kOfficeSaveSize; }

void ppo_set_utc_offset(ppo_office* o, int32_t s) { o->office.setUtcOffset(s); }
void ppo_set_entitlements(ppo_office* o, uint8_t bits) { o->office.setEntitlements(bits); }
uint8_t ppo_entitlements(const ppo_office* o) { return o->office.state().entitlements; }
int ppo_available(const ppo_office* o, uint8_t c) { return o->office.available(c) ? 1 : 0; }

void ppo_settle(ppo_office* o, uint32_t now) { o->office.settle(at(now)); }

int ppo_start_focus(ppo_office* o, uint32_t now, uint8_t m) { return o->office.startFocus(at(now), m) ? 1 : 0; }
void ppo_pause_focus(ppo_office* o, uint32_t now) { o->office.pauseFocus(at(now)); }
void ppo_resume_focus(ppo_office* o, uint32_t now) { o->office.resumeFocus(at(now)); }
double ppo_end_focus(ppo_office* o, uint32_t now) { return coins(o->office.endFocus(at(now))); }
int ppo_focusing(const ppo_office* o) { return o->office.focusing() ? 1 : 0; }
int ppo_paused(const ppo_office* o) { return o->office.state().paused; }
uint32_t ppo_focus_remaining(const ppo_office* o, uint32_t now) { return o->office.focusRemainingSec(at(now)); }
uint32_t ppo_focus_planned(const ppo_office* o) { return o->office.state().focusPlannedSec; }
double ppo_session_coins(const ppo_office* o) { return coins(o->office.sessionMilli()); }

double ppo_wallet(const ppo_office* o) { return coins(o->office.state().walletMilli); }
double ppo_today(const ppo_office* o) { return coins(o->office.state().todayMilli); }
double ppo_lifetime(const ppo_office* o) { return coins(o->office.state().lifetimeMilli); }
double ppo_focus_rate(const ppo_office* o) { return coins(o->office.focusRateMilli()); }
double ppo_idle_rate(const ppo_office* o) { return coins(o->office.idleRateMilliPerMin()); }
uint8_t ppo_company(const ppo_office* o) { return o->office.state().company; }
uint32_t ppo_hops(const ppo_office* o) { return o->office.state().hops; }
int ppo_desk_count(const ppo_office* o) { return o->office.deskCount(); }
uint8_t ppo_desk(const ppo_office* o, int d) {
  return d >= 0 && d < o->office.deskCount() ? o->office.state().desks[d] : static_cast<uint8_t>(PPO_NONE);
}
uint8_t ppo_level(const ppo_office* o, uint8_t c) { return c < kCoworkerCount ? o->office.state().level[c] : 0; }
double ppo_coworker_rate(const ppo_office* o, uint8_t c, int focus) {
  return coins(o->office.coworkerRateMilli(c, focus != 0));
}
int ppo_tutorial_pending(const ppo_office* o) {
  return !o->office.state().tutorialHireUsed && o->office.state().level[kOfficeCat] == 0;
}

ppo_candidate ppo_get_candidate(const ppo_office* o, uint32_t now) {
  const Candidate c = o->office.candidate(at(now));
  ppo_candidate r;
  r.slot = c.slot;
  r.coworker = c.coworker;
  r.locked = c.locked;
  r.rehire = c.rehire;
  r.at_desk = c.atDesk;
  r.price = coins(c.priceMilli);
  r.seconds_left = c.secondsLeft;
  return r;
}
int ppo_hire(ppo_office* o, uint32_t now) { return static_cast<int>(o->office.hire(at(now))); }
int ppo_dismiss(ppo_office* o, uint8_t desk) { return o->office.dismiss(desk) ? 1 : 0; }
int ppo_can_hop(const ppo_office* o) { return static_cast<int>(o->office.canHop()); }
int ppo_hop(ppo_office* o) { return static_cast<int>(o->office.hop()); }

double ppo_order_bonus(const ppo_office* o) { return coins(o->office.orderBonusMilli()); }
double ppo_complete_order(ppo_office* o, uint32_t now) { return coins(o->office.completeOrder(at(now))); }
int ppo_orders_left_today(const ppo_office* o, uint32_t now) { return o->office.ordersLeftToday(at(now)); }
int ppo_orders_per_day(const ppo_office* o) { return o->office.economy().ordersPerDay; }

ppo_payslip ppo_get_payslip(const ppo_office* o) {
  const Payslip p = o->office.payslip();
  ppo_payslip r;
  r.day = p.day;
  r.focus_min = p.focusMin;
  r.sessions = p.sessions;
  r.orders = p.orders;
  r.earned = coins(p.earnedMilli);
  r.best_today = p.bestToday;
  r.best_month = p.bestMonth;
  r.company = p.company;
  r.lifetime = coins(p.lifetimeMilli);
  return r;
}

ppo_coworker_info ppo_coworker(uint8_t c) {
  ppo_coworker_info r{};
  if (c >= kCoworkerCount) return r;
  const CoworkerDef& d = kCoworkers[c];
  r.id = d.id;
  r.job_en = d.jobEn;
  r.job_zh_hant = d.jobZhHant;
  r.style = static_cast<uint8_t>(d.style);
  r.rarity = static_cast<uint8_t>(d.rarity);
  r.is_free = d.free ? 1 : 0;
  r.pack = d.pack;
  return r;
}

ppo_company_info ppo_company_info_at(uint8_t i) {
  ppo_company_info r{};
  if (i >= kCompanyCount) return r;
  const CompanyDef& d = kCompanies[i];
  r.id = d.id;
  r.name_en = d.nameEn;
  r.name_zh_hant = d.nameZhHant;
  r.desks = d.desks;
  r.multiplier = d.multiplier;
  r.hop_cost = d.hopCost;
  r.req_rarity = static_cast<uint8_t>(d.reqRarity);
  r.req_count = d.reqCount;
  return r;
}

int ppo_frame_count(void) { return sprites::kFrameCount; }

void ppo_render_coworker(uint8_t c, int frame, int scale, int grey, uint8_t* rgba) {
  if (!rgba || scale < 1) return;
  const int side = sprites::kWidth * scale;
  std::memset(rgba, 0, static_cast<size_t>(side) * side * 4);
  if (c >= kCoworkerCount || frame < 0 || frame >= sprites::kFrameCount) return;
  RgbaCanvas canvas(rgba, side, side);
  const sprites::SkinId skin = coworkerSkin(c);
  if (grey) {  // job seekers you can't hire yet: a plain silhouette, no work clothes
    drawIndexed(canvas, sprites::framePixels(skin, static_cast<sprites::FrameId>(frame)), sprites::kWidth,
                sprites::kHeight, sprites::kSkins[static_cast<int>(skin)].palette, 0, 0, scale, kNoTint, true);
    return;
  }
  drawPet(canvas, static_cast<sprites::FrameId>(frame), workOutfit(c), 0, 0, scale);
}

}  // extern "C"
