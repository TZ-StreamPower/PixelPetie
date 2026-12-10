# 像素素材规范与原创性约定

## 原创性约定（重要）

本项目会在 Steam / App Store 商业发行，所以：

- **参考图只用于理解风格方向**（16×16 左右的小尺寸、粗描边、简洁配色、卡片式 UI），**不得复制、描摹或改色**其他作品的角色、图标、徽章、名称或界面布局。
- 「BongoCat」等现有作品的名称、角色形象同样不得使用；我们只借鉴「宠物随键盘输入拍爪」这一通用玩法。
- 外包或 AI 辅助生成的素材，需确认来源可商用，并在 PR 中注明出处。
- 字体需确认授权：M5GFX 自带的 efont 为 BSD 许可；桌面端菜单与状态栏用 **GNU Unifont** 16px 点阵字形（上游自 13.0.04 起为 GPL-2.0+ 含字体嵌入例外 / SIL OFL 1.1 双许可，我们按 OFL 使用），由 `tools/font_baker.py` 只烘焙界面实际用到的字。Steam 发行包需附上 OFL 原文与版权声明。

- **知名形象只借「气质」不借「样子」**：自嘲熊、暴走漫画、月薪喵、阿衰、憨豆先生等都是他人版权形象，不做复刻、不用名字。我们做的是原创的「梗系」角色（躺平熊、爆表脸、打工喵、倒霉蛋、憨憨豆），场景也只取流行梗的氛围（摸鱼、打工人、躺平、emo 雨夜、露营），不照搬具体梗图。

## 角色素材（`assets/sprites/*.sprite`）

角色素材由 `tools/authoring/make_cast.py` 生成：每个物种 = 身体模板（耳朵、花纹、爪子）+ 共用的表情绘制器，
所以任何新物种都自动拥有全套 32 个表情帧。改角色请改脚本，再运行：

```
python3 tools/authoring/make_cast.py
python3 tools/sprite_compiler.py --preview docs/images/sprites_preview.png
```

文件按名称排序读取：`00_common.sprite` 放公共部分，`10_*.sprite` 起每个物种一个文件。

```
size 16 16                 # 所有帧统一尺寸

palette                    # <字符> <RRGGBB> <名称>，'.' 固定为透明
K 2B2233 outline
W F6EBD9 body
end

label happy 开心           # 帧的中文名（表情面板显示）

overlay straw_hat 草帽 slot=head level=3 price=40   # 配饰：部位 head/face/neck/back
...                                                  # behind = 画在身体后面（翅膀、披风）
end

species cat 猫猫 blurb=高冷三秒就破功              # 物种：之后的 skin / frame 都属于它
skin orange_cat 橘猫 level=1 price=0 W=F8B26A A=D9822F   # 皮肤：解锁等级、价格、调色板替换
frame idle_open            # 帧：16 行 × 16 个字符
................
end
frame tap_right = mirror tap_left   # 镜像已有帧
```

规则：每个物种的帧列表和顺序必须完全一致；每个物种至少一套皮肤，且皮肤连续排列（编译器会检查）。

### 16×16 网格约定

| 区域 | 位置（行, 列） |
|---|---|
| 头顶装饰（耳朵、嫩芽、呆毛） | 第 0–2 行 |
| 头顶描边 / 身体 / 爪子 | 第 3 行 / 第 4–11 行 / 第 12 行 |
| 桌子和键盘（户外裁掉） | 第 13–15 行 |
| 眼睛 | (6–7, 5) 与 (6–7, 10) |
| 嘴巴 / 腮红 | (8–9, 7–8) / (8, 4) 与 (8, 11) |

特效（星星、爱心、汗滴、ZZZ）只画在透明像素上，不会盖住耳朵或配饰。

### 表情帧（32 个，全物种通用）

