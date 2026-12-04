#include "BanditBehavior.h"

EnemyIntent BanditBehavior::selectIntent(
    const EnemyContext& context
) const
{
    int round = context.getCurrentRound();

    // 第 2、5、8……回合：山贼给自己增加 5 点护盾
    if (round % 3 == 2)
    {
        return EnemyIntent(
            EnemyActionType::Defend,
            5,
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
        // 当前生命值不大于 0，表示玩家已死亡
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

    // 第 3、6、9……回合攻击 10 点，其他攻击回合为 7 点
    int damage = (round % 3 == 0) ? 10 : 7;

    // 没有存活玩家时，返回没有目标的攻击意图
    // 正常战斗中，A 应在此情况下处理战斗结束
    if (targetPlayer == nullptr)
    {
        return EnemyIntent(
            EnemyActionType::Attack,
            damage
        );
    }

    // 有存活玩家：返回攻击意图和具体目标
    return EnemyIntent(
        EnemyActionType::Attack,
        damage,
        {
            TargetRef(
                TargetType::Player,
                targetPlayer->getPlayerId()
            )
        }
    );
}