#include "app.h"

#include <algorithm>
#include <cstdio>
#include <ctime>

#include "global_input.h"
#include "platform_services.h"
#include "sdl_canvas.h"

using namespace pixelpetie;

namespace {
constexpr uint64_t kAutosaveMs = 30'000;
constexpr float kDragThreshold = 4.0f;
constexpr int kMenuPadPx = 4;
constexpr int kMenuButtonPx = 14;
constexpr int kScales[] = {6, 10, 14, 18};
constexpr const char* kScaleNames[] = {"S", "M", "L", "XL"};
constexpr int kOpacities[] = {100, 80, 60, 40};

template <typename F>
void addTrayButton(SDL_TrayMenu* menu, const char* label, App* app, F fn) {
  SDL_TrayEntry* entry = SDL_InsertTrayEntryAt(menu, -1, label, SDL_TRAYENTRY_BUTTON);
  // Captureless lambda -> function pointer; the App* travels as userdata.
  SDL_SetTrayEntryCallback(entry, [](void* ud, SDL_TrayEntry*) { F{}(static_cast<App*>(ud)); }, app);
  (void)fn;
}

int scaleIndex(int scale) {
  for (int i = 0; i < int(std::size(kScales)); ++i)
    if (kScales[i] == scale) return i;
  return 1;
}

int opacityIndex(int pct) {
  for (int i = 0; i < int(std::size(kOpacities)); ++i)
    if (kOpacities[i] == pct) return i;
  return 0;
}

// True if the point lies on some connected display (so a saved position is still reachable).
bool onAnyDisplay(int x, int y) {
  int count = 0;
  SDL_DisplayID* ids = SDL_GetDisplays(&count);
  bool found = false;
  for (int i = 0; ids && i < count && !found; ++i) {
    SDL_Rect r;
    if (SDL_GetDisplayBounds(ids[i], &r)) found = x >= r.x && y >= r.y && x < r.x + r.w && y < r.y + r.h;
  }
  SDL_free(ids);
  return found;
}
}  // namespace

Now App::now() const {
  return Now{static_cast<uint32_t>(std::time(nullptr)), static_cast<uint32_t>(SDL_GetTicks())};
}

namespace {
int32_t localUtcOffsetSeconds() {
  const std::time_t t = std::time(nullptr);
  std::tm local{}, utc{};
#if defined(_WIN32)
  localtime_s(&local, &t);
  gmtime_s(&utc, &t);
#else
  localtime_r(&t, &local);
  gmtime_r(&t, &utc);
#endif
  local.tm_isdst = 0;
  utc.tm_isdst = 0;
  return static_cast<int32_t>(std::difftime(std::mktime(&local), std::mktime(&utc)));
}
}  // namespace

bool App::init() {
  Rules rules;
  rules.utcOffsetSeconds = localUtcOffsetSeconds();
#if defined(PIXELPETIE_SANDBOX) && PIXELPETIE_SANDBOX
  rules.sandboxDefault = true;  // test build: unlimited coins, everything unlocked
#endif
  engine_ = PetEngine(rules);
  if (!SDL_Init(SDL_INIT_VIDEO)) {
    SDL_Log("SDL_Init failed: %s", SDL_GetError());
    return false;
  }
  loadDesktopSettings(settings_);
  settings_.scale = kScales[scaleIndex(settings_.scale)];
  settings_.opacityPct = kOpacities[opacityIndex(settings_.opacityPct)];

  SDL_WindowFlags flags = SDL_WINDOW_TRANSPARENT | SDL_WINDOW_BORDERLESS | SDL_WINDOW_UTILITY;
  if (settings_.alwaysOnTop) flags |= SDL_WINDOW_ALWAYS_ON_TOP;
  if (!SDL_CreateWindowAndRenderer("PixelPetie", petPx(), petPx() + kHudPx, flags, &window_, &renderer_)) {
    SDL_Log("window creation failed: %s", SDL_GetError());
    return false;
  }
  SDL_SetRenderVSync(renderer_, 1);
  SDL_SetRenderDrawBlendMode(renderer_, SDL_BLENDMODE_BLEND);
  if (settings_.hasPosition && onAnyDisplay(settings_.x + petPx() / 2, settings_.y + petPx() / 2))
    SDL_SetWindowPosition(window_, settings_.x, settings_.y);
  applyWindowSettings();

  PetState saved;
  if (loadPet(saved)) {
    engine_.load(saved, now());
  } else {
    engine_.hatch(now());
    toast("Hello, Petie!");
  }

  platform_services::init();
  globalInput_ = global_input::start();
  SDL_Log("%s", global_input::status());
  createTray();
  return true;
}

