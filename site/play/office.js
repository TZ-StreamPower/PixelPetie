// The office for the web demo: the shared C++ core (compiled to WebAssembly) plus the app-side state the
// iOS OfficeStore keeps (tutorial, coach tips, work orders, last hire). Mirrors ios/Cubiclings/Model/OfficeStore.swift.
import createCore from './core.js';
import { DATA } from './data.js';

export const PPO_NONE = 0xff, PPO_COWORKERS = 24, PPO_COMPANIES = 5, PPO_MAX_DESKS = 12;
export const ENT = { full: 1, supporter: 2, pack1: 4, pack2: 8 };
export const HIRE = ['hired', 'leveledUp', 'rehired', 'gone', 'locked', 'noDesk', 'tooPoor', 'maxLevel'];
export const HOP = ['ready', 'lastCompany', 'locked', 'tooPoor', 'missingCoworkers'];
export const TUT = { welcome: 0, trial: 1, meetCat: 2, payslipHint: 3, done: 4 };
export const TIPS = ['lockScreen', 'hop', 'conveyor', 'workOrders', 'payslip', 'widget'];
export const F = Object.fromEntries(DATA.frameNames.map((n, i) => [n, i]));

// ---- language ---------------------------------------------------------------------------------------------

export const lang = { zh: true };

/** Looks up an English key in the catalog and fills %@ / %lld / %1$@ placeholders. */
export function t(key, ...args) {
  let s = lang.zh ? (DATA.zh[key] ?? key) : key;
  let i = 0;
  return s.replace(/%(\d+\$)?(@|lld|d)/g, (_, pos) => {
    const v = pos ? args[parseInt(pos) - 1] : args[i++];
    return v === undefined ? '' : String(v);
  });
}
export const pick = (en, zh) => (lang.zh ? zh : en);
export const pct = (n) => `${n}%`;
export function coins(v) {
  return v.toLocaleString(lang.zh ? 'zh-Hant' : 'en-US', { maximumFractionDigits: v < 100 ? 1 : 0, minimumFractionDigits: 0 });
}
export const clock = (s) => `${String(Math.floor(Math.max(0, s) / 60)).padStart(2, '0')}:${String(Math.max(0, s) % 60).padStart(2, '0')}`;

// ---- coworkers & companies --------------------------------------------------------------------------------

export class Coworker {
  constructor(core, index) {
    core._w_coworker(index);
    this.index = index;
    this.key = core.UTF8ToString(core._w_cw_id());
    this.jobEn = core.UTF8ToString(core._w_cw_job_en());
    this.jobZh = core.UTF8ToString(core._w_cw_job_zh());
    this.style = core._w_cw_style(); // 0 grinder, 1 balanced, 2 slacker
    this.rarity = core._w_cw_rarity();
    this.isFree = !!core._w_cw_free();
    this.pack = core._w_cw_pack();
  }
  get name() { return t(DATA.names[this.key] ?? this.key); }
  get job() { return pick(this.jobEn, this.jobZh); }
  get rarityLabel() { return ['N', 'R', 'SR', 'SSR'][this.rarity]; }
  get styleLabel() { return t(['Grinder', 'Balanced', 'Slacker'][this.style]); }
  get styleExplanation() {
    return [t('Earns ×1.5 while you focus, nothing while you\'re away.'),
      t('Earns ×1 while you focus, %@ while you\'re away.', pct(10)),
      t('Earns ×0.7 while you focus, %@ while you\'re away.', pct(20))][this.style];
  }
  get intro() { const s = DATA.intros[this.key]; return s ? t(s, pct(90)) : ''; }
  get hireLine() { const s = DATA.hireLines[this.key]; return s ? t(s) : ''; }
  get boast() { const s = DATA.boasts[this.key]; return s ? t(s) : ''; }
  get signature() { return DATA.signatures[this.key] ?? { frames: [F.wave, F.happy], name: 'Friendly wave' }; }
  get slacker() { return this.style === 2; }
}

export const RARITY_COLORS = ['#9aa3ad', '#3a7bff', '#a45bff', '#ff9d00'];

export class Company {
  constructor(core, index) {
    core._w_company(index);
    this.index = index;
    this.nameEn = core.UTF8ToString(core._w_co_name_en());
    this.nameZh = core.UTF8ToString(core._w_co_name_zh());
    this.desks = core._w_co_desks();
    this.multiplier = core._w_co_multiplier();
    this.hopCost = core._w_co_hop_cost();
    this.reqRarity = core._w_co_req_rarity();
    this.reqCount = core._w_co_req_count();
  }
  get name() { return pick(this.nameEn, this.nameZh); }
}

