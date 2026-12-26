# C 部分 AI 使用记录

负责成员：谢怡萱（2553149）。以下按开发阶段记录使用 ChatGPT 和 Codex 的情况。早期记录中的临时界面和待办事项对应当时的版本，正式版见文末。

## 2026 年 11 月 30 日界面原型

| 文件 | 作用 |
| --- | --- |
| Classes/Scenes/BattlePrototypeScene.h | 原型场景声明 |
| Classes/Scenes/BattlePrototypeScene.cpp | 场景布局、输入、显示刷新和演示等待 |
| Classes/UI/BattleUI/PrototypeBattleSession.h | C 内部展示状态、操作和适配接口 |
| Classes/UI/BattleUI/PrototypeBattleSession.cpp | 临时显示控制器，未实现正式课程战斗规则 |
| Classes/HelloWorldScene.cpp | AI 增加原型入口；原有示例代码保留原版权声明 |
| Tests/Adventure/PrototypeBattleSessionTests.cpp | 临时控制器的独立检查 |
| Docs/C/render_wireframes.py | 页面草图生成工具 |

相关对话：当前 Codex 项目聊天，包含需求研读、环境配置、C 部分准备和临时战斗原型。完整对话尚未导出为仓库文件；期末提交前由使用者保存并核对归档位置。

## 负责人应能解释的内容

- 为什么用卡牌实例 ID 选牌，而不保存临时数组下标。
- 为什么先验证归属、能量和目标，之后才扣费和移除卡牌。
- 为什么界面只读取状态，把演示规则放进独立适配器。
- 等待时如何阻止重复提交，场景退出和重置怎样取消未执行请求。
- Cocos 节点的生命周期与普通 C++ unique_ptr 的管理区别。
- 本次临时控制器缺少哪些正式规则，接入 A/D 时哪些代码要替换。

检查记录：Win32 Debug 编译通过；独立 C++ 检查通过；实际游戏窗口已查看，原型入口、中文和布局已确认。完整手动操作清单见 prototype.md，后续联调结果继续记录。

同日扩展：BattlePrototypeScene.h/.cpp 增加拖拽卡牌、目标高亮、引导线、有效释放提交和无效释放回手；保留点击出牌。使用同一个临时适配器，不增加正式战斗规则。Win32 构建和已有控制器检查通过，实际窗口验证了攻击目标、自身目标、能量不足和错误目标的拖放结果，以及点击选牌。

## 2026 年 12 月 1 日公共接口迁移

- 新增 Classes/UI/BattleUI/DemoBattleController.h/.cpp：演示实现 IBattleController 和 IBattleContentProvider。
- 改写 PrototypeBattleSession.h/.cpp：复制公共状态并转发操作，演示规则移入独立控制器。
- 修改 BattlePrototypeScene.h/.cpp：使用公共字符串 ID、64 位卡牌实例 ID 和 TargetRef；读取能量上限、角色与内容信息。
- 扩展 Tests/Adventure/PrototypeBattleSessionTests.cpp：注入不同控制器检查映射、指令转发、状态生命期和缺失内容。
- 相关对话仍为当前 Codex 聊天，提交前需要保留完整记录；未将队友的公共接口代码计作本次 AI 生成内容。

负责人还应能解释 getState 返回引用为何不能跨操作保存，卡牌类型与实例 ID 的区别，以及本地 UI 修订号与联机快照版本的区别。

## 2026 年 12 月 1 日春日花园预览

- 修改 BattlePrototypeScene.cpp：浅色配色、可选外部精灵、帧动画、草地九宫格和装饰；保留原输入与规则入口。
- 修改 DemoBattleController.cpp：临时角色和敌人的展示名称。
- 新增 Tools/prepare-local-art.py：从作者免费入口获取素材，并只安装明确选用的文件及许可；本机缓存安装已验证。
- 外部美术由 Cup Nooble 和 Faultbox 制作，不计作 AI 生成；代码仅按原始图集取帧，没有修改原始像素。
- 原始图片及许可在 Resources/LocalPreview，当前被 .gitignore 排除，没有推送。

## 同日玩家状态接口更新

A 的 fb817a8 公共头文件更新来自队友，不计为 AI 生成。C 本次适配 DemoBattleController.h/.cpp、PrototypeBattleSession.h/.cpp 和对应测试：接收 PlayerState 列表、实现 getPlayerStates、将 PlayerConfig 内容关联从 BattleConfig 中分离，并验证跨战斗的当前生命传递。

新增验证包含 59 生命连续两场保留、42 生命显式初始化、手牌实例大 ID 后续生成不重复、错误输入不覆盖旧状态。正式 A 引擎的临时状态重置和永久牌组绑定方案仍需联调，未由演示控制器代替约定。

## 同日 V1.3 适配

- 合入队友 acd750e，公共头文件未额外修改，队友接口不计为本次 AI 生成。
- 修改 DemoBattleController.h/.cpp、PrototypeBattleSession.h/.cpp：删除旧 getPlayerStates 调用与独立 PlayerConfig 绑定，使用快照中的角色、完整卡组、遗物和敌人类型；敌人意图显示目标。
- 演示新战斗保留永久数据，重新初始化临时状态。演示中的弃牌数量改由卡牌实例列表计算；每回合整副发牌仍为占位规则。
- 扩展 PrototypeBattleSessionTests.cpp，验证跨战斗血量、不同于初始配置的卡组/遗物、临时状态重置、实际弃牌实例、快照名称刷新及多人意图目标。
- 更新 C 的接口、操作说明和资料链接。完整地图、RunState、奖励页面和正式战斗规则尚未实现。

