# 联机与入口模块开发说明

## 1. 文档用途

本文档记录 `feature/network` 分支中联机模块的实际开发成果，解释每个文件的职责、关键接口、实现方法、测试覆盖和当前限制。后续开发时应同步更新本文档，使代码、测试和说明保持一致。


- 负责模块：联机系统与入口界面（D 模块）
- 当前分支：`feature/network`
- 技术环境：C++17、Cocos2d-x 4.0、CMake、Visual Studio 2022、WinSock2
- 最后更新：2026-12-07

## 2. 当前开发进度

### 2.1 已提交：TCP 传输基础

提交 `00da83e feat(network): add TCP transport foundation` 完成了以下内容：

1. WinSock 生命周期和 TCP socket 的 RAII 封装。
2. 房主监听、客户端连接、单客户端收发和主动关闭。
3. 4 字节大端序长度前缀协议。
4. 半包、粘包、空包和超长包处理。
5. 网络工作线程到游戏主线程的线程安全事件队列。
6. 网络消息公共信封和基础字段校验。
7. TCP 回环、消息边界和线程退出测试。

提交 `8f4c0ec feat(room): add authoritative room state and rules` 完成了双人房间权威状态、角色选择、准备、开始、退出、版本号及对应规则测试。

### 2.2 当前工作区：入口、房间与战斗同步接入

当前尚未提交的代码完成了以下内容：

1. 新增独立的 `SelectCharacter` 消息类型。
2. 使用项目内置 RapidJSON 把统一消息信封序列化为 JSON。
3. 严格反序列化固定五字段信封并恢复 `NetworkMessage`。
4. 拒绝非法 JSON、缺字段、多余字段、错误字段类型和未知消息类型。
5. 反序列化后再次执行类型特定业务校验。
6. 覆盖 JSON 往返、转义字符和异常输入的自动化测试。
7. 房主端处理加入、选角色、准备、取消准备、开始和退出消息。
8. 绑定远程连接身份，拒绝客户端冒充房主或更换 `playerId`。
9. 成功时生成版本化 `RoomState` 快照，失败时返回稳定错误码。
10. 严格解析房间快照并覆盖完整房间协议流程测试。
11. 使用 `RoomSessionController` 在主线程连接网络事件、消息协议和房间处理器。
12. 客户端只应用更高版本快照，显式忽略延迟到达的旧状态。
13. 本机双端完成加入、选角色、准备、开始、拒绝和异常断开流程。
14. 新增主菜单、模式选择和房间场景，并把默认启动入口切换到主菜单。
15. 房间界面支持创建/加入、IPv4 与端口输入、角色选择、准备、开始、退出和错误提示。
16. 新增 `PLAY_CARD` 和 `END_TURN` 战斗操作 JSON，并严格校验目标字段。
17. 房主通过 `IBattleController` 执行操作，成功广播版本化完整战斗快照，失败返回稳定拒绝码。
18. 完整序列化与解析玩家、牌堆、敌人和意图等 `BattleState` 字段。
19. 客户端战斗快照缓存只接收更高版本，拒绝损坏快照且不推进版本。
20. 新增 `BattleSessionController`，把真实 TCP 事件连接到权威处理器和客户端快照缓存。
21. 合入团队 `origin/develop` 的正式战斗核心与内容实现，并接入 `GameContentProvider` 和 `BattleEngine`。
22. 房间进入 `IN_GAME` 后保留现有 TCP 连接并切换到 `BattleScene`，不再停留在占位提示。
23. 客户端进入战斗后通过 `CONNECT` 请求初始权威快照，避免房间协议误消费战斗消息。
24. 战斗界面显示回合、玩家生命/护盾/能量、敌人状态、牌堆和手牌，支持出牌与结束回合。
25. MSVC 构建统一使用 UTF-8 源码，并在 Debug 下使用 `/Z7` 规避工具链更新后的 PDB 服务版本冲突。
26. 需要目标的卡牌改为先选卡、再明确选择自己、队友或敌人，无目标卡仍直接提交。
27. 胜利、失败、正常离开和异常断线都会锁定战斗操作，并提供返回模式菜单入口。
28. 战斗退出前发送 `Disconnect` 通知，对端可以区分正常离开与网络错误。
29. 新增真实 TCP 战斗会话测试，覆盖初始快照、操作版本递增和正常退出通知。
30. 战斗手牌显示由内容 ID 生成的可读英文名称；点击后展示由 `CardDefinition` 实时生成的费用、目标和效果说明，兼容当前不含中文字形的字体资源。
31. 需要目标的卡牌增加持续脉冲选中动画，再次点击同一张牌可取消选择；无目标卡增加即时点击反馈。
32. 玩家、队友和敌人区域增加独立配色面板与身份徽标，敌人意图显示具体行动类型和数值。
33. 权威端按快照接收者过滤私人战斗信息：只保留接收者自己的完整牌组、手牌和抽牌堆，对队友隐藏这些集合；弃牌堆、消耗堆和公共战斗属性仍可同步。
34. 新增独立联机战斗结算页；胜负锁定后可查看回合数和双方最终生命、护盾及牌组统计，进入结算前会发送正常离开通知并关闭网络线程。
35. 选择性接入 C 的 `RunState` 和 `ChapterAdventure`，新增保留真实联机玩家 ID/状态的章节工厂重载；胜利结算使用 C 的奖励 offer、重复领取保护和牌组更新逻辑。
36. 新增房主权威 `MultiplayerRunCoordinator`，组合双方各自的 C `RunState`，统一结算战斗、隔离私人奖励 offer、等待双方完成奖励，并输出共享下一节点和下一场 `BattleConfig`。
37. 新增冒险阶段网络协议：客户端可提交自己的选牌/跳过决定，房主校验奖励归属；仅房主可在双方结算后选择下一战斗节点，并向双方生成各自过滤后的 `AdventureSnapshot`。协议拒绝冒领、提前推进、客人推进和当前核心流程尚未接入的商店/营火节点。
38. 完成核心联机闭环：战斗结束不再断开 TCP，双方进入联网结算页并分别处理私人奖励；房主在双方结算后选择下一战斗节点，双方自动切换到下一场战斗。下一战重新从持久牌组创建卡牌实例，并保留双方玩家 ID、剩余生命、遗物和已领取卡牌。战斗/结算协议均加入跨场景同步重试，避免两端切换速度不同导致丢失初始快照。