void App::createTray() {
  // Tray icon is rendered from the same sprite data as the pet.
  SDL_Surface* icon = SDL_CreateSurface(sprites::kWidth, sprites::kHeight, SDL_PIXELFORMAT_RGBA32);
  if (icon) {
    const auto& pal = sprites::kSkins[static_cast<int>(engine_.state().outfit.skin)].palette;
    const uint8_t* px = sprites::framePixels(engine_.state().outfit.skin, sprites::FrameId::IdleOpen);
    for (int y = 0; y < sprites::kHeight; ++y)
      for (int x = 0; x < sprites::kWidth; ++x) {
        const uint8_t i = px[y * sprites::kWidth + x];
        SDL_WriteSurfacePixel(icon, x, y, pal[i].r, pal[i].g, pal[i].b, i ? 255 : 0);
      }
  }
  tray_ = SDL_CreateTray(icon, "PixelPetie");
  SDL_DestroySurface(icon);
  if (!tray_) {
    SDL_Log("tray unavailable (%s); use keyboard shortcuts", SDL_GetError());
    return;
  }
  SDL_TrayMenu* menu = SDL_CreateTrayMenu(tray_);
  struct Show { void operator()(App* a) const { a->togglePetVisible(); } };
  struct Menu { void operator()(App* a) const { a->openMenu(); } };
  struct Feed { void operator()(App* a) const { a->feed(); } };
  struct Focus { void operator()(App* a) const { a->startFocus(25); } };
  struct Skin { void operator()(App* a) const { a->cycleSkin(); } };
  struct Acc { void operator()(App* a) const { a->cycleAccessory(); } };
  struct Species { void operator()(App* a) const { a->cycleSpecies(); } };
  struct Expr { void operator()(App* a) const { a->nextExpression(); } };
  struct Size { void operator()(App* a) const { a->cycleSize(); } };
  struct Opacity { void operator()(App* a) const { a->cycleOpacity(); } };
  struct OnTop { void operator()(App* a) const { a->toggleAlwaysOnTop(); } };
  struct Hud { void operator()(App* a) const { a->toggleHud(); } };
  struct Sandbox { void operator()(App* a) const { a->toggleSandbox(); } };
  struct Quit { void operator()(App* a) const { a->requestQuit(); } };
  addTrayButton(menu, "Show / hide pet", this, Show{});
  addTrayButton(menu, "Open pet menu (M)", this, Menu{});
  SDL_InsertTrayEntryAt(menu, -1, nullptr, 0);  // separator
  addTrayButton(menu, "Feed (F)", this, Feed{});
  addTrayButton(menu, "Focus 25 min (P)", this, Focus{});
  addTrayButton(menu, "Next character (C)", this, Species{});
  addTrayButton(menu, "Next skin (S)", this, Skin{});
  addTrayButton(menu, "Next hat (A)", this, Acc{});
  addTrayButton(menu, "Next expression (E)", this, Expr{});
  SDL_InsertTrayEntryAt(menu, -1, nullptr, 0);
  addTrayButton(menu, "Change size", this, Size{});
  addTrayButton(menu, "Change opacity", this, Opacity{});
  addTrayButton(menu, "Toggle always on top", this, OnTop{});
  addTrayButton(menu, "Toggle status bar (H)", this, Hud{});
  addTrayButton(menu, "Toggle unlimited coins (U)", this, Sandbox{});
  SDL_InsertTrayEntryAt(menu, -1, nullptr, 0);
  addTrayButton(menu, "Quit (Esc)", this, Quit{});
}

