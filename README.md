# TowerExpedition · 尖塔远征

2026 年《程序设计范式》期末项目 · 选题三「联机卡组构筑冒险」

[项目仓库](https://github.com/ZhiqingDeng692/TowerExpedition) · [启动游戏](#play) · [局域网联机](#lan) · [源码构建](#build) · [战斗规则](#rules) · [演示与核查](#demo)

## 一、游戏简介

《尖塔远征》是一款基于 Cocos2d-x 4.0 和 C++17 的回合制卡组构筑游戏。玩家从战士、游侠、法师、牧师中选择一位，带着十张初始牌和一件遗物进入「山道要塞」。每次战后都可以调整牌组，但剩余生命会带到下一战。选择路线时，既要考虑下一场的敌人，也要为山顶的首领保留生命。

正式章节共有 **4 层、11 个节点**。单人可从三条路线出发，双人可通过局域网合作完成整章。另有使用演示卡组的「练习冒险」，适合先熟悉操作。

<a id="play"></a>

## 二、启动与操作

拿到 Windows 发行包后，先解压整个目录，再双击 `TowerExpedition.exe`。保留程序旁的 DLL 和资源目录及其相对位置。只有源码时，先按[第四节](#build)编译。

### 单机冒险

1. 在主菜单点击 **开始冒险 → 单人冒险**，选择角色和初始遗物。选「行军背包」可以多抽两张起始牌，选「铁盔」可以带盾开场。
2. 在地图上沿虚线点击金圈地点。一条可行路线是 **花径山贼 → 山道伏兵 → 林中巡卫 → 山寨首领**。第一战后也可以转向溪谷伏兵。
3. 查看敌人意图和自己的能量，按下表操作。普通战斗获胜后，从三张候选牌中选择一张或跳过。前两层还要选择遗物。新牌加入后续战斗的牌组，未必出现在下一场起手中。
4. 击败山寨首领后通关。战败后可重新冒险，重新选择角色和路线。

| 操作 | 方法 |
| --- | --- |
| 查看卡牌 | 点击手牌，查看费用、效果和目标提示 |
| 攻击敌人 | 把牌拖到目标松开，或先选牌再点击青色边框的敌人 |
| 防御或支援 | 自用牌拖向自己或点击「确认出牌」。联机时「援护」「治疗术」可指定自己或队友 |
| 取消选择、翻页 | 右键或 Esc 取消，方向键 ← / → 切换手牌页 |
| 结束行动 | 点击「结束回合」。联机时等待队友行动，双方完成后敌人行动 |

<a id="lan"></a>

## 三、双人局域网联机

两台电脑运行同一版本，接入可互访的局域网。房主在 PowerShell 中执行 `ipconfig`，记录当前 Wi-Fi 或以太网适配器的 IPv4 地址。示例地址为 `192.168.1.23`，实际连接时请替换为房主的地址。

| 步骤 | 房主 | 加入者 |
| --- | --- | --- |
| 进入「开始冒险 → 双人联机」 | 填写玩家 ID，例如 P1 | 填写不同的 ID，例如 P2。ID 留空可自动分配 |
| 建立连接 | 端口默认 `34567`，点击「创建房间」 | 填写房主 IPv4 和相同端口，点击「加入房间」 |
| 选择角色 | 选择角色，点击「准备」，再选择初始遗物 | 选择队友未占用的角色，点击「准备」并选择初始遗物 |
| 进入战斗 | 双方均已准备后点击「开始冒险」 | 等待房主开始，确认双方进入同一场战斗 |
| 推进章节 | 双方各自处理奖励后，由房主选择下一战 | 完成自己的选牌和遗物选择，等待房主选路 |

双人模式默认从「桥头山贼」出发。两人分别持有自己的手牌、能量和遗物，轮流出牌。战斗结束时点击右上角查看结算。若连接中断，请返回模式选择并重新建房。

同一台电脑开两个窗口调试时，加入者可填 `127.0.0.1`。两台电脑联机时，这个地址会指向加入者自己的电脑。连接失败时先检查房间是否已建立、双方端口是否一致，以及 Windows 防火墙是否允许游戏在专用网络通信。房主建房后，加入者可用以下命令确认 TCP 端口是否可达。

```powershell
Test-NetConnection -ComputerName 192.168.1.23 -Port 34567
```

<a id="build"></a>

## 四、开发环境与构建

| 项目 | 开发配置 |
| --- | --- |
| 系统 | Windows 11 x64，游戏构建目标为 Win32（x86） |
| 引擎 | Cocos2d-x 4.0，工程期望引擎目录位于项目根目录下的 `cocos2d/` |
| 编译工具 | Visual Studio 2022 或 2026，安装「使用 C++ 的桌面开发」及 Windows SDK |
| 构建工具 | CMake 4.2.8（工程声明最低 3.12），Git |
| 网络与序列化 | Windows Winsock 2、引擎随附的 RapidJSON 1.1.0 |

以下以 Visual Studio 2022 为例。仓库已包含引擎源码，直接在 PowerShell 中执行。项目随附的旧版 Windows 输入框使用 32 位窗口接口，建议显式指定 Win32，详见[联机模块构建记录](Docs/NetworkModule_Development.md)。

```powershell
git clone https://github.com/ZhiqingDeng692/TowerExpedition.git
Set-Location TowerExpedition
cmake -S . -B build-win32 -G "Visual Studio 17 2022" -A Win32 -DBUILD_TESTING=ON
cmake --build build-win32 --config Debug --target TowerExpedition --parallel 4
Push-Location .\build-win32\bin\TowerExpedition\Debug
.\TowerExpedition.exe
Pop-Location
```

使用 Visual Studio 2026 时可将生成器改为 `Visual Studio 18 2026`，并换用新的构建目录。若使用 IDE 调试，选择 Win32 平台并将 `TowerExpedition` 设为启动项目。

**发行版**可复用已配置的 Win32 构建目录。

```powershell
cmake --build build-win32 --config Release --target TowerExpedition --parallel 4
Push-Location .\build-win32\bin\TowerExpedition\Release
.\TowerExpedition.exe
Pop-Location
```

打包时保留 Release 目录中的可执行文件、DLL 和资源目录结构。将压缩包解压到工程目录之外，检查菜单、角色图片、文字及房间输入框能否正常显示。

<a id="rules"></a>

## 五、角色与敌人

四名角色的初始牌组各有 10 张牌，其中 4 张「打击」和 4 张「防御」为通用牌。初始配置如下。

| 角色 | 生命上限 | 能量上限 | 其余两张牌 | 玩法 |
| --- | ---: | ---: | --- | --- |
| 战士 | 80 | 3 | 盾击、坚守 | 盾击造成 5 点伤害并获得 5 点护盾，坚守提供 9 点护盾 |
| 游侠 | 70 | 3 | 毒箭、毒雾弹 | 毒箭先造成 4 点伤害，再叠加 2 层中毒。毒雾弹直接叠加 4 层 |
| 法师 | 65 | 3 | 火球术、聚能 | 奥术回响使费用至少为 2 的法师专属牌额外抽 1 张牌。聚能可补充 1 点能量 |
| 牧师 | 72 | 3 | 治疗术、惩击 | 祝福使治疗牌额外给予同一目标 2 点护盾，满生命也能获得护盾 |

| 敌人 | 基础生命 | 初始意图 |
| --- | ---: | --- |
| 山贼 | 34 | 攻击 7 点 |
| 毒箭手 | 28 | 施加 2 层中毒 |
| 山寨首领 | 110 | 攻击 9 点 |

第一轮使用内容定义中的初始意图，之后在换轮时通过 `findEnemyBehavior` 查找策略，调用 `selectIntent` 生成新预告。单体攻击执行时优先选当前生命最低的存活玩家。首领的强化条件在生成下一轮意图时判断，本轮打到半血不会立即改写已生成的行动类型。

- 山贼在第 2、5、8……轮获得 5 点护盾，其余轮攻击。
- 毒箭手依次施毒、攻击、获得 4 点护盾，每三轮循环。
- 山寨首领的生命不高于上限一半时进入强化阶段。第 2、5、8……轮的护盾由 8 提高到 12。强化后的第 3、6、9……轮会对每名存活玩家造成 14 点攻击伤害。

## 六、回合与效果结算

- **玩家阶段**。按顺序激活存活玩家。只有轮到某位玩家时才结算其自身中毒。若因此阵亡，跳过该玩家并重新检查胜负。
- **出牌**。控制器检查行动权、手牌实例、能量和目标。合法操作扣除费用，将使用的卡牌从手牌移入弃牌堆，再按列表顺序执行效果，随后处理出牌遗物。无效操作返回错误，手牌和能量应保持原值。
- **结束回合**。先处理当前玩家的回合结束遗物，再切换到下一名存活玩家。所有玩家行动完毕后进入敌人阶段。
- **敌人阶段**。各敌人在行动前结算自身中毒，存活时执行意图。新一轮恢复存活玩家的能量并更新敌人意图。敌人全部被击败时获胜，玩家全部阵亡时失败。

| 效果 | 结算方式 |
| --- | --- |
| 直接伤害 | 护盾先抵消等量伤害，超出护盾的部分扣生命，生命最低为 0 |
| 护盾 | 多次获得时累加。战斗中跨轮保留，直到受到直接伤害被消耗。战后领取奖励时清零，中毒也随之清除 |
| 中毒 | 层数累加。自身行动开始时绕过护盾，按当前层数直接扣生命，再减少 1 层 |
| 抽牌 | 开局洗牌后抽 5 张。换轮时将剩余手牌放入弃牌堆，重新抽 5 张。抽牌堆耗尽时将弃牌洗回，两堆都空则停止。卡牌或遗物触发的额外抽牌只取当前抽牌堆中的牌，耗尽即停 |

例如，敌人有 12 点生命和 5 点护盾。游侠打出「毒箭」后，敌人剩余 1 点护盾、12 点生命，并获得 2 层中毒。若期间没有其他效果，敌人行动前生命降至 10，护盾仍为 1，中毒剩余 1 层。

## 七、遗物触发与联动

| 遗物 | 触发时机 | 效果 |
| --- | --- | --- |
| 行军背包 | 战斗开始 | 持有者抽 2 张牌 |
| 铁盔 | 战斗开始 | 获得 8 点护盾 |
| 旅行药箱 | 战斗开始 | 恢复 5 点生命，不超过上限 |
| 飞刀 | 持有者成功出牌后 | 对生命最低的存活敌人造成 1 点直接伤害 |
| 小圆盾 | 持有者结束回合时 | 获得 3 点护盾 |
| 守护徽章 | 持有者成功出牌后 | 持有者获得 1 点护盾 |
| 毒针机关 | 持有者结束回合时 | 给当前生命值最低的存活敌人施加 1 层中毒 |

战斗开始时，`BattleEventManager` 按玩家列表顺序检查存活玩家。出牌后和回合结束时只检查事件发起者。对同一玩家，先按遗物获得顺序检查触发条件，再依次执行每件遗物的效果。后续效果读取前面效果结算后的状态。毒针机关遇到生命值相同的目标时选择列表中靠前者，无存活目标时跳过。

**联动示例**。游侠在第一层战后选择守护徽章，第二层战后选择毒针机关。进入第三层后，向唯一存活的敌人打出毒雾弹。若敌人原本没有中毒，出牌后应显示 4 层中毒，游侠获得 1 点护盾。游侠结束回合时，毒针机关将中毒加到 5 层。敌人行动前失去 5 点生命，若仍存活则剩余 4 层中毒。

### 一次完整结算的数值核对

下面是直接调用 [BattleEngine](Classes/Core/BattleEngine.cpp) 得到的结果。为排除洗牌随机性，测试给游侠只放一张「毒雾弹」，同时装备铁盔、守护徽章和毒针机关，对手为山贼。正式冒险仍以 10 张牌开局。

| 操作后 | 游侠生命 | 护盾 | 能量 | 手牌 / 弃牌 | 山贼生命 | 中毒 | 山贼护盾 |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 第一轮开始，铁盔生效 | 70 | 8 | 3 | 1 / 0 | 34 | 0 | 0 |
| 以不存在的敌人为目标，出牌被拒绝 | 70 | 8 | 3 | 1 / 0 | 34 | 0 | 0 |
| 对山贼打出毒雾弹，守护徽章触发 | 70 | 9 | 2 | 0 / 1 | 34 | 4 | 0 |
| 第一轮结束，进入第二轮 | 70 | 2 | 3 | 1 / 0 | 29 | 4 | 0 |
| 第二轮不出牌，直接结束并进入第三轮 | 70 | 2 | 3 | 1 / 0 | 24 | 4 | 5 |

第一轮结束时，毒针机关先把中毒从 4 层加到 5 层。山贼行动前失去 5 点生命，中毒降回 4 层，随后攻击消耗游侠 7 点护盾。第二轮山贼改为防御，游侠剩下的 2 点护盾得以保留。两轮开始时看到的中毒层数相同，但山贼每次都损失了 5 点生命。

## 八、模块与团队分工

| 成员 | 负责模块 | 主要工作 |
|---|---|---|
| 邓芷晴2551481 | 战斗规则（Core） | 战斗流程、回合管理、能量管理、伤害计算及效果结算 |
| 张晋宁2552837 | 战斗内容（Content） | 角色、卡牌、遗物、敌人及相关游戏内容 |
| 谢怡萱2553149 | 冒险与战斗界面（Adventure、Scenes、UI） | 地图系统、冒险流程、战斗场景及界面交互 |
| 张慧娴2554162 | 联机与入口界面（Network、Scenes、UI） | TCP 通信、房间管理、消息协议、主菜单及结算界面 |

团队代码集中在 `Classes/`，其中 `Common/` 存放跨模块共用的类型和接口。游戏资源位于 `Resources/`，引擎单独放在 `cocos2d/`。根目录的 `CMakeLists.txt` 负责构建。

### 从操作定位源码

| 想了解的行为 | 代码入口 | 重点查看 |
| --- | --- | --- |
| 为什么这张牌打不出去 | [BattleEngine.cpp](Classes/Core/BattleEngine.cpp) | `playCard` 中的回合、实例归属、费用及目标校验 |
| 护盾如何抵消伤害 | [EffectResolver.cpp](Classes/Core/EffectResolver.cpp) | `applyToPlayer` 和 `applyToEnemy` 对直接伤害的处理 |
| 同一时机的遗物如何排序 | [BattleEventManager.cpp](Classes/Core/BattleEventManager.cpp) | `processEvent` 如何选择持有者并遍历遗物 |
| 为什么首领改变行动 | [BanditLeaderBehavior.cpp](Classes/Content/BanditLeaderBehavior.cpp) | `selectIntent` 对轮数和生命比例的判断 |
| 角色专属牌如何定义 | [GameContentProvider.cpp](Classes/Content/GameContentProvider.cpp)、[ExtraContent.cpp](Classes/Content/ExtraContent.cpp) | 卡牌费用、目标和效果列表，法师与牧师的附加效果 |
| 奖励如何带到下一战 | [RunState.cpp](Classes/Adventure/RunState.cpp) | `finishBattle` 接收快照，`consumeReward` 更新卡组和遗物 |
| 双人模式如何避免重复操作 | [BattleScene.cpp](Classes/Scenes/BattleScene.cpp)、[BattleSnapshotStore.cpp](Classes/Network/BattleSnapshotStore.cpp) | 等待响应时的操作限制和快照版本检查 |

## 九、公共接口与对象职责

[公共类型与接口](Classes/Common/)定义各模块间交换的数据。以下九个头文件负责战斗，另有 `ChapterRelics.h` 统一定义初始遗物和各层奖励候选。

| 文件名 | 主要职责 |
|---|---|
| [BattleTypes.h](Classes/Common/BattleTypes.h) | 定义玩家、角色、卡牌、敌人等基础 ID 类型，以及战斗阶段、战斗结果和目标类型等枚举。 |
| [BattleConfig.h](Classes/Common/BattleConfig.h) | 定义战斗初始化配置，包括玩家配置、敌人配置、初始牌组及遗物信息。 |
| [BattleState.h](Classes/Common/BattleState.h) | 定义玩家状态、敌人状态和整体战斗状态，为其他模块提供战斗状态查询。 |
| [ActionResult.h](Classes/Common/ActionResult.h) | 统一战斗操作的返回结果，包括操作是否成功、错误类型及反馈信息。 |
| [IBattleController.h](Classes/Common/IBattleController.h) | 定义战斗操作的抽象接口，包括开始战斗、使用卡牌、结束回合和获取战斗状态等功能。 |
| [BattleEvents.h](Classes/Common/BattleEvents.h) | 定义战斗事件类型及事件数据，用于处理卡牌、回合、伤害和遗物等事件。 |
| [IBattleContentProvider.h](Classes/Common/IBattleContentProvider.h) | 定义游戏内容提供接口，用于获取角色、卡牌、遗物和敌人的相关定义。 |
| [EnemyIntent.h](Classes/Common/EnemyIntent.h) | 定义敌人的行动类型和行动意图，描述敌人当前准备执行的行动。 |
| [IEnemyBehavior.h](Classes/Common/IEnemyBehavior.h) | 定义敌人行为的抽象接口，支持不同敌人根据当前战斗情况选择行动意图。 |

`BattleEngine` 负责维护战斗状态。场景通过控制器发起操作，通过 `getState()` 返回的常量引用读取结果。冒险层负责跨战斗的牌组和路线进度，战斗层分别保存本场的手牌、抽牌堆和弃牌堆。奖励牌应加入冒险牌组，下一场初始化时再生成对应的卡牌实例。

## 十、一次出牌如何完成

```mermaid
sequenceDiagram
    participant UI as 战斗界面
    participant Core as BattleEngine
    participant Data as GameContentProvider
    participant FX as EffectResolver
    participant Event as BattleEventManager
    UI->>Core: playCard(玩家 ID, 卡牌实例 ID, 目标)
    Core->>Data: 查询卡牌定义和费用
    alt 校验失败
        Core-->>UI: 返回失败原因
    else 校验通过
        Core->>FX: 依次结算卡牌效果
        Core->>Event: 处理出牌事件
        Event->>FX: 结算匹配的遗物效果
        Core-->>UI: 返回操作结果
        UI->>Core: getState() 刷新战场
    end
```

同名的两张「打击」共用一份卡牌定义，各自拥有独立的 `CardInstanceId`。玩家点击其中一张时，引擎用实例 ID 在该玩家的手牌中定位，避免误用另一张同名卡。

联机时，`BattleSessionController` 区分房主和客户端。房主通过 `BattleProtocolHandler` 处理操作请求，客户端接收操作拒绝消息或战斗快照。`BattleSnapshotStore` 按版本检查快照，过期快照不会覆盖较新的战场状态。

### 跨场景的状态传递

单机入口 `BattlePrototypeScene` 负责正式章节和练习模式的切换。[ChapterAdventure](Classes/Adventure/ChapterAdventure.cpp) 定义路线、敌人和角色奖励池，[RunState](Classes/Adventure/RunState.cpp) 保存当前节点、角色和待领取的奖励。奖励带有唯一标识，领取或跳过之后，同一份奖励不能再次提交。

双人模式下，[MultiplayerRunCoordinator](Classes/Adventure/MultiplayerRunCoordinator.cpp) 为两名玩家各维护一份冒险进度。战斗结束后按玩家 ID 分配结算结果，双方分别处理奖励。[AdventureProtocolHandler](Classes/Network/AdventureProtocolHandler.cpp) 校验房主身份和可达节点，随后两名玩家进入同一场战斗。

## 十一、C++ 设计选择

| 特性 | 使用位置与作用 |
| --- | --- |
| STL 容器 | `std::vector` 保存有顺序的手牌、遗物和效果。初始化时用 `std::set` 检查重复的玩家和敌人 ID，避免后续目标查找产生歧义 |
| 抽象类与多态 | `IEnemyBehavior::selectIntent` 将敌人的决策与回合推进分开。新增敌人时可以独立实现策略，所有敌人仍共用伤害、中毒和胜负判断 |
| 常量引用与封装 | `const BattleState& getState() const` 允许界面读取战场，避免每次查询都复制全部牌堆，也限制了调用者直接改写战斗数据 |
| 构造函数重载与异常 | 房主构造会话时传入协议处理器，客户端传入玩家 ID。若客户端 ID 为空，构造函数抛出 `std::invalid_argument`，避免以无效身份建立会话 |

**扩展示例**。增加一张「造成伤害后施毒」的卡牌时，在内容模块登记费用、目标和有序效果列表，并将卡牌加入对应牌组或奖励池。现有结算器已经支持伤害和中毒。若增加全新的状态，还需要定义状态数据、触发与衰减时机，并同步调整界面展示和联机编解码。

<a id="demo"></a>

## 十二、演示与核查

### 自动化测试

[CMakeLists.txt](CMakeLists.txt) 注册了 8 个测试，覆盖网络协议、房间管理、房间协议与会话、战斗协议与会话、单人章节和联机章节。第四节只构建游戏目标，运行测试前还需编译测试程序。部分用例使用 `assert`，请选 Debug 配置。

```powershell
cmake --build build-win32 --config Debug --parallel 4
ctest --test-dir build-win32 -C Debug --output-on-failure
```

[单人章节测试](Tests/Adventure/ChapterIntegrationTests.cpp) 检查起手牌、实例 ID、换轮、选路和奖励继承。[联机章节测试](Tests/Adventure/NetworkRunIntegrationTests.cpp) 检查独立奖励、角色牌池和牧师支援。[协议测试](Tests/Network/) 检查网络消息与会话状态。图形交互和两台设备的连接仍需在实际运行环境中验证。

### 当前版本的核查范围

针对 [主分支提交 56fa492](https://github.com/ZhiqingDeng692/TowerExpedition/commit/56fa492f97fc905346c6a7df2c98a666f112dc7b)，在 Linux 上按 CMake 列出的源文件用 GCC 单独编译并运行了上述 8 个测试程序，全部通过。单人章节和房间管理两项直接使用原始源码。其余 6 项依赖随引擎提供的 RapidJSON，测试时在临时头文件副本中将试图修改只读成员的 `GenericStringRef::operator=` 标记为 `= delete`。此调整仅用于本次 GCC 验证，仓库中的引擎文件保持原样。

这些结果覆盖规则和协议，不包含 Windows 图形程序构建、交互及双机实测。单人章节用例通过构造胜利快照检查跨场景状态传递，实际通关过程可按下表演示。

### 手动演示

下表列出手动核查方法和预期结果，供答辩时复现。加分展示可优先选择遗物联动、旧快照处理和 Git 协作记录。

| 场景 | 操作 | 观察结果 |
| --- | --- | --- |
| 无效出牌 | 能量耗尽后尝试使用 1 费牌，联机时在队友回合尝试出牌 | 操作被拒绝，有错误反馈，能量和手牌数量保持不变 |
| 牌堆边界 | 换轮发牌时分别构造仅弃牌堆有牌和两堆均空的局面 | 前者应回收弃牌并洗牌，后者应停止抽牌 |
| 首领强化 | 在第二轮结束前将首领生命压至 55 或更低，保证其存活 | 第三轮预告全体攻击，双人各承受 14 点攻击，再分别抵扣护盾 |
| 整章联机 | 双方分别选择奖励，房主选择后续路线，持续至首领战 | 路线相同，各自的牌组和遗物独立保留 |
| 多遗物联动 | 按第七节示例打出毒雾弹并结束回合 | 出牌后检查护盾和中毒层数，换轮后检查敌人生命及剩余中毒层数 |
| 回合开始阵亡 | 让生命不高于中毒层数的单位开始行动 | 该单位无法再行动，仍有其他存活单位时继续推进 |
| 冒险牌组 | 第一战后选牌，第二战后跳过选牌，分别查看地图侧栏 | 卡组由 10 张增至 11 张，跳过后仍为 11 张。可在下一战抽到新牌 |
| 双机同步 | 按第三节建立房间，双方各出一张牌，继续至结算 | 比较两端行动者、敌人生命、中毒层数和胜负 |
| 快照版本 | 调试时先应用较新快照，再提交较旧版本 | 收到 `StaleSnapshotIgnored`，显示状态不回退 |

**日志范围**　[单机界面](Classes/UI/BattleUI/PrototypeBattleSession.cpp)保留最近四条操作结果。双人界面的对应区域用于显示队友状态。当前日志没有逐项列出每个遗物、护盾和中毒效果，核对结算顺序时还需结合战斗前后的状态数值。

### Git 协作记录

团队使用 `feature/battle`、`feature/content` 等分支开发，使用 `develop` 和 `integration/adventure-network` 进行集成，通过 [PR #7](https://github.com/ZhiqingDeng692/TowerExpedition/pull/7) 将冒险和联机整合版本合入 `main`。在包含 Git 历史的仓库中可用以下命令核查分工与合并过程。

```powershell
git shortlog -sn --all --no-merges
git log --oneline --graph --decorate --all -30
git log --oneline -- Classes/Core
```

## 十三、参考来源、许可与 AI 使用

| 来源 | 用途 | 许可或使用范围 |
| --- | --- | --- |
| [Cocos2d-x 4.0](https://github.com/cocos2d/cocos2d-x) | 场景、图形界面、输入及资源管理 | 引擎主体采用 MIT 许可，随附组件按各自许可分发 |
| 课程选题三及其列出的《杀戮尖塔》、Slay the Web | 题目背景及卡组构筑、敌人意图等玩法参考 | 仅说明玩法参考，不代表取得相关代码或素材的授权 |

### 依赖与素材

- 引擎代码与团队的 `Classes/` 分目录存放。参见 [Cocos2d-x 许可](cocos2d/licenses/LICENSE_cocos2d-x.txt)和[随附组件许可](cocos2d/licenses/)。网络消息使用[引擎内置 RapidJSON](cocos2d/external/json/) 进行 JSON 编解码，核心代码采用 MIT 许可。
- 练习场景的可选本地预览使用 Cup Nooble 的 [Sprout Lands Basic](https://cupnooble.itch.io/sprout-lands-asset-pack) 绘制角色和场地，按作者许可限非商业使用并署名。敌人动画使用 Faultbox 的 [Pocket Witch Slimes](https://faultbox.itch.io/slimes)，按 [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/) 署名。预览图集单独准备，详见[原始文件、使用方式与授权记录](Docs/C/art-preview.md)。
- 正式角色图片位于 [Resources/Characters](Resources/Characters/)，工程还包含 [Arial 与 Marker Felt 字体](Resources/fonts/)。仓库中未见这四张立绘和两份字体的独立来源及再分发许可记录，发布时需由素材提供者补充确认。

### AI 辅助开发

[冒险与界面模块 AI 使用记录](Docs/C/ai-usage.md) 列出了涉及的版本、文件与用途，包括 `BattlePrototypeScene` 的界面布局和输入、`PrototypeBattleSession` 的显示适配、`HelloWorldScene.cpp` 的原型入口、原型测试和草图工具。该记录描述的是相应开发阶段，不能据此推断其他模块的生成范围。本 README 的整理也使用了 ChatGPT。按课程要求，采用 AI 生成代码的成员需随期末材料一并提交相关对话记录。
