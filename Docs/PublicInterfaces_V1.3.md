# TowerExpedition 公共接口说明文档

**项目名称：** TowerExpedition（尖塔远征）\
**文档版本：** V1.3（多人合作战斗接口版）\
**适用范围：** A、B、C、D 四个开发模块\
**存放位置：** `Docs/PublicInterfaces.md`

------------------------------------------------------------------------

# 一、文档简介

## 1.1 编写目的

本文档用于说明 TowerExpedition
项目中公共接口的设计、功能和使用方式，统一四个开发模块之间的数据类型、函数调用方式及协作规范。

项目采用面向对象的模块化设计，将游戏划分为战斗规则、战斗内容、冒险系统和联机系统四个模块。各模块通过公共接口进行交互，降低模块之间的耦合程度，支持四名成员并行开发。

## 1.2 接口设计原则

公共接口的设计遵循以下原则：

1.  封装：类的内部数据通过 private 进行保护，通过公共成员函数访问。
2.  组合：通过对象组合组织复杂的数据和功能。
3.  继承与多态：通过抽象基类和纯虚函数规定统一的行为接口。
4.  低耦合：各模块依赖公共接口，不直接依赖其他模块的具体实现。
5.  只读访问：战斗状态由战斗规则模块统一维护，其他模块通过只读接口获取数据。
6.  可扩展性：增加新的卡牌、遗物或敌人时，尽量通过扩展内容定义和具体实现完成，避免修改已有核心逻辑。

## 1.3 公共接口存放位置

所有公共头文件统一存放在：

`Classes/Common/`

------------------------------------------------------------------------

# 二、公共接口文件结构

目前规划的公共接口包含以下九个头文件：

  文件名                     主要职责
  -------------------------- ----------------------------------
  BattleTypes.h              定义基础 ID 类型、枚举及目标引用
  BattleConfig.h             定义战斗初始化配置
  BattleState.h              定义玩家、敌人及整体战斗状态
  ActionResult.h             定义统一的操作结果
  IBattleController.h        定义战斗操作的抽象接口
  BattleEvents.h             定义战斗事件及事件数据
  IBattleContentProvider.h   定义游戏内容提供接口
  EnemyIntent.h              定义敌人的行动类型和行动意图
  IEnemyBehavior.h           定义敌人行为抽象接口

目录结构：

``` text
Classes/
└── Common/
    ├── BattleTypes.h
    ├── BattleConfig.h
    ├── BattleState.h
    ├── ActionResult.h
    ├── IBattleController.h
    ├── BattleEvents.h
    ├── IBattleContentProvider.h
    ├── EnemyIntent.h
    └── IEnemyBehavior.h
```

# 三、BattleTypes.h 基础类型接口

## 3.1 文件职责

BattleTypes.h
用于定义整个项目统一使用的基础数据类型和枚举类型，避免不同模块重复定义相同的数据类型。

## 3.2 基础 ID 类型

  类型             含义
  ---------------- -------------
  PlayerId         玩家 ID
  CharacterId      角色类型 ID
  CardId           卡牌类型 ID
  CardInstanceId   卡牌实例 ID
  EnemyId          敌人实例 ID
  EnemyTypeId      敌人类型 ID
  RelicId          遗物 ID

其中，卡牌类型 ID 与卡牌实例 ID 需要区分。

例如，两张打击牌可以具有相同的 CardId，但必须具有不同的
CardInstanceId，以便准确识别玩家使用的是哪一张卡牌。

## 3.3 枚举类型

### BattlePhase

表示当前战斗阶段。

-   NotStarted：战斗尚未开始。
-   PlayerTurn：玩家回合。
-   EnemyTurn：敌人回合。
-   Finished：战斗结束。

### BattleResultType

表示战斗结果。

-   None：尚无结果。
-   Victory：玩家胜利。
-   Defeat：玩家失败。

### TargetType

表示战斗操作的目标类型。

-   None：无目标。
-   Player：玩家。
-   Enemy：敌人。

## 3.4 TargetRef 类

TargetRef 用于封装目标类型和目标 ID。

主要成员函数：

  函数          作用
  ------------- ----------------------
  getType()     获取目标类型
  getId()       获取目标 ID
  hasTarget()   判断是否存在有效目标

使用示例：

``` cpp
TargetRef target(
    TargetType::Enemy,
    "slime_1"
);
```

表示操作目标为 ID 是 slime_1 的敌人。

------------------------------------------------------------------------

# 四、BattleConfig.h 战斗配置接口

## 4.1 文件职责

BattleConfig.h 用于定义一场战斗开始前所需的初始化信息。

C 和 D 负责根据单机冒险进度或联机房间情况组装战斗配置，A
根据配置创建战斗。

## 4.2 PlayerConfig 类

用于保存玩家在游戏开始时的初始选择。

主要成员：

-   playerId：玩家 ID。
-   characterId：角色类型 ID。
-   relicIds：玩家开始游戏时的初始遗物 ID 列表。

角色的固定初始牌组由 CharacterDefinition 提供，PlayerConfig 不再重复保存
startingDeck。

主要成员函数：

  函数               作用
  ------------------ ------------------
  getPlayerId()      获取玩家 ID
  getCharacterId()   获取角色类型 ID
  getRelicIds()      获取初始遗物列表

## 4.3 EnemyConfig 类

用于保存单个敌人的初始化配置。

主要成员：

-   enemyId：敌人实例 ID。
-   enemyTypeId：敌人类型 ID。

主要成员函数：

-   getEnemyId()：获取敌人实例 ID。
-   getEnemyTypeId()：获取敌人类型 ID。

## 4.4 BattleConfig 类

用于保存单场战斗的初始化配置。

主要成员：

-   enemies：本场战斗的敌人配置。
-   randomSeed：战斗随机数种子。

主要成员函数：

-   getEnemies()：获取敌人配置。
-   getRandomSeed()：获取随机数种子。

