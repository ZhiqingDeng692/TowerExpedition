# 联机与入口模块最终实现说明

## 1. 文档说明

本文档说明合并版本 `TowerExpedition-integration-adventure-network` 中联机与入口模块（D 模块）的最终实现。内容以当前源码、场景接入和测试目标为准，不再记录分阶段提交过程。

- 负责范围：入口界面、双人房间、TCP 通信、房主权威战斗同步、联网战后奖励与下一战推进
- 实现状态：课程项目规划范围内的核心功能已全部实现并完成合并
- 技术环境：C++17、Cocos2d-x 4.0、CMake、Visual Studio 2022、WinSock2、RapidJSON
- 支持平台：当前网络传输实现支持 Windows
- 默认联机端口：`34567`
- 最后更新：2026-12-23

## 2. 最终完成情况

### 2.1 入口与模式选择

1. 应用启动后进入正式主菜单，不再进入 Cocos2d-x 默认示例场景。
2. 主菜单提供“开始冒险”和“退出游戏”。
3. 模式选择页提供“单人冒险”和“双人联机”入口。
4. 双人联机入口进入房间设置页，可输入玩家 ID、房主 IPv4 地址和端口。
5. 房间、战斗和战后结算均提供明确的状态提示、错误提示和返回路径。

### 2.2 TCP 传输层

1. 使用 WinSock2 实现 IPv4 TCP 通信。
2. 使用 RAII 管理 socket 句柄和 WinSock 生命周期，避免句柄泄漏和重复释放。
3. 房主绑定 `0.0.0.0`，允许同一局域网内的其他设备连接。
4. 支持连接超时、完整发送、可中断接收、正常关闭和异常断开检测。
5. 使用“4 字节大端序长度 + JSON 负载”的帧格式处理 TCP 半包和粘包。
6. 默认单包上限为 1 MiB，拒绝空包和超长包。
7. socket 工作线程只处理传输；所有业务逻辑和 Cocos2d-x UI 更新都在主线程执行。

### 2.3 房间系统

1. 支持创建房间、加入房间、选择角色、准备、取消准备、开始游戏和离开房间。
2. 房间固定为一名房主和一名客人，最多两名玩家。
3. 房主维护唯一权威状态，客户端不能直接修改房间数据。
4. 两名玩家不能选择相同角色，未选角色不能准备。
5. 只有房主能开始游戏，且必须满足“两人均选角并准备”的条件。
6. 远程连接成功加入后绑定稳定玩家 ID，拒绝冒充房主或在连接中更换身份。
7. 房间状态使用单调递增版本号；客户端只接受更新版本，避免旧消息覆盖新状态。
8. 客人退出或异常断开后释放槽位；房主退出后房间关闭。

### 2.4 联机战斗同步

1. 房间进入 `InGame` 后保留现有 TCP 连接，并把连接所有权移交给战斗场景。
2. 房主创建并持有正式 `GameContentProvider` 和 `BattleEngine`，作为唯一权威战斗端。
3. 客户端发送出牌或结束回合请求，不能直接修改本地战斗状态。
4. 房主通过 `IBattleController` 校验并执行操作，成功后生成新版本完整快照。
5. 非法身份、错误回合、非法目标、无效卡牌等操作会被拒绝，并携带请求 ID 和稳定错误信息。
6. 支持无目标卡牌，以及以自己、队友或敌人为目标的卡牌。
7. 客户端只应用更高版本快照；损坏或过期快照不会推进本地版本。
8. 快照包含玩家生命、护盾、能量、状态、牌堆统计、敌人、敌人意图、回合和胜负结果。
9. 按查看者过滤私人信息：每名玩家只能看到自己的完整手牌、牌组和抽牌堆；队友的私人集合不会下发。
10. 正常离开会发送 `Disconnect`，异常断线会产生独立事件，二者都会锁定战斗操作。

### 2.5 战后奖励与连续冒险

