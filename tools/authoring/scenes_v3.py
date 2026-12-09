"""v0.3 scene pack: many new outdoor places and indoor rooms, plus more decor.

Imported by make_scene.py. Everything here is original pixel art drawn with
small shape helpers. Inspiration is the mood of current internet culture
(摸鱼, 打工人, 躺平, emo 雨夜, 露营...), not any specific meme image.

Append-only rule: new props, decor, scenes and slots go *after* the v0.2 ones
so saved DecorId / SlotId / SceneId values keep their meaning.
"""
from __future__ import annotations

import math
import random

# char hex name [flags]
PALETTE_V3 = """\
M 7FE0FF screen_glow emissive
0 FF8A7A coral
9 3FAE7A seaweed
! F2D9A0 sand
" D9BC7E sand_dark
$ 3FA7D6 sea
% 2A7FB0 sea_dark
& E8F6FF foam
* D8E6F2 snow_shade
+ 7A7F8C rock
, 595E6B rock_dark
- FF4FA3 neon_pink emissive
/ 3FF2FF neon_cyan emissive
: 9B5CFF neon_purple emissive
; A8B0BC metal
< 6E7682 metal_dark
= 3C3F4A asphalt
> E8E4D8 road_line
? 0E1026 space
@ B8B6C2 moon_rock
[ 8E8C9C moon_rock_dark
] 4A90E2 earth_blue
^ F2652A fire emissive
_ FFD23F fire_core emissive
{ 7DBE5A bamboo
} 4E8E3A bamboo_dark
| E8C25A wheat
~ C49A3A wheat_dark
' E86A4A tent
( 2F4A3A chalkboard
) 1F2B4A night_wall
"""

# ------------------------------------------------------------------ helpers
def canvas(w, h, ch="."):
    return [[ch] * w for _ in range(h)]


def rows(g):
    return ["".join(r) for r in g]


def fill(g, x, y, w, h, ch):
    for yy in range(y, y + h):
        for xx in range(x, x + w):
            if 0 <= yy < len(g) and 0 <= xx < len(g[0]):
                g[yy][xx] = ch


def box(g, x, y, w, h, fillc, edge):
    fill(g, x, y, w, h, edge)
    if w > 2 and h > 2:
        fill(g, x + 1, y + 1, w - 2, h - 2, fillc)


def stamp(g, x, y, art):
    for yy, line in enumerate(art):
        for xx, ch in enumerate(line):
            if ch != "." and 0 <= y + yy < len(g) and 0 <= x + xx < len(g[0]):
                g[y + yy][x + xx] = ch


def ellipse_into(g, cx, cy, rx, ry, ch, edge=None):
    for y in range(len(g)):
        for x in range(len(g[0])):
            d = ((x - cx) / rx) ** 2 + ((y - cy) / ry) ** 2
            if d <= 1.0:
                g[y][x] = edge if (edge and d > 0.7) else ch


def hline(g, x0, x1, y, ch):
    for x in range(x0, x1 + 1):
        if 0 <= x < len(g[0]) and 0 <= y < len(g):
            g[y][x] = ch


def vline(g, x, y0, y1, ch):
    for y in range(y0, y1 + 1):
        if 0 <= x < len(g[0]) and 0 <= y < len(g):
            g[y][x] = ch


def speckle(g, chars, density, seed, only=None):
    rnd = random.Random(seed)
    for y in range(len(g)):
        for x in range(len(g[0])):
            if (only is None or g[y][x] in only) and rnd.random() < density:
                g[y][x] = rnd.choice(chars)


def ridge(w, h, base, amp, freqs, ch, seed=0):
    g = canvas(w, h)
    heights = []
    for x in range(w):
        v = base
        for k, (f, a) in enumerate(freqs):
            v += a * math.sin(x / f + seed + k)
        heights.append(v)
    for x in range(w):
        for y in range(h):
            if y >= heights[x]:
                g[y][x] = ch
    return g


