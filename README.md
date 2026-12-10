# PixelPetie

一只住在你桌面和 M5Stack CoreS3 上、会对你的键盘鼠标做出反应的原创像素宠物。

![18 个原创物种 × 32 个表情帧、全部皮肤与配饰](docs/images/sprites_preview.png)

![30 个场景一览：每个场景配一个不同物种与表情](docs/images/world_preview.png)

![宠物之家场景预览：室内/户外 × 清晨/白天/黄昏/夜晚、雨雪天气、不同装扮与家居](docs/images/scenes_preview.png)

![食物与成就徽章](docs/images/items_preview.png)

![家居装饰库](docs/images/decor_preview.png)

> v0.4：**互动与个性系统**——悬停、抚摸、双击击掌、长按抱抱、拖拽晃晕、甩出去撞边反弹、滚轮挠痒、视线跟随、小跟班等轻量鼠标交互；宠物有性格（爱玩/粘人/慵懒/好奇/脾气），会根据现实时间、天气、节日、你连续工作多久、多久没理它、随机事件调整心情和反应，闲着时会自娱自乐；亲密度；头顶像素气泡与台词；桌面菜单改为带实时头像卡片的图标分页。详见 [docs/PERSONALITY.md](docs/PERSONALITY.md)。
>
> v0.3：**18 个原创物种**（麻薯家族、猫猫、狗子、鼠鼠、兔兔、呱呱、企鹅、小黄鸭、飘飘、熊猫、卡皮巴拉，以及原创梗系角色躺平熊、打工喵、爆表脸、倒霉蛋、憨憨豆），每个都有 **32 个表情帧** 与对应的互动反馈；79 套皮肤、41 件配饰、17 种食物、22 个成就；**30 个场景**（20 户外 + 10 室内）与 106 件家居装饰；测试用的无限金币模式。
>
> v0.2：Petie（麻薯团子）、装扮、食物、番茄钟、成就、家居装饰；CoreS3 上带底部菜单栏的「宠物之家」（四时段光照、雨雪天气）。

## 目标平台

| 平台 | 技术栈 | 状态 |
|---|---|---|
| 桌面（Windows / macOS / Linux），后续上架 Steam | C++17 + SDL3（透明置顶无边框窗口、托盘菜单、全局键鼠钩子） | 可运行骨架 |
| M5Stack CoreS3（ESP32-S3，320×240 触屏） | PlatformIO + Arduino + M5Unified | 可运行骨架 |
| iOS（远期） | SwiftUI + 复用 C++ 核心（Swift/C++ 互操作）或 SDL3 | 规划中 |

## 仓库结构

```
assets/sprites/     角色像素素材（00_common + 每个物种一个 *.sprite），所有平台共用
assets/scenes/      宠物之家场景素材（*.scene）：道具、装饰库、槽位、场景布局、光照氛围
assets/items/       物品图标（*.icons）：食物 8×8、成就徽章 12×12
tools/              sprite_compiler.py / scene_compiler.py / item_compiler.py：把素材编译为 C++ 数据
                    render_preview.cpp：用真实渲染代码生成预览图
  authoring/        生成素材源文件的脚本（角色、场景、物品），改素材从这里改
core/               共享 C++ 核心：宠物状态、经验/等级、喂食、专注计时、成就、存档编解码、绘制
  include/pixelpetie/  公共头文件（sprite_data.h 为生成文件）
  src/                 实现（src/generated 为生成文件）
  tests/               无依赖单元测试
desktop/            SDL3 桌面端
firmware/cores3/    M5Stack CoreS3 固件（PlatformIO 工程）
docs/               架构、玩法设计、路线图、素材规范
```

## 快速开始

### 桌面端