void App::run() {
  while (running_) {
    SDL_Event e;
    while (SDL_PollEvent(&e)) handleEvent(e);
    pumpGlobalInput();
    engine_.update(now());
    drainGameEvents();
    platform_services::runCallbacks();

    // Close the pop-up menu when the user clicks anywhere outside the pet and the menu.
    if (menuWin_ && SDL_GetTicks() - menuOpenedMs_ > 200) {
      float gx, gy;
      const SDL_MouseButtonFlags buttons = SDL_GetGlobalMouseState(&gx, &gy);
      SDL_Window* under = SDL_GetMouseFocus();
      if (buttons != 0 && under != menuWin_ && under != window_) closeMenu();
    }

    const uint64_t t = SDL_GetTicks();
    if (engine_.dirty() && t - lastSaveMs_ > kAutosaveMs) {
      if (savePet(engine_.state())) engine_.markSaved();
      lastSaveMs_ = t;
    }
    render();
    if (menuWin_) renderMenu();
  }
}

void App::shutdown() {
  savePet(engine_.state());
  saveSettings();
  closeMenu();
  global_input::stop();
  platform_services::shutdown();
  if (tray_) SDL_DestroyTray(tray_);
  SDL_DestroyRenderer(renderer_);
  SDL_DestroyWindow(window_);
  SDL_Quit();
}

void App::handleEvent(const SDL_Event& e) {
  if (menuWin_ && SDL_GetWindowFromEvent(&e) == menuWin_) {
    handleMenuEvent(e);
    return;
  }
  switch (e.type) {
    case SDL_EVENT_QUIT:
      running_ = false;
      break;
    case SDL_EVENT_WINDOW_MOUSE_ENTER:
      hovering_ = true;
      break;
    case SDL_EVENT_WINDOW_MOUSE_LEAVE:
      hovering_ = false;
      break;
    case SDL_EVENT_KEY_DOWN:
      if (e.key.repeat) break;
      // Without a global hook, keys typed into our own window still count.
      if (!globalInput_) engine_.onInput({InputKind::KeyDown}, now());
      switch (e.key.key) {
        case SDLK_ESCAPE:
          if (menuWin_) closeMenu();
          else running_ = false;
          break;
        case SDLK_M: openMenu(); break;
        case SDLK_F: feed(); break;
        case SDLK_P: startFocus(25); break;
        case SDLK_S: cycleSkin(); break;
        case SDLK_A: cycleAccessory(); break;
        case SDLK_C: cycleSpecies(); break;
        case SDLK_E: nextExpression(); break;
        case SDLK_U: toggleSandbox(); break;
        case SDLK_H: toggleHud(); break;
        default: break;
      }
      break;
    case SDL_EVENT_MOUSE_BUTTON_DOWN: {
      const SDL_FRect btn = menuButtonRect();
      const SDL_FPoint p{e.button.x, e.button.y};
      if (e.button.button == SDL_BUTTON_RIGHT || (e.button.button == SDL_BUTTON_LEFT && SDL_PointInRectFloat(&p, &btn))) {
        openMenu();  // toggles
        break;
      }
      if (menuWin_) closeMenu();
      if (e.button.button == SDL_BUTTON_LEFT) {
        mouseDown_ = true;
        dragging_ = false;
        SDL_GetGlobalMouseState(&pressX_, &pressY_);
        SDL_GetWindowPosition(window_, &winStartX_, &winStartY_);
      }
      break;
    }
    case SDL_EVENT_MOUSE_MOTION:
      if (mouseDown_) {
        float gx, gy;
        SDL_GetGlobalMouseState(&gx, &gy);
        const float dx = gx - pressX_, dy = gy - pressY_;
        if (dragging_ || dx * dx + dy * dy > kDragThreshold * kDragThreshold) {
          dragging_ = true;
          SDL_SetWindowPosition(window_, winStartX_ + int(dx), winStartY_ + int(dy));
        }
      }
      break;
    case SDL_EVENT_MOUSE_BUTTON_UP:
      if (e.button.button == SDL_BUTTON_LEFT && mouseDown_) {
        if (!dragging_) engine_.onInput({InputKind::Touch}, now());  // clicked = petting
        else saveSettings();                                         // remember where the pet was put
        mouseDown_ = false;
      }
      break;
    default:
      break;
  }
}

// ---------------------------------------------------------------------------
// Pop-up menu

SDL_FRect App::menuButtonRect() const {
  const float s = float(kMenuButtonPx);
  return SDL_FRect{float(petPx()) - s - 2, float(petPx()) - s - 2, s, s};
}

