#include "menu_icons.h"

namespace menu_icons {
namespace {
// '.' transparent; l lilac, w white, p pink, r red, y yellow, o orange, g green, c sky, n brown, k ink
constexpr const char* kArt[kCount][8] = {
    {"..l..l..", ".l..l...", "........", "pppppppp", "pwwwwwwp", ".pppppp.", "..pppp..", "........"},  // Feed
    {"...g.g..", "....g...", ".rrrrrr.", "rrwrrrrr", "rwrrrrrr", "rrrrrrrr", ".rrrrrr.", "..rrrr.."},  // Focus
    {"llllllll", ".l....l.", "..lyyl..", "...yl...", "...ly...", "..l..l..", ".lyyyyl.", "llllllll"},  // Timer
    {"..yyyy..", ".yyyyyy.", "yykyykyy", "yyyyyyyy", "ykyyyyky", "yykkkkyy", ".yyyyyy.", "..yyyy.."},  // Emote
    {"p..pp..p", "p..pp..p", "........", "..pppp..", ".pppppp.", ".pppppp.", "..pppp..", "........"},  // Paw
    {"..wwww..", ".wrwwyw.", "wwwwwwcw", "wgwwwwww", "wwwwwkkw", ".wwwwkk.", "..wwww..", "........"},  // Skin
    {"........", "...pp...", "..pppp..", "..pppp..", ".pppppp.", "wwwwwwww", "........", "........"},  // Hat
    {"........", "........", ".ll..ll.", "lccllccl", "lcc..ccl", ".ll..ll.", "........", "........"},  // Glasses
    {"........", "........", "rrrrrrrr", "rwrrwrrr", "rrrrrrrr", "....rr..", "....rr..", "....rw.."},  // Scarf
    {"l.......", "ll......", "lwl.....", "lwwl....", "lwwwl...", ".lwwwl..", "..llll..", "........"},  // Wing
    {"llllllll", "lppppprl", "llllllll", "l......l", "l......l", "l......l", "llllllll", "........"},  // Window
    {".llll...", "l....l..", "l.cc.l..", "l.cc.l..", "l....l..", ".llll...", ".....ll.", "......ll"},  // Size
    {"...c....", "..cc....", "..ccl...", ".cccll..", ".cccll..", ".cccll..", "..ccl...", "........"},  // Opacity
    {"..rrrr..", "..rwrr..", "..rrrr..", ".rrrrrr.", "....l...", "....l...", "....l...", "........"},  // Pin
    {"........", "llllllll", "l......l", "lggggg.l", "l......l", "lpppp..l", "llllllll", "........"},  // Hud
    {"........", ".pppppp.", "........", ".pppppp.", "........", ".pppppp.", "........", "........"},  // Button
    {"..llll..", ".l....l.", ".l....l.", "yyyyyyyy", "yyykkyyy", "yyykkyyy", "yyyyyyyy", "........"},  // Lock
    {"..llll..", ".l....l.", "l..pp..l", "l.pppp.l", "l.pppp.l", "l..pp..l", ".l....l.", "..llll.."},  // Center
    {"........", "llllllll", "lw.w.w.l", "l.w.w.wl", "lw.www.l", "llllllll", "........", "........"},  // Keyboard
    {"........", "..llll..", ".lwwwwl.", "lwwkkwwl", "lwwkkwwl", ".lwwwwl.", "..llll..", "........"},  // Eye
    {"llllll..", "lnnnnl..", "lnnnnl..", "lnnynl.p", "lnnnnlpp", "lnnnnl.p", "lnnnnl..", "llllll.."},  // Exit
    {"....pppp", ".....ppp", "....p.pp", "...p...p", "..p.....", ".p......", "p.......", "........"},  // Fling
    {"pp......", "pp......", "........", "...pp...", "...pp...", "........", "......pp", "......pp"},  // Follow
    {"....ll..", "....ll..", "ll..ll..", "ll.lllll", "llllwlwl", "lwllllll", "llllwlwl", "llllllll"},  // City
    {"...y....", "...y....", ".yyyyy..", "...y....", "...y..y.", "......y.", "....yyyy", "......y."},  // Sparkle
};

SDL_Color colourOf(char ch) {
  switch (ch) {
    case 'l': return {176, 166, 206, 255};
    case 'w': return {246, 242, 255, 255};
    case 'p': return {242, 167, 181, 255};
    case 'r': return {232, 72, 96, 255};
    case 'y': return {250, 204, 60, 255};
    case 'o': return {226, 140, 40, 255};
    case 'g': return {124, 179, 66, 255};
    case 'c': return {110, 190, 240, 255};
    case 'n': return {150, 104, 70, 255};
    default: return {60, 48, 70, 255};
  }
}
}  // namespace

void draw(SDL_Renderer* r, Id id, float x, float y, int scale, Uint8 alpha) {
  if (id < 0 || id >= kCount) return;
  for (int yy = 0; yy < 8; ++yy)
    for (int xx = 0; xx < 8 && kArt[id][yy][xx]; ++xx) {
      const char ch = kArt[id][yy][xx];
      if (ch == '.') continue;
      const SDL_Color c = colourOf(ch);
      SDL_SetRenderDrawColor(r, c.r, c.g, c.b, alpha);
      const SDL_FRect rect{x + float(xx * scale), y + float(yy * scale), float(scale), float(scale)};
      SDL_RenderFillRect(r, &rect);
    }
}

}  // namespace menu_icons
