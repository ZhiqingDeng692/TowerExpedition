
#pragma once

#include <vector>

#include "../Common/IBattleContentProvider.h"
#include "../Common/BattleState.h"

// 效果结算状态
enum class EffectResolveStatus
{
    Success,            // 结算成功
    InvalidTarget,      // 目标无效
    InvalidValue,       // 效果数值无效
    UnsupportedEffect  // 当前尚不支持该效果
};


// 效果结算器
class EffectResolver
{
public:

    // 结算一个效果
    // 根据目标类型修改对应的玩家或敌人状态
    static EffectResolveStatus resolve(
        const EffectDefinition& effect,
        const TargetRef& target,
        std::vector<PlayerState>& players,
        std::vector<EnemyState>& enemies
    );

private:

    // 对玩家执行效果
    static EffectResolveStatus applyToPlayer(
        const EffectDefinition& effect,
        PlayerState& player
    );

    // 对敌人执行效果
    static EffectResolveStatus applyToEnemy(
        const EffectDefinition& effect,
        EnemyState& enemy
    );
};