负责人应能解释：初始牌组来自 CharacterDefinition，冒险中的当前卡组来自 PlayerState.deck；打出一张手牌不能删除永久卡组中的卡牌；新战斗初始化与恢复同一场战斗存档是不同的入口语义。

## 同日冒险流程原型

- 新增 Classes/Adventure/RunState.h/.cpp：纯 C++ 冒险状态、路线校验、战斗结果保存及一次性奖励处理。
- 新增 Classes/Adventure/DemoAdventure.h/.cpp：固定原创分支地图、临时遭遇与三选一卡池；最终节点复用普通敌人。
- 修改 BattlePrototypeScene.h/.cpp：地图、奖励和临时胜负页，共用一份 RunState；战斗结束自动衔接奖励，重开清理旧请求和进度。
- 修改 PrototypeBattleSession.h/.cpp：增加公共快照的值副本出口及敌人类型展示数据；按敌人类型匹配已有美术。
- 修改 HelloWorldScene.cpp：原型入口名称改为 C Prototype: Adventure。
- 新增 Tests/Adventure/AdventureRunTests.cpp：实际运行演示战斗，检查两条完整路线、奖励延续、跳过、旧奖励、失败和重开。
- 增加冒险流程说明并更新原有操作和接入文档。没有修改公共头文件、正式 A/B 规则或 D 的入口协议。

负责人应能解释 RunState 与单场 BattleState 的生命期差异、奖励 ID 为什么包含本局编号、阶段校验如何避免跳关与重复领奖，以及页面切换为什么共用一份进度。


## 正式章节与联机集成

### 我做出的设计选择

- **出牌操作**　参考老师的演示，我提出拖牌到目标身上，同时保留点击选牌方式。目标无效或能量不足时，卡牌应回手并提示原因。
- **地图与奖励**　我提出增加分支路线，试过商店和营火后，结合课程要求决定删去这两类节点。正式章节保留四层、11 个战斗节点，采用 B 提出的开局和前两战遗物选择方案。
- **单人和联机**　我和队友确定共用战斗界面。D 负责网络及房间框架，C 参与界面接入和联机奖励整合。我也与 A 核对了角色初始配置、当前生命值及开战时的状态传递。
- **视觉与试玩**　我选择温馨的动物像素风格，要求用装备区分战士和游侠。试玩时反馈了窗口过小、缺少起手牌、换轮能量未恢复等问题。

### AI 参与的实现与验证

在上述需求和队友提供的接口基础上，Codex 生成、改写了下列代码，执行编译和测试，并根据反馈调整实现。下表只说明 C 参与的改动，不代表同一文件中队友的全部工作。

| 文件或模块 | 具体内容 |
|---|---|
| `Classes/Adventure/ChapterAdventure.*`、`RunState.*`、`Classes/Common/ChapterRelics.h` | 构建章节路线、读取职业卡池、校验奖励编号与候选项，跨战斗保留生命、牌组和遗物 |
| `Classes/AppDelegate.cpp`、`Classes/Scenes/BattlePrototypeScene.*`、`Classes/UI/BattleUI/` | 窗口适配、选角、地图、手牌交互、快照显示、结算和遗物菜单 |
| `Classes/Core/BattleEngine.*` 中参与联调的部分 | 协助排查开局发牌、换轮手牌及能量刷新，配合 A 的战斗接口进行集成 |
| `Classes/Scenes/` 中的 RoomScene、BattleScene、BattleResultScene，`Classes/Adventure/MultiplayerRunCoordinator.*` | 复用战斗界面、同步初始遗物、按玩家分别保存奖励，双方完成后由房主选路 |
| `Classes/Network/` 中的 RoomManager、RoomState、RoomStateCodec、RoomProtocolHandler、AdventureActionCodec、AdventureStateCodec、AdventureSessionController、AdventureProtocolHandler | 在 D 的协议基础上补充遗物字段、消息编解码和候选校验 |
| `Tools/verify-character-art.py`、`Resources/Characters/`、`RelicMenu.h` | 用 Pillow 绘制并核验四个职业的 PNG，用像素矩阵绘制七件遗物。第三方场景与敌人图集另见[美术来源](release-assets.md) |
| `CMakeLists.txt`、`Tests/Adventure/`、`Tools/package-win32.py`、`README.md` | 调整构建目标，编写并运行测试，核查发行包资源和依赖，整理项目说明 |

### 可核查的开发记录

- [7d207fe](https://github.com/ZhiqingDeng692/TowerExpedition/commit/7d207fe) 涉及早期地图、手牌刷新、战士和游侠图像。
- [1ef2e5d](https://github.com/ZhiqingDeng692/TowerExpedition/commit/1ef2e5d) 统一战斗界面，确定四层战斗路线。
- [9d5e9a3](https://github.com/ZhiqingDeng692/TowerExpedition/commit/9d5e9a3) 接入法师、牧师、遗物及联机奖励。测试用例检查了错误楼层的遗物不会导致提前加牌，重复领取同一份奖励会被拒绝。

本记录用于定位代码及说明使用范围。课程要求的相关原始对话随期末材料另行提交。
