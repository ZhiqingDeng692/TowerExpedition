
#include "BattleEventManager.h"

#include "EffectResolver.h"


// 构造函数
BattleEventManager::BattleEventManager(
    const IBattleContentProvider& contentProvider
)
    : contentProvider_(contentProvider)
{
}


// 处理一次战斗事件
bool BattleEventManager::processEvent(
    const BattleEvent& event,
    std::vector<PlayerState>& players,
    std::vector<EnemyState>& enemies
) const
{
    // ==========================================
    // 一、战斗开始事件
    // 所有存活玩家依次检查自己的遗物
    // ==========================================

    if (event.getType() == BattleEventType::BattleStarted)
    {
        for (std::size_t i = 0; i < players.size(); ++i)
        {
            if (players[i].getHp() <= 0)
            {
                continue;
            }

            // 先复制 ID，避免效果执行时对象重构影响引用
            PlayerId ownerId = players[i].getPlayerId();

            if (!processPlayerRelics(
                ownerId,
                event.getType(),
                players,
                enemies
            ))
            {
                return false;
            }
        }

        return true;
    }

    // ==========================================
    // 二、其他玩家来源的事件
    // 只检查事件发起玩家自己的遗物
    // ==========================================

    const TargetRef& source = event.getSource();

    // 不是玩家发起的事件，当前版本不处理
    if (!source.hasTarget() ||
        source.getType() != TargetType::Player)
    {
        return true;
    }

    return processPlayerRelics(
        source.getId(),
        event.getType(),
        players,
        enemies
    );
}


// 处理指定玩家拥有的遗物
bool BattleEventManager::processPlayerRelics(
    const PlayerId& ownerId,
    BattleEventType eventType,
    std::vector<PlayerState>& players,
    std::vector<EnemyState>& enemies
) const
{
    // 1. 查找遗物持有者
    int ownerIndex = -1;

    for (std::size_t i = 0; i < players.size(); ++i)
    {
        if (players[i].getPlayerId() == ownerId)
        {
            ownerIndex = static_cast<int>(i);
            break;
        }
    }

    if (ownerIndex == -1)
    {
        return false;
    }

    // 死亡玩家不再触发遗物
    if (players[ownerIndex].getHp() <= 0)
    {
        return true;
    }

    // 2. 复制遗物列表
    // EffectResolver 可能重新构造 PlayerState，
    // 因此不能在修改玩家状态时直接遍历其内部 relics。
    std::vector<RelicId> relicIds =
        players[ownerIndex].getRelics();

    // 3. 按照遗物获得顺序检查
    for (const RelicId& relicId : relicIds)
    {
        // 获取遗物定义
        const RelicDefinition* relic =
            contentProvider_.findRelic(relicId);

        if (relic == nullptr)
        {
            return false;
        }

        // 触发事件不匹配，跳过
        if (relic->getTriggerEvent() != eventType)
        {
            continue;
        }

        // 4. 按照效果列表顺序执行
        for (const EffectDefinition& effect : relic->getEffects())
        {
            // 自动选择效果目标
            TargetRef target = selectRelicTarget(
                ownerId,
                effect.getTargetType(),
                players,
                enemies
            );

            // 没有存活敌人时，敌人目标效果不执行
            if (!target.hasTarget())
            {
                if (effect.getTargetType() == TargetType::Enemy)
                {
                    continue;
                }

                return false;
            }

            // 5. 复用现有效果结算器
            EffectResolveStatus status =
                EffectResolver::resolve(
                    effect,
                    target,
                    players,
                    enemies
                );

            if (status != EffectResolveStatus::Success)
            {
                return false;
            }
        }
    }

    return true;
}


// 根据目标类型自动选择遗物效果目标
TargetRef BattleEventManager::selectRelicTarget(
    const PlayerId& ownerId,
    TargetType targetType,
    const std::vector<PlayerState>& players,
    const std::vector<EnemyState>& enemies
) const
{
    // ==========================================
    // 一、玩家目标
    // 默认选择遗物持有者
    // ==========================================

    if (targetType == TargetType::Player ||
        targetType == TargetType::None)
    {
        for (const PlayerState& player : players)
        {
            if (player.getPlayerId() == ownerId &&
                player.getHp() > 0)
            {
                return TargetRef(
                    TargetType::Player,
                    ownerId
                );
            }
        }

        return TargetRef();
    }

    // ==========================================
    // 二、敌人目标
    // 选择当前绝对生命值最低的存活敌人
    // ==========================================

    if (targetType == TargetType::Enemy)
    {
        const EnemyState* targetEnemy = nullptr;

        for (const EnemyState& enemy : enemies)
        {
            // 跳过死亡敌人
            if (enemy.getHp() <= 0)
            {
                continue;
            }

            // 选择当前 HP 最低的敌人
            if (targetEnemy == nullptr ||
                enemy.getHp() < targetEnemy->getHp())
            {
                targetEnemy = &enemy;
            }
        }

        if (targetEnemy == nullptr)
        {
            return TargetRef();
        }

        return TargetRef(
            TargetType::Enemy,
            targetEnemy->getEnemyId()
        );
    }

    return TargetRef();
}