std::vector<App::MenuItem> App::menuItems() const {
  const bool focusing = engine_.focusPhase() != FocusPhase::Idle;
  std::vector<MenuItem> v;
  v.push_back({MenuAction::Feed, "Feed", "F"});
  v.push_back({MenuAction::Focus, focusing ? "Stop focus" : "Focus 25 min", "P"});
  v.push_back({MenuAction::Species, "Next character", "C"});
  v.push_back({MenuAction::Skin, "Next skin", "S"});
  v.push_back({MenuAction::Hat, "Next hat", "A"});
  v.push_back({MenuAction::Expression, "Next expression", "E"});
  v.push_back({MenuAction::Separator, "", ""});
  v.push_back({MenuAction::Size, std::string("Size: ") + kScaleNames[scaleIndex(settings_.scale)], ""});
  v.push_back({MenuAction::Opacity, "Opacity: " + std::to_string(settings_.opacityPct) + "%", ""});
  v.push_back({MenuAction::OnTop, std::string("Always on top: ") + (settings_.alwaysOnTop ? "ON" : "OFF"), ""});
  v.push_back({MenuAction::Hud, std::string("Status bar: ") + (settings_.showHud ? "ON" : "OFF"), "H"});
  v.push_back({MenuAction::Sandbox, std::string("Free coins: ") + (engine_.sandbox() ? "ON" : "OFF"), "U"});
  v.push_back({MenuAction::Separator, "", ""});
  if (tray_) v.push_back({MenuAction::Hide, "Hide pet (tray)", ""});
  v.push_back({MenuAction::Quit, "Quit", "Esc"});
  return v;
}

void App::openMenu() {
  if (menuWin_) {
    closeMenu();
    return;
  }
  if (!petVisible_) togglePetVisible();
  int h = 2 * kMenuPadPx;
  for (const auto& it : menuItems()) h += it.action == MenuAction::Separator ? kMenuSepPx : kMenuRowPx;
  const SDL_FRect btn = menuButtonRect();
  // Opens just right of the button; SDL keeps pop-ups on screen.
  menuWin_ = SDL_CreatePopupWindow(window_, int(btn.x + btn.w), int(btn.y), kMenuWidthPx, h, SDL_WINDOW_POPUP_MENU);
  if (!menuWin_) {
    SDL_Log("menu window failed: %s", SDL_GetError());
    return;
  }
  menuRenderer_ = SDL_CreateRenderer(menuWin_, nullptr);
  if (!menuRenderer_) {
    SDL_Log("menu renderer failed: %s", SDL_GetError());
    closeMenu();
    return;
  }
  SDL_SetRenderDrawBlendMode(menuRenderer_, SDL_BLENDMODE_BLEND);
  menuHover_ = -1;
  menuOpenedMs_ = SDL_GetTicks();
  mouseDown_ = false;
  SDL_ShowWindow(menuWin_);
}

void App::closeMenu() {
  if (menuRenderer_) SDL_DestroyRenderer(menuRenderer_);
  if (menuWin_) SDL_DestroyWindow(menuWin_);
  menuRenderer_ = nullptr;
  menuWin_ = nullptr;
  menuHover_ = -1;
}

int App::menuRowAt(float y) const {
  float top = float(kMenuPadPx);
  const auto items = menuItems();
  for (int i = 0; i < int(items.size()); ++i) {
    const float hgt = float(items[i].action == MenuAction::Separator ? kMenuSepPx : kMenuRowPx);
    if (y >= top && y < top + hgt) return items[i].action == MenuAction::Separator ? -1 : i;
    top += hgt;
  }
  return -1;
}

void App::handleMenuEvent(const SDL_Event& e) {
  switch (e.type) {
    case SDL_EVENT_MOUSE_MOTION:
      menuHover_ = menuRowAt(e.motion.y);
      break;
    case SDL_EVENT_WINDOW_MOUSE_LEAVE:
      menuHover_ = -1;
      break;
    case SDL_EVENT_MOUSE_BUTTON_UP: {
      const int row = menuRowAt(e.button.y);
      if (row >= 0) runMenuAction(menuItems()[size_t(row)].action);
      break;
    }
    default:
      break;
  }
}