| 帧名 | 中文 | 何时出现 |
|---|---|---|
| `idle_open` / `idle_blink` | 发呆 / 眨眼 | 默认待机 |
| `tap_left` / `tap_right` | 左爪 / 右爪 | 键盘鼠标输入 |
| `work_left` / `work_right` | 工作 | 番茄钟专注中 |
| `eat` | 吃东西 | 喂食；吃到最爱的食物后接 `love` |
| `sleep` | 睡觉 | 5 分钟无互动 |
| `happy` / `laugh` / `shy` | 开心 / 大笑 / 害羞 | 单击（轮换）；长时间摸头变害羞 |
| `love` | 喜欢 | 连点 5 下以上 |
| `dizzy` / `angry` / `rage` | 晕乎乎 / 生气 / 暴走 | 连点 10 / 16 / 22 下以上 |
| `starry` | 星星眼 | 买到新东西 |
| `wink` | 放电 | 换同物种皮肤、心情满格时偶尔 |
| `pout` | 委屈 | 喂太快、心情低时偶尔 |
| `sleepy` | 犯困 | 快要睡着前 |
| `pat` | 被摸头 | 长按宠物 |
| `shock` | 震惊 | 睡觉时被戳醒、第一次到新场景 |
| `hungry` / `cry` | 饿了 / 大哭 | 饱腹 < 25 / < 10 |
| `sad` | 难过 | 心情低、专注半途放弃、金币不够、没食物 |
| `smug` | 得意 | 戴配饰、心情满格 |
| `speechless` | 无语 | 吃饱了还喂、等级不够、长时间被冷落 |
| `sweat` | 尴尬 | 跳过专注、键盘狂敲 |
| `wave` | 打招呼 | 久别重逢、换物种、开始专注、休息结束 |
| `yawn` | 打哈欠 | 休息中、久未互动 |
| `look_left` / `look_right` | 东张西望 | 空闲 |
| `celebrate` | 庆祝 | 升级、成就、完成专注 |

### 调色板角色

皮肤只替换「身体」类颜色：`W` 身体、`S` 阴影、`L` 叶子、`A`/`a` 花纹与耳朵、`E` 口鼻/肚皮、`F` 斑点。
描边、眼睛、键盘保持一致，保证所有皮肤可读性统一。

## 绘制尺寸

| 平台 | 倍数 | 实际尺寸 |
|---|---|---|
| 桌面 | 10× | 160×160 |
| CoreS3 首页场景 | 4× | 64×64 |
| CoreS3 卡片 | 5× | 80×80 |
| 托盘图标 | 1× | 16×16 |

后续如需更精细的角色，可整体升级到 24×24 或 32×32，只需改 `size` 与帧数据，代码自动适配。

---

# 宠物之家场景（`assets/scenes/*.scene`）

CoreS3 被设定为 Petie 的「家」。场景由下列图层组成，每帧按顺序绘制：

| 顺序 | 图层 | 内容示例 | 是否缓存 |
|---|---|---|---|
| 1 | 天空 `sky` | 按光照的上下两色，7 段 Bayer 抖动渐变；夜晚加星星 | ✓ |
| 2 | 后景 `back` | 壁纸/护墙板/地板（平铺）、窗户、挂画、置物架、彩灯串、落地灯、地毯；户外的太阳/月亮、云、远山、大树、篱笆、小屋、彩旗、草地、小路 | ✓ |
| 3 | 动态效果 | 雨、雪（室内只在窗玻璃上可见）、户外夜晚的萤火虫 | 每帧 |
| 4 | 宠物 | 与场景同一像素网格（4 倍），同样受光照着色；户外裁掉书桌 | 每帧 |
| 5 | 前景 `front` | 盆栽、皮球、花丛、高草、蘑菇 | ✓ |

风格方向参考了横版沙盒与田园模拟类像素游戏常见的做法（分层视差、按时段整体调色、夜晚自发光光源），**但所有道具都是为本项目原创绘制**，未使用或描摹任何现有游戏的图块、角色和名称。

## 文件格式

```
canvas 80 45                     # 逻辑分辨率（CoreS3 上 4 倍 = 320×180）

palette                          # <字符> <RRGGBB> <名称> [标记]
y FFE07A bulb_yellow emissive    # emissive：自发光，不受光照着色
A 7EC8F2 sky_top_ref sky_top     # sky_top / sky_bottom：颜色由当前光照决定
end

lighting night 夜晚 sky=141C3C,34447A tint=5E6CB0 indoor=8A86B4 stars
#        id    名称  天空上,下色        户外着色      室内着色     夜空星星

prop window 窗户                  # 道具：任意尺寸，每行等宽，'.' 透明
oooooo...
end

scene outdoor 户外
sky                              # 先画整幅天空
tile grass 0 35 80 10 back       # 平铺：道具 x y 宽 高 图层
place sun 62 3 back only=dawn,day,dusk   # 放置；only= 限定出现的光照
pet 32 26 crop=3                 # 宠物位置；crop 裁掉底部 n 行
place flowers 4 39 front
end
```

