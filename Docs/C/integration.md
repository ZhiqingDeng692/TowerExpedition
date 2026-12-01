# C 部分公共接口接入

更新日期：2026 年 12 月 1 日。feature/adventure 已合入 develop 的 acd750e，C 的临时战斗原型已适配 V1.3。公共头文件保持队友版本；当前团队约定见 [公共接口说明 V1.3](../PublicInterfaces_V1.3.md)。

## 玩家状态传递的最新约定

startBattle 接收 BattleConfig 和 std::vector<PlayerState> 两个参数。BattleConfig 只包含敌人配置和随机种子；PlayerState 包含角色、当前生命、完整卡组、遗物及本场临时数据。玩家状态统一从 getState().getPlayers() 读取，独立的 getPlayerStates 已删除。

上一场结束后，调用方复制玩家状态，保存或整理本局进度，再把下一场所需状态传入 startBattle。不要把 getter 返回的引用长期保留到下一次开战之后。

```cpp
auto playersForNextBattle = controller.getState().getPlayers(); // auto 取得副本
controller.startBattle(nextBattleConfig, playersForNextBattle);
```

上面展示的是传参入口。C 已通过 [RunState、地图与奖励页](adventure.md) 保存跨战斗进度，A 在 startBattle 中按规则初始化临时状态。C 的演示控制器采用明确的测试规则：保留 playerId、characterId、hp、maxHp、maxEnergy、deck 和 relics，护盾及中毒清零、能量恢复上限、弃牌与消耗区域清空；忽略上一场手牌和牌堆，按当前 deck 重新生成整副演示手牌。此规则只用于原型，不能当成 A 的正式规则或存档恢复机制。

PlayerConfig 只保存玩家 ID、角色选择和初始遗物；角色固定初始牌组来自 CharacterDefinition。createDemoPlayerStates 在演示开始时按此方式创建 PlayerState。此后控制器和展示适配器都只读取当前 PlayerState 中的角色、deck 和 relics，不再单独绑定一份初始 PlayerConfig，避免奖励后的卡组和遗物被覆盖。

界面中的玩家名称、遗物名称和敌人名称分别使用 PlayerState.characterId、PlayerState.relics、EnemyState.enemyTypeId 查询内容提供类。敌人无需在初始 BattleConfig 中查类型，也不依赖数组顺序。敌人意图同时读取目标列表，本地玩家显示为“你”，敌人自身显示为“自身”。

## 当前调用关系

```text
BattlePrototypeScene
    → IBattlePresentationSession / BattlePresentationSession
        → IBattleController / DemoBattleController
        → IBattleContentProvider / DemoContentProvider
```

Scene 保留布局、拖拽、点击、分页、等待及回手动画。BattlePresentationSession 把公共状态复制成界面使用的数据，并把操作转发给 IBattleController。DemoBattleController 是 C 本地的显示演示实现，后续由 A 的具体控制器替换。DemoContentProvider 提供与 B 相同查询接口的占位内容。

## 已对齐的内容

| 内容 | 当前做法 |
| --- | --- |
| 玩家和敌人身份 | 使用公共 PlayerId / EnemyId 字符串，拖放目标使用 TargetRef |
| 卡牌实例 | 使用公共 uint64_t CardInstanceId，拖拽、点击和选择状态均不缩窄为 int |
| 出牌和结束回合 | 转发 playCard / endTurn，按 ActionResult 显示反馈 |
| 界面数据 | 读取 BattleState / PlayerState / EnemyState，按本地玩家 ID 查询，不依赖数组顺序 |
| 名称与费用 | 通过 CardId / CharacterId / EnemyTypeId 查询 IBattleContentProvider |
| 敌人身份与类型 | 直接读取 EnemyState.enemyId 和 enemyTypeId，不假设实例 ID 等于类型 ID |
| 角色状态 | 生命、护盾、中毒、能量及能量上限取自公共快照 |
| 敌人意图 | 使用 EnemyIntent 的类型、数值和 targets 生成文字 |
| 可操作状态 | 仅本地存活玩家处于 PlayerTurn 且为 activePlayerId 时允许操作 |
| 数据生命期 | 复制展示字段，不跨操作保存公共快照或内容对象的裸引用 |
| 缺失内容 | 显示 ID 或缺失说明，不解引用 nullptr，缺少卡牌定义时禁止使用 |

