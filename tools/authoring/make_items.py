#!/usr/bin/env python3
"""Author assets/items/items.icons (original food icons and achievement badges).

    python3 tools/authoring/make_items.py && python3 tools/item_compiler.py
"""
import sys
from pathlib import Path
out = sys.argv[1] if len(sys.argv) > 1 else str(Path(__file__).resolve().parents[2] / "assets/items/items.icons")
foods = [
 ("rice_ball","饭团",dict(satiety=25,mood=2,xp=6,weight=50,price=6,level=1),[
  "...kk...","..kwwk..",".kwwwwk.",".kwwwwk.","kwwwwwwk","knnnnnnk","knnnnnnk",".kkkkkk."]),
 ("apple","苹果",dict(satiety=15,mood=4,xp=5,weight=20,price=5,level=1),[
  "....g...","...kgg..",".kkrkkk.","krrrrwrk","krrrrrrk","krrrrrrk",".kRrrRk.","..kkkk.."]),
 ("carrot","胡萝卜",dict(satiety=12,mood=2,xp=5,weight=15,price=4,level=1),[
  ".....g.g","....kgg.","...kokg.","..koook.",".kooOk..",".koOk...","kOok....",".kk....."]),
 ("milk","牛奶",dict(satiety=10,mood=6,xp=6,weight=30,price=6,level=2),[
  "..kkkk..",".kwwwwk.","kkkkkkkk","kwwwwwwk","kwlllwwk","kwlmlwwk","kwwwwwwk","kkkkkkkk"]),
 ("cookie","曲奇",dict(satiety=8,mood=10,xp=6,weight=40,price=8,level=3),[
  "..kkkk..",".ktttBk.","ktBttttk","kttttBtk","ktBttttk","kttBtttk",".kttttk.","..kkkk.."]),
 ("egg","煎蛋",dict(satiety=20,mood=3,xp=8,weight=35,price=8,level=4),[
  ".kkkk...","kwwwwkk.","kwwyywwk","kwyyyywk","kwyyyywk","kwwyywwk",".kwwwwk.","..kkkk.."]),
 ("watermelon","西瓜",dict(satiety=12,mood=10,xp=8,weight=25,price=10,level=6),[
  "........","kkkkkkkk","krrkrrkk","krrrrrrk",".krrkrk.","..kggk..","...kk...","........"]),
 ("dango","三色团子",dict(satiety=18,mood=12,xp=10,weight=45,price=14,level=8),[
  "...kk...","..kppk..","..kppk..","..kwwk..","..kwwk..","..kggk..","..kGgk..","...bb..."]),
 ("honey","蜂蜜罐",dict(satiety=6,mood=16,xp=12,weight=30,price=18,level=12),[
  "..kkkk..",".kbbbbk.","..kwwk..",".kyyyyk.","kyyYyyyk","kyYyyyyk","kyyyyyyk",".kkkkkk."]),
 ("cake","草莓蛋糕",dict(satiety=20,mood=22,xp=16,weight=80,price=30,level=15),[
  "...rr...","..krrk..",".kwwwwk.","kppppppk","kcccccck","kppppppk","kcccccck","kkkkkkkk"]),
 # v0.3
 ("dried_fish","小鱼干",dict(satiety=10,mood=8,xp=6,weight=15,price=6,level=1),[
  "........","........","k..kkk..","kkksssk.","kssskwsk","kkksssk.","k..kkk..","........"]),
 ("bone_biscuit","骨头饼干",dict(satiety=10,mood=8,xp=6,weight=20,price=6,level=1),[
  "........","kk....kk","ktk..ktk",".kttttk.",".kttttk.","ktk..ktk","kk....kk","........"]),
 ("cheese","奶酪",dict(satiety=12,mood=8,xp=6,weight=20,price=7,level=2),[
  "........","......kk","....kkyk","..kkyyyk",".kyyYyyk","kyyyyyYk","kyYyyyyk","kkkkkkkk"]),
 ("bubble_tea","珍珠奶茶",dict(satiety=10,mood=18,xp=10,weight=40,price=16,level=5),[
  "....k...","...k....",".kkkkkk.",".kttttk.",".kttttk.",".kBtBtk.",".ktBtBk.","..kkkk.."]),
 ("spicy_strip","辣条",dict(satiety=6,mood=14,xp=8,weight=10,price=5,level=3),[
  "........",".kkkkkk.",".krrrrk.","..krRrk.","..krrRk.","..kRrrk.","..krrrk.","..kkkkk."]),
 ("dumpling","饺子",dict(satiety=22,mood=6,xp=9,weight=40,price=10,level=6),[
  "........","........","..kkkk..",".kwcwcwk","kwwwwwwk","kwwwwwwk",".kkkkkk.","........"]),
 ("crayfish","小龙虾",dict(satiety=14,mood=16,xp=12,weight=30,price=20,level=10),[
  "r.r..r.r",".rr..rr.","..rkkr..","..krrk..","..krRk..","..kRrk..","...kk...","..r..r.."]),
]
# 8x8 badge glyphs drawn on a coloured 12x12 medal
glyphs = {
 "sprout":   ["..g..g..",".ggg.gg.","..gggg..","....g...","....g...","..kkkk..",".kbbbbk.","..kkkk.."],
 "riceball": ["...kk...","..kwwk..",".kwwwwk.","kwwwwwwk","knnnnnnk","knnnnnnk",".kkkkkk.","........"],
 "plate":    ["........","..kkkk..",".kwssswk","kwsrrswk","kwsggswk","kwssssk.",".kwwwwk.","..kkkk.."],
 "star":     ["...kk...","...yk...","kkkyykkk",".kyyyyk.","..kyyk..",".kykkyk.",".kk..kk.","........"],
 "key":      ["kkkkkkkk","kwwwwwwk","kwwkkwwk","kwkwwkwk","kwkkkkwk","kwwwwwwk","ksssssk.","kkkkkkkk"],
 "crown":    ["........","y..yy..y","yy.yy.yy","yyyyyyyy","yyryyryy","yyyyyyyy","YYYYYYYY","........"],
 "hourglass":["kkkkkkkk",".kyyyyk.","..kyyk..","...kk...","...kk...","..kwyk..",".kyyyyk.","kkkkkkkk"],
 "medal":    ["kr....bk",".kr..bk.","..krbk..","...kk...","..kyyk..",".kyYYyk.",".kyYYyk.","..kyyk.."],
 "tomato":   ["...gg...","..gggg..",".krrrrk.","krrwrrrk","krrrrrrk","krrrrrRk",".kRrrRk.","..kkkk.."],
 "cal3":     ["kk.kk.kk","kkkkkkkk","kwwwwwwk","kwkkwwwk","kwwwkwwk","kwwkkwwk","kwwwkwwk","kkkkkkkk"],
 "cal7":     ["kk.kk.kk","kkkkkkkk","kwwwwwwk","kwkkkkwk","kwwwwkwk","kwwwkwwk","kwwkwwwk","kkkkkkkk"],
 "tree":     ["...gg...","..gggg..",".ggGggg.","..gggg..","...bb...","...bb...","..bbbb..","........"],
 "bigtree":  ["..gggg..",".ggGggg.","gggggGgg","ggGggggg",".gggggg.","...bb...","...bb...","..bbbb.."],
 "heart":    ["........",".kk..kk.","kppkkppk","kppppwpk","kppppppk",".kppppk.","..kppk..","...kk..."],
 "moon":     ["...yyy..","..yyy...",".yyy....",".yyy....",".yyy....",".yyy....","..yyy...","...yyy.."],
 "bow":      ["........","kk....kk","kpk..kpk","kppkkppk","kppkkppk","kpk..kpk","kk....kk","........"],
 "house":    ["...kk...","..krrk..",".krrrrk.","krrrrrrk",".kwwwwk.",".kwbbwk.",".kwbbwk.",".kkkkkk."],
 "hearts2":  [".k.k....","kpkpk...","kpppk.k.",".kpk.kpk","..k.kpppk"[:8],"....kppk","....kpk.",".....k.."],
 "masks":    ["kkk.....","kwwk.kkk","kkwk.kppk"[:8],"kwwk.kpkk",".kk..kppk"[:8],"....kkkk"[:8],"........","........"],
 "smiley":   ["..kkkk..",".kyyyyk.","kykyykyk","kyyyyyyk","kykyykyk","kyykkyyk",".kyyyyk.","..kkkk.."],
 "map":      ["kkkkkkkk","klllgglk","kllggglk","klgglllk","klllllgk","krllgglk","kllgglrk","kkkkkkkk"],
 "coin":     ["..kkkk..",".kyyyyk.","kyyYYyyk","kyYyyyyk","kyyYYyyk","kyyyyYyk",".kyYYyk.","..kkkk.."],
}
badges = [  # (id, glyph, bg char)
 ("hello_petie","sprout","m"),("first_bite","riceball","l"),("gourmet","plate","o"),("food_critic","star","u"),
 ("thousand_taps","key","l"),("keyboard_master","crown","u"),("deep_focus","hourglass","r"),("focus_marathon","medal","o"),
 ("pomodoro_set","tomato","g"),("streak_three","cal3","o"),("streak_seven","cal7","r"),("level_ten","tree","l"),
 ("level_thirty","bigtree","g"),("one_week","heart","m"),("one_month","moon","u"),("fashionista","bow","m"),
 ("decorator","house","g"),("pet_lover","hearts2","l"),("piggy_bank","coin","o"),
 ("shapeshifter","masks","u"),("meme_lord","smiley","m"),("globetrotter","map","o"),
]
def badge(glyph, bg):
    g = glyphs[glyph]
    rows = []
    for y in range(12):
        r = ""
        for x in range(12):
            if y in (0, 11) or x in (0, 11):
                r += "k" if not ((y in (0,11)) and (x in (0,11))) else "."
            elif y in (1, 10) or x in (1, 10):
                r += "c"
            else:
                ch = g[y-2][x-2]
                r += bg if ch == "." else ch
        rows.append(r)
    return rows

