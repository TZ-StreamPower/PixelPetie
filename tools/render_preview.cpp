// Renders preview sheets with the *real* shared renderer, so what you see in
// docs/images is exactly what the CoreS3 / desktop draw.
//
//   cmake --build build --target pixelpetie_preview
//   ./build/core/pixelpetie_preview docs/images/scenes_preview.png
//
// Dependency-free: includes a tiny uncompressed PNG writer.
#include <cstdio>
#include <cstring>
#include <initializer_list>
#include <vector>

#include "pixelpetie/pixelpetie.h"

using namespace pixelpetie;

namespace {

class ImageCanvas : public Canvas {
 public:
  ImageCanvas(int w, int h, Rgb bg) : w_(w), h_(h), px_(static_cast<size_t>(w) * h * 3) {
    fillRect(0, 0, w, h, bg);
  }
  void fillRect(int x, int y, int w, int h, Rgb c) override {
    for (int yy = y < 0 ? 0 : y; yy < y + h && yy < h_; ++yy)
      for (int xx = x < 0 ? 0 : x; xx < x + w && xx < w_; ++xx) {
        unsigned char* p = &px_[(static_cast<size_t>(yy) * w_ + xx) * 3];
        p[0] = c.r; p[1] = c.g; p[2] = c.b;
      }
  }
  bool writePng(const char* path) const;

