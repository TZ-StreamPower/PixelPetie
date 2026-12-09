#pragma once
#include <SDL3/SDL.h>

#include <string>
#include <vector>

#include "pixelpetie/pixelpetie.h"
#include "save_file.h"

class App {
 public:
  bool init();
  void run();
  void shutdown();

  // Actions shared by keyboard shortcuts, the pet's menu button and the tray menu.
  void feed();
  void startFocus(uint32_t minutes);
  void cycleSkin();
  void cycleAccessory();
  void cycleSpecies();
  void nextExpression();
  void toggleSandbox();
  void toggleHud();
  void toggleAlwaysOnTop();
  void cycleSize();
  void cycleOpacity();
  void togglePetVisible();
  void openMenu();
  void requestQuit() { running_ = false; }

 private:
  // Entries of the pop-up menu opened from the button at the pet's bottom-right.
  enum class MenuAction {
    Separator, Feed, Focus, Species, Skin, Hat, Expression,
    Size, Opacity, OnTop, Hud, Sandbox, Hide, Quit,
  };
  struct MenuItem {
    MenuAction action;
    std::string label;
    std::string hint;  // shortcut shown on the right
  };

  pixelpetie::Now now() const;
  void handleEvent(const SDL_Event& e);
  void handleMenuEvent(const SDL_Event& e);
  void pumpGlobalInput();
  void drainGameEvents();
  void render();
  void drawHud();
  void drawMenuButton();
  void toast(const std::string& text);
  void createTray();
  void applyWindowSettings();
  void saveSettings();

  int petPx() const { return pixelpetie::sprites::kWidth * settings_.scale; }
  SDL_FRect menuButtonRect() const;
  std::vector<MenuItem> menuItems() const;
  void closeMenu();
  void renderMenu();
  int menuRowAt(float y) const;
  void runMenuAction(MenuAction a);

  static constexpr int kHudPx = 28;
  static constexpr int kMenuRowPx = 16;
  static constexpr int kMenuSepPx = 7;
  static constexpr int kMenuWidthPx = 216;

  SDL_Window* window_ = nullptr;
  SDL_Renderer* renderer_ = nullptr;
  SDL_Tray* tray_ = nullptr;
  pixelpetie::PetEngine engine_;
  DesktopSettings settings_;
  bool running_ = true;
  bool globalInput_ = false;
  bool petVisible_ = true;
  bool hovering_ = false;

  // Pop-up menu (its own SDL popup window so it can be larger than the pet).
  SDL_Window* menuWin_ = nullptr;
  SDL_Renderer* menuRenderer_ = nullptr;
  int menuHover_ = -1;
  uint64_t menuOpenedMs_ = 0;

  // Window dragging / click-to-pet
  bool mouseDown_ = false;
  bool dragging_ = false;
  float pressX_ = 0, pressY_ = 0;
  int winStartX_ = 0, winStartY_ = 0;

  std::string toast_;
  uint64_t toastUntilMs_ = 0;
  uint64_t lastSaveMs_ = 0;
};