玩家状态不再放入 BattleConfig，而是作为 startBattle() 的独立参数传入。

## 4.5 配置使用约定

CharacterDefinition 中保存角色默认属性和固定初始牌组。

PlayerConfig 只保存玩家 ID、选择的角色 ID 和游戏开始时的初始遗物，不保存
startingDeck。

游戏开始时，C 根据 PlayerConfig 中的 characterId，通过
IBattleContentProvider 获取 CharacterDefinition，并使用其中的
startingDeck 初始化玩家完整卡组及 PlayerState。

每场战斗开始时，C 将本场 BattleConfig 与当前玩家状态列表分别传给
startBattle(config, players)。战斗结束后，C 通过 getState().getPlayers()
获取最新玩家状态，并更新 RunState。下一场战斗继续传入更新后的
PlayerState。

A 负责单场战斗状态的维护和战斗规则；C 负责 RunState
及跨战斗流程。具体哪些战斗临时状态在新战斗开始时重置，由 A
按游戏规则实现。

------------------------------------------------------------------------

# 五、BattleState.h 战斗状态接口

## 5.1 文件职责

BattleState.h 用于保存和提供当前战斗状态。

A 负责维护真正的战斗数据，并向 C、D 提供只读状态信息。

## 5.2 CardInstanceState 类

用于描述一张具体的卡牌实例。

主要成员：

-   instanceId：卡牌实例 ID。
-   cardId：卡牌类型 ID。

主要成员函数：

-   getInstanceId()：获取卡牌实例 ID。
-   getCardId()：获取卡牌类型 ID。

## 5.3 PlayerState 类

用于描述玩家当前状态，既包含需要在不同战斗之间延续的玩家数据，也包含本场战斗状态。

主要成员：

  成员          含义
  ------------- --------------------------------------
  playerId      玩家 ID
  characterId   玩家选择的角色 ID
  hp            当前生命值
  maxHp         最大生命值
  shield        当前护盾
  poison        中毒层数
  energy        当前能量
  maxEnergy     最大能量
  deck          玩家当前完整卡组，以 CardId 列表保存
  relics        玩家当前拥有的遗物 ID 列表
  hand          当前手牌，保存 CardInstanceState
  drawPile      抽牌堆，保存 CardInstanceState
  discardPile   弃牌堆，保存 CardInstanceState
  exhaustPile   消耗堆，保存 CardInstanceState

主要成员函数：

通过 getter 获取玩家 ID、角色
ID、生命值、护盾、中毒、能量、完整卡组、遗物，以及手牌、抽牌堆、弃牌堆和消耗堆中的卡牌实例。还可以通过
getDrawPileCount()、getDiscardPileCount() 和 getExhaustPileCount()
获取三个牌堆的数量。

hand、drawPile、discardPile 和 exhaustPile 均使用 CardInstanceState
列表保存实际卡牌实例，而不只是保存数量。CardInstanceState 同时记录
CardInstanceId 和 CardId，因此可以区分同一种卡牌的不同实例。

其中 playerId、characterId、hp、maxHp、deck 和 relics
等信息由游戏流程模块在不同战斗之间保存和传递；shield、poison、energy、hand
及各牌堆内容由 A 按战斗规则管理。具体哪些临时状态在新战斗开始时重置，由
A 按游戏规则实现。

## 5.4 EnemyState 类

用于描述敌人当前战斗状态。

主要成员：

  成员          含义
  ------------- --------------
  enemyId       敌人实例 ID
  enemyTypeId   敌人类型 ID
  hp            当前生命值
  maxHp         最大生命值
  shield        当前护盾
  poison        中毒层数
  intent        当前行动意图

主要成员函数：

-   getEnemyId()：获取敌人实例 ID。
-   getEnemyTypeId()：获取敌人类型 ID。
-   getHp()：获取当前生命值。
-   getMaxHp()：获取最大生命值。
-   getShield()：获取当前护盾。
-   getPoison()：获取中毒层数。
-   getIntent()：获取当前行动意图。

## 5.5 BattleState 类

用于汇总整场战斗的状态。

主要成员：

-   round：当前回合数。
-   activePlayerId：当前行动玩家 ID。
-   phase：当前战斗阶段。
-   players：所有玩家状态。
-   enemies：所有敌人状态。
-   result：战斗结果。

主要成员函数：

-   getRound()：获取当前回合数。
-   getActivePlayerId()：获取当前行动玩家。
-   getPhase()：获取战斗阶段。
-   getPlayers()：获取玩家状态列表。
-   getEnemies()：获取敌人状态列表。
-   getResult()：获取战斗结果。

## 5.6 使用约定

BattleState 采用只读访问方式。

C 通过 BattleState 获取界面需要显示的数据，D 通过 BattleState
获取需要同步的数据。

其他模块不得直接修改 BattleState 内部数据。

战斗状态更新由 A
的战斗引擎负责。对外状态快照的引用不应跨越状态更新长期保存。

联机同步时，D 应根据接收对象过滤隐藏信息，例如其他玩家的手牌。

------------------------------------------------------------------------

# 六、ActionResult.h 操作结果接口

## 6.1 文件职责

ActionResult.h 用于统一战斗操作的执行结果。

所有需要向其他模块返回操作状态的战斗操作，统一使用 ActionResult。

## 6.2 ActionError 枚举

  类型               含义
  ------------------ --------------------
  None               没有错误
  InvalidPlayer      玩家不存在
  NotYourTurn        不是当前玩家的回合
  CardNotFound       卡牌不存在
  CardNotInHand      卡牌不在手牌中
  NotEnoughEnergy    能量不足
  InvalidTarget      目标无效
  BattleNotStarted   战斗尚未开始
  BattleFinished     战斗已经结束

## 6.3 ActionResult 类

主要成员：

-   success：操作是否成功。
-   error：错误类型。
-   message：反馈信息。