void App::runMenuAction(MenuAction a) {
  switch (a) {
    // Settings stay open so the new value is visible; size re-anchors the menu.
    case MenuAction::Size: closeMenu(); cycleSize(); openMenu(); return;
    case MenuAction::Opacity: cycleOpacity(); return;
    case MenuAction::OnTop: toggleAlwaysOnTop(); return;
    case MenuAction::Hud: toggleHud(); return;
    case MenuAction::Sandbox: toggleSandbox(); return;
    default: break;
  }
  closeMenu();
  switch (a) {
    case MenuAction::Feed: feed(); break;
    case MenuAction::Focus: startFocus(25); break;
    case MenuAction::Species: cycleSpecies(); break;
    case MenuAction::Skin: cycleSkin(); break;
    case MenuAction::Hat: cycleAccessory(); break;
    case MenuAction::Expression: nextExpression(); break;
    case MenuAction::Hide: togglePetVisible(); break;
    case MenuAction::Quit: requestQuit(); break;
    default: break;
  }
}

void App::renderMenu() {
  SDL_Renderer* r = menuRenderer_;
  int w = 0, h = 0;
  SDL_GetWindowSize(menuWin_, &w, &h);
  SDL_SetRenderDrawColor(r, 34, 32, 46, 255);
  SDL_RenderClear(r);
  SDL_SetRenderDrawColor(r, 96, 90, 120, 255);
  const SDL_FRect border{0, 0, float(w), float(h)};
  SDL_RenderRect(r, &border);

  float top = float(kMenuPadPx);
  const auto items = menuItems();
  for (int i = 0; i < int(items.size()); ++i) {
    const MenuItem& it = items[size_t(i)];
    if (it.action == MenuAction::Separator) {
      SDL_SetRenderDrawColor(r, 70, 66, 90, 255);
      const SDL_FRect line{6, top + kMenuSepPx / 2, float(w - 12), 1};
      SDL_RenderFillRect(r, &line);
      top += kMenuSepPx;
      continue;
    }
    if (i == menuHover_) {
      SDL_SetRenderDrawColor(r, 124, 179, 66, 255);
      const SDL_FRect hl{2, top, float(w - 4), float(kMenuRowPx)};
      SDL_RenderFillRect(r, &hl);
    }
    const float ty = top + (kMenuRowPx - SDL_DEBUG_TEXT_FONT_CHARACTER_SIZE) / 2.0f;
    SDL_SetRenderDrawColor(r, 255, 255, 255, 255);
    SDL_RenderDebugText(r, 8, ty, it.label.c_str());
    if (!it.hint.empty()) {
      if (i == menuHover_) SDL_SetRenderDrawColor(r, 30, 40, 20, 255);
      else SDL_SetRenderDrawColor(r, 150, 146, 170, 255);
      const float hx = float(w - 8 - int(it.hint.size()) * SDL_DEBUG_TEXT_FONT_CHARACTER_SIZE);
      SDL_RenderDebugText(r, hx, ty, it.hint.c_str());
    }
    top += kMenuRowPx;
  }
  SDL_RenderPresent(r);
}

// ---------------------------------------------------------------------------
// Window settings

void App::applyWindowSettings() {
  SDL_SetWindowSize(window_, petPx(), petPx() + kHudPx);
  // Only touch opacity when it changes: on Windows it switches the window to a layered one.
  const float opacity = float(settings_.opacityPct) / 100.0f;
  if (SDL_GetWindowOpacity(window_) != opacity) SDL_SetWindowOpacity(window_, opacity);
  SDL_SetWindowAlwaysOnTop(window_, settings_.alwaysOnTop);
}

void App::saveSettings() {
  if (petVisible_ && SDL_GetWindowPosition(window_, &settings_.x, &settings_.y)) settings_.hasPosition = true;
  saveDesktopSettings(settings_);
}

void App::cycleSize() {
  const int n = int(std::size(kScales));
  settings_.scale = kScales[(scaleIndex(settings_.scale) + 1) % n];
  applyWindowSettings();
  saveSettings();
  toast(std::string("Size ") + kScaleNames[scaleIndex(settings_.scale)]);
}

void App::cycleOpacity() {
  const int n = int(std::size(kOpacities));
  settings_.opacityPct = kOpacities[(opacityIndex(settings_.opacityPct) + 1) % n];
  applyWindowSettings();
  saveSettings();
}

void App::toggleAlwaysOnTop() {
  settings_.alwaysOnTop = !settings_.alwaysOnTop;
  applyWindowSettings();
  saveSettings();
  toast(settings_.alwaysOnTop ? "Always on top" : "Normal window");
}

void App::toggleHud() {
  settings_.showHud = !settings_.showHud;
  saveSettings();
}

