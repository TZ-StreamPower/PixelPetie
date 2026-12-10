#!/usr/bin/env python3
"""Author the PixelPetie cast: every species, every expression frame, skins and accessories.

All characters are original designs. Frames are composed from a species body
(ears, markings, paws) plus an expression painter that works on the shared
face grid, so every species gets the full expression set.

    python3 tools/authoring/make_cast.py        # rewrites assets/sprites/*.sprite
    python3 tools/sprite_compiler.py --preview docs/images/sprites_preview.png

Shared 16x16 layout (row, col):
    rows 0-2   head-top features (ears, sprout, hair)
    row 3      head top outline, rows 4-11 face/body, row 12 paws, rows 13-15 desk
    eyes       (6..7, 5) and (6..7, 10)
    mouth      (8..9, 7..8)
    cheeks     (8, 4) and (8, 11)
"""
from __future__ import annotations

from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
OUT = ROOT / "assets" / "sprites"

# --------------------------------------------------------------------- palette
PALETTE = """\
K 2B2233 outline
W F6EBD9 body
S E3D3BC body_shade
P F2A7B5 cheek
R C8505A mouth
L 7CB342 leaf
D 8A5A3C desk
G B8BEC8 keyboard
Z 9EC9F0 snore
H 3A3F4B headphone_band
C 4FC3C7 headphone_cup
Y FFD54F gold
O F59E42 orange
B 5B8DEF blue
b 3B5BA8 navy
M E06C9F magenta
T FFFFFF white
X 8C8C99 grey
x C9CCD6 light_grey
N 8B5A3C hat_brown
n E3C27A straw
r D94545 red
g 5DBB63 green
Q FF6F8E heart
I 1E1A24 ink
A C9A27E accent
a 8A6A4E accent_dark
E FFF8EE muzzle
F F6EBD9 pattern
V 7A4FB5 purple
v B9A3E8 lilac
J 3C8D5A forest
j A8E06A lime
U 6B4A2E leather
u D8B48A tan
e 4D4D59 charcoal
"""

LABELS = [
    ("idle_open", "发呆"), ("idle_blink", "眨眼"), ("tap_left", "左爪"), ("tap_right", "右爪"),
    ("eat", "吃东西"), ("sleep", "睡觉"), ("happy", "开心"), ("love", "喜欢"), ("hungry", "饿了"),
    ("work_left", "工作左"), ("work_right", "工作右"), ("yawn", "打哈欠"), ("look_left", "看左边"),
    ("look_right", "看右边"), ("celebrate", "庆祝"), ("pat", "被摸头"), ("sad", "难过"), ("cry", "大哭"),
    ("angry", "生气"), ("shock", "震惊"), ("smug", "得意"), ("dizzy", "晕乎乎"), ("laugh", "大笑"),
    ("shy", "害羞"), ("speechless", "无语"), ("sweat", "尴尬"), ("wave", "打招呼"),
    ("rage", "暴走"), ("starry", "星星眼"), ("wink", "放电"), ("pout", "委屈"), ("sleepy", "犯困"),
]

BODY = [
    "................",
    "................",
    "................",
    "....KKKKKKKK....",
    "...KWWWWWWWWK...",
    "..KWWWWWWWWWWK..",
    "..KWWWWWWWWWWK..",
    "..KWWWWWWWWWWK..",
    "..KWWWWWWWWWWK..",
    "..KWWWWWWWWWWK..",
    "..KSWWWWWWWWSK..",
    "..KSSWWWWWWSSK..",
    ".KWWKSSSSSSKWWK.",
    "DDDDDDDDDDDDDDDD",
    "GKGGKGGKGGKGGKGG",
    "DDDDDDDDDDDDDDDD",
]

Grid = list[list[str]]


def grid(rows: list[str]) -> Grid:
    return [list(r) for r in rows]


def rows_of(g: Grid) -> list[str]:
    return ["".join(r) for r in g]


def put(g: Grid, pts, ch: str) -> None:
    for r, c in pts:
        if 0 <= r < 16 and 0 <= c < 16:
            g[r][c] = ch


def fx(g: Grid, pts, ch: str) -> None:
    """Effects only paint transparent pixels so they never cover ears or hats."""
    for r, c in pts:
        if 0 <= r < 16 and 0 <= c < 16 and g[r][c] == ".":
            g[r][c] = ch


def mirror_pts(pts):
    return [(r, 15 - c) for r, c in pts]


def sym(pts):
    return list(pts) + mirror_pts(pts)


def setrow(g: Grid, r: int, text: str) -> None:
    for c, ch in enumerate(text):
        if ch != " ":
            g[r][c] = ch


# --------------------------------------------------------------------- species
class Species:
    id = ""
    zh = ""
    blurb = ""
    paw = "W"          # colour char of the paws
    eyes = "dot"       # neutral eye style: dot | sleepy | brow
    cheeks = True

    def base(self) -> Grid:
        g = grid(BODY)
        self.top(g)
        self.marks(g)
        return g

    def top(self, g: Grid) -> None:
        pass

    def marks(self, g: Grid) -> None:
        pass

    def neutral_mouth(self, g: Grid) -> None:
        put(g, [(8, 7), (8, 8)], "K")

    def hungry_top(self, g: Grid) -> None:
        pass


class Mochi(Species):
    id, zh, blurb = "mochi", "麻薯", "软乎乎的原住民，头顶的嫩芽会随心情摇摆"

    def top(self, g):
        setrow(g, 0, ".....LL..LL.....")
        setrow(g, 1, "......LLLL......")
        setrow(g, 2, ".......KK.......")

    def hungry_top(self, g):
        setrow(g, 0, "................")
        setrow(g, 1, "....LLL..LLL....")


class Daifuku(Mochi):
    id, zh, blurb = "daifuku", "草莓大福", "头顶一颗草莓的麻薯亲戚，自带甜味"

    def top(self, g):
        setrow(g, 0, ".......LL.......")
        setrow(g, 1, "......rrrr......")
        setrow(g, 2, ".....rrYrrr.....")

    def hungry_top(self, g):
        setrow(g, 1, "......LL........")
        setrow(g, 2, ".....rrrr.......")


class Sakuramochi(Mochi):
    id, zh, blurb = "sakuramochi", "樱叶饼", "裹着一片叶子当披肩，春天限定的麻薯"

    def top(self, g):
        setrow(g, 1, "...........L....")
        setrow(g, 2, "..........LLL...")

    def marks(self, g):
        put(g, [(3, 11), (4, 11), (4, 12), (5, 12), (6, 12), (7, 12)], "L")
        put(g, [(4, 13), (5, 13), (6, 13), (7, 13), (8, 13)], "J")


