#include "app.h"

#include <cstdio>
#include <ctime>

#include "global_input.h"
#include "menu_icons.h"
#include "platform_services.h"
#include "save_file.h"
#include "sdl_canvas.h"

#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#endif

using namespace pixelpetie;

namespace {
constexpr uint64_t kAutosaveMs = 30'000;
constexpr int kScales[] = {4, 6, 8, 10, 12, 14, 16};
constexpr int kOpacities[] = {30, 40, 50, 60, 70, 80, 90, 100};
constexpr uint8_t kFocusLengths[] = {15, 25, 30, 45, 60};
constexpr const char* kSlotNamesZh[] = {"头部", "脸部", "颈部", "背部"};

template <typename F>
SDL_TrayEntry* addTrayButton(SDL_TrayMenu* menu, const char* label, App* app, F) {
  SDL_TrayEntry* entry = SDL_InsertTrayEntryAt(menu, -1, label, SDL_TRAYENTRY_BUTTON);
  // Captureless lambda -> function pointer; the App* travels as userdata.
  SDL_SetTrayEntryCallback(entry, [](void* ud, SDL_TrayEntry*) { F{}(static_cast<App*>(ud)); }, app);
  return entry;
}

// Index of `v` in `arr` stepped by `dir` (wrapping); unknown values snap to the nearest entry.
template <typename T, size_t N>
T stepIn(const T (&arr)[N], T v, int dir) {
  int idx = -1;
  for (size_t i = 0; i < N; ++i)
    if (arr[i] == v) idx = int(i);
  if (idx < 0) {
    idx = 0;
    for (size_t i = 0; i < N; ++i)
      if (arr[i] <= v) idx = int(i);
  }
  return arr[(idx + dir + int(N)) % int(N)];
}

int wrap(int v, int n) { return ((v % n) + n) % n; }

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

#if defined(_WIN32)
// Ctrl+Alt+P shows / hides the pet from anywhere (RegisterHotKey posts WM_HOTKEY
// to the main thread's queue, which SDL pumps and lets us peek at).
constexpr int kHotkeyId = 0x5050;
bool g_hotkeyPressed = false;
bool SDLCALL windowsMessageHook(void*, MSG* msg) {
  if (msg->message == WM_HOTKEY && msg->wParam == kHotkeyId) g_hotkeyPressed = true;
  return true;
}
#endif

bool takeHotkey() {
#if defined(_WIN32)
  const bool pressed = g_hotkeyPressed;
  g_hotkeyPressed = false;
  return pressed;
#else
  return false;
#endif
}
}  // namespace

Now App::now() const {
  return Now{static_cast<uint32_t>(std::time(nullptr)), static_cast<uint32_t>(SDL_GetTicks())};
}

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

  SDL_WindowFlags flags = SDL_WINDOW_TRANSPARENT | SDL_WINDOW_BORDERLESS | SDL_WINDOW_UTILITY | SDL_WINDOW_HIDDEN;
  if (settings_.alwaysOnTop) flags |= SDL_WINDOW_ALWAYS_ON_TOP;
  if (!SDL_CreateWindowAndRenderer("PixelPetie", petPx(), petPx() + hudPx(), flags, &window_, &renderer_)) {
    SDL_Log("window creation failed: %s", SDL_GetError());
    return false;
  }
  SDL_SetRenderVSync(renderer_, 1);
  SDL_SetRenderDrawBlendMode(renderer_, SDL_BLENDMODE_BLEND);
  font_.create(renderer_);

  // Restore the last position if it is still on a connected display.
  if (settings_.hasPosition) {
    bool onScreen = false;
    int count = 0;
    SDL_DisplayID* displays = SDL_GetDisplays(&count);
    for (int i = 0; displays && i < count; ++i) {
      SDL_Rect b;
      const SDL_Point p{settings_.x + petPx() / 2, settings_.y + petPx() / 2};
      if (SDL_GetDisplayBounds(displays[i], &b) && SDL_PointInRect(&p, &b)) onScreen = true;
    }
    SDL_free(displays);
    if (onScreen) SDL_SetWindowPosition(window_, settings_.x, settings_.y);
  }

  PetState saved;
  if (loadPet(saved)) {
    engine_.load(saved, now());
  } else {
    engine_.hatch(now());
    toast("你好呀！");
  }

  platform_services::init();
  setInputReactions(settings_.inputReactions);
  createTray();
  if (!tray_) settings_.hidden = false;  // never strand the pet with no way back
  if (!settings_.hidden) SDL_ShowWindow(window_);
  updateTrayLabels();

  // Debug / screenshot aid: open the menu right away.
  if (const char* tab = SDL_getenv("PIXELPETIE_MENU_TAB")) menuTab_ = SDL_atoi(tab) % 5;
  if (SDL_getenv("PIXELPETIE_OPEN_MENU")) {
    openMenu();
    if (const char* shot = SDL_getenv("PIXELPETIE_MENU_SHOT")) menu_.requestScreenshot(shot);
  }

