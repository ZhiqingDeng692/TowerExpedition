
#pragma once

#include <vector>

#include "../Common/IBattleContentProvider.h"
#include "../Common/BattleState.h"
#include "../Common/BattleEvents.h"

// 遗物事件管理器
class BattleEventManager
{
public:

    // 构造函数
    explicit BattleEventManager(
        const IBattleContentProvider& contentProvider
    );

    // 处理一次战斗事件
    // 返回 true 表示处理成功
    // 返回 false 表示遗物定义或效果结算出现问题
    bool processEvent(
        const BattleEvent& event,
        std::vector<PlayerState>& players,
        std::vector<EnemyState>& enemies
    ) const;

private:

    // 处理指定玩家拥有的遗物
    bool processPlayerRelics(
        const PlayerId& ownerId,
        BattleEventType eventType,
        std::vector<PlayerState>& players,
        std::vector<EnemyState>& enemies
    ) const;

    // 根据遗物效果的目标类型自动选择目标
    TargetRef selectRelicTarget(
        const PlayerId& ownerId,
        TargetType targetType,
        const std::vector<PlayerState>& players,
        const std::vector<EnemyState>& enemies
    ) const;

private:

    // B 提供的游戏内容
    const IBattleContentProvider& contentProvider_;
};
