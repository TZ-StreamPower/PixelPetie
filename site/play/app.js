// The web demo's app shell: wires the office (WebAssembly core) and the skin manager to the page, renders the
// home screen per region every tick, and opens the sheets the iOS app has (hire reveal, roster, payslip, work
// orders, job hop, skin shop, settings, unlocks). Everything is saved in localStorage.
import { Office, t, pick, coins, clock, pct, lang, TUT, F, ENT, RARITY_COLORS, PPO_COWORKERS } from './office.js';
import { SKINS, SkinManager, skinById } from './skins.js';
import * as UI from './ui.js';
import { DATA } from './data.js';

const { esc, spr } = UI;
const $ = (sel, root = document) => root.querySelector(sel);

lang.zh = (localStorage.getItem('lang') ?? 'zh') === 'zh';
if (new URLSearchParams(location.search).has('en')) lang.zh = false;
if (new URLSearchParams(location.search).has('zh')) lang.zh = true;
document.documentElement.lang = lang.zh ? 'zh-Hant' : 'en';

const office = await Office.create();
const skins = new SkinManager();
UI.bind(office, skins);
window.__skinTitle = (id) => skinById(id).title;
window.__knocks = 0;

const qs = new URLSearchParams(location.search);
if (qs.has('demo') && !localStorage.getItem('cubiclings-web-demo-loaded')) { office.loadDemo(); localStorage.setItem('cubiclings-web-demo-loaded', '1'); }
if (qs.get('skin')) skins.startTrial(qs.get('skin'));

let minutes = Number(localStorage.getItem('shift') ?? 25);
let sound = localStorage.getItem('sound') !== 'off';

// ---- skin variables ---------------------------------------------------------------------------------------

/** CSS variables and classes that make an element draw in a skin. */
export function skinAttrs(skin) {
  const p = skin.pal;
  const vars = {
    paper: p.paper, ink: p.ink, card: p.card, gold: p.gold, cta: p.cta, ctaText: p.ctaText, blue: p.blue, good: p.good, muted: p.muted,
    tickerText: p.tickerText, text: p.text ?? p.ink, panelText: p.panelText ?? p.text ?? p.ink, walletText: p.walletText ?? p.text ?? p.ink,
    bubble: p.bubble ?? '#fff', bubbleText: p.bubbleText ?? '#1D1626', glow: skin.glow ?? 'transparent', band: skin.band ?? p.cta,
    neon: skin.neon ?? p.gold, sticky: skin.sticky ?? '#FFF59D',
    fBorder: skin.flat?.[0] ?? p.ink, fFill: skin.flat?.[1] ?? p.card, fRadius: `${skin.flat?.[2] ?? 12}px`, fLine: `${skin.flat?.[3] ?? 2}px`,
  };
  const style = Object.entries(vars).map(([k, v]) => `--${k}:${v}`).join(';');
  const cls = `skin skin-${skin.id} font-${skin.font} num-${skin.num} bg-${skin.bg} ${skin.scanlines ? 'scan' : ''}`;
  return { style, cls };
}

function applySkin(el, skin) {
  const { style, cls } = skinAttrs(skin);
  el.setAttribute('style', style);
  el.className = cls;
  if (window.innerWidth < 600) document.body.style.background = skin.pal.paper.startsWith('#') ? skin.pal.paper : '#1F8FB8';
  document.querySelector('meta[name=theme-color]')?.setAttribute('content', skin.pal.paper.startsWith('#') ? skin.pal.paper : '#1F8FB8');
}

// ---- sounds -----------------------------------------------------------------------------------------------