需要 CMake ≥ 3.20 与 C++17 编译器；首次配置会自动下载 SDL3。

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build          # 运行核心单元测试
./build/desktop/pixelpetie      # Windows: build\desktop\Release\pixelpetie.exe
```

Linux 需先安装 SDL3 的 X11/Wayland 开发依赖（见 [SDL README-linux](https://wiki.libsdl.org/SDL3/README-linux#build-dependencies)）。只想跑核心测试可加 `-DPIXELPETIE_BUILD_DESKTOP=OFF`。

操作：拖动宠物移动窗口（快速松手会甩出去）；单击 = 摸摸，双击 = 击掌，长按 = 抱抱，在宠物身上左右晃鼠标 = 抚摸，滚轮 = 挠痒痒（完整手势表见 [docs/PERSONALITY.md](docs/PERSONALITY.md)）。**宠物右下角的 ☰ 按钮**（或右键宠物、按 `M`）打开像素风设置菜单（顶部是实时头像卡片，下面分「互动 / 陪伴 / 形象 / 窗口 / 其他」五页）：视线跟随、甩动反弹、小跟班、头顶气泡、休息提醒、勿扰模式、天气（联网城市或手动）、喂食与选食物、专注开关与时长、表情、角色 / 皮肤 / 四个配饰槽、窗口大小、不透明度、总在最前、状态栏、锁定位置、回到屏幕中间、键鼠互动开关、无限金币、隐藏宠物、退出。隐藏后从托盘「显示宠物」或 `Ctrl+Alt+P`（Windows）找回。窗口设置保存在存档旁的 `settings.txt`。

快捷键：`F` 喂食、`P` 专注、`C` 换物种、`S` 换皮肤、`A` 换帽子、`E` 下一个表情、`U` 无限金币、`H` 状态栏、`M` 菜单、`Esc` 退出。
测试构建默认开启无限金币模式（CMake 选项 `PIXELPETIE_SANDBOX`，发行版设为 `OFF`）。
macOS 首次运行需在「系统设置 › 隐私与安全性 › 输入监控」中允许，才能在后台响应键盘。

### CoreS3 固件

```bash
pip install platformio
cd firmware/cores3
pio run -t upload && pio device monitor
```

底部菜单栏：**家**（场景；单击宠物=开心/大笑/害羞，连点=喜欢→晕→生气→暴走，长按=摸摸；右上角「换场景」打开 30 个场景的缩略图选择、「表情」打开表情面板、切换光照；**长按金币**开关无限金币测试模式）/ **喂食**（单击喂、长按买，粉点 = 当前物种最爱）/ **专注**（番茄钟）/ **装扮**（形象、皮肤、头/脸/颈/背配饰、家居装饰）/ **成就**。
固件默认是测试构建（`platformio.ini` 中 `-DPIXELPETIE_SANDBOX=1`）：新存档或首次刷入时自动开启无限金币，全部素材可直接试用。光照默认按本地时间（`main.cpp` 中 `kTzOffsetHours`，默认 UTC+8）自动变化，天气每天随机。通过 USB 串口还可以让它跟随电脑输入、预览光照与天气，见 [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md#串口桥接协议)。

### 修改像素素材

素材源文件由 `tools/authoring/` 下的脚本生成，修改脚本后运行：

```bash
python3 tools/authoring/make_cast.py && python3 tools/sprite_compiler.py --preview docs/images/sprites_preview.png
python3 tools/authoring/make_scene.py && python3 tools/scene_compiler.py
python3 tools/authoring/make_items.py && python3 tools/item_compiler.py --preview docs/images/items_preview.png
cmake --build build --target pixelpetie_preview
./build/core/pixelpetie_preview docs/images/scenes_preview.png docs/images/decor_preview.png docs/images/world_preview.png
```

## 文档

- [架构说明](docs/ARCHITECTURE.md)
- [玩法与系统设计](docs/DESIGN.md)
- [开发路线图](docs/ROADMAP.md)
- [像素素材规范与原创性约定](docs/ASSETS.md)
- [长期发展备忘录：Steam 上架、定价、推广、iOS、变现](docs/strategy/README.md)
