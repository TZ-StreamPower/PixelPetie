#pragma once
#include <SDL3/SDL.h>

#include <deque>
#include <string>
#include <vector>

#include "desktop_settings.h"
#include "pixel_font.h"
#include "pixelpetie/pixelpetie.h"
#include "popup_menu.h"
#include "weather.h"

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
  void drawMoodChip(float x, float y);
  void toast(const std::string& text);
  void say(const std::string& text);  // queued speech lines from the pet

  // Mouse gestures (app_pointer.cpp)
  bool handlePointerEvent(const SDL_Event& e);
  void tickPointer();
  void gesture(pixelpetie::Gesture g, int dir = 0, int strength = 0);
  void startFling(float vx, float vy);
  void tickFling(uint64_t t);
  void tickFollow(uint64_t t, float gx, float gy);
  SDL_Rect usableBounds() const;
  void syncWorld();
  void drawTitleCard(SDL_Renderer* r, const SDL_FRect& area, const pixel_font::Atlas& font);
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
  int menuTab_ = 0;

  // Window dragging / click-to-pet / menu button
  bool mouseDown_ = false;
  bool pressOnButton_ = false;
  bool dragging_ = false;
  float pressX_ = 0, pressY_ = 0;
  int winStartX_ = 0, winStartY_ = 0;

  // Hover / rub / click / long press
  bool hovering_ = false;
  bool hoverStaySent_ = false;
  uint64_t hoverSinceMs_ = 0;
  float lastLocalX_ = 0;
  int rubDir_ = 0;
  float rubTravel_ = 0;
  int rubReversals_ = 0;
  uint64_t rubWindowMs_ = 0;
  uint64_t pressMs_ = 0;
  bool longPress_ = false;
  uint64_t lastHoldSentMs_ = 0;
  uint64_t lastClickUpMs_ = 0;
  float lastClickX_ = 0, lastClickY_ = 0;
  // Drag velocity / shake
  float dragVX_ = 0, dragVY_ = 0;
  float lastDragGX_ = 0, lastDragGY_ = 0;
  uint64_t lastDragMs_ = 0;
  int shakeDir_ = 0;
  int shakeReversals_ = 0;
  uint64_t shakeWindowMs_ = 0;
  // Fling physics (window position as floats)
  bool flinging_ = false;
  float flingX_ = 0, flingY_ = 0, flingVX_ = 0, flingVY_ = 0;
  uint64_t lastPhysicsMs_ = 0;
  // Global cursor: gaze, startle, follow
  float lastGX_ = -1, lastGY_ = -1;
  uint64_t lastGazeMs_ = 0;
  uint64_t lastActiveMs_ = 0;
  float farDist_[8] = {};
  int farIdx_ = 0;
  uint64_t lastFarSampleMs_ = 0;
  bool following_ = false;

  weather::Service weather_;
  uint64_t lastWorldSyncMs_ = 0;

  std::string toast_;
  uint64_t toastUntilMs_ = 0;
  std::deque<std::string> sayQueue_;
  uint64_t lastSaveMs_ = 0;
};
