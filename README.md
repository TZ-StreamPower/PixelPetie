# PixelPetie

一只住在你桌面和 M5Stack CoreS3 上、会对你的键盘鼠标做出反应的原创像素宠物。

![Petie 占位素材预览](docs/images/sprites_preview.png)

![宠物之家场景预览：室内/户外 × 清晨/白天/黄昏/夜晚、雨雪天气、不同装扮与家居](docs/images/scenes_preview.png)

![食物与成就徽章](docs/images/items_preview.png)

![家居装饰库](docs/images/decor_preview.png)

> v0.2：原创宠物 **Petie**（头顶双叶嫩芽的麻薯团子）16 帧动作；装扮（9 皮肤 + 15 配饰）、10 种食物、番茄钟、19 个成就、35 件家居装饰；CoreS3 上带底部菜单栏的「宠物之家」（室内/户外、四时段光照、雨雪天气）。

## 目标平台

| 平台 | 技术栈 | 状态 |
|---|---|---|
| 桌面（Windows / macOS / Linux），后续上架 Steam | C++17 + SDL3（透明置顶无边框窗口、托盘菜单、全局键鼠钩子） | 可运行骨架 |
| M5Stack CoreS3（ESP32-S3，320×240 触屏） | PlatformIO + Arduino + M5Unified | 可运行骨架 |
| iOS（远期） | SwiftUI + 复用 C++ 核心（Swift/C++ 互操作）或 SDL3 | 规划中 |

## 仓库结构

```
assets/sprites/     宠物像素素材源文件（*.sprite），所有平台共用
assets/scenes/      宠物之家场景素材（*.scene）：道具、装饰库、槽位、场景布局、光照氛围
assets/items/       物品图标（*.icons）：食物 8×8、成就徽章 12×12
tools/              sprite_compiler.py / scene_compiler.py / item_compiler.py：把素材编译为 C++ 数据
                    render_preview.cpp：用真实渲染代码生成预览图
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

操作：拖动宠物移动窗口；单击宠物 = 摸摸；`F` 喂食、`P` 专注 25 分钟、`S` 换皮肤/物种、`E` 播放下一个表情、`A` 换配饰、`H` 显示/隐藏状态栏、`Esc` 退出；托盘菜单提供同样的功能。当前是测试构建（`-DPIXELPETIE_TEST_MODE=ON`，默认开）：金币无限、全部解锁。
macOS 首次运行需在「系统设置 › 隐私与安全性 › 输入监控」中允许，才能在后台响应键盘。

### CoreS3 固件

```bash
pip install platformio
cd firmware/cores3
pio run -t upload && pio device monitor
```

底部菜单栏：**家**（场景；单击宠物=开心，连点会逐级变成喜欢/生气/晕乎/暴走，长按=摸摸；右上角「换场景」打开 21 个场景的选择器）/ **互动**（18 种表情一键播放）/ **喂食**（单击喂、长按买）/ **专注**（番茄钟）/ **装扮**（皮肤、头/脸/颈/背配饰、家居装饰）/ **成就**。光照默认按本地时间（`main.cpp` 中 `kTzOffsetHours`，默认 UTC+8）自动变化，天气每天随机。通过 USB 串口还可以让它跟随电脑输入、预览光照与天气，见 [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md#串口桥接协议)。

### 修改像素素材

编辑 `assets/` 下的素材文件后运行：

```bash
python3 tools/sprite_compiler.py --preview docs/images/sprites_preview.png
python3 tools/scene_compiler.py
python3 tools/item_compiler.py --preview docs/images/items_preview.png
cmake --build build --target pixelpetie_preview
./build/core/pixelpetie_preview docs/images/scenes_preview.png docs/images/decor_preview.png
```

## 文档

- [架构说明](docs/ARCHITECTURE.md)
- [玩法与系统设计](docs/DESIGN.md)
- [开发路线图](docs/ROADMAP.md)
- [像素素材规范与原创性约定](docs/ASSETS.md)