### 2.3 尚未完成

以下内容是下一阶段任务，不属于当前已完成功能：

1. 正式角色/敌人美术图片及战斗效果动画。
2. 将已更新的本地 `RunState` 继续传入下一场联机战斗，并由房主同步双方的章节节点选择。
3. 双设备完整联机流程。

## 3. 当前结构和数据流

目前代码分成三个层次：

```text
游戏主线程（后续的 RoomScene / MultiplayerController）
                         ↑ pollEvent()
                 NetworkEventQueue
                         ↑
                  NetworkManager
                 ↙                ↘
          PacketCodec            TcpSocket
        消息边界处理          WinSock TCP 收发
```

房间协议和权威业务层的数据流：

```text
PacketReceived / 本机房主操作
             ↓
      NetworkMessage
             ↓
   RoomProtocolHandler
             ↓
       RoomManager → RoomState
             ↓
       RoomStateCodec
             ↓
 ROOM_STATE 或 ERROR 响应
```

`RoomSessionController` 已经在主线程消费 `NetworkManager` 事件、调用协议处理器、发送响应并产出供界面读取的会话事件。网络工作线程仍然只处理 socket 和原始数据，不直接修改房间或界面。

战斗阶段沿用同一条连接。客户端发送 `PlayerAction`，房主的 `BattleProtocolHandler` 调用 `IBattleController`；成功后生成 `StateSnapshot`，双方由 `BattleSnapshotStore` 应用新版本。`BattleSessionController` 负责 TCP 收发和主线程事件，旧版本快照会被明确忽略。

## 4. 文件总览