let audio;
function beep(kind) {
  if (!sound) return;
  try {
    audio ??= new (window.AudioContext || window.webkitAudioContext)();
    const notes = { coins: [988, 1319], hire: [523, 659, 784, 1047], tap: [660], knock: [180], hop: [392, 523, 659] }[kind] ?? [660];
    notes.forEach((f, i) => {
      const o = audio.createOscillator(), g = audio.createGain(), at = audio.currentTime + i * 0.08;
      o.type = kind === 'knock' ? 'triangle' : 'square';
      o.frequency.value = f;
      g.gain.setValueAtTime(0.06, at); g.gain.exponentialRampToValueAtTime(0.001, at + (kind === 'knock' ? 0.18 : 0.12));
      o.connect(g).connect(audio.destination); o.start(at); o.stop(at + 0.2);
    });
  } catch { /* no audio */ }
}
office.onSound = beep;

// ---- toast ------------------------------------------------------------------------------------------------

let toastTimer;
function toast(text) {
  const el = $('#toast');
  el.textContent = text;
  el.classList.add('on');
  clearTimeout(toastTimer);
  toastTimer = setTimeout(() => el.classList.remove('on'), 2600);
}

// ---- home screen ------------------------------------------------------------------------------------------

const regions = {};
function put(id, html) {
  if (regions[id] === html) return;
  regions[id] = html;
  const el = document.getElementById(id);
  if (el) el.innerHTML = html;
}

function render() {
  const skin = skins.current;
  UI.setSkin(skin);
  const root = $('#app');
  const { style, cls } = skinAttrs(skin);
  if (root.dataset.skin !== skin.id) { applySkin(root, skin); root.dataset.skin = skin.id; } else if (root.getAttribute('style') !== style) root.setAttribute('style', style);
  root.classList.toggle('focusing', office.focusing);
  void cls;

  put('demo', demoStrip());
  put('trial', UI.trialBanner());
  put('header', UI.header());
  put('ticker', UI.ticker());
  const tip = office.currentTip;
  put('banner', office.tutorial !== TUT.done ? UI.tutorialBanner() : tip ? UI.coachBanner(tip) : '');
  put('desks', UI.deskArea());
  const tutorialHidesMarket = office.tutorial === TUT.welcome || office.tutorial === TUT.trial;
  put('market', tutorialHidesMarket ? '' : UI.candidateCard() + (office.tutorial === TUT.done ? UI.ordersCard() + UI.hopCard() : ''));
  put('bar', UI.focusBar(minutes));
  if (modal?.live) modal.refresh();
}

function demoStrip() {
  const sp = (n) => `<button data-act="speed" data-s="${n}" class="${office.speed === n ? 'on' : ''}">${n}×</button>`;
  return `<span class="tag">${pick('DEMO', '試玩版')}</span><span class="lbl">${pick('Time', '時間')}</span>${sp(1)}${sp(10)}${sp(60)}<button data-act="skip">+10′</button><button data-act="grant">+🪙1k</button><button data-act="demo-menu">⋯</button>`;
}

// ---- sheets -----------------------------------------------------------------------------------------------

let modal = null;
function openSheet(build, { live = false, cls = '' } = {}) {
  const wrap = $('#sheet');
  const skin = skins.current;
  UI.setSkin(skin);
  const { style, cls: skinCls } = skinAttrs(skin);
  wrap.className = `on ${cls}`;
  const card = $('#sheetCard');
  card.setAttribute('style', style);
  card.className = `${skinCls} sheet-card`;
  const draw = () => { UI.setSkin(skins.current); card.innerHTML = build(); };
  draw();
  card.scrollTop = 0;
  modal = { live, refresh: draw, build };
  document.body.classList.add('noscroll');
}
function closeSheet() {
  $('#sheet').className = '';
  $('#sheetCard').innerHTML = '';
  modal = null;
  document.body.classList.remove('noscroll');
  render();
}
const sheetHead = (title, act = 'close') => `<div class="sh"><b>${esc(title)}</b><button class="done" data-act="${act}">${t('Done')}</button></div>`;

