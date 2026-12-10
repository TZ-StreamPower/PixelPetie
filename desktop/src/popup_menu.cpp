#include "popup_menu.h"

#include <algorithm>

namespace {
constexpr int kBorder = 2;
constexpr int kPadX = 10;
constexpr int kArrowW = 14;
constexpr int kValueW = 116;

constexpr SDL_Color kBg{34, 30, 46, 255};
constexpr SDL_Color kBorderCol{242, 167, 181, 255};
constexpr SDL_Color kTitleBg{58, 48, 74, 255};
constexpr SDL_Color kHover{72, 62, 98, 255};
constexpr SDL_Color kText{246, 242, 255, 255};
constexpr SDL_Color kDim{160, 150, 190, 255};
constexpr SDL_Color kValue{255, 196, 206, 255};
constexpr SDL_Color kOn{124, 179, 66, 255};
constexpr SDL_Color kOff{90, 86, 104, 255};
constexpr SDL_Color kAccent{242, 167, 181, 255};
constexpr SDL_Color kRule{70, 64, 92, 255};
constexpr int kIconW = 22;  // icon column (16 px icon + gap)

void fill(SDL_Renderer* r, float x, float y, float w, float h, SDL_Color c) {
  SDL_SetRenderDrawColor(r, c.r, c.g, c.b, c.a);
  const SDL_FRect rect{x, y, w, h};
  SDL_RenderFillRect(r, &rect);
}

// Trims a UTF-8 string so it fits `maxW` pixels, adding "…" when cut.
std::string fitText(const std::string& s, int maxW) {
  if (pixel_font::textWidth(s.c_str()) <= maxW) return s;
  const int ell = pixel_font::textWidth("…");
  std::string out;
  const char* p = s.c_str();
  int w = 0;
  while (*p) {
    const char* start = p;
    const uint32_t cp = pixel_font::nextCodepoint(p);
    const pixel_font::Glyph* g = pixel_font::find(cp);
    const int gw = g ? g->width : 8;
    if (w + gw + ell > maxW) break;
    out.append(start, size_t(p - start));
    w += gw;
  }
  return out + "…";
}
}  // namespace

int PopupMenu::rowHeight(const MenuItem& it) const {
  switch (it.kind) {
    case MenuItem::Kind::Title: return 28;
    case MenuItem::Kind::Section: return 24;
    case MenuItem::Kind::Card: return it.height > 0 ? it.height : 64;
    case MenuItem::Kind::Tabs: return 44;
    default: return 24;
  }
}

int PopupMenu::contentHeight() const {
  int h = kBorder * 2 + 4;
  for (const auto& it : items_) h += rowHeight(it);
  return h;
}

int PopupMenu::rowAt(float y) const {
  float top = kBorder;
  for (size_t i = 0; i < items_.size(); ++i) {
    const int h = rowHeight(items_[i]);
    if (y >= top && y < top + h) return int(i);
    top += h;
  }
  return -1;
}

void PopupMenu::place() {
  // Prefer opening to the right of / below the anchor, flip when it would
  // leave the usable area of the display the pet is on.
  SDL_Rect usable{0, 0, 1920, 1080};
  SDL_GetDisplayUsableBounds(SDL_GetDisplayForWindow(parent_), &usable);
  int gx = anchorX_, gy = anchorY_;
  if (gx + kWidth > usable.x + usable.w) gx = anchorX_ - kWidth;
  if (gy + height_ > usable.y + usable.h) gy = usable.y + usable.h - height_;
  gx = std::max(gx, usable.x);
  gy = std::max(gy, usable.y);
  SDL_SetWindowPosition(window_, gx, gy);
}

bool PopupMenu::open(SDL_Window* parent, std::vector<MenuItem> items, int anchorX, int anchorY) {
  close();
  parent_ = parent;
  items_ = std::move(items);
  anchorX_ = anchorX;
  anchorY_ = anchorY;
  height_ = contentHeight();
  // A plain borderless top-level window rather than SDL_CreatePopupWindow:
  // it works on every video driver and we close it ourselves on outside clicks.
  window_ = SDL_CreateWindow("PixelPetie 菜单", kWidth, height_,
                             SDL_WINDOW_BORDERLESS | SDL_WINDOW_ALWAYS_ON_TOP | SDL_WINDOW_UTILITY | SDL_WINDOW_HIDDEN);
  if (!window_) {
    SDL_Log("menu popup failed: %s", SDL_GetError());
    return false;
  }
  renderer_ = SDL_CreateRenderer(window_, nullptr);
  if (!renderer_ || !font_.create(renderer_)) {
    SDL_Log("menu renderer failed: %s", SDL_GetError());
    close();
    return false;
  }
  SDL_SetRenderDrawBlendMode(renderer_, SDL_BLENDMODE_BLEND);
  SDL_SetRenderVSync(renderer_, 1);
  place();
  SDL_ShowWindow(window_);
  SDL_RaiseWindow(window_);
  hover_ = -1;
  globalWasDown_ = true;
  return true;
}

