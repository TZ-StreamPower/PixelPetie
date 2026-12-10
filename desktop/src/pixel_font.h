#pragma once
#include <SDL3/SDL.h>

#include <cstdint>

// 16 px pixel font for the desktop UI (GNU Unifont glyphs, baked by
// tools/font_baker.py). ASCII glyphs are 8 px wide, CJK glyphs 16 px.
namespace pixel_font {

struct Glyph {
  uint32_t codepoint;
  uint8_t width;
  uint16_t rows[16];  // bit 15 = leftmost pixel
};

extern const Glyph kGlyphs[];
extern const int kGlyphCount;

constexpr int kHeight = 16;

// Decodes one UTF-8 code point and advances `s`. Returns 0 at end of string.
uint32_t nextCodepoint(const char*& s);
const Glyph* find(uint32_t cp);
int textWidth(const char* utf8, int scale = 1);

// Glyph atlas bound to one renderer (textures can't be shared between renderers).
class Atlas {
 public:
  bool create(SDL_Renderer* r);
  void destroy();
  // Draws text with its top-left corner at (x, y). Returns the advance in pixels.
  int draw(float x, float y, const char* utf8, SDL_Color c, int scale = 1) const;

 private:
  SDL_Renderer* r_ = nullptr;
  SDL_Texture* tex_ = nullptr;
};

}  // namespace pixel_font