#if defined(_WIN32)
  SDL_SetWindowsMessageHook(windowsMessageHook, nullptr);
  if (!RegisterHotKey(nullptr, kHotkeyId, MOD_CONTROL | MOD_ALT | MOD_NOREPEAT, 'P'))
    SDL_Log("Ctrl+Alt+P hotkey unavailable (already used by another app)");
#endif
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
  struct Menu { void operator()(App* a) const { a->openMenu(); } };
  struct Show { void operator()(App* a) const { a->toggleHidden(); } };
  struct Feed { void operator()(App* a) const { a->feed(); } };
  struct Focus { void operator()(App* a) const { a->toggleFocus(); } };
  struct Species { void operator()(App* a) const { a->cycleSpecies(); } };
  struct Expr { void operator()(App* a) const { a->cycleExpression(); } };
  struct Sandbox { void operator()(App* a) const { a->toggleSandbox(); } };
  struct Quit { void operator()(App* a) const { a->requestQuit(); } };
  addTrayButton(menu, "打开宠物菜单", this, Menu{});
  trayShowEntry_ = addTrayButton(menu, "隐藏宠物", this, Show{});
  SDL_InsertTrayEntryAt(menu, -1, nullptr, 0);  // separator
  addTrayButton(menu, "喂食 (F)", this, Feed{});
  addTrayButton(menu, "开始/停止专注 (P)", this, Focus{});
  addTrayButton(menu, "换角色 (C)", this, Species{});
  addTrayButton(menu, "下一个表情 (E)", this, Expr{});
  traySandboxEntry_ = addTrayButton(menu, "无限金币", this, Sandbox{});
  SDL_InsertTrayEntryAt(menu, -1, nullptr, 0);
  addTrayButton(menu, "退出 PixelPetie", this, Quit{});
}

void App::updateTrayLabels() {
  if (trayShowEntry_)
    SDL_SetTrayEntryLabel(trayShowEntry_, settings_.hidden ? "显示宠物 (Ctrl+Alt+P)" : "隐藏宠物 (Ctrl+Alt+P)");
  if (traySandboxEntry_)
    SDL_SetTrayEntryLabel(traySandboxEntry_, engine_.sandbox() ? "无限金币：开 (U)" : "无限金币：关 (U)");
}

void App::run() {
  while (running_) {
    SDL_Event e;
    while (SDL_PollEvent(&e)) handleEvent(e);
    if (takeHotkey()) toggleHidden();
    pumpGlobalInput();
    tickPointer();
    syncWorld();
    engine_.update(now());
    drainGameEvents();
    platform_services::runCallbacks();

    if (menu_.isOpen()) {
      int wx = 0, wy = 0;
      SDL_GetWindowPosition(window_, &wx, &wy);
      SDL_FRect keep = menuButtonRect();
      keep.x += float(wx);
      keep.y += float(wy);
      menu_.closeOnOutsideClick(keep);
    }
    if (menu_.isOpen()) menu_.setItems(buildMenu());

    const uint64_t t = SDL_GetTicks();
    if (engine_.dirty() && t - lastSaveMs_ > kAutosaveMs) {
      if (savePet(engine_.state())) engine_.markSaved();
      lastSaveMs_ = t;
    }
    if (settingsDirty_) persistSettings();
    render();
    menu_.render();
    if (settings_.hidden && !menu_.isOpen()) SDL_Delay(30);  // nothing visible: idle gently
  }
}

void App::shutdown() {
  savePet(engine_.state());
  if (!settings_.hidden) rememberPosition();
  saveDesktopSettings(settings_);
#if defined(_WIN32)
  UnregisterHotKey(nullptr, kHotkeyId);
#endif
  menu_.close();
  global_input::stop();
  platform_services::shutdown();
  if (tray_) SDL_DestroyTray(tray_);
  font_.destroy();
  SDL_DestroyRenderer(renderer_);
  SDL_DestroyWindow(window_);
  SDL_Quit();
}

SDL_FRect App::menuButtonRect() const {
  const float x = float(petPx() - kButtonPx - 2);
  const float y = float(petPx() - kButtonPx - 2);
  return SDL_FRect{x, y, float(kButtonPx), float(kButtonPx)};
}

