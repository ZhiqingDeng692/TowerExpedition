#include "PoisonArcherBehavior.h"

EnemyIntent PoisonArcherBehavior::selectIntent(
    const EnemyContext& context
) const
{
    int round = context.getCurrentRound();

    // 第 3、6、9……回合：自己获得 4 点护盾
    if (round % 3 == 0)
    {
        return EnemyIntent(
            EnemyActionType::Defend,
            4,
            {
                TargetRef(
                    TargetType::Enemy,
                    context.getEnemyId()
                )
            }
        );
    }

    // 寻找生命比例最低的存活玩家
    const PlayerState* targetPlayer = nullptr;

    for (const PlayerState& player : context.getPlayers())
    {
        // 跳过已死亡或最大生命值无效的玩家
        if (player.getHp() <= 0 || player.getMaxHp() <= 0)
        {
            continue;
        }

        if (targetPlayer == nullptr)
        {
            targetPlayer = &player;
            continue;
        }

        // 用交叉相乘比较生命比例
        if (
            static_cast<long long>(player.getHp())
            * targetPlayer->getMaxHp()
            <
            static_cast<long long>(targetPlayer->getHp())
            * player.getMaxHp()
            )
        {
            targetPlayer = &player;
        }
    }

    // 第 1、4、7……回合施毒；第 2、5、8……回合攻击
    EnemyActionType actionType =
        (round % 3 == 1)
        ? EnemyActionType::ApplyPoison
        : EnemyActionType::Attack;

    int value = (round % 3 == 1) ? 2 : 6;

    // 没有存活玩家时，返回空目标
    // 正常情况下，A 的战斗逻辑应处理战斗结束
    if (targetPlayer == nullptr)
    {
        return EnemyIntent(actionType, value);
    }

    return EnemyIntent(
        actionType,
        value,
        {
            TargetRef(
                TargetType::Player,
                targetPlayer->getPlayerId()
            )
        }
    );
}