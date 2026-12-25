#pragma once

#include "../Common/IEnemyBehavior.h"

// 山贼的行动策略
class BanditBehavior : public IEnemyBehavior
{
public:
    EnemyIntent selectIntent(
        const EnemyContext& context
    ) const override;
};
