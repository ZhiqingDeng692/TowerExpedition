#pragma once

#include "../Common/IEnemyBehavior.h"

// 山寨首领的行动策略
class BanditLeaderBehavior : public IEnemyBehavior
{
public:
    EnemyIntent selectIntent(
        const EnemyContext& context
    ) const override;
};