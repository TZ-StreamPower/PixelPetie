# 架构说明

## 设计原则

1. **一份逻辑，多个外壳。** 所有养成规则都在 `core/`（纯 C++17、无平台头文件、无动态分配、无异常），桌面端、CoreS3、未来的 iOS 只负责输入、绘制、存储三件事。
2. **时间由外部注入。** 核心从不自己读时钟，每次调用都传入 `Now{sec, ms}`；因此逻辑可单测、可回放，离线时长（关机期间饥饿下降等）在 `PetEngine::load()` 中统一结算。
3. **素材即数据。** 像素素材是可读、可 diff 的文本文件，由 `tools/sprite_compiler.py` 编译成 C++ 常量数组，两端共享同一份；皮肤是调色板替换，配饰是叠加层，几乎零额外存储。
4. **隐私优先。** 全局键鼠钩子只**计数**，不记录键值和内容。这对 Steam 审核和用户信任都很重要。

## 模块图

```
             assets/sprites/*.sprite
                       │  tools/sprite_compiler.py
                       ▼
┌──────────────────── core/ (pixelpetie_core) ────────────────────┐
│ sprite_data   帧 / 皮肤调色板 / 配饰叠加层（生成）               │
│ scene_data    宠物之家道具 / 场景布局 / 光照氛围（生成）         │
│ scene         分层渲染、光照着色、天空渐变、雨雪与萤火虫        │
│ item_data     食物 / 成就徽章图标与属性（生成）                   │
│ PetEngine     输入→经验、金币、食物背包与商店、装扮、家居槽位、     │
│               番茄钟、成就、行为与动画帧、事件队列                 │
│ achievements  成就表（apiName 将 1:1 对应 Steam / Game Center）  │
│ save_codec    key=value 文本存档，向前/向后兼容                  │
│ Canvas        绘制抽象，drawPet() 做最近邻放大 + 行程合并         │
└──────────────┬──────────────────────────────┬───────────────────┘
               │                              │
   desktop/ (SDL3)                     firmware/cores3/ (M5Unified)
   - 透明置顶无边框窗口、拖动          - 320×240 横屏；场景 80×45 逻辑像素 ×4
                                       - 背景层/前景层缓存为 PSRAM 精灵，仅在
                                         场景/光照/天气变化时重绘
   - 全局输入：Win LL Hook /           - 触摸：摸宠物 + 三个按钮
     macOS CGEventTap / Linux 待做     - USB 串口桥接（电脑输入→宠物）
   - 托盘菜单 + 快捷键                 - NVS(Preferences) 存档，每 2 分钟
   - 存档：SDL_GetPrefPath/save.txt    - RTC(BM8563) 提供墙钟
                                       - ui.cpp：底部菜单栏 + 5 个页面
   - platform_services：Steam 接入缝
```

## 核心 API 速览

```cpp
PetEngine engine;                       // 可传入自定义 Rules 调整数值
engine.hatch(now) / engine.load(saved, now);
engine.onInput({InputKind::KeyDown}, now);   // 每次按键/点击/触摸
engine.feed(now, FoodId::Apple);             // Ok / Full / Cooldown / NoFood
engine.buyFood(FoodId::Apple); engine.buySkin(..); engine.buyAccessory(..); engine.buyDecor(..);
engine.toggleAccessory(OverlayId::StrawHat);  // 按部位穿戴/脱下
engine.placeDecor(SlotId::InWallA, DecorId::WallClock);
engine.focusStart(now); focusPause/Resume/Skip/Stop(now);  // 番茄钟
engine.update(now);                          // 每帧调用
engine.frame(now);                           // 当前应绘制的动画帧
while (engine.pollEvent(ev)) { ... }         // 升级、成就、专注完成 → UI 提示 / Steam 成就
drawPet(canvas, frame, state.outfit, x, y, scale);

// 宠物之家（CoreS3）：每帧顺序 = 背景层 → 动态效果 → 宠物 → 前景层
SceneView view{SceneId::Outdoor, lightingForHour(hour), weatherForDay(day)};
drawSceneLayer(canvas, view, Layer::Back, 0, 0, 4);   // 可缓存
drawSceneEffects(canvas, view, now.ms, 0, 0, 4);       // 雨、雪、萤火虫
drawPetInScene(canvas, view, frame, state.outfit, 0, 0, 4);  // 宠物同样受光照着色
drawSceneLayer(canvas, view, Layer::Front, 0, 0, 4);  // 可缓存
encodeSave(state, buf, size) / decodeSave(text, state);
```

所有数值（经验曲线、每日输入经验上限、饥饿速度……）集中在 `core/include/pixelpetie/rules.h`。

## 存档格式

UTF-8 文本，每行 `key=value`。未知字段忽略、缺失字段取默认值，所以加字段无需迁移脚本。`saveVersion` 预留给不兼容变更。桌面端先写 `.tmp` 再改名，避免写一半崩溃导致坏档。

## 串口桥接协议

CoreS3 通过 USB CDC（115200）接收文本命令，每行一条：

| 命令 | 含义 |
|---|---|
| `K` | 一次键盘按键 |
| `M` | 一次鼠标点击 |
| `T <unix秒>` | 校准 RTC 时钟，回复 `OK time` |
| `L <0-3\|a>` | 光照：0 清晨、1 白天、2 黄昏、3 夜晚、`a` 跟随时间 |
| `W <0-2\|a>` | 天气：0 晴、1 雨、2 雪、`a` 每日天气 |
| `S <n>` | 场景编号（0 室内、1 户外、2 海边 …… 共 21 个，顺序见 `scene_data.h`） |
| `D` | 打印屏幕尺寸与旋转（排查显示问题） |
| `C <n>` | 调试：增加 n 金币 |
| `R` | 重置宠物（新存档） |
| `X <0\|1>` | 测试模式开/关（无限金币、全部解锁） |
| `E <n>` | 播放第 n 个表情（`sprites::kEmotes`） |
| `K <n>` | 换上第 n 款皮肤（测试用，测试模式下免费） |
| `G <n>` | 切换底部标签页：0 家、1 互动、2 喂食、3 专注、4 装扮、5 成就；9 打开场景选择器 |
| `P` | 截屏：先回 `SHOT <宽> <高>`，再发送 宽×高×3 字节 RGB |

计划中的桌面端「伴侣模式」会把全局输入计数转发到串口，让桌上的 CoreS3 和屏幕上的宠物同步敲键盘（见路线图）。后续可平移到 BLE。

## 为什么选这套技术栈

- **C++ 核心**：ESP32 只能高效跑 C/C++；Steamworks SDK 是 C++；iOS 可通过 Swift 5.9+ 的 C++ 互操作直接调用。一份代码覆盖全部目标。
- **SDL3 桌面端**：原生支持透明窗口、置顶、托盘、跨平台打包，体积小、启动快、常驻内存低（桌宠很看重这个），也是 Steam 上大量游戏使用的库。
- **PlatformIO + M5Unified**：官方维护的 CoreS3 驱动（屏幕、触摸、RTC、扬声器、电源），命令行可构建，便于 CI。

如果后期桌面端需要更复杂的 UI（商店页、图鉴页），可在 SDL3 之上加 Dear ImGui 或自绘像素 UI，核心不受影响。