1. 战斗结束后不关闭 TCP，而是把同一连接继续移交给联网结算场景。
2. 房主使用 `MultiplayerRunCoordinator` 组合两名玩家各自的 `RunState`。
3. 战斗结果会写回双方持续状态，保留玩家 ID、剩余生命、牌组和遗物。
4. 双方分别获得私人奖励选项，可以选择卡牌或跳过。
5. 奖励请求校验玩家归属、奖励 offer ID 和重复领取，拒绝冒领或重复结算。
6. 每名玩家只收到属于自己的奖励内容，不能看到队友的私人卡牌选项。
7. 必须等待双方完成奖励结算后才能推进章节。
8. 只有房主可以选择下一节点；客户端发起的节点推进请求会被拒绝。
9. 选择有效战斗节点后生成下一场 `BattleConfig`，双方自动切换到下一场联网战斗。
10. 下一战根据持久牌组重新创建卡牌实例，同时保留上一战结束后的玩家状态。
11. 战斗和结算协议都有跨场景同步重试，避免两台设备切换场景速度不同造成初始快照丢失。

## 3. 总体架构

模块采用“传输层—会话层—权威业务层—场景层”四层结构：

```text
Cocos2d-x 场景（主线程）
    MainMenuScene / ModeSelectScene / RoomScene
    BattleScene / BattleResultScene
                         │ update() / submit...()
                         ▼
会话控制器（主线程）
    RoomSessionController
    BattleSessionController
    AdventureSessionController
                         │ NetworkMessage
                         ▼
权威协议与状态（主线程）
    RoomProtocolHandler       → RoomManager
    BattleProtocolHandler     → IBattleController / BattleEngine
    AdventureProtocolHandler  → MultiplayerRunCoordinator
                         │ JSON 负载
                         ▼
传输层（工作线程）
    NetworkManager → PacketCodec → TcpSocket / WinSock2
                         │
                         ▼
                    对端游戏实例
```

### 3.1 线程边界

`NetworkManager` 的工作线程只负责 socket、字节流拆包和事件发布。网络线程通过 `NetworkEventQueue` 把普通数据传给主线程，不直接访问 `Scene`、`Node`、Label 或 Button。

房间、战斗、冒险协议处理器和所有状态变更都由场景在每帧调用会话控制器 `update()` 时执行，因此不会跨线程修改 Cocos2d-x 对象或权威业务状态。

### 3.2 房主权威原则

- 房间规则只由房主的 `RoomManager` 执行。
- 战斗操作只由房主的 `BattleEngine` 执行。
- 战后奖励和节点推进只由房主的 `MultiplayerRunCoordinator` 执行。
- 客户端只发送操作意图并显示房主返回的版本化快照。

这种设计避免双方各自计算造成状态分叉，也使身份、回合、奖励归属和章节推进能够统一校验。

## 4. 网络线路协议

### 4.1 TCP 帧格式

TCP 是连续字节流，不保留业务消息边界。每条消息编码为：

```text
+----------------------+-------------------------+
| 4 字节无符号大端长度 | 指定长度的 UTF-8 JSON  |
+----------------------+-------------------------+
```

`PacketCodec` 会缓存未完成的数据，并一次提取所有完整负载，因此支持：

- 一个消息被拆成多次 `recv()` 的半包；
- 多个消息在一次 `recv()` 中到达的粘包；
- 完整消息后继续跟随下一个消息的部分内容。

### 4.2 公共消息信封

所有业务消息都使用固定五字段 JSON 信封：

| 字段 | 含义 |
| --- | --- |
| `type` | 消息类型 |
| `requestId` | 请求与响应关联编号，`0` 表示不对应具体请求 |
| `playerId` | 稳定玩家 ID |
| `stateVersion` | 房主权威状态版本，`0` 表示当前消息不使用版本 |
| `payload` | 由具体协议解释的 JSON 或字符串负载 |

`NetworkMessage::deserialize()` 严格检查 JSON 根类型、字段数量、字段名称、字段类型、消息类型和类型特定约束。缺字段、多余字段、未知类型、错误整数类型和非法负载都会被拒绝。

当前消息类型包括：

