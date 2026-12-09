#pragma once
#include <SDL3/SDL.h>

#include "pixelpetie/canvas.h"

class SdlCanvas : public pixelpetie::Canvas {
 public:
  explicit SdlCanvas(SDL_Renderer* r, uint8_t alpha = 255) : r_(r), a_(alpha) {}
  void fillRect(int x, int y, int w, int h, pixelpetie::Rgb c) override;

 private:
  SDL_Renderer* r_;
  uint8_t a_;
};