| 文件 | 当前职责 | 状态 |
| --- | --- | --- |
| [`Classes/Network/NetworkTypes.h`](../Classes/Network/NetworkTypes.h) | 连接状态和网络事件类型 | 已提交 |
| [`Classes/Network/NetworkEvent.h`](../Classes/Network/NetworkEvent.h) | 网络线程向主线程传递的事件数据 | 已提交 |
| [`Classes/Network/NetworkEventQueue.h`](../Classes/Network/NetworkEventQueue.h) | 线程安全事件队列 | 已提交 |
| [`Classes/Network/NetworkMessage.h`](../Classes/Network/NetworkMessage.h) | 消息类型、公共信封和 JSON 编解码接口 | 已修改 |
| [`Classes/Network/NetworkMessage.cpp`](../Classes/Network/NetworkMessage.cpp) | 消息校验及严格 JSON 编解码 | 已修改 |
| [`Classes/Network/PacketCodec.h`](../Classes/Network/PacketCodec.h) | 长度前缀编解码接口 | 已提交 |
| [`Classes/Network/PacketCodec.cpp`](../Classes/Network/PacketCodec.cpp) | 半包、粘包和异常长度处理 | 已提交 |
| [`Classes/Network/TcpSocket.h`](../Classes/Network/TcpSocket.h) | TCP socket RAII 接口 | 已提交 |
| [`Classes/Network/TcpSocket.cpp`](../Classes/Network/TcpSocket.cpp) | WinSock 连接、监听、收发和关闭 | 已提交 |
| [`Classes/Network/NetworkManager.h`](../Classes/Network/NetworkManager.h) | 网络服务统一入口 | 已提交 |
| [`Classes/Network/NetworkManager.cpp`](../Classes/Network/NetworkManager.cpp) | 工作线程、状态机、收包和事件发布 | 已提交 |
| [`Classes/Network/RoomState.h`](../Classes/Network/RoomState.h) | 房间状态和玩家槽位声明 | 已提交 |
| [`Classes/Network/RoomState.cpp`](../Classes/Network/RoomState.cpp) | 房间状态只读访问和玩家查找 | 已提交 |
| [`Classes/Network/RoomManager.h`](../Classes/Network/RoomManager.h) | 房间操作接口和稳定协议错误码 | 已修改 |
| [`Classes/Network/RoomManager.cpp`](../Classes/Network/RoomManager.cpp) | 权威房间规则和错误码字符串映射 | 已修改 |
| [`Classes/Network/RoomStateCodec.h`](../Classes/Network/RoomStateCodec.h) | 可传输房间快照 DTO 和编解码接口 | 新增 |
| [`Classes/Network/RoomStateCodec.cpp`](../Classes/Network/RoomStateCodec.cpp) | 房间状态 JSON 序列化与严格解析 | 新增 |
| [`Classes/Network/RoomProtocolHandler.h`](../Classes/Network/RoomProtocolHandler.h) | 房间消息来源、处理结果和处理器接口 | 新增 |
| [`Classes/Network/RoomProtocolHandler.cpp`](../Classes/Network/RoomProtocolHandler.cpp) | 身份校验、房间命令分派和响应生成 | 新增 |
| [`Classes/Network/RoomSessionController.h`](../Classes/Network/RoomSessionController.h) | 主线程房间会话接口和界面事件 | 新增 |
| [`Classes/Network/RoomSessionController.cpp`](../Classes/Network/RoomSessionController.cpp) | 网络轮询、命令发送、响应处理和版本过滤 | 新增 |
| [`Classes/Network/BattleActionCodec.h`](../Classes/Network/BattleActionCodec.h) / [`.cpp`](../Classes/Network/BattleActionCodec.cpp) | 出牌、结束回合操作的严格 JSON 编解码 | 新增 |
| [`Classes/Network/BattleStateCodec.h`](../Classes/Network/BattleStateCodec.h) / [`.cpp`](../Classes/Network/BattleStateCodec.cpp) | 战斗状态快照编解码、接收者隐私过滤与校验 | 新增 |
| [`Classes/Network/BattleProtocolHandler.h`](../Classes/Network/BattleProtocolHandler.h) / [`.cpp`](../Classes/Network/BattleProtocolHandler.cpp) | 房主身份校验、权威操作执行和快照/拒绝响应 | 新增 |
| [`Classes/Network/BattleSnapshotStore.h`](../Classes/Network/BattleSnapshotStore.h) / [`.cpp`](../Classes/Network/BattleSnapshotStore.cpp) | 客户端战斗快照缓存和版本过滤 | 新增 |
| [`Classes/Network/BattleSessionController.h`](../Classes/Network/BattleSessionController.h) / [`.cpp`](../Classes/Network/BattleSessionController.cpp) | 战斗阶段 TCP 会话、操作发送和事件发布 | 新增 |
| [`Classes/Adventure/RunState.h`](../Classes/Adventure/RunState.h) / [`.cpp`](../Classes/Adventure/RunState.cpp) | C 的章节状态、奖励 offer 和进度校验（选择性接入） | 接入 |
| [`Classes/Adventure/ChapterAdventure.h`](../Classes/Adventure/ChapterAdventure.h) / [`.cpp`](../Classes/Adventure/ChapterAdventure.cpp) | C 的章节配置及真实联机玩家状态工厂 | 接入并扩展 |
| [`Classes/Adventure/MultiplayerRunCoordinator.h`](../Classes/Adventure/MultiplayerRunCoordinator.h) / [`.cpp`](../Classes/Adventure/MultiplayerRunCoordinator.cpp) | 房主权威双人章节、奖励隔离和下一战配置 | 新增 |
| [`Classes/Network/AdventureActionCodec.h`](../Classes/Network/AdventureActionCodec.h) / [`.cpp`](../Classes/Network/AdventureActionCodec.cpp) | 奖励决定与下一节点请求的严格 JSON 编解码 | 新增 |
| [`Classes/Network/AdventureStateCodec.h`](../Classes/Network/AdventureStateCodec.h) / [`.cpp`](../Classes/Network/AdventureStateCodec.cpp) | 按查看者隔离私人奖励的冒险快照编解码 | 新增 |
| [`Classes/Network/AdventureProtocolHandler.h`](../Classes/Network/AdventureProtocolHandler.h) / [`.cpp`](../Classes/Network/AdventureProtocolHandler.cpp) | 房主权威奖励校验、共享推进与版本管理 | 新增 |
| [`Classes/Network/AdventureSessionController.h`](../Classes/Network/AdventureSessionController.h) / [`.cpp`](../Classes/Network/AdventureSessionController.cpp) | 结算阶段 TCP 收发、私人快照应用、操作广播及切场景重试 | 新增 |
| [`Classes/Scenes/MainMenuScene.h`](../Classes/Scenes/MainMenuScene.h) / [`.cpp`](../Classes/Scenes/MainMenuScene.cpp) | 游戏主菜单和退出入口 | 新增 |
| [`Classes/Scenes/ModeSelectScene.h`](../Classes/Scenes/ModeSelectScene.h) / [`.cpp`](../Classes/Scenes/ModeSelectScene.cpp) | 单机/联机模式选择 | 新增 |
| [`Classes/Scenes/RoomScene.h`](../Classes/Scenes/RoomScene.h) / [`.cpp`](../Classes/Scenes/RoomScene.cpp) | 房间设置、联机状态和准备流程界面 | 新增 |
| [`Classes/Scenes/BattleScene.h`](../Classes/Scenes/BattleScene.h) / [`.cpp`](../Classes/Scenes/BattleScene.cpp) | 正式战斗核心接入、TCP 会话转交和基础联机战斗界面 | 新增 |
| [`Classes/Scenes/BattleResultScene.h`](../Classes/Scenes/BattleResultScene.h) / [`.cpp`](../Classes/Scenes/BattleResultScene.cpp) | 联机胜负结算、最终玩家状态展示和安全返回 | 新增 |
| [`Classes/AppDelegate.cpp`](../Classes/AppDelegate.cpp) | 启动场景切换为主菜单 | 已修改 |
| [`Tests/Network/NetworkProtocolTests.cpp`](../Tests/Network/NetworkProtocolTests.cpp) | 传输、消息校验和 JSON 协议测试 | 已修改 |
| [`Tests/Network/RoomManagerTests.cpp`](../Tests/Network/RoomManagerTests.cpp) | 房间规则测试 | 已提交 |
| [`Tests/Network/RoomProtocolHandlerTests.cpp`](../Tests/Network/RoomProtocolHandlerTests.cpp) | 房间消息、身份和快照测试 | 新增 |
| [`Tests/Network/RoomSessionControllerTests.cpp`](../Tests/Network/RoomSessionControllerTests.cpp) | TCP 双端房间会话集成测试 | 新增 |
| [`Tests/Network/BattleProtocolTests.cpp`](../Tests/Network/BattleProtocolTests.cpp) | 战斗操作、快照、权威拒绝和版本过滤测试 | 新增 |
| [`Tests/Adventure/NetworkRunIntegrationTests.cpp`](../Tests/Adventure/NetworkRunIntegrationTests.cpp) | 联机玩家 ID、战后奖励、冒领/越权拒绝、下一战推进、牌组与生命持久化 | 新增 |
| [`CMakeLists.txt`](../CMakeLists.txt) | 正式工程源码发现和测试目标注册 | 已修改 |

