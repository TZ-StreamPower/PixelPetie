# 02 · Steam 上架与定价

[← 返回目录](README.md)

## 1. 上架流程与硬性时间

来自 Steamworks 官方文档：[^onboarding][^appfee]

| 步骤 | 说明 | 耗时 |
|---|---|---|
| 签协议 | 保密协议 + Steam 发行协议 | 当天 |
| 付 Steam Direct 费用 | **每款 100 美元**，不退，但产品调整后总收入达到 **1,000 美元**后会返还 | 当天 |
| 银行与税务资料 | 身份验证；账户名必须与法定主体一致（个人 or 公司要先决定） | 2–7 个工作日 |
| 商店页 & 构建审核 | 每次提交都要审 | 1–5 天 |
| 「即将推出」页面公开 | **发布前至少公开 2 周** | ≥ 14 天 |
| 付费后等待期 | 付 App 费用后 **30 天**才能发布 | ≥ 30 天 |

**结论：** 最晚在计划发布日前 1.5–2 个月完成注册。但实际上**应该尽早上线「即将推出」页**，因为愿望单需要时间累积（见下）。

### 技术清单（补充 ROADMAP M3）

- Steamworks SDK：成就、云存档（直接映射现有 `achievements.h` 与 `save_codec`）
- **Steam 库存服务（Inventory Service）**：如果做「挂机掉落」，用官方的 playtime generator 掉落机制，不要自己发放。[^inventory]
- 创意工坊（可选）：皮肤/家具/场景用现有 `.sprite` / `.scene` 文本格式，天然适合玩家投稿
- 透明窗口 + 全局输入在 Steam 覆盖层下的兼容性、Steam Deck 是否支持（桌宠在 Deck 上意义不大，可标注不支持）
- 隐私说明写进商店页：**只统计按键次数，不记录内容**。这是桌宠被质疑「键盘记录器」时的定心丸。

## 2. 愿望单与 Steam 新品节（Next Fest）

- Next Fest 每年约三届（2 月、6 月、10 月），Demo 参加，是独立游戏最重要的免费曝光。
- howtomarketagame 的 2026 年 2 月数据：**进节前愿望单数是最强的预测因子**。[^snf]
  - 进节前 0–999：节内中位数只拿到 322 个愿望单
  - 1,000–9,999：中位数 1,006
  - 10,000–99,999：中位数 5,215
  - Demo「玩过并加愿望单」转化率中位数约 16%
  - 建议：进节前至少约 2,000 愿望单；Demo 提前放出打磨；用独立的 Demo 页面收集反馈；**正式发布前最后一届 Next Fest 再参加**
- Rusty's Retirement 首发前约 14 万愿望单，并把发布日卡在 Steam「农场节」前，形成两个销售高峰。[^rusty]

**对我们的建议：**
1. 「即将推出」页 + 一个 3–5 秒的循环 GIF（Petie 跟着打字拍爪 + 宠物之家昼夜切换），越早越好。
2. 桌宠天然适合 Demo：Demo = 免费本体的有限版本（比如只有室内场景、等级上限 10）。
3. 关注 Idler Fest 之类的主题节，把发布或大更新卡在主题节附近。

## 3. 商业模式选项

| 选项 | 例子 | 优点 | 缺点 |
|---|---|---|---|
| **A. 免费本体 + 付费扩展/外观**（推荐） | Desktop Mate、VPet（免费 + 工坊） | 桌宠热度榜被免费品占据，传播门槛最低；后续每个内容更新都能卖 | 需要持续做内容；要设计好「免费够好玩、付费更想要」的边界 |
| B. 低价买断 + 支持者包 | Rusty's Retirement（7 美元 + 4 美元 DLC） | 收入可预测；玩家没有「被收割」感；中国玩家买单 | 传播门槛高于免费；需要更完整的首发内容 |
| C. 纯免费 + 可交易掉落 | Bongo Cat | 传播最强 | 几乎没收入、机器人刷量、需要运营市场 |

