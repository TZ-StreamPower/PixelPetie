#pragma once
#include <SDL3/SDL.h>

#include <string>

#include "pixelpetie/pixelpetie.h"

class App {
 public:
  bool init();
  void run();
  void shutdown();

  // Actions shared by keyboard shortcuts and the tray menu.
  void feed();
  void startFocus(uint32_t minutes);
  void cycleSkin();
  void cycleAccessory();
  void cycleSpecies();
  void nextExpression();
  void toggleSandbox();
  void requestQuit() { running_ = false; }

 private:
  pixelpetie::Now now() const;
  void handleEvent(const SDL_Event& e);
  void pumpGlobalInput();
  void drainGameEvents();
  void render();
  void drawHud();
  void toast(const std::string& text);
  void createTray();

  static constexpr int kScale = 10;
  static constexpr int kPetPx = pixelpetie::sprites::kWidth * kScale;
  static constexpr int kHudPx = 28;

  SDL_Window* window_ = nullptr;
  SDL_Renderer* renderer_ = nullptr;
  SDL_Tray* tray_ = nullptr;
  pixelpetie::PetEngine engine_;
  bool running_ = true;
  bool showHud_ = true;
  bool globalInput_ = false;

  // Window dragging / click-to-pet
  bool mouseDown_ = false;
  bool dragging_ = false;
  float pressX_ = 0, pressY_ = 0;
  int winStartX_ = 0, winStartY_ = 0;

  std::string toast_;
  uint64_t toastUntilMs_ = 0;
  uint64_t lastSaveMs_ = 0;
};