void PopupMenu::close() {
  font_.destroy();
  if (renderer_) SDL_DestroyRenderer(renderer_);
  if (window_) SDL_DestroyWindow(window_);
  renderer_ = nullptr;
  window_ = nullptr;
  hover_ = -1;
}

void PopupMenu::setItems(std::vector<MenuItem> items) {
  items_ = std::move(items);
  const int h = contentHeight();
  if (window_ && h != height_) {
    height_ = h;
    SDL_SetWindowSize(window_, kWidth, height_);
    place();
  }
}

bool PopupMenu::handleEvent(const SDL_Event& e) {
  if (!window_) return false;
  SDL_Window* w = SDL_GetWindowFromEvent(&e);
  if (w != window_) return false;
  switch (e.type) {
    case SDL_EVENT_MOUSE_MOTION:
      hover_ = rowAt(e.motion.y);
      break;
    case SDL_EVENT_WINDOW_MOUSE_LEAVE:
      hover_ = -1;
      break;
    case SDL_EVENT_MOUSE_WHEEL: {
      const int row = rowAt(e.wheel.mouse_y);
      if (row >= 0 && items_[size_t(row)].kind == MenuItem::Kind::Tabs && items_[size_t(row)].act) {
        const MenuItem& t = items_[size_t(row)];
        const int n = int(t.tabs.size());
        if (n > 0) t.act(((t.tabSel + (e.wheel.y > 0 ? -1 : 1)) % n + n) % n);
        break;
      }
      if (row >= 0 && items_[size_t(row)].kind == MenuItem::Kind::Choice && items_[size_t(row)].act)
        items_[size_t(row)].act(e.wheel.y > 0 ? -1 : 1);
      break;
    }
    case SDL_EVENT_MOUSE_BUTTON_DOWN: {
      const int row = rowAt(e.button.y);
      if (row < 0) break;
      const MenuItem it = items_[size_t(row)];  // copy: act() may rebuild items_
      if (!it.act) break;
      int dir = 1;
      if (it.kind == MenuItem::Kind::Tabs) {
        const int n = int(it.tabs.size());
        const float tw = float(kWidth - 2 * kBorder - 8) / float(n > 0 ? n : 1);
        const int idx = int((e.button.x - kBorder - 4) / tw);
        if (idx >= 0 && idx < n) it.act(idx);
        break;
      }
      if (it.kind == MenuItem::Kind::Choice) {
        // Left half of the "< value >" control (or a right click) goes back.
        const float leftArrow = float(kWidth - kBorder - kPadX - kValueW - 2 * kArrowW);  // matches render()
        const float mid = leftArrow + float(kArrowW + kValueW / 2 + kArrowW / 2);
        if (e.button.button == SDL_BUTTON_RIGHT || (e.button.x >= leftArrow - 4 && e.button.x < mid)) dir = -1;
      }
      it.act(dir);
      if (it.closes) close();
      break;
    }
    case SDL_EVENT_KEY_DOWN:
      if (e.key.key == SDLK_ESCAPE) close();
      break;
    case SDL_EVENT_WINDOW_CLOSE_REQUESTED:
      close();
      break;
    default:
      break;
  }
  return true;
}

void PopupMenu::closeOnOutsideClick(const SDL_FRect& keep) {
  if (!window_) return;
  float gx = 0, gy = 0;
  const bool down = SDL_GetGlobalMouseState(&gx, &gy) & (SDL_BUTTON_LMASK | SDL_BUTTON_RMASK);
  if (down && !globalWasDown_) {
    int wx = 0, wy = 0;
    SDL_GetWindowPosition(window_, &wx, &wy);
    const SDL_FPoint p{gx, gy};
    const SDL_FRect self{float(wx), float(wy), float(kWidth), float(height_)};
    if (!SDL_PointInRectFloat(&p, &self) && !SDL_PointInRectFloat(&p, &keep)) close();
  }
  globalWasDown_ = down;
}

bool PopupMenu::saveScreenshot(const char* path) {
  if (!renderer_) return false;
  SDL_Surface* s = SDL_RenderReadPixels(renderer_, nullptr);
  const bool ok = s && SDL_SaveBMP(s, path);
  SDL_DestroySurface(s);
  return ok;
}