// hire reveal
function hireReveal(c) {
  const sig = c.signature;
  const conf = Array.from({ length: 36 }, (_, i) => `<i style="--x:${(i * 37) % 100}%;--d:${(i % 7) * 0.12}s;--c:${['#FF4D3D', '#FFC928', '#3A7BFF', '#1A9B4B', '#FF8AD8'][i % 5]};--r:${(i * 53) % 360}deg"></i>`).join('');
  openSheet(() => `<div class="reveal" data-act="close"><div class="confetti">${conf}</div>
    <div class="wiz">${t('Onboarding wizard')}</div>
    <div class="rspr" style="--rc:${RARITY_COLORS[c.rarity]}">${spr(c, sig.frames[0], 160, { cls: 'sig' })}</div>
    <div class="row c g"><b class="big2">${esc(c.name)}</b><span class="rtag" style="background:${RARITY_COLORS[c.rarity]}">${c.rarityLabel}</span></div>
    <div class="muted">${esc(c.job)} · ${esc(c.styleLabel)}</div>
    <p>“${esc(c.hireLine || c.intro)}”</p><div class="sm muted">${esc(c.styleExplanation)}</div>
    <div class="sm">${t('Signature move: %@', t(sig.name))}</div><div class="sm muted tap">${t('Tap to skip')}</div></div>`, { cls: 'center' });
  animateSig(c);
  beep('hire');
}
let sigTimer;
function animateSig(c) {
  clearInterval(sigTimer);
  let i = 0;
  sigTimer = setInterval(() => {
    const img = $('#sheetCard img.sig');
    if (!img) { clearInterval(sigTimer); return; }
    i++;
    const frames = c.signature.frames;
    img.src = office.sprite(c, frames[i % frames.length]);
  }, 450);
}

// coworker sheet
function coworkerSheet(desk) {
  const c = office.coworkerAt(desk);
  if (!c) return;
  openSheet(() => `${sheetHead(c.name)}<div class="center-col">
    <div class="rspr" style="--rc:${RARITY_COLORS[c.rarity]}">${spr(c, c.signature.frames[0], 128, { cls: 'sig' })}</div>
    <div class="row c g"><b class="big2">${esc(c.name)}</b><span class="rtag" style="background:${RARITY_COLORS[c.rarity]}">${c.rarityLabel}</span></div>
    <div class="muted">${esc(c.job)} · ${t('Level %lld', office.level(c))}</div>
    <p>${esc(c.intro)}</p>
    <div class="pillrow"><span class="pill">${esc(c.styleLabel)}</span><span class="pill">${t('Signature move: %@', t(c.signature.name))}</span></div>
    <div class="sm muted">${esc(c.styleExplanation)}</div>
    <div class="sm">${t('%@/min focused · %@/min away', coins(office.rateOf(c, true)), coins(office.rateOf(c, false)))}</div>
    <div style="width:100%;margin-top:14px">${UI.btn('secondary', t('Send home (keeps their level)'), 'send-home', { h: 44, fs: 16, data: `data-desk="${desk}"` })}</div></div>`);
  animateSig(c);
}

// roster
function rosterSheet() {
  const all = office.coworkers;
  const met = all.filter((c) => office.level(c) > 0).length;
  openSheet(() => `${sheetHead(t('Roster'))}<div class="muted sm">${t('%lld of %lld met', met, PPO_COWORKERS)}</div><div class="roster">${all.map((c) => {
    const lvl = office.level(c), known = lvl > 0;
    const note = known ? t('Level %lld', lvl) : c.pack === 1 ? t('Comes with the Pantry Pals coworker pack.') : c.pack === 2 ? t('Comes with the Remote Crew coworker pack.')
      : c.rarity === 3 ? t('Only shows up once you run your own firm.') : !c.isFree && !office.has(ENT.full) ? t('Walks past the job market in the full game.') : t('Keep an eye on the job market.');
    return `<div class="rcard ${known ? '' : 'unknown'}">${spr(c, known ? F.happy : F.idle, 56, { grey: !known })}<div class="grow"><div class="row g"><b>${known ? esc(c.name) : '???'}</b><span class="rtag" style="background:${RARITY_COLORS[c.rarity]}">${c.rarityLabel}</span></div>
      <div class="xs muted">${known ? `${esc(c.job)} · ${esc(c.styleLabel)}` : ''}</div><div class="xs">${note}</div></div></div>`;
  }).join('')}</div>`);
}