class Cat(Species):
    id, zh, blurb = "cat", "猫猫", "高冷三秒就破功，最爱被挠下巴"

    def top(self, g):
        setrow(g, 1, "..KK........KK..")
        setrow(g, 2, "..KPK......KPK..")
        setrow(g, 3, "..KPPKKKKKKPPK..")
        setrow(g, 4, "..KWWWWWWWWWWK..")

    def marks(self, g):
        put(g, [(4, 6), (4, 9), (5, 7), (5, 8)], "A")           # forehead stripes
        put(g, [(4, 10), (4, 11), (4, 12), (5, 11), (5, 12)], "a")  # patch (calico / tuxedo)
        put(g, [(10, 3), (11, 3)], "A")
        put(g, sym([(8, 1), (9, 0)]), "x")                      # whiskers

    def neutral_mouth(self, g):
        put(g, [(8, 7), (8, 8)], "P")
        put(g, [(9, 6), (9, 9)], "K")
        put(g, [(9, 7), (9, 8)], "W")


class OfficeCat(Cat):
    id, zh, blurb = "office_cat", "打工喵", "领带一系就开工，黑眼圈是加班勋章"
    eyes = "sleepy"
    cheeks = False

    def marks(self, g):
        super().marks(g)
        put(g, [(8, 4), (8, 5), (8, 10), (8, 11)], "S")           # tired eye bags
        put(g, [(11, 5), (11, 6), (11, 9), (11, 10)], "T")       # shirt collar
        put(g, [(11, 7), (11, 8), (12, 7), (12, 8)], "b")         # tie
        put(g, [(0, 8), (1, 7)], "K")                            # stressed hair strand


class Dog(Species):
    id, zh, blurb = "dog", "狗子", "热情过载，尾巴摇成螺旋桨"

    def marks(self, g):
        left = [(3, 2), (3, 3), (4, 1), (4, 2), (5, 0), (5, 1), (6, 0), (6, 1), (7, 0), (7, 1), (8, 1)]
        dark = [(3, 2), (4, 1), (5, 0), (6, 0), (7, 0), (8, 1)]
        put(g, sym(left), "A")
        put(g, sym(dark), "a")
        put(g, [(8, 6), (8, 9), (9, 5), (9, 6), (9, 7), (9, 8), (9, 9), (9, 10), (10, 6), (10, 7), (10, 8),
                (10, 9)], "E")                                    # muzzle
        put(g, [(4, 6), (5, 9), (10, 4), (11, 11)], "F")         # spots (dalmatian)

    def neutral_mouth(self, g):
        put(g, [(8, 7), (8, 8)], "K")
        put(g, [(9, 6), (9, 9)], "K")
        put(g, [(10, 7)], "P")


class Mouse(Species):
    id, zh, blurb = "mouse", "鼠鼠", "囤货达人，腮帮子永远塞得满满"

    def top(self, g):
        setrow(g, 1, ".KKK........KKK.")
        setrow(g, 2, "KPPPK......KPPPK")
        setrow(g, 3, "KPPPKKKKKKKKPPPK")
        setrow(g, 4, ".KKKWWWWWWWWKKK.")

    def marks(self, g):
        put(g, sym([(8, 3), (9, 3), (9, 4)]), "E")               # puffy cheeks
        put(g, sym([(8, 1), (9, 0)]), "x")

    def neutral_mouth(self, g):
        put(g, [(8, 7), (8, 8)], "P")
        put(g, [(9, 7), (9, 8)], "T")
        put(g, [(10, 7), (10, 8)], "K")


class Bunny(Species):
    id, zh, blurb = "bunny", "兔兔", "耳朵是心情雷达，紧张时会竖成天线"

    def top(self, g):
        setrow(g, 0, "....KK....KK....")
        setrow(g, 1, "...KPK....KPK...")
        setrow(g, 2, "...KPK....KPK...")

    def marks(self, g):
        put(g, [(10, 6), (10, 7), (10, 8), (10, 9), (11, 7), (11, 8)], "E")

    def neutral_mouth(self, g):
        put(g, [(8, 7), (8, 8)], "P")
        put(g, [(9, 6), (9, 9)], "K")


class Frog(Species):
    id, zh, blurb = "frog", "呱呱", "雨天限定好心情，一开口就是呱"

    def top(self, g):
        setrow(g, 1, "...KKK....KKK...")
        setrow(g, 2, "..KWEWK..KWEWK..")
        setrow(g, 3, "..KWWWKKKKWWWK..")

    def marks(self, g):
        put(g, [(10, 5), (10, 6), (10, 7), (10, 8), (10, 9), (10, 10), (11, 6), (11, 7), (11, 8), (11, 9)], "E")

    def neutral_mouth(self, g):
        put(g, [(8, 5), (8, 10), (9, 6), (9, 7), (9, 8), (9, 9)], "K")


class Penguin(Species):
    id, zh, blurb = "penguin", "企鹅", "社恐但礼貌，走路一摇一摆"
    paw = "A"

    def top(self, g):
        setrow(g, 2, "......K.K.......")

    def marks(self, g):
        setrow(g, 4, "...KAAAAAAAAK...")
        setrow(g, 5, "..KAAWWWWWWAAK..")
        for r in range(6, 10):
            setrow(g, r, "..KAWWWWWWWWAK..")
        setrow(g, 10, "..KAAWWWWWWAAK..")
        setrow(g, 11, "..KAAAWWWWAAAK..")
        setrow(g, 12, ".KAAKOOAAOOKAAK.")

    def neutral_mouth(self, g):
        put(g, [(8, 7), (8, 8), (9, 7), (9, 8)], "O")


class Bear(Species):
    id, zh, blurb = "lazy_bear", "躺平熊", "人生信条：能躺着绝不坐着"
    eyes = "sleepy"
    cheeks = False

    def top(self, g):
        setrow(g, 2, "...KK......KK...")
        setrow(g, 3, "..KAKKKKKKKKAK..")

    def marks(self, g):
        put(g, [(8, 6), (8, 7), (8, 8), (8, 9), (9, 6), (9, 7), (9, 8), (9, 9), (10, 7), (10, 8)], "E")
        put(g, [(8, 4), (8, 11)], "S")                            # eye bags
        put(g, sym([(6, 4), (7, 4)]), "F")                        # panda patches (skin-dependent)

    def neutral_mouth(self, g):
        put(g, [(8, 7), (8, 8)], "K")
        put(g, [(10, 7), (10, 8)], "K")


class Rage(Species):
    id, zh, blurb = "rage_face", "爆表脸", "表情永远比剧情夸张十倍"
    eyes = "brow"
    cheeks = False

    def top(self, g):
        setrow(g, 1, "......KKKK......")
        setrow(g, 2, "....KKWWWWKK....")
        setrow(g, 3, "...KWWWWWWWWK...")
        setrow(g, 4, "..KWWWWWWWWWWK..")

    def neutral_mouth(self, g):
        put(g, [(9, 6), (9, 7), (9, 8), (9, 9)], "K")


