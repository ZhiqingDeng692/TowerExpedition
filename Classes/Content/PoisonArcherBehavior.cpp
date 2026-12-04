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

    // 寻找当前生命值最低的存活玩家
    const PlayerState* targetPlayer = nullptr;

    for (const PlayerState& player : context.getPlayers())
    {
        // 跳过已死亡的玩家
        if (player.getHp() <= 0)
        {
            continue;
        }

        // 第一个存活玩家，或生命值更低的玩家，成为当前目标
        if (targetPlayer == nullptr || player.getHp() < targetPlayer->getHp())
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