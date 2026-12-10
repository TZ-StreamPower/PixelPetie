// Pixel-art thought bubbles shown next to the pet's head (original art).
// Each icon is 7x7; the bubble is 10x10 plus a 2-pixel tail.
#include "pixelpetie/canvas.h"
#include "pixelpetie/personality.h"

namespace pixelpetie {

namespace {
// '.' transparent, k outline, r red, p pink, y yellow, o orange, c sky, b blue, g grey, w white
constexpr const char* kIcons[static_cast<int>(Bubble::Count)][7] = {
    {".......", ".......", ".......", ".......", ".......", ".......", "......."},  // None
    {".rr.rr.", "rrrrrrr", "rrrwrrr", ".rrrrr.", "..rrr..", "...r...", "......."},  // Heart
    {"...kkk.", "...k.kk", "...k...", "...k...", ".kkk...", "kkkk...", ".kk...."},  // Note
    {"kkkk...", "...k...", "..k....", ".kkkk..", "....kkk", ".....k.", "....kkk"},  // Zzz
    {"...r...", "..rrr..", "..rrr..", "...r...", "...r...", ".......", "...r..."},  // Exclaim
    {"..kkk..", ".k...k.", ".....k.", "...kk..", "...k...", ".......", "...k..."},  // Question
    {".......", ".......", ".......", ".k.k.k.", ".......", ".......", "......."},  // Dots
    {".r...r.", "rr...rr", ".......", ".......", ".......", "rr...rr", ".r...r."},  // Anger
    {"...c...", "..cc...", ".cccc..", "cccwcc.", "cccccc.", ".cccc..", "......."},  // Sweat
    {"..ggg..", ".ggggg.", "ggggggg", ".......", ".b..b..", "b..b..b", "..b..b."},  // Rain
    {"y..y..y", ".yyyyy.", ".yoooy.", "yyoooyy", ".yoooy.", ".yyyyy.", "y..y..y"},  // Sun
    {"...c...", ".c.c.c.", "..ccc..", "ccccccc", "..ccc..", ".c.c.c.", "...c..."},  // Snow
    {"...y...", "...y...", "yyyyyyy", ".yyoyy.", "..yyy..", ".yy.yy.", ".y...y."},  // Star
    {"..ooo..", ".oyyyo.", "oyyoyyo", "oyyoyyo", "oyyoyyo", ".oyyyo.", "..ooo.."},  // Coin
    {".......", ".......", ".......", ".......", ".......", ".......", "......."},  // Food (food icon)
    {".kkkkk.", "k.....k", "k.kkk.k", "k.k.k.k", "k.k...k", "k.kkkkk", "......."},  // Spiral
};

Rgb colourOf(char ch) {
  switch (ch) {
    case 'k': return Rgb{60, 48, 70};
    case 'r': return Rgb{232, 72, 96};
    case 'p': return Rgb{242, 167, 181};
    case 'y': return Rgb{250, 204, 60};
    case 'o': return Rgb{226, 140, 40};
    case 'c': return Rgb{110, 190, 240};
    case 'b': return Rgb{70, 130, 220};
    case 'g': return Rgb{170, 170, 185};
    default: return Rgb{255, 255, 255};
  }
}
}  // namespace

void drawBubbleIcon(Canvas& c, Bubble b, int x, int y, int scale, uint8_t food) {
  if (b == Bubble::None || b >= Bubble::Count) return;
  if (b == Bubble::Food) {
    drawFoodIcon(c, static_cast<items::FoodId>(food < static_cast<int>(items::FoodId::Count) ? food : 0), x, y,
                 scale);
    return;
  }
  const char* const* rows = kIcons[static_cast<int>(b)];
  for (int yy = 0; yy < 7; ++yy)
    for (int xx = 0; xx < 7; ++xx) {
      const char ch = rows[yy][xx];
      if (ch != '.') c.fillRect(x + xx * scale, y + yy * scale, scale, scale, colourOf(ch));
    }
}

void drawBubble(Canvas& c, const BubbleView& v, int x, int y, int scale) {
  if (v.id == Bubble::None || v.id >= Bubble::Count) return;
  const int s = scale;
  y += v.phase ? s : 0;  // gentle bob
  const Rgb ink{60, 48, 70}, paper{255, 252, 250};
  // Rounded 10x10 frame with a tail at the bottom-left (towards the head).
  c.fillRect(x + s, y, 8 * s, s, ink);
  c.fillRect(x + s, y + 9 * s, 8 * s, s, ink);
  c.fillRect(x, y + s, s, 8 * s, ink);
  c.fillRect(x + 9 * s, y + s, s, 8 * s, ink);
  c.fillRect(x + s, y + s, 8 * s, 8 * s, paper);
  c.fillRect(x + s, y + 10 * s, 2 * s, s, ink);
  c.fillRect(x, y + 11 * s, s, s, ink);
  if (v.id == Bubble::Food) drawBubbleIcon(c, v.id, x + s, y + s, s, v.food);
  else drawBubbleIcon(c, v.id, x + 2 * s, y + 2 * s, s);
}

}  // namespace pixelpetie