## 5. 公共网络类型

### 5.1 `NetworkTypes.h`

路径：[`Classes/Network/NetworkTypes.h`](../Classes/Network/NetworkTypes.h)

这个文件只保存轻量枚举，避免 socket、线程或 Cocos2d-x 类型渗透到其他模块。

`ConnectionState` 表示 `NetworkManager` 的连接生命周期：

- `Disconnected`：没有活动连接，或连接已经完全关闭。
- `Connecting`：房主正在监听或客户端正在连接。
- `Connected`：已经建立 TCP 连接，可以发送数据。
- `Closing`：正在请求工作线程退出并回收资源。

`NetworkEventType` 表示从网络线程发布到游戏主线程的事件：

- `Listening`：房主已经开始监听。
- `Connected`：已经连接到对端。
- `Disconnected`：对端关闭连接。
- `PacketReceived`：收到一个已经去除长度头的完整负载。
- `Error`：网络操作失败。

该文件不包含业务消息类型。房间、准备和战斗指令等业务类型定义在 `NetworkMessage.h` 中。

### 5.2 `NetworkEvent.h`

路径：[`Classes/Network/NetworkEvent.h`](../Classes/Network/NetworkEvent.h)

`NetworkEvent` 是网络线程和游戏主线程之间的传输对象，包含：

- `type`：事件类型。
- `payload`：完整消息负载、监听端口或对端地址等数据。
- `errorCode`：预留的稳定错误码字段，目前仍使用默认值 `0`。
- `message`：供日志或界面显示的说明。

网络线程不会直接修改 `Scene`、`Node` 或 UI 控件，而是生成 `NetworkEvent`。游戏主线程在每帧更新时调用 `pollEvent()` 获取并处理事件，从而避免跨线程操作 Cocos2d-x 对象。

### 5.3 `NetworkEventQueue.h`

路径：[`Classes/Network/NetworkEventQueue.h`](../Classes/Network/NetworkEventQueue.h)

`NetworkEventQueue` 使用 `std::mutex` 保护 `std::queue<NetworkEvent>`，提供以下操作：

- `push()`：网络线程写入事件。
- `tryPop()`：主线程尝试取出一个事件。
- `drain()`：一次取出当前全部事件，并保持先进先出顺序。
- `size()`：读取当前事件数量。
- `clear()`：清空旧连接留下的事件。

复制构造和额外的后台线程都不在这个类中。它只负责线程间数据交接，生命周期由 `NetworkManager` 管理。

## 6. 网络消息信封

### 6.1 `NetworkMessage.h`

路径：[`Classes/Network/NetworkMessage.h`](../Classes/Network/NetworkMessage.h)

`NetworkMessageType` 当前定义了以下业务消息：

- 连接与房间：`Connect`、`CreateRoom`、`JoinRoom`、`SelectCharacter`、`Ready`、`CancelReady`、`StartGame`、`RoomState`。
- 战斗同步：`PlayerAction`、`StateSnapshot`、`ActionRejected`。
- 生命周期与错误：`Disconnect`、`Error`。
- 无法识别的类型：`Unknown`。

`NetworkMessage` 是统一消息信封，包含：

- `type`：消息类型。
- `requestId`：请求与响应的匹配编号。
- `playerId`：发送方的稳定玩家 ID。
- `stateVersion`：房主权威状态版本。
- `payload`：具体消息内容，目前使用普通字符串保存。

统一信封的目的，是避免每一种消息拥有完全不同的顶层格式。线路 JSON 固定包含 `type`、`requestId`、`playerId`、`stateVersion` 和 `payload` 五个字段。

### 6.2 `NetworkMessage.cpp`

路径：[`Classes/Network/NetworkMessage.cpp`](../Classes/Network/NetworkMessage.cpp)

该文件实现构造函数、getter、`isValid()`、`serialize()` 和 `deserialize()`。JSON 实现复用 Cocos2d-x 自带的 RapidJSON，不增加新的第三方依赖。

当前校验规则包括：

- 所有已知消息必须包含非空 `playerId`。
- `SelectCharacter` 必须包含角色 ID 负载。
- `RoomState` 必须包含非零版本号和负载。
- `PlayerAction` 必须包含非零 `requestId` 和非空负载。
- `StateSnapshot` 必须包含非零 `stateVersion` 和非空负载。
- `ActionRejected` 必须包含非零 `requestId` 和非空负载。
- `Error` 必须包含错误说明负载。
- `Unknown` 永远无效。

`serialize()` 只接受通过业务校验的消息，并按固定顺序写出五字段 JSON。`deserialize()` 要求根节点为对象、字段数量和名称完全匹配、整数使用无符号 64 位类型、字符串字段类型正确且消息类型已知，随后再次执行 `isValid()`。错误时返回 `std::nullopt` 和可显示的错误说明。

当前限制：`payload` 仍是由具体消息类型解释的字符串。房间命令处理器和 `RoomState` 快照格式将在下一阶段定义。

## 7. TCP 消息边界

### 7.1 `PacketCodec.h`

路径：[`Classes/Network/PacketCodec.h`](../Classes/Network/PacketCodec.h)

TCP 提供连续字节流，不保证一次 `send()` 对应一次 `recv()`。`PacketCodec` 使用以下帧格式恢复业务消息边界：

