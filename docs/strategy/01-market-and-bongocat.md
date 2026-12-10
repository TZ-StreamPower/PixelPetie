# 01 · 市场与 Bongo Cat 案例

[← 返回目录](README.md)

## 1. 赛道现状：「屏幕底部游戏」的复兴

- 2024–2025 年 Steam 上出现了一波「桌面伙伴 / 屏幕底部」游戏：只占屏幕一角、边工作边挂着。PC Gamer 把它称为 2025 年最显眼的 cozy 趋势之一，并点名了 Tiny Pasture、Desk Garden、Little Aviary、Cornerpond、On-Together（带专注计时的共同办公）等一批作品。[^pcg-trend]
- Valve 专门办过 **Steam Idler Fest**（2025 年 2 月，放置/桌面类主题节，带 Demo 和折扣），说明平台本身在给这个品类导流。[^idlerfest]
- 媒体把这个趋势归因于「低价 + 远程办公」以及「一边做事一边看点什么」的注意力习惯。[^gp-wave]

**对我们的意义：** 品类热度有，但同质化也快。纯「会动的小东西」已经不够，需要**一个让人每天想看它的理由**（个性、成长、陪伴专注）和**一个别人没有的东西**（CoreS3 实体伙伴）。

## 2. 四个参照对象

| 作品 | 模式 | 关键数据 | 我们学什么 |
|---|---|---|---|
| **Bongo Cat**（Irox Games） | 完全免费；挂机掉落帽子/皮肤，可在 Steam 市场交易 | 2025 年 6 月同时在线 17 万+，Steam 第 5；开发商称平均月收入约 3,000 美元，「连一个开发者的工资都付不起」；估计约 50% 在线是机器人[^pcg-bongo] | 极强的传播钩子；但收入几乎为零，机器人问题严重 |
| **Rusty's Retirement**（独立开发者） | 买断 7 美元 + 4 美元「支持者包」外观 DLC | 约 33 万份；首发愿望单约 14 万；支持者包卖出约 3.6 万份（附加率约 11%）；**销量地区：中国 26%、日本 10%、韩国 6%、台湾 4%**；首发 11 种语言[^gdco-rusty] | 低价买断可行；东亚尤其中国玩家是主力；支持者包是低成本的额外收入 |
| **VPet 虚拟桌宠模拟器**（LB Game，国产） | 免费 + 开源 + 创意工坊 | 上架 4 天 3,000+ 评论、98% 好评；摸头、拖动、长时间不理会就睡觉/爬窗口；喂食、工作、学习养成[^vpet] | 证明中文玩家对「有反应、有小脾气」的桌宠买账；创意工坊让社区帮你做内容 |
| **Desktop Mate**（官方角色 + 付费联动） | 本体免费，付费 DLC 角色（初音未来约 20 美元） | 2025 年 1 月上线即登顶 Steam「热门免费」[^desktopmate] | 「免费本体 + 付费角色/外观」在桌宠品类被验证 |

## 3. Bongo Cat 深挖

### 它做对了什么

1. **零门槛的钩子**：你敲键盘，猫就跟着拍桌子。不用教，一眼就懂，截图/录屏天然可传播。
2. **挂着就有奖励**：每 30 分钟掉落一件饰品，稀有度从普通 90% 到传说约 1/500,000。[^bongo-drops] 「挂着=赚」让人不关它。
3. **收集 + 交易**：稀有帽子在 Steam 市场有价格，带来话题和攀比。
4. **自带 IP**：Bongo Cat 本身是多年的网络梗（原画 StrayRogue、动画 DitzyFlama）。[^pcg-bongo]

### 它的问题（我们要避开）

1. **收入极低**：免费 + 只靠市场交易抽成，月入约 3,000 美元。开发商把它当作「疯狂的营销工具」，主要价值是让工作室后续项目被看到。[^pcg-bongo]
2. **机器人刷量**：约一半在线是刷掉落的机器人，在线数虚高，也会稀释正常玩家的掉落价值。[^pcg-bongo]
3. **内容稀释引发反弹**：2025 年 10 月「表情更新」往掉落池加了 100 个表情，玩家担心稀有饰品更难出，开发商 24 小时内道歉并把表情拆到单独的宝箱。[^bongo-emoji] → 任何影响「掉落公平感」的改动都要先公告、再上线。
4. **IP 授权争议**：Demo 阶段就有媒体指出原作者授权情况不明。[^bongo-license] → 我们坚持全原创素材是对的。