// ---- sprites ----------------------------------------------------------------------------------------------

const spriteCache = new Map();

// ---- the store --------------------------------------------------------------------------------------------

const SAVE = 'cubiclings-web-office', META = 'cubiclings-web-meta';

export class Office {
  static async create() {
    const core = await createCore();
    return new Office(core);
  }

  constructor(core) {
    this.core = core;
    this.o = core._ppo_create();
    this.listeners = new Set();
    this.revision = 0;
    // Demo clock: the core runs on virtual seconds so a demo can speed time up.
    this.speed = 1;
    this.virtualBase = Date.now() / 1000;
    this.realBase = Date.now() / 1000;
    this.coworkers = Array.from({ length: PPO_COWORKERS }, (_, i) => new Coworker(core, i));
    this.companies = Array.from({ length: PPO_COMPANIES }, (_, i) => new Company(core, i));
    this.lastHire = null; this.lastHired = null; this.lastHireStamp = 0;
    this.lastSession = null; this.celebrating = false; this.lastOrderBonus = null;
    this.moving = null; this.shiftEndedSinceLaunch = false;
    this.loadMeta();
    core._ppo_set_utc_offset(this.o, -new Date().getTimezoneOffset() * 60);
    if (!this.load()) { core._ppo_start(this.o, this.now, (Math.random() * 0xffffffff) >>> 0); this.save(); }
    core._ppo_settle(this.o, this.now);
    if (!core._ppo_tutorial_pending(this.o) && this.tutorial < TUT.payslipHint) this.tutorial = TUT.done;
    this.syncTutorial();
    this.pruneOrders();
  }

  get now() { return Math.floor(this.virtualBase + (Date.now() / 1000 - this.realBase) * this.speed); }
  setSpeed(speed) { this.virtualBase = this.now; this.realBase = Date.now() / 1000; this.speed = speed; this.metaSave(); this.changed(); }
  /** Jump the demo clock forward (minutes). */
  skip(minutes) { this.virtualBase += minutes * 60; this.metaSave(); this.tick(); }

  on(fn) { this.listeners.add(fn); return () => this.listeners.delete(fn); }
  changed() { this.revision++; for (const fn of this.listeners) fn(); }

  // persistence
  save() {
    const c = this.core, size = c._ppo_save_size(), buf = c._malloc(size);
    const n = c._ppo_save(this.o, buf, size);
    if (n > 0) localStorage.setItem(SAVE, c.UTF8ToString(buf));
    c._free(buf);
    this.metaSave();
  }
  load(text = localStorage.getItem(SAVE)) {
    if (!text) return false;
    const c = this.core, len = text.length * 4 + 1, buf = c._malloc(len);
    c.stringToUTF8(text, buf, len);
    const ok = c._ppo_load(this.o, buf) === 1;
    c._free(buf);
    return ok;
  }
  loadMeta() {
    let m = {};
    try { m = JSON.parse(localStorage.getItem(META) || '{}'); } catch { m = {}; }
    this.tutorial = m.tutorial ?? TUT.welcome;
    this.tipsSeen = new Set(m.tipsSeen ?? []);
    this.orders = m.orders ?? [];
    if (m.virtualBase) { this.virtualBase = m.virtualBase + (Date.now() / 1000 - m.realBase) * (m.speed ?? 1); this.speed = m.speed ?? 1; }
    this.realBase = Date.now() / 1000;
  }
  metaSave() {
    localStorage.setItem(META, JSON.stringify({ tutorial: this.tutorial, tipsSeen: [...this.tipsSeen], orders: this.orders,
      virtualBase: this.virtualBase, realBase: this.realBase, speed: this.speed }));
  }
  reset() {
    localStorage.removeItem(SAVE); localStorage.removeItem(META);
    location.reload();
  }

  /** A filled-in office, like the app's `-demo` launch argument. */
  loadDemo(company = 1) {
    const now = this.now;
    const levels = new Array(PPO_COWORKERS).fill(0);
    for (const [i, lv] of [[0, 2], [11, 3], [12, 1], [3, 2], [4, 1]]) levels[i] = lv;
    const desks = [0, 11, 12, 3, 4, ...new Array(PPO_MAX_DESKS - 5).fill(PPO_NONE)];
    const text = `company=${company}\nentitlements=1\ntutorialHireUsed=1\nwallet=1846500\nlifetime=5230000\ntoday=312000\n` +
      `day=${Math.floor(now / 86400)}\ntodayFocusMin=95\ntodaySessions=3\nhops=${company}\nlastSettle=${now}\n` +
      `desks=${desks.join(',')}\nlevel=${levels.join(',')}\n\n`;
    this.load(text);
    this.core._ppo_set_utc_offset(this.o, -new Date().getTimezoneOffset() * 60);
    this.orders = [];
    for (const title of [t('Reply to the client'), t('Expense report'), t('Update the slides')]) this.addOrder(title);
    this.tutorial = TUT.done;
    for (const tip of TIPS) this.tipsSeen.add(tip);
    this.save();
    this.changed();
  }

