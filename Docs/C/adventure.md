# C 冒险流程原型

正式章节「山道要塞」使用固定的七层路线图。节点沿虚线连接，从三个山脚入口分支并汇合到首领。林间营火每次可休息、强化一张打击、移除一张指定卡或离开。路线图和营火交互参考 [Slay the Web](https://slaytheweb.cards/)，本项目自行设计路线、图标和界面。以下是早期练习原型的说明。


当前原型已经连接地图、战斗、战后选牌与下一场战斗。它使用 V1.3 公共接口和 C 本地演示控制器；A 的正式规则、B 的正式内容和 D 的入口、通用结算仍需后续联调。

## 体验方式

从 Hello World 点击 C Prototype: Adventure。“重新冒险”会回到初始地图，重置本局生命、卡组、奖励和路线。返回示例或关闭游戏会丢弃本局进度；没有磁盘存档。

1. 选择“花间小径”或“蘑菇树林”。选择后另一条路线不可进入。
2. 使用拖放或点击出牌打赢战斗。失败会进入本局结束页。
3. 普通战斗胜利后进入三选一奖励页。点击“选择并加入卡组”立即加入一张牌，也可以跳过。奖励不会恢复生命。
4. 回到地图，确认剩余生命与卡组数量，点击已解锁的“花园交汇处”。奖励牌进入下一场手牌；同名卡牌可重复加入。
5. 再次完成战斗及奖励后进入“花园尽头”。胜利后显示原型完成页，可重新开始。

最后一个节点是首领位置的占位，当前复用史莱姆和蘑菇精，没有实现正式首领或独立机制。地图固定，奖励候选固定为打击、重击、战术防御，来自临时内容提供类；正式遭遇、卡池及候选生成方式需要与 B 确定。

## 进度由谁保存

RunState 是纯 C++ 模型，保存在场景拥有的唯一对象中。地图、战斗与奖励是同一场景的不同页面，共用这份对象。页面切换不会新建一份玩家数据；重新开始会创建新的 RunState。

| 数据 | 更新时机 |
| --- | --- |
| 玩家生命、上限、角色、完整卡组与遗物 | 开局初始化；战斗结束后复制控制器的 PlayerState |
| 本场临时状态 | 由战斗控制器初始化和结算，地图页面不计算伤害或清理状态 |
| 路线与节点状态 | 进入节点后锁定分支；完成奖励后完成普通节点并解锁后继 |
| 待领取奖励 | 普通战斗胜利后创建；选择或跳过后作废 |
| 冒险胜负 | 失败立即结束；最终节点胜利结束 |

节点状态为 Locked、Available、InProgress、Completed、Skipped。失败节点不会记作已完成。普通战斗胜利后先停在 Reward，处理奖励后才能回地图；最终节点胜利不再发牌。

## 防止重复处理

RunState 只接受当前阶段允许的操作。未结束的战斗不能结算，Reward 阶段不能进入下一节点，一场战斗不能重复进入奖励。每份奖励包含本局编号与节点 ID；再次点击、上一节点的奖励和上一局留下的奖励 ID 都会被拒绝。

目前使用同步控制器和场景定时反馈。重新开始、返回与退出场景时取消未执行的提交。联机时仍需要 D 的请求、战斗身份及快照协议；C 层奖励 ID 不代替网络消息协议。

## 文件与接入位置

| 文件 | 职责 |
| --- | --- |
| Classes/Adventure/RunState.h 和 .cpp | 本局进度、节点与奖励校验、战斗结果接收 |
| Classes/Adventure/DemoAdventure.h 和 .cpp | 固定原创路线、演示遭遇与奖励池 |
| Classes/Scenes/BattlePrototypeScene.h 和 .cpp | 地图、战斗、奖励、临时结束页及交互 |
| Classes/UI/BattleUI/PrototypeBattleSession.h 和 .cpp | 转发战斗操作，复制快照供 RunState 接收 |
| Tests/Adventure/AdventureRunTests.cpp | 两条完整路线、状态延续及流程边界检查 |

接入 A 时替换场景 enterNode 中创建的 DemoBattleController；接入 B 时替换演示内容提供类、遭遇配置和奖励池。BattlePresentationSession::snapshot 返回值副本，RunState 接收后自己保存，不跨战斗保留引擎状态引用。正式 D 入口与结束回调尚未接入。

## 独立检查

在 Visual Studio 开发者命令行、仓库根目录运行，build 目录需要已存在：

```text
cl /nologo /EHsc /utf-8 /std:c++14 /IClasses Tests\Adventure\AdventureRunTests.cpp Classes\Adventure\RunState.cpp Classes\Adventure\DemoAdventure.cpp Classes\UI\BattleUI\PrototypeBattleSession.cpp Classes\UI\BattleUI\DemoBattleController.cpp /Fe:build\adventure-run-tests.exe /Fo:build\
build\adventure-run-tests.exe
```

检查通过：两条分支分别推进三个演示战斗至胜利；生命、奖励牌和遗物进入下一场；跳过奖励；同名奖励保留数量；拒绝跳关、重复战斗通知、重复领奖、旧奖励和其他玩家的战斗结果；失败结束与新局重置。检查实际执行 DemoBattleController 的出牌与回合，不代替 A 的正式引擎验收。

Win32 Debug 构建通过。窗口实测：选择花间小径、拖放出牌获胜后自动打开奖励页，生命为 54；领取重击后地图显示 9 张卡牌，另一分支标为未选择、交汇处解锁；进入交汇处仍为 54 生命，9 张手牌的第二页包含新增重击。
