#include "pixelpetie/canvas.h"

namespace pixelpetie {

namespace {
Rgb tinted(Rgb c, Rgb t) {
  return Rgb{static_cast<uint8_t>(c.r * t.r / 255), static_cast<uint8_t>(c.g * t.g / 255),
             static_cast<uint8_t>(c.b * t.b / 255)};
}

void drawLayer(Canvas& c, const uint8_t* px, const Rgb* palette, int x0, int y0, int scale,
               Rgb tint, int rows) {
  using namespace sprites;
  for (int y = 0; y < rows; ++y) {
    const uint8_t* row = px + y * kWidth;
    int x = 0;
    while (x < kWidth) {
      const uint8_t idx = row[x];
      int run = 1;
      while (x + run < kWidth && row[x + run] == idx) ++run;
      if (idx != 0)
        c.fillRect(x0 + x * scale, y0 + y * scale, run * scale, scale, tinted(palette[idx], tint));
      x += run;
    }
  }
}
}  // namespace

void drawPet(Canvas& canvas, sprites::FrameId frame, sprites::SkinId skin,
             sprites::OverlayId accessory, int x, int y, int scale, Rgb tint, int cropBottom) {
  using namespace sprites;
  const int rows = cropBottom > 0 && cropBottom < kHeight ? kHeight - cropBottom : kHeight;
  const Rgb* palette = kSkins[static_cast<int>(skin)].palette;
  drawLayer(canvas, kFrames[static_cast<int>(frame)], palette, x, y, scale, tint, rows);
  const uint8_t* ov = kOverlays[static_cast<int>(accessory)].pixels;
  if (ov) drawLayer(canvas, ov, palette, x, y, scale, tint, rows);
}

}  // namespace pixelpetie
