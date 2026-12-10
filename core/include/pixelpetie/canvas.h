#pragma once
#include "pixelpetie/color.h"
#include "pixelpetie/personality.h"
#include "pixelpetie/pet_state.h"
#include "pixelpetie/sprite_data.h"

namespace pixelpetie {

// Minimal drawing surface every platform implements (SDL renderer, M5Canvas, ...).
class Canvas {
 public:
  virtual ~Canvas() = default;
  virtual void fillRect(int x, int y, int w, int h, Rgb color) = 0;
};

constexpr Rgb kNoTint{255, 255, 255};

// Draw an indexed bitmap (palette index 0 = transparent) with nearest-neighbour
// scaling. Horizontal runs are merged. `grey` renders it desaturated (locked items).
void drawIndexed(Canvas& c, const uint8_t* px, int w, int h, const Rgb* palette, int x, int y, int scale,
                 Rgb tint = kNoTint, bool grey = false, int rows = -1);

// Draw Petie in an outfit. `tint` multiplies every colour (scene lighting);
// `cropBottom` skips the last rows (e.g. the desk when Petie is outdoors).
void drawPet(Canvas& canvas, sprites::FrameId frame, const Outfit& outfit, int x, int y, int scale,
             Rgb tint = kNoTint, int cropBottom = 0);

// Single accessory / food / badge icons, for menus.
void drawAccessoryIcon(Canvas& c, sprites::OverlayId acc, int x, int y, int scale, bool grey = false);
void drawFoodIcon(Canvas& c, items::FoodId food, int x, int y, int scale, bool grey = false);
void drawBadge(Canvas& c, items::BadgeId badge, int x, int y, int scale, bool grey = false);

// Thought bubble (10x12 pixels at `scale`, incl. tail) and its bare 7x7 icon.
void drawBubble(Canvas& c, const BubbleView& v, int x, int y, int scale);
void drawBubbleIcon(Canvas& c, Bubble b, int x, int y, int scale, uint8_t food = 0);

}  // namespace pixelpetie