// payslip
let slipStyle = 'classic';
function payslipSheet() {
  openSheet(() => {
    const p = office.payslip, crew = office.crew;
    const best = office.coworkers[p.bestMonth] ?? office.coworkers[p.bestToday] ?? crew[0] ?? office.coworkers[0];
    const roast = office.roast(best);
    const date = new Date(office.now * 1000).toLocaleDateString(pick('en-GB', 'zh-Hant'), { year: 'numeric', month: 'short', day: 'numeric', weekday: 'short' });
    const styles = ['classic', 'midnight', 'sakura'];
    const sup = office.has(ENT.supporter);
    return `${sheetHead(t('Today\'s payslip'))}
    <div class="slip slip-${slipStyle}"><div class="row"><b class="mono big2">${t('PAYSLIP')}</b><span class="mono sm">${esc(date)}</span></div><hr class="dash">
      <div class="row"><span>${t('Company')}</span><b>${esc(office.company.name)}</b></div>
      <div class="row"><span>${t('Focus')}</span><b>${t('%lld min', p.focusMin)}</b></div>
      <div class="row"><span>${t('Shifts')}</span><b>${p.sessions}</b></div>
      <div class="row"><span>${t('Work orders')}</span><b>${p.orders}</b></div><hr class="dash">
      <div class="row"><span>${t('Today\'s pay')}</span><b class="big2">🪙 ${coins(p.earned)}</b></div><hr class="dash">
      <div class="c xs">${t('Employee of the month')}</div><div class="c">${spr(best, F.celebrate, 96)}</div><div class="c"><b>${esc(best.name)}</b></div>
      <div class="roast">“${esc(roast)}”</div>
      <div class="crew">${crew.map((c) => spr(c, F.happy, 32)).join('')}</div>
      <div class="row xs"><span>${t('Cubiclings')}</span><span>${t('lifetime 🪙 %@', coins(p.lifetime))}</span></div></div>
    <div class="seg">${styles.map((s) => `<button data-act="slip-style" data-s="${s}" class="${s === slipStyle ? 'on' : ''}" ${s !== 'classic' && !sup ? 'disabled' : ''}>${t(s[0].toUpperCase() + s.slice(1))}${s !== 'classic' && !sup ? ' 🔒' : ''}</button>`).join('')}</div>
    ${navigator.share ? UI.btn('primary', t('Share or save'), 'share-slip', { h: 46, fs: 17 }) : ''}`;
  });
}

// work orders
function ordersSheet() {
  openSheet(() => {
    const open = office.openOrders, closed = office.closedToday();
    return `${sheetHead(t('Work orders'))}
    <div class="sm muted">${t('The first %lld orders you close each day pay 🪙 %@ each: %lld left today. The bonus grows with your team.', office.ordersPerDay, coins(office.orderBonus), office.ordersLeftToday)}</div>
    <form class="addrow" data-form="order"><input id="orderInput" maxlength="80" placeholder="${esc(t('New work order'))}" autocomplete="off"><button class="sb sb-${skins.current.button} r-primary" style="--h:44px;--fs:16px"><span>${t('Add')}</span></button></form>
    <div class="ph"><b>${t('Open')}</b></div>${open.length ? open.map((o) => `<div class="orow"><button class="check" data-act="close-order" data-id="${o.id}" aria-label="${esc(t('Closes the order'))}"></button><span class="grow">${esc(o.title)}</span><button class="del" data-act="del-order" data-id="${o.id}" aria-label="${esc(t('Delete'))}">✕</button></div>`).join('') : `<div class="muted sm">${t('Add a to-do. Close it for a bonus.')}</div>`}
    ${closed.length ? `<div class="ph"><b>${t('Closed today')}</b></div>${closed.map((o) => `<div class="orow done"><span class="check on">✓</span><s class="grow">${esc(o.title)}</s>${o.bonus > 0 ? `<span class="sm">+🪙 ${coins(o.bonus)}</span>` : ''}</div>`).join('')}` : ''}`;
  });
}

