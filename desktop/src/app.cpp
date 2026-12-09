#include "app.h"

#include <cstdio>
#include <ctime>

#include "global_input.h"
#include "platform_services.h"
#include "save_file.h"
#include "sdl_canvas.h"

using namespace pixelpetie;

namespace {
constexpr uint64_t kAutosaveMs = 30'000;
constexpr float kDragThreshold = 4.0f;

template <typename F>
void addTrayButton(SDL_TrayMenu* menu, const char* label, App* app, F fn) {
  SDL_TrayEntry* entry = SDL_InsertTrayEntryAt(menu, -1, label, SDL_TRAYENTRY_BUTTON);
  // Captureless lambda -> function pointer; the App* travels as userdata.
  SDL_SetTrayEntryCallback(entry, [](void* ud, SDL_TrayEntry*) { F{}(static_cast<App*>(ud)); }, app);
  (void)fn;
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
  const SDL_WindowFlags flags = SDL_WINDOW_TRANSPARENT | SDL_WINDOW_BORDERLESS |
                                SDL_WINDOW_ALWAYS_ON_TOP | SDL_WINDOW_UTILITY;
  if (!SDL_CreateWindowAndRenderer("PixelPetie", kPetPx, kPetPx + kHudPx, flags, &window_, &renderer_)) {
    SDL_Log("window creation failed: %s", SDL_GetError());
    return false;
  }
  SDL_SetRenderVSync(renderer_, 1);
  SDL_SetRenderDrawBlendMode(renderer_, SDL_BLENDMODE_BLEND);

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
  struct Feed { void operator()(App* a) const { a->feed(); } };
  struct Focus { void operator()(App* a) const { a->startFocus(25); } };
  struct Skin { void operator()(App* a) const { a->cycleSkin(); } };
  struct Acc { void operator()(App* a) const { a->cycleAccessory(); } };
  struct Species { void operator()(App* a) const { a->cycleSpecies(); } };
  struct Expr { void operator()(App* a) const { a->nextExpression(); } };
  struct Sandbox { void operator()(App* a) const { a->toggleSandbox(); } };
  struct Quit { void operator()(App* a) const { a->requestQuit(); } };
  addTrayButton(menu, "Feed (F)", this, Feed{});
  addTrayButton(menu, "Focus 25 min (P)", this, Focus{});
  addTrayButton(menu, "Next skin (S)", this, Skin{});
  addTrayButton(menu, "Next hat (A)", this, Acc{});
  addTrayButton(menu, "Next character (C)", this, Species{});
  addTrayButton(menu, "Next expression (E)", this, Expr{});
  addTrayButton(menu, "Toggle unlimited coins (U)", this, Sandbox{});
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

    const uint64_t t = SDL_GetTicks();
    if (engine_.dirty() && t - lastSaveMs_ > kAutosaveMs) {
      if (savePet(engine_.state())) engine_.markSaved();
      lastSaveMs_ = t;
    }
    render();
  }
}

void App::shutdown() {
  savePet(engine_.state());
  global_input::stop();
  platform_services::shutdown();
  if (tray_) SDL_DestroyTray(tray_);
  SDL_DestroyRenderer(renderer_);
  SDL_DestroyWindow(window_);
  SDL_Quit();
}

void App::handleEvent(const SDL_Event& e) {
  switch (e.type) {
    case SDL_EVENT_QUIT:
      running_ = false;
      break;
    case SDL_EVENT_KEY_DOWN:
      if (e.key.repeat) break;
      // Without a global hook, keys typed into our own window still count.
      if (!globalInput_) engine_.onInput({InputKind::KeyDown}, now());
      switch (e.key.key) {
        case SDLK_ESCAPE: running_ = false; break;
        case SDLK_F: feed(); break;
        case SDLK_P: startFocus(25); break;
        case SDLK_S: cycleSkin(); break;
        case SDLK_A: cycleAccessory(); break;
        case SDLK_C: cycleSpecies(); break;
        case SDLK_E: nextExpression(); break;
        case SDLK_U: toggleSandbox(); break;
        case SDLK_H: showHud_ = !showHud_; break;
        default: break;
      }
      break;
    case SDL_EVENT_MOUSE_BUTTON_DOWN:
      if (e.button.button == SDL_BUTTON_LEFT) {
        mouseDown_ = true;
        dragging_ = false;
        SDL_GetGlobalMouseState(&pressX_, &pressY_);
        SDL_GetWindowPosition(window_, &winStartX_, &winStartY_);
      }
      break;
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
        mouseDown_ = false;
      }
      break;
    default:
      break;
  }
}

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
  drawPet(canvas, engine_.frame(n), s.outfit, 0, 0, kScale);
  const int food = engine_.eatingFood(n);
  if (food >= 0) drawFoodIcon(canvas, static_cast<items::FoodId>(food), 10 * kScale, 9 * kScale, 4);
  if (showHud_) drawHud();
  SDL_RenderPresent(renderer_);
}

void App::drawHud() {
  const PetState& s = engine_.state();
  const float top = float(kPetPx);
  SDL_SetRenderDrawColor(renderer_, 30, 28, 40, 200);
  const SDL_FRect bg{0, top, float(kPetPx), float(kHudPx)};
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
    const float w = float(kPetPx - 8);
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