class Jinx(Species):
    id, zh, blurb = "jinx", "倒霉蛋", "出门必踩水坑，但永远乐观"

    def top(self, g):
        setrow(g, 0, "........K.......")
        setrow(g, 1, ".......K.K......")
        setrow(g, 2, ".......K........")

    def marks(self, g):
        put(g, [(4, 9), (4, 11)], "n")                            # plaster
        put(g, [(4, 10)], "u")


class Bean(Species):
    id, zh, blurb = "silly_bean", "憨憨豆", "脑子里只装得下一件事：吃"
    eyes = "brow"

    def marks(self, g):
        put(g, [(4, 6), (4, 7), (4, 8), (4, 9)], "E")             # hilum
        put(g, [(5, 6), (5, 9)], "A")

    def neutral_mouth(self, g):
        put(g, [(8, 7), (8, 8)], "K")
        put(g, [(9, 7), (9, 8)], "R")


class Ghost(Species):
    id, zh, blurb = "ghost", "飘飘", "怕黑的小幽灵，晚上会自己发光"

    def top(self, g):
        setrow(g, 2, "................")

    def marks(self, g):
        setrow(g, 12, ".KWWKWKWWKWKWWK.")
        put(g, [(11, 4), (11, 11)], "W")


class Duck(Species):
    id, zh, blurb = "duck", "小黄鸭", "洗澡搭子，遇事先嘎一声"
    paw = "O"

    def top(self, g):
        setrow(g, 1, ".......KK.......")
        setrow(g, 2, "......K..K......")

    def marks(self, g):
        setrow(g, 12, ".KOOKSSSSSSKOOK.")

    def neutral_mouth(self, g):
        put(g, [(8, 6), (8, 7), (8, 8), (8, 9)], "O")
        put(g, [(9, 7), (9, 8)], "O")


class Panda(Species):
    id, zh, blurb = "panda", "熊猫", "国宝级摸鱼选手，竹子管够就不闹"
    paw = "A"
    cheeks = False

    def top(self, g):
        setrow(g, 1, "..AAA......AAA..")
        setrow(g, 2, ".AAAAA....AAAAA.")
        setrow(g, 3, "..AAKKKKKKKKAA..")

    def marks(self, g):
        put(g, sym([(5, 5), (6, 4), (7, 4), (8, 4), (8, 5), (6, 6), (7, 6), (5, 4)]), "a")   # eye patches
        put(g, sym([(10, 3), (11, 3), (11, 4)]), "A")                 # arms
        setrow(g, 12, ".KAAKSSSSSSKAAK.")

    def neutral_mouth(self, g):
        put(g, [(8, 7), (8, 8)], "K")
        put(g, [(9, 7), (9, 8)], "W")


class Capybara(Species):
    id, zh, blurb = "capybara", "卡皮巴拉", "情绪稳定第一名，头顶橘子也不慌"
    eyes = "sleepy"
    cheeks = False

    def top(self, g):
        setrow(g, 0, "........g.......")
        setrow(g, 1, ".......OOO......")
        setrow(g, 2, "...KK.OOOOO.KK..")
        setrow(g, 3, "..KKKKOOOOOKKK..")
        setrow(g, 4, "..KWWWWWWWWWWK..")

    def marks(self, g):
        put(g, [(8, 5), (8, 6), (8, 7), (8, 8), (8, 9), (8, 10), (9, 5), (9, 6), (9, 7), (9, 8), (9, 9), (9, 10),
                (10, 6), (10, 7), (10, 8), (10, 9)], "E")             # wide muzzle

    def neutral_mouth(self, g):
        put(g, [(8, 6), (8, 9)], "K")                                 # nostrils
        put(g, [(10, 7), (10, 8)], "K")


SPECIES = [Mochi(), Daifuku(), Sakuramochi(), Cat(), Dog(), Mouse(), Bunny(), Frog(), Penguin(), Duck(),
           Ghost(), OfficeCat(), Bear(), Rage(), Jinx(), Bean(), Panda(), Capybara()]

# --------------------------------------------------------------------- faces
LE, RE = 5, 10  # eye columns


def eyes_dot(g, dx=0):
    put(g, [(6, LE + dx), (7, LE + dx), (6, RE + dx), (7, RE + dx)], "K")


def eyes_neutral(sp: Species, g, dx=0):
    if sp.eyes == "sleepy":
        put(g, [(6, 4 + dx), (6, 5 + dx), (6, 9 + dx), (6, 10 + dx)], "K")
        put(g, [(7, LE + dx), (7, RE + dx)], "K")
    elif sp.eyes == "brow":
        put(g, [(5, 4), (5, 5), (5, 10), (5, 11)], "K")
        eyes_dot(g, dx)
    else:
        eyes_dot(g, dx)


def eyes_closed(g):
    put(g, [(7, 4), (7, 5), (7, 10), (7, 11)], "K")


def eyes_happy(g):  # ^ ^
    put(g, [(6, 5), (6, 10), (7, 4), (7, 6), (7, 9), (7, 11)], "K")


def eyes_content(g):  # v v
    put(g, [(6, 4), (6, 6), (6, 9), (6, 11), (7, 5), (7, 10)], "K")


def cheeks(sp: Species, g, ch="P"):
    if sp.cheeks:
        put(g, [(8, 4), (8, 11)], ch)


def mouth_open(g):
    put(g, [(8, 6), (8, 9)], "K")
    put(g, [(8, 7), (8, 8)], "R")
    put(g, [(9, 7), (9, 8)], "K")


def paw_left_up(sp: Species, g):
    p = sp.paw
    put(g, [(9, 1), (9, 2), (9, 3), (10, 0), (10, 3), (11, 1), (11, 2), (11, 3)], "K")
    put(g, [(10, 1), (10, 2)], p)
    setrow(g, 12, "..KSS")
    if sp.paw == "A":
        put(g, [(12, 3), (12, 4)], "A")


def paw_right_wave(sp: Species, g):
    p = sp.paw
    put(g, [(4, 14), (5, 13), (5, 15), (6, 13), (6, 15), (7, 14)], "K")
    put(g, [(5, 14), (6, 14)], p)
    put(g, [(8, 13)], "K")
    setrow(g, 12, "           SSK..")


def sparkle(g, pts=((0, 1), (1, 0), (1, 2), (2, 1))):
    fx(g, pts, "Y")


