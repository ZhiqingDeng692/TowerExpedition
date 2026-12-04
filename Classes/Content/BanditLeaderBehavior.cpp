#include "BanditLeaderBehavior.h"

EnemyIntent BanditLeaderBehavior::selectIntent(
    const EnemyContext& context
) const
{
    int round = context.getCurrentRound();

    // 当前生命不高于最大生命的 50% 时进入强化阶段
    bool isEnraged =
        static_cast<long long>(context.getCurrentHp()) * 2
        <= context.getMaxHp();

    // 第 2、5、8……回合：首领给自己增加护盾
    if (round % 3 == 2)
    {
        int shield = isEnraged ? 12 : 8;

        return EnemyIntent(
            EnemyActionType::Defend,
            shield,
            {
                TargetRef(
                    TargetType::Enemy,
                    context.getEnemyId()
                )
            }
        );
    }

    // 强化阶段的第 3、6、9……回合：攻击所有存活玩家
    if (isEnraged && round % 3 == 0)
    {
        std::vector<TargetRef> targets;

        for (const PlayerState& player : context.getPlayers())
        {
            if (player.getHp() > 0)
            {
                targets.emplace_back(
                    TargetType::Player,
                    player.getPlayerId()
                );
            }
        }

        return EnemyIntent(
            EnemyActionType::Attack,
            14,
            targets
        );
    }

    // 其他攻击回合：寻找生命比例最低的存活玩家
    const PlayerState* targetPlayer = nullptr;

    for (const PlayerState& player : context.getPlayers())
    {
        if (player.getHp() <= 0 || player.getMaxHp() <= 0)
        {
            continue;
        }

        if (targetPlayer == nullptr)
        {
            targetPlayer = &player;
            continue;
        }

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

    int damage;

    if (round % 3 == 1)
    {
        // 第 1、4、7……回合
        damage = isEnraged ? 13 : 9;
    }
    else
    {
        // 非强化阶段的第 3、6、9……回合
        damage = 12;
    }

    // 没有存活玩家时，返回空目标
    if (targetPlayer == nullptr)
    {
        return EnemyIntent(
            EnemyActionType::Attack,
            damage
        );
    }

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