主要成员函数：

  函数                      作用
  ------------------------- --------------
  Success(message)          创建成功结果
  Failure(error, message)   创建失败结果
  isSuccess()               判断是否成功
  getError()                获取错误类型
  getMessage()              获取反馈信息

## 6.4 使用示例

玩家能量不足时：

``` cpp
return ActionResult::Failure(
    ActionError::NotEnoughEnergy,
    "Not enough energy!"
);
```

操作成功时：

``` cpp
return ActionResult::Success(
    "Card played successfully."
);
```

C 根据返回结果显示操作反馈，D 可以将操作结果转换为网络消息。

------------------------------------------------------------------------

# 七、IBattleController.h 战斗控制接口

## 7.1 文件职责

IBattleController 是战斗系统对外提供的统一操作接口。startBattle()
接收本场 BattleConfig 和独立传入的玩家状态列表；getState() 返回的
BattleState 通过 getPlayers() 提供当前玩家状态列表。

C 和 D 通过该接口提交战斗操作，不直接访问 A 内部的战斗管理类。

## 7.2 面向对象设计

IBattleController 是抽象基类，通过纯虚函数规定战斗控制器必须提供的行为。

A 编写具体的 BattleEngine 类继承该接口，并实现全部纯虚函数。

这样 C、D 可以依赖抽象接口，而不需要了解战斗引擎的具体实现。

## 7.3 接口函数

  函数            参数                            作用               返回值
  --------------- ------------------------------- ------------------ --------------------
  startBattle()   BattleConfig、玩家状态列表      开始战斗           ActionResult
  playCard()      玩家 ID、CardInstanceId、目标   使用卡牌           ActionResult
  endTurn()       玩家 ID                         结束当前玩家回合   ActionResult
  getState()      无                              获取当前战斗状态   const BattleState&
  isFinished()    无                              判断战斗是否结束   bool

## 7.4 使用示例

``` cpp
ActionResult result = controller.playCard(
    "player_1",
    10001,
    TargetRef(TargetType::Enemy, "slime_1")
);

if (!result.isSuccess())
{
    // 显示错误反馈
}
```

## 7.5 使用约定

-   A 负责实现具体战斗控制器。
-   C 通过控制器提交单机战斗操作。
-   D 在房主端通过控制器提交经过验证的联机操作。
-   所有非法操作必须返回失败结果，不能错误地消耗卡牌或能量。

------------------------------------------------------------------------

# 八、BattleEvents.h 战斗事件接口

## 8.1 文件职责

BattleEvents.h
用于统一描述战斗过程中发生的事件，为卡牌、遗物及战斗规则之间的交互提供依据。

A 负责事件产生、管理和处理机制，B 负责设计具体遗物及其触发条件和效果。

## 8.2 BattleEventType 枚举

  事件                含义
  ------------------- --------------
  BattleStarted       战斗开始
  PlayerTurnStarted   玩家回合开始
  PlayerTurnEnded     玩家回合结束
  EnemyTurnStarted    敌人回合开始
  EnemyTurnEnded      敌人回合结束
  CardPlayed          使用卡牌
  DamageDealt         造成伤害
  ShieldGained        获得护盾
  PoisonApplied       施加中毒
  EnemyDefeated       敌人被击败
  PlayerDefeated      玩家被击败
  BattleEnded         战斗结束

## 8.3 BattleEvent 类

用于封装一次战斗事件的相关信息。

主要成员：

-   type：事件类型。
-   source：事件发起者，类型为 TargetRef，可以表示玩家或敌人。
-   target：事件目标，类型为 TargetRef。
-   cardInstanceId：相关卡牌实例 ID。
-   value：事件数值。

主要成员函数：

-   getType()：获取事件类型。
-   getSource()：获取事件发起者。
-   getTarget()：获取事件目标。
-   getCardInstanceId()：获取卡牌实例 ID。
-   getValue()：获取事件数值。

## 8.4 遗物事件处理规则

第一版采用以下约定：

1.  多个遗物同时满足触发条件时，按照获得遗物的先后顺序执行。
2.  遗物内部包含多个效果时，按照效果列表顺序执行。
3.  遗物效果产生的伤害、护盾等变化不继续触发新的遗物，避免无限循环。
4.  普通战斗事件可以触发符合条件的遗物。
5.  每个遗物必须满足对应事件和具体触发条件，才能执行效果。

具体事件处理由 A 的 BattleEventManager 实现。

------------------------------------------------------------------------

# 九、IBattleContentProvider.h 游戏内容提供接口

## 9.1 文件职责

IBattleContentProvider 用于规定 A 获取 B
所提供的角色、卡牌、遗物和敌人定义的方式。

A 不直接依赖 B 的具体内容类，而是通过统一抽象接口获取内容。

## 9.2 效果定义

### EffectType

用于描述当前支持的效果类型：

-   Damage：造成伤害。
-   GainShield：获得护盾。
-   ApplyPoison：施加中毒。
-   DrawCards：抽取卡牌。
-   GainEnergy：增加能量。
-   Heal：恢复生命。

### EffectDefinition

用于描述一个具体效果。

主要成员：

-   type：效果类型。
-   value：效果数值。
-   targetType：效果目标类型。

主要成员函数：

-   getType()
-   getValue()
-   getTargetType()

## 9.3 CardDefinition 类

用于描述一张卡牌的定义。

主要成员：

-   id：卡牌 ID。
-   name：卡牌名称。
-   cost：能量消耗。
-   targetType：目标类型。
-   effects：卡牌效果列表。

一张卡牌可以组合多个 EffectDefinition。

## 9.4 CharacterDefinition 类

用于描述角色的默认属性。

主要成员：

-   id：角色 ID。
-   name：角色名称。
-   maxHp：最大生命值。
-   maxEnergy：最大能量。
-   startingDeck：默认初始牌组。

## 9.5 EnemyDefinition 类

