// The 19 home-screen skins, as data. Mirrors ios/Cubiclings/Views/Skin/Skin.swift and SkinTheme.swift:
// a palette, fonts, and which way each part of the home screen draws (panel, button, wallet, desks, focus bar).
import { t } from './office.js';

const P = (o) => ({ ctaText: '#fff', text: null, panelText: null, walletText: null, bubble: null, bubbleText: null, ...o });

export const SKINS = [
  { id: 'arcade', no: 'A', icon: '🕹', title: 'Meme Arcade', blurb: 'Chunky outlines, a gold wallet and a notice board. On the house.', free: true,
    pal: P({ paper: '#FFF3D6', ink: '#1D1626', card: '#FFF8E6', gold: '#FFC928', cta: '#FF4D3D', blue: '#3A7BFF', good: '#1A9B4B', muted: '#8A7A66', tickerText: '#FFD23F' }),
    font: 'pixel', num: 'digits', bg: 'solid', panel: 'chunky', button: 'chunky', wallet: 'gold', desks: 'cards', bar: 'chunky', ticker: true, words: {} },
  { id: 'intranet', no: 'B', icon: '🖥', title: 'Intranet 98', blurb: 'Your office is an old desktop PC. Every hire is a dialog you can only say yes to.',
    pal: P({ paper: '#2A8A8A', ink: '#000000', card: '#C3C3C3', gold: '#FFFFFF', cta: '#C3C3C3', blue: '#0A1F8C', good: '#007A00', muted: '#555555', tickerText: '#FFFFFF', ctaText: '#000' }),
    font: 'pixel', num: 'digits', bg: 'dots', panel: 'window', button: 'bevel', wallet: 'spreadsheet', desks: 'icons', bar: 'taskbar',
    words: { clockIn: 'Start grinding', jobMarket: 'JobMarket.exe', desks: 'Desks.exe', wallet: 'Payroll.xls' } },
  { id: 'neon', no: 'C', icon: '🌃', title: 'Overtime Neon', blurb: 'Late-night arcade cabinet: neon, scanlines, and your wallet as a high score.',
    pal: P({ paper: '#120D22', ink: '#FF3FA4', card: '#0A0618', gold: '#FFE14D', cta: '#FF3FA4', blue: '#2EF2FF', good: '#7DFF6B', muted: '#8E84B8', tickerText: '#2EF2FF', text: '#E9E4FF' }),
    font: 'pixel', num: 'digits', bg: 'glow', glow: '#3B1F6E', panel: 'neon', neon: '#FFE14D', button: 'neon', wallet: 'scoreboard', desks: 'glow', bar: 'neon', scanlines: true,
    words: { clockIn: '▶ INSERT COIN · Clock in', wallet: 'CREDITS' } },
  { id: 'aquarium', no: '01', icon: '🐟', title: 'Slacker Aquarium', blurb: 'Your coworkers swim in a fish tank. The wallet is a chest of fish food.',
    pal: P({ paper: '#1F8FB8', ink: '#3B1E0B', card: 'rgba(255,255,255,.22)', gold: '#8A4B1F', cta: '#FF8A3D', blue: '#3A7BFF', good: '#A8FF8A', muted: '#D6F3FF', tickerText: '#FFE27A', text: '#fff', walletText: '#FFE6A8', bubble: '#fff', bubbleText: '#0E5A86' }),
    font: 'pixel', num: 'digits', bg: 'aquarium', panel: 'flat', flat: ['#fff', 'rgba(255,255,255,.22)', 20, 3], button: 'chunky', wallet: 'gold', desks: 'floating', bar: 'round',
    words: { clockIn: 'Blow a bubble · Clock in', jobMarket: 'New fish arrived', wallet: 'Fish food' } },
  { id: 'stocks', no: '02', icon: '📈', title: 'Hustle Stocks', blurb: 'Your pay is a stock quote. Clock in to buy, clock out to sell.',
    pal: P({ paper: '#FFFFFF', ink: '#1D1D1F', card: '#FFFFFF', gold: '#FFB020', cta: '#E8382F', blue: '#7B5CFF', good: '#1AA260', muted: '#8A8F98', tickerText: '#fff', bubble: '#FFF4F4', bubbleText: '#E8382F' }),
    font: 'sans', num: 'mono', bg: 'solid', panel: 'flat', flat: ['#F3B7B4', '#FFF4F4', 8, 1.5], button: 'flat', wallet: 'stock', desks: 'holdings', bar: 'trading',
    words: { clockIn: 'Buy (clock in)', jobMarket: 'New listing', wallet: 'Hustle index', clockOut: 'Sell (clock out)' } },
  { id: 'timeclock', no: '03', icon: '⏱', title: 'Time Clock', blurb: 'A punch clock with a green LCD. Press the fingerprint to start your shift.',
    pal: P({ paper: '#D9D3C3', ink: '#3A3528', card: '#FFFFFF', gold: '#FFB020', cta: '#1458B8', blue: '#3A7BFF', good: '#2F6B1F', muted: '#7B7462', tickerText: '#fff', text: '#2A2A2A' }),
    font: 'pixel', num: 'digits', bg: 'dots-dark', panel: 'paper', button: 'chunky', wallet: 'lcd', desks: 'lcd', bar: 'fingerprint',
    words: { clockIn: 'Press fingerprint to clock in', jobMarket: 'Visitor log' } },
  { id: 'receipt', no: '04', icon: '🧾', title: 'Till Receipt', blurb: 'The whole office prints out as one long till receipt.',
    pal: P({ paper: '#4A4D52', ink: '#1D1D1D', card: '#FFFFFF', gold: '#FFD23F', cta: '#FFD23F', blue: '#3A7BFF', good: '#1A9B4B', muted: '#9EA3AA', tickerText: '#FFD23F', ctaText: '#1D1D1D', text: '#fff', panelText: '#222' }),
    font: 'mono', num: 'mono', bg: 'solid', panel: 'paper', button: 'chunky', wallet: 'receipt', desks: 'lineItems', bar: 'keys',
    words: { clockIn: 'Check out · Clock in', jobMarket: 'Talent counter' } },
  { id: 'nightmarket', no: '05', icon: '🏮', title: 'Lucky Night Market', blurb: 'Lantern lights, a lucky jar, and a market stall for every coworker.',
    pal: P({ paper: '#2A1238', ink: '#6B1F15', card: '#3D1D50', gold: '#FFCF3D', cta: '#E8473D', blue: '#A45BFF', good: '#7DFF6B', muted: '#A98BBD', tickerText: '#FFE6A8', text: '#FFE6A8', panelText: '#6B1F15' }),
    font: 'pixel', num: 'digits', bg: 'lanterns', panel: 'flat', flat: ['#C8312B', '#FFF1D6', 10, 3], button: 'pill', wallet: 'jar', desks: 'stalls', bar: 'pills',
    words: { clockIn: 'Open the stall · Clock in', jobMarket: 'Today\'s fortune draw', wallet: 'Lucky jar' } },
  { id: 'vending', no: '06', icon: '🥤', title: 'Snack Vending', blurb: 'Coworkers sit on vending machine coils. Insert coin to clock in.',
    pal: P({ paper: '#D8342F', ink: '#8F1814', card: '#FFF8D6', gold: '#FFD23F', cta: '#FFD23F', blue: '#3A7BFF', good: '#7DFF6B', muted: '#F2B8B5', tickerText: '#FFD23F', ctaText: '#1D1D1D', text: '#fff', panelText: '#222' }),
    font: 'rounded', num: 'mono', bg: 'solid', panel: 'flat', flat: ['#8F1814', '#FFF8D6', 8, 3], button: 'chunky', wallet: 'vending', desks: 'shelf', bar: 'keys',
    words: { clockIn: 'Insert coin · Clock in', jobMarket: 'New arrival' } },
  { id: 'stickies', no: '07', icon: '📝', title: 'Sticky-Note Wall', blurb: 'A cork board of sticky notes and polaroids, all in handwriting.',
    pal: P({ paper: '#B9834B', ink: '#3E2A14', card: '#FFF176', gold: '#FFF176', cta: '#C5E1A5', blue: '#42A5F5', good: '#2E7D32', muted: '#7A5A36', tickerText: '#fff', ctaText: '#2B2B2B', text: '#fff', panelText: '#2B2B2B', bubble: '#fff', bubbleText: '#2B2B2B' }),
    font: 'pixel', num: 'digits', bg: 'cork', panel: 'sticky', sticky: '#FFF59D', button: 'sticky', wallet: 'sticky', desks: 'polaroids', bar: 'circled',
    words: { clockIn: 'Clock in!! ✍️', jobMarket: 'Help wanted' } },
  { id: 'handheld', no: '08', icon: '🎮', title: 'Handheld Green', blurb: 'A retro handheld: A to clock in, the D-pad to pick minutes.',
    pal: P({ paper: '#C9C6BF', ink: '#2B2B2B', card: '#9BBC0F', gold: '#9BBC0F', cta: '#9B2257', blue: '#2B2A8C', good: '#306230', muted: '#6F6E7A', tickerText: '#9BBC0F', text: '#2B2B2B', panelText: '#0F380F', bubble: '#9BBC0F', bubbleText: '#0F380F' }),
    font: 'pixel', num: 'digits', bg: 'solid', panel: 'flat', flat: ['#0F380F', '#9BBC0F', 2, 3], button: 'chunky', wallet: 'gameboy', desks: 'handheld', bar: 'gamepad',
    words: { jobMarket: 'A wild coworker appeared!' } },
  { id: 'sect', no: '09', icon: '☯', title: 'Office Cultivation', blurb: 'Coins are spirit stones, levels are realms, and clocking in is meditation.',
    pal: P({ paper: '#EDE6D6', ink: '#2B2620', card: '#F6F0E2', gold: '#C9A227', cta: '#2B2620', blue: '#4F8A65', good: '#2F5D3A', muted: '#8A8070', tickerText: '#F3EBD8', ctaText: '#F3EBD8', text: '#2B2620' }),
    font: 'serif', num: 'serif', bg: 'inkwash', panel: 'scroll', button: 'ink', wallet: 'scroll', desks: 'immortals', bar: 'incense',
    words: { clockIn: 'Meditate (clock in)', jobMarket: 'A wanderer seeks the sect', clockOut: 'Leave seclusion' } },
  { id: 'woodenfish', no: '10', icon: '🪵', title: 'Cyber Wooden Fish', blurb: 'A wooden fish that knocks itself. Every coin is merit.',
    pal: P({ paper: '#0E0B08', ink: '#3A3020', card: '#16120C', gold: '#F2C14E', cta: '#16120C', blue: '#A45BFF', good: '#F2C14E', muted: '#8A7A5A', tickerText: '#F2C14E', ctaText: '#F2C14E', text: '#E8DCC0', bubble: '#16120C', bubbleText: '#F2C14E' }),
    font: 'serif', num: 'serif', bg: 'glow', glow: '#2A1E0C', panel: 'flat', flat: ['#3A3020', '#16120C', 0, 1], button: 'pill', wallet: 'merit', desks: 'woodenFish', bar: 'pills',
    words: { clockIn: 'Knock the fish · Clock in', jobMarket: 'A destined visitor' } },
  { id: 'checkup', no: '11', icon: '🩺', title: 'Burnout Checkup', blurb: 'Your pay as a medical report. Burnout index: off the charts.',
    pal: P({ paper: '#EEF3FA', ink: '#1F2A3A', card: '#FFFFFF', gold: '#FFB020', cta: '#1E6FD9', blue: '#1E6FD9', good: '#22A06B', muted: '#8A94A6', tickerText: '#fff', text: '#1F2A3A' }),
    font: 'sans', num: 'rounded', bg: 'header', band: '#1E6FD9', panel: 'flat', flat: ['transparent', '#FFFFFF', 12, 0], button: 'flat', wallet: 'checkup', desks: 'ward', bar: 'trading',
    words: { clockIn: 'Prescription: clock in', jobMarket: 'Registration desk', clockOut: 'Discharge (clock out)' } },
  { id: 'cctv', no: '12', icon: '📹', title: 'Meow CCTV', blurb: 'Night-vision cameras. The AI marks who\'s working and who\'s reasonably slacking.',
    pal: P({ paper: '#050A05', ink: '#7DFF8A', card: '#0A140A', gold: '#FFD23F', cta: '#7DFF8A', blue: '#3BB24A', good: '#7DFF8A', muted: '#4F8A55', tickerText: '#050A05', ctaText: '#050A05', text: '#7DFF8A', bubble: '#0A140A', bubbleText: '#7DFF8A' }),
    font: 'pixel', num: 'digits', bg: 'solid', panel: 'flat', flat: ['rgba(125,255,138,.5)', '#0A140A', 0, 1.5], button: 'flat', wallet: 'cctv', desks: 'cctv', bar: 'trading', scanlines: true,
    words: { clockIn: '● Start supervising', jobMarket: 'Door camera: visitor' } },
  { id: 'exam', no: '13', icon: '✏️', title: 'Exam Answer Sheet', blurb: 'A red answer sheet: your balance is the candidate number, coworkers are questions.',
    pal: P({ paper: '#FBF6EC', ink: '#2B2B2B', card: '#FFFFFF', gold: '#FFD23F', cta: '#2B2B2B', blue: '#3A7BFF', good: '#2E7D32', muted: '#9A8F80', tickerText: '#fff', text: '#2B2B2B', bubble: '#fff', bubbleText: '#D32F2F' }),
    font: 'sans', num: 'mono', bg: 'solid', panel: 'flat', flat: ['#D32F2F', '#FFFFFF', 0, 2], button: 'flat', wallet: 'answerSheet', desks: 'multipleChoice', bar: 'trading',
    words: { clockIn: '✏ Start the exam (clock in)', jobMarket: 'Make-up exam: new candidate', clockOut: 'Hand in (clock out)' } },
  { id: 'newspaper', no: '14', icon: '📰', title: 'Extra! Extra!', blurb: 'Your balance makes the front page. Coworkers are in the society pages.',
    pal: P({ paper: '#EFE8D8', ink: '#1D1D1D', card: '#EFE8D8', gold: '#C8102E', cta: '#FFFFFF', blue: '#1D1D1D', good: '#1D1D1D', muted: '#6B6355', tickerText: '#EFE8D8', ctaText: '#1D1D1D', text: '#1D1D1D' }),
    font: 'serif', num: 'serif', bg: 'solid', panel: 'flat', flat: ['#1D1D1D', '#EFE8D8', 0, 2], button: 'ink', wallet: 'newspaper', desks: 'columns', bar: 'chunky',
    words: { clockIn: '📰 Today\'s edition (clock in)', jobMarket: 'Classifieds: help wanted' } },
  { id: 'weather', no: '15', icon: '☂', title: 'Burnout Forecast', blurb: 'A weather app where the temperature is burnout and Friday is always 15°.',
    pal: P({ paper: '#7FA6E3', ink: '#1F3F7A', card: 'rgba(255,255,255,.18)', gold: '#FFD23F', cta: '#FFFFFF', blue: '#2F6FD0', good: '#B9F6CA', muted: '#DCE8FA', tickerText: '#fff', ctaText: '#2F6FD0', text: '#fff', bubble: '#fff', bubbleText: '#2F6FD0' }),
    font: 'rounded', num: 'rounded', bg: 'sky', panel: 'flat', flat: ['rgba(255,255,255,.25)', 'rgba(255,255,255,.18)', 16, 1], button: 'flat', wallet: 'weather', desks: 'forecast', bar: 'trading',
    words: { clockIn: '☂ Take an umbrella (clock in)', jobMarket: '⚠ Weather alert: visitor' } },
  { id: 'badge', no: '16', icon: '🪪', title: 'Staff Badge', blurb: 'A staff badge on a lanyard. Swipe it to clock in.',
    pal: P({ paper: '#2B3440', ink: '#1B222B', card: '#36414E', gold: '#FFD23F', cta: '#2FB65A', blue: '#3A7BFF', good: '#2FB65A', muted: '#A9B4C2', tickerText: '#fff', text: '#fff' }),
    font: 'sans', num: 'mono', bg: 'solid', panel: 'flat', flat: ['transparent', '#36414E', 10, 0], button: 'flat', wallet: 'badge', desks: 'badgeRow', bar: 'trading',
    words: { clockIn: '“Beep” · Swipe to clock in', jobMarket: 'Visitor badge request' } },
];