- 连接与房间：`Connect`、`CreateRoom`、`JoinRoom`、`SelectCharacter`、`Ready`、`CancelReady`、`StartGame`、`RoomState`；
- 战斗：`PlayerAction`、`StateSnapshot`；
- 冒险：`RewardChoice`、`AdventureSnapshot`、`SelectAdventureNode`；
- 通用响应与生命周期：`ActionRejected`、`Disconnect`、`Error`。

## 5. 传输层实现

### 5.1 `TcpSocket`

[`TcpSocket.h`](../Classes/Network/TcpSocket.h) 和 [`TcpSocket.cpp`](../Classes/Network/TcpSocket.cpp) 封装单个只可移动、不可复制的 TCP socket。

主要能力：

- `create()`：创建 IPv4 TCP socket；
- `bindAndListen()`：设置 `SO_REUSEADDR`，绑定 `INADDR_ANY` 并监听；
- `connect()`：以非阻塞连接配合 `select()` 和 `SO_ERROR` 实现超时；
- `accept()`：接受一个远程客户端并返回新的 socket 对象；
- `sendAll()`：循环发送直到全部字节完成；
- `receive()`：区分收到数据、对端关闭和错误；
- `waitUntilReadable()`：使用短周期等待支持可控停止；
- `shutdown()` / `close()`：中断阻塞操作并释放句柄。

### 5.2 `PacketCodec`

[`PacketCodec.h`](../Classes/Network/PacketCodec.h) 和 [`PacketCodec.cpp`](../Classes/Network/PacketCodec.cpp) 实现长度前缀编码、接收缓存、半包/粘包恢复和异常长度拒绝。

### 5.3 `NetworkManager`

[`NetworkManager.h`](../Classes/Network/NetworkManager.h) 和 [`NetworkManager.cpp`](../Classes/Network/NetworkManager.cpp) 是上层唯一需要使用的传输入口。

- `startHost()` 启动房主监听线程；
- `connectToHost()` 启动客户端连接线程；
- `sendPayload()` 编码并完整发送一个字符串负载；
- `pollEvent()` 向主线程返回网络事件；
- `stop()` 停止线程并关闭连接；
- 析构函数自动停止网络，避免遗留工作线程。

连接状态为 `Disconnected`、`Connecting`、`Connected` 和 `Closing`。事件类型为 `Listening`、`Connected`、`Disconnected`、`PacketReceived` 和 `Error`。

## 6. 房间阶段

### 6.1 权威状态与规则

[`RoomState.h`](../Classes/Network/RoomState.h) 保存房间阶段、版本号和玩家槽位；[`RoomManager.h`](../Classes/Network/RoomManager.h) 集中实现全部状态变更规则。

房间阶段：

- `Waiting`：等待加入、选角和准备；
- `InGame`：房主已经开始冒险；
- `Closed`：房主退出，房间关闭。

真正改变状态的操作才会增加版本号；失败请求和重复的无变化请求不会制造虚假版本。

### 6.2 身份与协议

[`RoomProtocolHandler`](../Classes/Network/RoomProtocolHandler.h) 区分 `LocalHost` 和 `RemoteClient`：

- 本机房主消息必须使用房主 ID；
- 远程客户端必须先成功发送 `JoinRoom`；
- 加入后连接与远程玩家 ID 绑定；
- 客户端不能使用房主 ID 或在会话中切换 ID；
- 所有房间业务错误映射为稳定 `RoomError` 代码。

[`RoomStateCodec`](../Classes/Network/RoomStateCodec.h) 严格校验快照，包括阶段、玩家数量、唯一房主、重复 ID、角色和准备状态组合。

[`RoomSessionController`](../Classes/Network/RoomSessionController.h) 负责网络事件、命令提交、房主响应广播、客户端版本过滤和供 UI 使用的会话事件。

## 7. 战斗阶段

### 7.1 战斗操作

[`BattleActionCodec`](../Classes/Network/BattleActionCodec.h) 支持两类操作：

- `PlayCard`：包含卡牌实例 ID 和目标 `TargetRef`；
- `EndTurn`：请求当前行动玩家结束回合。

编码器严格校验操作类型、卡牌实例和目标字段，避免格式错误的数据进入战斗核心。