 private:
  int w_, h_;
  std::vector<unsigned char> px_;
};

uint32_t crc32(const unsigned char* d, size_t n, uint32_t crc = 0) {
  crc = ~crc;
  for (size_t i = 0; i < n; ++i) {
    crc ^= d[i];
    for (int k = 0; k < 8; ++k) crc = (crc >> 1) ^ (0xEDB88320u & (0u - (crc & 1u)));
  }
  return ~crc;
}

void be32(std::vector<unsigned char>& o, uint32_t v) {
  for (int s = 24; s >= 0; s -= 8) o.push_back(static_cast<unsigned char>(v >> s));
}

void chunk(std::FILE* f, const char* type, const std::vector<unsigned char>& data) {
  std::vector<unsigned char> buf;
  be32(buf, static_cast<uint32_t>(data.size()));
  buf.insert(buf.end(), type, type + 4);
  buf.insert(buf.end(), data.begin(), data.end());
  be32(buf, crc32(buf.data() + 4, buf.size() - 4));
  std::fwrite(buf.data(), 1, buf.size(), f);
}

bool ImageCanvas::writePng(const char* path) const {
  std::FILE* f = std::fopen(path, "wb");
  if (!f) return false;
  static const unsigned char sig[8] = {137, 80, 78, 71, 13, 10, 26, 10};
  std::fwrite(sig, 1, 8, f);
  std::vector<unsigned char> ihdr;
  be32(ihdr, static_cast<uint32_t>(w_));
  be32(ihdr, static_cast<uint32_t>(h_));
  ihdr.insert(ihdr.end(), {8, 2, 0, 0, 0});  // 8-bit RGB
  chunk(f, "IHDR", ihdr);

  std::vector<unsigned char> raw;  // filter byte 0 + row
  for (int y = 0; y < h_; ++y) {
    raw.push_back(0);
    raw.insert(raw.end(), px_.begin() + static_cast<long>(y) * w_ * 3,
               px_.begin() + static_cast<long>(y + 1) * w_ * 3);
  }
  std::vector<unsigned char> z = {0x78, 0x01};  // zlib, stored blocks
  uint32_t a = 1, b = 0;
  for (unsigned char ch : raw) { a = (a + ch) % 65521; b = (b + a) % 65521; }
  for (size_t off = 0; off < raw.size(); off += 65535) {
    const size_t n = raw.size() - off < 65535 ? raw.size() - off : 65535;
    z.push_back(off + n == raw.size() ? 1 : 0);
    z.push_back(n & 0xFF); z.push_back((n >> 8) & 0xFF);
    z.push_back(~n & 0xFF); z.push_back((~n >> 8) & 0xFF);
    z.insert(z.end(), raw.begin() + static_cast<long>(off), raw.begin() + static_cast<long>(off + n));
  }
  be32(z, (b << 16) | a);
  chunk(f, "IDAT", z);
  chunk(f, "IEND", {});
  return std::fclose(f) == 0;
}

struct Shot {
  SceneView view;
  sprites::FrameId frame;
  Outfit outfit;
  uint32_t ms;
};

Outfit outfit(sprites::SkinId skin, std::initializer_list<sprites::OverlayId> acc) {
  Outfit o;
  o.skin = skin;
  for (auto a : acc) o.slots[static_cast<int>(sprites::kOverlays[static_cast<int>(a)].slot)] = a;
  return o;
}

// Decor library sheet: every decor item grouped by kind, on a light card.
bool writeDecorSheet(const char* path) {
  using namespace scenes;
  const int scale = 3, pad = 6, rowH = 30 * scale;
  const int kinds = static_cast<int>(DecorKind::Count);
  ImageCanvas img(1000, pad + kinds * (rowH + pad), Rgb{36, 34, 46});
  for (int k = 0; k < kinds; ++k) {
    int x = pad;
    const int y = pad + k * (rowH + pad);
    img.fillRect(0, y - 2, 1000, rowH + 4, Rgb{58, 55, 72});
    for (int i = 0; i < static_cast<int>(DecorId::Count); ++i) {
      if (static_cast<int>(kDecor[i].kind) != k) continue;
      int w, h;
      decorSize(static_cast<DecorId>(i), w, h);
      const int s = (h * scale > rowH || w * scale > 260) ? (w > 40 ? 1 : 2) : scale;
      img.fillRect(x, y, w * s + 8, rowH, Rgb{238, 232, 220});
      drawDecorIcon(img, static_cast<DecorId>(i), x + 4, y + (rowH - h * s) / 2, s, kDecor[i].price > 0 && i % 5 == 4);
      x += w * s + 8 + pad;
    }
  }
  return img.writePng(path);
}

// Every scene, day and night, each with a different species / skin and
// expression: the v0.3 overview sheet (docs/images/scenes_all.png).
bool writeAllScenes(const char* path) {
  const int n = static_cast<int>(scenes::SceneId::Count);
  const int scale = 2, pad = 6, cols = 6;
  const int tw = scenes::kWidth * scale, th = scenes::kHeight * scale;
  const int shots = n * 2;
  const int rows = (shots + cols - 1) / cols;
  ImageCanvas img(pad + cols * (tw + pad), pad + rows * (th + pad), Rgb{36, 34, 46});
  const int skins = static_cast<int>(sprites::SkinId::Count);
  for (int i = 0; i < shots; ++i) {
    SceneView v;
    v.scene = static_cast<scenes::SceneId>(i / 2);
    v.lighting = i % 2 ? scenes::LightingId::Night : scenes::LightingId::Day;
    Outfit o;
    o.skin = static_cast<sprites::SkinId>((i * 7 + 3) % skins);
    const sprites::FrameId f = sprites::kEmotes[i % sprites::kEmoteCount].frame;
    const int x = pad + (i % cols) * (tw + pad), y = pad + (i / cols) * (th + pad);
    drawSceneLayer(img, v, scenes::Layer::Back, x, y, scale);
    drawSceneEffects(img, v, 1000, x, y, scale);
    drawPetInScene(img, v, f, o, x, y, scale);
    drawSceneLayer(img, v, scenes::Layer::Front, x, y, scale);
  }
  return img.writePng(path);
}

}  // namespace