用于描述敌人的基础定义。

主要成员：

-   id：敌人类型 ID。
-   name：敌人名称。
-   maxHp：最大生命值。
-   initialIntent：敌人的初始行动意图，类型为 EnemyIntent。

## 9.6 RelicDefinition 类

用于描述遗物的定义。

主要成员：

-   id：遗物 ID。
-   name：遗物名称。
-   triggerEvent：触发事件。
-   effects：遗物效果列表。

## 9.7 IBattleContentProvider 抽象接口

B 负责实现具体的内容提供类。

主要函数：

  函数                  作用
  --------------------- --------------------------
  findCard()            根据 ID 获取卡牌定义
  findCharacter()       根据 ID 获取角色定义
  findEnemy()           根据 ID 获取敌人定义
  findRelic()           根据 ID 获取遗物定义
  findEnemyBehavior()   根据敌人类型获取行为策略

查找成功时返回对应内容对象的只读指针，查找失败时返回 nullptr。

内容对象由 B 的内容管理类负责管理生命周期。

------------------------------------------------------------------------

# 十、EnemyIntent.h 敌人行动意图接口

## 10.1 文件职责

EnemyIntent.h
用于描述敌人当前准备执行的行动，包括行动类型、行动数值以及行动目标。

项目采用多人合作战斗设计，因此敌人的一次行动可以指定一名玩家，也可以指定多名玩家作为目标。

## 10.2 EnemyActionType 枚举

  类型          含义
  ------------- ----------
  Attack        攻击
  Defend        防御
  ApplyPoison   施加中毒

## 10.3 EnemyIntent 类

主要成员：

  成员      含义
  --------- ------------------------------------------------------------
  type      敌人行动类型
  value     行动数值，例如伤害值、护盾值或中毒层数
  targets   行动目标列表，元素类型为 TargetRef，可以包含一个或多个目标

主要成员函数：

  函数           作用
  -------------- ----------------------
  getType()      获取行动类型
  getValue()     获取行动数值
  getTargets()   获取所有行动目标
  hasTargets()   判断是否存在行动目标

`targets` 使用 `std::vector<TargetRef>`
保存目标。单体行动通常包含一个目标；群体行动可以包含多个玩家目标。对于不需要指定外部目标的行动，目标列表可以为空；如果防御等行动需要明确指定敌人自身，则可以将该敌人作为目标。

单体攻击示例：

``` cpp
EnemyIntent intent(
    EnemyActionType::Attack,
    8,
    {
        TargetRef(TargetType::Player, "player_1")
    }
);
```

群体攻击示例：

``` cpp
EnemyIntent intent(
    EnemyActionType::Attack,
    8,
    {
        TargetRef(TargetType::Player, "player_1"),
        TargetRef(TargetType::Player, "player_2")
    }
);
```

以上示例表示敌人分别对两个玩家造成 8 点伤害。具体伤害结算由 A
的战斗规则模块执行。

## 10.4 与 EnemyState 的关系

EnemyState 通过 enemyId 区分战斗中的敌人实例，通过 enemyTypeId
标识敌人所属类型，并通过组合 EnemyIntent 保存敌人当前的行动意图。

C 通过 EnemyState
获取当前意图并显示在战斗界面中。若玩家操作可能改变敌人意图，A
应重新计算意图并更新 EnemyState；C 应在敌人实际执行新意图之前刷新显示。

对于群体行动，A 根据 `getTargets()`
返回的目标列表逐个验证和结算目标。建议对每个实际受影响的目标分别产生对应的
BattleEvent，便于处理伤害、遗物触发、战斗日志和状态同步。

A 负责根据意图执行对应的战斗规则。

------------------------------------------------------------------------

# 十一、IEnemyBehavior.h 敌人行为接口

## 11.1 文件职责

IEnemyBehavior.h 用于定义敌人行动策略的统一抽象接口。

不同敌人可以根据自身规则、敌人自身状态以及所有合作玩家的当前战斗状态，选择不同的行动意图。

B 负责实现不同敌人的具体行为策略，A
通过统一接口调用这些策略，获取敌人下一步的行动意图。

## 11.2 EnemyContext 类

EnemyContext
用于封装敌人选择行动意图时所需的上下文信息。多人合作模式下，敌人行为策略需要能够查看所有玩家的战斗状态，而不是只查看单个玩家的生命值和护盾。

当前包含：

  成员             含义
  ---------------- -----------------------------
  enemyId          当前敌人的实例 ID
  currentHp        敌人当前生命值
  maxHp            敌人最大生命值
  shield           敌人当前护盾
  poison           敌人当前中毒层数
  currentRound     当前回合数
  activePlayerId   当前行动玩家 ID
  players          所有玩家的 PlayerState 列表

`players` 使用 `std::vector<PlayerState>` 保存玩家状态。这里直接复用
BattleState.h 中已经定义的 PlayerState，不另外定义
PlayerCombatContext，避免重复维护玩家状态字段。

EnemyContext 的构造函数接收
`const std::vector<PlayerState>&`，并将其复制到自身的 `players`
成员中。因此，行为策略通过 `getPlayers()`
获得的是上下文内部的只读状态副本，不会通过该接口修改 BattleState
中的玩家状态。

主要成员函数通过 getter 提供只读访问：

-   `getEnemyId()`：获取敌人实例 ID。
-   `getCurrentHp()`：获取敌人当前生命值。
-   `getMaxHp()`：获取敌人最大生命值。
-   `getShield()`：获取敌人当前护盾。
-   `getPoison()`：获取敌人当前中毒层数。
-   `getCurrentRound()`：获取当前回合数。
-   `getActivePlayerId()`：获取当前行动玩家 ID。
-   `getPlayers()`：获取所有玩家的只读状态列表。

A 在调用 `selectIntent()` 前，根据当前战斗状态构造
EnemyContext。该上下文只向敌人行为策略提供决策所需的信息，不允许行为策略直接修改
BattleState。