def frame(sp: Species, name: str) -> list[str]:
    g = sp.base()
    if name == "idle_open":
        eyes_neutral(sp, g)
        sp.neutral_mouth(g)
        cheeks(sp, g)
    elif name == "idle_blink":
        eyes_closed(g)
        sp.neutral_mouth(g)
        cheeks(sp, g)
    elif name == "tap_left":
        eyes_neutral(sp, g)
        mouth_open(g)
        cheeks(sp, g)
        paw_left_up(sp, g)
    elif name == "eat":
        eyes_happy(g)
        put(g, [(8, 6), (8, 9), (9, 7), (9, 8)], "K")
        put(g, [(8, 7), (8, 8)], "R")
        cheeks(sp, g)
    elif name == "sleep":
        eyes_closed(g)
        put(g, [(9, 7), (9, 8)], "K")
        cheeks(sp, g)
        fx(g, [(0, 12), (0, 13), (0, 14), (1, 13), (2, 12), (2, 13), (2, 14), (1, 15), (3, 15)], "Z")
    elif name == "happy":
        eyes_happy(g)
        mouth_open(g)
        cheeks(sp, g)
        sparkle(g)
        sparkle(g, mirror_pts([(0, 1), (1, 0), (1, 2), (2, 1)]))
    elif name == "love":
        eyes_happy(g)
        mouth_open(g)
        put(g, [(8, 3), (8, 4), (8, 11), (8, 12)], "P")
        fx(g, [(0, 12), (0, 14), (1, 12), (1, 13), (1, 14), (2, 13), (1, 1), (0, 0), (0, 2), (1, 2)], "Q")
    elif name == "hungry":
        sp.hungry_top(g)
        put(g, [(6, 6), (6, 9), (7, 5), (7, 10)], "K")
        put(g, [(8, 7), (8, 8), (9, 6), (9, 9)], "K")
        cheeks(sp, g)
        fx(g, [(4, 13), (5, 14), (4, 14), (3, 13)], "B")
    elif name == "work_left":
        put(g, [(7, LE), (7, RE), (6, 4), (6, 11)], "K")
        put(g, [(8, 7), (8, 8)], "K")
        cheeks(sp, g)
        paw_left_up(sp, g)
    elif name == "yawn":
        eyes_closed(g)
        put(g, [(8, 6), (8, 9), (9, 6), (9, 9), (10, 7), (10, 8)], "K")
        put(g, [(8, 7), (8, 8), (9, 7), (9, 8)], "R")
        cheeks(sp, g)
    elif name == "look_left":
        eyes_neutral(sp, g, dx=-1)
        sp.neutral_mouth(g)
        cheeks(sp, g)
    elif name == "celebrate":
        eyes_happy(g)
        mouth_open(g)
        cheeks(sp, g)
        for (r, c, ch) in [(0, 1, "Y"), (0, 14, "B"), (1, 3, "Q"), (1, 12, "g"), (2, 0, "B"), (2, 15, "Y"),
                           (0, 4, "g"), (0, 11, "Q"), (3, 1, "Y"), (3, 14, "Q"), (0, 7, "M"), (1, 9, "Y")]:
            fx(g, [(r, c)], ch)
    elif name == "pat":
        eyes_content(g)
        put(g, [(8, 3), (8, 4), (8, 11), (8, 12)], "P")
        put(g, [(9, 7), (9, 8)], "K")
        fx(g, [(0, 12), (0, 14), (1, 12), (1, 13), (1, 14), (2, 13)], "Q")
    elif name == "sad":
        put(g, [(6, 4), (5, 5), (5, 10), (6, 11)], "K")
        put(g, [(7, LE), (7, RE)], "K")
        put(g, [(9, 6), (8, 7), (8, 8), (9, 9)], "K")
        fx(g, [(4, 14), (5, 14)], "B")
    elif name == "cry":
        put(g, [(6, 4), (6, 5), (6, 6), (6, 9), (6, 10), (6, 11)], "K")
        put(g, [(7, 5), (8, 5), (9, 5), (10, 5), (7, 10), (8, 10), (9, 10), (10, 10)], "B")
        put(g, [(8, 7), (8, 8), (10, 7), (10, 8)], "K")
        put(g, [(9, 7), (9, 8)], "R")
        fx(g, [(11, 1), (12, 0), (11, 14), (12, 15)], "B")
    elif name == "angry":
        put(g, [(5, 4), (6, 5), (5, 11), (6, 10)], "K")
        put(g, [(7, LE), (7, RE), (7, 4), (7, 11)], "K")
        put(g, [(9, 6), (8, 7), (8, 8), (9, 9)], "K")
        cheeks(sp, g, "r")
        fx(g, [(0, 12), (0, 14), (2, 12), (2, 14), (1, 13)], "r")
    elif name == "shock":
        put(g, [(5, LE), (6, LE), (7, LE), (5, RE), (6, RE), (7, RE)], "K")
        put(g, [(8, 7), (8, 8), (9, 6), (9, 9), (10, 7), (10, 8)], "K")
        put(g, [(9, 7), (9, 8)], "R")
        fx(g, [(0, 14), (1, 14), (3, 14), (0, 1), (1, 1), (3, 1)], "Y")
    elif name == "smug":
        put(g, [(6, 4), (6, 5), (6, 6), (6, 9), (6, 10), (6, 11)], "K")
        put(g, [(7, LE), (7, RE)], "K")
        put(g, [(9, 7), (9, 8), (8, 9)], "K")
        cheeks(sp, g)
        sparkle(g, mirror_pts([(0, 1), (1, 0), (1, 2), (2, 1)]))
    elif name == "dizzy":
        put(g, [(6, 4), (6, 6), (7, 5), (8, 4), (8, 6)], "K")
        put(g, [(6, 9), (6, 11), (7, 10), (8, 9), (8, 11)], "K")
        put(g, [(10, 6), (9, 7), (10, 8), (9, 9)], "K")
        fx(g, [(1, 2), (0, 7), (1, 13), (2, 0), (2, 15)], "Y")
        fx(g, [(0, 4), (0, 11)], "B")
    elif name == "laugh":
        put(g, [(6, 4), (7, 5), (8, 4), (6, 11), (7, 10), (8, 11)], "K")
        put(g, [(8, 6), (8, 7), (8, 8), (8, 9), (9, 6), (9, 9), (10, 7), (10, 8)], "K")
        put(g, [(9, 7), (9, 8)], "R")
        fx(g, [(5, 0), (6, 1), (5, 15), (6, 14)], "B")
        sparkle(g)
    elif name == "shy":
        put(g, [(7, 4), (7, LE), (7, 10), (7, 11)], "K")
        put(g, [(8, 3), (8, 4), (8, 11), (8, 12), (9, 4), (9, 11)], "P")
        put(g, [(9, 7), (10, 8)], "K")
        fx(g, [(1, 13), (1, 15), (2, 13), (2, 14), (2, 15), (3, 14)], "Q")
    elif name == "speechless":
        put(g, [(7, 4), (7, 5), (7, 6), (7, 9), (7, 10), (7, 11)], "K")
        put(g, [(9, 7), (9, 8)], "K")
        fx(g, [(2, 11), (2, 13), (2, 15)], "K")
    elif name == "sweat":
        eyes_dot(g)
        put(g, [(9, 6), (8, 7), (9, 8), (8, 9)], "K")
        cheeks(sp, g)
        fx(g, [(3, 13), (4, 13), (4, 14), (5, 13), (5, 14)], "B")
        fx(g, [(4, 0), (5, 1)], "B")
    elif name == "wave":
        eyes_happy(g)
        mouth_open(g)
        cheeks(sp, g)
        paw_right_wave(sp, g)
        fx(g, [(2, 15), (3, 15), (2, 12)], "Y")
    elif name == "rage":
        put(g, [(5, 4), (6, 5), (5, 11), (6, 10), (7, 4), (7, LE), (7, RE), (7, 11)], "K")
        put(g, [(8, 5), (8, 6), (8, 7), (8, 8), (8, 9), (8, 10), (9, 5), (9, 10), (10, 6), (10, 7), (10, 8), (10, 9)], "K")
        put(g, [(9, 6), (9, 7), (9, 8), (9, 9)], "T")
        put(g, [(9, 3), (9, 4), (9, 11), (9, 12)], "r")
        fx(g, [(0, 12), (0, 14), (2, 12), (2, 14), (1, 13)], "r")
        fx(g, [(1, 0), (0, 1), (2, 1), (2, 2), (1, 15), (3, 15), (3, 0)], "x")
    elif name == "starry":
        for c in (LE, RE):
            put(g, [(5, c), (6, c - 1), (6, c), (6, c + 1), (7, c)], "Y")
        mouth_open(g)
        cheeks(sp, g)
        sparkle(g)
        sparkle(g, mirror_pts([(0, 1), (1, 0), (1, 2), (2, 1)]))
    elif name == "wink":
        put(g, [(7, 4), (6, 5), (7, 6), (6, RE), (7, RE)], "K")
        put(g, [(9, 6), (10, 7), (10, 8), (9, 9)], "K")
        cheeks(sp, g)
        fx(g, [(2, 13), (2, 15), (3, 13), (3, 14), (3, 15), (4, 14)], "Q")
    elif name == "pout":
        put(g, [(6, 4), (5, 5), (5, 10), (6, 11)], "K")
        eyes_dot(g)
        put(g, [(8, LE), (8, RE)], "B")
        put(g, [(8, 8), (9, 7), (10, 8)], "K")
        if sp.cheeks:
            put(g, [(8, 3), (8, 4), (8, 11), (8, 12), (9, 4), (9, 11)], "P")
    elif name == "sleepy":
        put(g, [(6, 4), (6, 5), (6, 6), (6, 9), (6, 10), (6, 11), (7, LE), (7, RE)], "K")
        put(g, [(9, 7), (9, 8)], "K")
        cheeks(sp, g)
        fx(g, [(1, 13), (1, 14), (2, 14), (3, 13), (3, 14)], "Z")
    else:
        raise KeyError(name)
    out = rows_of(g)
    assert len(out) == 16 and all(len(r) == 16 for r in out), (sp.id, name)
    return out


