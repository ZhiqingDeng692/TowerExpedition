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

        // 比较 player.hp / player.maxHp 与当前目标的生命比例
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