  /** Demo helper: pocket money. */
  grant(amount) {
    const c = this.core, size = c._ppo_save_size(), buf = c._malloc(size);
    c._ppo_save(this.o, buf, size);
    let text = c.UTF8ToString(buf);
    c._free(buf);
    const wallet = this.wallet + amount;
    text = text.replace(/^wallet=.*$/m, `wallet=${Math.round(wallet * 1000)}`);
    this.load(text);
    this.save();
    this.changed();
  }

  // ticking
  tick() {
    const c = this.core, o = this.o;
    const was = !!c._ppo_focusing(o), before = c._ppo_session_coins(o);
    c._ppo_settle(o, this.now);
    if (was && !c._ppo_focusing(o)) {
      if (this.tutorial === TUT.done) this.shiftEndedSinceLaunch = true;
      this.lastSession = Math.max(before, c._ppo_session_coins(o));
      this.save();
      this.celebrate();
    }
    this.syncTutorial();
    if (this.revision % 10 === 0) this.save();
    this.changed();
  }
  celebrate() {
    this.celebrating = true;
    this.emit('coins');
    setTimeout(() => { this.celebrating = false; this.changed(); }, 4000);
  }
  emit(sound) { this.onSound?.(sound); }

  // tutorial
  setTutorial(step) { this.tutorial = step; this.metaSave(); }
  syncTutorial() {
    const c = this.core;
    if (this.tutorial === TUT.trial && !c._ppo_focusing(this.o)) this.setTutorial(TUT.meetCat);
    if (this.tutorial < TUT.payslipHint && this.tutorial !== TUT.welcome && !c._ppo_tutorial_pending(this.o)) this.setTutorial(TUT.payslipHint);
  }
  skipTrial() { if (this.tutorial === TUT.welcome) { this.setTutorial(TUT.meetCat); this.changed(); } }
  startTrialShift() {
    if (this.tutorial !== TUT.welcome) return;
    this.lastSession = null;
    if (this.core._ppo_start_focus(this.o, this.now, 1)) this.save();
    this.setTutorial(TUT.trial);
    this.changed();
  }

  // coach tips
  get currentTip() {
    if (this.tutorial !== TUT.done) return null;
    const focusing = this.focusing, hopReady = this.hopStatus === 'ready', seen = this.tipsSeen;
    return TIPS.find((tip) => {
      if (seen.has(tip)) return false;
      switch (tip) {
        case 'lockScreen': return focusing;
        case 'hop': return hopReady && !focusing;
        case 'conveyor': return !focusing;
        case 'workOrders': return !focusing && seen.has('conveyor');
        case 'payslip': return !focusing && this.shiftEndedSinceLaunch && seen.has('workOrders');
        case 'widget': return !focusing && seen.has('payslip') && seen.has('lockScreen');
      }
      return false;
    }) ?? null;
  }
  dismissTip(tip) { this.tipsSeen.add(tip); this.metaSave(); this.changed(); }
  resetTips() { this.tipsSeen.clear(); this.metaSave(); this.changed(); }

  // money
  get wallet() { return this.core._ppo_wallet(this.o); }
  get today() { return this.core._ppo_today(this.o); }
  get lifetime() { return this.core._ppo_lifetime(this.o); }
  get focusRate() { return this.core._ppo_focus_rate(this.o); }
  get idleRate() { return this.core._ppo_idle_rate(this.o); }
  get rate() { return this.focusing ? this.focusRate : this.idleRate; }

  // office
  get company() { return this.companies[this.core._ppo_company(this.o)]; }
  get deskCount() { return this.core._ppo_desk_count(this.o); }
  coworkerAt(desk) { const i = this.core._ppo_desk(this.o, desk); return i < PPO_COWORKERS ? this.coworkers[i] : null; }
  get crew() { const out = []; for (let d = 0; d < this.deskCount; d++) { const c = this.coworkerAt(d); if (c) out.push(c); } return out; }
  level(c) { return this.core._ppo_level(this.o, c.index); }
  rateOf(c, focus = this.focusing) { return this.core._ppo_coworker_rate(this.o, c.index, focus ? 1 : 0); }
  get entitlements() { return this.core._ppo_entitlements(this.o); }
  has(bit) { return (this.entitlements & bit) !== 0; }
  available(c) { return !!this.core._ppo_available(this.o, c.index); }
  setEntitlements(bits) { this.core._ppo_set_entitlements(this.o, bits); this.save(); this.changed(); }

