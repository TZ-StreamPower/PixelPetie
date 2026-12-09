#pragma once
#include "pixelpetie/color.h"
#include "pixelpetie/sprite_data.h"

namespace pixelpetie {

// Minimal drawing surface every platform implements (SDL renderer, M5Canvas, ...).
class Canvas {
 public:
  virtual ~Canvas() = default;
  virtual void fillRect(int x, int y, int w, int h, Rgb color) = 0;
};

// Draw a frame (+ optional accessory overlay) with nearest-neighbour scaling.
// Horizontal runs are merged so a 16x16 sprite costs ~60 fillRect calls.
// `tint` multiplies every colour (scene lighting); `cropBottom` skips the last
// rows (e.g. the desk when Petie is outdoors).
void drawPet(Canvas& canvas, sprites::FrameId frame, sprites::SkinId skin,
             sprites::OverlayId accessory, int x, int y, int scale,
             Rgb tint = Rgb{255, 255, 255}, int cropBottom = 0);

}  // namespace pixelpetie
