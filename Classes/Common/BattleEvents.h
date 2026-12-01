
#pragma once

#include <string>
#include "BattleTypes.h"


// ==================== 战斗事件类型 ====================

enum class BattleEventType
{
    BattleStarted,          // 战斗开始

    PlayerTurnStarted,      // 玩家回合开始
    PlayerTurnEnded,        // 玩家回合结束

    EnemyTurnStarted,       // 敌人回合开始
    EnemyTurnEnded,         // 敌人回合结束

    CardPlayed,             // 使用卡牌

    DamageDealt,            // 造成伤害
    ShieldGained,           // 获得护盾
    PoisonApplied,          // 施加中毒

    EnemyDefeated,          // 敌人被击败
    PlayerDefeated,         // 玩家被击败

    BattleEnded             // 战斗结束
};


// ==================== 战斗事件类 ====================

class BattleEvent
{
private:
    BattleEventType type;

    PlayerId sourcePlayerId;

    TargetRef target;

    CardInstanceId cardInstanceId;

    int value;

public:

    BattleEvent(
        BattleEventType type,
        const PlayerId& sourcePlayerId = "",
        const TargetRef& target = TargetRef(),
        CardInstanceId cardInstanceId = 0,
        int value = 0
    )
        : type(type),
        sourcePlayerId(sourcePlayerId),
        target(target),
        cardInstanceId(cardInstanceId),
        value(value)
    {
    }

    // 获取事件类型
    BattleEventType getType() const
    {
        return type;
    }

    // 获取事件发起玩家
    const PlayerId& getSourcePlayerId() const
    {
        return sourcePlayerId;
    }

    // 获取事件目标
    const TargetRef& getTarget() const
    {
        return target;
    }

    // 获取相关卡牌实例 ID
    CardInstanceId getCardInstanceId() const
    {
        return cardInstanceId;
    }

    // 获取事件数值
    int getValue() const
    {
        return value;
    }
};