void App::togglePetVisible() {
  if (petVisible_) {
    if (!tray_) {
      toast("No tray: can't hide");
      return;
    }
    closeMenu();
    saveSettings();
    SDL_HideWindow(window_);
    petVisible_ = false;
    mouseDown_ = false;
  } else {
    SDL_ShowWindow(window_);
    SDL_RaiseWindow(window_);
    petVisible_ = true;
  }
}

// ---------------------------------------------------------------------------

void App::pumpGlobalInput() {
  if (!globalInput_) return;
  const Now n = now();
  // Cap per frame so a key-mashing burst still animates sensibly.
  uint32_t keys = global_input::takeKeyPresses();
  uint32_t clicks = global_input::takeMouseClicks();
  for (uint32_t i = 0; i < keys && i < 16; ++i) engine_.onInput({InputKind::KeyDown}, n);
  for (uint32_t i = 0; i < clicks && i < 16; ++i) engine_.onInput({InputKind::MouseClick}, n);
}

void App::drainGameEvents() {
  GameEvent ev;
  char buf[64];
  while (engine_.pollEvent(ev)) {
    switch (ev.kind) {
      case GameEventKind::LevelUp:
        std::snprintf(buf, sizeof(buf), "Level up! Lv.%u", unsigned(ev.value));
        toast(buf);
        break;
      case GameEventKind::AchievementUnlocked: {
        const auto& info = achievementInfo(static_cast<AchievementId>(ev.value));
        platform_services::unlockAchievement(info.apiName);
        toast(std::string("Achievement: ") + (info.apiName + 4));  // strip "ACH_"
        break;
      }
      case GameEventKind::FocusCompleted:
        std::snprintf(buf, sizeof(buf), "Focus done: %u min", unsigned(ev.value));
        toast(buf);
        break;
      case GameEventKind::BreakCompleted:
        toast("Break over");
        break;
      default:
        break;
    }
  }
}

void App::feed() {
  // Desktop quick-feed: eat the first food in the bag, buying a rice ball if empty.
  items::FoodId food = engine_.firstOwnedFood();
  if (food == items::FoodId::Count) {
    if (engine_.buyFood(items::FoodId::RiceBall) != ShopResult::Ok) {
      toast("No food, no coins");
      return;
    }
    food = items::FoodId::RiceBall;
  }
  switch (engine_.feed(now(), food)) {
    case FeedResult::Ok: break;
    case FeedResult::Full: toast("I'm full!"); break;
    case FeedResult::Cooldown: toast("Not hungry yet"); break;
    case FeedResult::NoFood: toast("No food"); break;
  }
}

void App::startFocus(uint32_t minutes) {
  if (engine_.focusPhase() != FocusPhase::Idle) {
    engine_.focusStop(now());
    toast("Focus stopped");
    return;
  }
  engine_.setFocusLength(static_cast<uint8_t>(minutes));
  engine_.focusStart(now());
  toast("Focus started");
}

void App::cycleSkin() {
  const int n = static_cast<int>(sprites::SkinId::Count);
  const int cur = static_cast<int>(engine_.state().outfit.skin);
  for (int i = 1; i <= n; ++i)
    if (engine_.equipSkin(static_cast<sprites::SkinId>((cur + i) % n))) break;
}

void App::cycleSpecies() {
  const int n = sprites::kSpeciesCount;
  const int cur = static_cast<int>(engine_.species());
  for (int i = 1; i <= n; ++i) {
    const auto sp = static_cast<sprites::SpeciesId>((cur + i) % n);
    if (engine_.equipSpecies(sp)) {
      toast(sprites::kSpecies[static_cast<int>(sp)].id);
      return;
    }
  }
}

void App::nextExpression() {
  static int next = 0;
  next = (next + 1) % sprites::kFrameCount;
  engine_.playExpression(static_cast<sprites::FrameId>(next), now());
  toast(sprites::kFrameNames[next]);
}

void App::toggleSandbox() {
  engine_.setSandbox(!engine_.sandbox());
  toast(engine_.sandbox() ? "Sandbox ON: unlimited coins" : "Sandbox OFF");
}

