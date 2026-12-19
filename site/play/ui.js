// Renders the home screen for the current skin. Every function returns an HTML string; app.js wires the
// data-act buttons. Mirrors the SwiftUI views under ios/Cubiclings/Views.
import { t, pick, coins, clock, pct, TUT, F, RARITY_COLORS } from './office.js';
import { DATA } from './data.js';
import { word } from './skins.js';

export const esc = (s) => String(s ?? '').replace(/[&<>"']/g, (c) => ({ '&': '&amp;', '<': '&lt;', '>': '&gt;', '"': '&quot;', "'": '&#39;' }[c]));

let S, O, K; // the office, skin manager, current skin (set per render)
export function bind(office, skins) { O = office; S = skins; }
export function setSkin(skin) { K = skin; }

const rate = () => coins(O.rate) + t('/min');

// ---- building blocks --------------------------------------------------------------------------------------

export function spr(c, frame = F.idle, size = 64, { grey = false, tint = null, flip = false, cls = '' } = {}) {
  return `<img class="spr ${cls}" alt="" src="${O.sprite(c, frame, grey, tint)}" style="width:${size}px;height:${size}px${flip ? ';transform:scaleX(-1)' : ''}">`;
}

export function btn(role, label, act, { h = 48, fs = 19, disabled = false, id = '', extra = '', data = '' } = {}) {
  return `<button class="sb sb-${K.button} r-${role}" style="--h:${h}px;--fs:${fs}px" data-act="${act}" ${data} ${id ? `id="${id}"` : ''} ${disabled ? 'disabled' : ''} ${extra}><span>${label}</span></button>`;
}

export function panel(body, { title = null, trailing = null, icon = null, fill = null, pad = 14, cls = '' } = {}) {
  const head = title || trailing ? `<div class="ph"><b>${esc(title ?? '')}</b><span class="muted">${esc(trailing ?? '')}</span></div>` : '';
  const style = `--pad:${pad}px${fill ? `;--fill:${fill}` : ''}`;
  if (K.panel === 'window') {
    return `<div class="panel k-window ${cls}" style="${style}"><div class="titlebar"><span>${esc((icon ? icon + ' ' : '') + (title ?? ''))}${trailing ? ` — ${esc(trailing)}` : ''}</span><i>_</i><i>□</i><i>×</i></div><div class="pb">${body}</div></div>`;
  }
  return `<div class="panel k-${K.panel} ${cls}" style="${style}">${head}${body}</div>`;
}

function headerButtons() {
  const done = O.tutorial === TUT.done;
  const b = (sym, act, label) => `<button class="hb hb-${K.button}" data-act="${act}" aria-label="${esc(label)}">${sym}</button>`;
  return `<div class="hbs">${O.has(2) ? '<span class="heart">♥</span>' : ''}${done ? b('👥', 'roster', t('Roster')) + b('🧾', 'payslip', t('Today\'s payslip')) + b('🎨', 'shop', t('Skins')) : ''}${b('⚙️', 'settings', t('Settings'))}</div>`;
}

const walletNumber = (size = 30, cls = '') => `<span class="num ${cls}" style="font-size:${size}px">${coins(O.wallet)}</span>`;
const rateFloater = () => (O.revision % 3 === 0 ? `<span class="floater">+${coins(O.rate)}</span>` : '<span class="floater off"></span>');
const mood = () => (O.focusing ? t('Mood: grinding') : t('Mood: fine (losing it)'));
const walletRates = () => `<div class="rates"><span>${t('Today')} ${coins(O.today)}</span><span>${O.focusing ? t('%@/min while focused', coins(O.focusRate)) : t('%@/min while away', coins(O.idleRate))}</span></div>`;
const coin = (size = 34) => `<span class="coin" style="--s:${size}px">¥</span>`;

// ---- wallets ----------------------------------------------------------------------------------------------

const WALLETS = {
  gold: () => `<div class="w-gold">
      <div class="row"><b class="co">${esc(O.company.name)} · Lv${O.company.index + 1}</b>${headerButtons()}</div>
      <div class="row l">${coin()}${walletNumber(30, 'shadowed')}${rateFloater()}</div>${walletRates()}
      <span class="sticker">${esc(mood())}</span><span class="stamp">${t('CERTIFIED')}</span></div>`,
  spreadsheet: () => `<div class="w-sheet bevel-up"><div class="titlebar"><span>📊 ${t('Payroll.xls')} - ${esc(O.company.name)}</span><i>_</i><i>□</i><i>×</i></div>
      <div class="menu"><u>${t('File')}</u><u>${t('Edit')}</u><u>${t('Help (none)')}</u><span class="sp"></span>${headerButtons()}</div>
      <table><tr><th></th><th>A</th><th>B</th></tr>
      <tr><th>1</th><td colspan="2" class="a1">${coin(26)}${walletNumber(26, 'blue')}${rateFloater()}</td></tr>
      <tr><th>2</th><td>${t('Today')}</td><td class="v">+${coins(O.today)}</td></tr>
      <tr><th>3</th><td>${O.focusing ? t('Focus rate') : t('Away rate')}</td><td class="v">=${rate()}</td></tr></table>
      <div class="status"><span>${t('Ready')}</span><span>${esc(mood())}</span></div></div>`,
  scoreboard: () => `<div class="w-score"><div class="row"><b class="neon-t blue">${esc(O.company.name)} · ${new Date().toTimeString().slice(0, 5)}</b>${headerButtons()}</div>
      <div class="board"><div class="row"><span class="neon-t pink">${t('CREDITS')} · ${t('Wallet')}</span><span class="combo">KPI COMBO ×${Math.max(1, O.sessionsToday)} 🔥</span></div>
      <div class="row l">${walletNumber(34, 'gold glow')}${rateFloater()}</div>${walletRates()}</div></div>`,
  stock: () => {
    const open = Math.max(0, O.wallet - O.today), ch = open > 0 ? (O.today / open) * 100 : 0;
    return `<div class="w-stock"><div class="row"><span class="muted sm">${t('Hustle index')} · NM.SH · ${esc(O.company.name)}</span>${headerButtons()}</div>
      <div class="row l">${walletNumber(32, 'red')}<span class="chg red"><span>+${coins(O.today)}</span><span>${ch >= 0 ? '+' : ''}${ch.toFixed(2)}%</span></span></div>
      <div class="muted sm">${t('Open %@ · High %@ · Rate %@', coins(open), coins(O.wallet), rate())}</div>
      <div class="tabs"><span>${t('Intraday')}</span><span class="on">${t('Daily')}</span><span>${t('Weekly')}</span><span>${t('Slack index')}</span></div>
      <div class="red xs">${t('MA5 limit-up alert 🚀')}</div>${candles(O.company.index, O.today)}</div>`;
  },
  lcd: () => `<div class="device"><div class="row"><span class="dev-t">CUBICLINGS · ${t('Time clock')}</span><span class="dev-t">● REC</span>${headerButtons()}</div>
      <div class="lcd"><div class="row"><b>${esc(O.company.name)}</b><span class="num" style="font-size:11px">${new Date().toTimeString().slice(0, 5)}</span></div>
      <div class="row l"><span class="num" style="font-size:26px">¥</span>${walletNumber(30)}${rateFloater()}</div>
      <div class="row"><span>${t('Today')} +${coins(O.today)}</span><span>${O.focusing ? t('Grinding') : t('Slacking')} ${rate()}</span></div></div></div>`,
  receipt: () => `<div class="w-receipt paper-slip"><div class="row r">${headerButtons()}</div>
      <h3>${t('%@ Corner Shop', esc(O.company.name))}</h3><div class="c sm dim">${t('Cashier: %@ · Till 007', esc(O.coworkerAt(0)?.name ?? 'Petie'))}</div>
      <div class="c sm dim">${new Date().toLocaleString(pick('en-US', 'zh-Hant'), { dateStyle: 'short', timeStyle: 'short' })}</div><hr class="dash">
      <div class="row"><span>${t('Received today')}</span><span>+${coins(O.today)}</span></div><div class="row"><span>${t('Overtime surcharge')}</span><span>-0.0</span></div>
      <div class="row"><span>${t('The boss\'s pie')}</span><span>∞</span></div><hr class="dash">
      <div class="row"><span>${t('Balance')}</span><span><span class="num" style="font-size:20px">¥</span> ${walletNumber(24)}</span></div>
      ${barcode(O.company.index)}<div class="c xs dim">${t('* Thank you. Clock in again soon *')}</div></div>`,
  jar: () => `<div class="w-jar"><div class="bulbs">${Array.from({ length: 14 }, (_, i) => `<i style="--c:${['#FF5D5D', '#FFD23F', '#7DFF6B', '#5EC8FF', '#FF8AD8'][i % 5]};--y:${Math.sin(((i + 0.5) / 14) * Math.PI) * 14}px"></i>`).join('')}</div>
      <div class="row r">${headerButtons()}</div><div class="sign">${t('🏮 %@ Night Market · Open for business 🏮', esc(O.company.name))}</div>
      <div class="jar"><div>${t('Lucky jar')}</div><div class="row c">${walletNumber(28)}${rateFloater()}</div><div class="sm">${t('Today +%@ · Trading %@', coins(O.today), rate())}</div></div></div>`,
  vending: () => `<div class="w-vend"><div class="row"><b class="vt">${t('%@ Vending', esc(O.company.name))}</b>${headerButtons()}</div>
      <div class="led"><div><div class="sm">${t('Balance')}</div><span class="num" style="font-size:18px">¥</span>${walletNumber(24)}</div>
      <div class="rt sm"><div>${t('Today')} +${coins(O.today)}</div><div>${rate()}</div></div></div></div>`,
  sticky: () => `<div class="w-sticky"><div class="row r">${headerButtons()}</div><div class="row t">
      <div class="note yellow tilt-l"><div>${t('%@ piggy bank', esc(O.company.name))}</div><div class="red"><span class="num" style="font-size:24px">¥</span>${walletNumber(30)}</div><div class="sm">${t('Today +%@ ✓ · %@', coins(O.today), rate())}</div></div>
      <div class="note blue tilt-r tape"><div class="xs">TODO</div><div class="sm">${t('☐ Clock in')}</div><div class="sm">${t('☐ Look busy')}</div><div class="sm"><s>${t('Go home')}</s></div></div></div></div>`,
  gameboy: () => `<div class="bezel"><div class="row"><span class="batt">● BATTERY</span>${headerButtons()}</div>
      <div class="gbscreen"><div>${esc(O.company.name)}  LV${O.company.index + 1}</div><div class="row l">${walletNumber(30)}<span class="num" style="font-size:14px">G</span>${rateFloater()}</div><div class="num" style="font-size:10px">+${coins(O.today)} TODAY</div></div></div>`,
  scroll: () => `<div class="w-sect"><div class="row r">${headerButtons()}</div><h2>${t('%@ Sect', esc(O.company.name))}</h2>
      <div class="c sm spaced">${t('Office cultivation · %@ stage, level %lld', realm(O.company.index), O.company.index + 1)}</div>
      <div class="stones"><i class="corner tl"></i><i class="corner br"></i><span class="seal">${t('Dao heart steady')}</span>
      <div class="sm spaced">${t('Spirit stones')}</div><div class="big">${pick(coins(O.wallet), chineseNumber(Math.floor(O.wallet)))}</div>
      <div class="xs muted">${t('Absorbed today %@ · seclusion %@', coins(O.today), rate())}</div></div></div>`,
  merit: () => `<div class="w-merit"><div class="row r">${headerButtons()}</div><div class="spaced muted">${t('%@ · Cyber Zen Temple', esc(O.company.name))}</div>
      <div class="spaced muted">${t('Merit today')}</div>${walletNumber(56, 'gold glow')}<div class="muted sm">${t('+%@ · knocks itself %@', coins(O.today), rate())}</div></div>`,
  checkup: () => {
    const b = burnout();
    const row = (a, r, n, up, head = false) => `<tr class="${head ? 'head' : ''}"><td>${a}</td><td class="${head ? '' : up ? 'up' : 'down'}">${r}</td><td class="muted">${n}</td><td class="${up ? 'up' : 'down'}">${head ? '' : up ? '↑' : '↓'}</td></tr>`;
    return `<div class="w-check"><div class="row t"><div><h2>${t('Burnout Checkup Report')}</h2><div class="sm">${t('Patient: %@ · No. NM-2026-1219', esc(O.company.name))}</div></div>${headerButtons()}</div>
      <div class="card row l"><div class="ring" style="--p:${b}"><div><div class="xs muted">${t('Burnout')}</div><b>${b}%</b></div></div>
      <div><div class="sm">${t('Salary balance')}</div><div><span class="num" style="font-size:22px">¥</span>${walletNumber(26)}</div><div class="sm good">${t('Today +%@ ↑ · %@', coins(O.today), rate())}</div></div></div>
      <table class="card">${row(t('Item'), t('Result'), t('Normal'), false, true)}${row(t('Shifts today'), O.sessionsToday, '&lt;8', true)}
      ${row(t('Slacking'), O.focusing ? t('Low') : t('High'), t('Moderate'), !O.focusing)}${row(t('Mental state'), t('Unhinged'), t('Stable'), true)}
      ${row(t('Pie tolerance'), t('Very high'), '—', true)}${row(t('Glasses of water'), Math.max(1, O.sessionsToday), '8', false)}</table></div>`;
  },
  cctv: () => `<div class="w-cctv"><div class="row"><b>CAM-01 · ${esc(O.company.name)}</b><span class="num" style="font-size:9px">${new Date().toLocaleString(pick('en-US', 'zh-Hant'), { month: '2-digit', day: '2-digit', hour: '2-digit', minute: '2-digit' })}</span>${headerButtons()}</div>
      <div>&gt; ${t('Balance')} ¥ ${walletNumber(20)} · +${rate()}</div><div>&gt; ${t('Today +%@ · slack index %@', coins(O.today), O.focusing ? t('low') : t('high'))}_</div></div>`,
  answerSheet: () => {
    const digits = String(Math.max(0, Math.floor(O.wallet))).padStart(4, '0').split('');
    return `<div class="w-exam"><div class="row r">${headerButtons()}</div><h3 class="red c">${t('Office Workers\' Unified Exam · Answer Sheet')}</h3>
      <div class="red xs c">${t('Site: %@ · Subject: Grinding (general) · Use a 2B pencil', esc(O.company.name))}</div>
      <div class="cols">${digits.map((d) => `<div class="col"><div class="red xs">[${d}]</div>${Array.from({ length: 10 }, (_, n) => `<i class="${String(n) === d ? 'on' : ''}">${n}</i>`).join('')}</div>`).join('')}</div>
      <div class="red sm c">${t('↑ Candidate number = balance · Today +%@', coins(O.today))}</div></div>`;
  },
  newspaper: () => `<div class="w-news"><div class="row r">${headerButtons()}</div><h1>${t('%@ Daily', esc(O.company.name))}</h1><hr class="thick">
      <div class="row xs"><span>${new Date().toLocaleDateString(pick('en-US', 'zh-Hant'), { dateStyle: 'full' })}</span><span>${t('Today')} +${coins(O.today)}</span><span>${t('Price: ¥%@', coins(O.wallet))}</span></div><hr>
      <div class="extra">${t('EXTRA! EXTRA!')}</div><h2>${t('Balance breaks ¥%@', coins(O.wallet))}</h2><h2>${t('Boss: “This is only the beginning”')}</h2></div>`,
  weather: () => `<div class="w-weather"><div class="row r">${headerButtons()}</div><div class="city">${esc(O.company.name)}</div>
      <div class="deg">${burnout()}°</div><div>${t('Heavy burnout · overtime showers likely')}</div><div class="sm">${t('Balance')} ¥ ${walletNumber(16)} · ${t('Today')} +${coins(O.today)}</div></div>`,
  badge: () => {
    const c = O.coworkerAt(0);
    return `<div class="w-badge"><div class="row r">${headerButtons()}</div><div class="strap"><i></i></div>
      <div class="card"><div class="top"><div>${t('%@ · Staff badge', esc(O.company.name))}</div><div class="xs">STAFF · NO. 0007</div><i class="slot"></i></div>
      <div class="photo">${c ? spr(c, F.happy, 96) : ''}</div><div class="nm">${esc(c?.name ?? 'Petie')}</div><div class="xs dim">${esc(c?.job ?? '')} · NM-1219</div>
      <div class="xs dim">${t('Card balance')}</div><div class="red"><span class="num" style="font-size:26px">¥</span>${walletNumber(32)}</div>
      <div class="xs good">${t('Today +%@ · %@', coins(O.today), rate())}</div><div class="row"><i class="chip"></i>${qr(O.company.index)}</div></div></div>`;
  },
};

export const header = () => WALLETS[K.wallet]();

function realm(tier) { return [t('Qi refining'), t('Foundation'), t('Golden core'), t('Nascent soul'), t('Ascension')][Math.min(4, Math.max(0, tier))]; }
export const burnout = () => (O.focusing ? 98 : Math.min(97, 62 + O.sessionsToday * 9));

function chineseNumber(n) {
  const d = '零一二三四五六七八九', u = ['', '十', '百', '千'];
  const small = (n) => {
    let out = '', zero = false;
    for (let i = 3; i >= 0; i--) {
      const x = Math.floor(n / 10 ** i) % 10;
      if (x === 0) { if (out) zero = true; } else { if (zero) { out += '零'; zero = false; } out += (x === 1 && i === 1 && !out ? '' : d[x]) + u[i]; }
    }
    return out;
  };
  if (n <= 0) return '零';
  if (n >= 1e8) return chineseNumber(Math.floor(n / 1e8)) + '億' + (n % 1e8 ? (n % 1e8 < 1e7 ? '零' : '') + chineseNumber(n % 1e8) : '');
  if (n >= 1e4) return small(Math.floor(n / 1e4)) + '萬' + (n % 1e4 ? (n % 1e4 < 1000 ? '零' : '') + small(n % 1e4) : '');
  return small(n);
}

function rng(seed) { let s = seed >>> 0 || 1; return () => ((s = (s * 1664525 + 1013904223) >>> 0) / 4294967296); }
function candles(seed, last) {
  const r = rng(seed + 11), n = 24, closes = [];
  let v = 0;
  for (let i = 0; i < n; i++) { v += r() * 2 - 0.75; if (i === n - 1) v += Math.min(3, last / 200); closes.push(v); }
  const lo = Math.min(...closes) - 1.2, hi = Math.max(...closes) + 1.2, H = 110, W = 340;
  const y = (x) => H - 6 - ((x - lo) / (hi - lo)) * (H - 12);
  let out = '';
  for (let i = 0; i < n; i++) {
    const o = i ? closes[i - 1] : closes[0] - 0.5, c = closes[i], up = c >= o, col = up ? 'var(--cta)' : 'var(--good)', x = (W / n) * (i + 0.5);
    out += `<line x1="${x}" x2="${x}" y1="${y(Math.max(o, c) + r() * 0.6)}" y2="${y(Math.min(o, c) - r() * 0.6)}" stroke="${col}" stroke-width="1.5"/>`;
    out += `<rect x="${x - 4}" y="${y(Math.max(o, c))}" width="8" height="${Math.max(2, y(Math.min(o, c)) - y(Math.max(o, c)))}" fill="${up ? 'none' : col}" stroke="${col}" stroke-width="1.5"/>`;
  }
  return `<svg class="candles" viewBox="0 0 ${W} ${H}" preserveAspectRatio="none">${out}</svg>`;
}
function barcode(seed) {
  const r = rng(seed + 7); let x = 0, out = '';
  while (x < 300) { const w = 1 + Math.floor(r() * 3); out += `<rect x="${x}" width="${w}" height="44"/>`; x += w + 1 + Math.floor(r() * 3); }
  return `<svg class="barcode" viewBox="0 0 300 44" preserveAspectRatio="none">${out}</svg>`;
}
function qr(seed) {
  const r = rng(seed + 99), n = 21; let out = '';
  for (let y = 0; y < n; y++) for (let x = 0; x < n; x++) {
    const f = (x < 8 && y < 8) || (x > n - 9 && y < 8) || (x < 8 && y > n - 9);
    if (!f && r() < 0.5) out += `<rect x="${x}" y="${y}" width="1" height="1"/>`;
  }
  for (const [x, y] of [[0, 0], [n - 7, 0], [0, n - 7]]) out += `<rect x="${x}" y="${y}" width="7" height="7"/><rect x="${x + 1}" y="${y + 1}" width="5" height="5" fill="#fff"/><rect x="${x + 2}" y="${y + 2}" width="3" height="3"/>`;
  return `<svg class="qr" viewBox="0 0 ${n} ${n}">${out}</svg>`;
}

// ---- banners ----------------------------------------------------------------------------------------------

export function ticker() {
  if (!K.ticker) return '';
  const i = Math.floor(Date.now() / 4000) % DATA.notices.length;
  return `<div class="ticker"><span class="tag">📢</span><span class="tk" key="${i}">${esc(t(DATA.notices[i]))}</span></div>`;
}

export function trialBanner() {
  if (S.trial) {
    const left = S.trialSecondsLeft() ?? 0, s = S.current;
    return `<div class="trial"><span>${t('Trying %@ · %@ left', t(s.title), clock(left))}</span><button data-act="shop" class="keep">${t('Keep it')}</button><button data-act="end-trial" aria-label="${t('End trial')}">✕</button></div>`;
  }
  if (S.trialEnded) return `<div class="trial" data-act="shop">${t('%@ trial is over. Back to your own skin.', t(S.trialEnded && (window.__skinTitle?.(S.trialEnded) ?? '')))}</div>`;
  return '';
}

export function tutorialBanner() {
  const petie = O.coworkers[0];
  const text = {
    [TUT.welcome]: t('Welcome aboard! I\'m Petie. Clock in for a 1-minute trial shift and watch the coins roll in.'),
    [TUT.trial]: t('Focus mode pays full wages. Try locking your phone: the countdown follows you to the Lock Screen. Someone is on their way in…'),
    [TUT.meetCat]: t('Shift done! Your first coworker just walked in. Hire them, it\'s on the house.'),
    [TUT.payslipHint]: t('Welcome to the team! Clock in whenever you need to focus; the office earns a little while you\'re away. Want a payslip reminder at clock-out time?'),
  }[O.tutorial];
  let extra = '';
  if (O.tutorial === TUT.welcome) extra = `<a class="link" data-act="skip-trial">${t('Played before? Skip the trial')}</a>`;
  if (O.tutorial === TUT.payslipHint) extra = `<div class="row g">${btn('primary', t('Remind me at 18:30'), 'tut-done', { h: 34, fs: 14 })}${btn('secondary', t('Not now'), 'tut-done', { h: 34, fs: 14 })}</div>`;
  return panel(`<div class="row t g">${spr(petie, O.tutorial === TUT.trial ? F.workLeft : F.happy, 48)}<div class="grow"><div>${text}</div>${extra}</div></div>`,
    { title: K.panel === 'window' ? t('Petie') : null, icon: '💬', pad: 12 });
}

export function coachBanner(tip) {
  const frame = tip === 'lockScreen' ? F.workLeft : tip === 'hop' ? F.celebrate : F.happy;
  return panel(`<div class="row t g">${spr(O.coworkers[0], frame, 40)}<div class="grow"><div>${t(DATA.tips[tip])}</div>
    <div style="max-width:120px;margin-top:8px">${btn('secondary', t('Got it'), 'tip', { h: 32, fs: 14, data: `data-tip="${tip}"` })}</div></div></div>`,
    { title: K.panel === 'window' ? t('Petie') : null, icon: '💬', pad: 12 });
}

// ---- desks ------------------------------------------------------------------------------------------------

function bubbleFor(c, desk) {
  const line = c && O.bubble(c, desk);
  return line ? `<span class="bubble b-${K.desks}">${esc(line)}</span>` : '';
}
/** One desk slot: the coworker's content plus a bubble and a tap target. */
function slot(desk, inner, cls = '') {
  const c = O.coworkerAt(desk);
  return `<div class="slot ${cls}" ${c ? `data-act="coworker" data-desk="${desk}"` : ''}>${inner(c, c ? O.frameFor(c, desk) : F.idle)}${c ? bubbleFor(c, desk) : ''}</div>`;
}
const desks = (inner, cls) => Array.from({ length: O.deskCount }, (_, d) => slot(d, (c, f) => inner(c, f, d), cls)).join('');
const lv = (c) => O.level(c);

const DESKS = {
  cards: () => `<div class="d-cards" style="${backdropStyle()}"><div class="wall">${officeWall()}</div><div class="grid3">${desks((c, f) => c
      ? `<div class="desk">${spr(c, f, 68)}<span class="lvtag ${lv(c) >= 3 ? 'gold' : ''}">Lv${lv(c)}</span><i class="tbl"></i><div class="nm">${esc(c.name)}</div></div>`
      : `<div class="desk empty"><div class="muted sm">${t('Empty desk')}</div><div class="muted xs">${t('Hiring…')}</div></div>`)}</div></div>`,
  icons: () => panel(`<div class="d-icons grid3">${desks((c, f, d) => c
      ? `<div class="icon ${c.slacker && !O.focusing ? 'faded' : ''}">${spr(c, f, 72)}<div class="nm ${d === 1 ? 'sel' : ''}">${esc(c.name)}.exe</div></div>`
      : `<div class="icon"><div style="font-size:28px">📁</div><div class="nm muted">${t('Empty desk')}</div></div>`)}</div>`, { title: t('Desks.exe'), icon: '🖥', pad: 0 }),
  glow: () => `<div class="d-glow"><div class="wall night">${officeWall(true)}</div><span class="late">${t('Still working late')}</span><div class="grid3">${desks((c, f) => c
      ? `<div class="gdesk">${spr(c, f, 68)}<span class="lv neon-t gold">LV${lv(c)}</span><div class="nm">${esc(c.name)}</div></div>`
      : `<div class="gdesk empty muted sm">${t('Empty desk')}</div>`)}</div></div>`,
  floating: () => `<div class="d-tank grid3">${desks((c, f, d) => c
      ? `<div class="fish" style="margin-top:${d % 3 === 1 ? 0 : 18}px">${spr(c, f, 70, { flip: d % 2 === 1 })}<i class="trail ${d % 2 ? 'l' : ''}"></i><div class="nm pillname">${esc(c.name)}${c.slacker && !O.focusing ? ' 💤' : ''}</div></div>`
      : `<div class="fish empty"><div class="bubblering">🫧</div><div class="xs">${t('Empty tank spot')}</div></div>`)}</div>`,
  holdings: () => {
    const rates = O.crew.map((c) => O.rateOf(c)), avg = rates.length ? rates.reduce((a, b) => a + b, 0) / rates.length : 0;
    const mv = (c) => (avg > 0 ? Math.max(-10, Math.min(10, (O.rateOf(c) / avg - 1) * 10)) : 0);
    return `<div class="d-hold"><div class="muted sm">${t('My holdings (desks)')}</div>${desks((c, f) => c
      ? `<div class="hrow">${spr(c, f, 40)}<b>${esc(c.name)}</b>${mv(c) >= 10 ? `<span class="ptag red-bg">${t('Limit up')}</span>` : ''}<span class="sp"></span><span class="num ${mv(c) >= 0 ? 'red' : 'green'}" style="font-size:11px">${mv(c) >= 0 ? '+' : ''}${mv(c).toFixed(1)}%</span><span class="muted sm w64">${coins(O.rateOf(c))}${t('/min')}</span></div>`
      : `<div class="hrow muted"><span style="width:40px;text-align:center">—</span>${t('Empty desk')}</div>`)}</div>`;
  },
  lcd: () => {
    const crew = O.crew, slack = crew.filter((c) => c.slacker).length;
    return `<div class="device"><div class="lcd"><div class="grid4">${desks((c, f) => (c ? spr(c, f, 56, { tint: '#9BBC0F' }) : '<span class="num">--</span>'))}</div>
      <div class="c">${t('Staff %lld/%lld · Late 0 · Left early %lld', crew.length, O.deskCount, O.focusing ? 0 : slack)}</div></div></div>`;
  },
  lineItems: () => `<div class="d-items paper-slip">${desks((c, f, d) => c
      ? `<div class="irow">${spr(c, f, 34)}<span class="grow ell">${esc(c.name)}  ${esc(c.job)}${d === 0 ? ' ×1' : ` Lv${lv(c)}`}</span><span>${coins(O.rateOf(c))}${t('/min')}</span></div>`
      : `<div class="irow dim"><span style="width:34px"></span><span class="grow">${t('Empty desk')}</span><span>0.0</span></div>`)}<hr class="dash"></div>`,
  stalls: () => `<div class="d-stalls grid3">${desks((c, f) => `<div class="stall"><i class="awning"></i>${c
      ? `${spr(c, f, 62)}<div class="xs ell">${esc(c.name)} · ${c.slacker && !O.focusing ? t('Closed up') : esc(c.job)}</div>`
      : `<div class="muted sm" style="height:78px;display:grid;place-items:center">${t('Stall for rent')}</div>`}</div>`)}</div>`,
  shelf: () => `<div class="d-shelf grid3">${desks((c, f, d) => `<div class="sslot">${c ? spr(c, f, 64) : `<div class="sm restock">${t('Restocking')}</div>`}<i class="coil"></i>
      <span class="price">${['A', 'B', 'C', 'D'][Math.floor(d / 3)]}${(d % 3) + 1} · ${c ? coins(O.rateOf(c)) : '--'}${t('/min')}</span></div>`)}</div>`,
  polaroids: () => `<div class="d-pola grid3">${desks((c, f, d) => `<div class="pola" style="transform:rotate(${[-3, 2, -1.5, 2.5, -2, 1.5, -2.5, 1, -1][d % 9]}deg)">${c
      ? `<div class="ph">${spr(c, f, 64)}</div><div class="nm">${esc(c.name)}${c.slacker && !O.focusing ? ' 💤' : ''}</div>`
      : `<div class="note pink pin">${t('Hiring! Tear one off')}</div>`}</div>`)}</div>`,
  handheld: () => `<div class="bezel"><div class="gbscreen grid3">${desks((c, f) => (c ? spr(c, f, 66, { tint: '#9BBC0F' }) : '<span class="num dim">· · ·</span>'))}</div><div class="gbbrand">CUBICLINGS COLOR</div></div>`,
  immortals: () => `<div class="d-imm grid3">${desks((c, f) => `<div class="imm"><i class="aura ${c ? '' : 'dim'}"></i>${c
      ? `${spr(c, f, 64)}<div>${esc(c.name)}</div><div class="xs jade">${c.slacker && !O.focusing ? t('In seclusion') : t('%@ stage', realm(lv(c) >= 5 ? 2 : lv(c) >= 3 ? 1 : 0))}</div>`
      : `<div class="muted sm" style="height:96px;display:grid;place-items:center">${t('Seat awaits')}</div>`}</div>`)}</div>`,
  woodenFish: () => {
    const down = (O.revision + (window.__knocks ?? 0)) % 2 === 0;
    return `<div class="d-fish"><div class="woodfish ${down ? 'down' : ''}" data-act="knock"><i class="body"></i><i class="mallet"></i>
      <span class="m1">${t('Merit +1')}</span><span class="m2">${t('Burnout -1')}</span><span class="m3">+${coins(O.rate)}</span></div>
      <div class="muted c">${t('“The pie is empty; the merit is real.”')}</div><div class="row">${desks((c, f) => (c ? `${spr(c, f, 50)}<div class="xs muted ell">${esc(c.name)}</div>` : '<div class="muted">○</div>'), 'grow c')}</div></div>`;
  },
  ward: () => panel(`<div class="muted sm">${t('Colleagues on the ward')}</div><div class="grid5">${desks((c, f) => (c
      ? `${spr(c, f, 52)}<div class="xs ell">${esc(c.name)}</div>` : `<div class="muted" style="height:52px;font-size:18px">+</div><div class="xs muted">${t('Free bed')}</div>`), 'c')}</div>`),
  cctv: () => {
    const box = (c, d) => {
      const slack = c.slacker && !O.focusing;
      if (!O.focusing && !slack) return '';
      const score = slack ? 87 : 90 + ((d * 7 + Math.floor(O.revision / 10)) % 10);
      return `<i class="aibox ${slack ? 'y' : 'r'}"><b>${slack ? t('Reasonable slacking') : t('Really working')} ${score}%</b></i>`;
    };
    const cand = O.candidate.coworker, c0 = O.coworkerAt(0);
    return `<div class="d-cctv"><div class="cam"><div><span class="rec">●</span> ${t('REC · Meow supervisor on duty')}</div><div class="grid3">${desks((c, f, d) => (c
      ? `<div class="camslot">${spr(c, f, 70, { tint: '#7DFF8A' })}${box(c, d)}</div>` : `<div class="muted sm" style="height:78px">${t('No signal')}</div>`))}</div></div>
      <div class="row g"><div class="cam small"><div class="sm">${t('CAM-02 Pantry')}</div>${c0 ? spr(c0, F.idle, 44, { tint: '#7DFF8A' }) : ''}<div class="sm yel">${t('Refill #%lld', O.sessionsToday + 1)}</div></div>
      <div class="cam small"><div class="sm">${t('CAM-03 Door')}</div>${cand ? spr(cand, F.idle, 44, { tint: '#7DFF8A' }) : ''}<div class="sm yel">${cand ? t('Visitor: %@', esc(cand.name)) : t('Nobody')}</div></div></div></div>`;
  },
  multipleChoice: () => {
    const first = O.crew[0];
    return `<div class="d-exam"><span class="grade">98</span><div class="red sm">${t('I. Single choice (each colleague %@/min)', first ? coins(O.rateOf(first)) : '0')}</div>${desks((c, f) => {
      if (!c) return `<div class="qrow dim sm">${t('(question left blank)')}</div>`;
      const ans = c.slacker ? (O.focusing ? 2 : 3) : c.index % 3;
      return `<div class="qrow">${spr(c, f, 38)}<span class="w64 ell">${esc(c.name)}</span>${['A', 'B', 'C', 'D'].map((l, i) => `<i class="${i === ans ? 'on' : ''}">${l}</i>`).join('')}</div>`;
    })}<div class="red sm">${t('II. Bonus: may the new hire get a raise? ⬤ Yes ◯ No')}</div></div>`;
  },
  columns: () => {
    const lead = O.coworkerAt(0), slacker = O.crew.find((c) => c.slacker);
    return `<div class="d-news"><div class="row t g"><div class="photo">${slot(0, (c, f) => (c ? spr(c, f, 120, { grey: true }) : ''))}<div class="xs">${t('▲ %@ at their desk, insisting “it works on my machine”.', esc(lead?.name ?? '—'))}</div></div>
      <div class="grow sm"><p>${t('Our reporter: as of press time, %@ earns %@ a minute. Intern %@ says “I\'m here to learn”.', esc(O.company.name), coins(O.rate), esc(lead?.name ?? 'Petie'))}</p>
      ${slacker ? `<p>${t('Also: %@ has not been seen working for three days. HR: “That\'s normal.”', esc(slacker.name))}</p>` : ''}<p>${t('Weather: heavy burnout, scattered requirement changes.')}</p></div></div>
      <div class="strip">${Array.from({ length: Math.max(1, O.deskCount - 1) }, (_, i) => slot(i + 1, (c, f) => (c ? spr(c, f, 44, { grey: true }) : ''))).join('')}</div></div>`;
  },
  forecast: () => {
    const h = new Date().getHours();
    const hourly = [[t('Now'), '🔥', burnout()], [h + 1, '📊', 95], [h + 2, '🍱', 40], [h + 3, '😪', 99], [h + 4, '📞', 97], [h + 5, '🏃', 12]];
    const feels = (c) => (c.slacker ? (O.focusing ? t('Fog') : t('Sunny')) : O.focusing ? (c.index % 2 ? t('Showers') : t('Thunder')) : t('Cloudy'));
    const card = (title, body) => `<div class="wcard"><div class="xs dim">${title}</div>${body}</div>`;
    return `<div class="d-weather">${card(t('☁︎ Hourly burnout forecast'), `<div class="row">${hourly.map(([a, e, d]) => `<div class="c grow"><div class="sm">${a}</div><div style="font-size:20px">${e}</div><div class="sm">${d}°</div></div>`).join('')}</div>`)}
      ${card(t('👥 How each desk feels'), `<div class="grid5">${desks((c, f) => (c ? `${spr(c, f, 52)}<div class="sm">${feels(c)}</div>` : '<div style="height:52px"></div><div>—</div>'), 'c')}</div>`)}
      ${card(t('📅 This week'), [[t('Mon'), '😫', 95], [t('Wed'), '😐', 60], [t('Fri'), '🥳', 15]].map(([d, e, v]) => `<div class="row wk"><span class="w40">${d}</span><span>${e}</span><span class="bar"><i style="width:${v}%"></i></span><span class="w36 r">${v}°</span></div>`).join(''))}</div>`;
  },
  badgeRow: () => `<div class="d-badges grid5">${Array.from({ length: Math.max(1, O.deskCount - 1) }, (_, i) => slot(i + 1, (c, f) => (c
      ? `${spr(c, f, 54)}<div class="xs ell">${esc(c.name)}</div>` : `<div style="height:54px;font-size:20px">+</div><div class="xs">${t('Hire')}</div>`), 'c muted')).join('')}</div>`,
};

export const deskArea = () => DESKS[K.desks]();

// The office wall behind desk cards, simplified from OfficeBackdrop.swift: one look per company tier.
const WALLS = [
  { wall: '#B8724A', floor: '#C79A64', view: ['#8FD3FF', '#CFEFFF'], deco: '🪴', name: 'workshop' },
  { wall: '#E9E4F5', floor: '#D9C9A8', view: ['#9FD8FF', '#E6F6FF'], deco: '☕', name: 'startup' },
  { wall: '#DDE8F0', floor: '#B9C4CE', view: ['#7FB8F0', '#CBE5FF'], deco: '🖥', name: 'bigtech' },
  { wall: '#2E3A4A', floor: '#6B5A4A', view: ['#3A6FB0', '#9FC4EE'], deco: '📈', name: 'listed' },
  { wall: '#F4EBDD', floor: '#A27B5A', view: ['#FFC48A', '#FFE9D0'], deco: '🍾', name: 'penthouse' },
];
function backdropStyle() { const w = WALLS[O.company.index]; return `--wall:${w.wall};--floor:${w.floor}`; }
function officeWall(night = false) {
  const w = WALLS[O.company.index], hour = new Date().getHours(), dark = night || hour >= 19 || hour < 6;
  const sky = dark ? ['#1B2350', '#3A2E6E'] : w.view;
  return `<div class="win" style="background:linear-gradient(${sky[0]},${sky[1]})">${dark ? '<i class="moon"></i>' : '<i class="sun"></i>'}<i class="city"></i></div>
    <span class="deco">${w.deco}</span><span class="clock">🕘</span>`;
}

// ---- job market, orders, hop --------------------------------------------------------------------------------

export function candidateCard() {
  const c = O.candidate, who = c.coworker;
  let body;
  if (who) {
    const frame = c.locked ? F.idle : c.secondsLeft % 2 === 0 ? F.wave : F.idle;
    const note = c.atDesk ? t('Already on your team: hiring again levels them up') : c.rehire ? t('Old colleague: comes back at their old level') : '';
    let label;
    if (c.locked && who.pack === 2) label = t('Get the Remote Crew pack to hire');
    else if (c.locked && who.pack) label = t('Get the Pantry Pals pack to hire');
    else if (c.locked) label = t('Unlock the full game to hire');
    else if (c.price === 0) label = t('Hire for free');
    else label = `${c.atDesk ? t('Level up') : t('Hire')}  🪙 ${coins(c.price)}`;
    const msg = { gone: t('They already left.'), locked: t('Needs the full game.'), noDesk: t('No free desk. Send someone home first.'),
      tooPoor: t('Not enough coins yet.'), maxLevel: t('Already at the top level.') }[O.lastHire] ?? '';
    const hired = O.lastHired && ['hired', 'rehired'].includes(O.lastHire) ? `<div class="row g sm">${spr(O.lastHired, F.happy, 24)}<span>${esc(O.lastHired.name)}: “${esc(O.lastHired.hireLine)}”</span></div>` : '';
    body = `<div class="row g">${spr(who, frame, 72, { grey: c.locked })}<div class="grow"><div class="row g"><b class="big2">${c.locked ? '???' : esc(who.name)}</b><span class="rtag" style="background:${RARITY_COLORS[who.rarity]}">${who.rarityLabel}</span></div>
      <div class="muted sm">${c.locked ? '' : `${esc(who.job)} · ${esc(who.styleLabel)}`}</div>${note ? `<div class="muted sm">${note}</div>` : ''}</div></div>
      ${btn(c.locked ? 'accent' : 'primary', label, c.locked ? 'unlock' : 'hire', { disabled: !c.locked && c.price > O.wallet, id: 'hire' })}${hired}${msg ? `<div class="sm" style="color:var(--cta)">${msg}</div>` : ''}`;
  } else {
    body = `<div>${t('Nobody here right now.')}</div>`;
  }
  return panel(body, { title: word(K, 'jobMarket', 'Job market'), trailing: t('next in %llds', c.secondsLeft), icon: '📇', fill: K.panel === 'chunky' ? '#fff' : null });
}

export function ordersCard() {
  const open = O.openOrders.length, left = O.ordersLeftToday;
  return `<div data-act="orders">${panel(`<div class="row g"><span style="font-size:24px">✅</span><div class="grow"><b>${t('Work orders')}</b><div class="sm muted">${open === 0 ? t('Add a to-do. Close it for a bonus.') : t('%lld open', open)}</div></div>
    <span class="sm muted">${left > 0 ? t('Bonus 🪙 %@ · %lld left today', coins(O.orderBonus), left) : t('Today\'s bonuses claimed')}</span><span>›</span></div>`, { title: K.panel === 'window' ? t('Work orders') : null, icon: '✅' })}</div>`;
}

export function hopCard() {
  const co = O.company, status = O.hopStatus;
  if (status === 'lastCompany') return '';
  const next = O.companies[co.index + 1];
  return panel(`<div class="sm muted">${t('Needs 🪙 %@ and %lld× %@+ at a desk. Wages ×%lld, %lld desks. Your wallet and desks start over; levels stay.', coins(co.hopCost), co.reqCount, ['N', 'R', 'SR', 'SSR'][co.reqRarity], next.multiplier, next.desks)}</div>
    ${btn('accent', status === 'locked' ? t('Unlock the full game to job hop') : t('Job hop'), status === 'locked' ? 'unlock' : 'hop', { h: 40, fs: 16, disabled: status !== 'ready' && status !== 'locked' })}`,
  { title: t('Job hop to %@', next.name), icon: '🚚' });
}

// ---- focus bar ----------------------------------------------------------------------------------------------

export const CHOICES = [15, 25, 45, 60];

function minutePicker(minutes) {
  const k = K.bar, mins = (m) => (k === 'incense' ? [t('One stick'), t('Two sticks'), t('Three sticks'), t('An hour\'s retreat')][CHOICES.indexOf(m)] : k === 'round' || k === 'circled' || k === 'neon' ? String(m) : t('%lld min', m));
  return `<div class="mp mp-${k}">${CHOICES.map((m) => `<button data-act="minutes" data-m="${m}" class="${m === minutes ? 'on' : ''}">${mins(m)}</button>`).join('')}${k === 'circled' ? `<span class="unit">${t('min')}</span>` : ''}</div>`;
}

export function focusBar(minutes) {
  const k = K.bar;
  let inner = '';
  if (O.focusing) {
    inner = `<div class="row g"><div class="grow"><div class="num timer" id="focusTimer">${clock(O.focusRemaining)}</div><div class="sm">${t('This session 🪙 %@', coins(O.sessionCoins))}</div></div>
      <div style="width:96px">${btn('secondary', O.paused ? t('Resume') : t('Pause'), 'pause', { h: 42, fs: 15 })}</div>
      <div style="width:110px">${btn(k === 'trading' ? 'accent' : 'dark', word(K, 'clockOut', 'Clock out'), 'clock-out', { h: 42, fs: 15 })}</div></div>`;
  } else {
    if (O.celebrating) inner += `<div class="celebrate">${t('Full shift! +%@ attendance bonus 🎉', pct(10))}</div>`;
    if (O.lastSession != null) inner += `<div class="sm c">${t('Session done: +🪙 %@', coins(O.lastSession))}</div>`;
    const label = O.tutorial === TUT.welcome ? t('Clock in · 1 min') : word(K, 'clockIn', 'Clock in');
    const picker = O.tutorial !== TUT.welcome ? minutePicker(minutes) : '';
    if (k === 'taskbar') {
      inner += `<div class="taskbar"><button class="start bevel-up" data-act="clock-in" id="clockIn"><b>▶</b> ${label}</button>${O.tutorial !== TUT.welcome ? CHOICES.map((m) => `<button class="tb-m ${m === minutes ? 'bevel-down' : 'bevel-up'}" data-act="minutes" data-m="${m}">${m}</button>`).join('') : ''}<span class="sp"></span><span class="tray bevel-down">${new Date().toTimeString().slice(0, 5)}</span></div>`;
    } else if (k === 'fingerprint') {
      inner += `${picker}<button class="finger" data-act="clock-in" id="clockIn"><span>☝︎</span><span>${label}</span></button>`;
    } else if (k === 'gamepad') {
      inner += `<div class="pad">${O.tutorial !== TUT.welcome ? `<div class="dpad"><button data-act="min-step" data-by="-1" aria-label="${t('Shorter shift')}"></button><button data-act="min-step" data-by="1" aria-label="${t('Longer shift')}"></button></div>` : '<span></span>'}
        <div class="ab">${O.tutorial !== TUT.welcome ? `<div class="bb"><button class="gbtn" data-act="min-step" data-by="1">B</button><span class="num xs">${minutes}MIN</span></div>` : ''}
        <div class="aa"><button class="gbtn big" data-act="clock-in" id="clockIn">A</button><span class="xs">${label}</span></div></div></div>`;
    } else {
      inner += picker + btn('primary', label, 'clock-in', { h: 58, fs: 22, id: 'clockIn' });
    }
  }
  return `<div class="fb fb-${k}">${inner}</div>`;
}
