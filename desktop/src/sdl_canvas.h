#pragma once
#include <SDL3/SDL.h>

#include "pixelpetie/canvas.h"

class SdlCanvas : public pixelpetie::Canvas {
 public:
  explicit SdlCanvas(SDL_Renderer* r) : r_(r) {}
  void fillRect(int x, int y, int w, int h, pixelpetie::Rgb c) override;

 private:
  SDL_Renderer* r_;
};
