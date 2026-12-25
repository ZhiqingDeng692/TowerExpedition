
#include "EffectResolver.h"

#include <algorithm>
#include <limits>
#include <random>


// 结算一个效果
EffectResolveStatus EffectResolver::resolve(
    const EffectDefinition& effect,
    const TargetRef& target,
    std::vector<PlayerState>& players,
    std::vector<EnemyState>& enemies
)
{
    // 检查效果数值
    if (effect.getValue() < 0)
    {
        return EffectResolveStatus::InvalidValue;
    }

    // 当前版本要求提供明确的目标
    if (!target.hasTarget())
    {
        return EffectResolveStatus::InvalidTarget;
    }

    // 检查效果要求的目标类型
    if (effect.getTargetType() != TargetType::None &&
        effect.getTargetType() != target.getType())
    {
        return EffectResolveStatus::InvalidTarget;
    }

    // 根据目标类型查找对象
    if (target.getType() == TargetType::Player)
    {
        for (PlayerState& player : players)
        {
            if (player.getPlayerId() == target.getId())
            {
                // 已死亡单位不再接受普通效果，也不能通过普通治疗复活
                if (player.getHp() <= 0)
                {
                    return EffectResolveStatus::Success;
                }

                return applyToPlayer(effect, player);
            }
        }
    }
    else if (target.getType() == TargetType::Enemy)
    {
        for (EnemyState& enemy : enemies)
        {
            if (enemy.getEnemyId() == target.getId())
            {
                // 已死亡敌人不再接受普通效果，也不能通过普通治疗复活
                if (enemy.getHp() <= 0)
                {
                    return EffectResolveStatus::Success;
                }

                return applyToEnemy(effect, enemy);
            }
        }
    }

    return EffectResolveStatus::InvalidTarget;
}


// 对玩家执行效果
EffectResolveStatus EffectResolver::applyToPlayer(
    const EffectDefinition& effect,
    PlayerState& player
)
{
    int value = effect.getValue();

    // 获取玩家当前属性
    int hp = player.getHp();
    int maxHp = player.getMaxHp();

    int shield = player.getShield();
    int poison = player.getPoison();

    int energy = player.getEnergy();
    int maxEnergy = player.getMaxEnergy();

    // 复制完整牌堆
    // 后续修改这些临时容器，最后统一更新 PlayerState
    std::vector<CardId> deck = player.getDeck();

    std::vector<RelicId> relics = player.getRelics();

    std::vector<CardInstanceState> hand = player.getHand();

    std::vector<CardInstanceState> drawPile =
        player.getDrawPile();

    std::vector<CardInstanceState> discardPile =
        player.getDiscardPile();

    std::vector<CardInstanceState> exhaustPile =
        player.getExhaustPile();


    // 根据效果类型执行对应操作
    switch (effect.getType())
    {
    case EffectType::Damage:
    {
        // 护盾优先抵消伤害
        int absorbed = (std::min)(shield, value);

        shield -= absorbed;

        int remainingDamage = value - absorbed;

        // 生命值最低为 0
        hp = (std::max)(0, hp - remainingDamage);

        break;
    }

    case EffectType::GainShield:
    {
        // 增加护盾，防止整数溢出
        shield += (std::min)(
            value,
            (std::numeric_limits<int>::max)() - shield
            );

        break;
    }

    case EffectType::ApplyPoison:
    {
        // 增加中毒层数
        poison += (std::min)(
            value,
            (std::numeric_limits<int>::max)() - poison
            );

        break;
    }

    case EffectType::Heal:
    {
        // 恢复生命不能超过最大生命值
        int recoverable = (std::max)(0, maxHp - hp);

        hp += (std::min)(value, recoverable);

        break;
    }

    case EffectType::GainEnergy:
    {
        // 增加能量不能超过最大能量
        int recoverable = (std::max)(0, maxEnergy - energy);

        energy += (std::min)(value, recoverable);

        break;
    }

    case EffectType::DrawCards:
    {
        int cardsDrawn = 0;

        while (cardsDrawn < value)
        {
            // 如果抽牌堆为空
            if (drawPile.empty())
            {
                // 两个牌堆均为空，结束本次抽牌
                if (discardPile.empty())
                {
                    break;
                }

                // 将弃牌堆转移至抽牌堆
                drawPile.swap(discardPile);

                // 重新洗牌
                static thread_local std::mt19937 randomEngine(
                    std::random_device{}()
                );

                std::shuffle(
                    drawPile.begin(),
                    drawPile.end(),
                    randomEngine
                );
            }

            // 从抽牌堆顶部抽取一张牌
            hand.push_back(drawPile.back());
            drawPile.pop_back();

            ++cardsDrawn;
        }

        break;
    }

    default:
    {
        return EffectResolveStatus::UnsupportedEffect;
    }
    }


    // 重新构造玩家状态
    // 完整保留角色、卡组、遗物和所有牌堆数据
    player = PlayerState(
        player.getPlayerId(),
        player.getCharacterId(),

        hp,
        maxHp,

        shield,
        poison,

        energy,
        maxEnergy,

        deck,
        relics,

        hand,
        drawPile,
        discardPile,
        exhaustPile
    );

    return EffectResolveStatus::Success;
}


// 对敌人执行效果
EffectResolveStatus EffectResolver::applyToEnemy(
    const EffectDefinition& effect,
    EnemyState& enemy
)
{
    int value = effect.getValue();

    // 获取敌人当前属性
    int hp = enemy.getHp();
    int maxHp = enemy.getMaxHp();

    int shield = enemy.getShield();
    int poison = enemy.getPoison();


    // 根据效果类型执行对应操作
    switch (effect.getType())
    {
    case EffectType::Damage:
    {
        // 护盾优先抵消伤害
        int absorbed = (std::min)(shield, value);

        shield -= absorbed;

        int remainingDamage = value - absorbed;

        // 生命值最低为 0
        hp = (std::max)(0, hp - remainingDamage);

        break;
    }

    case EffectType::GainShield:
    {
        // 增加护盾，防止整数溢出
        shield += (std::min)(
            value,
            (std::numeric_limits<int>::max)() - shield
            );

        break;
    }

    case EffectType::ApplyPoison:
    {
        // 增加中毒层数
        poison += (std::min)(
            value,
            (std::numeric_limits<int>::max)() - poison
            );

        break;
    }

    case EffectType::Heal:
    {
        // 恢复生命不能超过最大生命值
        int recoverable = (std::max)(0, maxHp - hp);

        hp += (std::min)(value, recoverable);

        break;
    }

    case EffectType::DrawCards:
    case EffectType::GainEnergy:
    default:
    {
        // 敌人目前没有能量和卡牌堆属性
        return EffectResolveStatus::UnsupportedEffect;
    }
    }


    // 重新构造敌人状态
    // 保留敌人实例 ID、敌人类型 ID 和当前行动意图
    enemy = EnemyState(
        enemy.getEnemyId(),
        enemy.getEnemyTypeId(),

        hp,
        maxHp,

        shield,
        poison,

        enemy.getIntent()
    );

    return EffectResolveStatus::Success;
}
