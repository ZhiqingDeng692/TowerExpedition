
#pragma once

#include <vector>

#include "../Common/IBattleController.h"
#include "../Common/IBattleContentProvider.h"
#include "TurnManager.h"


// 战斗引擎：战斗规则模块的统一入口
class BattleEngine : public IBattleController
{
public:

    // 构造函数
    explicit BattleEngine(
        const IBattleContentProvider& contentProvider
    );

    // 开始战斗
    ActionResult startBattle(
        const BattleConfig& config,
        const std::vector<PlayerState>& players
    ) override;

    // 使用卡牌
    ActionResult playCard(
        const PlayerId& playerId,
        CardInstanceId cardInstanceId,
        const TargetRef& target
    ) override;

    // 结束当前玩家回合
    ActionResult endTurn(
        const PlayerId& playerId
    ) override;

    // 获取当前战斗状态
    const BattleState& getState() const override;

    // 判断战斗是否结束
    bool isFinished() const override;


private:

    // B 提供的游戏内容
    const IBattleContentProvider& contentProvider_;

    // 当前战斗状态快照
    BattleState state_;

    // 是否已经开始战斗
    bool battleStarted_;

    // 回合管理器
    TurnManager turnManager_;


    // 寻找当前生命值最低的存活玩家
    int findLowestHpPlayer(
        const std::vector<PlayerState>& players
    ) const;


    // 执行单个敌人的行动
    void executeEnemyAction(
        EnemyState& enemy,
        std::vector<PlayerState>& players
    );


    // 执行整个敌人阶段
    ActionResult executeEnemyTurn();


    // 判断当前战斗结果
    BattleResultType checkBattleResult(
        const std::vector<PlayerState>& players,
        const std::vector<EnemyState>& enemies
    ) const;


    // 开始下一轮战斗
    void beginNextRound(
        std::vector<PlayerState>& players,
        std::vector<EnemyState>& enemies
    );
};
