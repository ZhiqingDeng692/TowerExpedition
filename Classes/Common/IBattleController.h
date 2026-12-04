
#pragma once

#include <vector>

#include "BattleConfig.h"
#include "BattleState.h"
#include "ActionResult.h"


// ==================== 战斗控制器抽象接口 ====================

class IBattleController
{
public:

    // 虚析构函数
    virtual ~IBattleController() = default;


    // 开始一场战斗
    virtual ActionResult startBattle(
        const BattleConfig& config,
        const std::vector<PlayerState>& players
    ) = 0;


    // 使用卡牌
    virtual ActionResult playCard(
        const PlayerId& playerId,
        CardInstanceId cardInstanceId,
        const TargetRef& target
    ) = 0;


    // 结束当前玩家回合
    virtual ActionResult endTurn(
        const PlayerId& playerId
    ) = 0;


    // 获取当前战斗状态
    virtual const BattleState& getState() const = 0;

    // 获取当前玩家状态
    virtual const std::vector<PlayerState>&
        getPlayerStates() const = 0;

    // 判断战斗是否结束
    virtual bool isFinished() const = 0;
};