例如，具体敌人行为可以遍历
`context.getPlayers()`，根据玩家生命值、护盾或中毒状态选择攻击目标；也可以通过
`getActivePlayerId()` 判断当前行动玩家。

## 11.3 IEnemyBehavior 抽象接口

IEnemyBehavior
是敌人行为策略的抽象基类，通过纯虚函数规定不同敌人必须实现的行为。

提供纯虚函数：

``` cpp
virtual EnemyIntent selectIntent(
    const EnemyContext& context
) const = 0;
```

B 负责实现不同敌人的具体行为策略。

例如：

-   GoblinBehavior：普通敌人之一，根据自身生命值或玩家状态决定攻击或防御。
-   SlimeBehavior：另一种普通敌人，采用史莱姆自己的行动规则。
-   BossBehavior：首领行为策略，可以根据所有玩家的状态选择单体攻击、群体攻击或其他行动。

项目至少实现两种普通敌人和一种首领。至少一种敌人（例如
BossBehavior）应根据战斗状态变化改变行动意图，而不是始终返回固定意图。

## 11.4 面向对象设计

不同敌人的行为类继承 IEnemyBehavior，并实现 selectIntent()。

A 不需要了解具体敌人的内部判断逻辑，只需要通过统一接口调用
selectIntent()，获取敌人当前应采取的行动意图。

这里主要体现了面向对象中的继承和多态：

-   继承：不同敌人的行为类继承 IEnemyBehavior。
-   多态：不同敌人可以实现不同的 selectIntent()，但 A
    使用相同的接口进行调用。
-   封装：每种敌人的具体行动判断规则封装在自己的行为类中。
-   组合：EnemyContext
    组合保存玩家状态列表，为行为策略提供多人合作战斗所需的信息。

## 11.5 与 EnemyDefinition 和 EnemyState 的关系

EnemyDefinition 用于保存敌人的基础定义及初始行动意图，EnemyState
用于保存敌人在战斗过程中的当前状态及当前行动意图。

敌人创建时，A 可以先使用 EnemyDefinition 中的 initialIntent
作为默认初始意图；随后根据初始战斗状态构造 EnemyContext，并调用对应的
IEnemyBehavior 计算实际应使用的意图。最终保存到 EnemyState
中的意图应与界面展示及后续实际执行保持一致。

在战斗过程中，A 根据当前战斗状态构造 EnemyContext，调用对应的
IEnemyBehavior 对象，通过 selectIntent() 获取新的 EnemyIntent，并更新
EnemyState 中的当前行动意图。当玩家操作改变了影响敌人行为判断的状态时，A
应在敌人实际执行行动前重新判断意图；如果意图发生变化，应先更新
EnemyState，再通知 C 刷新界面。

对于多人合作战斗，A 构造 EnemyContext
时应传入当前战斗中的所有玩家状态，以及当前行动玩家 ID。B
编写的行为策略可以据此选择单个玩家或多个玩家作为行动目标。具体的行动效果和目标合法性检查由
A 的战斗规则模块负责执行。

因此，三个类的职责分别为：

  类                主要职责
  ----------------- --------------------------------
  EnemyDefinition   定义敌人基础属性和初始行动意图
  IEnemyBehavior    规定敌人选择行动意图的统一接口
  EnemyState        保存敌人当前状态和当前行动意图

------------------------------------------------------------------------

# 十二、四个模块之间的协作关系

## 12.1 A：战斗规则模块

A 负责：

-   实现 IBattleController。
-   实现战斗初始化、回合管理和出牌逻辑。
-   管理玩家、敌人和牌堆状态。
-   在构造 EnemyContext 时提供所有合作玩家的当前状态，并负责验证和执行
    EnemyIntent 中的一个或多个目标。
-   执行卡牌效果及遗物效果。
-   产生和处理战斗事件。
-   调用敌人行为接口，更新敌人行动意图。
-   判断战斗胜负并提供状态快照。

## 12.2 B：战斗内容模块

B 负责：

-   定义角色、卡牌、遗物和敌人。
-   实现 IBattleContentProvider。
-   提供具体内容定义。
-   实现不同敌人的行为策略。
-   与 A 共同确定效果接口和事件规则。

## 12.3 C：冒险与战斗界面模块

C 负责：

-   管理冒险进度和 RunState。
-   组装 BattleConfig。
-   通过 IBattleController 提交战斗操作。
-   通过 BattleState 获取战斗状态。
-   显示玩家状态、敌人状态、卡牌和行动意图；当玩家操作导致敌人意图变化时，在敌人实际执行前刷新显示。
-   根据 ActionResult 提供操作反馈。
-   处理战斗奖励和下一场战斗。

## 12.4 D：联机与入口界面模块

D 负责：

-   管理 TCP 通信和房间。
-   处理玩家操作消息。
-   房主通过 IBattleController 提交战斗操作。
-   获取战斗状态并进行网络同步。
-   根据玩家身份过滤隐藏信息。
-   将 ActionResult 返回给相应客户端。
-   显示联机战斗结算。

------------------------------------------------------------------------

# 十三、公共接口修改规范

# 十三、接口调用关系与成员分工

## 13.1 公共接口的实现与调用关系

公共接口由四个开发模块共同使用，但不同接口的实现者和调用者有所区别。

其中，接口实现者负责提供具体功能，接口调用者通过统一接口使用这些功能，而不需要了解内部实现细节。