MIRRORS = {"tap_right": "tap_left", "work_right": "work_left", "look_right": "look_left"}

# --------------------------------------------------------------------- skins
# skin <id> <zh> level= price= [char=RRGGBB ...]
SKINS = {
    "mochi": [
        ("mochi", "麻薯", 1, 0, {}),
        ("peach", "蜜桃", 2, 30, dict(W="FFD3C2", S="F2B4A0")),
        ("lemon", "柠檬", 3, 40, dict(W="FFF1A8", S="F2DC7A")),
        ("matcha", "抹茶", 5, 60, dict(W="CFE8B8", S="AFCF95", L="4E8A3A")),
        ("taro", "香芋", 7, 80, dict(W="D9C6EE", S="BBA3D8", L="8E6BBF")),
        ("sakura", "樱花", 9, 100, dict(W="FFE0EA", S="F7C3D3", L="E889A8")),
        ("mint", "薄荷", 12, 120, dict(W="C8F1E4", S="A3DCC9", L="3FA88A")),
        ("cocoa", "可可", 15, 150, dict(W="D2AD8A", S="B48D6A")),
        ("starry", "星夜", 25, 300, dict(W="8C9CE0", S="7182C8", L="F2D06B")),
        ("strawberry", "草莓牛奶", 4, 50, dict(W="FFC4CF", S="F29FB0", L="5DBB63")),
        ("sesame", "黑芝麻", 6, 70, dict(W="A39AA8", S="857C8C", P="E0A0B0")),
        ("pumpkin", "南瓜", 8, 80, dict(W="FFC07A", S="E89F55", L="3C8D5A")),
        ("blueberry", "蓝莓", 10, 100, dict(W="B8C8F8", S="96A8E6", L="5B8DEF")),
        ("caramel", "焦糖布丁", 11, 110, dict(W="FFE39A", S="D8A055", L="8B5A3C")),
        ("snowball", "雪球", 14, 140, dict(W="FFFFFF", S="DCE8F5", L="9EC9F0")),
        ("lava", "岩浆", 20, 220, dict(W="FF9E6E", S="E5603A", L="FFD54F", P="FFE07A")),
        ("jelly", "葡萄果冻", 18, 180, dict(W="C9A3F0", S="A77ED8", L="5DBB63")),
    ],
    "daifuku": [
        ("daifuku", "草莓大福", 1, 0, dict(W="FFF4F4", S="F2DADA")),
        ("mango_daifuku", "芒果大福", 6, 60, dict(W="FFF7DE", S="F2E1B0", r="FFB02E", Y="FFE07A")),
        ("grape_daifuku", "葡萄大福", 9, 90, dict(W="F3ECFF", S="DCD0F2", r="7A4FB5", Y="B9A3E8")),
    ],
    "sakuramochi": [
        ("sakuramochi", "樱叶饼", 2, 20, dict(W="FFD6E2", S="F2B5C8")),
        ("kashiwa", "槲叶饼", 7, 70, dict(W="F6F2E6", S="E0D8C2", L="5E8A3A", J="3C5D2A")),
    ],
    "cat": [
        ("orange_cat", "橘猫", 1, 0, dict(W="F8B26A", S="E09450", A="D9822F", a="F8B26A", F="F8B26A")),
        ("tuxedo_cat", "奶牛猫", 3, 30, dict(W="FFFFFF", S="E6E6EE", A="FFFFFF", a="3A3A44", F="FFFFFF")),
        ("black_cat", "黑猫", 5, 50, dict(W="6A6478", S="57516A", A="57516A", a="6A6478", K="1A1622", P="F28AA8")),
        ("calico_cat", "三花", 7, 70, dict(W="FFFBF2", S="EDE2CF", A="F0A050", a="4A4048")),
        ("siamese_cat", "暹罗", 9, 90, dict(W="F5E6CC", S="D9C4A0", A="8A6A4E", a="8A6A4E", P="C89A84")),
        ("tabby_cat", "狸花", 4, 40, dict(W="C8B49A", S="A8957C", A="6E5A44", a="C8B49A")),
        ("blue_cat", "蓝猫", 12, 120, dict(W="A8B4C8", S="8E9AB0", A="8E9AB0", a="A8B4C8")),
        ("ragdoll_cat", "布偶", 14, 140, dict(W="FBFAF7", S="E6E3DE", A="8AA0C8", a="B8A08A")),
    ],
    "dog": [
        ("shiba", "柴犬", 1, 0, dict(W="F2A65A", S="D98B40", A="E08E3E", a="B86A2A", E="FFF4E2", F="F2A65A")),
        ("husky", "哈士奇", 4, 40, dict(W="9AA4B4", S="808A9A", A="6E7888", a="4E5868", E="FFFFFF", F="9AA4B4")),
        ("samoyed", "萨摩耶", 6, 60, dict(W="FFFFFF", S="E8ECF2", A="F2F2F6", a="C9CCD6", E="FFFFFF", F="FFFFFF")),
        ("dalmatian", "斑点狗", 8, 80, dict(W="FFFFFF", S="E8E8EE", A="3A3A44", a="2B2233", E="FFFFFF", F="3A3A44")),
        ("choco_lab", "巧克力拉布拉多", 10, 100, dict(W="A0704C", S="86583A", A="7A5032", a="5E3A22", E="C8946A", F="A0704C")),
        ("corgi", "柯基", 3, 30, dict(W="F2B46E", S="E09650", A="E09650", a="B8723A", E="FFFFFF", F="F2B46E")),
        ("white_dog", "小白", 2, 20, dict(W="FAFAF7", S="E6E4DE", A="E8C9A0", a="C8A880", E="FFFFFF", F="FAFAF7")),
    ],
    "mouse": [
        ("hamster", "金丝熊", 1, 0, dict(W="F2C27A", S="E0A85A", E="FFF6E6")),
        ("white_mouse", "小白鼠", 3, 30, dict(W="FFFFFF", S="E6E6EE", E="FFFFFF")),
        ("grey_mouse", "灰鼠鼠", 5, 50, dict(W="B4B0C0", S="9A96A8", E="DAD6E6")),
        ("silver_hamster", "银狐仓鼠", 8, 80, dict(W="E6E9F0", S="C8CDD8", E="FFFFFF", P="F7B8C6")),
    ],
    "bunny": [
        ("white_bunny", "小白兔", 1, 0, dict(W="FFFFFF", S="E8E8F0")),
        ("brown_bunny", "巧克力兔", 4, 40, dict(W="C89A72", S="A87C56", E="F2DCC4")),
        ("grey_bunny", "灰兔", 6, 60, dict(W="B8B8C4", S="9C9CAA")),
        ("sakura_bunny", "樱花兔", 11, 110, dict(W="FFE0EA", S="F7C3D3", P="F28AB0")),
    ],
    "frog": [
        ("green_frog", "青蛙", 1, 0, dict(W="8FD16A", S="6EB54E", E="E6F5C4")),
        ("pink_frog", "粉蛙", 5, 50, dict(W="F7A8C4", S="E088A8", E="FFE6EF", P="F06A9A")),
        ("golden_frog", "金蟾", 16, 200, dict(W="FFD54F", S="E6B530", E="FFF3C4", P="F59E42")),
    ],
    "penguin": [
        ("penguin", "小企鹅", 1, 0, dict(W="FFFFFF", S="E6EAF2", A="3A4258")),
        ("emperor", "帝企鹅", 9, 90, dict(W="FFFFFF", S="E6EAF2", A="2E3448", P="FFC44F")),
        ("rockhopper", "跳岩企鹅", 13, 130, dict(W="FFFFFF", S="E6EAF2", A="40445A", P="F2A7B5")),
    ],
    "duck": [
        ("rubber_duck", "小黄鸭", 1, 0, dict(W="FFE45C", S="F2C933")),
        ("white_duck", "大白鹅", 6, 60, dict(W="FFFFFF", S="E8E8EE")),
        ("mallard", "绿头鸭", 10, 100, dict(W="5DBB63", S="3C8D5A")),
    ],
    "panda": [
        ("giant_panda", "熊猫", 1, 0, dict(W="FAFAF7", S="E2E2E6", A="3E3A46", a="77708A")),
        ("red_panda", "小熊猫", 4, 50, dict(W="E9894A", S="C86A30", A="5A2E1E", a="FFFFFF")),
        ("brown_panda", "棕色熊猫", 12, 120, dict(W="F2E6D8", S="DCCBB6", A="7A5A44", a="8A6A54")),
    ],
    "capybara": [
        ("capybara", "卡皮巴拉", 1, 0, dict(W="B88A5E", S="9C6F48", E="A47A50")),
        ("yuzu_capybara", "柚子卡皮", 3, 40, dict(W="C9A27A", S="AD8660", E="B48C64", O="F2D04A")),
        ("onsen_capybara", "泡汤卡皮", 9, 90, dict(W="C88E6A", S="AC7250", E="B47E5C", O="FF8A5A", g="9EC9F0")),
    ],
    "ghost": [
        ("ghost", "飘飘", 2, 0, dict(W="F4F6FF", S="D8DEF4")),
        ("glow_ghost", "荧光飘飘", 13, 130, dict(W="D4FFE8", S="A8F0C8", P="9EF0B0")),
        ("pumpkin_ghost", "南瓜飘飘", 17, 170, dict(W="FFD8A8", S="F2B070")),
    ],
    "office_cat": [
        ("office_cat", "打工喵", 1, 0, dict(W="B8BCC8", S="9EA2B0", A="8E92A0", a="B8BCC8", F="B8BCC8")),
        ("friday_cat", "周五打工喵", 8, 80, dict(W="F8B26A", S="E09450", A="D9822F", a="F8B26A", F="F8B26A", b="D94545")),
        ("boss_cat", "老板喵", 22, 250, dict(W="6A6478", S="57516A", A="57516A", a="6A6478", b="FFD54F")),
    ],
    "lazy_bear": [
        ("brown_bear", "躺平熊", 1, 0, dict(W="B07C52", S="96643E", A="7A5032", E="E6C8A0", F="B07C52")),
        ("panda", "躺平熊猫", 5, 60, dict(W="FFFFFF", S="E8E8EE", A="2B2233", E="FFFFFF", F="5A5664")),
        ("polar_bear", "躺平北极熊", 9, 90, dict(W="F4F8FF", S="DCE4F0", A="C8D4E6", E="FFFFFF", F="F4F8FF")),
        ("honey_bear", "蜂蜜熊", 12, 120, dict(W="E8B05A", S="CC9440", A="A86E2A", E="FFE6A8", F="E8B05A")),
    ],
    "rage_face": [
        ("rage_white", "爆表脸", 1, 0, dict(W="FFFFFF", S="E6E6EE")),
        ("rage_red", "爆表红温脸", 6, 60, dict(W="FF9E8E", S="F07A6A")),
        ("rage_green", "爆表绿脸", 11, 110, dict(W="BDE8A0", S="9AD07C")),
    ],
    "jinx": [
        ("jinx", "倒霉蛋", 1, 0, dict(W="FFE0C4", S="F2C6A4")),
        ("jinx_tan", "晒黑倒霉蛋", 7, 70, dict(W="E0B48A", S="C8986C")),
    ],
    "silly_bean": [
        ("edamame", "毛豆", 1, 0, dict(W="A8D86E", S="8CC050", A="7AA844", E="D8F0B0")),
        ("red_bean", "红豆", 4, 40, dict(W="D4786A", S="B85E52", A="A04A40", E="F2B8A8")),
        ("soybean", "黄豆", 6, 60, dict(W="F2D68A", S="DAB86A", A="C8A050", E="FFF0C4")),
        ("coffee_bean", "咖啡豆", 10, 100, dict(W="A7774F", S="8A5E3A", A="6E4426", E="D8B48A")),
    ],
}

