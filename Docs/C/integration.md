# C 部分公共接口接入

更新日期：2026 年 12 月 1 日。feature/adventure 已合入 develop 的公共接口提交 61c5374，C 的临时战斗原型已通过公共控制器提交操作并读取状态。公共头文件保持队友版本。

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
| 敌人身份与类型 | 用 BattleConfig 将 EnemyId 映射到 EnemyTypeId，不假设实例 ID 等于类型 ID |
| 角色状态 | 生命、护盾、中毒、能量及能量上限取自公共快照 |
| 敌人意图 | 使用 EnemyIntent 的类型和数值生成文字 |
| 可操作状态 | 仅本地存活玩家处于 PlayerTurn 且为 activePlayerId 时允许操作 |
| 数据生命期 | 复制展示字段，不跨操作保存公共快照或内容对象的裸引用 |
| 缺失内容 | 显示 ID 或缺失说明，不解引用 nullptr，缺少卡牌定义时禁止使用 |

## 仍需全组确认的边界

1. PlayerConfig 没有当前生命字段。演示控制器仍使用固定的初始生命，不能据此实现冒险中的生命延续。
2. BattleEvents 定义了事件，但 IBattleController 没有事件查询或订阅函数。当前只记录成功操作的 ActionResult 文本，不声称是完整效果日志。
3. 卡牌实例没有动态费用字段；当前费用从 CardDefinition 读取。折扣、升级等需要另行约定。
4. TargetType::Player 没区分自己与队友。单玩家演示把玩家目标限定为自己；正式联机前确认合法目标查询方式。
5. IBattleController 为同步调用。适配器的 version 只是本地 UI 修订号；0.45 秒等待仍是演示，不是网络协议、请求 ID 或快照序号。

没有为了演示补改公共头文件，也没有实现 A 的完整牌堆、角色机制、遗物和中毒规则。无目标牌已有点击确认入口；不支持把无目标牌拖到实体上释放。

## 接入 A 和 B 的实现

用 A 的 IBattleController 实现和 B 的 IBattleContentProvider 实现创建 BattlePresentationSession，并传入实际 BattleConfig 和本地 PlayerId。两者的拥有关系通过 unique_ptr 和 shared_ptr 表达。

同步操作成功后重新读取公共状态。D 的异步消息与状态推送需要扩展适配器的刷新触发方式，不能直接复用演示定时器作为网络同步。公共接口讨论稿调整时，集中修改此适配层及对应测试。

## 验证记录

- Win32 Debug 构建通过，1600 × 900 原型实际运行。
- 独立 C++ 检查通过：公共控制器错误码、非法操作不消耗资源、旧指令、重复实例、护盾、重置、胜负。
- 注入另一套控制器检查通过：首个玩家不是本地玩家、64 位大 ID、不同能量上限、敌人顺序变化、内容缺失、状态替换及失败反馈。
- 窗口操作检查通过：攻击拖到敌人、防御拖到自己、能量不足回手、结束回合和重置。

在 Visual Studio 的开发者命令行，仓库根目录可运行下列独立检查，无需链接 Cocos：

```text
cl /nologo /EHsc /utf-8 /std:c++14 /IClasses Tests\Adventure\PrototypeBattleSessionTests.cpp Classes\UI\BattleUI\PrototypeBattleSession.cpp Classes\UI\BattleUI\DemoBattleController.cpp /Fe:build\prototype-session-tests.exe /Fo:build\
build\prototype-session-tests.exe
```

build 目录由正常 CMake 配置建立。检查使用 /utf-8 读取中文源文件；现有游戏构建仍可能出现公共头文件编码警告 C4819 和旧引擎链接警告，均未导致本次构建失败。