### 7.2 权威处理与状态同步

[`BattleProtocolHandler`](../Classes/Network/BattleProtocolHandler.h) 持有 `IBattleController` 引用，并完成：

1. 校验请求者是否为当前房间中的合法玩家；
2. 解码 `PlayerAction`；
3. 调用正式战斗核心执行操作；
4. 成功时增加版本并生成接收者专属 `StateSnapshot`；
5. 失败时返回带请求 ID 的 `ActionRejected`。

[`BattleStateCodec`](../Classes/Network/BattleStateCodec.h) 序列化完整公共战斗状态，并根据查看者过滤手牌、牌组和抽牌堆等私人数据。

[`BattleSnapshotStore`](../Classes/Network/BattleSnapshotStore.h) 返回 `Applied`、`Stale` 或 `Invalid`，确保旧快照和损坏快照不会覆盖当前状态。

[`BattleSessionController`](../Classes/Network/BattleSessionController.h) 连接真实 TCP、权威协议和客户端缓存，并发布连接、快照更新、操作拒绝、旧快照、正常离开、断线和错误事件。

## 8. 冒险与战后结算阶段

### 8.1 双人持续状态

[`MultiplayerRunCoordinator`](../Classes/Adventure/MultiplayerRunCoordinator.h) 在房主端为每名网络玩家持有独立 `RunState`，同时共享战斗结果和章节节点。

它负责：

- 把最终 `BattleState` 写回双方冒险状态；
- 生成并查询每名玩家的私人奖励；
- 处理选牌或跳过，并防止重复领取；
- 判断双方是否都已完成奖励；
- 提供可进入节点和节点标题；
- 限制当前联网流程进入战斗节点；
- 生成下一场战斗配置及持续玩家状态。

### 8.2 冒险协议

[`AdventureActionCodec`](../Classes/Network/AdventureActionCodec.h) 编解码奖励选择和节点选择。

[`AdventureStateCodec`](../Classes/Network/AdventureStateCodec.h) 的查看者快照包含：

- 当前查看者玩家 ID；
- 私人奖励 offer ID 和候选卡牌；
- 自己是否已完成奖励；
- 双方是否都已完成奖励；
- 当前可选节点；
- 已选择节点；
- 下一战是否已准备完成。

[`AdventureProtocolHandler`](../Classes/Network/AdventureProtocolHandler.h) 校验奖励归属、请求身份、双方结算状态和房主权限，并维护冒险快照版本。

[`AdventureSessionController`](../Classes/Network/AdventureSessionController.h) 负责奖励请求、节点请求、离开通知、快照应用和切场景同步重试。

## 9. 场景接入与完整运行流程

### 9.1 相关场景

| 场景 | 职责 |
| --- | --- |
| [`MainMenuScene`](../Classes/Scenes/MainMenuScene.cpp) | 主菜单与退出入口 |
| [`ModeSelectScene`](../Classes/Scenes/ModeSelectScene.cpp) | 单人/双人模式选择 |
| [`RoomScene`](../Classes/Scenes/RoomScene.cpp) | 创建/加入房间、选角、准备、开始与错误展示 |
| [`BattleScene`](../Classes/Scenes/BattleScene.cpp) | 联机战斗 UI、操作提交、状态渲染和连接移交 |
| [`BattleResultScene`](../Classes/Scenes/BattleResultScene.cpp) | 联网结算、私人奖励、节点选择和进入下一战 |

### 9.2 完整双人流程

```text
主菜单
  → 模式选择
  → 双人联机
  → 房主创建 / 客人加入
  → 双方选择不同角色并准备
  → 房主开始冒险
  → 房主权威战斗同步
  → 联网战后结算
  → 双方分别选牌或跳过
  → 房主选择下一战斗节点
  → 双方进入下一场战斗
```

房间、战斗和结算之间不会重新建立连接，而是通过 `std::unique_ptr<NetworkManager>` 移交同一个 TCP 会话。切换协议前停止旧会话控制器轮询，防止旧协议消费新阶段的数据。

## 10. 文件职责总览

### 10.1 传输与公共协议