void PopupMenu::render() {
  if (!window_) return;
  SDL_Renderer* r = renderer_;
  fill(r, 0, 0, kWidth, float(height_), kBorderCol);
  fill(r, kBorder, kBorder, kWidth - 2 * kBorder, float(height_ - 2 * kBorder), kBg);

  float y = kBorder;
  const float right = float(kWidth - kBorder - kPadX);
  for (size_t i = 0; i < items_.size(); ++i) {
    const MenuItem& it = items_[i];
    const int h = rowHeight(it);
    const float ty = y + float(h - pixel_font::kHeight) / 2;
    switch (it.kind) {
      case MenuItem::Kind::Card: {
        if (it.draw) it.draw(r, SDL_FRect{float(kBorder), y, float(kWidth - 2 * kBorder), float(h)}, font_);
        break;
      }
      case MenuItem::Kind::Tabs: {
        // Icon tabs: the selected one is a raised pink-edged card joined to the page below.
        const int n = int(it.tabs.size());
        const float tw = float(kWidth - 2 * kBorder - 8) / float(n > 0 ? n : 1);
        fill(r, kBorder, y + float(h) - 2, kWidth - 2 * kBorder, 2, kAccent);
        float mx = 0, my = 0;
        const bool over = int(i) == hover_;
        if (over) SDL_GetMouseState(&mx, &my);
        for (int k = 0; k < n; ++k) {
          const float tx = float(kBorder + 4) + tw * float(k);
          const bool sel = k == it.tabSel;
          const bool hot = over && mx >= tx && mx < tx + tw;
          if (sel) {
            fill(r, tx + 1, y + 4, tw - 2, float(h) - 4, kAccent);
            fill(r, tx + 3, y + 6, tw - 6, float(h) - 6, kTitleBg);
          } else if (hot) {
            fill(r, tx + 3, y + 6, tw - 6, float(h) - 10, kHover);
          }
          if (it.tabIcon) it.tabIcon(r, k, tx + (tw - 16) / 2, y + 8);
          const int lw = pixel_font::textWidth(it.tabs[size_t(k)].c_str());
          font_.draw(tx + (tw - float(lw)) / 2, y + 25, it.tabs[size_t(k)].c_str(), sel ? kText : kDim);
        }
        break;
      }
      case MenuItem::Kind::Title: {
        fill(r, kBorder, y, kWidth - 2 * kBorder, float(h), kTitleBg);
        font_.draw(kBorder + kPadX, ty, it.label.c_str(), kText);
        const int vw = pixel_font::textWidth(it.value.c_str());
        font_.draw(right - float(vw), ty, it.value.c_str(), kValue);
        break;
      }
      case MenuItem::Kind::Section: {
        // Pink pill with icon + label, then a dotted rule.
        float lx = float(kBorder + kPadX);
        const float py = y + 5;
        const int lw = pixel_font::textWidth(it.label.c_str()) + (it.icon ? 20 : 0) + 10;
        fill(r, lx, py + 1, float(lw), 14, kTitleBg);
        fill(r, lx + 1, py, float(lw - 2), 16, kTitleBg);
        if (it.icon) it.icon(r, lx + 4, py);
        font_.draw(lx + 5 + (it.icon ? 20.0f : 0.0f), py, it.label.c_str(), kAccent);
        lx += float(lw) + 6;
        for (float x = lx; x < right; x += 4) fill(r, x, y + float(h) / 2 + 1, 2, 1, kRule);
        break;
      }
      default: {
        const bool hot = int(i) == hover_ && it.act;
        if (hot) {
          fill(r, kBorder + 2, y + 1, kWidth - 2 * kBorder - 4, float(h - 2), kHover);
          fill(r, kBorder + 2, y + 3, 3, float(h - 6), kAccent);
        }
        float lx = float(kBorder + kPadX + 4);
        if (it.icon) it.icon(r, lx, y + float(h - 16) / 2);
        lx += kIconW;
        font_.draw(lx, ty, it.label.c_str(), it.act ? kText : kDim);
        if (it.kind == MenuItem::Kind::Toggle) {
          const float pw = 30, ph = 14, px = right - pw, py = y + float(h - 14) / 2;
          fill(r, px + 1, py, pw - 2, ph, it.on ? kOn : kOff);
          fill(r, px, py + 1, pw, ph - 2, it.on ? kOn : kOff);
          fill(r, it.on ? px + pw - 12 : px + 2, py + 2, 10, 10, kText);
        } else if (it.kind == MenuItem::Kind::Choice) {
          const float vx = right - kValueW - kArrowW;
          font_.draw(vx - kArrowW, ty, "<", hot ? kAccent : kDim);
          const int iconW = it.valueIcon ? 18 : 0;
          const std::string v = fitText(it.value, kValueW - iconW);
          const int vw = pixel_font::textWidth(v.c_str()) + iconW;
          const float vstart = vx + float(kValueW - vw) / 2;
          if (it.valueIcon) it.valueIcon(r, vstart, y + float(h - 16) / 2);
          font_.draw(vstart + float(iconW), ty, v.c_str(), kValue);
          font_.draw(right - 8, ty, ">", hot ? kAccent : kDim);
        } else if (!it.value.empty()) {
          const int vw = pixel_font::textWidth(it.value.c_str());
          // Key hint in a little key-cap.
          fill(r, right - float(vw) - 4, y + 4, float(vw + 8), float(h - 8), SDL_Color{48, 42, 64, 255});
          font_.draw(right - float(vw), ty, it.value.c_str(), kDim);
        }
        break;
      }
    }
    y += float(h);
  }
  if (shotPath_) {
    saveScreenshot(shotPath_);
    shotPath_ = nullptr;
  }
  SDL_RenderPresent(r);
}
