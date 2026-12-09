// Renders preview sheets with the *real* shared renderer, so what you see in
// docs/images is exactly what the CoreS3 / desktop draw.
//
//   cmake --build build --target pixelpetie_preview
//   ./build/core/pixelpetie_preview docs/images/scenes_preview.png
//
// Dependency-free: includes a tiny uncompressed PNG writer.
#include <cstdio>
#include <cstring>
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
  sprites::SkinId skin;
  sprites::OverlayId acc;
  uint32_t ms;
};

}  // namespace

int main(int argc, char** argv) {
  const char* out = argc > 1 ? argv[1] : "scenes_preview.png";
  using scenes::LightingId;
  using scenes::SceneId;
  using sprites::FrameId;
  using sprites::OverlayId;
  using sprites::SkinId;

  std::vector<Shot> shots;
  const LightingId lights[] = {LightingId::Dawn, LightingId::Day, LightingId::Dusk, LightingId::Night};
  for (SceneId sc : {SceneId::Indoor, SceneId::Outdoor})
    for (LightingId l : lights)
      shots.push_back({{sc, l, Weather::Clear}, FrameId::IdleOpen, SkinId::Mochi, OverlayId::None, 1000});
  // weather & variety row
  shots.push_back({{SceneId::Outdoor, LightingId::Day, Weather::Rain}, FrameId::TapLeft, SkinId::Matcha, OverlayId::None, 4321});
  shots.push_back({{SceneId::Outdoor, LightingId::Dusk, Weather::Snow}, FrameId::Eat, SkinId::Peach, OverlayId::None, 2222});
  shots.push_back({{SceneId::Indoor, LightingId::Night, Weather::Rain}, FrameId::TapRight, SkinId::Taro, OverlayId::Headphones, 3333});
  shots.push_back({{SceneId::Indoor, LightingId::Day, Weather::Snow}, FrameId::Sleep, SkinId::Mochi, OverlayId::Headphones, 5555});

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
    drawPetInScene(img, s.view, s.frame, s.skin, s.acc, x, y, scale);
    drawSceneLayer(img, s.view, scenes::Layer::Front, x, y, scale);
  }
  if (!img.writePng(out)) {
    std::fprintf(stderr, "cannot write %s\n", out);
    return 1;
  }
  std::printf("wrote %s\n", out);
  return 0;
}
