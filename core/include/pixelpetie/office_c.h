/* Plain C API over office::Office, for Swift (iOS) and any other FFI.
 * Swift imports this through a bridging header; nothing here needs C++. */
#ifndef PIXELPETIE_OFFICE_C_H
#define PIXELPETIE_OFFICE_C_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct ppo_office ppo_office;

enum { PPO_NONE = 0xFF, PPO_COWORKERS = 24, PPO_COMPANIES = 5, PPO_MAX_DESKS = 12 };
enum { PPO_ENT_FULL_GAME = 1, PPO_ENT_SUPPORTER = 2, PPO_ENT_PACK1 = 4, PPO_ENT_PACK2 = 8 };

/* office::HireResult */
enum { PPO_HIRED, PPO_LEVELED_UP, PPO_REHIRED, PPO_GONE, PPO_LOCKED, PPO_NO_DESK, PPO_TOO_POOR, PPO_MAX_LEVEL };
/* office::HopResult */
enum { PPO_HOPPED, PPO_LAST_COMPANY, PPO_HOP_LOCKED, PPO_HOP_TOO_POOR, PPO_MISSING_COWORKERS };

typedef struct {
  uint32_t slot;
  uint8_t coworker; /* PPO_NONE if nobody */
  uint8_t locked, rehire, at_desk;
  double price;     /* coins */
  uint32_t seconds_left;
} ppo_candidate;

typedef struct {
  const char* id;
  const char* job_en;
  const char* job_zh_hant;
  uint8_t style;  /* 0 grinder, 1 balanced, 2 slacker */
  uint8_t rarity; /* 0 N, 1 R, 2 SR, 3 SSR */
  uint8_t is_free;
  uint8_t pack;  /* 0 = base game, 1 = Pantry Pals (PPO_ENT_PACK1), 2 = Remote Crew (PPO_ENT_PACK2) */
} ppo_coworker_info;

typedef struct {
  const char* id;
  const char* name_en;
  const char* name_zh_hant;
  uint8_t desks;
  uint16_t multiplier;
  double hop_cost; /* coins, 0 for the last company */
  uint8_t req_rarity, req_count;
} ppo_company_info;

typedef struct {
  uint32_t day;
  uint32_t focus_min;
  uint16_t sessions;
  uint8_t orders; /* work orders that paid a bonus */
  double earned;
  uint8_t best_today, best_month, company;
  double lifetime;
} ppo_payslip;

ppo_office* ppo_create(void);
void ppo_destroy(ppo_office* o);

/* Times are unix seconds. */
void ppo_start(ppo_office* o, uint32_t now, uint32_t seed);
int ppo_load(ppo_office* o, const char* text); /* 1 on success */
size_t ppo_save(const ppo_office* o, char* buf, size_t size); /* 0 if too small */
size_t ppo_save_size(void);

void ppo_set_utc_offset(ppo_office* o, int32_t seconds);
void ppo_set_entitlements(ppo_office* o, uint8_t bits);
uint8_t ppo_entitlements(const ppo_office* o);
/* 1 if the coworker can be hired with the current entitlements. */
int ppo_available(const ppo_office* o, uint8_t c);

void ppo_settle(ppo_office* o, uint32_t now);

int ppo_start_focus(ppo_office* o, uint32_t now, uint8_t minutes);
void ppo_pause_focus(ppo_office* o, uint32_t now);
void ppo_resume_focus(ppo_office* o, uint32_t now);
double ppo_end_focus(ppo_office* o, uint32_t now); /* coins earned this session */
int ppo_focusing(const ppo_office* o);
int ppo_paused(const ppo_office* o);
uint32_t ppo_focus_remaining(const ppo_office* o, uint32_t now);
uint32_t ppo_focus_planned(const ppo_office* o);
double ppo_session_coins(const ppo_office* o);

double ppo_wallet(const ppo_office* o);
double ppo_today(const ppo_office* o);
double ppo_lifetime(const ppo_office* o);
double ppo_focus_rate(const ppo_office* o); /* coins per focus minute */
double ppo_idle_rate(const ppo_office* o);  /* coins per idle minute */
uint8_t ppo_company(const ppo_office* o);
uint32_t ppo_hops(const ppo_office* o);
int ppo_desk_count(const ppo_office* o);
uint8_t ppo_desk(const ppo_office* o, int desk);
uint8_t ppo_level(const ppo_office* o, uint8_t coworker);
double ppo_coworker_rate(const ppo_office* o, uint8_t coworker, int focus);
int ppo_tutorial_pending(const ppo_office* o);

ppo_candidate ppo_get_candidate(const ppo_office* o, uint32_t now);
int ppo_hire(ppo_office* o, uint32_t now);
int ppo_dismiss(ppo_office* o, uint8_t desk);
int ppo_can_hop(const ppo_office* o);
int ppo_hop(ppo_office* o);

/* Work orders (to-dos). The app keeps the list; the core only pays. */
double ppo_order_bonus(const ppo_office* o);                  /* coins the next paid order earns */
double ppo_complete_order(ppo_office* o, uint32_t now);       /* coins paid, 0 if none left today */
int ppo_orders_left_today(const ppo_office* o, uint32_t now); /* paid orders left today */
int ppo_orders_per_day(const ppo_office* o);

ppo_payslip ppo_get_payslip(const ppo_office* o);

ppo_coworker_info ppo_coworker(uint8_t coworker);
ppo_company_info ppo_company_info_at(uint8_t company);

/* Sprites. Frames follow sprites::FrameId (0 idle, 1 blink, 9/10 work, 14 celebrate, 22 laugh, 26 wave, 5 sleep). */
enum { PPO_SPRITE_SIZE = 16 };
int ppo_frame_count(void);
/* Draws a coworker (default skin) into an RGBA8888 buffer of (16*scale)^2 pixels.
 * The buffer is cleared to transparent first. `grey` renders a locked silhouette. */
void ppo_render_coworker(uint8_t coworker, int frame, int scale, int grey, uint8_t* rgba);

#ifdef __cplusplus
}
#endif

#endif
