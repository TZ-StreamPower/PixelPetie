#include "sdl_canvas.h"

void SdlCanvas::fillRect(int x, int y, int w, int h, pixelpetie::Rgb c) {
  SDL_SetRenderDrawColor(r_, c.r, c.g, c.b, 255);
  const SDL_FRect rect{float(x), float(y), float(w), float(h)};
  SDL_RenderFillRect(r_, &rect);
}