## 光照的工作方式

- 每个非自发光像素 × 光照的 `tint`（户外）或 `indoor`（室内）颜色做正片叠底；宠物也一样，所以夜里 Petie 会被染成蓝紫色调。
- 自发光颜色（灯泡、灯罩、小屋亮着的窗、太阳月亮）不受影响，于是夜晚自然出现「灯亮着」的氛围。
- 窗户玻璃使用 `sky_top`/`sky_bottom`，会映出当前时段的天色；下雨时雨滴只出现在玻璃上。
- 雨天额外压暗并偏灰，雪天天空偏白。

## 新增道具/场景的步骤

`home.scene` 由 `tools/authoring/make_scene.py`（v0.1–0.2 内容）和 `tools/authoring/scenes_v3.py`（v0.3 新场景）生成，请改脚本而不是直接改 `.scene`：

1. 在 `scenes_v3.py` 的 `add_props` 里用 `canvas/box/stamp/ellipse_into` 等小工具画道具（必要时在 `PALETTE_V3` 加颜色），在 `SCENES_V3` 里写场景。
2. `python3 tools/authoring/make_scene.py && python3 tools/scene_compiler.py`（CI 用 `--check` 保证生成文件同步）。
3. `./build/core/pixelpetie_preview docs/images/scenes_preview.png docs/images/decor_preview.png docs/images/world_preview.png` 查看效果。

**只追加不插入**：新道具、装饰、场景、槽位都写在已有内容之后，存档里的 DecorId / SlotId / SceneId 才不会错位。

当前共 192 个道具（106 件家居装饰）、30 个场景、104 个装饰槽位、4 种光照。

### 场景一览（v0.3）

| 户外（20） | 室内（10） |
|---|---|
| 户外庭院、躺平沙滩、雪山、天台吹风、雨夜便利店、赛博街头、摸鱼池塘、月球基地、沙漠、樱花公园、麦田、星空露营、夜市、海底世界、竹林小径、雨天车站、小农场、秋日枫林、野餐草地、矿洞探险 | 室内（卧室）、打工人工位、小厨房、和室、电竞房、街角咖啡馆、放学后的教室、泡泡浴室、早高峰地铁、星际飞船 |

---

# 家居装饰库与槽位

带 `kind=` 的道具会进入装饰库，玩家可以把同类装饰放进对应槽位：

```
prop wall_clock 挂钟 kind=wall level=2 price=25
...
end

scene indoor 室内
slot in_wall_a 墙面左 wall 36 12 center back default=picture
#    id        中文名 类别 x  y  对齐   图层  默认装饰
end
```

- 对齐 `top` / `center` / `bottom`：道具的上中 / 正中 / 下中对准 (x, y)，所以不同尺寸的装饰都能放进同一个槽位。
- 当前类别：吊饰 `ceiling`、墙饰 `wall`、立式家具 `floor_tall`、地毯 `rug`、小摆件 `floor_small`、树木 `tree`、彩饰 `garland`、花草 `ground_small`。
- 装饰库最多 250 件（存档用位集记录拥有情况，v0.2 的 64 位掩码存档会自动迁移）。

# 物品图标（`assets/items/*.icons`）

```
food apple 苹果 satiety=15 mood=4 xp=5 weight=20 price=5 level=1   # 8x8
...
end

badge hello_petie                                                  # 12x12，顺序与 AchievementId 一致
...
end
```

由 `tools/authoring/make_items.py` 生成，编译：`python3 tools/item_compiler.py --preview docs/images/items_preview.png`。
当前 17 种食物（含小鱼干、骨头饼干、奶酪、珍珠奶茶、辣条、饺子、小龙虾），每个物种有一种最爱的食物（`PetEngine::favoriteFood()`）。