**推荐 A 的具体形态（草案）：**

| 内容 | 价格（草案） | 说明 |
|---|---|---|
| PixelPetie 本体 | 免费 | 桌面宠物、个性系统、专注计时、基础配饰、成就 |
| 「宠物之家」扩展 | 约 4.99 美元（国区参考 ¥18–25） | 场景小窗模式、装修、天气/季节场景、更多宠物日常行为 |
| 外观包（季节/节日） | 约 1.99–2.99 美元（国区参考 ¥6–12） | 皮肤 + 配饰 + 家具一套，绑定季节活动 |
| 支持者包 | 约 3.99 美元 | 专属配饰 + 原声 + 设定集，给想支持的人 |
| CoreS3 实体伙伴 | 硬件另售 | 见 [05](05-retention-monetization-hit.md#4-cores3-实体伙伴差异化与高客单价) |

> 国区价格是根据同类独立作品的经验估计，**不是 Steam 官方推荐值**；正式定价时用 Steamworks 的「Propose Pricing」工具生成各币种建议再微调。

## 4. 定价与折扣规则（Steamworks）

来自官方定价文档：[^pricing]

- 支持 37 种货币；有三种换算参考（纯汇率 / 购买力 / 多变量）和建议价工具，**但 Steam 不强制**。
- **漏填某种货币 = 该地区买不到。**
- 最低价：基础价不得低于 0.99 美元档位的等值。
- 折扣冷却：发布后 30 天内、涨价后 30 天内、首发折扣结束后 30 天内都不能再打折；**首发折扣可以单独设置**。
- 免费 ↔ 付费互转需要联系 Steam 并提前一周通知用户 → **一开始就想好是否免费**。
- 区域定价要谨慎：业内人士提醒，区域价不合理 + 本地化差是差评轰炸的常见原因。[^regional-bomb]

## 5. 关于 Steam 中国（蒸汽平台）

- 蒸汽平台是与完美世界合作的独立国服，**游戏需要版号**（由国内出版单位申请）；**非游戏类应用不需要版号，可自行发布**。[^steamchina]
- 国内玩家目前主要还是用 Steam 国际版购买（Rusty's 26% 销量来自中国就是例子）。**短期不考虑蒸汽平台**；长期如果找到国内发行合作方再评估。
- 是否把 PixelPetie 定位为「软件/工具」而非「游戏」？在 Steam 国际版上影响不大（Bongo Cat、Desktop Mate 都在游戏分类下），但在蒸汽平台和 iOS 国区会影响版号要求，见 [04](04-ios.md)。

---

[^onboarding]: Steamworks, *Onboarding* — <https://partner.steamgames.com/doc/gettingstarted/onboarding>
[^appfee]: Steamworks, *Steam Direct Fee* — <https://partner.steamgames.com/doc/gettingstarted/appfee>
[^inventory]: Steamworks, *Steam Inventory Service* — <https://partner.steamgames.com/doc/features/inventory>
[^snf]: howtomarketagame, *Benchmarks: How many wishlists can I get from Steam Next Fest*（2026-02 数据）— <https://howtomarketagame.com/2025/03/26/benchmarks-how-many-wishlists-can-i-get-from-steam-next-fest/>
[^rusty]: GameDiscoverCo — <https://newsletter.gamediscover.co/p/how-rustys-retirement-idle-farmed>
[^pricing]: Steamworks, *Pricing* — <https://partner.steamgames.com/doc/store/pricing>
[^regional-bomb]: GamesRadar+, *Steam expert warns devs to use good regional pricing and localization…* — <https://www.gamesradar.com/games/entire-nations-will-hate-you-steam-expert-warns-devs-to-use-good-regional-pricing-and-localization-if-they-dont-want-silksong-style-review-bombs/>
[^steamchina]: Steamworks, *Steam China* — <https://partner.steamgames.com/doc/store/china>