# --------------------------------------------------------------------- accessories
E16 = "................"


def ov(d):
    rows = [E16] * 16
    for r, v in d.items():
        rows[r] = v.ljust(16, ".")
    return rows


HEADPHONES = ov({2: "....HHHHHHHH....", 3: "...H........H...", 4: "..H..........H..", 5: ".CC..........CC.",
                 6: ".CC..........CC.", 7: ".CC..........CC."})

OVERLAYS = [
    # v0.2
    ("headphones", "耳机", "head", 1, 0, False, HEADPHONES),
    ("straw_hat", "草帽", "head", 3, 40, False, ov({1: ".....nnnnnn.....", 2: "....nnnnnnnn....", 3: "....rrrrrrrr....", 4: ".NnnnnnnnnnnnnN."})),
    ("party_hat", "派对帽", "head", 2, 25, False, ov({0: ".......YY.......", 1: ".......MM.......", 2: "......MBBM......", 3: ".....MMMMMM....."})),
    ("crown", "小王冠", "head", 20, 200, False, ov({1: "....Y..YY..Y....", 2: "....YY.YY.YY....", 3: "....YYYrrYYY...."})),
    ("beanie", "毛线帽", "head", 6, 50, False, ov({0: ".......TT.......", 1: ".....BBBBBB.....", 2: "....BBBBBBBB....", 3: "...bbbbbbbbbb..."})),
    ("flower_clip", "小花发夹", "head", 1, 15, False, ov({2: "............Q...", 3: "...........QYQ..", 4: "............Q..."})),
    ("round_glasses", "圆框眼镜", "face", 4, 35, False, ov({5: "....III..III....", 6: "...I...II...I...", 7: "...I...II...I...", 8: "....III..III...."})),
    ("sunglasses", "墨镜", "face", 8, 60, False, ov({6: "...ITIIIITIII...", 7: "...IIII..IIII..."})),
    ("star_sticker", "星星贴纸", "face", 2, 10, False, ov({7: "...........Y....", 8: "..........YYY...", 9: "...........Y...."})),
    ("bow_tie", "领结", "neck", 2, 20, False, ov({10: ".....r....r.....", 11: ".....rrMMrr.....", 12: ".....r....r....."})),
    ("bell_collar", "铃铛项圈", "neck", 5, 40, False, ov({11: "...rrrrrrrrrr...", 12: ".......YY......."})),
    ("star_necklace", "星星项链", "neck", 10, 80, False, ov({11: "....x......x....", 12: ".....xxYYxx.....", 13: ".......YY......."})),
    ("wings", "小翅膀", "back", 12, 120, True, ov({5: "TT............TT", 6: "TTT..........TTT", 7: "xTT..........TTx", 8: ".xT..........Tx.", 9: "..x..........x.."})),
    ("cape", "小披风", "back", 7, 70, True, ov({6: "..rrrrrrrrrrrr..", 7: ".rrrrrrrrrrrrrr.", 8: ".rrrrrrrrrrrrrr.", 9: ".rrrrrrrrrrrrrr.", 10: ".rrrrrrrrrrrrrr.", 11: ".rrrrrrrrrrrrrr.", 12: "rrrrrrrrrrrrrrrr"})),
    ("balloon", "气球", "back", 3, 20, False, ov({0: "............QQ..", 1: "...........QTQQ.", 2: "...........QQQQ.", 3: "............QQ..", 4: ".............x..", 5: "..............x.", 6: "..............x.", 7: "..............x.", 8: "..............x.", 9: "..............x.", 10: ".............x..", 11: ".............x.."})),
    # v0.3 head
    ("hard_hat", "打工安全帽", "head", 2, 20, False, ov({0: "......YYYY......", 1: ".....YYTYYY.....", 2: "....YYYYYYYY....", 3: "..OOOOOOOOOOOO.."})),
    ("chef_hat", "厨师帽", "head", 4, 35, False, ov({0: ".....TTTTTT.....", 1: "....TTxTTxTT....", 2: "....TTTTTTTT....", 3: ".....xxxxxx....."})),
    ("wizard_hat", "巫师帽", "head", 14, 140, False, ov({0: "........VV......", 1: ".......VVVY.....", 2: "......VVYVVV....", 3: "..vvvvvvvvvvvv.."})),
    ("halo", "小光环", "head", 16, 160, False, ov({0: ".....YYYYYY.....", 1: "....Y......Y....", 2: ".....YYYYYY....."})),
    ("flower_crown", "花环", "head", 6, 55, False, ov({2: "...Q.Y.Q.Y.Q....", 3: "..gQgYgQgYgQg..."})),
    ("frog_hat", "青蛙帽", "head", 9, 85, False, ov({0: "...KK......KK...", 1: "..KTKgggggKTKg..", 2: "..ggggggggggggg.", 3: "..jjjjjjjjjjjj.."})),
    ("bunny_band", "兔耳发箍", "head", 5, 45, False, ov({0: "....TT....TT....", 1: "....TP....TP....", 2: "....TP....TP....", 3: "...MMMMMMMMMM..."})),
    ("ahoge_antenna", "天线呆毛", "head", 3, 25, False, ov({0: "........r.......", 1: "........x.......", 2: "........x......."})),
    ("cowboy_hat", "牛仔帽", "head", 12, 120, False, ov({0: ".....UUUUUU.....", 1: ".....UUuuUU.....", 2: "U...UUUUUUUU...U", 3: ".UUUUUUUUUUUUUU."})),
    ("headband", "必胜头巾", "head", 3, 20, False, ov({4: "...TTTTrrTTTTT..", 5: "..............TT", 6: ".............T.T"})),
    # v0.3 face
    ("face_mask", "口罩", "face", 2, 15, False, ov({8: "..xTTTTTTTTTTx..", 9: "...TTTxxxxTTT...", 10: "....TTTTTTTT...."})),
    ("heart_glasses", "爱心眼镜", "face", 7, 65, False, ov({5: "...QQ.QQQQ.QQ...", 6: "...QQQQ..QQQQ...", 7: "....QQ....QQ...."})),
    ("monocle", "单片眼镜", "face", 13, 130, False, ov({5: ".........YYY....", 6: "........Y...Y...", 7: "........Y...Y...", 8: ".........YYY....", 9: "............Y...", 10: ".............Y.."})),
    ("mustache", "小胡子", "face", 6, 40, False, ov({9: ".....eeeeee.....", 10: "....ee....ee...."})),
    ("vr_goggles", "VR 眼镜", "face", 18, 180, False, ov({5: "..eeeeeeeeeeee..", 6: "..eBBBBeeBBBBe..", 7: "..eBBBBeeBBBBe..", 8: "..eeeeeeeeeeee.."})),
    ("pixel_shades", "像素墨镜", "face", 10, 90, False, ov({6: "..IIIIIIIIIIII..", 7: "...ITIIIITIII...", 8: "...IIII..IIII..."})),
    # v0.3 neck
    ("work_badge", "打工人工牌", "neck", 2, 15, False, ov({9: "..B..........B..", 10: "...B........B...", 11: "....BBBBBBBB....", 12: "......TTTT......", 13: "......TBBT......"})),
    ("scarf", "红围巾", "neck", 5, 40, False, ov({10: "..rrrrrrrrrrrr..", 11: "..rTrTrTrTrTrr..", 12: "...........rr...", 13: "...........rr..."})),
    ("pearl_necklace", "珍珠项链", "neck", 11, 110, False, ov({11: "...T.T.T.T.T.T..", 12: "......T.T.T....."})),
    ("bib", "吃饭围兜", "neck", 3, 20, False, ov({10: "....TTTTTTTT....", 11: "....TQTTTTQT....", 12: ".....TTTTTT....."})),
    # v0.3 back
    ("backpack", "小书包", "back", 4, 35, True, ov({6: ".OO..........OO.", 7: "OOOO........OOOO", 8: "OObO........ObOO", 9: "OOOO........OOOO", 10: "OOOO........OOOO", 11: ".OO..........OO."})),
    ("salted_fish", "咸鱼", "back", 8, 66, False, ov({7: "..............x.", 8: ".............xXx", 9: ".............xXx", 10: ".............xXx", 11: "..............x.", 12: ".............x.x"})),
    ("leaf_umbrella", "荷叶伞", "back", 6, 50, True, ov({0: "....gggggggg....", 1: "..ggjgggggjggg..", 2: ".gggggjggggggggg", 3: "........J.......", 4: "........J.......", 5: "........J......."})),
    ("devil_wings", "小恶魔翅膀", "back", 15, 150, True, ov({4: "V..............V", 5: "VV............VV", 6: "VVV..........VVV", 7: "VvV..........VvV", 8: ".VV..........VV.", 9: "..V..........V.."})),
    ("jetpack", "喷气背包", "back", 20, 200, True, ov({6: ".XX..........XX.", 7: "XxX..........XxX", 8: "XxX..........XxX", 9: "XXX..........XXX", 10: ".O............O.", 11: ".Y............Y."})),
    ("guitar", "小吉他", "back", 9, 90, True, ov({3: "..............U.", 4: ".............U..", 5: "............U...", 6: "...........U....", 7: "..........U.....", 8: ".........uuu....", 9: "........uuUuu...", 10: "........uuuuu...", 11: ".........uuu...."})),
]


