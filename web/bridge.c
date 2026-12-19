/* Flat exports over the office C API for the web demo (Emscripten). Structs are returned field by field,
 * so JavaScript only ever passes and receives numbers and C strings. */
#include <emscripten/emscripten.h>
#include <stdlib.h>
#include "pixelpetie/office_c.h"

static ppo_candidate cand;
static ppo_payslip slip;
static ppo_coworker_info info;
static ppo_company_info comp;

EMSCRIPTEN_KEEPALIVE void w_candidate(ppo_office* o, uint32_t now) { cand = ppo_get_candidate(o, now); }
EMSCRIPTEN_KEEPALIVE int w_cand_coworker(void) { return cand.coworker; }
EMSCRIPTEN_KEEPALIVE int w_cand_locked(void) { return cand.locked; }
EMSCRIPTEN_KEEPALIVE int w_cand_rehire(void) { return cand.rehire; }
EMSCRIPTEN_KEEPALIVE int w_cand_at_desk(void) { return cand.at_desk; }
EMSCRIPTEN_KEEPALIVE double w_cand_price(void) { return cand.price; }
EMSCRIPTEN_KEEPALIVE int w_cand_seconds_left(void) { return (int)cand.seconds_left; }
EMSCRIPTEN_KEEPALIVE int w_cand_slot(void) { return (int)cand.slot; }

EMSCRIPTEN_KEEPALIVE void w_payslip(ppo_office* o) { slip = ppo_get_payslip(o); }
EMSCRIPTEN_KEEPALIVE int w_slip_focus_min(void) { return (int)slip.focus_min; }
EMSCRIPTEN_KEEPALIVE int w_slip_sessions(void) { return slip.sessions; }
EMSCRIPTEN_KEEPALIVE int w_slip_orders(void) { return slip.orders; }
EMSCRIPTEN_KEEPALIVE double w_slip_earned(void) { return slip.earned; }
EMSCRIPTEN_KEEPALIVE int w_slip_best_today(void) { return slip.best_today; }
EMSCRIPTEN_KEEPALIVE int w_slip_best_month(void) { return slip.best_month; }
EMSCRIPTEN_KEEPALIVE double w_slip_lifetime(void) { return slip.lifetime; }

EMSCRIPTEN_KEEPALIVE void w_coworker(int c) { info = ppo_coworker((uint8_t)c); }
EMSCRIPTEN_KEEPALIVE const char* w_cw_id(void) { return info.id; }
EMSCRIPTEN_KEEPALIVE const char* w_cw_job_en(void) { return info.job_en; }
EMSCRIPTEN_KEEPALIVE const char* w_cw_job_zh(void) { return info.job_zh_hant; }
EMSCRIPTEN_KEEPALIVE int w_cw_style(void) { return info.style; }
EMSCRIPTEN_KEEPALIVE int w_cw_rarity(void) { return info.rarity; }
EMSCRIPTEN_KEEPALIVE int w_cw_free(void) { return info.is_free; }
EMSCRIPTEN_KEEPALIVE int w_cw_pack(void) { return info.pack; }

EMSCRIPTEN_KEEPALIVE void w_company(int c) { comp = ppo_company_info_at((uint8_t)c); }
EMSCRIPTEN_KEEPALIVE const char* w_co_name_en(void) { return comp.name_en; }
EMSCRIPTEN_KEEPALIVE const char* w_co_name_zh(void) { return comp.name_zh_hant; }
EMSCRIPTEN_KEEPALIVE int w_co_desks(void) { return comp.desks; }
EMSCRIPTEN_KEEPALIVE int w_co_multiplier(void) { return comp.multiplier; }
EMSCRIPTEN_KEEPALIVE double w_co_hop_cost(void) { return comp.hop_cost; }
EMSCRIPTEN_KEEPALIVE int w_co_req_rarity(void) { return comp.req_rarity; }
EMSCRIPTEN_KEEPALIVE int w_co_req_count(void) { return comp.req_count; }

/* A scratch buffer JavaScript can read sprites and saves from. */
static uint8_t scratch[64 * 64 * 4 * 4];
EMSCRIPTEN_KEEPALIVE uint8_t* w_scratch(void) { return scratch; }
EMSCRIPTEN_KEEPALIVE size_t w_scratch_size(void) { return sizeof scratch; }