s = """# PixelPetie 物品图标（原创）：食物 8x8、成就徽章 12x12
# 修改后运行: python3 tools/item_compiler.py --preview docs/images/items_preview.png

palette
k 3B2A2A outline
w FFFFFF white
s E6E6EE silver
n 2E4A3A nori
r E2483D red
R A8323A red_dark
g 5DBB63 green
G 3F8A44 green_dark
o F39A3B orange
O C8702A orange_dark
y FFD54F yellow
Y D9A62E yellow_dark
b A86A3D brown
B 7A4A2A brown_dark
p F7A8C4 pink
P E06C9F pink_dark
c FFF1D0 cream
m CFE6F7 sky
l 8EC5F0 light_blue
u B79BE6 lilac
t E8C08A tan
end

# food <id> <中文名> satiety= mood= xp= weight=(克) price=(金币) level=(解锁等级)
"""
for fid, zh, a, rows in foods:
    assert len(rows) == 8 and all(len(r) == 8 for r in rows), fid
    s += f"food {fid} {zh} " + " ".join(f"{k}={v}" for k, v in a.items()) + "\n" + "\n".join(rows) + "\nend\n\n"
s += "# badge <成就 id>：与 core/src/achievements.cpp 中的 AchievementId 顺序一一对应\n"
for bid, gl, bg in badges:
    rows = badge(gl, bg)
    assert all(len(r) == 12 for r in rows), bid
    s += f"badge {bid}\n" + "\n".join(rows) + "\nend\n\n"
open(out, "w", encoding="utf-8").write(s)