// job hop: moving day
function movingDay() {
  const m = office.moving;
  if (!m) return;
  const from = office.companies[m.from], to = office.companies[m.to];
  openSheet(() => `<div class="moving" data-act="close"><div class="sm muted">${t('Packing up at %@…', esc(from.name))}</div>
    <div class="truck">🚚</div><div class="walkers">${m.crew.map((c, i) => `<span style="--i:${i}">${spr(c, F.walk ?? F.happy, 48)}</span>`).join('')}</div>
    <h2>${t('Welcome to %@!', esc(to.name))}</h2><div>${t('Wages ×%lld · %lld desks', to.multiplier, to.desks)}</div>
    <div class="sm muted">${t('Moving day: the team packs up at %@ and moves to %@.', esc(from.name), esc(to.name))}</div><div class="sm muted tap">${t('Tap to skip')}</div></div>`, { cls: 'center' });
  beep('hop');
  office.moving = null;
}

// unlocks (simulated)
function unlockSheet() {
  const row = (bit, title, lines, done) => `<div class="ucard"><div class="row"><b>${title}</b>${office.has(bit) ? `<span class="good">${done}</span>` : ''}</div>
    <ul>${lines.map((l) => `<li>${l}</li>`).join('')}</ul>${office.has(bit) ? '' : UI.btn(bit === ENT.full ? 'primary' : 'secondary', `${t('Unlock')} · ${pick('free in demo', '試玩版免費')}`, 'grant-ent', { h: 42, fs: 16, data: `data-bit="${bit}"` })}</div>`;
  const pantry = office.coworkers.filter((c) => c.pack === 1).length, remote = office.coworkers.filter((c) => c.pack === 2).length;
  openSheet(() => `${sheetHead(t('Unlock the full game'))}<div class="sm muted">${t('One purchase, yours for good. No ads, no loot boxes.')}</div>
    ${row(ENT.full, t('Full game'), [t('All %lld office regulars walk past the job market', office.coworkers.filter((c) => !c.pack).length), t('Job hop through 4 more companies, up to your own'), t('Every office scene')], t('Unlocked. Thank you!'))}
    ${row(ENT.pack1, t('Coworker pack: Pantry Pals'), [t('%lld new coworkers from the pantry, each with work clothes and a signature move', pantry), t('Works with or without the full game')], t('Pantry Pals pack ✓'))}
    ${row(ENT.pack2, t('Coworker pack: Remote Crew'), [t('%lld coworkers who work from anywhere, each with work clothes and a signature move', remote), t('Works with or without the full game')], t('Remote Crew pack ✓'))}
    ${row(ENT.supporter, t('Supporter pack'), [t('A supporter badge on your crew'), t('A thank-you in Settings, plus two payslip styles when payslips arrive'), t('Optional. It just helps a tiny studio keep going.')], t('You\'re a supporter ♥'))}
    <p class="xs muted c">${pick('Purchases are simulated in this web demo.', '試玩版的購買都是模擬的，不會扣款。')}</p>`, { live: true });
}