export const skinById = (id) => SKINS.find((s) => s.id === id) ?? SKINS[0];
export const word = (skin, key, fallback) => t(skin.words[key] ?? fallback);

/** The skin you picked, the skin you own, and a 3-minute trial (SkinManager). */
export class SkinManager {
  static trialLength = 180;
  constructor() {
    this.selected = localStorage.getItem('skin') ?? 'arcade';
    this.owned = new Set(JSON.parse(localStorage.getItem('ownedSkins') ?? '[]'));
    this.trial = null; this.trialEnds = 0; this.trialEnded = null;
    this.listeners = new Set();
  }
  on(fn) { this.listeners.add(fn); }
  changed() { for (const fn of this.listeners) fn(); }
  owns(id) { return skinById(id).free || this.owned.has(id); }
  get current() {
    if (this.trial && this.trialEnds > Date.now()) return skinById(this.trial);
    return skinById(this.owns(this.selected) ? this.selected : 'arcade');
  }
  trialSecondsLeft() { return this.trial ? Math.max(0, Math.ceil((this.trialEnds - Date.now()) / 1000)) : null; }
  select(id) { if (!this.owns(id)) return; this.selected = id; localStorage.setItem('skin', id); this.stopTrial(); this.changed(); }
  startTrial(id) {
    if (this.owns(id)) { this.select(id); return; }
    this.trial = id; this.trialEnded = null; this.trialEnds = Date.now() + SkinManager.trialLength * 1000;
    clearTimeout(this.timer);
    this.timer = setTimeout(() => this.ranOut(), SkinManager.trialLength * 1000);
    this.changed();
  }
  stopTrial() { clearTimeout(this.timer); this.trial = null; this.trialEnds = 0; this.changed(); }
  ranOut() {
    const id = this.trial;
    this.stopTrial();
    this.trialEnded = id;
    setTimeout(() => { if (this.trialEnded === id) { this.trialEnded = null; this.changed(); } }, 5000);
    this.changed();
  }
  buy(id) {
    this.owned.add(id);
    localStorage.setItem('ownedSkins', JSON.stringify([...this.owned]));
    if (this.trial === id) this.select(id); else this.changed();
  }
}