void App::cycleAccessory() {
  // Cycle through owned head accessories, then "none".
  const int n = static_cast<int>(sprites::OverlayId::Count);
  const auto head = static_cast<int>(sprites::Slot::Head);
  const int cur = static_cast<int>(engine_.state().outfit.slots[head]);
  for (int i = 1; i <= n; ++i) {
    const int next = (cur + i) % n;
    const auto id = static_cast<sprites::OverlayId>(next);
    if (next == 0) {  // none: take off the current one
      if (cur != 0) engine_.toggleAccessory(static_cast<sprites::OverlayId>(cur));
      return;
    }
    if (sprites::kOverlays[next].slot == sprites::Slot::Head && ownsAccessory(engine_.state(), id)) {
      engine_.toggleAccessory(id);
      return;
    }
  }
}

void App::toast(const std::string& text) {
  toast_ = text;
  toastUntilMs_ = SDL_GetTicks() + 3000;
}


void App::render() {
  SDL_SetRenderDrawColor(renderer_, 0, 0, 0, 0);  // fully transparent background
  SDL_RenderClear(renderer_);
  const Now n = now();
  SdlCanvas canvas(renderer_);
  const PetState& s = engine_.state();
  const int scale = settings_.scale;
  drawPet(canvas, engine_.frame(n), s.outfit, 0, 0, scale);
  const int food = engine_.eatingFood(n);
  if (food >= 0)
    drawFoodIcon(canvas, static_cast<items::FoodId>(food), 10 * scale, 9 * scale, std::max(1, scale * 2 / 5));
  if (settings_.showHud) drawHud();
  drawMenuButton();
  SDL_RenderPresent(renderer_);
}

void App::drawMenuButton() {
  // Small "hamburger" badge at the pet's bottom-right; faint until hovered.
  const SDL_FRect b = menuButtonRect();
  const bool active = hovering_ || menuWin_ != nullptr;
  SDL_SetRenderDrawColor(renderer_, 30, 28, 40, active ? 230 : 110);
  SDL_RenderFillRect(renderer_, &b);
  SDL_SetRenderDrawColor(renderer_, 255, 255, 255, active ? 255 : 150);
  for (int i = 0; i < 3; ++i) {
    const SDL_FRect line{b.x + 3, b.y + 3 + float(i) * 3, b.w - 6, 2};
    SDL_RenderFillRect(renderer_, &line);
  }
}

void App::drawHud() {
  const PetState& s = engine_.state();
  const int px = petPx();
  const float top = float(px);
  SDL_SetRenderDrawColor(renderer_, 30, 28, 40, 200);
  const SDL_FRect bg{0, top, float(px), float(kHudPx)};
  SDL_RenderFillRect(renderer_, &bg);

  char line[64];
  SDL_SetRenderDrawColor(renderer_, 255, 255, 255, 255);
  if (engine_.focusPhase() != FocusPhase::Idle) {
    const uint32_t left = engine_.focusRemaining(now());
    std::snprintf(line, sizeof(line), "%s %02u:%02u", engine_.focusPhase() == FocusPhase::Focus ? "Focus" : "Break",
                  unsigned(left / 60), unsigned(left % 60));
  } else {
    std::snprintf(line, sizeof(line), "Lv.%u  %u/%u", unsigned(s.level), unsigned(s.xp),
                  unsigned(xpToNextLevel(s.level)));
  }
  SDL_RenderDebugText(renderer_, 4, top + 4, line);

  if (SDL_GetTicks() < toastUntilMs_) {
    SDL_RenderDebugText(renderer_, 4, top + 16, toast_.c_str());
  } else {
    // XP bar + satiety bar
    const float w = float(px - 8);
    const float xpFrac = float(s.xp) / float(xpToNextLevel(s.level));
    SDL_SetRenderDrawColor(renderer_, 80, 80, 96, 255);
    SDL_FRect bar{4, top + 15, w, 3};
    SDL_RenderFillRect(renderer_, &bar);
    SDL_SetRenderDrawColor(renderer_, 124, 179, 66, 255);
    bar.w = w * xpFrac;
    SDL_RenderFillRect(renderer_, &bar);
    SDL_SetRenderDrawColor(renderer_, 80, 80, 96, 255);
    bar = SDL_FRect{4, top + 21, w, 3};
    SDL_RenderFillRect(renderer_, &bar);
    SDL_SetRenderDrawColor(renderer_, 242, 167, 181, 255);
    bar.w = w * float(s.satiety) / 100.0f;
    SDL_RenderFillRect(renderer_, &bar);
  }
}