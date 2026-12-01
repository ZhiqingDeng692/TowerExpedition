
#pragma once

#include "EnemyIntent.h"


// ==================== 敌人行为上下文 ====================

class EnemyContext
{
private:
    // 敌人自身状态
    int currentHp;
    int maxHp;
    int shield;
    int poison;

    // 战斗状态
    int currentRound;

    // 玩家状态
    int playerHp;
    int playerMaxHp;
    int playerShield;

public:

    // 构造函数
    EnemyContext(
        int currentHp,
        int maxHp,
        int shield,
        int poison,
        int currentRound,
        int playerHp,
        int playerMaxHp,
        int playerShield
    )
        : currentHp(currentHp),
        maxHp(maxHp),
        shield(shield),
        poison(poison),
        currentRound(currentRound),
        playerHp(playerHp),
        playerMaxHp(playerMaxHp),
        playerShield(playerShield)
    {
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

    // 获取敌人护盾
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

    // 获取玩家当前生命值
    int getPlayerHp() const
    {
        return playerHp;
    }

    // 获取玩家最大生命值
    int getPlayerMaxHp() const
    {
        return playerMaxHp;
    }

    // 获取玩家当前护盾
    int getPlayerShield() const
    {
        return playerShield;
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