int main(int argc, char** argv) {
  if (argc > 3) {
    if (!writeAllScenes(argv[3])) return 1;
    std::printf("wrote %s\n", argv[3]);
  }
  const char* out = argc > 1 ? argv[1] : "scenes_preview.png";
  if (argc > 2) {
    if (!writeDecorSheet(argv[2])) return 1;
    std::printf("wrote %s\n", argv[2]);
  }
  using scenes::LightingId;
  using scenes::SceneId;
  using sprites::FrameId;
  using sprites::OverlayId;
  using sprites::SkinId;

  std::vector<Shot> shots;
  const LightingId lights[] = {LightingId::Dawn, LightingId::Day, LightingId::Dusk, LightingId::Night};
  for (SceneId sc : {SceneId::Indoor, SceneId::Outdoor})
    for (LightingId l : lights)
      shots.push_back({{sc, l, Weather::Clear, nullptr}, FrameId::IdleOpen, Outfit{}, 1000});
  // weather, outfits and redecorated homes
  static uint8_t cozy[kDecorSlots], garden[kDecorSlots];
  for (int i = 0; i < kDecorSlots; ++i) cozy[i] = garden[i] = scenes::kSlots[i].defaultDecor;
  using scenes::DecorId;
  using scenes::SlotId;
  auto set = [](uint8_t* d, SlotId s, DecorId v) { d[static_cast<int>(s)] = static_cast<uint8_t>(v); };
  set(cozy, SlotId::InCeiling, DecorId::PaperLanterns);
  set(cozy, SlotId::InWallA, DecorId::WallClock);
  set(cozy, SlotId::InWallB, DecorId::StarPoster);
  set(cozy, SlotId::InTall, DecorId::Bookcase);
  set(cozy, SlotId::InRug, DecorId::RoundRug);
  set(cozy, SlotId::InFrontL, DecorId::PlushBear);
  set(cozy, SlotId::InFrontR, DecorId::Cactus);
  set(garden, SlotId::OutTree, DecorId::CherryTree);
  set(garden, SlotId::OutGarland, DecorId::Kite);
  set(garden, SlotId::OutFrontA, DecorId::Sunflower);
  set(garden, SlotId::OutFrontB, DecorId::Stones);
  set(garden, SlotId::OutFrontC, DecorId::Pumpkin);
  set(garden, SlotId::OutFrontD, DecorId::Sunflower);
  using O = OverlayId;
  shots.push_back({{SceneId::Outdoor, LightingId::Day, Weather::Rain, nullptr}, FrameId::Happy,
                   outfit(SkinId::Matcha, {O::StrawHat}), 4321});
  shots.push_back({{SceneId::Outdoor, LightingId::Dusk, Weather::Snow, garden}, FrameId::Love,
                   outfit(SkinId::Peach, {O::Beanie, O::BellCollar}), 2222});
  shots.push_back({{SceneId::Indoor, LightingId::Night, Weather::Rain, cozy}, FrameId::WorkLeft,
                   outfit(SkinId::Taro, {O::Headphones, O::RoundGlasses}), 3333});
  shots.push_back({{SceneId::Indoor, LightingId::Day, Weather::Clear, cozy}, FrameId::Celebrate,
                   outfit(SkinId::Sakura, {O::Crown, O::Wings, O::BowTie}), 5555});
  shots.push_back({{SceneId::Outdoor, LightingId::Day, Weather::Clear, garden}, FrameId::Pat,
                   outfit(SkinId::Lemon, {O::FlowerClip, O::Balloon}), 100});
  shots.push_back({{SceneId::Outdoor, LightingId::Night, Weather::Clear, garden}, FrameId::Sleep,
                   outfit(SkinId::Starry, {O::Cape}), 7777});
  shots.push_back({{SceneId::Indoor, LightingId::Dawn, Weather::Snow, cozy}, FrameId::Hungry,
                   outfit(SkinId::Mint, {O::Sunglasses, O::StarNecklace}), 100});
  shots.push_back({{SceneId::Indoor, LightingId::Dusk, Weather::Clear, nullptr}, FrameId::Yawn,
                   outfit(SkinId::Cocoa, {O::PartyHat, O::StarSticker}), 100});

  const int scale = 3, pad = 8, cols = 4;
  const int tw = scenes::kWidth * scale, th = scenes::kHeight * scale;
  const int rows = static_cast<int>((shots.size() + cols - 1) / cols);
  ImageCanvas img(pad + cols * (tw + pad), pad + rows * (th + pad), Rgb{36, 34, 46});
  for (size_t i = 0; i < shots.size(); ++i) {
    const Shot& s = shots[i];
    const int x = pad + static_cast<int>(i % cols) * (tw + pad);
    const int y = pad + static_cast<int>(i / cols) * (th + pad);
    drawSceneLayer(img, s.view, scenes::Layer::Back, x, y, scale);
    drawSceneEffects(img, s.view, s.ms, x, y, scale);
    drawPetInScene(img, s.view, s.frame, s.outfit, x, y, scale);
    drawSceneLayer(img, s.view, scenes::Layer::Front, x, y, scale);
  }
  if (!img.writePng(out)) {
    std::fprintf(stderr, "cannot write %s\n", out);
    return 1;
  }
  std::printf("wrote %s\n", out);
  return 0;
}
