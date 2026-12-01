
#pragma once

#include <vector>

#include "BattleTypes.h"


// ==================== 敌人行动类型 ====================

enum class EnemyActionType
{
    Attack,         // 攻击
    Defend,         // 防御
    ApplyPoison     // 施加中毒
};


// ==================== 敌人行动意图 ====================

class EnemyIntent
{
private:
    // 行动类型
    EnemyActionType type;

    // 行动数值
    int value;

    // 行动目标，可以有一个或多个
    std::vector<TargetRef> targets;

public:

    EnemyIntent(
        EnemyActionType type,
        int value,
        const std::vector<TargetRef>& targets = {}
    )
        : type(type),
        value(value),
        targets(targets)
    {
    }

    // 获取行动类型
    EnemyActionType getType() const
    {
        return type;
    }

    // 获取行动数值
    int getValue() const
    {
        return value;
    }

    // 获取所有行动目标
    const std::vector<TargetRef>& getTargets() const
    {
        return targets;
    }

    // 判断是否存在行动目标
    bool hasTargets() const
    {
        return !targets.empty();
    }
};