  // conveyor
  get candidate() {
    const c = this.core;
    c._w_candidate(this.o, this.now);
    const i = c._w_cand_coworker();
    return { coworker: i < PPO_COWORKERS ? this.coworkers[i] : null, locked: !!c._w_cand_locked(), rehire: !!c._w_cand_rehire(),
      atDesk: !!c._w_cand_at_desk(), price: c._w_cand_price(), secondsLeft: c._w_cand_seconds_left(), slot: c._w_cand_slot() };
  }
  hire() {
    const who = this.candidate.coworker;
    const outcome = HIRE[this.core._ppo_hire(this.o, this.now)] ?? 'maxLevel';
    this.lastHire = outcome;
    if (outcome === 'hired' || outcome === 'rehired') { this.lastHired = who; this.lastHireStamp++; }
    if (['hired', 'leveledUp', 'rehired'].includes(outcome)) this.save();
    this.syncTutorial();
    this.changed();
    return outcome;
  }
  sendHome(desk) { if (this.core._ppo_dismiss(this.o, desk)) this.save(); this.changed(); }
  get hopStatus() { return HOP[this.core._ppo_can_hop(this.o)] ?? 'missingCoworkers'; }
  hop() {
    const from = this.company.index, crew = this.crew;
    const ok = HOP[this.core._ppo_hop(this.o)] === 'ready';
    if (ok) { this.moving = { from, to: this.company.index, crew, started: Date.now() }; this.save(); }
    this.changed();
    return ok;
  }

  // focus
  get focusing() { return !!this.core._ppo_focusing(this.o); }
  get paused() { return !!this.core._ppo_paused(this.o); }
  get focusRemaining() { return this.core._ppo_focus_remaining(this.o, this.now); }
  get sessionCoins() { return this.core._ppo_session_coins(this.o); }
  get payslip() {
    const c = this.core; c._w_payslip(this.o);
    return { focusMin: c._w_slip_focus_min(), sessions: c._w_slip_sessions(), orders: c._w_slip_orders(), earned: c._w_slip_earned(),
      bestToday: c._w_slip_best_today(), bestMonth: c._w_slip_best_month(), lifetime: c._w_slip_lifetime() };
  }
  get sessionsToday() { return this.payslip.sessions; }
  startFocus(minutes) { this.lastSession = null; if (this.core._ppo_start_focus(this.o, this.now, minutes)) this.save(); this.changed(); }
  togglePause() {
    if (this.paused) this.core._ppo_resume_focus(this.o, this.now); else this.core._ppo_pause_focus(this.o, this.now);
    this.save(); this.changed();
  }
  endFocus() {
    const earned = this.core._ppo_end_focus(this.o, this.now);
    this.lastSession = earned;
    if (this.tutorial === TUT.done) this.shiftEndedSinceLaunch = true;
    this.save(); this.syncTutorial(); this.changed();
    return earned;
  }

  // work orders
  get orderBonus() { return this.core._ppo_order_bonus(this.o); }
  get ordersLeftToday() { return this.core._ppo_orders_left_today(this.o, this.now); }
  get ordersPerDay() { return this.core._ppo_orders_per_day(this.o); }
  get openOrders() { return this.orders.filter((o) => !o.closed); }
  closedToday() {
    const day = new Date(this.now * 1000).toDateString();
    return this.orders.filter((o) => o.closed && new Date(o.closed * 1000).toDateString() === day).sort((a, b) => b.closed - a.closed);
  }
  addOrder(title) {
    const text = title.trim().slice(0, 80);
    if (!text || this.openOrders.length >= 30) return false;
    this.orders.push({ id: crypto.randomUUID?.() ?? String(Math.random()), title: text, created: this.now, closed: null, bonus: 0 });
    this.metaSave(); this.changed();
    return true;
  }
  closeOrder(id) {
    const order = this.orders.find((o) => o.id === id && !o.closed);
    if (!order) return null;
    const bonus = this.core._ppo_complete_order(this.o, this.now);
    order.closed = this.now; order.bonus = bonus;
    this.lastOrderBonus = bonus;
    if (bonus > 0) { this.emit('coins'); this.save(); }
    this.metaSave(); this.changed();
    return bonus;
  }
  removeOrder(id) { this.orders = this.orders.filter((o) => o.id !== id); this.metaSave(); this.changed(); }
  pruneOrders() {
    const day = new Date(this.now * 1000).toDateString();
    this.orders = this.orders.filter((o) => !o.closed || new Date(o.closed * 1000).toDateString() === day);
  }

