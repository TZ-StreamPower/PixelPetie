#!/usr/bin/env python3
"""Author assets/scenes/home.scene: palette, lighting, props, decor library and scenes.

    python3 tools/authoring/make_scene.py && python3 tools/scene_compiler.py
"""
import math, sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
import scenes_v3
out = sys.argv[1] if len(sys.argv) > 1 else str(Path(__file__).resolve().parents[2] / "assets/scenes/home.scene")
props = {}  # name -> (zh, rows)
meta = {}
def prop(name, zh, rows, w=None, **m):
    w = w or max(len(r) for r in rows)
    rows = [r.ljust(w, '.') for r in rows]
    assert all(len(r) == w for r in rows), name
    props[name] = (zh, rows)
    if m: meta[name] = m

def center(rows, w):
    return [r.center(w, '.') if len(r) < w else r for r in rows]

prop("wallpaper", "壁纸", [
"vwwwwwww","vwwwwwww","vwwwvwww","vwwvwvww","vwwwvwww","vwwwwwww","vwwwwwww","vwwwwwww"])
prop("wainscot", "护墙板", ["UUUUUUUU","uuuuuuuU","uuuuuuuU","UUUUUUUU"])
prop("floor", "木地板", ["fffffffffffffffg","ffffFFfffffffffg","fffffffffffffffg","FFFFFFFFFFFFFFFF","fffffffgffffffff","fffffffgffffFFff","fffffffgffffffff","FFFFFFFFFFFFFFFF"])
prop("window", "窗户", [
"oooooooooooooooooo",
"oOOOOOOOOOOOOOOOOo",
"oOAAAAAAoAAAAAAAOo",
"oOAAAAAAoAAAAAAAOo",
"oOAAAAAAoAAAAAAAOo",
"oOAAAAAAoAAAAAAAOo",
"oOooooooooooooooOo",
"oOBBBBBBoBBBBBBBOo",
"oOBBBBBBoBBBBBBBOo",
"oOBBBBBBoBBBBBBBOo",
"oOBBBBBBoBBBBBBBOo",
"oOOOOOOOOOOOOOOOOo",
"kooooooooooooooook",
".kkkkkkkkkkkkkkkk."])
# string lights, period 16
rows = [[".."[0]]*80 for _ in range(5)]
bulbs = "yrcyr"
for x in range(80):
    m = x % 16
    if m in (0,1,14,15): rows[0][x] = 'e'
    elif m in (2,3,12,13): rows[1][x] = 'e'
    else: rows[2][x] = 'e'
    if m in (7,8):
        rows[3][x] = rows[4][x] = bulbs[x // 16]
prop("string_lights", "彩灯串", ["".join(r) for r in rows])
prop("picture", "风景画", [
"oooooooooooo","oOOOOOOOOOOo","oOqqqqqqqqOo","oOqqq2qqqqOo","oOqqjjqqqqOo","oOqjjjjqjjOo","oOjjjjjjjjOo","oOOOOOOOOOOo","oooooooooooo"])
prop("shelf", "置物架", [
"..........ll........",
".........lLl........",
".bb.......ll.....kk.",
".bbm.....pppp...kZZk",
".bbmn.n..pPPp...kZZk",
".bbmnnn..pPPp....kk.",
".bbmnnn..pPPp.......",
"oooooooooooooooooooo",
"OOOOOOOOOOOOOOOOOOOO",
".o................o.",
".o................o."])
prop("floor_lamp", "落地灯", ["..sss..",".sssss.","sssssss","sssssss"] + ["...S..."]*16 + ["..SSS..",".SSSSS."])
prop("rug", "地毯", [
"...RRRRRRRRRRRRRRRRRRRRRRRRRR...",
".RQ" + "R"*26 + "QR.",
"RQ"*16,
".RQ" + "R"*26 + "QR.",
"...RRRRRRRRRRRRRRRRRRRRRRRRRR..."])
prop("potted_plant", "盆栽", [
"....l.....","..l.ll.l..","..llLll.l.",".lLllLlll.","llLlLLlLl.",".lllLlllll","..llLLll..","...lLl....",
".pppppppp.",".PPPPPPPP.","..pppppp..","..pppppp..","..pPpppp..","...PPPP..."])
prop("toy_ball", "皮球", [".kkk.","kZzzk","kzzzk","kzzzk",".kkk."])

# ---- outdoor
prop("cloud", "云朵", ["....WWWW......","..WWWWWWWW.WW.",".WWWWWWWWWWWWW","WWWWWWWWWWWWWW",".VVVVVVVVVVVV."])
prop("sun", "太阳", ["...KKK...",".KKNNNKK.",".KNNNNNK.","KNNNNNNNK","KNNNNNNNK","KNNNNNNNK",".KNNNNNK.",".KKNNNKK.","...KKK..."])
prop("moon", "月亮", ["...NNN...",".NNNNN...",".NNNN....","NNNN.....","NNNN.....","NNNN.....",".NNNN....",".NNNNN...","...NNN..."])
rows = []
far = [4 + 2*math.sin(x/7.0) + 1.2*math.sin(x/3.1 + 1) for x in range(80)]
near = [7 + 2*math.sin(x/5.0 + 2) for x in range(80)]
for y in range(12):
    r = ""
    for x in range(80):
        r += "X" if y >= near[x] else ("x" if y >= far[x] else ".")
    rows.append(r)
prop("hills", "远山", rows)
tree = [
"HHHH","HHGGGGHH","HGGGIGGGGH","HGGIIGGGGGGH","HGGGGGGGGIGGGH","HGGGGGGGIIGGGH",
"HGGIGGGGGGGGGGGH","HGIIGGGGGGGGGGGH","HGGGGGGGIGGGGGGH","HGGGGGGGIIGGGIGGGH",
"HGGGGGGGGGGGGIIGGH","HGGIGGGGGGGGGGGGGH","HGIIGGGGGGGIGGGH","HHGGGGGGGGGGGGHH",
"HHHGGGtGGGGHHH","HHHHtTHHHH","tT","tT","tT","tT","tT","ttTT","ttTTTT"]
prop("tree", "大树", center(tree, 18))
# house
W, H = 26, 22
g = [["."]*W for _ in range(H)]
for k in range(10):
    w = 8 + 2*k; x0 = (W - w)//2
    for x in range(x0, x0+w):
        g[k][x] = "J" if (x in (x0, x0+w-1) or k == 9) else "i"
    if k % 3 == 2:  # shingle lines
        for x in range(x0+1, x0+w-1, 2): g[k][x] = "J"
for y in range(10, H):
    for x in range(2, W-2):
        g[y][x] = "E" if x in (2, W-3) or y == H-1 else "a"
for y in range(12, 17):
    for x in range(5, 11):
        g[y][x] = "o" if y in (12,16) or x in (5,10) else ("o" if x == 7 or y == 14 else "Y")
for y in range(13, H-1):
    for x in range(14, 20):
        g[y][x] = "o" if y == 13 or x in (14,19) else "O"
g[17][18] = "k"
prop("house", "小屋", ["".join(r) for r in g])
prop("fence", "篱笆", [".OO...",".OO...","oooooo",".OO...","oooooo",".OO...",".OO..."])
# bunting between tree and house
rows = [["."]*34 for _ in range(6)]
flags = "12b"
for x in range(34):
    y = round(2*math.sin(math.pi*x/33))
    rows[y][x] = "e"
    if x % 5 == 2 and 2 <= x <= 31:
        c = flags[(x//5) % 3]
        for dx in (-1,0,1): rows[y+1][x+dx] = c
        rows[y+2][x] = c
prop("bunting", "彩旗", ["".join(r) for r in rows])
prop("grass_edge", "草地边缘", ["..I...I.",".IGI.IGI","GGGGGGGG"])
prop("grass", "草地", ["GGGGGGGG","GGHGGGGG","GGGGGGIG","GGGGGGGG","GIGGGHGG","GGGGGGGG","GGGHGGGG","GGGGGGGG"])
rows = []
for i, w in enumerate([20,26,30,30,26,20]):
    r = ("d"*w)
    r = "".join("D" if (j*7+i*3) % 11 == 0 else c for j, c in enumerate(r))
    rows.append(r.center(30, "."))
prop("dirt_patch", "泥土小路", rows)
prop("flowers", "花丛", [".1....2","111..222",".1.3..2",".H333.H",".H.3H.H","HIHIHIH"])
prop("tall_grass", "高草", ["..I....","I.I..I.","IHI.IH.","HHI.HHI","HHHIHHH","HGHHHGH"])
prop("mushrooms", "蘑菇", [".444...","4Z444..","44444.4",".aaa.444",".aaa..a.","HIHIHHaH"])


# ---------------- decor library (v0.2) ----------------
def ellipse(w, h, fill, edge=None, rim=None):
    rows = []
    cx, cy = (w - 1) / 2, (h - 1) / 2
    for y in range(h):
        r = ""
        for x in range(w):
            d = ((x - cx) / (w / 2)) ** 2 + ((y - cy) / (h / 2)) ** 2
            if d <= 1.0:
                r += edge if (edge and d > 0.62) else fill
            else:
                r += "."
        rows.append(r)
    return rows

def tree_crown(w, h, a, b, c, dots=None, seed=3):
    rows = [list(r) for r in ellipse(w, h, a)]
    import random
    rnd = random.Random(seed)
    for y in range(h):
        for x in range(w):
            if rows[y][x] == ".": continue
            neighbors = [rows[yy][xx] if 0 <= yy < h and 0 <= xx < w else "." for yy, xx in ((y-1,x),(y+1,x),(y,x-1),(y,x+1))]
            if "." in neighbors: rows[y][x] = b
            elif rnd.random() < 0.12: rows[y][x] = c
            elif dots and rnd.random() < 0.08: rows[y][x] = dots
    return ["".join(r) for r in rows]

def with_trunk(crown, w, trunk_h, t="t", T="T"):
    pad = lambda r: r.center(w, ".")
    rows = [pad(r) for r in crown]
    mid = w // 2
    for i in range(trunk_h):
        r = ["."] * w
        r[mid-1], r[mid] = t, T
        if i == trunk_h - 1:
            r[mid-2], r[mid+1] = t, T
        rows.append("".join(r))
    return rows

# ceiling
rows = [["."]*80 for _ in range(8)]
for x in range(80):
    m = x % 16
    y = 0 if m in (0,1,14,15) else (1 if m in (2,3,12,13) else 2)
    rows[y][x] = "e"
    if m in (7,8):
        rows[3][x] = "e"
for k in range(5):
    cx = k*16 + 6
    for y, line in enumerate(["khhk","hhhh","hRhh","khhk"]):
        for dx, ch in enumerate(line):
            rows[4+y][cx+dx] = ch
prop("paper_lanterns", "纸灯笼", ["".join(r) for r in rows], kind="ceiling", level=3, price=40)
prop("hanging_plant", "吊兰", ["....e....","....e....","....e....","...eee...","..e...e..",".kpppppk.",".kPPPPPk.","..kpppk..",".lLl.lLl.","l.Ll.L.ll","l..lLl..l","...l.l...","..L...L..","..l......"], kind="ceiling", level=2, price=30)
prop("star_mobile", "星星挂饰", [".........e.........",".........e.........","ooooooooooooooooooo","e........e........e","e........e........e","e........y........e","y.......yyy.......y","yy.......y.......yy","y.................y"], kind="ceiling", level=6, price=60)
# wall
prop("wall_clock", "挂钟", ["..kkkkk..",".kZZZZZk.","kZZZkZZZk","kZZZkZZZk","kZZZkkkZk","kZZZZZZZk","kZZZZZZZk",".kZZZZZk.","..kkkkk.."], kind="wall", level=2, price=25)
prop("star_poster", "星空海报", ["ZZZZZZZZZZ","ZbbbbbbbbZ","Zbb2bbbbbZ","Zbbbbbb2bZ","Zbbbb2bbbZ","Zbbb222bbZ","Zbbbb2bbbZ","Zb2bbbbbbZ","ZbbbbbbbbZ","ZjjjjjjjjZ","ZZZZZZZZZZ"], kind="wall", level=4, price=35)
prop("calendar", "日历", ["..k..k..","rrrrrrrr","rrrrrrrr","ZZZZZZZZ","ZkZkZkZZ","ZZZZZZZZ","ZkZkZkZk","ZZZZZZZZ","ZkZrZkZZ","ZZZZZZZZ"], kind="wall", level=3, price=20)
# floor tall
bc = ["oooooooooooooo","oOOOOOOOOOOOOo","obbmnn.bnmmb.o","obbmnn.bnmmb.o","obbmnnZbnmmbZo","oooooooooooooo","oOOOOOOOOOOOOo","on.mbbbl.pp..o","on.mbbbl.pp..o","onZmbbblZPPZZo","oooooooooooooo","oOOOOOOOOOOOOo","obbbb..nnmm..o","obbbb..nnmm..o","obbbbZZnnmmZZo","oooooooooooooo","oOOOOOOOOOOOOo","o............o","o............o","oooooooooooooo"]
prop("bookcase", "书柜", bc, kind="floor_tall", level=5, price=60)
prop("tall_plant", "龟背竹", ["...ll..LL...","..lllLLLLl..",".llLlL.lLll.","lll.lLlLlLll","lLlllL.lllL.",".lL.lLlLllL.","..llL.lLll..","lll.lLl.lLll","lLlLlL.lLLl.",".llL.lLl.l..","...lLLLll...",".....LL.....",".....lL.....",".....L......","..ppppppp...","..PPPPPPP...","...ppppp....","...ppppp....","...pPppp....","....PPP....."], kind="floor_tall", level=3, price=45)
aq = ["kkkkkkkkkkkkkk","kCCCCCCCCCCCCk","kCC7CCCCCCCCCk","kC777CCCCCCCCk","kCC7CCCClCCCCk","kCCCCCCClCC7Ck","kCCCClCClC777k","kCCClLClLCC7Ck","kdddLdLdLddddk","kkkkkkkkkkkkkk",".oOOOOOOOOOOo.",".o..........o.",".o..........o.",".oOOOOOOOOOOo.",".o..........o.",".oo........oo."]
prop("aquarium", "鱼缸", aq, kind="floor_tall", level=9, price=90)
# rug
rr = ellipse(26, 5, "b", "Q")
prop("round_rug", "圆地毯", rr, kind="rug", level=4, price=40)
cm = []
for y, (w, off) in enumerate([(24,2),(26,1),(28,0),(26,1),(24,2)]):
    line = "".join(("Z" if ((x//3)+y) % 2 else "b") for x in range(w))
    cm.append(("."*off + line).ljust(28, "."))
prop("checker_mat", "格子垫", cm, kind="rug", level=7, price=50)
# floor small
prop("cushion", "坐垫", ["..mmmmmm..",".mmZmmmmm.","mmmmmmmmmm","mRmmmmmmRm",".mmmmmmmm."], kind="floor_small", level=2, price=20)
prop("cactus", "仙人掌", ["...l...","..lLl..","l.lLl..","lLlLl.l",".llLlLl","..lLll.","..lLl..","kpppppk",".PPPPP.",".ppppp."], kind="floor_small", level=3, price=25)
prop("plush_bear", "毛绒小熊", [".tt...tt.","tQtttttQt",".ttttttt.",".tktttkt.",".tttQttt.","..ttkttt.",".ttttttt.","tttQQQttt","ttQQQQQtt",".tt...tt."], kind="floor_small", level=6, price=50)
prop("book_stack", "一摞书", ["..bbbbbbb",".ZZZZZZZb","mmmmmmm..","mZZZZZZm.","nnnnnnnnn","nZZZZZZZn","RRRRRRRR."], kind="floor_small", level=4, price=30)
# outdoor garland
kite = ["......k......",".....krk.....","....krrrk....","...krr2rrk...","..krrr2rrrk..",".k2222222222k","..krrr2rrrk..","...krr2rrk...","....krrrk....",".....krk.....","......e......",".......e.....","......1e.....","........e2...","........e....","........1e..."]
prop("kite", "风筝", kite, kind="garland", level=5, price=40)
bl = ["..rrr........","..rrZr..bbb..",".rrrrr.bbZbb.",".rrrrr.bbbbb.","..rrr...bbb..","...e.22..e...","...e2222.e...","....222Z.e...","....e22..e...","....e.e.e....",".....eee.....","......e......","......e......","......e......"]
prop("balloons", "气球串", bl, kind="garland", level=3, price=30)
# trees
prop("pine", "松树", with_trunk(["H","HGH","HGGGH","HGGIGH","HGGGGGH","HHGGGHH".center(7,"H")[:7],"HGGGGGGGH","HGGIGGGGGH","HGGGGGGGGGGH","HHGGGGGGGGHH","HGGGGIGGGGGGGH","HGGGGGGGGGGGGGH","HHHHHHHHHHHHHHH"], 16, 7), kind="tree", level=4, price=50)
prop("cherry_tree", "樱花树", with_trunk(tree_crown(18, 13, "1", "1", "3", None, 5), 18, 10), kind="tree", level=8, price=80)
prop("apple_tree", "苹果树", with_trunk(tree_crown(18, 14, "G", "H", "I", "4", 9), 18, 9), kind="tree", level=6, price=60)
# ground small
prop("stones", "鹅卵石", ["..55...6..",".5665.666.","566655665.","5555555555"], kind="ground_small", level=2, price=15)
prop("sunflower", "向日葵", [".2.2.2.","2222222",".2DDD2.","22DDD22",".2DDD2.","2222222",".2.G.2.","...G...","..GG...","...GG..","...G...","HIHGHIH"], kind="ground_small", level=5, price=35)
prop("pumpkin", "南瓜", ["....GG...","...G.....",".787877..","77878777.","778787778","778787778",".7787877.","HIHIHIHIH"], kind="ground_small", level=7, price=45)

scenes_v3.add_props(prop)

header = """# PixelPetie 宠物之家场景资产（原创）
# 逻辑分辨率 80x45，CoreS3 上 4 倍放大为 320x180。格式说明见 docs/ASSETS.md。
# 修改后运行: python3 tools/scene_compiler.py --preview docs/images/scenes_preview.png

canvas 80 45

# 调色板: <字符> <RRGGBB> <名称> [emissive|sky_top|sky_bottom]
#   emissive   = 自发光，不受光照着色（灯泡、灯罩、太阳月亮、亮着的窗）
#   sky_top/sky_bottom = 由当前光照决定颜色（窗户玻璃会映出天色）
palette
k 3B2A2A outline
w F1E3C8 wall
v E4D0AE wall_stripe
u A9784F wainscot
U 8A5D3B wainscot_dark
f C08A55 floor
F 9C6B3E floor_dark
g 6E4A2C floor_gap
o 7A4E2E wood
O A6703F wood_light
A 7EC8F2 sky_top_ref sky_top
B CDEBFA sky_bottom_ref sky_bottom
e 4A3B3B wire
y FFE07A bulb_yellow emissive
r FF8A8A bulb_red emissive
c 9EE6FF bulb_cyan emissive
l 5FAE4E leaf
L 3F7F3A leaf_dark
p C8643C pot
P 9A4A2E pot_dark
b 4F7BC8 book_blue
m C85A9A book_magenta
n D9A93B book_mustard
q 8FB4D8 painting_sky
j 6E9A5A painting_hill
R B8505A rug
Q E8C07A rug_pattern
s F6D98A lamp_shade emissive
S 5A4A4A lamp_pole
z 6FB7E8 ball
Z FFFFFF white
G 6DB54A grass
H 4E9138 grass_dark
I 93D16A grass_light
d B98A5A dirt
D 8E6640 dirt_dark
t 7A5132 trunk
T 5A3A22 trunk_dark
x 9DB8C0 hill_far
X 7FA39A hill_near
W FFFFFF cloud
V DDE6F0 cloud_shade
N FFF2B0 sun_core emissive
K FFD36A sun_glow emissive
i C24B3B roof
J 8E3329 roof_dark
a F2E6CF house_wall
E D8C7A6 house_wall_shade
Y FFD86B window_lit emissive
1 F28AB0 flower_pink
2 F7D354 flower_yellow
3 F4F4F4 flower_white
4 D9483B mushroom_red
h FF9A5A lantern emissive
C 7FD3E8 water
5 9A9AA6 stone
6 C2C2CC stone_light
7 E8892E pumpkin
8 B8621E pumpkin_dark
""" + scenes_v3.PALETTE_V3 + """end

# 光照氛围: <id> <中文名> sky=<顶色>,<底色> tint=<室外着色> indoor=<室内着色> [stars]
lighting dawn  清晨 sky=F4A79A,FBE3C2 tint=FFE4D8 indoor=FFF0E6
lighting day   白天 sky=6EC1F0,CDEBFA tint=FFFFFF indoor=FFFFFF
lighting dusk  黄昏 sky=E9785A,F8C88A tint=FFC09C indoor=FFDCC4
lighting night 夜晚 sky=141C3C,34447A tint=5E6CB0 indoor=8A86B4 stars

"""
body = ""
defaults = {"string_lights":"ceiling","picture":"wall","shelf":"wall","floor_lamp":"floor_tall","rug":"rug","potted_plant":"floor_small","toy_ball":"floor_small","bunting":"garland","tree":"tree","flowers":"ground_small","tall_grass":"ground_small","mushrooms":"ground_small"}
for n, k in defaults.items(): meta[n] = dict(kind=k, level=1, price=0)
body += "# 结构道具（无 kind）构成场景骨架；带 kind 的道具进入家居装饰库，可放进同类槽位\n\n"
for name, (zh, rows) in props.items():
    m = meta.get(name)
    attrs = (" " + " ".join(f"{k}={v}" for k, v in m.items())) if m else ""
    body += f"prop {name} {zh}{attrs}\n" + "\n".join(rows) + "\nend\n\n"

scenes = """# 场景: 图层 back = 宠物身后，front = 宠物身前
#   sky                         先画整幅天空渐变
#   tile <prop> x y w h <layer> 平铺填充
#   place <prop> x y <layer> [only=<lighting,...>]
#   slot <id> <中文名> <kind> x y <anchor> <layer> default=<prop|none>
#        装饰槽位：玩家可从同 kind 的装饰库中自选；anchor = top/center/bottom（道具的上中/正中/下中对齐 x,y）
#   pet x y crop=<n>            宠物位置；crop 裁掉底部 n 行（室外不画书桌）
scene indoor 室内
tile wallpaper 0 0 80 28 back
tile wainscot 0 28 80 4 back
tile floor 0 32 80 13 back
place window 6 6 back
slot in_rug 地毯 rug 40 43 bottom back default=rug
slot in_wall_a 墙面左 wall 36 12 center back default=picture
slot in_wall_b 墙面右 wall 62 11 center back default=shelf
slot in_tall 立式家具 floor_tall 74 43 bottom back default=floor_lamp
slot in_ceiling 吊饰 ceiling 40 0 top back default=string_lights
pet 32 26 crop=0
slot in_front_l 前景左 floor_small 6 45 bottom front default=potted_plant
slot in_front_r 前景右 floor_small 62 44 bottom front default=toy_ball
end

scene outdoor 户外
sky
place sun 62 3 back only=dawn,day,dusk
place moon 62 3 back only=night
place cloud 6 5 back
place cloud 36 9 back
place hills 0 22 back
tile fence 19 27 32 7 back
place house 52 13 back
slot out_tree 庭院树 tree 10 35 bottom back default=tree
slot out_garland 彩饰 garland 35 13 top back default=bunting
tile grass_edge 0 32 80 3 back
tile grass 0 35 80 10 back
place dirt_patch 25 39 back
pet 32 26 crop=3
slot out_front_a 花草左 ground_small 8 45 bottom front default=flowers
slot out_front_b 花草中 ground_small 25 45 bottom front default=tall_grass
slot out_front_c 花草右 ground_small 60 45 bottom front default=mushrooms
slot out_front_d 花草远 ground_small 72 45 bottom front default=flowers
end
"""
open(out, "w", encoding="utf-8").write(header + body + scenes + scenes_v3.SCENES_V3)
