#pragma once

#include "../Common/IEnemyBehavior.h"

// 毒箭手的行动策略
class PoisonArcherBehavior : public IEnemyBehavior
{
public:
    EnemyIntent selectIntent(
        const EnemyContext& context
    ) const override;
};