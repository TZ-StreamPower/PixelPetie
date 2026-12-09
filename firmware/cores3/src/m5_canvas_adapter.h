#pragma once
#include <M5Unified.h>

#include "pixelpetie/canvas.h"

// Bridges the shared core's Canvas to an M5GFX off-screen sprite.
class M5CanvasAdapter : public pixelpetie::Canvas {
 public:
  explicit M5CanvasAdapter(M5Canvas& c) : c_(c) {}
  void fillRect(int x, int y, int w, int h, pixelpetie::Rgb col) override {
    c_.fillRect(x, y, w, h, pixelpetie::toRgb565(col));
  }

 private:
  M5Canvas& c_;
};
