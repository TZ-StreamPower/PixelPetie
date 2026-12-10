#pragma once
#include <SDL3/SDL.h>

#include <functional>
#include <string>
#include <vector>

#include "pixel_font.h"

// BongoCat-style settings menu: a small pixel-art popup window that opens next
// to the pet. Items are rebuilt by the owner every frame while it is open, so
// labels always show live state.
struct MenuItem {
  enum class Kind { Title, Section, Action, Toggle, Choice, Card, Tabs };
  Kind kind = Kind::Action;
  std::string label;
  std::string value;  // Title: right-aligned info; Choice: current value
  bool on = false;    // Toggle state
  bool closes = false;  // Action: close the menu after running
  std::function<void(int dir)> act;  // dir = +1 / -1 for choices, +1 otherwise
  // Visuals: a 16x16 icon left of the label (top-left corner given), and for
  // Choice rows an optional 16x16 picture left of the value.
  std::function<void(SDL_Renderer*, float x, float y)> icon;
  std::function<void(SDL_Renderer*, float x, float y)> valueIcon;
  // Card rows: custom drawing (header card with the pet's portrait).
  int height = 0;
  std::function<void(SDL_Renderer*, const SDL_FRect&, const pixel_font::Atlas&)> draw;
  // Tabs rows: one tab per label; `on`-less, the selected tab is `tabSel`, act(index) selects.
  std::vector<std::string> tabs;
  int tabSel = 0;
  std::function<void(SDL_Renderer*, int tab, float x, float y)> tabIcon;
};

class PopupMenu {
 public:
  static constexpr int kWidth = 284;

  bool isOpen() const { return window_ != nullptr; }
  // Opens at a global screen position, clamped to the display `parent` is on.
  bool open(SDL_Window* parent, std::vector<MenuItem> items, int anchorX, int anchorY);
  void close();
  void setItems(std::vector<MenuItem> items);
  // Returns true when the event belonged to the popup.
  bool handleEvent(const SDL_Event& e);
  // Closes the menu when the mouse is pressed anywhere outside it and outside
  // `keepRect` (global coordinates, e.g. the menu button). Call once per frame.
  void closeOnOutsideClick(const SDL_FRect& keepRect);
  void render();
  // Debug aid: writes the current menu frame to a BMP file.
  bool saveScreenshot(const char* path);
  void requestScreenshot(const char* path) { shotPath_ = path; }
  SDL_WindowID windowId() const { return window_ ? SDL_GetWindowID(window_) : 0; }

 private:
  int rowHeight(const MenuItem& it) const;
  int contentHeight() const;
  int rowAt(float y) const;
  void place();

  SDL_Window* parent_ = nullptr;
  SDL_Window* window_ = nullptr;
  SDL_Renderer* renderer_ = nullptr;
  pixel_font::Atlas font_;
  std::vector<MenuItem> items_;
  int anchorX_ = 0, anchorY_ = 0;
  int height_ = 0;
  int hover_ = -1;
  bool globalWasDown_ = true;
  const char* shotPath_ = nullptr;  // ignore the press that opened the menu
};