// skin shop
let shopPick = null;
function shopSheet() {
  shopPick ??= skins.current.id;
  openSheet(() => {
    const cur = skins.current;
    return `${sheetHead(t('Skin shop'))}<div class="sm muted">${t('Try any skin free for 3 minutes. Buy it once and it\'s yours on every device.')}</div>
      ${skins.trial ? `<div class="trialnote">${t('Trying %@ · %@ left', t(cur.title), clock(skins.trialSecondsLeft() ?? 0))}</div>` : ''}
      <div class="shop">${SKINS.map((s) => {
        const owned = skins.owns(s.id), wearing = cur.id === s.id && !skins.trial, trying = skins.trial === s.id;
        let actions;
        if (wearing) actions = `<span class="state">${t('Wearing ✓')}</span>`;
        else if (owned) actions = `<button class="mini on" data-act="wear" data-id="${s.id}">${t('Wear')}</button>`;
        else actions = `${trying ? `<span class="state">${t('Trying…')}</span>` : `<button class="mini" data-act="try" data-id="${s.id}">${t('Try 3 min')}</button>`}<button class="mini on" data-act="buy" data-id="${s.id}">${t('Buy · %@', '$0.99')}</button>`;
        return `<div class="tile ${wearing || trying ? 'sel' : ''}"><div class="prev">${preview(s)}</div>
          <div class="meta"><div class="row g"><span class="no">${s.no}</span><b>${s.icon} ${esc(t(s.title))}</b></div><div class="xs muted">${esc(t(s.blurb))}</div><div class="acts">${actions}</div></div></div>`;
      }).join('')}</div>
      <div style="margin-top:12px">${UI.btn('secondary', t('Restore purchases'), 'restore', { h: 40, fs: 15 })}</div>
      <p class="xs muted c">${pick('Purchases are simulated in this web demo.', '試玩版的購買都是模擬的，不會扣款。')}</p>`;
  }, { live: false });
}
const previewCache = new Map();
function preview(skin) {
  const key = `${skin.id}:${office.company.index}:${office.crew.length}:${lang.zh}`;
  if (previewCache.has(key)) return previewCache.get(key);
  const was = skins.current;
  UI.setSkin(skin);
  const { style, cls } = skinAttrs(skin);
  const html = `<div class="${cls} mini-home" style="${style}"><div class="pad">${UI.header()}${UI.deskArea()}</div></div>`;
  UI.setSkin(was);
  previewCache.set(key, html);
  return html;
}

// settings
function settingsSheet() {
  openSheet(() => {
    const sw = (on, act) => `<button class="switch ${on ? 'on' : ''}" data-act="${act}"><i></i></button>`;
    const sec = (title, rows) => `<div class="sec"><div class="xs muted up">${title}</div><div class="rows">${rows.join('')}</div></div>`;
    const r = (label, right, act = '') => `<div class="srow" ${act ? `data-act="${act}"` : ''}><span>${label}</span>${right}</div>`;
    return `${sheetHead(t('Settings'))}
      ${sec(t('Language'), [r('中文（繁體）', lang.zh ? '✓' : '', 'lang-zh'), r('English', !lang.zh ? '✓' : '', 'lang-en')])}
      ${sec(t('Shifts'), [r(t('Default shift'), `<span class="seg sm">${UI.CHOICES.map((m) => `<button data-act="minutes" data-m="${m}" class="${m === minutes ? 'on' : ''}">${t('%lld min', m)}</button>`).join('')}</span>`),
        r(t('Sound effects'), sw(sound, 'toggle-sound'))])}
      ${sec(t('Home screen skins'), [r(`${skins.current.icon} ${esc(t(skins.current.title))}`, '›', 'shop')])}
      ${sec(t('Purchases'), [r(office.has(ENT.full) ? t('Full game ✓') : t('Unlock the full game'), '›', 'unlock'),
        r(office.has(ENT.pack1) ? t('Pantry Pals pack ✓') : t('Coworker pack: Pantry Pals'), '›', 'unlock'),
        r(office.has(ENT.pack2) ? t('Remote Crew pack ✓') : t('Coworker pack: Remote Crew'), '›', 'unlock'),
        r(office.has(ENT.supporter) ? t('Thank you for supporting Cubiclings ♥') : t('Supporter pack'), '›', 'unlock')])}
      ${sec(t('Show tips again'), [r(t('Show tips again'), '↺', 'reset-tips')])}
      ${demoSection()}`;
  }, { live: false });
}
function demoSection() {
  return `<div class="sec"><div class="xs muted up">${pick('Demo tools', '試玩工具')}</div><div class="rows">
    <div class="srow"><span>${pick('Time speed', '時間倍速')}</span><span class="seg sm">${[1, 10, 60].map((n) => `<button data-act="speed" data-s="${n}" class="${office.speed === n ? 'on' : ''}">${n}×</button>`).join('')}</span></div>
    <div class="srow" data-act="skip"><span>${pick('Skip 10 minutes', '快轉 10 分鐘')}</span>⏩</div>
    <div class="srow" data-act="grant"><span>${pick('Get 🪙 1,000', '領取 🪙 1,000')}</span>🪙</div>
    <div class="srow" data-act="grant-big"><span>${pick('Get 🪙 100,000', '領取 🪙 100,000')}</span>💰</div>
    <div class="srow" data-act="load-demo"><span>${pick('Load a filled-in office', '載入一間熱鬧的辦公室')}</span>🏢</div>
    <div class="srow" data-act="unlock-all"><span>${pick('Unlock everything', '全部解鎖')}</span>🔓</div>
    <div class="srow danger" data-act="reset"><span>${pick('Start over (erase demo save)', '重新開始（清除試玩存檔）')}</span>🗑</div></div></div>
    <p class="xs muted c">Cubiclings web demo · ${pick('the same game core as the iOS app, compiled to WebAssembly.', '與 iOS App 同一套遊戲核心，編譯成 WebAssembly 執行。')}</p>`;
}

