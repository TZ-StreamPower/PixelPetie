#include "pixelpetie/canvas.h"

#include "pixelpetie/item_data.h"

namespace pixelpetie {

namespace {
Rgb shadeOf(Rgb c, Rgb t, bool grey) {
  Rgb r{static_cast<uint8_t>(c.r * t.r / 255), static_cast<uint8_t>(c.g * t.g / 255),
        static_cast<uint8_t>(c.b * t.b / 255)};
  if (grey) {
    const uint8_t l = static_cast<uint8_t>((r.r * 30 + r.g * 59 + r.b * 11) / 100);
    const uint8_t v = static_cast<uint8_t>(150 + l / 3);  // light, washed-out grey
    r = Rgb{v, v, v};
  }
  return r;
}
}  // namespace

void drawIndexed(Canvas& c, const uint8_t* px, int w, int h, const Rgb* palette, int x0, int y0, int scale,
                 Rgb tint, bool grey, int rows) {
  if (!px) return;
  const int nrows = rows >= 0 && rows < h ? rows : h;
  for (int y = 0; y < nrows; ++y) {
    const uint8_t* row = px + y * w;
    int x = 0;
    while (x < w) {
      const uint8_t idx = row[x];
      int run = 1;
      while (x + run < w && row[x + run] == idx) ++run;
      if (idx != 0) c.fillRect(x0 + x * scale, y0 + y * scale, run * scale, scale, shadeOf(palette[idx], tint, grey));
      x += run;
    }
  }
}

void drawPet(Canvas& canvas, sprites::FrameId frame, const Outfit& outfit, int x, int y, int scale, Rgb tint,
             int cropBottom) {
  using namespace sprites;
  const int rows = cropBottom > 0 && cropBottom < kHeight ? kHeight - cropBottom : kHeight;
  const Rgb* palette = kSkins[static_cast<int>(outfit.skin)].palette;
  auto layer = [&](OverlayId id) {
    if (id == OverlayId::None || id >= OverlayId::Count) return;
    drawIndexed(canvas, kOverlays[static_cast<int>(id)].pixels, kWidth, kHeight, palette, x, y, scale, tint, false,
                rows);
  };
  for (OverlayId id : outfit.slots)
    if (id < OverlayId::Count && kOverlays[static_cast<int>(id)].behind) layer(id);
  drawIndexed(canvas, kFrames[static_cast<int>(frame)], kWidth, kHeight, palette, x, y, scale, tint, false, rows);
  // Front layers, bottom-up: back items (not behind), neck, face, head.
  const Slot order[] = {Slot::Back, Slot::Neck, Slot::Face, Slot::Head};
  for (Slot s : order) {
    const OverlayId id = outfit.slots[static_cast<int>(s)];
    if (id < OverlayId::Count && !kOverlays[static_cast<int>(id)].behind) layer(id);
  }
}

void drawAccessoryIcon(Canvas& c, sprites::OverlayId acc, int x, int y, int scale, bool grey) {
  if (acc == sprites::OverlayId::None || acc >= sprites::OverlayId::Count) return;
  drawIndexed(c, sprites::kOverlays[static_cast<int>(acc)].pixels, sprites::kWidth, sprites::kHeight,
              sprites::kSkins[0].palette, x, y, scale, kNoTint, grey);
}

void drawFoodIcon(Canvas& c, items::FoodId food, int x, int y, int scale, bool grey) {
  if (food >= items::FoodId::Count) return;
  drawIndexed(c, items::kFoods[static_cast<int>(food)].pixels, items::kFoodSize, items::kFoodSize, items::kPalette,
              x, y, scale, kNoTint, grey);
}

void drawBadge(Canvas& c, items::BadgeId badge, int x, int y, int scale, bool grey) {
  if (badge >= items::BadgeId::Count) return;
  drawIndexed(c, items::kBadges[static_cast<int>(badge)], items::kBadgeSize, items::kBadgeSize, items::kPalette, x,
              y, scale, kNoTint, grey);
}

}  // namespace pixelpetie