九个公共接口的实现与调用关系如下：

  ------------------------------------------------------------------------------------------------
  公共接口                   主要实现者              主要调用者   主要用途
  -------------------------- ----------------------- ------------ --------------------------------
  BattleTypes.h              A、B、C、D 共同使用     A、B、C、D   统一基础数据类型和枚举定义

  BattleConfig.h             A 负责定义和读取，C、D  A、C、D      提供战斗初始化配置
                             负责组装                             

  BattleState.h              A                       C、D         提供当前战斗状态

  ActionResult.h             A 负责创建和返回结果    C、D         反馈战斗操作结果

  IBattleController.h        A                       C、D         提供统一的战斗操作接口

  BattleEvents.h             A 负责事件产生和处理，B A            管理战斗事件及遗物触发
                             参与事件规则设计                     

  IBattleContentProvider.h   B                       A            提供角色、卡牌、遗物和敌人定义

  EnemyIntent.h              A、B 共同确定           A、B、C、D   描述敌人的行动意图

  IEnemyBehavior.h           A、B 共同确定接口，B    A            提供敌人行动策略
                             实现具体行为类                       
  ------------------------------------------------------------------------------------------------

说明：

1.  BattleTypes.h、EnemyIntent.h
    中定义的公共类型由各模块根据需要使用，不需要单独实现具体功能。
2.  BattleConfig.h 由 C 或 D 根据当前游戏情况组装，A
    根据配置初始化战斗。
3.  BattleState.h 和 ActionResult.h 主要由 A
    负责生成和维护，其他模块通过 getter 或返回值获取相关信息。
4.  IBattleController.h 和 IBattleContentProvider.h
    均采用抽象接口设计，具体实现由对应模块完成。
5.  IEnemyBehavior.h 由 A、B 共同确定接口规范，B
    编写具体敌人的行为策略，A 负责调用。

## 13.2 A：战斗规则模块的接口使用方式

A 负责战斗核心逻辑，是战斗系统的主要实现者。

主要工作包括战斗初始化、回合管理、卡牌使用、伤害计算、效果结算、遗物触发及敌人行动管理。

A 主要使用以下公共接口：

### （1）IBattleController.h

A 负责实现 IBattleController 抽象接口，具体实现类为 BattleEngine。

需要实现的函数包括：

-   startBattle()：根据 BattleConfig 和传入的玩家状态列表初始化战斗。
-   playCard()：处理玩家使用卡牌的操作。
-   endTurn()：处理当前玩家结束回合的操作。
-   getState()：获取当前战斗状态；通过 getState().getPlayers()
    获取玩家状态列表。
-   isFinished()：判断战斗是否结束。

C 和 D 通过该接口调用战斗功能，A 负责具体实现。

### （2）IBattleContentProvider.h

A 通过 IBattleContentProvider 获取 B 提供的游戏内容。

主要调用：

-   findCard()：获取卡牌定义。
-   findCharacter()：获取角色定义。
-   findEnemy()：获取敌人定义。
-   findRelic()：获取遗物定义。
-   findEnemyBehavior()：获取敌人行为策略。

A 根据获取到的内容执行对应的战斗规则，不直接依赖 B 的具体内容类。

### （3）IEnemyBehavior.h

A 通过 IEnemyBehavior 调用不同敌人的行动策略。

主要调用：

-   selectIntent()：根据敌人当前状态选择行动意图。

A 获取 EnemyIntent 后，更新 EnemyState
中的当前行动意图，并根据行动类型执行对应的战斗效果。

### （4）BattleEvents.h

A 负责产生和处理战斗事件。

例如：

-   战斗开始时产生 BattleStarted 事件。
-   玩家使用卡牌时产生 CardPlayed 事件。
-   玩家结束回合时产生 PlayerTurnEnded 事件。
-   造成伤害时产生 DamageDealt 事件。

A 根据事件类型和遗物触发条件判断是否执行对应遗物效果。

### （5）BattleConfig.h

A 通过 BattleConfig 获取本场敌人配置和随机数种子；玩家状态通过
startBattle() 的 players 参数单独传入。A
根据玩家状态和战斗配置创建本场战斗对象。

### （6）BattleState.h

A 负责维护真实的战斗数据，并生成对外提供的只读战斗状态。

当玩家生命值、护盾、能量、手牌或敌人行动意图发生变化时，A
更新对应的内部状态。

### （7）ActionResult.h

A 在执行战斗操作后，通过 ActionResult 返回操作结果。

例如，玩家能量不足时返回 NotEnoughEnergy，卡牌使用成功时返回成功结果。

## 13.3 B：战斗内容模块的接口使用方式

B 负责定义和管理游戏中的角色、卡牌、效果、遗物及敌人。

B 主要通过实现公共抽象接口，为 A 提供具体的游戏内容和敌人行为策略。

### （1）IBattleContentProvider.h

B 负责实现 IBattleContentProvider 抽象接口。

具体实现类可以命名为 GameContentProvider。

主要实现以下函数：

-   findCard()：根据卡牌 ID 查找卡牌定义。
-   findCharacter()：根据角色 ID 查找角色定义。
-   findEnemy()：根据敌人类型 ID 查找敌人定义。
-   findRelic()：根据遗物 ID 查找遗物定义。
-   findEnemyBehavior()：根据敌人类型 ID 查找对应的行为策略。

B
负责管理内容对象的生命周期，查找成功时返回对应对象的只读指针，查找失败时返回
nullptr。

### （2）IEnemyBehavior.h

B 负责实现不同敌人的具体行为类。

例如：

-   GoblinBehavior：实现哥布林的行动策略。
-   SlimeBehavior：实现史莱姆的行动策略。
-   BossBehavior：实现首领的行动策略。

各行为类继承 IEnemyBehavior，并重写 selectIntent()。

不同敌人可以根据自身生命值、护盾、中毒状态、当前回合数以及玩家生命值和护盾等战斗条件选择不同的行动意图。至少应提供两种普通敌人和一种首领的具体行为策略；至少一种敌人应能根据战斗状态变化改变行动意图。

### （3）BattleEvents.h

B 根据 BattleEvent 和 BattleEventType 的定义设计遗物触发规则。

例如：

-   守护徽章：在战斗开始时触发。
-   荆棘之戒：玩家打出防御牌时触发。
-   剧毒护符：玩家回合结束时触发。

