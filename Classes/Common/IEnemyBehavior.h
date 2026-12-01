
#pragma once

#include "EnemyIntent.h"
#include "BattleState.h"

// 敌人行为上下文
class EnemyContext
{
private:
    int currentHp;
    int maxHp;

public:
    EnemyContext(int currentHp, int maxHp)
        : currentHp(currentHp), maxHp(maxHp)
    {
    }

    int getCurrentHp() const
    {
        return currentHp;
    }

    int getMaxHp() const
    {
        return maxHp;
    }
};


// 敌人行为抽象接口
class IEnemyBehavior
{
public:
    virtual ~IEnemyBehavior() = default;

    // 根据当前战斗情况选择行动意图
    virtual EnemyIntent selectIntent(
        const EnemyContext& context
    ) const = 0;
};