```text
+----------------------+--------------------------+
| 4 字节负载长度       | 指定长度的消息负载       |
| 网络序 / 大端序      | 当前保存为字符串字节     |
+----------------------+--------------------------+
```

默认最大负载为 1 MiB，防止异常或恶意长度导致无限制分配内存。

主要接口：

- `encode()`：把一个非空负载编码成“长度头 + 负载”。
- `append()`：追加本次接收到的字节，并产出所有完整消息。
- `getLastError()`：读取最近一次解码失败原因。
- `getBufferedByteCount()`：查看尚未组成完整包的字节数。
- `reset()`：清空接收缓存和错误信息。

### 7.2 `PacketCodec.cpp`

路径：[`Classes/Network/PacketCodec.cpp`](../Classes/Network/PacketCodec.cpp)

编码过程先校验负载非空且不超过限制，再手工写入 4 个大端序长度字节。

解码过程把新字节追加到 `receiveBuffer`，然后循环执行：

1. 缓冲区不足 4 字节时保留数据，等待下一次接收。
2. 读取 4 字节大端序长度。
3. 长度为 0 或超过限制时清空缓存并返回失败。
4. 当前数据不足一个完整帧时停止解析并保留半包。
5. 数据足够时提取负载，然后继续解析后续帧。
6. 将已经消费的字节从缓存中移除。

因此它可以同时处理：

- 一个消息被多次 `recv()` 拆开的半包。
- 多个消息被一次 `recv()` 合并的粘包。
- 完整消息后面跟着下一个消息的半包。

## 8. WinSock 封装

### 8.1 `TcpSocket.h`

路径：[`Classes/Network/TcpSocket.h`](../Classes/Network/TcpSocket.h)

`TcpSocket` 是只可移动、不可复制的 RAII 类型。一个对象唯一拥有一个 socket 句柄，析构时自动关闭，避免重复释放和句柄泄漏。

主要接口：

- `create()`：创建 IPv4 TCP socket。
- `bindAndListen()`：绑定 `0.0.0.0` 并开始监听。
- `connect()`：连接指定 IPv4 地址和端口，支持超时。
- `accept()`：接受一个客户端并返回新的 `TcpSocket`。
- `sendAll()`：循环发送，直到全部字节写完或出现错误。
- `receive()`：接收字节，返回接收数量、对端关闭或错误。
- `waitUntilReadable()`：使用 `select()` 进行带超时的可读等待。
- `getLocalPort()`：获取实际监听端口，测试中可配合端口 `0` 使用。
- `shutdown()`：中断连接两侧的阻塞收发。
- `close()`：释放 socket 句柄。

### 8.2 `TcpSocket.cpp`

路径：[`Classes/Network/TcpSocket.cpp`](../Classes/Network/TcpSocket.cpp)

文件内部的 `WinsockRuntime` 负责全局 `WSAStartup()` 和 `WSACleanup()`，利用函数内静态对象保证初始化只发生一次。

关键实现如下：

1. **资源所有权**：移动构造和移动赋值使用 `std::exchange()` 转移句柄，原对象立即变成无效状态。
2. **监听**：使用 `SO_REUSEADDR`，绑定 `INADDR_ANY`，允许局域网设备连接房主。
3. **连接超时**：连接阶段临时切换为非阻塞 socket，使用 `select()` 等待完成，再通过 `SO_ERROR` 判断连接结果，成功后恢复阻塞模式。
4. **完整发送**：`sendAll()` 循环调用 `send()`，不能假设一次调用写完全部数据。
5. **可控退出**：`waitUntilReadable()` 使用短超时，使工作线程可以定期检查停止标志。
6. **错误报告**：WinSock 错误统一转换为包含操作名称和错误码的字符串。

当前限制：实现通过 `#ifdef _WIN32` 只支持 Win32。其他平台会返回“不支持”的错误，而不是提供 POSIX socket 实现。

## 9. 网络服务管理

### 9.1 `NetworkManager.h`

路径：[`Classes/Network/NetworkManager.h`](../Classes/Network/NetworkManager.h)

`NetworkManager` 是上层使用传输能力的统一入口。它持有：

- 当前连接状态 `state`。
- 停止请求 `stopRequested`。
- 一个网络工作线程 `worker`。
- 一个活动连接 `connection`。
- 网络事件队列 `events`。
- 生命周期锁和连接锁。

公共接口：

- `startHost()`：启动房主监听线程。
- `connectToHost()`：启动客户端连接线程。
- `sendPayload()`：对字符串加长度前缀并完整发送。
- `pollEvent()`：供游戏主线程取出一个网络事件。
- `getState()`：查询连接状态。
- `stop()`：停止线程、关闭连接并恢复为断开状态。

该类型不可复制，析构函数会调用 `stop()`，避免退出程序时遗留工作线程。

### 9.2 `NetworkManager.cpp`

路径：[`Classes/Network/NetworkManager.cpp`](../Classes/Network/NetworkManager.cpp)

房主流程：

1. `startHost()` 清理旧连接和旧事件。
2. 创建 `hostWorker` 工作线程。
3. 工作线程绑定端口并发布 `Listening` 事件。
4. 使用 100 ms 可读等待循环接受停止请求。
5. 接受一个客户端后发布 `Connected` 事件。
6. 进入统一的 `receiveLoop()`。

客户端流程：

1. `connectToHost()` 校验 IPv4 地址、端口和超时。
2. 创建 `clientWorker` 工作线程。
3. 完成 TCP 连接后发布 `Connected` 事件。
4. 进入统一的 `receiveLoop()`。

接收循环：