B 负责定义遗物的触发事件及效果，A 负责判断触发条件并执行效果。

### （4）EnemyIntent.h

B 在定义敌人行为时使用
EnemyIntent，返回敌人当前应该采取的行动类型和行动数值。

例如，哥布林可以返回攻击意图，也可以在生命值较低时返回防御意图。

## 13.4 C：冒险与战斗界面模块的接口使用方式

C 负责地图系统、冒险流程、玩家冒险进度管理及战斗界面交互。

C 主要通过公共接口与 A 的战斗规则模块进行交互。

### （1）BattleConfig.h

C 负责管理 RunState 和跨战斗玩家进度。游戏开始时，C 创建
PlayerConfig，记录玩家 ID、角色 ID 和初始遗物；角色固定初始牌组由
CharacterDefinition 提供。

每场战斗开始时，C 根据当前进度组装
BattleConfig（敌人配置和随机种子），并将当前 PlayerState
列表作为独立参数传给 startBattle(config, players)。战斗结束后，C 通过
controller.getState().getPlayers() 获取最新玩家状态并更新 RunState。

### （2）IBattleController.h

C 通过 IBattleController 提交玩家的战斗操作。

主要调用：

-   startBattle(config,
    players)：传入本场战斗配置和当前玩家状态列表，开始战斗。
-   playCard()：玩家使用卡牌。
-   endTurn()：玩家结束回合。
-   getState()：获取当前战斗状态；通过 getState().getPlayers()
    获取玩家状态列表。
-   isFinished()：判断战斗是否结束。

C 不直接修改战斗数据，而是通过统一接口提交操作。

### （3）BattleState.h

C 通过 BattleState 获取界面显示所需的数据。

例如：

-   玩家生命值、护盾和能量。
-   玩家当前手牌。
-   抽牌堆、弃牌堆和消耗堆数量。
-   敌人生命值、护盾和中毒层数。
-   敌人当前行动意图。
-   当前回合及战斗结果。

C 根据获取的数据更新战斗界面。

### （4）ActionResult.h

C 根据 ActionResult 判断玩家操作是否成功。

如果操作失败，则根据错误类型和反馈信息向玩家显示提示。

例如，玩家能量不足时显示相应的操作反馈。

### （5）EnemyIntent.h

C 通过 EnemyState 获取
EnemyIntent，并根据行动类型和数值显示敌人的行动预告。玩家操作导致敌人意图变化时，C
应读取更新后的 BattleState
并及时刷新界面，确保行动预告与随后实际执行的行动一致。

例如，敌人准备造成 8 点伤害时，在界面上显示攻击图标和伤害数值。

## 13.5 D：联机与入口界面模块的接口使用方式

D 负责 TCP 通信、房间管理、网络消息处理、主菜单及联机战斗协调。

D 主要通过公共接口与 A 的战斗规则模块进行交互。

### （1）BattleConfig.h

D 根据联机房间中的玩家和敌人信息组装 BattleConfig。

例如，房间中的玩家全部准备完成后，由负责启动战斗的一端组织战斗配置，并交给
A 初始化战斗。

### （2）IBattleController.h

D 通过 IBattleController 提交经过网络验证的玩家操作。

主要调用：

-   startBattle()：启动联机战斗。
-   playCard()：提交玩家出牌操作。
-   endTurn()：提交玩家结束回合操作。
-   getState()：获取当前战斗状态；通过 getState().getPlayers()
    获取玩家状态列表。
-   isFinished()：判断战斗是否结束。

具体由哪一端负责调用战斗控制器，需要按照最终确定的联机架构执行。

### （3）BattleState.h

D 通过 BattleState 获取当前战斗状态，并将需要同步的数据转换为网络消息。

同步时需要根据玩家身份和权限过滤隐藏信息，避免将不应公开的手牌等数据发送给其他玩家。

### （4）ActionResult.h

D 根据 ActionResult 将战斗操作结果转换为网络消息，返回给对应客户端。

例如，玩家提交出牌请求后，服务器验证并执行操作，再将成功或失败结果发送给相应客户端。

### （5）EnemyIntent.h

D
需要将敌人当前行动意图转换为网络同步数据，确保不同客户端显示的敌人行动预告一致。

------------------------------------------------------------------------

## 13.6 典型接口调用流程

### （1）战斗初始化流程

1.  游戏开始时，C 根据玩家选择创建 PlayerConfig，其中包含
    playerId、characterId 和初始遗物 ID。
2.  A 或负责初始化的流程根据 characterId 通过 IBattleContentProvider
    获取 CharacterDefinition，并读取角色属性和 startingDeck，创建初始
    PlayerState。
3.  C 或 D 根据本场战斗安排创建 EnemyConfig，并组合为
    BattleConfig；BattleConfig 不包含玩家列表。
4.  C 或 D 调用 startBattle(config, players)，分别传入 BattleConfig
    和当前玩家状态列表。
5.  A 根据传入的 PlayerState 及本场配置初始化战斗，并通过
    IBattleContentProvider 获取敌人、卡牌和遗物定义。
6.  A 生成 BattleState，供 C、D 获取。
7.  战斗结束后，C 通过 getState().getPlayers() 获取最新玩家状态并更新
    RunState；开始下一场战斗时，将更新后的玩家状态再次传入
    startBattle()。

### （2）玩家出牌流程

1.  C 接收玩家的出牌操作。
2.  C 通过 IBattleController 调用 playCard()。
3.  A 检查玩家回合、卡牌是否存在、能量是否足够以及目标是否合法。
4.  A 通过 IBattleContentProvider 获取卡牌定义。
5.  A 执行卡牌效果，并根据规则产生相应的 BattleEvent。
6.  A 检查是否有遗物满足触发条件，并执行对应效果。
7.  A 更新战斗状态。
8.  A 返回 ActionResult。
9.  C 根据操作结果显示反馈，并通过 BattleState 更新界面。