// ---- actions ----------------------------------------------------------------------------------------------

function act(name, el) {
  const d = el.dataset;
  switch (name) {
    case 'close': clearInterval(sigTimer); closeSheet(); return;
    case 'speed': office.setSpeed(Number(d.s)); toast(pick(`Time runs ${d.s}× faster`, `時間 ${d.s} 倍速`)); break;
    case 'skip': office.skip(10); toast(pick('Skipped 10 minutes', '快轉了 10 分鐘')); break;
    case 'grant': office.grant(1000); beep('coins'); break;
    case 'grant-big': office.grant(100000); beep('coins'); break;
    case 'demo-menu': settingsSheet(); $('#sheetCard .sec:last-of-type')?.scrollIntoView(); return;
    case 'load-demo': office.loadDemo(); previewCache.clear(); closeSheet(); toast(pick('Loaded a filled-in office', '已載入熱鬧的辦公室')); return;
    case 'unlock-all': office.setEntitlements(ENT.full | ENT.supporter | ENT.pack1 | ENT.pack2); for (const s of SKINS) skins.owned.add(s.id); skins.buy('arcade'); toast(t('Unlocked. Thank you!')); break;
    case 'reset': if (confirmReset()) office.reset(); return;
    case 'roster': rosterSheet(); return;
    case 'payslip': payslipSheet(); return;
    case 'shop': shopSheet(); return;
    case 'settings': settingsSheet(); return;
    case 'unlock': unlockSheet(); return;
    case 'orders': ordersSheet(); return;
    case 'end-trial': skins.stopTrial(); break;
    case 'skip-trial': office.skipTrial(); break;
    case 'tut-done': office.setTutorial(TUT.done); office.changed(); break;
    case 'tip': office.dismissTip(d.tip); if (d.tip === 'workOrders') ordersSheet(); if (d.tip === 'payslip') payslipSheet(); return;
    case 'coworker': coworkerSheet(Number(d.desk)); return;
    case 'send-home': office.sendHome(Number(d.desk)); closeSheet(); return;
    case 'knock': window.__knocks++; beep('knock'); break;
    case 'hire': {
      const outcome = office.hire();
      if ((outcome === 'hired' || outcome === 'rehired') && office.lastHired) { hireReveal(office.lastHired); return; }
      if (outcome === 'leveledUp') { beep('coins'); toast(`${office.lastHired?.name ?? ''} ⬆︎`); }
      break;
    }
    case 'hop': if (office.hop()) { previewCache.clear(); movingDay(); return; } break;
    case 'minutes': minutes = Number(d.m); localStorage.setItem('shift', minutes); beep('tap'); break;
    case 'min-step': {
      const i = UI.CHOICES.indexOf(minutes), n = UI.CHOICES.length;
      minutes = UI.CHOICES[(Math.max(0, i) + Number(d.by) + n) % n]; localStorage.setItem('shift', minutes); beep('tap'); break;
    }
    case 'clock-in':
      if (office.tutorial === TUT.welcome) office.startTrialShift(); else office.startFocus(minutes);
      beep('tap'); break;
    case 'pause': office.togglePause(); break;
    case 'clock-out': office.endFocus(); beep('coins'); break;
    case 'close-order': {
      const bonus = office.closeOrder(d.id);
      toast(bonus > 0 ? t('Order closed! +🪙 %@', coins(bonus)) : t('Order closed. Today\'s bonuses are claimed; more tomorrow.'));
      modal?.refresh(); break;
    }
    case 'del-order': office.removeOrder(d.id); modal?.refresh(); break;
    case 'slip-style': slipStyle = d.s; modal?.refresh(); return;
    case 'share-slip': navigator.share?.({ title: t('Today\'s payslip'), text: `${t('Today\'s pay')} 🪙 ${coins(office.payslip.earned)} · Cubiclings`, url: location.href }).catch(() => {}); return;
    case 'grant-ent': office.setEntitlements(office.entitlements | Number(d.bit)); toast(t('Unlocked. Thank you!')); beep('hire'); modal?.refresh(); break;
    case 'try': skins.startTrial(d.id); closeSheet(); toast(t('Trying %@ · %@ left', t(skinById(d.id).title), '03:00')); return;
    case 'buy': skins.buy(d.id); skins.select(d.id); beep('coins'); toast(t('Thank you! Unlocked.')); closeSheet(); return;
    case 'wear': skins.select(d.id); closeSheet(); return;
    case 'restore': toast(t('Purchases restored.')); return;
    case 'lang-zh': case 'lang-en':
      lang.zh = name === 'lang-zh'; localStorage.setItem('lang', lang.zh ? 'zh' : 'en'); document.documentElement.lang = lang.zh ? 'zh-Hant' : 'en';
      previewCache.clear(); modal?.refresh(); break;
    case 'toggle-sound': sound = !sound; localStorage.setItem('sound', sound ? 'on' : 'off'); modal?.refresh(); break;
    case 'reset-tips': office.resetTips(); toast(t('Show tips again')); break;
    default: return;
  }
  if (modal && ['minutes', 'speed'].includes(name)) modal.refresh();
  render();
}

