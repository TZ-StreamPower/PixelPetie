#pragma once
#include <SDL3/SDL.h>

// 8x8 pixel icons for the pet menu (original art), drawn at 2x = 16 px.
namespace menu_icons {

enum Id : int {
  kNone = -1,
  kFeed, kFocus, kTimer, kEmote, kPaw, kSkin, kHat, kGlasses, kScarf, kWing, kWindow, kSize, kOpacity, kPin,
  kHud, kButton, kLock, kCenter, kKeyboard, kEye, kExit, kFling, kFollow, kCity, kSparkle,
  kCount
};

void draw(SDL_Renderer* r, Id id, float x, float y, int scale = 2, Uint8 alpha = 255);

}  // namespace menu_icons
