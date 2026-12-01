
#pragma once

#include "BattleTypes.h"

// 敌人行动类型
enum class EnemyActionType
{
    Attack,         // 攻击
    Defend,         // 防御
    ApplyPoison     // 施加中毒
};

// 敌人行动意图
class EnemyIntent
{
private:
    EnemyActionType type;
    int value;

public:
    EnemyIntent(
        EnemyActionType type,
        int value
    )
        : type(type), value(value)
    {
    }

    EnemyActionType getType() const
    {
        return type;
    }

    int getValue() const
    {
        return value;
    }
};
