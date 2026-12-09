# 像素素材规范与原创性约定

## 原创性约定（重要）

本项目会在 Steam / App Store 商业发行，所以：

- **参考图只用于理解风格方向**（16×16 左右的小尺寸、粗描边、简洁配色、卡片式 UI），**不得复制、描摹或改色**其他作品的角色、图标、徽章、名称或界面布局。
- 「BongoCat」等现有作品的名称、角色形象同样不得使用；我们只借鉴「宠物随键盘输入拍爪」这一通用玩法。
- 外包或 AI 辅助生成的素材，需确认来源可商用，并在 PR 中注明出处。
- **不做现有 IP 角色或真人形象**（例如自嘲熊、暴走漫画表情、月薪喵、阿衰、憨豆先生）：它们的形象和名称属于原作者或本人，商业发行有侵权风险。想要类似的「梗感」，就做原创角色（如 v0.3 的躺平熊、柚子卡皮巴拉）和原创表情（暴走、无语、得意……），只借鉴情绪和氛围，不借鉴具体造型。
- 字体需确认授权（M5GFX 自带的 efont 为 BSD 许可；桌面端目前用 SDL 内置调试字体，正式版需替换为可商用像素字体）。

## 文件格式（`assets/sprites/*.sprite`）

```
size 16 16                 # 所有帧统一尺寸

palette                    # <字符> <RRGGBB> <名称>，'.' 固定为透明
K 2B2233 outline
W F6EBD9 body
end

skin matcha 抹茶 W=CFE8B8   # 皮肤：只替换部分调色板颜色

frame idle_open            # 帧：16 行 × 16 个字符
................
...
end

frame tap_right = mirror tap_left   # 镜像已有帧，省得手画

overlay straw_hat 草帽 slot=head level=3 price=40   # 配饰：部位 head/face/neck/back
...                                                  # behind = 画在身体后面（翅膀、披风）
end

skin matcha 抹茶 level=5 price=60 W=CFE8B8 ...       # 皮肤：解锁等级、价格、调色板替换
```

修改后运行 `python3 tools/sprite_compiler.py`（CI 会用 `--check` 确认生成文件已更新）。

### 物种与表情层（v0.3）

```
species cat 猫猫 en=Cat           # 之后的皮肤和帧都属于这个物种
skin orange_cat 橘猫 level=1 price=0 W=FFE2BE S=F5C690 A=E8964A
frame idle ... end                 # 无表情身体（坐在键盘前）
frame tap  ... end                 # 无表情身体（左爪抬起拍键盘）

face angry ... end                 # faces.sprite：只画五官和角落特效，'.' = 保留身体
derive angry = idle + angry        # 合成规则：每个物种自动得到 angry 帧
derive tap_right = mirror tap_left
emote angry 生气                   # 出现在 CoreS3「互动」页
```

- 一个新物种只需画 `idle` 和 `tap` 两个无表情身体，其余 30 多帧（眨眼、吃饭、睡觉、14 种新表情……）由 `faces.sprite` 自动合成；物种自己画了同名帧时以物种的为准。
- 五官位置所有物种通用：眼睛 (5,6–7) 与 (10,6–7)，嘴 (7–8,8)，腮红 (4,8) 与 (11,8)。这块区域（列 4–11、行 5–10）要保持身体色 `W`，物种特征（条纹、耳朵、斑块）画在外圈。
- 皮肤属于声明它的物种，选皮肤就等于选物种。
- 新物种用到的额外颜色：`A` 条纹/花色、`E` 耳朵/斑块、`V` 口鼻/肚皮。

### 当前帧约定

| 帧名 | 用途 |
|---|---|
| `idle_open` | 默认待机 |
| `idle_blink` | 眨眼 |
| `tap_left` / `tap_right` | 左/右爪拍键盘 |
| `eat` | 进食 |
| `sleep` | 睡觉 |
| `happy` / `love` / `pat` | 被单击 / 连点 / 长按摸摸 |
| `hungry` | 饱腹低于 25 |
| `work_left` / `work_right` | 番茄钟专注中，交替打字 |
| `yawn` | 休息中、久未互动 |
| `look_left` / `look_right` | 空闲时东张西望 |
| `celebrate` | 升级、成就、完成专注 |

新增帧会自动生成 `FrameId` 枚举项，再在 `PetEngine::frame()` 中决定何时使用。

### 调色板角色

皮肤只应替换「身体」类颜色（`W` 身体、`S` 阴影、`L` 叶子）；描边、眼睛、键盘等保持一致，保证所有皮肤可读性统一。

## 绘制尺寸

| 平台 | 倍数 | 实际尺寸 |
|---|---|---|
| 桌面 | 10× | 160×160 |
| CoreS3 | 8× | 128×128 |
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

1. 在 `.scene` 中添加 `prop`（必要时在调色板加新颜色），在 `scene` 中 `place` / `tile` 它。
2. `python3 tools/scene_compiler.py`（CI 用 `--check` 保证生成文件同步）。
3. `cmake --build build --target pixelpetie_preview && ./build/core/pixelpetie_preview docs/images/scenes_preview.png` 查看效果。

道具与场景数量没有硬编码上限（光照最多 8 种）。当前共 25 个道具、2 个场景、4 种光照。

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
- 装饰库最多 64 件（存档用 64 位掩码记录拥有情况）。

# 物品图标（`assets/items/*.icons`）

```
food apple 苹果 satiety=15 mood=4 xp=5 weight=20 price=5 level=1   # 8x8
...
end

badge hello_petie                                                  # 12x12，顺序与 AchievementId 一致
...
end
```

编译：`python3 tools/item_compiler.py --preview docs/images/items_preview.png`。