1. 每 100 ms 检查 socket 是否可读。
2. 调用 `receive()` 获取原始字节。
3. 对端返回 `0` 时发布 `Disconnected`。
4. 将字节交给 `PacketCodec`。
5. 每恢复一个完整负载，就发布一个 `PacketReceived` 事件。
6. 出错或停止后关闭连接并更新状态。

线程边界：网络工作线程只操作 socket、状态和事件队列；它不会直接操作 Cocos2d-x 界面。

当前限制：

- 一个 `NetworkManager` 只管理一个活动连接。
- 房主目前只接受一个客户端，符合基础双人合作范围。
- 发送操作使用互斥锁串行化，没有独立发送队列。
- 尚未实现自动重连、心跳、局域网发现和公网服务器。

## 10. 房间权威状态

### 10.1 `RoomState.h`

路径：[`Classes/Network/RoomState.h`](../Classes/Network/RoomState.h)

`RoomPhase` 定义房间生命周期：

- `Waiting`：等待玩家选择角色和准备。
- `InGame`：房主已经启动游戏。
- `Closed`：房主退出，房间关闭。

`RoomPlayerState` 保存一个玩家槽位：

- 稳定 `playerId`。
- 当前选择的 `characterId`。
- 是否为房主。
- 是否准备。

字段保持私有，对外只提供 getter。修改权限交给 `RoomManager`，防止客户端或 UI 绕过业务校验直接改变权威状态。

`RoomState` 保存：

- 最多两个 `RoomPlayerState`。
- 当前 `RoomPhase`。
- 单调递增的房间版本号 `version`。

`findPlayer()` 提供只读玩家查找；可修改重载保持私有，只允许 `RoomManager` 使用。

### 10.2 `RoomState.cpp`

路径：[`Classes/Network/RoomState.cpp`](../Classes/Network/RoomState.cpp)

该文件实现状态对象的构造、getter、玩家查找和 `isFull()`。

它不包含加入、准备或开始游戏等规则。状态对象只负责保存和只读暴露数据，所有状态变更集中在 `RoomManager` 中，便于测试和审查。

## 11. 房间规则管理

### 11.1 `RoomManager.h`

路径：[`Classes/Network/RoomManager.h`](../Classes/Network/RoomManager.h)

`RoomError` 为房间失败原因提供稳定枚举，包括：

- 玩家 ID 或角色 ID 无效。
- 房间已满、玩家重复加入或玩家不存在。
- 角色已经被占用或玩家尚未选择角色。
- 请求者未准备或不是房主。
- 房间尚未满足开始条件。
- 房间已经开始或已经关闭。

`RoomResult` 统一返回：

- 操作是否成功。
- 稳定的 `RoomError`。
- 可用于日志或界面显示的消息。

`RoomManager` 是房主端的权威房间控制器，主要接口为：

- `join()`：加入一个普通玩家。
- `leave()`：玩家离开；房主离开会关闭房间。
- `selectCharacter()`：选择角色并检查合法性和占用情况。
- `setReady()`：准备或取消准备。
- `startGame()`：由房主启动已经准备完成的房间。
- `canStart()`：查询当前是否满足开始条件。
- `getState()`：只读获取权威状态。

构造函数可接收合法角色 ID 列表。如果列表非空，选择必须来自该列表；如果暂时没有接入内容提供器，则允许任意非空角色 ID。

### 11.2 `RoomManager.cpp`

路径：[`Classes/Network/RoomManager.cpp`](../Classes/Network/RoomManager.cpp)

关键规则如下：

#### 创建与加入

- 构造时自动把房主放入第一个槽位。
- 空玩家 ID 无效。
- 相同 `playerId` 不能重复加入。
- 房间最多两人。
- 已开始或已关闭的房间不能加入。

#### 角色选择

- 只有房间中的玩家可以选择角色。
- 角色 ID 必须非空，并满足允许列表。
- 两名玩家不能选择同一角色。
- 成功更换角色后自动取消该玩家准备状态，防止角色变化后沿用旧确认。
- 重复选择当前角色视为成功的无变化操作，不增加版本号。

#### 准备状态

- 玩家必须先选择角色才能准备。
- 可以准备或取消准备。
- 重复设置相同状态视为成功的无变化操作，不增加版本号。
- 已开始或关闭后不能修改准备状态。

#### 开始游戏

- 请求者必须在房间中并且是房主。
- 房间必须正好有两名玩家。
- 两名玩家都必须选择角色并处于准备状态。
- 成功后房间进入 `InGame`。

#### 离开与关闭

- 普通玩家离开后释放槽位，允许新玩家加入。
- 房主离开后清空玩家并把房间设为 `Closed`。

#### 版本号

每次真正改变权威状态时调用 `markChanged()`，使 `version` 加一。失败操作和无变化操作不增加版本号。

后续网络同步可以让客户端只接受更高版本的房间状态，避免旧消息覆盖新状态。

## 12. 房间协议接入

### 12.1 `RoomProtocolHandler`

路径：[`Classes/Network/RoomProtocolHandler.h`](../Classes/Network/RoomProtocolHandler.h)、[`Classes/Network/RoomProtocolHandler.cpp`](../Classes/Network/RoomProtocolHandler.cpp)

处理器只应在房主游戏主线程调用。它接收已经反序列化的 `NetworkMessage`，并根据 `RoomMessageSource` 区分本机房主操作和远程客户端请求。

身份规则：

- 本机操作的 `playerId` 必须等于房主 ID。
- 远程连接在成功 `JoinRoom` 后绑定唯一 `playerId`。
- 未加入的远程连接不能发送其他房间命令。
- 远程客户端不能使用房主 ID，也不能在连接期间更换身份。
- 客户端退出后解除身份绑定，允许替补玩家加入。

