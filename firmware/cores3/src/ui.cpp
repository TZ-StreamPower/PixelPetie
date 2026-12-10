#include "ui.h"

#include <cstring>

#include "m5_canvas_adapter.h"

using namespace pixelpetie;

namespace ui {

namespace {

// ---- layout (320 x 240 landscape) -------------------------------------------
constexpr int kScale = 4;                         // scene + pet share one grid
constexpr int kSceneH = scenes::kHeight * kScale;  // 180
constexpr int kTabH = 36;
constexpr int kHeaderH = 24;
constexpr int kPageCount = static_cast<int>(Page::Count);

// ---- theme --------------------------------------------------------------------
constexpr uint16_t c565(uint8_t r, uint8_t g, uint8_t b) { return toRgb565(Rgb{r, g, b}); }
constexpr uint16_t kBg = c565(250, 246, 238);
constexpr uint16_t kCard = c565(255, 255, 255);
constexpr uint16_t kCardSel = c565(232, 244, 220);
constexpr uint16_t kInk = c565(59, 42, 42);
constexpr uint16_t kSub = c565(140, 128, 128);
constexpr uint16_t kAccent = c565(124, 179, 66);
constexpr uint16_t kAccentDark = c565(78, 138, 58);
constexpr uint16_t kPink = c565(242, 140, 160);
constexpr uint16_t kCoin = c565(217, 166, 46);
constexpr uint16_t kBarBg = c565(230, 224, 214);
constexpr uint16_t kLine = c565(226, 218, 204);
constexpr uint16_t kTransparent = 0xF81F;  // colour key for the front scene layer

const char* const kTabLabels[kPageCount] = {"家", "喂食", "专注", "装扮", "成就"};
const char* const kDressCats[] = {"形象", "皮肤", "头部", "脸部", "颈部", "背部", "家居"};
constexpr int kDressCatCount = 7;
constexpr int kCatSpecies = 0, kCatSkin = 1, kCatSlot0 = 2, kCatDecor = 6;
constexpr int kPickerCols = 3, kPickerRows = 3, kPickerPer = kPickerCols * kPickerRows;
constexpr int kEmoteCols = 9;

bool inRect(int x, int y, int rx, int ry, int rw, int rh) {
  return x >= rx && x < rx + rw && y >= ry && y < ry + rh;
}

String coinsText(const PetState& s) { return s.sandbox ? String("无限") : String(s.coins); }

// Items listed in the dress grid for a category.
int dressItems(const PetState& s, int cat, int decorKind, int* out, int max) {
  int n = 0;
  if (cat == kCatSpecies) {
    for (int i = 0; i < sprites::kSpeciesCount && n < max; ++i) out[n++] = i;
  } else if (cat == kCatSkin) {
    const sprites::Species& sp = sprites::kSpecies[static_cast<int>(speciesOf(s.outfit.skin))];
    for (int i = 0; i < sp.skinCount && n < max; ++i) out[n++] = static_cast<int>(sp.firstSkin) + i;
  } else if (cat < kCatDecor) {
    const auto slot = static_cast<sprites::Slot>(cat - kCatSlot0);
    for (int i = 1; i < static_cast<int>(sprites::OverlayId::Count) && n < max; ++i)
      if (sprites::kOverlays[i].slot == slot) out[n++] = i;
  } else {
    out[n++] = -1;  // "empty slot"
    for (int i = 0; i < static_cast<int>(scenes::DecorId::Count) && n < max; ++i)
      if (static_cast<int>(scenes::kDecor[i].kind) == decorKind) out[n++] = i;
  }
  (void)s;
  return n;
}

}  // namespace

// =============================================================================
bool Ui::begin(int width, int height) {
  w_ = width;
  h_ = height;
  for (M5Canvas* layer : {&bg_, &fg_}) {
    layer->setColorDepth(16);
    layer->setPsram(true);
  }
  cacheOk_ = bg_.createSprite(w_, kSceneH) != nullptr && fg_.createSprite(w_, kSceneH) != nullptr;
  if (!cacheOk_) Serial.println("[ui] scene cache allocation failed, drawing directly");
  thumbs_.setColorDepth(16);
  thumbs_.setPsram(true);
  thumbsOk_ = thumbs_.createSprite(w_, h_ - kTabH - kHeaderH) != nullptr;
  if (!thumbsOk_) Serial.println("[ui] thumbnail cache allocation failed");
  return cacheOk_;
}

void Ui::toast(const String& text, uint32_t ms) {
  toast_ = text;
  toastUntil_ = millis() + ms;
}

void Ui::cycleLightingOverride() {
  lightingOverride_ = lightingOverride_ + 1 >= static_cast<int>(scenes::LightingId::Count) ? -1 : lightingOverride_ + 1;
  toast(lightingOverride_ < 0 ? String("光照：跟随时间")
                              : String("光照：") + scenes::kLightings[lightingOverride_].nameZh);
}

// =============================================================================
// Rendering
void Ui::render(const Context& ctx) {
  c_.fillScreen(kBg);
  c_.setFont(&fonts::efontCN_12);
  switch (page_) {
    case Page::Home: drawHome(ctx); break;
    case Page::Feed: drawFeed(ctx); break;
    case Page::Focus: drawFocus(ctx); break;
    case Page::Dress: drawDress(ctx); break;
    case Page::Achievements: drawAchievements(ctx); break;
    default: break;
  }
  drawTabBar();
  drawToast();
  c_.pushSprite(0, 0);
}

void Ui::drawTabBar() {
  const int y = h_ - kTabH;
  const int tw = w_ / kPageCount;
  c_.fillRect(0, y, w_, kTabH, kCard);
  c_.drawFastHLine(0, y, w_, kLine);
  M5CanvasAdapter a(c_);
  for (int i = 0; i < kPageCount; ++i) {
    const int x = i * tw;
    const bool active = static_cast<int>(page_) == i;
    if (active) c_.fillRoundRect(x + 3, y + 3, tw - 6, kTabH - 6, 10, kCardSel);
    // icons come straight from the game assets
    const int ix = x + 6, iy = y + (kTabH - 16) / 2;
    switch (static_cast<Page>(i)) {
      case Page::Home: {
        Outfit o;
        drawPet(a, sprites::FrameId::IdleOpen, o, ix, iy, 1, kNoTint, 3);
        break;
      }
      case Page::Feed: drawFoodIcon(a, items::FoodId::RiceBall, ix, iy, 2); break;
      case Page::Focus: drawBadge(a, items::BadgeId::DeepFocus, ix + 2, iy + 2, 1); break;
      case Page::Dress: drawAccessoryIcon(a, sprites::OverlayId::StrawHat, ix, iy + 2, 1); break;
      case Page::Achievements: drawBadge(a, items::BadgeId::FoodCritic, ix + 2, iy + 2, 1); break;
      default: break;
    }
    c_.setTextDatum(middle_left);
    c_.setTextColor(active ? kAccentDark : kSub);
    c_.drawString(kTabLabels[i], x + 26, y + kTabH / 2);
  }
}

void Ui::drawHeader(const Context& ctx, const char* title, int pages) {
  c_.setTextDatum(middle_left);
  c_.setTextColor(kInk);
  c_.drawString(title, 8, kHeaderH / 2 + 1);
  // coins pill
  const String coins = coinsText(ctx.engine.state());
  const int cw = c_.textWidth(coins.c_str()) + 26;
  c_.fillRoundRect(w_ - cw - 4, 3, cw, 18, 9, kCard);
  M5CanvasAdapter a(c_);
  drawBadge(a, items::BadgeId::PiggyBank, w_ - cw + 1, 6, 1);
  c_.setTextDatum(middle_right);
  c_.setTextColor(kCoin);
  c_.drawString(coins, w_ - 10, kHeaderH / 2 + 1);
  arrowX_ = -1;
  if (pages > 1) {
    const int ax = w_ - cw - 76;
    arrowX_ = ax;
    drawButton(ax, 3, 22, 18, "<", false, pageIndex_ > 0);
    c_.setTextDatum(middle_center);
    c_.setTextColor(kSub);
    c_.drawString(String(pageIndex_ + 1) + "/" + pages, ax + 36, kHeaderH / 2 + 1);
    drawButton(ax + 50, 3, 22, 18, ">", false, pageIndex_ < pages - 1);
  }
}

bool Ui::headerArrowHit(int x, int y, int pages) {
  if (pages <= 1 || arrowX_ < 0 || y > kHeaderH + 2) return false;
  if (inRect(x, y, arrowX_ - 4, 0, 30, kHeaderH + 2)) {
    if (pageIndex_ > 0) pageIndex_--;
    return true;
  }
  if (inRect(x, y, arrowX_ + 46, 0, 30, kHeaderH + 2)) {
    if (pageIndex_ < pages - 1) pageIndex_++;
    return true;
  }
  return false;
}

void Ui::drawBar(int x, int y, int w, int h, float frac, uint16_t fill) {
  c_.fillRoundRect(x, y, w, h, h / 2, kBarBg);
  frac = frac < 0 ? 0 : (frac > 1 ? 1 : frac);
  const int fw = static_cast<int>(w * frac);
  if (fw >= h) c_.fillRoundRect(x, y, fw, h, h / 2, fill);
}

void Ui::drawButton(int x, int y, int w, int h, const char* label, bool primary, bool enabled) {
  const uint16_t bg = !enabled ? kBarBg : (primary ? kAccent : kCard);
  c_.fillRoundRect(x, y, w, h, h / 2 < 10 ? h / 2 : 10, bg);
  if (!primary) c_.drawRoundRect(x, y, w, h, h / 2 < 10 ? h / 2 : 10, kLine);
  c_.setTextDatum(middle_center);
  c_.setTextColor(primary && enabled ? kCard : (enabled ? kInk : kSub));
  c_.drawString(label, x + w / 2, y + h / 2 + 1);
}

void Ui::drawToast() {
  if (millis() >= toastUntil_ || toast_.length() == 0) return;
  const int tw = c_.textWidth(toast_.c_str()) + 24;
  const int y = h_ - kTabH - 34;
  c_.fillRoundRect((w_ - tw) / 2, y, tw, 24, 12, kInk);
  c_.setTextDatum(middle_center);
  c_.setTextColor(kCard);
  c_.drawString(toast_, w_ / 2, y + 13);
}

// Pet portrait used on the feed / focus / dress pages.
void Ui::drawPetCard(const Context& ctx, int x, int y, int w, int h) {
  const PetState& s = ctx.engine.state();
  c_.fillRoundRect(x, y, w, h, 12, kCard);
  M5CanvasAdapter a(c_);
  const int scale = 5;
  const int px = x + (w - sprites::kWidth * scale) / 2, py = y + 6;
  drawPet(a, ctx.engine.frame(ctx.now), s.outfit, px, py, scale);
  const int food = ctx.engine.eatingFood(ctx.now);
  if (food >= 0) drawFoodIcon(a, static_cast<items::FoodId>(food), px + 10 * scale, py + 9 * scale, 3);
  int ty = py + sprites::kHeight * scale + 4;
  c_.setTextDatum(top_left);
  c_.setTextColor(kSub);
  c_.drawString("饱腹", x + 8, ty);
  drawBar(x + 36, ty + 4, w - 44, 6, s.satiety / 100.0f, kPink);
  ty += 16;
  c_.drawString("心情", x + 8, ty);
  drawBar(x + 36, ty + 4, w - 44, 6, s.mood / 100.0f, kCoin);
  ty += 16;
  c_.drawString(String(s.weightGrams / 1000.0f, 1) + "kg · Lv." + s.level, x + 8, ty);
}

void Ui::rebuildSceneCache(const Context& ctx) {
  M5CanvasAdapter bg(bg_);
  drawSceneLayer(bg, ctx.view, scenes::Layer::Back, 0, 0, kScale);
  fg_.fillScreen(kTransparent);
  M5CanvasAdapter fg(fg_);
  drawSceneLayer(fg, ctx.view, scenes::Layer::Front, 0, 0, kScale);
  cached_ = ctx.view;
  std::memcpy(cachedDecor_, ctx.engine.state().decor, sizeof(cachedDecor_));
  cacheValid_ = true;
}

// ---- Home ---------------------------------------------------------------------
void Ui::drawHome(const Context& ctx) {
  if (homeMode_ == HomeMode::ScenePicker) {
    drawScenePicker(ctx);
    return;
  }
  if (homeMode_ == HomeMode::Emotes) {
    drawEmotes(ctx);
    return;
  }
  const PetState& s = ctx.engine.state();
  SceneView v = ctx.view;
  v.decor = s.decor;
  M5CanvasAdapter a(c_);
  if (cacheOk_) {
    if (!cacheValid_ || v.scene != cached_.scene || v.lighting != cached_.lighting || v.weather != cached_.weather ||
        std::memcmp(cachedDecor_, s.decor, sizeof(cachedDecor_)) != 0) {
      Context c2 = ctx;
      c2.view = v;
      rebuildSceneCache(c2);
    }
    bg_.pushSprite(0, 0);
  } else {
    drawSceneLayer(a, v, scenes::Layer::Back, 0, 0, kScale);
  }
  drawSceneEffects(a, v, ctx.now.ms, 0, 0, kScale);
  drawPetInScene(a, v, ctx.engine.frame(ctx.now), s.outfit, 0, 0, kScale);
  const int food = ctx.engine.eatingFood(ctx.now);
  if (food >= 0) {
    const Rect r = petRectInScene(v, 0, 0, kScale);
    drawFoodIcon(a, static_cast<items::FoodId>(food), r.x + r.w - 20, r.y + 36, 3);
  }
  {
    const Rect r = petRectInScene(v, 0, 0, kScale);
    drawBubble(a, ctx.engine.bubble(ctx.now), r.x + r.w - 22, r.y - 14, 3);  // thought bubble
  }
  if (cacheOk_) fg_.pushSprite(0, 0, kTransparent);
  else drawSceneLayer(a, v, scenes::Layer::Front, 0, 0, kScale);

  // HUD: name / level / XP
  c_.fillRoundRect(4, 4, 136, 30, 8, kCard);
  c_.setTextDatum(top_left);
  c_.setTextColor(kInk);
  c_.drawString(String(s.name) + "  Lv." + s.level, 10, 6);
  drawBar(10, 24, 124, 5, float(s.xp) / float(xpToNextLevel(s.level)), kAccent);

  // scene / lighting / emote buttons + coins
  drawButton(w_ - 64, 4, 60, 20, "换场景", false);
  drawButton(w_ - 64, 28, 60, 20,
             lightingOverride_ < 0 ? "自动光" : scenes::kLightings[lightingOverride_].nameZh, false);
  drawButton(w_ - 64, 52, 60, 20, "表情", false);
  const String coins = coinsText(s);
  const int cw = c_.textWidth(coins.c_str()) + 26;
  c_.fillRoundRect(w_ - 70 - cw, 4, cw, 20, 10, kCard);
  drawBadge(a, items::BadgeId::PiggyBank, w_ - 70 - cw + 5, 8, 1);
  c_.setTextDatum(middle_right);
  c_.setTextColor(kCoin);
  c_.drawString(coins, w_ - 76, 15);

  // status strip under the scene
  const int y = kSceneH;
  const int stripH = h_ - kTabH - kSceneH;
  c_.fillRect(0, y, w_, stripH, kBg);
  c_.setTextDatum(middle_left);
  c_.setTextColor(kSub);
  const int my = y + stripH / 2;
  c_.drawString("饱腹", 6, my);
  drawBar(34, my - 3, 60, 6, s.satiety / 100.0f, kPink);
  c_.drawString("心情", 102, my);
  drawBar(130, my - 3, 60, 6, s.mood / 100.0f, kCoin);
  c_.setTextDatum(middle_right);
  if (ctx.engine.focusPhase() != FocusPhase::Idle) {
    const uint32_t left = ctx.engine.focusRemaining(ctx.now);
    char buf[32];
    snprintf(buf, sizeof(buf), "%s %02u:%02u", ctx.engine.focusPhase() == FocusPhase::Focus ? "专注" : "休息",
             unsigned(left / 60), unsigned(left % 60));
    c_.setTextColor(kAccentDark);
    c_.drawString(buf, w_ - 6, my);
  } else {
    c_.drawString(String(ageDays(s, ctx.now.sec)) + "天 " + String(s.weightGrams / 1000.0f, 1) + "kg", w_ - 6, my);
  }
}

void Ui::touchHome(Context& ctx, const m5::touch_detail_t& t) {
  if (homeMode_ == HomeMode::ScenePicker) {
    touchScenePicker(ctx, t);
    return;
  }
  if (homeMode_ == HomeMode::Emotes) {
    touchEmotes(ctx, t);
    return;
  }
  if (t.wasClicked()) {
    if (inRect(t.x, t.y, w_ - 64, 4, 60, 20)) {
      homeMode_ = HomeMode::ScenePicker;
      pickerPage_ = ctx.engine.state().homeScene / kPickerPer;
      thumbsPage_ = -1;
      return;
    }
    if (inRect(t.x, t.y, w_ - 64, 28, 60, 20)) {
      cycleLightingOverride();
      return;
    }
    if (inRect(t.x, t.y, w_ - 64, 52, 60, 20)) {
      homeMode_ = HomeMode::Emotes;
      pageIndex_ = 0;
      return;
    }
  }
  // Long-press the coin pill: toggle the unlimited-coins test mode.
  if (t.wasHold() && inRect(t.x, t.y, w_ - 150, 0, 86, 28)) {
    ctx.engine.setSandbox(!ctx.engine.sandbox());
    toast(ctx.engine.sandbox() ? "测试模式：无限金币，全部解锁" : "测试模式已关闭");
    return;
  }
  SceneView v = ctx.view;
  const Rect r = petRectInScene(v, 0, 0, kScale);
  const bool onPet = inRect(t.x, t.y, r.x, r.y, r.w, r.h);
  if (!onPet) return;
  if (t.wasPressed()) {
    pressStartMs_ = millis();
    longPress_ = false;
    const InputSide side = t.x < r.x + r.w / 2 ? InputSide::Left : InputSide::Right;
    ctx.engine.onInput({InputKind::Touch, side}, ctx.now);
    if (millis() - lastTapMs_ < 350) {
      ctx.engine.onGesture({Gesture::DoubleClick}, ctx.now);  // double tap = high five
      lastTapMs_ = 0;
    } else {
      lastTapMs_ = millis();
    }
  } else if (t.isPressed() && millis() - pressStartMs_ > 450) {
    // Holding a finger on Petie: patting, a hug after 3 s.
    const uint32_t held = millis() - pressStartMs_;
    if (!longPress_) {
      longPress_ = true;
      ctx.engine.onGesture({Gesture::LongPressStart}, ctx.now);
    } else {
      ctx.engine.onGesture({Gesture::LongPressHold, 0, static_cast<uint16_t>(held / 100)}, ctx.now);
    }
  } else if (t.wasReleased() && longPress_) {
    longPress_ = false;
    ctx.engine.onGesture({Gesture::LongPressEnd}, ctx.now);
  }
}

// ---- Scene picker (home overlay) --------------------------------------------------
namespace {
constexpr int kSceneCount = static_cast<int>(scenes::SceneId::Count);
int pickerPages() { return (kSceneCount + kPickerPer - 1) / kPickerPer; }
// Cell geometry inside the area below the header.
void pickerCell(int w, int k, int& x, int& y, int& cw, int& ch) {
  cw = (w - 8 - (kPickerCols - 1) * 4) / kPickerCols;
  ch = 57;
  x = 4 + (k % kPickerCols) * (cw + 4);
  y = kHeaderH + 2 + (k / kPickerCols) * (ch + 1);
}
}  // namespace

void Ui::rebuildThumbs(const Context& ctx) {
  thumbs_.fillScreen(kBg);
  M5CanvasAdapter a(thumbs_);
  for (int k = 0; k < kPickerPer; ++k) {
    const int i = pickerPage_ * kPickerPer + k;
    if (i >= kSceneCount) break;
    int x, y, cw, ch;
    pickerCell(w_, k, x, y, cw, ch);
    y -= kHeaderH;
    SceneView v = ctx.view;
    v.scene = static_cast<scenes::SceneId>(i);
    v.weather = Weather::Clear;
    v.decor = ctx.engine.state().decor;
    const int tx = x + (cw - scenes::kWidth) / 2;
    drawSceneLayer(a, v, scenes::Layer::Back, tx, y + 1, 1);
    drawSceneLayer(a, v, scenes::Layer::Front, tx, y + 1, 1);
  }
  thumbsPage_ = pickerPage_;
}

void Ui::drawScenePicker(const Context& ctx) {
  const int pages = pickerPages();
  pageIndex_ = pickerPage_;
  drawHeader(ctx, "选择场景", pages);
  drawButton(w_ - 64 - 112, 3, 40, 18, "返回", true);
  if (thumbsOk_ && thumbsPage_ != pickerPage_) rebuildThumbs(ctx);
  if (thumbsOk_) thumbs_.pushSprite(0, kHeaderH);
  const uint8_t cur = ctx.engine.state().homeScene;
  M5CanvasAdapter a(c_);
  for (int k = 0; k < kPickerPer; ++k) {
    const int i = pickerPage_ * kPickerPer + k;
    if (i >= kSceneCount) break;
    int x, y, cw, ch;
    pickerCell(w_, k, x, y, cw, ch);
    const scenes::Scene& sc = scenes::kScenes[i];
    if (!thumbsOk_) {
      SceneView v = ctx.view;
      v.scene = static_cast<scenes::SceneId>(i);
      v.decor = ctx.engine.state().decor;
      drawSceneLayer(a, v, scenes::Layer::Back, x + (cw - scenes::kWidth) / 2, y + 1, 1);
    }
    const bool visited = testBit(ctx.engine.state().scenesVisited, i);
    c_.drawRoundRect(x, y, cw, ch, 6, i == cur ? kAccent : kLine);
    if (i == cur) c_.drawRoundRect(x + 1, y + 1, cw - 2, ch - 2, 5, kAccent);
    c_.setTextDatum(bottom_center);
    c_.setTextColor(i == cur ? kAccentDark : kInk);
    c_.drawString(String(sc.nameZh) + (visited ? "" : " ·新"), x + cw / 2, y + ch);
  }
}

void Ui::touchScenePicker(Context& ctx, const m5::touch_detail_t& t) {
  if (!t.wasClicked()) return;
  const int pages = pickerPages();
  pageIndex_ = pickerPage_;
  if (headerArrowHit(t.x, t.y, pages)) {
    pickerPage_ = pageIndex_;
    return;
  }
  if (inRect(t.x, t.y, w_ - 64 - 116, 0, 48, kHeaderH + 2)) {
    homeMode_ = HomeMode::Scene;
    pageIndex_ = 0;
    return;
  }
  for (int k = 0; k < kPickerPer; ++k) {
    const int i = pickerPage_ * kPickerPer + k;
    if (i >= kSceneCount) break;
    int x, y, cw, ch;
    pickerCell(w_, k, x, y, cw, ch);
    if (!inRect(t.x, t.y, x, y, cw, ch)) continue;
    ctx.engine.setHomeScene(static_cast<uint8_t>(i));
    toast(String("来到 ") + scenes::kScenes[i].nameZh);
    homeMode_ = HomeMode::Scene;
    pageIndex_ = 0;
    return;
  }
}

// ---- Emote panel (home overlay) ---------------------------------------------------
namespace {
void emoteCell(int w, int k, int& x, int& y, int& cell) {
  const int gx = 108, cols = 6;
  cell = (w - gx - 4) / cols;
  x = gx + (k % cols) * cell;
  y = kHeaderH + 2 + (k / cols) * cell;
}
}  // namespace

static constexpr int kEmotesPerPage = 30;  // 6 x 5
static int emotePages() { return (sprites::kFrameCount + kEmotesPerPage - 1) / kEmotesPerPage; }

void Ui::drawEmotes(const Context& ctx) {
  if (pageIndex_ >= emotePages()) pageIndex_ = 0;
  drawHeader(ctx, "表情", emotePages());
  drawButton(w_ - 64 - 112, 3, 40, 18, "返回", true);
  const PetEngine& e = ctx.engine;
  drawPetCard(ctx, 4, kHeaderH + 2, 100, h_ - kTabH - kHeaderH - 6);
  M5CanvasAdapter a(c_);
  Outfit bare;
  bare.skin = e.state().outfit.skin;
  for (int k = pageIndex_ * kEmotesPerPage; k < sprites::kFrameCount && k < (pageIndex_ + 1) * kEmotesPerPage; ++k) {
    int x, y, cell;
    emoteCell(w_, k - pageIndex_ * kEmotesPerPage, x, y, cell);
    const bool seen = testBit(e.state().expressionsSeen, k);
    c_.fillRoundRect(x + 1, y + 1, cell - 2, cell - 2, 6, k == emoteSelected_ ? kCardSel : kCard);
    drawPet(a, static_cast<sprites::FrameId>(k), bare, x + (cell - 32) / 2, y + (cell - 32) / 2 + 2, 2, kNoTint, 3);
    if (!seen) c_.fillCircle(x + cell - 6, y + 6, 2, kPink);  // not seen yet
  }
  if (emoteSelected_ >= 0) {
    c_.setTextDatum(bottom_center);
    c_.setTextColor(kAccentDark);
    c_.fillRect(8, h_ - kTabH - 22, 92, 16, kCard);
    c_.drawString(sprites::kFrameNamesZh[emoteSelected_], 54, h_ - kTabH - 7);
  }
}

void Ui::touchEmotes(Context& ctx, const m5::touch_detail_t& t) {
  if (!t.wasClicked()) return;
  if (inRect(t.x, t.y, w_ - 64 - 116, 0, 48, kHeaderH + 2)) {
    homeMode_ = HomeMode::Scene;
    pageIndex_ = 0;
    return;
  }
  if (headerArrowHit(t.x, t.y, emotePages())) return;
  for (int k = pageIndex_ * kEmotesPerPage; k < sprites::kFrameCount && k < (pageIndex_ + 1) * kEmotesPerPage; ++k) {
    int x, y, cell;
    emoteCell(w_, k - pageIndex_ * kEmotesPerPage, x, y, cell);
    if (!inRect(t.x, t.y, x, y, cell, cell)) continue;
    emoteSelected_ = k;
    ctx.engine.playExpression(static_cast<sprites::FrameId>(k), ctx.now, 2200);
    return;
  }
}

// ---- Feed ---------------------------------------------------------------------
void Ui::drawFeed(const Context& ctx) {
  const int perPage = 6;
  const int pages = (kFoodCount + perPage - 1) / perPage;
  if (pageIndex_ >= pages) pageIndex_ = pages - 1;
  drawHeader(ctx, "喂食", pages);
  drawPetCard(ctx, 4, kHeaderH + 2, 104, h_ - kTabH - kHeaderH - 6);

  const PetState& s = ctx.engine.state();
  M5CanvasAdapter a(c_);
  const int gx = 112, gy = kHeaderH + 2, gw = w_ - gx - 4, gh = h_ - kTabH - gy - 4;
  const int cw = (gw - 8) / 3, ch = (gh - 4) / 2;
  for (int k = 0; k < perPage; ++k) {
    const int i = pageIndex_ * perPage + k;
    if (i >= kFoodCount) break;
    const auto id = static_cast<items::FoodId>(i);
    const items::Food& f = items::kFoods[i];
    const int x = gx + (k % 3) * (cw + 4), y = gy + (k / 3) * (ch + 4);
    const bool unlocked = ctx.engine.foodUnlocked(id);
    c_.fillRoundRect(x, y, cw, ch, 10, kCard);
    drawFoodIcon(a, id, x + (cw - 32) / 2, y + 6, 4, !unlocked);
    c_.setTextDatum(top_center);
    c_.setTextColor(unlocked ? kInk : kSub);
    c_.drawString(f.nameZh, x + cw / 2, y + 42);
    c_.setTextDatum(bottom_left);
    if (!unlocked) {
      c_.setTextColor(kSub);
      c_.drawString(String("Lv.") + f.level + " 解锁", x + 6, y + ch - 4);
      continue;
    }
    c_.setTextColor(s.food[i] || s.sandbox ? kAccentDark : kSub);
    c_.drawString(s.sandbox ? String("x无限") : String("x") + s.food[i], x + 6, y + ch - 4);
    if (id == ctx.engine.favoriteFood()) c_.fillCircle(x + cw - 8, y + 8, 3, kPink);  // favourite
    c_.setTextDatum(bottom_right);
    c_.setTextColor(kCoin);
    c_.drawString(String(f.price) + "金", x + cw - 6, y + ch - 4);
  }
  c_.setTextDatum(bottom_center);
  c_.setTextColor(kSub);
  c_.drawString("单击喂 · 长按买", 56, h_ - kTabH - 6);
}

void Ui::touchFeed(Context& ctx, const m5::touch_detail_t& t) {
  const int perPage = 6;
  const int pages = (kFoodCount + perPage - 1) / perPage;
  if (t.wasClicked() && headerArrowHit(t.x, t.y, pages)) return;
  if (!t.wasClicked() && !t.wasHold()) return;
  const int gx = 112, gy = kHeaderH + 2, gw = w_ - gx - 4, gh = h_ - kTabH - gy - 4;
  const int cw = (gw - 8) / 3, ch = (gh - 4) / 2;
  for (int k = 0; k < perPage; ++k) {
    const int i = pageIndex_ * perPage + k;
    if (i >= kFoodCount) break;
    const int x = gx + (k % 3) * (cw + 4), y = gy + (k / 3) * (ch + 4);
    if (!inRect(t.x, t.y, x, y, cw, ch)) continue;
    const auto id = static_cast<items::FoodId>(i);
    const items::Food& f = items::kFoods[i];
    const bool buy = t.wasHold() || (ctx.engine.state().food[i] == 0 && !ctx.engine.sandbox());
    if (buy) {
      switch (ctx.engine.buyFood(id)) {
        case ShopResult::Ok: toast(String("买了 ") + f.nameZh + " -" + f.price + "金"); break;
        case ShopResult::Locked: toast(String("Lv.") + f.level + " 解锁"); break;
        case ShopResult::NotEnoughCoins: toast("金币不够啦，去专注赚一点吧"); break;
        default: break;
      }
      return;
    }
    switch (ctx.engine.feed(ctx.now, id)) {
      case FeedResult::Ok:
        toast(id == ctx.engine.favoriteFood() ? String("最爱的") + f.nameZh + "！幸福感爆棚" : String(f.nameZh) + " 好吃！");
        break;
      case FeedResult::Full: toast("吃饱啦"); break;
      case FeedResult::Cooldown: toast("慢点吃，等一会儿"); break;
      case FeedResult::NoFood: toast("没有了，长按购买"); break;
    }
    return;
  }
}

// ---- Focus --------------------------------------------------------------------
namespace {
constexpr uint8_t kFocusLengths[] = {15, 25, 45, 60};
constexpr uint16_t kGoals[] = {50, 100, 150, 200};
}  // namespace

void Ui::drawFocus(const Context& ctx) {
  drawHeader(ctx, "专注 · 番茄钟", 1);
  drawPetCard(ctx, 4, kHeaderH + 2, 104, h_ - kTabH - kHeaderH - 6);
  const PetEngine& e = ctx.engine;
  const PetState& s = e.state();
  const int x0 = 114, x1 = w_ - 6, cx = (x0 + x1) / 2;

  const FocusPhase ph = e.focusPhase();
  const char* label = "准备开始";
  uint16_t phaseColor = kSub;
  if (ph == FocusPhase::Focus) label = "专注中", phaseColor = kAccentDark;
  if (ph == FocusPhase::ShortBreak) label = "短休息", phaseColor = kPink;
  if (ph == FocusPhase::LongBreak) label = "长休息", phaseColor = kPink;
  c_.setTextDatum(top_center);
  c_.setTextColor(phaseColor);
  c_.drawString(e.focusPaused() ? (String(label) + "（已暂停）") : String(label), cx, kHeaderH + 4);

  const uint32_t remaining = ph == FocusPhase::Idle ? s.focusLengthMin * 60u : e.focusRemaining(ctx.now);
  char buf[16];
  snprintf(buf, sizeof(buf), "%02u:%02u", unsigned(remaining / 60), unsigned(remaining % 60));
  c_.setFont(&fonts::FreeSansBold24pt7b);
  c_.setTextColor(kInk);
  c_.drawString(buf, cx, kHeaderH + 20);
  c_.setFont(&fonts::efontCN_12);

  const float frac = ph == FocusPhase::Idle || s.phaseDurationSec == 0
                         ? 0.f
                         : 1.f - float(remaining) / float(s.phaseDurationSec);
  drawBar(x0, 92, x1 - x0, 6, frac, ph == FocusPhase::Focus ? kAccent : kPink);

  // cycle dots
  const int dots = s.cycleLength, dx = 14;
  const int startX = cx - (dots - 1) * dx / 2;
  for (int i = 0; i < dots; ++i) {
    if (i < s.cycleProgress) c_.fillCircle(startX + i * dx, 106, 4, kAccent);
    else c_.drawCircle(startX + i * dx, 106, 4, kSub);
  }

  // controls
  const int bw = (x1 - x0 - 8) / 3, by = 116, bh = 26;
  const char* main = "开始";
  if (ph != FocusPhase::Idle) main = e.focusPaused() ? "继续" : "暂停";
  if (ph != FocusPhase::Focus && ph != FocusPhase::Idle && !e.focusPaused()) main = "暂停";
  drawButton(x0, by, bw, bh, main, true);
  drawButton(x0 + bw + 4, by, bw, bh, ph == FocusPhase::Focus ? "跳过" : "开始专注", false, true);
  drawButton(x0 + 2 * (bw + 4), by, bw, bh, "结束", false, ph != FocusPhase::Idle);

  // duration chips
  const int chw = (x1 - x0 - 12) / 4, chy = 148;
  for (int i = 0; i < 4; ++i) {
    const bool sel = s.focusLengthMin == kFocusLengths[i];
    drawButton(x0 + i * (chw + 4), chy, chw, 20, (String(kFocusLengths[i]) + "分").c_str(), sel);
  }

  // today & streak
  const uint16_t today = e.focusMinutesToday(ctx.now);
  c_.setTextDatum(top_left);
  c_.setTextColor(kSub);
  c_.drawString(String("今日 ") + today + "/" + s.dailyGoalMin + " 分", x0, 174);
  c_.setTextDatum(top_right);
  c_.drawString(String("连续 ") + s.streakDays + " 天", x1, 174);
  drawBar(x0, 190, x1 - x0, 6, float(today) / float(s.dailyGoalMin), kCoin);
}

void Ui::touchFocus(Context& ctx, const m5::touch_detail_t& t) {
  if (!t.wasClicked()) return;
  PetEngine& e = ctx.engine;
  const int x0 = 114, x1 = w_ - 6;
  const int bw = (x1 - x0 - 8) / 3, by = 116, bh = 26;
  const FocusPhase ph = e.focusPhase();
  if (inRect(t.x, t.y, x0, by, bw, bh)) {
    if (ph == FocusPhase::Idle) {
      e.focusStart(ctx.now);
      toast(String("开始专注 ") + e.state().focusLengthMin + " 分钟");
    } else if (e.focusPaused()) {
      e.focusResume(ctx.now);
    } else {
      e.focusPause(ctx.now);
    }
  } else if (inRect(t.x, t.y, x0 + bw + 4, by, bw, bh)) {
    if (ph == FocusPhase::Focus) {
      e.focusSkip(ctx.now);
      toast("跳过本轮（不计奖励）");
    } else {
      e.focusStart(ctx.now);
    }
  } else if (inRect(t.x, t.y, x0 + 2 * (bw + 4), by, bw, bh) && ph != FocusPhase::Idle) {
    e.focusStop(ctx.now);
    toast("已结束");
  } else {
    const int chw = (x1 - x0 - 12) / 4, chy = 148;
    for (int i = 0; i < 4; ++i)
      if (inRect(t.x, t.y, x0 + i * (chw + 4), chy, chw, 20)) {
        e.setFocusLength(kFocusLengths[i]);
        if (ph == FocusPhase::Idle) toast(String("专注时长 ") + kFocusLengths[i] + " 分钟");
        else toast("下一轮生效");
      }
    if (inRect(t.x, t.y, x0, 170, x1 - x0, 30)) {  // tap the goal line to change it
      int k = 0;
      while (k < 4 && kGoals[k] != e.state().dailyGoalMin) ++k;
      e.setDailyGoal(kGoals[(k + 1) % 4]);
      toast(String("每日目标 ") + e.state().dailyGoalMin + " 分钟");
    }
  }
}

// ---- Dress --------------------------------------------------------------------
void Ui::drawDress(const Context& ctx) {
  const PetEngine& e = ctx.engine;
  const PetState& s = e.state();
  const scenes::Scene& sc = scenes::kScenes[s.homeScene];
  if (decorSlot_ >= sc.slotCount) decorSlot_ = 0;
  const scenes::Slot& slot = scenes::kSlots[sc.firstSlot + decorSlot_];
  int ids[48];
  const int n = dressItems(s, dressCategory_, static_cast<int>(slot.kind), ids, 48);
  const int perPage = 8;
  const int pages = (n + perPage - 1) / perPage;
  if (pageIndex_ >= pages) pageIndex_ = pages ? pages - 1 : 0;
  drawHeader(ctx, "装扮", pages);

  // category chips
  const int chipW = (w_ - 8 - 5 * 3) / kDressCatCount;
  for (int i = 0; i < kDressCatCount; ++i)
    drawButton(4 + i * (chipW + 3), kHeaderH + 2, chipW, 20, kDressCats[i], dressCategory_ == i);

  const int top = kHeaderH + 26, bottom = h_ - kTabH - 4;
  M5CanvasAdapter a(c_);
  if (dressCategory_ < kCatDecor) {
    c_.fillRoundRect(4, top, 96, bottom - top, 12, kCard);
    drawPet(a, e.frame(ctx.now), s.outfit, 4 + (96 - 80) / 2, top + 6, 5);
    c_.setTextDatum(bottom_center);
    c_.setTextColor(kInk);
    c_.drawString(sprites::kSpecies[static_cast<int>(e.species())].nameZh, 52, bottom - 20);
    c_.setTextColor(kSub);
    c_.drawString(dressCategory_ == kCatSpecies ? "点选切换形象" : "点选穿戴/购买", 52, bottom - 4);
  } else {
    // slot list for the current home scene
    for (int i = 0; i < sc.slotCount && i < 7; ++i) {
      drawButton(4, top + i * 21, 96, 19, scenes::kSlots[sc.firstSlot + i].nameZh, i == decorSlot_);
    }
  }

  const int gx = 104, gw = w_ - gx - 4, gh = bottom - top;
  const int cw = (gw - 12) / 4, ch = (gh - 4) / 2;
  for (int k = 0; k < perPage; ++k) {
    const int idx = pageIndex_ * perPage + k;
    if (idx >= n) break;
    const int id = ids[idx];
    const int x = gx + (k % 4) * (cw + 4), y = top + (k / 4) * (ch + 4);
    bool unlocked = true, owned = true, worn = false;
    const char* name = "";
    uint16_t price = 0;
    uint8_t level = 0;
    if (dressCategory_ == kCatSpecies) {
      const sprites::Species& sp = sprites::kSpecies[id];
      const auto first = sp.firstSkin;
      unlocked = e.skinUnlocked(first);
      owned = false;
      for (int k2 = 0; k2 < sp.skinCount; ++k2)
        owned |= ownsSkin(s, static_cast<sprites::SkinId>(static_cast<int>(first) + k2));
      worn = static_cast<int>(e.species()) == id;
      name = sp.nameZh;
      price = sprites::kSkins[static_cast<int>(first)].price;
      level = sprites::kSkins[static_cast<int>(first)].level;
    } else if (dressCategory_ == kCatSkin) {
      const auto sk = static_cast<sprites::SkinId>(id);
      unlocked = e.skinUnlocked(sk);
      owned = ownsSkin(s, sk);
      worn = s.outfit.skin == sk;
      name = sprites::kSkins[id].nameZh;
      price = sprites::kSkins[id].price;
      level = sprites::kSkins[id].level;
    } else if (dressCategory_ < kCatDecor) {
      const auto ov = static_cast<sprites::OverlayId>(id);
      unlocked = e.accessoryUnlocked(ov);
      owned = ownsAccessory(s, ov);
      worn = s.outfit.slots[dressCategory_ - kCatSlot0] == ov;
      name = sprites::kOverlays[id].nameZh;
      price = sprites::kOverlays[id].price;
      level = sprites::kOverlays[id].level;
    } else if (id >= 0) {
      const auto d = static_cast<scenes::DecorId>(id);
      unlocked = e.decorUnlocked(d);
      owned = ownsDecor(s, d);
      worn = s.decor[sc.firstSlot + decorSlot_] == id;
      price = scenes::kDecor[id].price;
      level = scenes::kDecor[id].level;
      name = scenes::kProps[static_cast<int>(scenes::kDecor[id].prop)].nameZh;
    } else {
      name = "空";
      worn = s.decor[sc.firstSlot + decorSlot_] == scenes::kNoDecor;
    }
    c_.fillRoundRect(x, y, cw, ch, 10, worn ? kCardSel : kCard);
    if (worn) c_.drawRoundRect(x, y, cw, ch, 10, kAccent);
    // icon area: cw x 44
    const int ix = x + 2, iy = y + 2, iw = cw - 4, ih = 42;
    c_.setClipRect(ix, iy, iw, ih);
    if (dressCategory_ == kCatSpecies || dressCategory_ == kCatSkin) {
      Outfit o;
      o.skin = dressCategory_ == kCatSkin ? static_cast<sprites::SkinId>(id) : sprites::kSpecies[id].firstSkin;
      drawPet(a, sprites::FrameId::IdleOpen, o, ix + (iw - 32) / 2, iy + 4, 2, kNoTint, 3);
      if (!unlocked) c_.fillRect(ix, iy, iw, ih, kBarBg);
    } else if (dressCategory_ < kCatDecor) {
      drawAccessoryIcon(a, static_cast<sprites::OverlayId>(id), ix + (iw - 32) / 2, iy + 4, 2, !unlocked);
    } else if (id >= 0) {
      int w, h;
      decorSize(static_cast<scenes::DecorId>(id), w, h);
      int sc2 = 1;
      while ((w * (sc2 + 1)) <= iw && (h * (sc2 + 1)) <= ih) ++sc2;
      const int dw = w * sc2, dh = h * sc2;
      drawDecorIcon(a, static_cast<scenes::DecorId>(id), ix + (dw < iw ? (iw - dw) / 2 : 0), iy + (ih - dh) / 2,
                    sc2, !unlocked);
    }
    c_.clearClipRect();
    if (dressCategory_ <= kCatSkin && !unlocked) {
      c_.setTextDatum(middle_center);
      c_.setTextColor(kSub);
      c_.drawString("?", x + cw / 2, iy + ih / 2);
    }
    c_.setTextDatum(top_center);
    c_.setTextColor(unlocked ? kInk : kSub);
    c_.drawString(name, x + cw / 2, y + 45);
    c_.setTextDatum(bottom_center);
    String status;
    uint16_t color = kSub;
    if (id < 0 && dressCategory_ == kCatDecor) status = worn ? "当前" : "清空";
    else if (worn) status = dressCategory_ == kCatDecor ? "已摆放" : (dressCategory_ == kCatSpecies ? "当前" : "穿戴中"),
                   color = kAccentDark;
    else if (owned) status = "已拥有", color = kAccentDark;
    else if (!unlocked) status = String("Lv.") + level;
    else status = String(price) + "金", color = kCoin;
    c_.setTextColor(color);
    c_.drawString(status, x + cw / 2, y + ch - 3);
  }
}

void Ui::touchDress(Context& ctx, const m5::touch_detail_t& t) {
  if (!t.wasClicked()) return;
  PetEngine& e = ctx.engine;
  const PetState& s = e.state();
  const scenes::Scene& sc = scenes::kScenes[s.homeScene];
  const scenes::Slot& slot = scenes::kSlots[sc.firstSlot + decorSlot_];
  int ids[48];
  const int n = dressItems(s, dressCategory_, static_cast<int>(slot.kind), ids, 48);
  const int perPage = 8, pages = (n + perPage - 1) / perPage;
  if (headerArrowHit(t.x, t.y, pages)) return;

  const int chipW = (w_ - 8 - 5 * 3) / kDressCatCount;
  for (int i = 0; i < kDressCatCount; ++i)
    if (inRect(t.x, t.y, 4 + i * (chipW + 3), kHeaderH + 2, chipW, 20)) {
      dressCategory_ = i;
      pageIndex_ = 0;
      return;
    }
  const int top = kHeaderH + 26, bottom = h_ - kTabH - 4;
  if (dressCategory_ == kCatDecor) {
    for (int i = 0; i < sc.slotCount && i < 7; ++i)
      if (inRect(t.x, t.y, 4, top + i * 21, 96, 19)) {
        decorSlot_ = i;
        pageIndex_ = 0;
        return;
      }
  }
  const int gx = 104, gw = w_ - gx - 4, gh = bottom - top;
  const int cw = (gw - 12) / 4, ch = (gh - 4) / 2;
  for (int k = 0; k < perPage; ++k) {
    const int idx = pageIndex_ * perPage + k;
    if (idx >= n) break;
    const int x = gx + (k % 4) * (cw + 4), y = top + (k / 4) * (ch + 4);
    if (!inRect(t.x, t.y, x, y, cw, ch)) continue;
    const int id = ids[idx];
    auto shopToast = [&](ShopResult r, const char* name, uint8_t level, uint16_t price) {
      if (r == ShopResult::Locked) toast(String("Lv.") + level + " 解锁");
      else if (r == ShopResult::NotEnoughCoins) toast(String("需要 ") + price + " 金币");
      else if (r == ShopResult::Ok) toast(String("获得 ") + name + "！");
      return r == ShopResult::Ok || r == ShopResult::AlreadyOwned;
    };
    if (dressCategory_ == kCatSpecies) {
      const auto sp = static_cast<sprites::SpeciesId>(id);
      const sprites::Species& info = sprites::kSpecies[id];
      const auto& first = sprites::kSkins[static_cast<int>(info.firstSkin)];
      if (e.equipSpecies(sp) ||
          (shopToast(e.buySkin(info.firstSkin), first.nameZh, first.level, first.price) && e.equipSpecies(sp)))
        toast(String(info.nameZh) + "：" + info.blurbZh, 3500);
    } else if (dressCategory_ == kCatSkin) {
      const auto sk = static_cast<sprites::SkinId>(id);
      const auto& info = sprites::kSkins[id];
      if (ownsSkin(s, sk) || shopToast(e.buySkin(sk), info.nameZh, info.level, info.price)) e.equipSkin(sk);
    } else if (dressCategory_ < kCatDecor) {
      const auto ov = static_cast<sprites::OverlayId>(id);
      const auto& info = sprites::kOverlays[id];
      if (ownsAccessory(s, ov) || shopToast(e.buyAccessory(ov), info.nameZh, info.level, info.price))
        e.toggleAccessory(ov);
    } else {
      const auto slotId = static_cast<scenes::SlotId>(sc.firstSlot + decorSlot_);
      if (id < 0) {
        e.placeDecor(slotId, scenes::kNoDecor);
      } else {
        const auto d = static_cast<scenes::DecorId>(id);
        const auto& info = scenes::kDecor[id];
        const char* name = scenes::kProps[static_cast<int>(info.prop)].nameZh;
        if (ownsDecor(s, d) || shopToast(e.buyDecor(d), name, info.level, info.price)) {
          e.placeDecor(slotId, static_cast<uint8_t>(id));
          toast(String("已摆放 ") + name + "，回「家」看看");
        }
      }
    }
    return;
  }
}

// ---- Achievements -------------------------------------------------------------
void Ui::drawAchievements(const Context& ctx) {
  const PetState& s = ctx.engine.state();
  const int total = static_cast<int>(AchievementId::Count);
  drawHeader(ctx, (String("成就 ") + achievementsUnlocked(s) + "/" + total).c_str(), 1);
  M5CanvasAdapter a(c_);
  const int cols = 8, cell = (w_ - 8) / cols, top = kHeaderH + 2;
  for (int i = 0; i < total; ++i) {
    const auto id = static_cast<AchievementId>(i);
    const int x = 4 + (i % cols) * cell, y = top + (i / cols) * (cell + 2);
    const bool got = hasAchievement(s, id);
    if (i == selectedBadge_) c_.fillRoundRect(x, y, cell - 2, cell, 8, kCardSel);
    drawBadge(a, achievementInfo(id).badge, x + (cell - 2 - 36) / 2, y + (cell - 36) / 2, 3, !got);
  }
  // detail card
  const auto id = static_cast<AchievementId>(selectedBadge_);
  const AchievementInfo& info = achievementInfo(id);
  const int dy = top + 3 * (cell + 2) + 2, dh = h_ - kTabH - dy - 4;
  c_.fillRoundRect(4, dy, w_ - 8, dh, 10, kCard);
  const bool got = hasAchievement(s, id);
  c_.setTextDatum(top_left);
  c_.setTextColor(got ? kAccentDark : kInk);
  c_.drawString(String(info.titleZh) + (got ? "  已达成" : ""), 12, dy + 4);
  c_.setTextColor(kSub);
  c_.drawString(info.descZh, 12, dy + 20);
  const Progress p = achievementProgress(s, id, ctx.now.sec);
  c_.setTextDatum(top_right);
  c_.setTextColor(kCoin);
  c_.drawString(String("+") + info.rewardCoins + "金", w_ - 12, dy + 4);
  c_.setTextColor(kSub);
  c_.drawString(String(p.current) + "/" + p.target, w_ - 12, dy + 20);
  if (dh > 40) drawBar(12, dy + dh - 10, w_ - 24, 5, float(p.current) / float(p.target), kAccent);
}

void Ui::touchAchievements(Context& ctx, const m5::touch_detail_t& t) {
  (void)ctx;
  if (!t.wasClicked()) return;
  const int cols = 8, cell = (w_ - 8) / cols, top = kHeaderH + 2;
  for (int i = 0; i < static_cast<int>(AchievementId::Count); ++i) {
    const int x = 4 + (i % cols) * cell, y = top + (i / cols) * (cell + 2);
    if (inRect(t.x, t.y, x, y, cell, cell)) selectedBadge_ = i;
  }
}

// =============================================================================
void Ui::handleTouch(Context& ctx, const m5::touch_detail_t& t) {
  if (t.y >= h_ - kTabH) {  // tab bar
    if (t.wasClicked()) {
      const int tab = t.x / (w_ / kPageCount);
      if (tab >= 0 && tab < kPageCount && (static_cast<int>(page_) != tab || homeMode_ != HomeMode::Scene)) {
        page_ = static_cast<Page>(tab);
        pageIndex_ = 0;
        homeMode_ = HomeMode::Scene;
      }
    }
    return;
  }
  switch (page_) {
    case Page::Home: touchHome(ctx, t); break;
    case Page::Feed: touchFeed(ctx, t); break;
    case Page::Focus: touchFocus(ctx, t); break;
    case Page::Dress: touchDress(ctx, t); break;
    case Page::Achievements: touchAchievements(ctx, t); break;
    default: break;
  }
}

}  // namespace ui