## 仍需全组确认的边界

1. 玩家生命、角色、完整卡组与遗物已有明确入口；临时状态由 A 初始化。接入正式引擎时需要对照具体规则检查，不能沿用演示的整副发牌方式。
2. BattleEvents 定义了事件，但 IBattleController 没有事件查询或订阅函数。当前只记录成功操作的 ActionResult 文本，不声称是完整效果日志。
3. 卡牌实例没有动态费用字段；当前费用从 CardDefinition 读取。折扣、升级等需要另行约定。
4. TargetType::Player 没区分自己与队友。单玩家演示把玩家目标限定为自己；正式联机前确认合法目标查询方式。
5. IBattleController 为同步调用。适配器的 version 只是本地 UI 修订号；0.45 秒等待仍是演示，不是网络协议、请求 ID 或快照序号。

没有为了演示补改公共头文件，也没有实现 A 的完整牌堆、角色机制、遗物和中毒规则。无目标牌已有点击确认入口；不支持把无目标牌拖到实体上释放。

## 接入 A 和 B 的实现

用 A 的 IBattleController 实现和 B 的 IBattleContentProvider 实现创建 BattlePresentationSession，并传入实际 BattleConfig、初始玩家状态和本地 PlayerId。两者的拥有关系通过 unique_ptr 和 shared_ptr 表达。

同步操作成功后重新读取公共状态。D 的异步消息与状态推送需要扩展适配器的刷新触发方式，不能直接复用演示定时器作为网络同步。公共接口讨论稿调整时，集中修改此适配层及对应测试。

## 验证记录

- Win32 Debug 构建通过，1600 × 900 原型实际运行。
- 独立 C++ 检查通过：公共控制器错误码、非法操作不消耗资源、旧指令、重复实例、护盾、重置、胜负。
- 注入另一套控制器检查通过：首个玩家不是本地玩家、64 位大 ID、不同能量上限、敌人顺序变化、内容缺失、状态替换及失败反馈。
- 窗口操作检查通过：攻击拖到敌人、防御拖到自己、能量不足回手、结束回合和重置。
- V1.3 独立检查通过：第一场剩余 54 生命作为第二场输入后仍为 54；显式输入 42/95 生命、能量上限 5、与初始不同的卡组及遗物后，下一场仍正确延续。传入的旧护盾、中毒、手牌与牌堆不会继承；出牌后的弃牌区域保存实际卡牌实例，永久卡组不被消耗。
- 注入控制器检查角色和遗物随快照变化、未知角色/遗物的 ID 回退、初始配置以外的敌人类型、多人意图目标，以及真实牌堆列表的数量映射。
- V1.3 Win32 Debug 构建与窗口检查通过：攻击拖放后敌人 22→16 生命、能量 3→2、弃牌 0→1；防御拖放后护盾 0→5；结束回合后生命 62→59、能量恢复 3、回合变为 2；重置恢复初始 62 生命及 8 张手牌。意图目标文字正常显示。

在 Visual Studio 的开发者命令行，仓库根目录可运行下列独立检查，无需链接 Cocos：

```text
cl /nologo /EHsc /utf-8 /std:c++14 /IClasses Tests\Adventure\PrototypeBattleSessionTests.cpp Classes\UI\BattleUI\PrototypeBattleSession.cpp Classes\UI\BattleUI\DemoBattleController.cpp /Fe:build\prototype-session-tests.exe /Fo:build\
build\prototype-session-tests.exe
```

build 目录由正常 CMake 配置建立。检查使用 /utf-8 读取中文源文件；现有游戏构建仍可能出现公共头文件编码警告 C4819 和旧引擎链接警告，均未导致本次构建失败。