支持的房间命令为 `JoinRoom`、`SelectCharacter`、`Ready`、`CancelReady`、`StartGame` 和 `Disconnect`。处理器不重复实现规则，而是调用 `RoomManager`。成功时返回带当前版本号的 `RoomState` 消息；失败时返回 `Error`，其负载固定包含 `code` 和 `message`。

### 12.2 `RoomStateCodec`

路径：[`Classes/Network/RoomStateCodec.h`](../Classes/Network/RoomStateCodec.h)、[`Classes/Network/RoomStateCodec.cpp`](../Classes/Network/RoomStateCodec.cpp)

房间快照的 `stateVersion` 保存在外层消息信封，负载 JSON 包含房间阶段和最多两个玩家。每名玩家包含 `playerId`、`characterId`、`host` 和 `ready`。

客户端解析时会拒绝零版本号、未知阶段、字段缺失或类型错误、超员、重复玩家 ID、准备但未选角色、活动房间没有唯一房主，以及关闭房间仍包含玩家等异常快照。解析结果使用只读用途的 `RoomSnapshot` DTO，不允许客户端直接修改房主的 `RoomState`。

### 12.3 `RoomSessionController`

路径：[`Classes/Network/RoomSessionController.h`](../Classes/Network/RoomSessionController.h)、[`Classes/Network/RoomSessionController.cpp`](../Classes/Network/RoomSessionController.cpp)

会话控制器提供房主和客户端两种构造方式。界面或场景在游戏主线程每帧调用 `update()`，控制器会取出当前全部网络事件：

- 房主收到数据后严格反序列化消息，交给 `RoomProtocolHandler`，再把状态或错误响应发回客户端。
- 房主本机操作也通过 `submitCommand()` 进入同一个规则入口，状态变化时广播给客户端。
- 客户端通过 `submitCommand()` 自动带上稳定本地玩家 ID。
- 客户端仅接受 `stateVersion` 大于本地版本的房间快照，旧快照产生 `StaleStateIgnored` 事件而不覆盖状态。
- 连接、监听、状态更新、命令拒绝、断开和错误转换成 `RoomSessionEvent`，供后续 `RoomScene` 展示。
- 远程连接异常断开时，房主自动让对应玩家退出并释放身份和槽位。

控制器本身不依赖 Cocos2d-x 场景类型，因此可以独立测试，也不会从网络线程触碰 UI。

## 13. 自动化测试

### 13.1 `NetworkProtocolTests.cpp`

路径：[`Tests/Network/NetworkProtocolTests.cpp`](../Tests/Network/NetworkProtocolTests.cpp)

该测试程序不依赖 Cocos2d-x，覆盖以下内容：

- `testNetworkMessageValidation()`：消息公共字段和类型特定字段校验。
- `testNetworkMessageSerialization()`：固定五字段 JSON、特殊字符和消息往返。
- `testInvalidSerializedMessages()`：非法 JSON、缺字段、错误字段类型、未知类型和业务无效消息。
- `testPacketEncoding()`：4 字节大端序长度头。
- `testSplitPacket()`：一个帧被拆成多次接收。
- `testCombinedPackets()`：多个帧在一次接收中到达。
- `testInvalidPacketLengths()`：空包、超长包和空负载编码。
- `testNetworkEventQueue()`：事件顺序、批量取出和清空结果。
- `testTcpLoopback()`：底层 `TcpSocket` 在 `127.0.0.1` 上收发 `hello/world`。
- `testNetworkManagerLoopback()`：两个 `NetworkManager` 完成监听、连接、双向帧传输和干净退出。

测试使用简单的 `expect()` 和失败计数，不依赖额外单元测试框架，降低课程工程的外部依赖。

### 13.2 `RoomManagerTests.cpp`

路径：[`Tests/Network/RoomManagerTests.cpp`](../Tests/Network/RoomManagerTests.cpp)

该测试程序覆盖：

- `testJoinRules()`：房主初始槽位、版本号、正常加入、重复加入和房间已满。
- `testCharacterAndReadyRules()`：未选角色不能准备、非法角色、角色冲突、双方准备和无变化操作版本控制。
- `testStartRules()`：普通玩家不能开始、房主可以开始、开始后拒绝新玩家。
- `testLeaveRules()`：普通玩家退出释放槽位、替补加入、房主退出关闭房间。

### 13.3 `RoomProtocolHandlerTests.cpp`

该测试覆盖远程加入和快照往返、连接身份绑定、防止房主冒充、房间规则错误传播、双方选角色与准备、只有房主开始、退出释放身份和槽位，以及非法快照拒绝。

### 13.4 `RoomSessionControllerTests.cpp`

该测试使用两个真实 `NetworkManager` 在 `127.0.0.1` 上建立 TCP 连接，完成客户端加入、双方选角色与准备、普通玩家开始被拒绝、房主开始、旧版本快照过滤，以及客户端异常断开后释放房间槽位。

### 13.5 `BattleProtocolTests.cpp`

该测试覆盖战斗操作 JSON、完整状态快照、身份与操作拒绝、旧快照过滤，并使用正式 `GameContentProvider` 和 `BattleEngine` 验证 `card_strike` 会把山贼从 34 HP 降到 28 HP。

### 13.6 `BattleSessionControllerTests.cpp`

该测试使用两个真实 `NetworkManager` 建立战斗 TCP 会话，验证客户端初始快照同步、操作后状态版本从 1 增至 2，以及正常离开通知被房主识别为 `PeerLeft`。

### 13.7 `NetworkRunIntegrationTests.cpp`

`NetworkRunIntegrationTests` 额外验证 D 的联机玩家状态可以进入 C 的章节奖励流程，并保持玩家 ID、战后生命和更新后的牌组。