| 文件 | 职责 |
| --- | --- |
| `NetworkTypes.h` | 连接状态与底层网络事件类型 |
| `NetworkEvent.h` | 工作线程到主线程的事件数据 |
| `NetworkEventQueue.h` | 互斥保护的 FIFO 事件队列 |
| `TcpSocket.h/.cpp` | WinSock2 TCP RAII 封装 |
| `PacketCodec.h/.cpp` | 长度前缀、半包、粘包和包长校验 |
| `NetworkManager.h/.cpp` | 网络线程、连接生命周期、收发和事件发布 |
| `NetworkMessage.h/.cpp` | 固定 JSON 信封、消息类型和严格校验 |

### 10.2 房间协议

| 文件 | 职责 |
| --- | --- |
| `RoomState.h/.cpp` | 权威房间状态和玩家槽位 |
| `RoomManager.h/.cpp` | 加入、选角、准备、开始和退出规则 |
| `RoomStateCodec.h/.cpp` | 房间快照 JSON 与结构校验 |
| `RoomProtocolHandler.h/.cpp` | 连接身份绑定、命令分派和响应生成 |
| `RoomSessionController.h/.cpp` | 房间阶段 TCP 会话与主线程事件 |

### 10.3 战斗协议

| 文件 | 职责 |
| --- | --- |
| `BattleActionCodec.h/.cpp` | 出牌与结束回合操作 JSON |
| `BattleStateCodec.h/.cpp` | 战斗快照和接收者隐私过滤 |
| `BattleProtocolHandler.h/.cpp` | 房主权威操作执行、版本和拒绝响应 |
| `BattleSnapshotStore.h/.cpp` | 客户端快照缓存与版本过滤 |
| `BattleSessionController.h/.cpp` | 战斗阶段 TCP 会话与同步事件 |

### 10.4 冒险协议

| 文件 | 职责 |
| --- | --- |
| `AdventureActionCodec.h/.cpp` | 奖励与节点选择操作 JSON |
| `AdventureStateCodec.h/.cpp` | 私人奖励过滤后的冒险快照 |
| `AdventureProtocolHandler.h/.cpp` | 奖励归属、房主推进和版本管理 |
| `AdventureSessionController.h/.cpp` | 结算阶段 TCP 会话与同步重试 |
| `Adventure/MultiplayerRunCoordinator.h/.cpp` | 双人持续状态、奖励和下一战配置 |

## 11. 自动化测试

项目通过 CMake 注册七个测试目标：

| 测试 | 覆盖内容 |
| --- | --- |
| `NetworkProtocolTests` | 消息校验、JSON 往返、异常输入、帧边界、事件队列、TCP 与 NetworkManager 回环 |
| `RoomManagerTests` | 加入、容量、角色冲突、准备、房主开始、离开和版本规则 |
| `RoomProtocolHandlerTests` | 身份绑定、冒充拒绝、命令分派、错误传播和房间快照 |
| `RoomSessionControllerTests` | 双端真实 TCP 房间流程、旧版本过滤和异常断开释放槽位 |
| `BattleProtocolTests` | 战斗操作、完整快照、隐私过滤、身份/规则拒绝和版本过滤 |
| `BattleSessionControllerTests` | 双端真实 TCP 初始同步、操作后版本递增和正常离开通知 |
| `NetworkRunIntegrationTests` | 联机玩家状态、战后奖励、越权拒绝、下一战推进、牌组与生命持久化 |

Win32 测试构建与运行：

```powershell
cmake -S . -B build-win32 -G "Visual Studio 17 2022" -A Win32
cmake --build build-win32 --config Debug --parallel 1
ctest --test-dir build-win32 -C Debug --output-on-failure
```

回环测试使用 `127.0.0.1` 和系统分配的临时端口，不依赖外部服务器。

最近一次在合并版本上的实际验证结果（2026-12-23）：

```text
NetworkProtocolTests            Passed
RoomManagerTests                Passed
RoomProtocolHandlerTests        Passed
RoomSessionControllerTests      Passed
BattleProtocolTests             Passed
BattleSessionControllerTests    Passed
NetworkRunIntegrationTests      Passed

100% tests passed, 0 tests failed out of 7
```

