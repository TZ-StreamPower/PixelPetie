# 04 · 把 CoreS3 体验移植到 iOS

[← 返回目录](README.md)

## 1. 为什么 CoreS3 的体验适合 iOS

CoreS3 版本本来就是「触屏 + 宠物之家场景 + 番茄钟 + 不依赖全局键盘」，和 iOS 的使用方式几乎一致：
- 320×240 触屏卡片界面 → iPhone 竖屏/小组件
- 宠物之家（室内/户外、四时段光照、天气）→ 主界面 + 锁屏/桌面小组件
- 专注计时 → **实时活动（Live Activity）+ 灵动岛**倒计时，Petie 在灵动岛里打瞌睡/敲键盘

iOS **不能**在后台监听全局键盘输入（ROADMAP 已注明），所以 iOS 版的核心循环要从「你打字它拍爪」换成「你专注/完成待办，它成长，它有自己的日常」。

## 2. 技术路线

| 方案 | 做法 | 优点 | 缺点 |
|---|---|---|---|
| **A. SwiftUI 外壳 + C++ 核心**（推荐） | Swift 5.9 起可以直接调用 C++（Xcode 里开启 C++ interop），复用 `core/` 的规则、存档、绘制[^swiftcxx][^wwdc] | 小组件、Live Activity、iCloud、内购都是原生 API，最省事；核心逻辑一份代码多端共用 | 需要写 Swift UI 层；小组件不能跑实时渲染循环，要预渲染时间线 |
| B. SDL3 直接移植 | 复用桌面端渲染循环 | 主界面移植快 | 小组件、灵动岛仍要用 Swift 写，等于两套 UI |

**现在可以为 iOS 做的准备（不影响桌面开发）：**
- 保持 `core/` 无平台依赖（当前已经做到），新增的个性系统也放在 core 里，天气/时间等外部输入通过接口注入
- 绘制层输出纯像素 buffer（现状如此），iOS 端只需把 buffer 贴成 `CGImage`
- 存档格式保持文本/版本号，方便日后 iCloud 同步与桌面端互通

## 3. 小组件与留存

健康养成类 App **Finch**（养一只小鸟的自我关怀 App）是最好的参照：估计月活约 1,000 万，D1/D7 留存 54%/37%，高于多邻国（51%/35%）。[^finch] 它的小组件设计要点：

1. 小组件展示**正在发生的状态**（宠物穿着、房间、季节），而不是静态截图
2. **约定机制**：完成任务后宠物去「冒险」，小组件显示进行中/已完成，吸引你回来看
3. 一根清晰的进度条，把行动和奖励连起来
4. 早晨签到、晚上聊天、随机朋友来访等**微事件**，制造每天的锚点和惊喜，而不是狂推通知

对 PixelPetie 的翻译：
- 锁屏小组件：Petie 当前在做的事（「在窗边看雨」「在等你下班」）
- 桌面中号小组件：宠物之家缩略场景 + 今日专注进度条
- 灵动岛：专注倒计时期间 Petie 陪你打字
- 「Petie 出门散步了，2 小时后回来，会带回一件家具」——约定机制

## 4. App Store 规则与收入分成

- **小型企业计划**：上一年收入不超过 100 万美元的开发者，佣金从 30% 降到 **15%**；订阅从第一天起 15%。[^sbp]
- 苹果开发者账号年费（个人/公司账号类型影响 App Store 上显示的卖家名称）

## 5. 国区上架：最大的不确定性 ⚠️

| 要求 | 说明 |
|---|---|
| **ICP 备案号** | 自 2023 年 10 月起，国区新上架 App 都需要有效的 ICP 备案号。[^singular][^macrumors] 有中国国籍或国内主体可以申请；海外主体基本需要国内合作方。甚至有纯离线 App 因缺少备案被国区下架的案例。[^apple-forum] |
| **游戏版号** | 国区上架的**游戏**需要额外的审批号（版号）。2020 年苹果开始严格执行时，付费和内购游戏受影响，免费无内购的游戏当时不受影响；版号流程可能长达半年以上。[^pgbiz] 2020 年苹果曾一次性下架约 3.9 万款游戏。[^singular] |

**可选路径：**

1. **先上海外区 + 港澳台**（推荐起步）：不需要版号和备案；繁中用户和海外华人也是中文用户。
2. **以「专注/效率工具」身份上国区**：分类选「效率」而非「游戏」，核心是番茄钟 + 待办 + 陪伴宠物。仍需要 ICP 备案；**是否会被审核认定为游戏、仍需版号，需要实际咨询/试提交确认**，不要事先假设可行。
3. **找国内发行合作方申请版号**：周期长、成本高，适合产品已经验证成功之后。

> 发行主体（个人还是公司、在国内还是海外）会直接决定上面哪条路走得通，建议和 Steam 的主体决策一起做。

## 6. iOS 收费方式（草案）

- 免费下载 + **一次性买断解锁「宠物之家」**（与 Steam 付费扩展对应）
- 外观包内购（季节/节日）
- 可选订阅「Petie Plus」：云同步、全部季节场景、专属小组件样式。订阅收入最稳定，但桌宠用户对订阅比较敏感，**先不做，等有数据再评估**
- 桌面 ↔ iOS 账号互通：在一个平台买的外观，在另一个平台是否可用？（涉及平台政策，需要单独研究）

---

[^swiftcxx]: Swift.org, *Mixing Swift and C++* — <https://swift.org/documentation/cxx-interop/>
[^wwdc]: WWDC23, *Mix Swift and C++* — <https://developer.apple.com/videos/play/wwdc2023/10172>
[^finch]: Deconstructor of Fun, *How Wellness App Finch Uses Gamified Widgets to Drive Retention* — <https://www.deconstructoroffun.com/blog/x0hd2ssr80y5n7gv0w967pg7hwd7tl>
[^sbp]: Apple, *App Store 小型企业计划* — <https://developer.apple.com/cn/app-store/small-business-program/>；Adapty 解读 <https://adapty.io/zh/blog/app-store-small-business-program/>
[^singular]: Singular, *iOS apps in China* — <https://www.singular.net/blog/ios-apps-china/>
[^macrumors]: MacRumors（2023-10-03）— <https://www.macrumors.com/2023/10/03/apple-adopts-tighter-china-app-store-rules/>
[^apple-forum]: Apple Developer Forums — <https://developer.apple.com/forums/thread/860227>
[^pgbiz]: PocketGamer.biz（2020，赞助内容，政策细节可能已变化）— <https://www.pocketgamer.biz/asia/comment-and-opinion/73093/what-does-chinas-tightened-isbn-policy-mean-for-developers-entering-the-market/>