let resetArmed = 0;
function confirmReset() {
  // A second tap within 3 seconds confirms (no blocking browser dialogs).
  if (Date.now() - resetArmed < 3000) return true;
  resetArmed = Date.now();
  toast(pick('Tap again to erase the demo save', '再點一次即可清除試玩存檔'));
  return false;
}

document.addEventListener('click', (e) => {
  const el = e.target.closest('[data-act]');
  if (!el || el.disabled) return;
  if (el.closest('.prev')) return;
  e.preventDefault();
  act(el.dataset.act, el);
});
document.addEventListener('submit', (e) => {
  if (e.target.dataset.form !== 'order') return;
  e.preventDefault();
  const input = $('#orderInput');
  if (office.addOrder(input.value)) { input.value = ''; modal?.refresh(); setTimeout(() => $('#orderInput')?.focus(), 0); }
});
$('#sheet').addEventListener('click', (e) => { if (e.target.id === 'sheet') closeSheet(); });

// ---- loop -------------------------------------------------------------------------------------------------

let wasFocusing = office.focusing, seenStamp = office.lastHireStamp;
office.on(() => {
  // A shift that ended on its own (countdown hit zero) also ends the trial shift and meets the cat.
  if (wasFocusing && !office.focusing) beep('coins');
  wasFocusing = office.focusing;
  void seenStamp;
});
skins.on(() => { render(); });

setInterval(() => office.tick(), 1000);
setInterval(() => { const tm = $('#focusTimer'); if (tm && office.focusing) tm.textContent = clock(office.focusRemaining); }, 250);
office.on(render);
document.addEventListener('visibilitychange', () => { if (!document.hidden) office.tick(); });

$('#loading')?.remove();
render();
void DATA; void pct;
