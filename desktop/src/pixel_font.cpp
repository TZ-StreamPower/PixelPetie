#include "pixel_font.h"

namespace pixel_font {
namespace {
constexpr int kAtlasCols = 64;
}

uint32_t nextCodepoint(const char*& s) {
  const auto* p = reinterpret_cast<const unsigned char*>(s);
  if (!*p) return 0;
  uint32_t cp;
  int extra;
  if (p[0] < 0x80) { cp = p[0]; extra = 0; }
  else if ((p[0] & 0xE0) == 0xC0) { cp = p[0] & 0x1F; extra = 1; }
  else if ((p[0] & 0xF0) == 0xE0) { cp = p[0] & 0x0F; extra = 2; }
  else { cp = p[0] & 0x07; extra = 3; }
  ++p;
  for (int i = 0; i < extra && (*p & 0xC0) == 0x80; ++i, ++p) cp = (cp << 6) | (*p & 0x3F);
  s = reinterpret_cast<const char*>(p);
  return cp;
}

const Glyph* find(uint32_t cp) {
  int lo = 0, hi = kGlyphCount - 1;
  while (lo <= hi) {
    const int mid = (lo + hi) / 2;
    if (kGlyphs[mid].codepoint == cp) return &kGlyphs[mid];
    if (kGlyphs[mid].codepoint < cp) lo = mid + 1; else hi = mid - 1;
  }
  return nullptr;
}

int textWidth(const char* s, int scale) {
  int w = 0;
  while (uint32_t cp = nextCodepoint(s)) {
    const Glyph* g = find(cp);
    w += g ? g->width : 8;
  }
  return w * scale;
}

bool Atlas::create(SDL_Renderer* r) {
  r_ = r;
  const int rowsN = (kGlyphCount + kAtlasCols - 1) / kAtlasCols;
  SDL_Surface* s = SDL_CreateSurface(kAtlasCols * 16, rowsN * 16, SDL_PIXELFORMAT_RGBA32);
  if (!s) return false;
  SDL_FillSurfaceRect(s, nullptr, 0);
  for (int i = 0; i < kGlyphCount; ++i) {
    const int ox = (i % kAtlasCols) * 16, oy = (i / kAtlasCols) * 16;
    for (int y = 0; y < 16; ++y)
      for (int x = 0; x < 16; ++x)
        if (kGlyphs[i].rows[y] & (0x8000 >> x)) SDL_WriteSurfacePixel(s, ox + x, oy + y, 255, 255, 255, 255);
  }
  tex_ = SDL_CreateTextureFromSurface(r, s);
  SDL_DestroySurface(s);
  if (!tex_) return false;
  SDL_SetTextureScaleMode(tex_, SDL_SCALEMODE_NEAREST);
  SDL_SetTextureBlendMode(tex_, SDL_BLENDMODE_BLEND);
  return true;
}

void Atlas::destroy() {
  if (tex_) SDL_DestroyTexture(tex_);
  tex_ = nullptr;
}

int Atlas::draw(float x, float y, const char* s, SDL_Color c, int scale) const {
  if (!tex_) return 0;
  SDL_SetTextureColorMod(tex_, c.r, c.g, c.b);
  SDL_SetTextureAlphaMod(tex_, c.a);
  const float x0 = x;
  while (uint32_t cp = nextCodepoint(s)) {
    const Glyph* g = find(cp);
    if (!g) g = find('?');
    if (!g) { x += 8 * scale; continue; }
    const int i = static_cast<int>(g - kGlyphs);
    const SDL_FRect src{float((i % kAtlasCols) * 16), float((i / kAtlasCols) * 16), float(g->width), 16};
    const SDL_FRect dst{x, y, float(g->width * scale), float(16 * scale)};
    SDL_RenderTexture(r_, tex_, &src, &dst);
    x += g->width * scale;
  }
  return int(x - x0);
}

}  // namespace pixel_font
