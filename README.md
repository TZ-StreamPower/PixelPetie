# PixelPetie

一只住在你桌面和 M5Stack CoreS3 上、会对你的键盘鼠标做出反应的原创像素宠物。

![Petie 占位素材预览](docs/images/sprites_preview.png)

![宠物之家场景预览：室内/户外 × 清晨/白天/黄昏/夜晚，以及雨雪天气](docs/images/scenes_preview.png)

> 当前为基础框架（v0.1）：宠物 **Petie**（头顶双叶嫩芽的麻薯团子）的占位像素素材、CoreS3 上的「宠物之家」场景（室内/户外、四种时段光照、雨雪天气）、共享的养成逻辑、桌面端与 CoreS3 固件的可运行骨架。

## 目标平台

| 平台 | 技术栈 | 状态 |
|---|---|---|
| 桌面（Windows / macOS / Linux），后续上架 Steam | C++17 + SDL3（透明置顶无边框窗口、托盘菜单、全局键鼠钩子） | 可运行骨架 |
| M5Stack CoreS3（ESP32-S3，320×240 触屏） | PlatformIO + Arduino + M5Unified | 可运行骨架 |
| iOS（远期） | SwiftUI + 复用 C++ 核心（Swift/C++ 互操作）或 SDL3 | 规划中 |

## 仓库结构

```
assets/sprites/     宠物像素素材源文件（*.sprite），所有平台共用
assets/scenes/      宠物之家场景素材（*.scene）：道具、场景布局、光照氛围
tools/              sprite_compiler.py / scene_compiler.py：把素材编译为 C++ 数据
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

操作：拖动宠物移动窗口；单击宠物 = 摸摸；`F` 喂食、`P` 专注 25 分钟、`S` 换皮肤、`A` 换配饰、`H` 显示/隐藏状态栏、`Esc` 退出；托盘菜单提供同样的功能。
macOS 首次运行需在「系统设置 › 隐私与安全性 › 输入监控」中允许，才能在后台响应键盘。

### CoreS3 固件

```bash
pip install platformio
cd firmware/cores3
pio run -t upload && pio device monitor
```

触摸宠物 = 摸摸；底部按钮：喂食 / 专注 / 形象 / 场景（单击切换室内/户外，长按切换光照：跟随时间→清晨→白天→黄昏→夜晚）。光照默认按本地时间（`main.cpp` 中 `kTzOffsetHours`，默认 UTC+8）自动变化，天气每天随机。通过 USB 串口还可以让它跟随电脑输入、预览光照与天气，见 [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md#串口桥接协议)。

### 修改像素素材

编辑 `assets/sprites/*.sprite` 或 `assets/scenes/*.scene` 后运行：

```bash
python3 tools/sprite_compiler.py --preview docs/images/sprites_preview.png
python3 tools/scene_compiler.py
cmake --build build --target pixelpetie_preview
./build/core/pixelpetie_preview docs/images/scenes_preview.png
```

## 文档

- [架构说明](docs/ARCHITECTURE.md)
- [玩法与系统设计](docs/DESIGN.md)
- [开发路线图](docs/ROADMAP.md)
- [像素素材规范与原创性约定](docs/ASSETS.md)
- [长期发展备忘录：Steam 上架、定价、推广、iOS、变现](docs/strategy/README.md)