### 13.8 CMake 测试入口

路径：[`CMakeLists.txt`](../CMakeLists.txt)

`BUILD_TESTING` 开启时生成七个轻量目标：

- `NetworkProtocolTests`
- `RoomManagerTests`
- `RoomProtocolHandlerTests`
- `RoomSessionControllerTests`
- `BattleProtocolTests`
- `BattleSessionControllerTests`
- `NetworkRunIntegrationTests`

编译和运行命令：

```powershell
cmake --build build-win32 --target NetworkProtocolTests RoomManagerTests RoomProtocolHandlerTests RoomSessionControllerTests BattleProtocolTests BattleSessionControllerTests NetworkRunIntegrationTests --config Debug
ctest --test-dir build-win32 -C Debug --output-on-failure
```

最近一次验证结果：

```text
NetworkProtocolTests  Passed
RoomManagerTests      Passed
RoomProtocolHandlerTests Passed
RoomSessionControllerTests Passed
BattleProtocolTests    Passed
BattleSessionControllerTests Passed
NetworkRunIntegrationTests Passed
100% tests passed, 0 tests failed
```

TCP 回环测试需要访问 `127.0.0.1`。如果运行环境禁止本机 socket，可能出现 WinSock `10013`；在正常本机权限下测试已经通过。

## 14. 入口与房间界面

### 14.1 `MainMenuScene`

应用启动后进入主菜单，提供开始和退出入口。开始按钮通过淡入过渡进入模式选择，不再显示 Cocos2d-x 默认 `HelloWorldScene`。

### 14.2 `ModeSelectScene`

模式选择提供单机和联机入口。联机入口进入 `RoomScene`；单机入口当前明确提示等待冒险模块接入，避免跳转到不存在的流程。

### 14.3 `RoomScene`

房间设置页允许输入稳定玩家 ID、房主 IPv4 和端口。创建房间会建立房主权威的 `RoomManager`、协议处理器和会话控制器；加入房间会建立客户端会话，并在连接成功后自动发送 `JoinRoom`。

进入房间后可以：

- 查看房主、客人、角色、准备状态和房间版本。
- 选择 `character_warrior` 或 `character_ranger`，角色冲突由房主规则拒绝。
- 准备或取消准备。
- 由房主在双方满足条件后开始游戏。
- 显示网络连接、命令拒绝、断开和错误信息。
- 离开时停止网络线程并返回模式选择。

场景每帧调用 `RoomSessionController::update()`，所有 UI 刷新都发生在 Cocos2d-x 主线程。开始成功后会停止房间协议轮询，把仍处于连接状态的 `NetworkManager` 所有权转交给 `BattleScene`。

### 14.4 `BattleScene`

房主使用正式 `GameContentProvider` 和 `BattleEngine` 创建权威战斗，客户端进入场景后请求初始快照。界面显示双方生命、护盾、能量、手牌与牌堆，以及敌人生命、状态和意图。

无目标卡牌点击后直接提交；玩家或敌人目标卡牌会进入目标选择状态，只有选择合法目标后才发送操作。胜负结束、对端正常离开或连接中断后，场景会禁用出牌与结束回合，并把离开按钮切换为返回模式菜单。

## 15. 构建状态与已知环境问题

网络、房间与战斗目标可以成功编译，全部测试可以运行并通过。正式 `TowerExpedition` 目标已显式启用 C++17，并于 2026-12-07 成功编译和链接：

```text
build-win32/bin/TowerExpedition/Debug/TowerExpedition.exe
```

Debug 链接仍会报告 Cocos2d-x 随附 Chipmunk、Bullet 等第三方静态库缺少 PDB 的 `LNK4099` 警告，以及第三方运行库组合产生的 `LNK4098` 警告。当前这些警告不会阻止可执行文件生成，也不是网络模块源码错误；后续发布构建时再统一检查第三方运行库配置。

## 16. 关键设计理由

### 16.1 为什么使用长度前缀

TCP 只保证字节顺序，不保存业务消息边界。4 字节长度前缀可以让接收方在半包和粘包情况下准确恢复每条消息。

### 16.2 为什么使用事件队列

Cocos2d-x 的场景和节点应在游戏主线程操作。网络线程只发布普通数据事件，可以避免随机崩溃和对象生命周期竞争。

### 16.3 为什么房间状态只能由 `RoomManager` 修改

联机采用房主权威模式。如果 UI 或客户端能直接修改 `RoomState`，就可能绕过房间容量、角色占用和准备条件。集中修改入口使规则可测试、可同步、可审查。

### 16.4 为什么状态变化需要版本号

网络消息可能延迟到达。客户端后续只应用更高版本的状态，就能防止旧房间状态覆盖新状态。

### 16.5 为什么失败操作不增加版本号

版本号表示权威状态实际发生变化。非法操作和重复的无变化操作不应制造虚假的新版本，否则会产生不必要的广播和界面刷新。

## 17. 下一开发步骤

房间创建/加入、角色与准备、双人权威战斗、战后私人奖励、房主选择下一战以及双方自动进入下一战已经形成可编译的核心作业闭环。下一步仅需人工启动两个窗口验收完整交互，并根据作业展示需要决定是否补充商店、营火、美术和动画；这些不再阻塞核心联机演示。

## 18. 后续维护规则

以后每完成一个开发步骤，应同步更新本文档：

1. 在“当前开发进度”中记录完成内容。
2. 在“文件总览”中加入新文件和状态。
3. 为每个新文件说明路径、职责、关键接口和限制。
4. 更新测试覆盖和最近验证结果。
5. 把已经完成的事项从“尚未完成”移除。
6. 记录新的已知问题，但不要把环境问题误写成源码缺陷。

