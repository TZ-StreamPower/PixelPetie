#include "pixelpetie/scene.h"

namespace pixelpetie {

using namespace scenes;

namespace {

constexpr Rgb kWhite{255, 255, 255};
constexpr Rgb kOvercast{138, 148, 166};
constexpr Rgb kSnowSky{216, 222, 232};

Rgb mix(Rgb a, Rgb b, int t256) {  // t256 = 0..256
  return Rgb{static_cast<uint8_t>(a.r + ((b.r - a.r) * t256) / 256),
             static_cast<uint8_t>(a.g + ((b.g - a.g) * t256) / 256),
             static_cast<uint8_t>(a.b + ((b.b - a.b) * t256) / 256)};
}

uint32_t hash32(uint32_t x) {
  x ^= x >> 16;
  x *= 0x7feb352dU;
  x ^= x >> 15;
  x *= 0x846ca68bU;
  x ^= x >> 16;
  return x;
}

const Lighting& lightingOf(const SceneView& v) { return kLightings[static_cast<int>(v.lighting)]; }
const Scene& sceneOf(const SceneView& v) { return kScenes[static_cast<int>(v.scene)]; }

void skyColors(const SceneView& v, Rgb& top, Rgb& bottom) {
  const Lighting& l = lightingOf(v);
  top = l.skyTop;
  bottom = l.skyBottom;
  if (v.weather == Weather::Rain) {
    top = mix(top, multiply(kOvercast, l.tint), 150);
    bottom = mix(bottom, multiply(kOvercast, l.tint), 150);
  } else if (v.weather == Weather::Snow) {
    top = mix(top, multiply(kSnowSky, l.tint), 100);
    bottom = mix(bottom, multiply(kSnowSky, l.tint), 100);
  }
}

// Colour of a scene palette entry under the current light.
Rgb shade(uint8_t idx, Rgb tint, Rgb skyTop, Rgb skyBottom) {
  if (idx == kSkyTopIndex) return skyTop;
  if (idx == kSkyBottomIndex) return skyBottom;
  return kEmissive[idx] ? kPalette[idx] : multiply(kPalette[idx], tint);
}

// 4x4 Bayer matrix for the banded, dithered sky (classic 16-bit era look).
constexpr uint8_t kBayer[4][4] = {{0, 8, 2, 10}, {12, 4, 14, 6}, {3, 11, 1, 9}, {15, 7, 13, 5}};
constexpr int kSkyBands = 7;

void drawSky(Canvas& c, const SceneView& v, int ox, int oy, int s) {
  Rgb top, bottom;
  skyColors(v, top, bottom);
  Rgb bands[kSkyBands];
  for (int i = 0; i < kSkyBands; ++i) bands[i] = mix(top, bottom, i * 256 / (kSkyBands - 1));
  for (int y = 0; y < kHeight; ++y) {
    const int pos = y * (kSkyBands - 1) * 16 / (kHeight - 1);  // fixed point, 1/16 band
    const int band = pos / 16, frac = pos % 16;
    int x = 0;
    while (x < kWidth) {
      auto pick = [&](int px) { return (frac > kBayer[y & 3][px & 3] && band + 1 < kSkyBands) ? band + 1 : band; };
      const int b = pick(x);
      int run = 1;
      while (x + run < kWidth && pick(x + run) == b) ++run;
      c.fillRect(ox + x * s, oy + y * s, run * s, s, bands[b]);
      x += run;
    }
  }
  if (lightingOf(v).stars && v.weather == Weather::Clear) {
    for (uint32_t i = 0; i < 28; ++i) {
      const uint32_t h = hash32(i * 2654435761U + 17);
      const int sx = static_cast<int>(h % kWidth), sy = static_cast<int>((h >> 8) % 22);
      const Rgb col = (h >> 20) & 1 ? Rgb{255, 247, 214} : Rgb{180, 196, 240};
      c.fillRect(ox + sx * s, oy + sy * s, s, s, col);
    }
  }
}

void drawPlacement(Canvas& c, const Placement& p, Rgb tint, Rgb skyTop,
                   Rgb skyBottom, int ox, int oy, int s) {
  const Prop& prop = kProps[static_cast<int>(p.prop)];
  const int w = p.w ? p.w : prop.w, h = p.h ? p.h : prop.h;
  for (int y = 0; y < h; ++y) {
    const int sy = p.y + y;
    if (sy < 0 || sy >= kHeight) continue;
    const uint8_t* row = prop.pixels + (y % prop.h) * prop.w;
    int x = 0;
    while (x < w) {
      const uint8_t idx = row[x % prop.w];
      int run = 1;
      while (x + run < w && row[(x + run) % prop.w] == idx) ++run;
      if (idx != 0) {
        int x0 = p.x + x, x1 = p.x + x + run;  // clip to scene
        if (x0 < 0) x0 = 0;
        if (x1 > kWidth) x1 = kWidth;
        if (x1 > x0)
          c.fillRect(ox + x0 * s, oy + sy * s, (x1 - x0) * s, s, shade(idx, tint, skyTop, skyBottom));
      }
      x += run;
    }
  }
}

// Resolve a slot placement to a concrete prop + top-left position.
bool resolveSlot(const Placement& p, const SceneView& v, Placement& out) {
  const Slot& slot = kSlots[p.slot];
  const uint8_t d = v.decor ? v.decor[p.slot] : slot.defaultDecor;
  if (d == kNoDecor || d >= static_cast<uint8_t>(DecorId::Count)) return false;
  const Prop& prop = kProps[static_cast<int>(kDecor[d].prop)];
  out = p;
  out.prop = kDecor[d].prop;
  out.w = out.h = 0;
  out.x = static_cast<int16_t>(slot.x - prop.w / 2);
  switch (slot.anchor) {
    case Anchor::Top: out.y = slot.y; break;
    case Anchor::Center: out.y = static_cast<int16_t>(slot.y - prop.h / 2); break;
    default: out.y = static_cast<int16_t>(slot.y - prop.h); break;
  }
  return true;
}

bool visible(const Placement& p, const SceneView& v) {
  return (p.lightingMask >> static_cast<uint8_t>(v.lighting)) & 1u;
}

// True if logical pixel (x, y) shows sky through a back-layer prop (e.g. window glass).
bool showsSky(const Scene& sc, const SceneView& v, int x, int y) {
  for (int i = sc.itemCount - 1; i >= 0; --i) {
    const Placement& p = sc.items[i];
    if (p.layer != Layer::Back || !visible(p, v) || p.slot >= 0) continue;
    const Prop& prop = kProps[static_cast<int>(p.prop)];
    const int w = p.w ? p.w : prop.w, h = p.h ? p.h : prop.h;
    if (x < p.x || y < p.y || x >= p.x + w || y >= p.y + h) continue;
    const uint8_t idx = prop.pixels[((y - p.y) % prop.h) * prop.w + (x - p.x) % prop.w];
    if (idx == 0) continue;
    return idx == kSkyTopIndex || idx == kSkyBottomIndex;
  }
  return sc.sky;
}

}  // namespace

Rgb sceneTint(const SceneView& v) {
  const Lighting& l = lightingOf(v);
  Rgb t = sceneOf(v).indoor ? l.indoorTint : l.tint;
  if (!sceneOf(v).indoor && v.weather == Weather::Rain) t = multiply(t, Rgb{200, 204, 216});
  return t;
}

void drawSceneLayer(Canvas& c, const SceneView& v, Layer layer, int x, int y, int scale) {
  const Scene& sc = sceneOf(v);
  if (layer == Layer::Back && sc.sky) drawSky(c, v, x, y, scale);
  Rgb top, bottom;
  skyColors(v, top, bottom);
  const Rgb tint = sceneTint(v);
  for (int i = 0; i < sc.itemCount; ++i) {
    const Placement& p = sc.items[i];
    if (p.layer != layer || !visible(p, v)) continue;
    if (p.slot >= 0) {
      Placement resolved;
      if (resolveSlot(p, v, resolved)) drawPlacement(c, resolved, tint, top, bottom, x, y, scale);
    } else {
      drawPlacement(c, p, tint, top, bottom, x, y, scale);
    }
  }
}

void drawSceneEffects(Canvas& c, const SceneView& v, uint32_t ms, int ox, int oy, int s) {
  const Scene& sc = sceneOf(v);
  const Lighting& l = lightingOf(v);
  if (v.weather == Weather::Rain || v.weather == Weather::Snow) {
    const bool rain = v.weather == Weather::Rain;
    const int count = rain ? 46 : 36;
    const uint32_t speed = rain ? 70 : 9;  // logical px per second
    const Rgb col = rain ? multiply(Rgb{170, 200, 235}, l.tint) : multiply(Rgb{250, 252, 255}, l.tint);
    for (int i = 0; i < count; ++i) {
      const uint32_t h = hash32(static_cast<uint32_t>(i) * 747796405U + (rain ? 1 : 2));
      const int span = kHeight + 8;
      int y = static_cast<int>((h % span + (ms / 10) * speed / 100 + (h >> 12) % 97) % span) - 4;
      int x = static_cast<int>((h >> 4) % kWidth);
      if (rain) {
        x = (x + y / 6) % kWidth;  // slight slant
      } else {
        // gentle sideways drift: triangle wave, no floating point needed
        const int phase = static_cast<int>((ms / 60 + (h >> 20)) % 8);
        x = (x + (phase < 4 ? phase : 8 - phase) / 2) % kWidth;
      }
      const int len = rain ? 2 : 1;
      for (int k = 0; k < len; ++k) {
        const int yy = y + k;
        if (yy < 0 || yy >= kHeight) continue;
        if (sc.indoor && !showsSky(sc, v, x, yy)) continue;  // indoors: only seen through glass
        c.fillRect(ox + x * s, oy + yy * s, s, s, col);
      }
    }
  }
  if (!sc.indoor && l.stars && v.weather != Weather::Rain) {  // fireflies
    for (uint32_t i = 0; i < 7; ++i) {
      const uint32_t h = hash32(i * 0x9E3779B9U + 5);
      const uint32_t t = ms / 120 + (h >> 16);
      if ((t / 9) % 3 == 0) continue;  // blink off a third of the time
      const int phase = static_cast<int>(t % 16);
      const int wob = phase < 8 ? phase - 4 : 12 - phase;  // -4..4 triangle
      const int x = static_cast<int>(h % kWidth) + wob / 2;
      const int y = 26 + static_cast<int>((h >> 8) % 14) + (wob > 0 ? 1 : 0);
      if (x >= 0 && x < kWidth) c.fillRect(ox + x * s, oy + y * s, s, s, Rgb{255, 245, 140});
    }
  }
}

void drawPetInScene(Canvas& c, const SceneView& v, sprites::FrameId frame, const Outfit& outfit, int x, int y,
                    int scale) {
  const Scene& sc = sceneOf(v);
  drawPet(c, frame, outfit, x + sc.petX * scale, y + sc.petY * scale, scale, sceneTint(v), sc.petCropBottom);
}

void decorSize(DecorId d, int& w, int& h) {
  const Prop& p = kProps[static_cast<int>(kDecor[static_cast<int>(d)].prop)];
  w = p.w;
  h = p.h;
}

void drawDecorIcon(Canvas& c, DecorId d, int x, int y, int scale, bool grey) {
  if (d >= DecorId::Count) return;
  const Prop& p = kProps[static_cast<int>(kDecor[static_cast<int>(d)].prop)];
  Rgb pal[kPaletteSize];
  for (int i = 0; i < kPaletteSize; ++i) pal[i] = kPalette[i];
  const Lighting& day = kLightings[static_cast<int>(LightingId::Day)];
  pal[kSkyTopIndex] = day.skyTop;
  pal[kSkyBottomIndex] = day.skyBottom;
  drawIndexed(c, p.pixels, p.w, p.h, pal, x, y, scale, kNoTint, grey);
}

Rect petRectInScene(const SceneView& v, int x, int y, int scale) {
  const Scene& sc = sceneOf(v);
  return Rect{x + sc.petX * scale, y + sc.petY * scale, sprites::kWidth * scale,
              (sprites::kHeight - sc.petCropBottom) * scale};
}

LightingId lightingForHour(int hour) {
  if (hour >= 5 && hour < 7) return LightingId::Dawn;
  if (hour >= 7 && hour < 17) return LightingId::Day;
  if (hour >= 17 && hour < 19) return LightingId::Dusk;
  return LightingId::Night;
}

Weather weatherForDay(uint32_t dayIndex) {
  const uint32_t r = hash32(dayIndex * 31u + 7u) % 100u;
  if (r < 65) return Weather::Clear;
  if (r < 88) return Weather::Rain;
  return Weather::Snow;
}

}  // namespace pixelpetie