# --------------------------------------------------------------------- write
def write_common() -> str:
    out = ["# PixelPetie 原创像素角色素材 · 公共部分（尺寸、调色板、表情名、配饰）",
           "# 由 tools/authoring/make_cast.py 生成；格式见 docs/ASSETS.md。",
           "# 修改后运行: python3 tools/sprite_compiler.py --preview docs/images/sprites_preview.png", "",
           "size 16 16", "", "palette", PALETTE.rstrip("\n"), "end", "",
           "# 表情 / 动作的中文名（帧顺序由第一个物种决定，所有物种必须一致）"]
    out += [f"label {n} {zh}" for n, zh in LABELS]
    out.append("")
    out.append("# 配饰 = 叠加层。slot = 部位(head/face/neck/back)，behind = 画在身体后面")
    for (n, zh, slot, lv, price, behind, rows) in OVERLAYS:
        assert len(rows) == 16 and all(len(r) == 16 for r in rows), n
        out.append(f"overlay {n} {zh} slot={slot} level={lv} price={price}{' behind' if behind else ''}")
        out += rows
        out += ["end", ""]
    return "\n".join(out) + "\n"


def write_species(k: int, sp: Species) -> str:
    out = [f"# 物种：{sp.zh}（原创角色）—— {sp.blurb}",
           "# 由 tools/authoring/make_cast.py 生成。", "",
           f"species {sp.id} {sp.zh} blurb={sp.blurb.replace(' ', '_')}", ""]
    for sid, zh, lv, price, pal in SKINS[sp.id]:
        kv = " ".join(f"{c}={h}" for c, h in pal.items())
        out.append(f"skin {sid} {zh} level={lv} price={price} {kv}".rstrip())
    out.append("")
    for name, _ in LABELS:
        if name in MIRRORS:
            out += [f"frame {name} = mirror {MIRRORS[name]}", ""]
        else:
            out.append(f"frame {name}")
            out += frame(sp, name)
            out += ["end", ""]
    return "\n".join(out) + "\n"


def main() -> None:
    for old in OUT.glob("*.sprite"):
        old.unlink()
    (OUT / "00_common.sprite").write_text(write_common(), encoding="utf-8")
    for k, sp in enumerate(SPECIES):
        (OUT / f"{10 + k:02d}_{sp.id}.sprite").write_text(write_species(k, sp), encoding="utf-8")
    n_skins = sum(len(v) for v in SKINS.values())
    print(f"{len(SPECIES)} species x {len(LABELS)} frames, {n_skins} skins, {len(OVERLAYS)} accessories")


if __name__ == "__main__":
    main()
