#pragma once
#include <SDL3/SDL.h>

#include <string>
#include <vector>

#include "desktop_settings.h"
#include "pixel_font.h"
#include "pixelpetie/pixelpetie.h"
#include "popup_menu.h"

class App {
 public:
  bool init();
  void run();
  void shutdown();

  // Actions shared by keyboard shortcuts, the pet menu and the tray menu.
  void feed();
  void toggleFocus();
  void cycleSkin(int dir = 1);
  void cycleAccessory(pixelpetie::sprites::Slot slot, int dir = 1);
  void cycleSpecies(int dir = 1);
  void cycleExpression(int dir = 1);
  void toggleSandbox();
  void setHidden(bool hidden);
  void toggleHidden() { setHidden(!settings_.hidden); }
  void openMenu();
  void requestQuit() { running_ = false; }

 private:
  pixelpetie::Now now() const;
  void handleEvent(const SDL_Event& e);
  void pumpGlobalInput();
  void drainGameEvents();
  void render();
  void drawHud();
  void drawMenuButton();
  void toast(const std::string& text);
  void createTray();
  void updateTrayLabels();

  // Window / settings
  int petPx() const { return pixelpetie::sprites::kWidth * settings_.scale; }
  int hudPx() const { return settings_.showHud ? kHudPx : 0; }
  SDL_FRect menuButtonRect() const;  // window coordinates
  void applyWindowSize();
  void applySettings();
  void setInputReactions(bool on);
  void rememberPosition();
  void persistSettings();
  void resetPosition();
  std::vector<MenuItem> buildMenu();

  static constexpr int kHudPx = 36;
  static constexpr int kButtonPx = 18;

  SDL_Window* window_ = nullptr;
  SDL_Renderer* renderer_ = nullptr;
  SDL_Tray* tray_ = nullptr;
  SDL_TrayEntry* trayShowEntry_ = nullptr;
  SDL_TrayEntry* traySandboxEntry_ = nullptr;
  pixel_font::Atlas font_;
  PopupMenu menu_;
  pixelpetie::PetEngine engine_;
  DesktopSettings settings_;
  bool running_ = true;
  bool globalInput_ = false;
  bool settingsDirty_ = false;
  int expression_ = 0;
  int foodSel_ = 0;

  // Window dragging / click-to-pet / menu button
  bool mouseDown_ = false;
  bool pressOnButton_ = false;
  bool dragging_ = false;
  float pressX_ = 0, pressY_ = 0;
  int winStartX_ = 0, winStartY_ = 0;

  std::string toast_;
  uint64_t toastUntilMs_ = 0;
  uint64_t lastSaveMs_ = 0;
};