### 我们怎么「借鉴而不复制」

| Bongo Cat 的机制 | PixelPetie 的版本 |
|---|---|
| 敲键盘 → 猫拍桌 | 已有：敲键盘 → Petie 拍爪；再加上个性系统让反应**不重复**（今天它困、明天它兴奋） |
| 挂机掉落饰品 | 专注/陪伴时长 → 掉落家具、食物、配饰；**先做不可交易**，避免机器人；以后再评估开放交易 |
| 帽子收集 | 配饰 + 宠物之家装修（收集的东西有地方「摆出来」，比单纯换帽子更有展示欲） |
| 纯免费 | 免费本体 + 付费扩展/外观 + 实体 CoreS3（见 [05](05-retention-monetization-hit.md)） |
| 无内容 | 宠物有「自己的事」：看书、浇花、追蝴蝶、发呆——它不是你的输入回显器 |

## 4. 竞品监测清单（上线前定期看）

- SteamDB 上的同类在线/评论趋势：Bongo Cat、Rusty's Retirement、VPet、Desktop Mate、Tiny Pasture
- Steam 标签：Idler、Cozy、Desktop 相关的新品与「即将推出」热门
- 小红书/B 站关键词：桌宠、电子宠物、桌面宠物、番茄钟宠物

---

[^pcg-trend]: PC Gamer, *The most surprising cozy game trend this year was the desktop pet renaissance* — <https://www.pcgamer.com/games/the-most-surprising-cozy-game-trend-this-year-was-the-desktop-pet-renaissance>
[^idlerfest]: GamesRadar+, *Steam's Idler Fest…*（2025-02-07，持续至 2 月 10 日）— <https://www.gamesradar.com/games/simulation/from-farming-sims-to-cat-collecting-games-steams-idler-fest-promises-to-fill-your-desktop-with-stuff-that-totally-wont-hurt-your-productivity>
[^gp-wave]: Gamepressure, *From Rusty's Retirement to Tiny Pasture. The new wave of desktop buddies on Steam* — <https://www.gamepressure.com/newsroom/from-rustys-retirement-to-tiny-pasture-the-new-wave-of-desktop-bu/z679b4>
[^pcg-bongo]: PC Gamer（转述 Eurogamer 对 Irox Games CEO 的采访）— <https://www.pcgamer.com/gaming-industry/game-development/top-10-steam-game-bongo-cat-is-actually-losing-us-money-says-dev-which-is-fine-because-its-been-great-for-business-before-we-knocked-on-50-doors-now-they-are-coming-to-us>
[^gdco-rusty]: GameDiscoverCo, *How Rusty's Retirement idle-farmed…* — <https://newsletter.gamediscover.co/p/how-rustys-retirement-idle-farmed>
[^vpet]: 4Gamers, VPet 虚拟桌宠模拟器报道 — <https://www.4gamers.com.tw/news/detail/59246/steam-free-tool-vpet-simulator-get-overwhelmingly-positive>；Steam 页面 <https://store.steampowered.com/app/1920960/VPet_Simulator/>
[^desktopmate]: Notebookcheck, *This free software tops the Steam charts but it's not a game* — <https://www.notebookcheck.net/This-free-software-tops-the-Steam-charts-but-it-s-not-a-game.945113.0.html>
[^bongo-drops]: Bongo Cat 掉落率整理（引用 Steam 页面）— <https://www.mejoress.com/?p=289804>
[^bongo-emoji]: GameGrin, *Bongo Cat developer changes controversial update…*（2025-10-05）— <https://www.gamegrin.com/news/bongo-cat-developer-changes-controversial-update-after-player-feedback-promptly/>
[^bongo-license]: Game*Spark（2025-02-07）— <https://www.gamespark.jp/article/2025/02/07/149249.html>
