#include "pixelpetie/canvas.h"

namespace pixelpetie {

namespace {
void drawLayer(Canvas& c, const uint8_t* px, const Rgb* palette, int x0, int y0, int scale) {
  using namespace sprites;
  for (int y = 0; y < kHeight; ++y) {
    const uint8_t* row = px + y * kWidth;
    int x = 0;
    while (x < kWidth) {
      const uint8_t idx = row[x];
      int run = 1;
      while (x + run < kWidth && row[x + run] == idx) ++run;
      if (idx != 0) c.fillRect(x0 + x * scale, y0 + y * scale, run * scale, scale, palette[idx]);
      x += run;
    }
  }
}
}  // namespace

void drawPet(Canvas& canvas, sprites::FrameId frame, sprites::SkinId skin,
             sprites::OverlayId accessory, int x, int y, int scale) {
  using namespace sprites;
  const Rgb* palette = kSkins[static_cast<int>(skin)].palette;
  drawLayer(canvas, kFrames[static_cast<int>(frame)], palette, x, y, scale);
  const uint8_t* ov = kOverlays[static_cast<int>(accessory)].pixels;
  if (ov) drawLayer(canvas, ov, palette, x, y, scale);
}

}  // namespace pixelpetie