# ------------------------------------------------------------------ props
def add_props(prop):
    """prop(name, zh, rows, **meta) from make_scene.py."""

    # ===== backdrops (structural, no kind)
    g = canvas(8, 8, "?")
    speckle(g, ["Z"], 0.04, 1)
    prop("space_sky", "星空背景", rows(g))
    g = canvas(8, 8, "$")
    speckle(g, ["%"], 0.10, 2)
    prop("sea_tile", "海水", rows(g))
    g = canvas(8, 8, "!")
    speckle(g, ['"'], 0.10, 3)
    prop("sand_tile", "沙地", rows(g))
    g = canvas(8, 8, "Z")
    speckle(g, ["*"], 0.12, 4)
    prop("snow_tile", "雪地", rows(g))
    g = canvas(8, 8, "=")
    hline(g, 0, 3, 4, ">")
    prop("road_tile", "马路", rows(g))
    g = canvas(8, 4, "6")
    hline(g, 0, 7, 3, "5")
    vline(g, 0, 0, 3, "5")
    prop("pavement", "人行道", rows(g))
    g = canvas(8, 8, "@")
    speckle(g, ["["], 0.14, 5)
    prop("moon_tile", "月面", rows(g))
    g = canvas(8, 8, "%")
    speckle(g, ["$"], 0.12, 6)
    prop("deep_sea", "深海", rows(g))
    g = canvas(8, 8, "|")
    for x in range(0, 8, 2):
        g[0][x] = "~"
        g[4][x + 1] = "~"
    prop("wheat_tile", "麦田", rows(g))
    g = canvas(8, 8, "G")
    speckle(g, ["H", "I"], 0.15, 7)
    prop("lawn", "草坪", rows(g))
    g = canvas(8, 8, ")")
    speckle(g, ["e"], 0.05, 8)
    prop("night_wall_tile", "深色墙", rows(g))
    g = canvas(8, 8, "x")
    for x in range(8):
        g[7][x] = "X"
    for y in range(8):
        g[y][7] = "X"
    prop("tile_wall", "瓷砖墙", rows(g))
    g = canvas(8, 4, "n")
    hline(g, 0, 7, 3, "N" if False else "D")
    vline(g, 4, 0, 2, "D")
    prop("tatami_floor", "榻榻米", rows(g))
    g = canvas(8, 8, "6")
    hline(g, 0, 7, 7, "5")
    vline(g, 7, 0, 7, "5")
    prop("grey_floor", "地砖", rows(g))
    g = canvas(8, 8, "w")
    for y in range(0, 8, 4):
        hline(g, 0, 7, y, "v")
    prop("office_wall", "办公室墙面", rows(g))
    g = canvas(8, 4, "<")
    hline(g, 0, 7, 0, ";")
    prop("carpet_grey", "办公地毯", rows(g))

    # ===== beach
    g = canvas(80, 6)
    for x in range(80):
        y = 2 + round(1.2 * math.sin(x / 4.0))
        for yy in range(y, 6):
            g[yy][x] = "&" if yy == y else "$"
    prop("waves", "浪花", rows(g))
    g = canvas(22, 9)
    for x in range(22):
        y = 8 - round(7 * math.sin(math.pi * x / 21))
        for yy in range(y, 9):
            g[yy][x] = ")" if (x // 3) % 2 == 0 else "Z"
    vline(g, 11, 8, 8, "<")
    top = rows(g)
    g = canvas(22, 22)
    stamp(g, 0, 0, top)
    vline(g, 11, 9, 21, "<")
    prop("beach_umbrella", "遮阳伞", rows(g))
    g = canvas(20, 7)
    for i in range(16):
        g[6 - i // 4][2 + i] = "o"
    for x in range(4, 18):
        g[5 - (x - 4) // 5][x] = ")" if x % 2 else "Z"
    vline(g, 3, 4, 6, "o")
    vline(g, 17, 3, 6, "o")
    prop("deck_chair", "躺椅", rows(g))
    prop("sun_big", "大太阳", [
        "...NNN...", ".NNNNNNN.", ".NNKNNNN.", "NNNNNNNNN", "NNNNNNNNN", "NNNNNNNNN", ".NNNNNNN.", ".NNNNNNN.",
        "...NNN..."])
    prop("seagull", "海鸥", ["kk...kk", "..k.k..", "...k..."])
    prop("island", "小岛", ["......t......", ".....lLl.....", "...lLlLlLl...", "......t......",
                            ".....!!!.....", "..!!!!!!!!!.."])

    # ===== snow mountain
    g = canvas(80, 20)
    peaks = [(14, 3, 16), (40, 0, 22), (66, 4, 15)]
    for cx, top, half in peaks:
        for y in range(top, 20):
            span = (y - top) * half // (20 - top)
            for x in range(cx - span, cx + span + 1):
                if 0 <= x < 80:
                    snowline = top + (20 - top) // 3
                    g[y][x] = ("Z" if (x - cx) < 0 else "*") if y < snowline else ("+" if x < cx else ",")
    prop("snow_peaks", "雪山", rows(g))
    prop("snow_pine", "雪松", ["....Z....", "...ZJZ...", "..JZJJZ..", "...JJJ...", "..ZJJJZ..", ".JJZJJJJ.",
                               "..JJJJJ..", ".ZJJJJJZ.", "JJJZJJJJJ", ".JJJJJJJ.", "....T....", "....T...."],
         kind="tree", level=4, price=45)
    prop("snowman", "雪人", ["..kkkk..", "..kkkk..", ".kkkkkk.", "..ZZZZ..", ".ZkZZkZ.", ".ZZ77ZZ.", "..ZZZZ..",
                             "rrrrrrr.", ".ZZZZZZ.", "ZZZkZZZZ", "ZZZZZZZZ", "ZZZkZZZZ", ".ZZZZZZ."],
         kind="ground_small", level=3, price=30)

    # ===== city rooftop / convenience store / cyber street
    g = canvas(80, 24)
    rnd = random.Random(11)
    x = 0
    while x < 80:
        w = rnd.randint(6, 12)
        h = rnd.randint(9, 23)
        fill(g, x, 24 - h, w - 1, h, ")")
        for wy in range(24 - h + 2, 24, 3):
            for wx in range(x + 1, min(x + w - 2, 80), 2):
                g[wy][wx] = "Y" if rnd.random() < 0.45 else "e"
        x += w
    prop("skyline", "城市天际线", rows(g))
    g = canvas(80, 4)
    hline(g, 0, 79, 0, "<")
    for x in range(0, 80, 6):
        vline(g, x, 0, 3, "<")
    hline(g, 0, 79, 2, ";")
    prop("rail", "天台栏杆", rows(g))
    prop("water_tank", "水塔", ["..;;;;;;;;..", ".;;;;;;;;;;.", ";<;;;;;;;;<;", ";<;;;;;;;;<;", ";<;;;;;;;;<;",
                                ".;;;;;;;;;;.", "..<......<..", "..<......<..", ".<<......<<."])
    g = canvas(40, 26)
    box(g, 0, 4, 40, 22, "a", "k")
    fill(g, 0, 0, 40, 5, "g")
    fill(g, 2, 1, 36, 3, "/")
    stamp(g, 4, 1, ["Z.Z.ZZZ.Z.Z..ZZ..ZZZ", "ZZZ.Z...Z.Z.Z....Z..", "Z.Z.ZZZ.ZZZ..ZZ..Z.."])
    box(g, 3, 7, 20, 14, "Y", "k")
    box(g, 26, 7, 11, 19, "c", "k")
    vline(g, 31, 8, 24, "k")
    for y in range(9, 20, 3):
        hline(g, 4, 21, y, "o")
    for x in range(5, 21, 3):
        g[8][x] = "r"
        g[11][x + 1] = "b"
        g[14][x] = "2"
        g[17][x + 1] = "m"
    prop("store_front", "便利店", rows(g))
    prop("street_lamp", "路灯", ["sss.", "ssss", ".<..", ".<..", ".<..", ".<..", ".<..", ".<..", ".<..", ".<..",
                                 ".<..", ".<..", ".<..", ".<..", "<<<."])
    prop("puddle", "水坑", ["..CCCCCC..", ".CC&CCCCC.", "..CCCCCC.."])
    prop("neon_sign", "霓虹招牌", ["kkkkkkkkkkkk", "k-...:..-..k", "k-.-:.:.-..k", "k---::::-..k",
                                   "k-.-:.:.---k", "kkkkkkkkkkkk"], kind="wall", level=8, price=70)
    g = canvas(12, 16)
    box(g, 0, 0, 12, 16, ";", "<")
    fill(g, 1, 1, 10, 3, "/")
    box(g, 1, 5, 7, 9, "c", "<")
    for y in range(6, 13, 2):
        for xx in range(2, 7, 2):
            g[y][xx] = ["r", "2", "b", "l"][(y + xx) % 4]
    fill(g, 9, 6, 2, 3, "k")
    fill(g, 2, 14, 8, 1, "k")
    prop("vending_machine", "自动贩卖机", rows(g), kind="floor_tall", level=6, price=70)
    prop("traffic_cone", "雪糕筒", ["...7...", "..777..", "..ZZZ..", ".77777.", ".ZZZZZ.", "7777777", "<<<<<<<"],
         kind="ground_small", level=2, price=15)
    g = canvas(16, 30)
    box(g, 2, 0, 12, 30, "e", "k")
    for y in range(2, 28, 5):
        fill(g, 4, y, 8, 3, ["-", "/", ":", "_"][(y // 5) % 4])
    prop("neon_tower", "霓虹灯牌楼", rows(g))

    # ===== fishing pond 摸鱼
    g = canvas(48, 10)
    ellipse_into(g, 23.5, 4.5, 24, 5, "C", "$")
    for (x, y) in [(10, 3), (30, 5), (38, 2)]:
        stamp(g, x, y, ["gg.", "ggg", ".g."])
    stamp(g, 20, 4, ["1"])
    prop("pond", "池塘", rows(g))
    prop("reeds", "芦苇", [".o...o.", ".o.o.o.", ".l.o.l.", "ll.l.ll", ".lLlLl.", "lLlLlLl"],
         kind="ground_small", level=2, price=12)
    g = canvas(22, 18)
    for i in range(20):
        g[17 - int(i * 0.75)][i] = "o"
    vline(g, 20, 3, 13, "x")
    stamp(g, 18, 12, [".kk.", "kZZk", ".kk."])
    prop("fishing_rod", "钓竿", rows(g))
    prop("bucket", "小水桶", [".kkkkk.", "k.....k", "kbbbbbk", "kbCCCbk", "kbbbbbk", ".kbbbk."],
         kind="ground_small", level=3, price=15)

    # ===== space
    prop("earth", "地球", ["...]]]]...", ".]]]gg]]].", "]]gggg]]]]", "]]]gg]]]g]", "]]]]]]]gg]", "]g]]]]]]]]",
                           ".]gg]]]]].", "...]]]]..."])
    for name, zh in [("star_a", "星星")]:
        prop(name, zh, [".Y.", "YNY", ".Y."])
    prop("crater", "陨石坑", ["..[[[[[[..", ".[@@@@@@[.", "[@@[[[[@@[", ".[@@@@@@[."])
    g = canvas(14, 26)
    for y in range(4, 20):
        for x in range(3, 11):
            g[y][x] = "Z"
    stamp(g, 3, 0, ["...rr...", "..rrrr..", ".rrrrrr.", "rrrrrrrr"])
    box(g, 5, 7, 4, 4, "]", "k")
    stamp(g, 0, 15, ["rr.", "rrr", "rrr", "rrr", "rr."])
    stamp(g, 11, 15, [".rr", "rrr", "rrr", "rrr", ".rr"])
    stamp(g, 4, 20, ["^^^^^^", ".^__^.", "..^^.."])
    prop("rocket", "小火箭", rows(g), kind="floor_tall", level=15, price=150)
    prop("flag", "小旗子", ["krrrr", "krrrr", "k....", "k....", "k....", "k...."], kind="ground_small", level=5,
         price=25)

    # ===== desert
    g = canvas(80, 12)
    for x in range(80):
        y1 = 5 + 2.5 * math.sin(x / 9.0)
        y2 = 8 + 2 * math.sin(x / 6.0 + 2)
        for y in range(12):
            if y >= y2:
                g[y][x] = '"'
            elif y >= y1:
                g[y][x] = "!"
    prop("dunes", "沙丘", rows(g))
    prop("saguaro", "巨人柱仙人掌", ["....l....", "...lLl...", "...lLl...", "l..lLl...", "l..lLl..l",
                                     "lL.lLl..l", "lLllLl.Ll", ".lllLllLl", "...lLll..", "...lLl...", "...lLl...",
                                     "...lLl...", "...lLl...", "...lLl...", "..llLll.."], kind="tree", level=5,
         price=40)
    prop("skull_rock", "风化石", ["..++++..", ".++,+++.", "++++,+++", "+,++++++", ",,,,,,,,"],
         kind="ground_small", level=2, price=10)

    # ===== sakura park
    prop("bench", "长椅", ["oooooooooooooooo", "OOOOOOOOOOOOOOOO", "................", "oooooooooooooooo",
                           "OOOOOOOOOOOOOOOO", ".<............<.", ".<............<."])
    g = canvas(30, 8)
    for x in range(30):
        y = round(3 - 3 * math.sin(math.pi * x / 29))
        g[y][x] = "r"
        g[y + 1][x] = "r"
        if x % 5 == 0:
            vline(g, x, y + 2, 7, "r")
    prop("arch_bridge", "小拱桥", rows(g))
    prop("petals", "落樱", ["1....1...", "...1....1", ".1...1...", "....1..1."])

    # ===== wheat field
    g = canvas(16, 18)
    stamp(g, 6, 0, ["..nn..", ".nnnn.", "nnnnnn", "..NN.."])
    stamp(g, 6, 4, ["..ZZ..", ".ZkZk.", "..ZZ..", "..ZZ.."])
    hline(g, 0, 15, 8, "o")
    stamp(g, 4, 9, ["..bbbbbb..", ".bbbbbbbb.", "..bbbbbb..", "..bbbbbb..", "...b..b..."])
    vline(g, 8, 8, 17, "o")
    prop("scarecrow", "稻草人", rows(g), kind="ground_small", level=6, price=40)
    g = canvas(18, 26)
    box(g, 5, 8, 8, 18, "a", "k")
    fill(g, 7, 20, 4, 6, "o")
    for i in range(-7, 8):
        g[8 + i][9 + i] = "O"
        g[8 - i][9 + i] = "O"
    prop("windmill", "风车", rows(g))

    # ===== campsite
    g = canvas(24, 14)
    for y in range(14):
        half = y * 11 // 13
        for x in range(12 - half, 12 + half + 1):
            g[y][x] = "'" if x < 12 else ")"
    for y in range(6, 14):
        half = (y - 6) * 3 // 8
        for x in range(12 - half, 12 + half + 1):
            g[y][x] = "k"
    prop("tent", "帐篷", rows(g))
    prop("campfire", "篝火", ["...^...", "..^_^..", ".^___^.", "..^_^..", "tTtTtTt", ".TtTtT."],
         kind="ground_small", level=4, price=30)
    prop("log_seat", "木桩凳", [".tttttt.", "tTTTTTTt", "tttttttt", "tTtttTtt", ".tttttt."])

    # ===== night market
    g = canvas(26, 22)
    for x in range(26):
        h = 6 - abs(x - 13) // 3
        for y in range(0, h):
            g[y][x] = "r" if (x // 3) % 2 == 0 else "Z"
    vline(g, 1, 6, 21, "o")
    vline(g, 24, 6, 21, "o")
    box(g, 2, 12, 22, 10, "O", "o")
    hline(g, 2, 23, 12, "U" if False else "o")
    for x in range(4, 22, 4):
        stamp(g, x, 10, ["^", "_"])
    prop("food_stall", "小吃摊", rows(g))
    rowsl = canvas(80, 7)
    for x in range(80):
        y = 1 + round(1.5 * math.sin(math.pi * (x % 20) / 20))
        rowsl[y][x] = "e"
        if x % 10 == 5:
            stamp(rowsl, x - 1, y + 1, ["hhh", "hRh", "hhh"])
    prop("red_lanterns", "红灯笼串", rows(rowsl), kind="garland", level=6, price=50)

    # ===== underwater
    prop("seaweed", "海草", [".9..", "9.9.", ".9.9", "9.9.", ".9..", "9.9.", ".9.9", "9.9.", ".9..", ".9.."],
         kind="ground_small", level=3, price=15)
    prop("coral", "珊瑚", ["0..0..0", "00.0.00", ".00000.", "..000..", "...0..."], kind="ground_small", level=5,
         price=30)
    prop("bubbles", "气泡", ["...&", "....", "..&.", "....", ".&..", "....", "&...", "...."])
    prop("fish_school", "小鱼群", [".72.....72..", "7777....777.", ".72.......72", "....72......",
                                   "...7777.....", "....72......"])
    prop("treasure_chest", "宝箱", [".oooooo.", "oOOOOOOo", "oYYYYYYo", "ooooYooo", "oOOOOOOo", "oooooooo"],
         kind="ground_small", level=10, price=80)

    # ===== bamboo
    g = canvas(20, 40)
    for x in (2, 8, 14):
        for y in range(40):
            g[y][x] = "{"
            g[y][x + 1] = "}"
            if y % 8 == 0:
                g[y][x] = g[y][x + 1] = "~" if False else "}"
        for y in range(3, 40, 8):
            stamp(g, x + 2, y, ["{{.", ".{{"])
    prop("bamboo_grove", "竹林", rows(g))
    prop("bamboo", "竹子", ["{}.", "{}{", "{}.", "}}.", "{}.", "{}{", "{}.", "}}.", "{}.", "{}.", "{}{", "}}.",
                            "{}.", "{}.", "{}.", "}}.", "{}.", "{}.", "{}.", "{}."], kind="tree", level=6, price=40)
    prop("stone_lantern", "石灯", ["..+++..", ".+++++.", "..+_+..", "..+++..", "...+...", "..+++..", ".+++++."],
         kind="ground_small", level=7, price=45)

    # ===== more trees / garlands
    prop("palm_tree", "椰子树", ["..ll....ll..", ".lLll..llLl.", "l...lllL...l", "...lLtTll...", "..l..tT..l..",
                                 ".....tT.....", "......tT....", "......tT....", ".....tT.....", ".....tT.....",
                                 "....tT......", "....tT......", "....tT......", "...ttTT....."], kind="tree",
         level=3, price=35)
    prop("maple_tree", "枫树", ["....7777....", "..77887777..", ".7778777877.", "778777787777", "777787777877",
                                ".7777777777.", "..778777778.", "....7tT77...", ".....tT.....", ".....tT.....",
                                ".....tT.....", "....ttTT...."], kind="tree", level=9, price=70)
    prop("fairy_lights", "星星灯串", ["e" * 40, ".y...y...c...y...y...c...y...y...c...y..",
                                      "...e.......e.......e.......e.......e....", "..y.c.....y.c.....y.c.....y.c.....y.c.."],
         kind="garland", level=4, price=30)
    prop("laundry_line", "晾衣绳", ["e" * 30, "..bb....rr.....mm.......nn...", "..bb...rrrr....mm......nnnn..",
                                    "..bb....rr.....mm.......nn..."], kind="garland", level=2, price=15)

    # ===== more ground smalls
    prop("sandcastle", "沙堡", ["..!.!..!.!..", "..!!!..!!!..", "..!!!!!!!!..", ".!!!k!!!k!!.", ".!!!!!!!!!!.",
                                "!!!!!kk!!!!!", "!!!!!kk!!!!!"], kind="ground_small", level=3, price=20)
    prop("beach_ball", "沙滩球", [".rrZ.", "rrZZb", "2ZZbb", "22Zbb", ".2Zb."], kind="ground_small", level=2,
         price=10)
    prop("shells", "贝壳", ["..1....", ".111.0.", "11111000", ".....00."], kind="ground_small", level=1, price=8)
    prop("mailbox", "信箱", [".rrrr.", "rrrrrr", "rZZZrr", "rrrrrr", "..o...", "..o...", "..o...", ".ooo.."],
         kind="ground_small", level=4, price=25)
    prop("gnome", "花园小矮人", ["...r...", "..rrr..", ".rrrrr.", "..ttt..", ".ZZZZZ.", ".bbbbb.", "..b.b..",
                                  ".kk.kk."], kind="ground_small", level=8, price=50)

    # ===== indoor: office 工位
    g = canvas(40, 18)
    box(g, 0, 0, 40, 18, "x", "X")
    for x in range(3, 37, 9):
        box(g, x, 2, 7, 6, "2" if x % 2 else "1", "n")
    stamp(g, 4, 3, ["kkk..", "k.k..", "kkk.."])
    prop("cubicle_wall", "工位隔板", rows(g))
    g = canvas(18, 14)
    box(g, 0, 0, 18, 12, "M", "e")
    for y in range(2, 10, 2):
        hline(g, 2, 2 + (y * 3) % 12, y, "b")
    fill(g, 7, 12, 4, 1, "e")
    fill(g, 4, 13, 10, 1, "e")
    prop("monitor", "显示器", rows(g))
    prop("coffee_cup", "咖啡杯", [".x.x.", "..x..", "ZZZZZk", "ZttZZ.k", "ZZZZZk", ".ZZZ.."],
         kind="floor_small", level=1, price=8)
    prop("sticky_notes", "便利贴墙", ["2.n.2..1", "22nn22.1", "..1..n2.", "1111.nn2", "2..2..n.", "22.22..."],
         kind="wall", level=2, price=10)
    prop("employee_award", "优秀员工奖状", ["oooooooooooo", "oZZZZZZZZZZo", "oZrrrrrrrrZo", "oZZZZZZZZZZo",
                                            "oZkkkk.kkkZo", "oZZZZZZYYZZo", "oZZZZZZYYZZo", "oooooooooooo"],
         kind="wall", level=5, price=30)
    prop("office_plant", "工位绿萝", ["..l.l..l", ".lLlLl.l", "lLl.lLl.", ".l..Ll.l", "..kZZZk.", "..ZZZZZ.",
                                      "...ZZZ.."], kind="floor_small", level=2, price=12)
    g = canvas(8, 22)
    box(g, 1, 0, 6, 22, "x", "X")
    for y in range(2, 20, 5):
        hline(g, 2, 5, y, "X")
        g[y + 2][4] = "k"
    prop("file_cabinet", "文件柜", rows(g), kind="floor_tall", level=3, price=30)

    # ===== indoor: kitchen
    g = canvas(16, 24)
    box(g, 0, 0, 16, 24, "Z", "x")
    hline(g, 1, 14, 8, "x")
    vline(g, 13, 2, 6, "X")
    vline(g, 13, 10, 16, "X")
    stamp(g, 3, 2, ["2.r", ".m."])
    prop("fridge", "冰箱", rows(g), kind="floor_tall", level=4, price=45)
    g = canvas(40, 12)
    box(g, 0, 0, 40, 12, "O", "o")
    hline(g, 0, 39, 0, "6")
    hline(g, 0, 39, 1, "5")
    for x in range(2, 32, 10):
        box(g, x, 3, 8, 8, "O", "o")
        g[7][x + 6] = "k"
    prop("counter", "橱柜台面", rows(g))
    prop("stove_pot", "小锅", ["..kkkk..", "kkxxxxkk", ".kxxxxk.", ".kxxxxk.", "..kkkk..", "..^^^^..",
                               ".^_^^_^."])
    prop("hanging_pans", "挂锅", ["e" * 20, "..e....e.....e....", "..k...kkk...kkk...", ".kkk..kxk...kxk...",
                                  ".kkk...k.....k....", "..k..............."], kind="ceiling", level=3, price=20)

    # ===== indoor: tatami room
    g = canvas(30, 16)
    box(g, 0, 0, 30, 16, "Z", "o")
    for x in range(0, 30, 6):
        vline(g, x, 0, 15, "o")
    for y in (5, 10):
        hline(g, 0, 29, y, "O")
    prop("shoji", "障子门", rows(g))
    prop("low_table", "矮桌", ["oooooooooooooooooooo", "OOOOOOOOOOOOOOOOOOOO", ".o................o.",
                               ".o................o."])
    prop("tea_set", "茶具", ["..kkk...", ".kgggk.k", ".kgggkk.", "..kkk..k"])
    prop("hanging_scroll", "挂轴", ["oooooo", ".ZZZZ.", ".ZLZZ.", ".ZLLZ.", ".ZZLZ.", ".ZZZZ.", ".ZZrZ.",
                                    "oooooo", "..k..."], kind="wall", level=6, price=40)
    prop("tatami_mat", "榻榻米垫", ["DDDDDDDDDDDDDDDDDDDDDDDD", "DnnnnnnnnnnnnnnnnnnnnnnD", "DnnnnnnnnnnDnnnnnnnnnnnD",
                                    "DnnnnnnnnnnnnnnnnnnnnnnD", "DDDDDDDDDDDDDDDDDDDDDDDD"], kind="rug", level=5,
         price=35)

    # ===== indoor: gaming room
    g = canvas(16, 24)
    box(g, 0, 0, 16, 24, "e", "k")
    for y in range(2, 22, 3):
        hline(g, 2, 13, y, [":", "/", "-"][(y // 3) % 3])
    fill(g, 2, 20, 12, 2, "k")
    prop("gaming_pc", "电竞主机", rows(g), kind="floor_tall", level=7, price=80)
    prop("rgb_strip", "RGB 灯带", ["-" * 10 + ":" * 10 + "/" * 10 + "-" * 10 + ":" * 10 + "/" * 10 + "-" * 10 + ":" * 10],
         kind="ceiling", level=5, price=35)
    prop("game_poster", "游戏海报", ["kkkkkkkkkk", "k::::::::k", "k:/:::::-k", "k::///:::k", "k::/Y/:::k",
                                     "k:::/::::k", "k-::::::/k", "k::::::::k", "kkkkkkkkkk"], kind="wall", level=4,
         price=25)
    prop("game_console", "游戏机", ["...kkkk...", "..kxxxxk..", ".kxrxxbxk.", "kxrrrxbbxk", ".kxrxxbxk.", "..kkkkkk.."],
         kind="floor_small", level=4, price=30)
    prop("bean_bag", "懒人沙发", ["...::::...", ".::::::::.", "::::::::::", ":::;;::::;", "::::::::::", ".::::::::."],
         kind="floor_small", level=6, price=45)

    # ===== indoor: cafe
    prop("menu_board", "菜单黑板", ["oooooooooooooo", "o((((((((((((o", "o(ZZZ((Z(ZZ((o", "o((((((((((((o",
                                    "o(ZZ(ZZZ((Z((o", "o((((((((((((o", "o(Z(ZZ((ZZZ((o", "oooooooooooooo"],
         kind="wall", level=3, price=25)
    g = canvas(40, 12)
    box(g, 0, 2, 40, 10, "o", "U" if False else "k")
    fill(g, 1, 3, 38, 8, "O")
    hline(g, 0, 39, 2, "t")
    stamp(g, 6, 0, ["kxk", "kxk"])
    box(g, 24, -1, 8, 4, "x", "<")
    prop("cafe_counter", "吧台", rows(g))
    prop("pendant_lamps", "吊灯", ["e" * 36, "....e..........e..........e........", "....e..........e..........e........",
                                   "...ses........ses........ses.......", "..sssss......sssss......sssss......"],
         kind="ceiling", level=4, price=30)
    prop("cake_stand", "蛋糕架", ["..ZZZZ..", ".pppppp.", ".cccccc.", "...xx...", "..xxxx.."], kind="floor_small",
         level=5, price=25)

    # ===== indoor: library / classroom
    g = canvas(40, 16)
    box(g, 0, 0, 40, 16, "(", "o")
    stamp(g, 4, 3, ["ZZZ.Z.Z.ZZZ...Z..Z", "..Z.ZZZ.Z.Z..Z.Z.Z", "ZZZ...Z.ZZZ..ZZZ..", "Z.....Z...Z..Z.Z.Z",
                    "ZZZ...Z.ZZZ.......Z"])
    hline(g, 6, 30, 11, "Z")
    prop("blackboard", "黑板", rows(g))
    prop("school_desk", "课桌", ["oooooooooooo", "OOOOOOOOOOOO", ".<........<.", ".<........<."])
    prop("globe", "地球仪", ["..]]]..", ".]gg]].", "]]]gg]]", ".]]]]].", "..]]]..", "...o...", "..ooo.."],
         kind="floor_small", level=6, price=30)
    prop("tall_bookshelf", "高书架", ["oooooooooooooo", "obmnbmlnbmnbmo", "obmnbmlnbmnbmo", "oooooooooooooo",
                                      "onbmlbnmbnmlbo", "onbmlbnmbnmlbo", "oooooooooooooo", "omlnbmbnlmbnmo",
                                      "omlnbmbnlmbnmo", "oooooooooooooo", "obnmlbmnbmlbno", "obnmlbmnbmlbno",
                                      "oooooooooooooo", "onmbnlbmnbmlno", "onmbnlbmnbmlno", "oooooooooooooo",
                                      "o............o", "oooooooooooooo"], kind="floor_tall", level=8, price=60)

    # ===== indoor: bathroom
    g = canvas(34, 12)
    box(g, 0, 3, 34, 9, "Z", "x")
    hline(g, 1, 32, 4, "&")
    for x in range(3, 31, 4):
        stamp(g, x, 1, ["&", "&&"])
    stamp(g, 23, 0, ["...O.", "..OOO", ".OOOO"])
    vline(g, 2, 11, 11, "x")
    vline(g, 31, 11, 11, "x")
    prop("bathtub", "浴缸", rows(g))
    prop("rubber_duck", "小黄鸭摆件", ["..22..", ".2k22.", ".2222O", "222222", ".2222."], kind="floor_small",
         level=2, price=10)
    prop("mirror", "镜子", [".xxxxxx.", "xCCCCCCx", "xC&CCCCx", "xCC&CCCx", "xCCCCCCx", "xCCCCCCx", ".xxxxxx."],
         kind="wall", level=3, price=20)
    prop("bath_mat", "浴室防滑垫", ["..zzzzzzzzzzzzzzzzzz..", ".zZzZzZzZzZzZzZzZzZzz.", "zzzzzzzzzzzzzzzzzzzzzz",
                                    ".zZzZzZzZzZzZzZzZzZzz.", "..zzzzzzzzzzzzzzzzzz.."], kind="rug", level=3,
         price=20)

    # ===== indoor: subway carriage
    g = canvas(80, 14)
    for x in range(0, 80, 20):
        box(g, x + 2, 0, 16, 12, "?", "<")
        hline(g, x + 3, x + 16, 5, "e")
        for k in range(3):
            g[2 + k][x + 4 + k * 4] = "Y"
    prop("subway_windows", "地铁车窗", rows(g))
    g = canvas(80, 8)
    for x in range(0, 80, 10):
        vline(g, x + 4, 0, 4, ";")
        stamp(g, x + 3, 5, ["<.<", "<.<", ".<."])
    hline(g, 0, 79, 0, ";")
    prop("hand_straps", "拉环", rows(g))
    g = canvas(80, 7)
    fill(g, 0, 0, 80, 5, "b")
    fill(g, 0, 0, 80, 1, "B" if False else "z")
    fill(g, 0, 5, 80, 2, "<")
    prop("subway_seats", "地铁座椅", rows(g))

    # ===== indoor: spaceship
    g = canvas(30, 18)
    ellipse_into(g, 14.5, 8.5, 15, 9, "?", "<")
    stamp(g, 5, 4, ["Z.....Y....."])
    stamp(g, 18, 10, ["]]", "]g"])
    stamp(g, 10, 13, ["Z......Z"])
    prop("porthole", "舷窗", rows(g))
    g = canvas(40, 10)
    box(g, 0, 0, 40, 10, ";", "<")
    for x in range(3, 37, 5):
        stamp(g, x, 3, ["/:", "-M"])
    prop("control_panel", "控制台", rows(g))
    g = canvas(8, 8, ";")
    hline(g, 0, 7, 7, "<")
    vline(g, 7, 0, 7, "<")
    g[3][3] = "<"
    prop("ship_wall", "舱壁", rows(g))

    # ===== more indoor decor
    prop("disco_ball", "迪斯科球", ["....e....", "....e....", "..xZxZx..", ".ZxZxZxZ.", ".xZxZxZx.", "..ZxZxZ..",
                                    "...xZx..."], kind="ceiling", level=10, price=80)
    prop("ceiling_fan", "吊扇", ["......e......", "......e......", "oooooo<oooooo", ".....<<<.....",
                                 "......s......"], kind="ceiling", level=3, price=25)
    prop("paper_cranes", "千纸鹤", ["e" * 24, "..e.....e.....e.....e...", "..e.....e.....e.....e...",
                                    ".1Q1...2b2...1Q1...2b2..", "..1.....2.....1.....2..."], kind="ceiling",
         level=7, price=45)
    prop("tv", "电视", ["kkkkkkkkkkkkkk", "kMMMMMMMMMMMMk", "kMMbMMMMMMMMMk", "kMMMMMMlMMMMMk", "kMMMMMllLMMMMk",
                        "kkkkkkkkkkkkkk", ".....kkkk....."], kind="wall", level=6, price=50)
    prop("dartboard", "飞镖盘", ["..kkkk..", ".krZZrk.", "krZrrZrk", "kZrkkrZk", "kZrkkrZk", "krZrrZrk", ".krZZrk.",
                                 "..kkkk.."], kind="wall", level=4, price=20)
    prop("arcade_machine", "街机", ["kkkkkkkkkk", "k--::://-k", "kkkkkkkkkk", "keMMMMMMek", "keMbMMlMek",
                                    "keMMMMMMek", "kkkkkkkkkk", "ke.r..b.ek", "kkkkkkkkkk", "keeeeeeeek",
                                    "keeeeeeeek", "keeeeeeeek", "keeeeeeeek", "keeeeeeeek", "kkkkkkkkkk"],
         kind="floor_tall", level=11, price=90)
    prop("coat_rack", "衣帽架", ["...oo...", "..o..o..", ".bo..or.", ".bb.orr.", ".bb..rr.", "....o...", "....o...",
                                 "....o...", "....o...", "....o...", "....o...", "....o...", "....o...", "...ooo..",
                                 "..o.o.o."], kind="floor_tall", level=5, price=35)
    prop("cat_bed", "猫窝", ["..kkkkkkkk..", ".kmmmmmmmmk.", "kmQQQQQQQQmk", "kmmmmmmmmmmk", ".kkkkkkkkkk."],
         kind="floor_small", level=3, price=20)
    prop("gift_box", "礼物盒", ["..rr.rr..", "...rrr...", "mmmmrmmmm", "mmmmrmmmm", "rrrrrrrrr", "mmmmrmmmm",
                                "mmmmrmmmm"], kind="floor_small", level=8, price=40)
    prop("trash_can", "分类垃圾桶", ["gggg.bbbb", "gkkg.bkkb", "gggg.bbbb", "gggg.bbbb", "gggg.bbbb"],
         kind="floor_small", level=2, price=10)
    prop("rainbow_rug", "彩虹地毯", ["..rrrrrrrrrrrrrrrrrrrrrr..", ".7777777777777777777777777.",
                                     "222222222222222222222222222", ".lllllllllllllllllllllllll.",
                                     "..bbbbbbbbbbbbbbbbbbbbbbb.."], kind="rug", level=9, price=60)


    # ===== v0.3b: rainy bus stop, farm, autumn, picnic, mine cave
    g = canvas(34, 24)
    fill(g, 0, 0, 34, 2, "<")
    fill(g, 1, 2, 32, 1, "b")
    for x in (1, 32):
        vline(g, x, 3, 23, "<")
    box(g, 3, 4, 28, 12, "&", ";")
    hline(g, 4, 29, 9, ";")
    fill(g, 6, 17, 22, 2, "o")
    vline(g, 8, 19, 23, "<")
    vline(g, 25, 19, 23, "<")
    prop("bus_shelter", "公交候车亭", rows(g))
    prop("bus_sign", "站牌", [".bbbbb.", "bZZZZZb", "bZbbZZb", "bZZZZZb", ".bbbbb.", "...<...", "...<...", "...<...",
                              "...<...", "...<...", "...<...", "...<...", "..<<<.."], kind="ground_small", level=2,
         price=10)
    prop("umbrella_red", "红雨伞", ["...rrrrr...", ".rrrrrrrrr.", "rrrZrrrZrrr", ".....k.....", ".....k.....",
                                    ".....k.....", "....kk....."], kind="ground_small", level=3, price=15)
    g = canvas(26, 20)
    for y in range(8):
        half = y * 13 // 8
        for x in range(13 - half, 13 + half):
            g[y][x] = "J" if y in (0, 7) else "i"
    box(g, 2, 8, 22, 12, "r", "J")
    box(g, 8, 11, 10, 9, "Z", "J")
    for i in range(9):
        g[11 + i][8 + i] = "Z"
        g[19 - i][8 + i] = "Z"
    prop("barn", "红谷仓", rows(g))
    g = canvas(16, 6)
    for x in range(0, 16, 4):
        stamp(g, x, 0, [".g.", "ggg", ".7."])
    hline(g, 0, 15, 3, "D")
    hline(g, 0, 15, 4, "d")
    hline(g, 0, 15, 5, "D")
    prop("crop_rows", "菜畦", rows(g), kind="ground_small", level=4, price=25)
    prop("hay_bale", "干草垛", ["..||||||..", ".|~|~|~||.", "||||||||||", "|~|~|~|~||", "||||||||||"],
         kind="ground_small", level=3, price=15)
    prop("chicken", "小鸡", ["..r...", ".ZZ...", "ZkZZO.", ".ZZZZ.", "..ZZZZ", "..O.O."], kind="ground_small",
         level=5, price=25)
    g = canvas(80, 6)
    for x in range(80):
        if x % 4 != 3:
            g[3][x] = "o"
        if x % 8 == 0:
            vline(g, x, 0, 5, "O")
    prop("farm_fence", "田园栅栏", rows(g))
    prop("fallen_leaves", "落叶", ["7.....8..7", "..8.7.....", ".7....7.8.", "8..7.....7"])
    prop("ginkgo_tree", "银杏树", ["....2222....", "..22n22222..", ".2222n2222n.", "22n222222222", "2222222n2222",
                                   ".22222222n2.", "..2n22222...", "....2tT2....", ".....tT.....", ".....tT.....",
                                   ".....tT.....", "....ttTT...."], kind="tree", level=7, price=60)
    prop("leaf_pile", "落叶堆", ["...7.8...", "..78787..", ".8787878.", "787878787"], kind="ground_small", level=2,
         price=10)
    g = canvas(30, 6)
    for y in range(6):
        for x in range(30):
            g[y][x] = "r" if ((x // 3) + (y // 2)) % 2 == 0 else "Z"
    prop("picnic_blanket", "野餐垫", rows(g))
    prop("picnic_basket", "野餐篮", ["..oooo..", ".o....o.", "oOOOOOOo", "oOoOoOOo", "oOOOOOOo", ".oooooo."],
         kind="ground_small", level=3, price=20)
    prop("kite_high", "高空风筝", ["...b...", "..bQb..", ".bQQQb.", "..bQb..", "...e...", "....e..", "...e...", "..e...."])
    g = canvas(8, 8, ",")
    speckle(g, ["+"], 0.25, 21)
    prop("cave_rock", "岩壁", rows(g))
    g = canvas(80, 6)
    for x in range(80):
        h = 2 + int(2 * abs(math.sin(x / 3.3)))
        for y in range(h):
            g[y][x] = ","
    prop("stalactites", "钟乳石", rows(g))
    prop("crystal", "水晶簇", ["...:..", "..::..", ".:/:.:", ".:/::/", ":://::", "++++++"], kind="ground_small",
         level=6, price=40)
    prop("torch", "火把", [".^.", "^_^", ".^.", ".t.", ".t.", ".t.", ".t."], kind="ground_small", level=2, price=10)
    g = canvas(18, 10)
    box(g, 1, 0, 16, 6, "<", ",")
    fill(g, 2, 1, 14, 2, "Y")
    for x in (4, 13):
        stamp(g, x - 1, 6, [".k.", "k;k", ".k."])
    hline(g, 0, 17, 9, "o")
    prop("minecart", "矿车", rows(g))
    g = canvas(80, 2)
    hline(g, 0, 79, 0, "<")
    for x in range(0, 80, 4):
        g[1][x] = "o"
        g[1][x + 1] = "o"
    prop("rail_track", "铁轨", rows(g))


SCENES_V3 = """
# ================= v0.3 户外 =================
scene beach 躺平沙滩
sky
place sun_big 62 3 back only=dawn,day,dusk
place moon 62 3 back only=night
place cloud 8 4 back
place seagull 30 6 back only=dawn,day,dusk
place island 4 15 back
tile sea_tile 0 20 80 6 back
place waves 0 18 back
tile sand_tile 0 26 80 19 back
place beach_umbrella 52 13 back
place deck_chair 56 30 back
slot beach_tree 椰子树 tree 12 35 bottom back default=palm_tree
slot beach_garland 晾晒 garland 18 10 top back default=none
pet 32 26 crop=3
slot beach_front_a 沙滩左 ground_small 8 45 bottom front default=sandcastle
slot beach_front_b 沙滩右 ground_small 70 45 bottom front default=beach_ball
slot beach_front_c 沙滩中 ground_small 24 45 bottom front default=shells
end

scene snow_mountain 雪山
sky
place moon 66 2 back only=night
place cloud 20 3 back
place snow_peaks 0 10 back
tile snow_tile 0 30 80 15 back
place snow_pine 60 20 back
place snow_pine 70 22 back
slot snow_tree 雪松 tree 12 36 bottom back default=snow_pine
slot snow_garland 彩饰 garland 30 4 top back default=none
pet 32 26 crop=3
slot snow_front_a 雪地左 ground_small 8 45 bottom front default=snowman
slot snow_front_b 雪地右 ground_small 66 45 bottom front default=none
end

scene rooftop 天台吹风
sky
place moon 66 2 back only=night
place cloud 6 4 back only=dawn,day,dusk
place skyline 0 12 back
tile grey_floor 0 36 80 9 back
place water_tank 62 24 back
place rail 0 32 back
slot roof_garland 灯串 garland 0 6 top back default=fairy_lights
pet 32 26 crop=3
slot roof_front_a 天台左 ground_small 8 45 bottom front default=traffic_cone
slot roof_front_b 天台右 ground_small 54 45 bottom front default=none
end

scene convenience_store 雨夜便利店
sky
place skyline 0 4 back
place store_front 36 9 back
tile pavement 0 35 80 4 back
tile road_tile 0 39 80 6 back
place street_lamp 8 20 back
place puddle 60 41 back
slot store_tall 门口摆设 floor_tall 24 35 bottom back default=vending_machine
pet 20 26 crop=3
slot store_front_a 路边 ground_small 4 45 bottom front default=traffic_cone
slot store_front_b 路边右 ground_small 74 45 bottom front default=none
end

scene cyber_street 赛博街头
tile night_wall_tile 0 0 80 45 back
place neon_tower 2 4 back
place neon_tower 62 2 back
place skyline 0 14 back
tile road_tile 0 38 80 7 back
slot cyber_wall 霓虹墙 wall 40 10 center back default=neon_sign
slot cyber_tall 街角 floor_tall 24 38 bottom back default=vending_machine
pet 34 25 crop=3
slot cyber_front 街边 ground_small 56 45 bottom front default=traffic_cone
end

scene fishing_pond 摸鱼池塘
sky
place sun 64 3 back only=dawn,day,dusk
place moon 64 3 back only=night
place cloud 10 6 back
place hills 0 18 back
tile lawn 0 30 80 15 back
place pond 30 32 back
place fishing_rod 50 22 back
slot pond_tree 岸边树 tree 10 36 bottom back default=tree
pet 34 24 crop=3
slot pond_front_a 岸边左 ground_small 6 45 bottom front default=reeds
slot pond_front_b 岸边右 ground_small 70 45 bottom front default=bucket
slot pond_front_c 草丛 ground_small 22 45 bottom front default=reeds
end

scene moon_base 月球基地
tile space_sky 0 0 80 45 back
place earth 60 4 back
place star_a 20 6 back
place star_a 44 12 back
place star_a 8 18 back
tile moon_tile 0 32 80 13 back
place crater 50 36 back
place crater 12 40 back
slot moon_tall 发射台 floor_tall 68 32 bottom back default=rocket
pet 32 25 crop=3
slot moon_front 插旗 ground_small 20 45 bottom front default=flag
end

scene desert 沙漠
sky
place sun_big 10 3 back only=dawn,day,dusk
place moon 10 3 back only=night
place dunes 0 20 back
tile sand_tile 0 32 80 13 back
slot desert_tree 仙人掌 tree 66 37 bottom back default=saguaro
pet 32 26 crop=3
slot desert_front_a 沙地左 ground_small 8 45 bottom front default=skull_rock
slot desert_front_b 沙地右 ground_small 52 45 bottom front default=none
end

scene sakura_park 樱花公园
sky
place sun 66 3 back only=dawn,day,dusk
place moon 66 3 back only=night
place cloud 30 5 back
place hills 0 20 back
tile lawn 0 32 80 13 back
place arch_bridge 46 26 back
place bench 6 30 back
place petals 30 8 back
place petals 60 14 back
slot park_tree 樱花树 tree 70 37 bottom back default=cherry_tree
pet 28 26 crop=3
slot park_front_a 花坛左 ground_small 6 45 bottom front default=flowers
slot park_front_b 花坛右 ground_small 60 45 bottom front default=stone_lantern
end

scene wheat_field 麦田
sky
place sun 12 3 back only=dawn,day,dusk
place moon 12 3 back only=night
place cloud 40 4 back
place hills 0 18 back
place windmill 58 6 back
tile wheat_tile 0 30 80 15 back
slot wheat_garland 晾衣 garland 4 10 top back default=none
pet 30 26 crop=3
slot wheat_front_a 田埂左 ground_small 10 45 bottom front default=scarecrow
slot wheat_front_b 田埂右 ground_small 66 45 bottom front default=none
end

scene campsite 星空露营
sky
place moon 64 3 back only=night
place sun 64 3 back only=dawn,day,dusk
place hills 0 18 back
place snow_pine 4 20 back
place snow_pine 70 18 back
tile lawn 0 32 80 13 back
place tent 50 20 back
place log_seat 20 36 back
slot camp_garland 营地灯串 garland 0 4 top back default=fairy_lights
pet 30 26 crop=3
slot camp_front_a 篝火 ground_small 14 45 bottom front default=campfire
slot camp_front_b 营地右 ground_small 74 45 bottom front default=none
end

scene night_market 夜市
tile night_wall_tile 0 0 80 45 back
place skyline 0 8 back
slot market_garland 灯笼 garland 0 0 top back default=red_lanterns
place food_stall 2 16 back
place food_stall 54 16 back
tile pavement 0 38 80 7 back
pet 32 25 crop=3
slot market_front 摊位前 ground_small 30 45 bottom front default=none
end

scene underwater 海底世界
tile deep_sea 0 0 80 45 back
place bubbles 10 4 back
place bubbles 60 10 back
place fish_school 50 6 back
tile sand_tile 0 36 80 9 back
slot sea_tree 海草丛 tree 70 38 bottom back default=none
pet 32 24 crop=3
slot sea_front_a 海底左 ground_small 8 45 bottom front default=coral
slot sea_front_b 海底中 ground_small 24 45 bottom front default=seaweed
slot sea_front_c 海底右 ground_small 62 45 bottom front default=treasure_chest
end

scene bamboo_forest 竹林小径
sky
place moon 40 2 back only=night
place bamboo_grove 0 0 back
place bamboo_grove 60 0 back
tile lawn 0 34 80 11 back
place dirt_patch 25 39 back
slot bamboo_tree 竹子 tree 24 36 bottom back default=bamboo
pet 34 26 crop=3
slot bamboo_front_a 石灯 ground_small 56 45 bottom front default=stone_lantern
slot bamboo_front_b 小径 ground_small 10 45 bottom front default=mushrooms
end

# ================= v0.3 室内 =================
scene office 打工人工位
tile office_wall 0 0 80 30 back
tile carpet_grey 0 30 80 15 back
place cubicle_wall 20 6 back
place monitor 44 14 back
slot office_wall_slot 隔板 wall 10 10 center back default=sticky_notes
slot office_tall 柜子 floor_tall 74 40 bottom back default=file_cabinet
slot office_ceiling 吊饰 ceiling 40 0 top back default=none
pet 26 26 crop=0
slot office_front_a 桌面 floor_small 66 44 bottom front default=coffee_cup
slot office_front_b 角落 floor_small 6 45 bottom front default=office_plant
end

scene kitchen 小厨房
tile tile_wall 0 0 80 30 back
tile grey_floor 0 30 80 15 back
place counter 36 22 back
place stove_pot 50 14 back
place window 6 4 back
slot kitchen_ceiling 挂饰 ceiling 50 0 top back default=hanging_pans
slot kitchen_tall 冰箱位 floor_tall 74 40 bottom back default=fridge
pet 20 26 crop=0
slot kitchen_front 地面 floor_small 6 45 bottom front default=trash_can
end

scene tatami 和室
tile wallpaper 0 0 80 30 back
tile tatami_floor 0 30 80 15 back
place shoji 48 6 back
place window 6 6 back
slot tatami_wall 壁龛 wall 36 12 center back default=hanging_scroll
slot tatami_rug 坐垫区 rug 40 43 bottom back default=tatami_mat
pet 32 26 crop=0
place low_table 4 38 front
place tea_set 10 34 front
slot tatami_front 角落 floor_small 66 45 bottom front default=cushion
end

scene gaming_room 电竞房
tile night_wall_tile 0 0 80 32 back
tile carpet_grey 0 32 80 13 back
slot game_ceiling 灯带 ceiling 0 0 top back default=rgb_strip
slot game_wall_a 海报 wall 14 12 center back default=game_poster
slot game_wall_b 墙面 wall 54 12 center back default=neon_sign
slot game_tall 主机位 floor_tall 72 40 bottom back default=gaming_pc
pet 32 26 crop=0
slot game_front_a 地面左 floor_small 8 45 bottom front default=bean_bag
slot game_front_b 地面右 floor_small 60 45 bottom front default=game_console
end

scene cafe 街角咖啡馆
tile wallpaper 0 0 80 30 back
tile floor 0 30 80 15 back
place cafe_counter 40 24 back
slot cafe_ceiling 吊灯 ceiling 40 0 top back default=pendant_lamps
slot cafe_wall 黑板 wall 16 12 center back default=menu_board
pet 22 26 crop=0
slot cafe_front_a 桌面 floor_small 64 44 bottom front default=cake_stand
slot cafe_front_b 门口 floor_small 6 45 bottom front default=potted_plant
end

scene classroom 放学后的教室
tile wallpaper 0 0 80 30 back
tile floor 0 30 80 15 back
place blackboard 20 4 back
place window 62 6 back
slot class_tall 书架 floor_tall 8 40 bottom back default=tall_bookshelf
slot class_ceiling 吊饰 ceiling 40 0 top back default=ceiling_fan
pet 34 26 crop=0
place school_desk 58 36 front
slot class_front 讲台角 floor_small 66 35 bottom front default=globe
end

scene bathroom 泡泡浴室
tile tile_wall 0 0 80 30 back
tile grey_floor 0 30 80 15 back
place bathtub 44 26 back
slot bath_wall 镜子 wall 20 12 center back default=mirror
slot bath_rug 地垫 rug 30 43 bottom back default=bath_mat
pet 22 26 crop=0
slot bath_front 浴缸边 floor_small 62 30 bottom front default=rubber_duck
end

scene subway 早高峰地铁
tile wallpaper 0 0 80 45 back
place subway_windows 0 6 back
place hand_straps 0 0 back
place subway_seats 0 30 back
tile grey_floor 0 37 80 8 back
pet 32 26 crop=0
slot subway_front 车厢角 floor_small 66 45 bottom front default=none
end

scene spaceship 星际飞船
tile ship_wall 0 0 80 45 back
place porthole 8 4 back
place porthole 46 4 back
place control_panel 20 30 back
slot ship_ceiling 舱顶 ceiling 40 0 top back default=none
pet 32 26 crop=0
slot ship_front 舱内 floor_small 68 45 bottom front default=none
end

# ================= v0.3b 户外 =================
scene bus_stop 雨天车站
sky
place skyline 0 6 back
tile pavement 0 34 80 4 back
tile road_tile 0 38 80 7 back
place bus_shelter 40 10 back
place puddle 14 41 back
slot bus_front_a 站牌 ground_small 10 38 bottom back default=bus_sign
pet 46 22 crop=3
slot bus_front_b 路边 ground_small 72 45 bottom front default=umbrella_red
end

scene farm 小农场
sky
place sun 66 3 back only=dawn,day,dusk
place moon 66 3 back only=night
place cloud 20 5 back
place hills 0 16 back
place barn 50 10 back
tile lawn 0 30 80 15 back
place farm_fence 0 26 back
slot farm_tree 果树 tree 10 34 bottom back default=apple_tree
pet 30 26 crop=3
slot farm_front_a 菜地 ground_small 14 45 bottom front default=crop_rows
slot farm_front_b 草垛 ground_small 58 45 bottom front default=hay_bale
slot farm_front_c 院子 ground_small 72 45 bottom front default=chicken
end

scene autumn_woods 秋日枫林
sky
place sun 10 3 back only=dawn,day,dusk
place moon 10 3 back only=night
place hills 0 18 back
place maple_tree 58 20 back
place maple_tree 68 24 back
tile lawn 0 32 80 13 back
place fallen_leaves 20 36 back
place fallen_leaves 52 40 back
slot autumn_tree 大树 tree 14 36 bottom back default=ginkgo_tree
pet 32 26 crop=3
slot autumn_front_a 落叶 ground_small 60 45 bottom front default=leaf_pile
slot autumn_front_b 林边 ground_small 6 45 bottom front default=mushrooms
end

scene picnic 野餐草地
sky
place sun 64 3 back only=dawn,day,dusk
place moon 64 3 back only=night
place cloud 8 6 back
place kite_high 46 4 back
place hills 0 18 back
tile lawn 0 30 80 15 back
place picnic_blanket 24 38 back
slot picnic_tree 树荫 tree 70 34 bottom back default=tree
slot picnic_garland 风筝 garland 6 2 top back default=none
pet 31 25 crop=3
slot picnic_front_a 野餐篮 ground_small 58 45 bottom front default=picnic_basket
slot picnic_front_b 花丛 ground_small 8 45 bottom front default=flowers
end

scene mine_cave 矿洞探险
tile cave_rock 0 0 80 45 back
place stalactites 0 0 back
place rail_track 0 40 back
place minecart 56 31 back
slot cave_front_a 火把 ground_small 10 38 bottom back default=torch
pet 32 25 crop=3
slot cave_front_b 水晶 ground_small 22 45 bottom front default=crystal
slot cave_front_c 角落 ground_small 74 45 bottom front default=crystal
end
"""