  // sprites: data URLs rendered by the core
  sprite(c, frame = 0, grey = false, tint = null) {
    const key = `${c.index}:${frame}:${grey ? 1 : 0}:${tint ?? ''}`;
    let url = spriteCache.get(key);
    if (url) return url;
    const core = this.core, buf = core._w_scratch();
    core._ppo_render_coworker(c.index, frame, 1, grey || tint ? 1 : 0, buf);
    const px = core.HEAPU8.slice(buf, buf + 16 * 16 * 4);
    if (tint) {
      const r = parseInt(tint.slice(1, 3), 16), g = parseInt(tint.slice(3, 5), 16), b = parseInt(tint.slice(5, 7), 16);
      for (let i = 0; i < px.length; i += 4) {
        const l = Math.min(255, px[i] * 1.25) / 255;
        px[i] = r * l; px[i + 1] = g * l; px[i + 2] = b * l;
      }
    }
    const canvas = document.createElement('canvas');
    canvas.width = canvas.height = 16;
    canvas.getContext('2d').putImageData(new ImageData(new Uint8ClampedArray(px.buffer), 16, 16), 0, 0);
    url = canvas.toDataURL();
    spriteCache.set(key, url);
    return url;
  }

  /** What a coworker at a desk is doing this tick (DeskView.frame in the app). */
  frameFor(c, desk) {
    const beat = this.revision + desk;
    if (this.celebrating) return beat % 2 === 0 ? F.celebrate : F.happy;
    const sig = this.signatureFrame(c, this.revision + desk * 4);
    if (sig !== null) return sig;
    if (this.focusing) return c.slacker && beat % 7 === 0 ? F.yawn : (beat % 2 === 0 ? F.workLeft : F.workRight);
    return c.slacker ? F.sleep : (beat % 5 === 0 ? F.blink : F.idle);
  }
  signatureFrame(c, beat) {
    const period = this.focusing ? 30 : 15;
    const step = ((beat % period) + period) % period;
    const frames = c.signature.frames;
    return step < frames.length ? frames[step] : null;
  }
  /** A speech bubble for this desk this tick (Memes.bubble). */
  bubble(c, desk) {
    const shifted = this.revision + desk * 6, every = 17;
    const phase = ((shifted % every) + every) % every;
    if (phase >= 4) return null;
    const round = Math.floor(shifted / every);
    const own = DATA.lines[c.key] ?? [];
    const context = this.focusing ? DATA.focusLines : DATA.idleLines;
    const pool = round % 3 === 2 || !own.length ? context : own;
    return t(pool[(round + desk) % pool.length]);
  }
  /** The payslip roast (Roasts.line). */
  roast(best) {
    const date = new Date(this.now * 1000), p = this.payslip;
    const hour = date.getHours(), wd = date.getDay(), md = [date.getMonth() + 1, date.getDate()];
    const when = [];
    if (p.focusMin === 0) when.push('zeroFocus');
    if ((hour >= 21 || hour < 4) && p.focusMin > 0) when.push('lateNight');
    if (p.focusMin >= 180) when.push('marathon');
    if (p.focusMin > 0 && p.focusMin < 30) when.push('short');
    if (p.sessions >= 6) when.push('manySessions');
    if ([[12, 24], [12, 25], [12, 31], [1, 1], [10, 31], [2, 14]].some(([m, d]) => m === md[0] && d === md[1])) when.push('holiday');
    if (wd === 5) when.push('friday');
    if (wd === 1) when.push('monday');
    if (wd === 0 || wd === 6) when.push('weekend');
    const dayNumber = Math.floor(new Date(date.getFullYear(), date.getMonth(), date.getDate()).getTime() / 86400000);
    if (!when.length && dayNumber % 2 === 1 && best.boast) return best.boast;
    const pool = DATA.roasts.filter((r) => (when.length ? when.includes(r.when) : r.when === 'any'));
    const pickLine = pool[Number((BigInt(dayNumber) * 2654435761n) % BigInt(pool.length))];
    return t(pickLine.text).replaceAll('{name}', best.name);
  }
}