void App::handleEvent(const SDL_Event& e) {
  if (menu_.handleEvent(e)) return;
  switch (e.type) {
    case SDL_EVENT_QUIT:
      running_ = false;
      break;
    case SDL_EVENT_KEY_DOWN:
      if (e.key.repeat) break;
      // Without a global hook, keys typed into our own window still count.
      if (!globalInput_ && settings_.inputReactions) engine_.onInput({InputKind::KeyDown}, now());
      switch (e.key.key) {
        case SDLK_ESCAPE: running_ = false; break;
        case SDLK_M: openMenu(); break;
        case SDLK_F: feed(); break;
        case SDLK_P: toggleFocus(); break;
        case SDLK_S: cycleSkin(); break;
        case SDLK_A: cycleAccessory(sprites::Slot::Head); break;
        case SDLK_C: cycleSpecies(); break;
        case SDLK_E: cycleExpression(); break;
        case SDLK_U: toggleSandbox(); break;
        case SDLK_H:
          settings_.showHud = !settings_.showHud;
          applyWindowSize();
          break;
        default: break;
      }
      break;
    case SDL_EVENT_MOUSE_BUTTON_DOWN:
      if (e.button.button == SDL_BUTTON_RIGHT) {
        openMenu();  // right-click anywhere on the pet also opens the menu
        break;
      }
      handlePointerEvent(e);
      break;
    default:
      handlePointerEvent(e);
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
  char buf[96];
  while (engine_.pollEvent(ev)) {
    switch (ev.kind) {
      case GameEventKind::LevelUp:
        std::snprintf(buf, sizeof(buf), "升级啦！Lv.%u", unsigned(ev.value));
        toast(buf);
        break;
      case GameEventKind::AchievementUnlocked: {
        const auto& info = achievementInfo(static_cast<AchievementId>(ev.value));
        platform_services::unlockAchievement(info.apiName);
        toast(std::string("成就：") + (info.apiName + 4));  // strip "ACH_"
        break;
      }
      case GameEventKind::FocusCompleted:
        std::snprintf(buf, sizeof(buf), "专注完成 %u 分钟", unsigned(ev.value));
        toast(buf);
        break;
      case GameEventKind::BreakCompleted:
        toast("休息结束");
        break;
      case GameEventKind::Say:
        formatLine(static_cast<LineId>(ev.value & 0xFF), ev.value >> 8, buf, sizeof(buf));
        if (SDL_getenv("PIXELPETIE_DEBUG_GESTURES")) SDL_Log("say: %s", buf);
        say(buf);
        break;
      default:
        break;
    }
  }
}

// ------------------------------------------------------------------ actions
void App::feed() {
  auto food = static_cast<items::FoodId>(foodSel_);
  const bool have = engine_.sandbox() || engine_.state().food[foodSel_] > 0;
  if (!have) {
    // Buy the chosen food if possible, otherwise fall back to whatever is in the bag.
    if (engine_.buyFood(food) != ShopResult::Ok) {
      food = engine_.firstOwnedFood();
      if (food == items::FoodId::Count) {
        if (engine_.buyFood(items::FoodId::RiceBall) != ShopResult::Ok) {
          toast("没吃的也没钱了");
          return;
        }
        food = items::FoodId::RiceBall;
      }
    }
  }
  switch (engine_.feed(now(), food)) {
    case FeedResult::Ok: toast(std::string("吃") + items::kFoods[static_cast<int>(food)].nameZh); break;
    case FeedResult::Full: toast("吃不下啦！"); break;
    case FeedResult::Cooldown: toast("还不饿"); break;
    case FeedResult::NoFood: toast("没有吃的"); break;
  }
}

void App::toggleFocus() {
  if (engine_.focusPhase() != FocusPhase::Idle) {
    engine_.focusStop(now());
    toast("专注已停止");
    return;
  }
  engine_.focusStart(now());
  char buf[48];
  std::snprintf(buf, sizeof(buf), "专注 %u 分钟", unsigned(engine_.state().focusLengthMin));
  toast(buf);
}

void App::cycleSkin(int dir) {
  // Cycles the owned skins of the current species.
  const auto& sp = sprites::kSpecies[static_cast<int>(engine_.species())];
  const int first = static_cast<int>(sp.firstSkin);
  const int cur = static_cast<int>(engine_.state().outfit.skin) - first;
  for (int i = 1; i <= sp.skinCount; ++i) {
    const auto k = static_cast<sprites::SkinId>(first + wrap(cur + dir * i, sp.skinCount));
    if (ownsSkin(engine_.state(), k) && engine_.equipSkin(k)) return;
  }
}

void App::cycleSpecies(int dir) {
  const int n = sprites::kSpeciesCount;
  const int cur = static_cast<int>(engine_.species());
  for (int i = 1; i <= n; ++i) {
    const auto sp = static_cast<sprites::SpeciesId>(wrap(cur + dir * i, n));
    if (engine_.equipSpecies(sp)) {
      toast(sprites::kSpecies[static_cast<int>(sp)].nameZh);
      return;
    }
  }
}

void App::cycleExpression(int dir) {
  expression_ = wrap(expression_ + dir, sprites::kFrameCount);
  engine_.playExpression(static_cast<sprites::FrameId>(expression_), now());
  toast(sprites::kFrameNamesZh[expression_]);
}

void App::toggleSandbox() {
  engine_.setSandbox(!engine_.sandbox());
  toast(engine_.sandbox() ? "无限金币：开" : "无限金币：关");
  updateTrayLabels();
}

void App::cycleAccessory(sprites::Slot slot, int dir) {
  // Steps through "none" + owned accessories of one slot.
  const int n = sprites::kOverlayCount;
  const int cur = static_cast<int>(engine_.state().outfit.slots[static_cast<int>(slot)]);
  for (int i = 1; i <= n; ++i) {
    const int next = wrap(cur + dir * i, n);
    if (next == 0) {  // none: take off the current one
      if (cur != 0) engine_.toggleAccessory(static_cast<sprites::OverlayId>(cur));
      return;
    }
    const auto id = static_cast<sprites::OverlayId>(next);
    if (sprites::kOverlays[next].slot == slot && ownsAccessory(engine_.state(), id)) {
      engine_.toggleAccessory(id);
      return;
    }
  }
}

void App::setHidden(bool hidden) {
  if (!hidden) {
    settings_.hidden = false;
    SDL_ShowWindow(window_);
    SDL_RaiseWindow(window_);
  } else if (tray_) {
    rememberPosition();
    menu_.close();
    settings_.hidden = true;
    SDL_HideWindow(window_);
  } else {
    toast("没有托盘，不能隐藏");
  }
  settingsDirty_ = true;
  updateTrayLabels();
}

void App::openMenu() {
  if (settings_.hidden) setHidden(false);
  if (menu_.isOpen()) {
    menu_.close();
    return;
  }
  int wx = 0, wy = 0;
  SDL_GetWindowPosition(window_, &wx, &wy);
  const SDL_FRect btn = menuButtonRect();
  menu_.open(window_, buildMenu(), wx + int(btn.x + btn.w) + 4, wy + int(btn.y));
}

// ------------------------------------------------------------------ settings
void App::applyWindowSize() {
  SDL_SetWindowSize(window_, petPx(), petPx() + hudPx());
  settingsDirty_ = true;
}

void App::applySettings() {
  SDL_SetWindowAlwaysOnTop(window_, settings_.alwaysOnTop);
  applyWindowSize();
}

void App::setInputReactions(bool on) {
  settings_.inputReactions = on;
  if (on && !globalInput_) {
    globalInput_ = global_input::start();
    SDL_Log("%s", global_input::status());
  } else if (!on && globalInput_) {
    global_input::stop();
    globalInput_ = false;
  }
  settingsDirty_ = true;
}

void App::rememberPosition() {
  SDL_GetWindowPosition(window_, &settings_.x, &settings_.y);
  settings_.hasPosition = true;
  settingsDirty_ = true;
}

void App::persistSettings() {
  saveDesktopSettings(settings_);
  settingsDirty_ = false;
}

void App::resetPosition() {
  SDL_SetWindowPosition(window_, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED);
  rememberPosition();
}

std::vector<MenuItem> App::buildMenu() {
  using K = MenuItem::Kind;
  using IconFn = std::function<void(SDL_Renderer*, float, float)>;
  const PetState& s = engine_.state();
  std::vector<MenuItem> m;
  char buf[96];
  auto ico = [](menu_icons::Id id) -> IconFn {
    return [id](SDL_Renderer* r, float x, float y) { menu_icons::draw(r, id, x, y); };
  };
  auto bubbleIco = [](Bubble b) -> IconFn {
    return [b](SDL_Renderer* r, float x, float y) {
      // On a tiny paper badge, like the bubbles over the pet's head.
      SDL_SetRenderDrawColor(r, 255, 252, 250, 255);
      const SDL_FRect h{x + 1, y, 14, 16}, v{x, y + 1, 16, 14};
      SDL_RenderFillRect(r, &h);
      SDL_RenderFillRect(r, &v);
      SdlCanvas c(r);
      drawBubbleIcon(c, b, int(x) + 1, int(y) + 1, 2);
    };
  };
  // The pet itself as a 16x16 icon (sprites are 16x16), optionally in one accessory only.
  auto petIco = [this](bool fullOutfit, int slot = -1) -> IconFn {
    Outfit o = engine_.state().outfit;
    if (!fullOutfit)
      for (int i = 0; i < kOutfitSlots; ++i)
        if (i != slot) o.slots[i] = sprites::OverlayId::None;
    return [o](SDL_Renderer* r, float x, float y) {
      SdlCanvas c(r);
      drawPet(c, sprites::FrameId::IdleOpen, o, int(x), int(y), 1);
    };
  };
  auto item = [](K kind, const char* label, std::string value, bool on, bool closes, std::function<void(int)> act) {
    MenuItem it;
    it.kind = kind;
    it.label = label;
    it.value = std::move(value);
    it.on = on;
    it.closes = closes;
    it.act = std::move(act);
    return it;
  };
  auto section = [&](const char* label, IconFn icon) {
    MenuItem it = item(K::Section, label, "", false, false, nullptr);
    it.icon = std::move(icon);
    m.push_back(std::move(it));
  };
  auto toggle = [&](const char* label, bool on, IconFn icon, std::function<void(int)> act) {
    MenuItem it = item(K::Toggle, label, "", on, false, std::move(act));
    it.icon = std::move(icon);
    m.push_back(std::move(it));
  };
  auto choice = [&](const char* label, std::string value, IconFn icon, std::function<void(int)> act,
                    IconFn valueIcon = nullptr) {
    MenuItem it = item(K::Choice, label, std::move(value), false, false, std::move(act));
    it.icon = std::move(icon);
    it.valueIcon = std::move(valueIcon);
    m.push_back(std::move(it));
  };
  auto action = [&](const char* label, std::string value, bool closes, IconFn icon, std::function<void(int)> act) {
    MenuItem it = item(K::Action, label, std::move(value), false, closes, std::move(act));
    it.icon = std::move(icon);
    m.push_back(std::move(it));
  };

  // Header card: live portrait, mood, affection, weather.
  {
    MenuItem card = item(K::Card, "", "", false, false, nullptr);
    card.height = 84;
    card.draw = [this](SDL_Renderer* r, const SDL_FRect& a, const pixel_font::Atlas& f) { drawTitleCard(r, a, f); };
    m.push_back(std::move(card));
  }
  {
    MenuItem tabs = item(K::Tabs, "", "", false, false, [this](int t) { menuTab_ = t; });
    tabs.tabs = {"互动", "陪伴", "形象", "窗口", "其他"};
    tabs.tabSel = menuTab_;
    tabs.tabIcon = [](SDL_Renderer* r, int t, float x, float y) {
      static constexpr menu_icons::Id kTabIcons[] = {menu_icons::kFeed, menu_icons::kNone, menu_icons::kPaw,
                                                     menu_icons::kWindow, menu_icons::kSparkle};
      if (t == 1) {  // 陪伴: a heart
        SdlCanvas c(r);
        drawBubbleIcon(c, Bubble::Heart, int(x) + 1, int(y) + 1, 2);
      } else {
        menu_icons::draw(r, kTabIcons[t], x, y);
      }
    };
    m.push_back(std::move(tabs));
  }
  (void)section;

  if (menuTab_ == 0) {
  const auto& food = items::kFoods[foodSel_];
  if (engine_.sandbox()) std::snprintf(buf, sizeof(buf), "%s ×无限", food.nameZh);
  else std::snprintf(buf, sizeof(buf), "%s ×%u", food.nameZh, unsigned(s.food[foodSel_]));
  const int fsel = foodSel_;
  choice("食物", buf, ico(menu_icons::kFeed), [this](int d) { foodSel_ = wrap(foodSel_ + d, kFoodCount); },
         [fsel](SDL_Renderer* r, float x, float y) {
           SdlCanvas c(r);
           drawFoodIcon(c, static_cast<items::FoodId>(fsel), int(x), int(y), 2);
         });
  action("喂食", "F", false, ico(menu_icons::kFeed), [this](int) { feed(); });
  if (engine_.focusPhase() == FocusPhase::Idle) {
    std::snprintf(buf, sizeof(buf), "%u 分钟", unsigned(s.focusLengthMin));
    action("开始专注", "P", false, ico(menu_icons::kFocus), [this](int) { toggleFocus(); });
    choice("专注时长", buf, ico(menu_icons::kTimer), [this](int d) {
      engine_.setFocusLength(stepIn(kFocusLengths, engine_.state().focusLengthMin, d));
    });
  } else {
    const uint32_t left = engine_.focusRemaining(now());
    std::snprintf(buf, sizeof(buf), "%02u:%02u", unsigned(left / 60), unsigned(left % 60));
    action("停止专注", buf, false, ico(menu_icons::kFocus), [this](int) { toggleFocus(); });
  }
  choice("表情", sprites::kFrameNamesZh[expression_], ico(menu_icons::kEmote), [this](int d) { cycleExpression(d); });
  }

  if (menuTab_ == 1) {
  toggle("视线跟随鼠标", settings_.gazeFollow, ico(menu_icons::kEye), [this](int) {
    settings_.gazeFollow = !settings_.gazeFollow;
    settingsDirty_ = true;
  });
  toggle("甩动与反弹", settings_.fling, ico(menu_icons::kFling), [this](int) {
    settings_.fling = !settings_.fling;
    settingsDirty_ = true;
    if (settings_.fling) toast("拖着宠物快速松手试试");
  });
  toggle("小跟班（跟着鼠标走）", settings_.followCursor, ico(menu_icons::kFollow), [this](int) {
    settings_.followCursor = !settings_.followCursor;
    settingsDirty_ = true;
  });
  toggle("头顶小气泡", settings_.bubbles, bubbleIco(Bubble::Dots), [this](int) {
    settings_.bubbles = !settings_.bubbles;
    settingsDirty_ = true;
  });
  toggle("休息 / 睡觉提醒", settings_.reminders, bubbleIco(Bubble::Exclaim), [this](int) {
    settings_.reminders = !settings_.reminders;
    settingsDirty_ = true;
  });
  toggle("勿扰模式", settings_.doNotDisturb, bubbleIco(Bubble::Zzz), [this](int) {
    settings_.doNotDisturb = !settings_.doNotDisturb;
    if (settings_.doNotDisturb) sayQueue_.clear();
    settingsDirty_ = true;
  });
  {
    const WorldInfo w = engine_.world();
    Bubble wb = Bubble::Sun;
    if (w.weather == WeatherKind::Rain || w.weather == WeatherKind::Storm) wb = Bubble::Rain;
    else if (w.weather == WeatherKind::Snow) wb = Bubble::Snow;
    else if (w.weather == WeatherKind::Cloudy || w.weather == WeatherKind::Fog) wb = Bubble::Dots;
    choice("天气", weather::modeNameZh(settings_.weatherMode), bubbleIco(wb), [this](int d) {
      settings_.weatherMode = wrap(settings_.weatherMode + d, weather::kModeCount);
      lastWorldSyncMs_ = 0;
      settingsDirty_ = true;
    });
    if (settings_.weatherMode == weather::kLive) {
      const int city = settings_.weatherCity < weather::kCityCount ? settings_.weatherCity : 0;
      const char* st = weather_.statusZh();
      std::snprintf(buf, sizeof(buf), "%s%s%s", weather::kCities[city].nameZh, *st ? " · " : "", st);
      choice("城市", buf, ico(menu_icons::kCity), [this](int d) {
        settings_.weatherCity = wrap(settings_.weatherCity + d, weather::kCityCount);
        lastWorldSyncMs_ = 0;
        settingsDirty_ = true;
      });
    }
  }
  }

  if (menuTab_ == 2) {
  choice("角色", sprites::kSpecies[static_cast<int>(engine_.species())].nameZh, ico(menu_icons::kPaw),
         [this](int d) { cycleSpecies(d); }, petIco(false));
  choice("皮肤", sprites::kSkins[static_cast<int>(s.outfit.skin)].nameZh, ico(menu_icons::kSkin),
         [this](int d) { cycleSkin(d); }, petIco(false));
  static constexpr menu_icons::Id kSlotIcons[] = {menu_icons::kHat, menu_icons::kGlasses, menu_icons::kScarf,
                                                  menu_icons::kWing};
  for (int slot = 0; slot < static_cast<int>(sprites::Slot::Count); ++slot) {
    const int cur = static_cast<int>(s.outfit.slots[slot]);
    choice(kSlotNamesZh[slot], cur ? sprites::kOverlays[cur].nameZh : "无", ico(kSlotIcons[slot]),
           [this, slot](int d) { cycleAccessory(static_cast<sprites::Slot>(slot), d); },
           cur ? petIco(false, slot) : nullptr);
  }
  }

  if (menuTab_ == 3) {
  std::snprintf(buf, sizeof(buf), "%d 倍", settings_.scale);
  choice("大小", buf, ico(menu_icons::kSize), [this](int d) {
    settings_.scale = stepIn(kScales, settings_.scale, d);
    applyWindowSize();
  });
  std::snprintf(buf, sizeof(buf), "%d%%", settings_.opacity);
  choice("不透明度", buf, ico(menu_icons::kOpacity), [this](int d) {
    settings_.opacity = stepIn(kOpacities, settings_.opacity, d);
    settingsDirty_ = true;
  });
  toggle("总在最前", settings_.alwaysOnTop, ico(menu_icons::kPin), [this](int) {
    settings_.alwaysOnTop = !settings_.alwaysOnTop;
    applySettings();
  });
  toggle("状态栏", settings_.showHud, ico(menu_icons::kHud), [this](int) {
    settings_.showHud = !settings_.showHud;
    applyWindowSize();
  });
  toggle("右下角菜单按钮", settings_.showMenuButton, ico(menu_icons::kButton), [this](int) {
    settings_.showMenuButton = !settings_.showMenuButton;
    settingsDirty_ = true;
    if (!settings_.showMenuButton) toast("右键宠物也能打开菜单");
  });
  toggle("锁定位置", settings_.lockPosition, ico(menu_icons::kLock), [this](int) {
    settings_.lockPosition = !settings_.lockPosition;
    settingsDirty_ = true;
  });
  action("回到屏幕中间", "", false, ico(menu_icons::kCenter), [this](int) { resetPosition(); });
  }

  if (menuTab_ == 4) {
  toggle("键鼠互动", settings_.inputReactions, ico(menu_icons::kKeyboard),
         [this](int) { setInputReactions(!settings_.inputReactions); });
  toggle("无限金币（测试）", engine_.sandbox(), bubbleIco(Bubble::Coin), [this](int) { toggleSandbox(); });
  action("隐藏宠物", tray_ ? "Ctrl+Alt+P" : "", true, ico(menu_icons::kEye), [this](int) { setHidden(true); });
  action("退出 PixelPetie", "Esc", true, ico(menu_icons::kExit), [this](int) { requestQuit(); });
  }
  return m;
}

void App::drawTitleCard(SDL_Renderer* r, const SDL_FRect& a, const pixel_font::Atlas& font) {
  const Now n = now();
  const PetState& s = engine_.state();
  auto fillc = [r](float x, float y, float w, float h, SDL_Color c) {
    SDL_SetRenderDrawColor(r, c.r, c.g, c.b, c.a);
    const SDL_FRect f{x, y, w, h};
    SDL_RenderFillRect(r, &f);
  };
  fillc(a.x, a.y, a.w, a.h, SDL_Color{58, 48, 74, 255});
  // Portrait frame: 16x16 sprite at 4x inside a soft "window" tinted by the time of day.
  const float px = a.x + 8, py = a.y + 6, ps = 72;
  fillc(px - 2, py, ps + 4, ps, SDL_Color{242, 167, 181, 255});
  fillc(px, py - 2, ps, ps + 4, SDL_Color{242, 167, 181, 255});
  const LocalDate d = localDate(n.sec, engine_.rules().utcOffsetSeconds);
  const bool night = d.hour >= 19 || d.hour < 6;
  fillc(px, py, ps, ps, night ? SDL_Color{44, 52, 96, 255} : SDL_Color{196, 226, 246, 255});
  fillc(px, py + ps - 12, ps, 12, night ? SDL_Color{60, 70, 80, 255} : SDL_Color{168, 210, 140, 255});
  SdlCanvas c(r);
  drawPet(c, engine_.frame(n), s.outfit, int(px + 4), int(py + 4), 4);
  drawBubble(c, engine_.bubble(n), int(px + ps - 22), int(py + 1), 2);

  // Text column (uses the menu's own font atlas, bound to this renderer).
  const pixel_font::Atlas* f = &font;
  const float tx = px + ps + 10;
  char buf[96];
  const SDL_Color white{246, 242, 255, 255}, pink{255, 196, 206, 255}, dim{176, 166, 206, 255};
  f->draw(tx, a.y + 4, s.name[0] ? s.name : "PixelPetie", white);
  if (engine_.sandbox()) std::snprintf(buf, sizeof(buf), "Lv.%u · 金币 无限", unsigned(s.level));
  else std::snprintf(buf, sizeof(buf), "Lv.%u · 金币 %u", unsigned(s.level), unsigned(s.coins));
  f->draw(tx + float(pixel_font::textWidth(s.name[0] ? s.name : "PixelPetie")) + 8, a.y + 4, buf, dim);

  const char* reason = moodReasonZh(engine_.moodReason());
  std::snprintf(buf, sizeof(buf), "心情 %s%s%s", moodNameZh(engine_.mood()), *reason ? "·" : "", reason);
  f->draw(tx, a.y + 23, buf, pink);

  // Affection: five little hearts + tier name.
  const uint8_t tier = affectionTier(s.affection);
  for (int i = 0; i < 5; ++i) {
    if (i < tier || (i == 0 && tier == 0)) drawBubbleIcon(c, Bubble::Heart, int(tx) + i * 14, int(a.y) + 44, 2);
    else fillc(tx + float(i * 14) + 2, a.y + 48, 10, 6, SDL_Color{90, 86, 104, 255});
  }
  std::snprintf(buf, sizeof(buf), "%s %u", affectionTierNameZh(tier), unsigned(s.affection));
  f->draw(tx + 74, a.y + 42, buf, dim);

  // Weather / work today.
  const WorldInfo w = engine_.world();
  const uint16_t worked = engine_.workMinutesToday(n);
  if (w.weather != WeatherKind::Unknown && w.temperatureC != kNoTemperature)
    std::snprintf(buf, sizeof(buf), "%s %d°C · 已忙 %u:%02u", weatherNameZh(w.weather), int(w.temperatureC),
                  unsigned(worked / 60), unsigned(worked % 60));
  else if (w.weather != WeatherKind::Unknown)
    std::snprintf(buf, sizeof(buf), "%s · 已忙 %u:%02u", weatherNameZh(w.weather), unsigned(worked / 60),
                  unsigned(worked % 60));
  else
    std::snprintf(buf, sizeof(buf), "今天已忙 %u 小时 %u 分", unsigned(worked / 60), unsigned(worked % 60));
  f->draw(tx, a.y + 62, buf, dim);
}

// ------------------------------------------------------------------ drawing
void App::toast(const std::string& text) {
  toast_ = text;
  toastUntilMs_ = SDL_GetTicks() + 3000;
}

void App::say(const std::string& text) {
  if (settings_.doNotDisturb) return;
  if (sayQueue_.size() >= 4) sayQueue_.pop_front();
  sayQueue_.push_back(text);
}

void App::render() {
  if (settings_.hidden) return;
  SDL_SetRenderDrawColor(renderer_, 0, 0, 0, 0);  // fully transparent background
  SDL_RenderClear(renderer_);
  const Now n = now();
  const uint8_t alpha = static_cast<uint8_t>(settings_.opacity * 255 / 100);
  SdlCanvas canvas(renderer_, alpha);
  const PetState& s = engine_.state();
  const int scale = settings_.scale;
  drawPet(canvas, engine_.frame(n), s.outfit, 0, 0, scale);
  const int food = engine_.eatingFood(n);
  if (food >= 0) drawFoodIcon(canvas, static_cast<items::FoodId>(food), 10 * scale, 9 * scale, scale * 2 / 5);
  if (settings_.bubbles) {
    const int bs = scale * 2 / 5 > 0 ? scale * 2 / 5 : 1;
    drawBubble(canvas, engine_.bubble(n), petPx() - 11 * bs, bs / 2, bs);
  }
  if (settings_.showHud) drawHud();
  drawMenuButton();
  if (const char* shot = SDL_getenv("PIXELPETIE_PET_SHOT")) {  // debug / screenshot aid
    static int frames = 0;
    if (++frames == 30) {
      if (SDL_Surface* surf = SDL_RenderReadPixels(renderer_, nullptr)) {
        SDL_SaveBMP(surf, shot);
        SDL_DestroySurface(surf);
      }
    }
  }
  SDL_RenderPresent(renderer_);
}

void App::drawMenuButton() {
  if (!settings_.showMenuButton) return;
  // Faint until the mouse is over the pet, like BongoCat's corner button.
  float mx = 0, my = 0;
  SDL_GetMouseState(&mx, &my);
  const bool overWindow = SDL_GetMouseFocus() == window_;
  const SDL_FRect r = menuButtonRect();
  const SDL_FPoint p{mx, my};
  const bool overButton = overWindow && SDL_PointInRectFloat(&p, &r);
  const uint8_t a = menu_.isOpen() || overButton ? 255 : (overWindow ? 200 : 90);

  // Pixel-art rounded square with a three-line "menu" glyph.
  SDL_SetRenderDrawColor(renderer_, 58, 48, 74, a);
  SDL_FRect body{r.x + 1, r.y, r.w - 2, r.h};
  SDL_RenderFillRect(renderer_, &body);
  body = SDL_FRect{r.x, r.y + 1, r.w, r.h - 2};
  SDL_RenderFillRect(renderer_, &body);
  if (overButton || menu_.isOpen()) SDL_SetRenderDrawColor(renderer_, 255, 196, 206, a);
  else SDL_SetRenderDrawColor(renderer_, 242, 167, 181, a);
  for (int i = 0; i < 3; ++i) {
    const SDL_FRect line{r.x + 4, r.y + 4 + float(i) * 4, r.w - 8, 2};
    SDL_RenderFillRect(renderer_, &line);
  }
}

void App::drawHud() {
  const PetState& s = engine_.state();
  const float top = float(petPx());
  const float w = float(petPx());
  SDL_SetRenderDrawColor(renderer_, 30, 28, 40, 210);
  const SDL_FRect bg{0, top, w, float(kHudPx)};
  SDL_RenderFillRect(renderer_, &bg);

  char line[64];
  if (engine_.focusPhase() != FocusPhase::Idle) {
    const uint32_t left = engine_.focusRemaining(now());
    std::snprintf(line, sizeof(line), "%s %02u:%02u", engine_.focusPhase() == FocusPhase::Focus ? "专注" : "休息",
                  unsigned(left / 60), unsigned(left % 60));
  } else {
    std::snprintf(line, sizeof(line), "Lv.%u %u/%u", unsigned(s.level), unsigned(s.xp),
                  unsigned(xpToNextLevel(s.level)));
  }
  font_.draw(4, top + 1, line, SDL_Color{255, 255, 255, 255});
  drawMoodChip(w - 18, top + 2);

  if (SDL_GetTicks() >= toastUntilMs_ && !sayQueue_.empty()) {
    toast(sayQueue_.front());
    sayQueue_.pop_front();
  }
  if (SDL_GetTicks() < toastUntilMs_) {
    font_.draw(4, top + 18, toast_.c_str(), SDL_Color{255, 196, 206, 255});
  } else {
    // XP bar + satiety bar
    const float bw = w - 8;
    const float xpFrac = float(s.xp) / float(xpToNextLevel(s.level));
    SDL_SetRenderDrawColor(renderer_, 80, 80, 96, 255);
    SDL_FRect bar{4, top + 21, bw, 4};
    SDL_RenderFillRect(renderer_, &bar);
    SDL_SetRenderDrawColor(renderer_, 124, 179, 66, 255);
    bar.w = bw * xpFrac;
    SDL_RenderFillRect(renderer_, &bar);
    SDL_SetRenderDrawColor(renderer_, 80, 80, 96, 255);
    bar = SDL_FRect{4, top + 28, bw, 4};
    SDL_RenderFillRect(renderer_, &bar);
    SDL_SetRenderDrawColor(renderer_, 242, 167, 181, 255);
    bar.w = bw * float(s.satiety) / 100.0f;
    SDL_RenderFillRect(renderer_, &bar);
  }
}

void App::drawMoodChip(float x, float y) {
  // Mood at a glance: the mood's bubble icon in a little frame at the HUD's right.
  Bubble b = moodBubble(engine_.mood());
  if (b == Bubble::None) b = engine_.mood() == Mood::Focused ? Bubble::Star : Bubble::Heart;
  SDL_SetRenderDrawColor(renderer_, 58, 48, 74, 255);
  const SDL_FRect bg{x - 1, y - 1, 16, 16};
  SDL_RenderFillRect(renderer_, &bg);
  SdlCanvas c(renderer_);
  drawBubbleIcon(c, b, int(x), int(y), 2, static_cast<uint8_t>(engine_.favoriteFood()));
}