### （3）敌人行动意图与执行流程

1.  A 在需要确定敌人意图时，通过 IBattleContentProvider 的
    findEnemyBehavior() 获取对应的行为策略。
2.  A 根据当前战斗状态创建
    EnemyContext，传入敌人生命值、护盾、中毒状态、当前回合数以及玩家生命值和护盾等信息。
3.  A 调用 IEnemyBehavior 的 selectIntent()。
4.  B 实现的具体行为类根据规则返回 EnemyIntent。
5.  A 将返回的 EnemyIntent 保存到 EnemyState。
6.  C 通过 BattleState
    获取当前意图，并在界面上显示敌人的下一步行动及其关键数值或效果。
7.  如果玩家在本回合的操作改变了影响敌人行为判断的状态，A 应重新构造
    EnemyContext 并重新调用 selectIntent()。如果意图发生变化，A 先更新
    EnemyState，再使 C 在敌人实际行动前刷新界面。
8.  敌人行动阶段，A 执行 EnemyState
    中当前已确定并展示的意图，保证实际执行内容与玩家看到的预告一致。
9.  A 更新战斗状态，并判断战斗是否结束。

说明：不应每帧无条件重新计算意图。应在相关战斗状态发生变化时重新判断；实际执行时使用已经确定并展示的意图，避免显示内容与执行结果不一致。

### （4）遗物触发流程

1.  A 在战斗过程中产生 BattleEvent。
2.  A 的事件处理机制接收该事件。
3.  根据事件类型查找可能触发的遗物。
4.  按照玩家获得遗物的先后顺序检查触发条件。
5.  满足条件的遗物按照其效果列表顺序执行。
6.  更新战斗状态。
7.  遗物效果产生的状态变化不继续触发新的遗物，避免出现无限触发循环。
8.  将最终战斗状态提供给 C、D。

------------------------------------------------------------------------

## 13.7 接口调用与修改规范

为了保证四个模块能够独立开发并正常协作，公共接口的使用和修改需要遵循以下规范：

1.  各成员应优先通过公共接口与其他模块交互，不直接调用其他模块的内部实现类。
2.  公共接口的实现者负责保证接口功能符合约定。
3.  公共接口的调用者应按照规定的参数类型和返回值使用接口。
4.  不得在不同模块中重复定义已有的公共数据类型。
5.  修改公共类的成员、函数签名或枚举类型前，需要与相关成员协商。
6.  修改接口后，应同步更新 PublicInterfaces.md，保证文档与代码一致。
7.  修改后的接口应经过相关模块的编译和功能测试。
8.  公共接口由指定负责人统一维护。经团队确认的公共接口修改可以由负责人直接提交到
    develop；各成员的独立功能开发在各自 feature 分支进行，完成后通过
    Pull Request 合并到 develop。

------------------------------------------------------------------------

## 13.8 接口实现与调用关系总结

  -----------------------------------------------------------------------------------------------------------------------------------------------
  成员   主要实现内容                                                   主要调用内容
  ------ -------------------------------------------------------------- -------------------------------------------------------------------------
  A      IBattleController、战斗状态维护、事件处理及战斗规则            IBattleContentProvider、IEnemyBehavior

  B      IBattleContentProvider、具体敌人行为类、角色及卡牌等内容定义   BattleTypes、BattleEvents、EnemyIntent 等公共类型

  C      冒险流程、界面及战斗交互                                       IBattleController、BattleConfig、BattleState、ActionResult、EnemyIntent

  D      网络通信、房间管理及消息处理                                   IBattleController、BattleConfig、BattleState、ActionResult、EnemyIntent
  -----------------------------------------------------------------------------------------------------------------------------------------------

通过上述设计，四个模块能够在统一的公共接口约定下独立开发。

A 负责战斗规则的实现，B 负责游戏内容的提供，C 负责冒险流程和界面交互，D
负责联机通信和战斗同步。

各模块通过抽象接口和统一数据类型进行协作，降低模块间的耦合程度，提高项目的可维护性和可扩展性。

------------------------------------------------------------------------

# 附：V1.2 本次接口同步说明

本次更新以九个公共头文件的最新约定为准，主要同步以下内容：

1.  PlayerState 的 hand、drawPile、discardPile 和 exhaustPile 均保存
    CardInstanceState 列表；牌堆数量通过对应 getter 获取。
2.  EnemyState 增加 enemyTypeId，用于区分敌人实例 ID 和敌人类型 ID。
3.  EnemyContext
    增加敌人自身状态、当前回合数及玩家状态信息，供敌人行为策略选择行动意图。
4.  IBattleController::startBattle(config, players) 保持不变。players
    是当前玩家状态列表，用于跨关卡延续玩家状态；playCard() 使用
    CardInstanceId 标识具体卡牌实例。
5.  当玩家操作改变了敌人行为判断所依赖的状态时，战斗核心应在敌人行动实际执行前重新计算意图、更新
    EnemyState，并使界面显示最新意图。敌人实际执行时应使用已确定并展示的意图。

# 十四、版本说明

  ----------------------------------------------------------------------------------
  版本   修改内容                                                         状态
  ------ ---------------------------------------------------------------- ----------
  V1.0   初步确定九个公共头文件及其职责                                   讨论稿

  V1.1   更新玩家状态跨战斗传递、BattleConfig、PlayerState、BattleEvent   历史版本
         和 EnemyDefinition 等接口说明，并同步协作规范                    

  V1.2   更新 PlayerState 卡牌堆数据结构、EnemyState 敌人类型 ID、 更新   接口版
         EnemyContext 战斗上下文及敌人意图动态更新流程                    
  ----------------------------------------------------------------------------------

正式冻结接口后，应更新版本说明，并以 Git 提交记录作为接口变更依据。

------------------------------------------------------------------------

**TowerExpedition Team**

公共接口由四个模块共同使用和维护。
