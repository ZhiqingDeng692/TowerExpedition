
#pragma once

#include <vector>

#include "BattleTypes.h"
#include "BattleState.h"
#include "EnemyIntent.h"


// ==================== 敌人行为上下文 ====================

class EnemyContext
{
private:
    // 敌人基本信息
    EnemyId enemyId;

    // 敌人自身状态
    int currentHp;
    int maxHp;
    int shield;
    int poison;

    // 战斗状态
    int currentRound;

    // 当前行动的玩家 ID
    PlayerId activePlayerId;

    // 所有玩家的战斗状态
    std::vector<PlayerState> players;

public:

    // 构造函数
    EnemyContext(
        const EnemyId& enemyId,
        int currentHp,
        int maxHp,
        int shield,
        int poison,
        int currentRound,
        const PlayerId& activePlayerId,
        const std::vector<PlayerState>& players
    )
        : enemyId(enemyId),
        currentHp(currentHp),
        maxHp(maxHp),
        shield(shield),
        poison(poison),
        currentRound(currentRound),
        activePlayerId(activePlayerId),
        players(players)
    {
    }

    // 获取敌人实例 ID
    const EnemyId& getEnemyId() const
    {
        return enemyId;
    }

    // 获取敌人当前生命值
    int getCurrentHp() const
    {
        return currentHp;
    }

    // 获取敌人最大生命值
    int getMaxHp() const
    {
        return maxHp;
    }

    // 获取敌人当前护盾
    int getShield() const
    {
        return shield;
    }

    // 获取敌人中毒层数
    int getPoison() const
    {
        return poison;
    }

    // 获取当前回合数
    int getCurrentRound() const
    {
        return currentRound;
    }

    // 获取当前行动玩家 ID
    const PlayerId& getActivePlayerId() const
    {
        return activePlayerId;
    }

    // 获取所有玩家的战斗状态
    const std::vector<PlayerState>& getPlayers() const
    {
        return players;
    }
};


// ==================== 敌人行为抽象接口 ====================

class IEnemyBehavior
{
public:

    // 虚析构函数
    virtual ~IEnemyBehavior() = default;

    // 根据当前战斗状态选择敌人的下一步行动意图
    virtual EnemyIntent selectIntent(
        const EnemyContext& context
    ) const = 0;
};