## 12. 构建与运行

项目实际根目录是外层合并文件夹中的同名内层目录。Windows 推荐使用 Win32 生成：

```powershell
cd "TowerExpedition-integration-adventure-network\TowerExpedition-integration-adventure-network"
cmake -S . -B build-win32 -G "Visual Studio 17 2022" -A Win32
cmake --build build-win32 --config Debug --target TowerExpedition --parallel 1
cd ".\build-win32\bin\TowerExpedition\Debug"
.\TowerExpedition.exe
```

当前随项目提供的旧版 Cocos2d-x Windows 输入框代码在 x64 下使用了 `GWL_WNDPROC` / `GWL_USERDATA`，会导致 64 位编译失败；Win32 构建已验证可以生成并启动游戏。第三方库的 `LNK4098`、`LNK4099` 警告不会阻止当前 Debug 可执行文件生成。

## 13. 局域网联机方法

### 13.1 同一电脑双开

1. 启动两个游戏实例。
2. 房主使用端口 `34567` 创建房间。
3. 客户端地址填写 `127.0.0.1`，端口填写 `34567`。
4. 双方选角并准备，房主开始冒险。

### 13.2 两台电脑

1. 两台电脑连接同一个允许设备互访的局域网。
2. 房主运行 `ipconfig`，找到当前 Wi-Fi 或以太网的 IPv4 地址。
3. 房主先创建房间并等待“房间已创建”提示。
4. 客户端填写房主的局域网 IPv4，不能填写 `127.0.0.1`。
5. 双方端口必须一致，默认均为 `34567`。
6. 在房主 Windows 防火墙中允许游戏通过专用网络或放行对应 TCP 端口。

房主可确认监听状态：

```powershell
Get-NetTCPConnection -LocalPort 34567 -State Listen
```

客户端可测试端口：

```powershell
Test-NetConnection <房主IPv4> -Port 34567
```

`WinSock error 10061` 表示目标 IP/端口拒绝连接，通常是客户端仍使用 `127.0.0.1`、端口不一致、房主尚未进入监听状态或防火墙阻止访问。

## 14. 错误处理与稳定性措施

- 所有协议输入在进入业务层前严格反序列化和校验。
- 房间、战斗和冒险均校验发送者身份。
- 请求使用 `requestId` 关联拒绝响应和 UI 中的待处理操作。
- 所有权威状态使用单调递增版本号过滤延迟或重复快照。
- 非法操作不会修改状态，也不会增加版本号。
- 正常离开与异常断线分开处理。
- socket、线程和场景连接均使用 RAII 或明确所有权移交。
- 跨场景初始同步请求会重试，降低两端切场速度差导致的丢包影响。
- UI 在操作待确认、战斗结束或连接失效时会锁定不安全操作。

## 15. 项目范围边界

以下项目属于当前课程项目的设计边界，不是核心联机闭环的未完成功能：

1. 当前是双人合作模式，一个房主只接受一个远程客户端。
2. 当前使用房主直连，没有独立大厅服务器、匹配服务器或专用战斗服务器。
3. 当前输入 IPv4 地址连接，没有局域网自动发现、域名解析、NAT 穿透或公网中继。
4. 当前没有自动重连和心跳；断线后返回模式菜单重新建立房间。
5. 当前 socket 实现仅支持 Windows WinSock2。
6. 联网章节闭环实现战斗节点；商店和营火请求会被协议明确拒绝，而不是进入不一致状态。
7. 协议没有加密和账号认证，适用于课程演示和可信局域网，不用于公网安全服务。

## 16. 最终结论

联机与入口模块已经完成从程序入口、局域网连接、双人房间、权威战斗、私人状态过滤、战后奖励到下一战推进的完整闭环。各阶段复用同一 TCP 连接，并通过会话控制器、严格协议校验和版本化快照保持两端状态一致。

在当前项目要求下，该模块已经具备可构建、可运行、可双端联机演示、可自动化验证和可继续扩展的完整实现。
