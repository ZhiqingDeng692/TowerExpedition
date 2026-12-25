#include "EffectResolver.h"
#include "BattleEngine.h"

#include <algorithm>
#include <limits>
#include <random>
#include <set>

#include "../Common/IEnemyBehavior.h"


namespace {
constexpr std::size_t turnHandSize = 5;
}

// 构造函数
BattleEngine::BattleEngine(
    const IBattleContentProvider& contentProvider
)
    : contentProvider_(contentProvider),
    state_(
        0,
        PlayerId(),
        BattlePhase::NotStarted,
        std::vector<PlayerState>(),
        std::vector<EnemyState>(),
        BattleResultType::None
    ),
    battleStarted_(false),
    eventManager_(contentProvider)
{
}


// 开始一场战斗
ActionResult BattleEngine::startBattle(
    const BattleConfig& config,
    const std::vector<PlayerState>& players
)
{
    // 1. 检查玩家数量
    if (players.empty())
    {
        return ActionResult::Failure(
            ActionError::InvalidPlayer,
            "At least one player is required."
        );
    }

    // 2. 检查敌人配置
    if (config.getEnemies().empty())
    {
        return ActionResult::Failure(
            ActionError::InvalidTarget,
            "No enemies configured."
        );
    }

    // 3. 使用临时容器构建战斗状态
    std::vector<PlayerState> initializedPlayers;
    std::vector<EnemyState> initializedEnemies;

    std::set<PlayerId> playerIds;
    std::set<EnemyId> enemyIds;

    std::mt19937 random(config.getRandomSeed());
    CardInstanceId nextCardId = 1;

    // 4. 从永久牌组生成本场战斗的卡牌实例。
    for (const PlayerState& player : players)
    {
        // 检查玩家 ID 是否有效或重复
        if (player.getPlayerId().empty() ||
            !playerIds.insert(player.getPlayerId()).second)
        {
            return ActionResult::Failure(
                ActionError::InvalidPlayer,
                "Invalid or duplicate player ID."
            );
        }

        // 检查玩家生命值、能量及战斗状态
        if (player.getHp() < 0 ||
            player.getMaxHp() <= 0 ||
            player.getHp() > player.getMaxHp() ||
            player.getShield() < 0 ||
            player.getPoison() < 0 ||
            player.getEnergy() < 0 ||
            player.getMaxEnergy() < 0 ||
            player.getEnergy() > player.getMaxEnergy())
        {
            return ActionResult::Failure(
                ActionError::InvalidPlayer,
                "Invalid player status."
            );
        }

        std::vector<CardInstanceState> drawPile;
        for (const CardId& card : player.getDeck())
        {
            if (!contentProvider_.findCard(card))
                return ActionResult::Failure(ActionError::CardNotFound, "Unknown card in player deck.");
            drawPile.emplace_back(nextCardId++, card);
        }
        std::shuffle(drawPile.begin(), drawPile.end(), random);
        std::vector<CardInstanceState> hand;
        while (player.getHp() > 0 && hand.size() < turnHandSize && !drawPile.empty())
        {
            hand.push_back(drawPile.back());
            drawPile.pop_back();
        }
        initializedPlayers.emplace_back(
            player.getPlayerId(), player.getCharacterId(), player.getHp(), player.getMaxHp(),
            player.getShield(), player.getPoison(), player.getMaxEnergy(), player.getMaxEnergy(),
            player.getDeck(), player.getRelics(), hand, drawPile,
            std::vector<CardInstanceState>{}, std::vector<CardInstanceState>{});
    }

    // 5. 初始化敌人
    for (const EnemyConfig& enemyConfig : config.getEnemies())
    {
        // 检查敌人 ID
        if (enemyConfig.getEnemyId().empty() ||
            enemyConfig.getEnemyTypeId().empty() ||
            !enemyIds.insert(enemyConfig.getEnemyId()).second)
        {
            return ActionResult::Failure(
                ActionError::InvalidTarget,
                "Invalid or duplicate enemy ID."
            );
        }

        // 获取敌人定义
        const EnemyDefinition* definition =
            contentProvider_.findEnemy(
                enemyConfig.getEnemyTypeId()
            );

        // 检查敌人定义是否存在
        if (definition == nullptr ||
            definition->getMaxHp() <= 0)
        {
            return ActionResult::Failure(
                ActionError::InvalidTarget,
                "Enemy definition not found or invalid."
            );
        }

        // 创建敌人初始状态
        EnemyState enemy(
            enemyConfig.getEnemyId(),
            enemyConfig.getEnemyTypeId(),
            definition->getMaxHp(),
            definition->getMaxHp(),
            0,
            0,
            definition->getInitialIntent()
        );

        initializedEnemies.push_back(enemy);
    }

    // 6. 触发战斗开始事件
    // 所有持有行军背包的玩家分别抽取 2 张牌
    BattleEvent battleStartedEvent(
        BattleEventType::BattleStarted
    );

    if (!eventManager_.processEvent(
        battleStartedEvent,
        initializedPlayers,
        initializedEnemies
    ))
    {
        return ActionResult::Failure(
            ActionError::InvalidTarget,
            "Failed to resolve relic effects at battle start."
        );
    }

    roundShuffleSeed_ = config.getRandomSeed();

    // 7. 初始化回合管理器
    if (!turnManager_.initialize(initializedPlayers))
    {
        return ActionResult::Failure(
            ActionError::InvalidPlayer,
            "No alive player available."
        );
    }

    // 8. 开始第一名玩家的回合，并结算其回合开始时的中毒
    PlayerId activePlayerId;
    BattleResultType startResult = BattleResultType::None;

    bool hasActivePlayer = activateNextPlayerTurn(
        initializedPlayers,
        initializedEnemies,
        activePlayerId,
        startResult
    );

    // 9. 创建战斗状态
    if (!hasActivePlayer)
    {
        // 第一名或后续玩家可能在回合开始时被中毒击败
        if (startResult == BattleResultType::None)
        {
            startResult = checkBattleResult(
                initializedPlayers,
                initializedEnemies
            );
        }

        if (startResult == BattleResultType::None)
        {
            startResult = BattleResultType::Defeat;
        }

        state_ = BattleState(
            1,
            PlayerId(),
            BattlePhase::Finished,
            initializedPlayers,
            initializedEnemies,
            startResult
        );
    }
    else
    {
        refreshEnemyAttackTargets(
            initializedPlayers,
            initializedEnemies
        );

        state_ = BattleState(
            1,
            activePlayerId,
            BattlePhase::PlayerTurn,
            initializedPlayers,
            initializedEnemies,
            BattleResultType::None
        );
    }

    // 10. 更新战斗启动标记
    battleStarted_ = true;

    return ActionResult::Success(
        hasActivePlayer
        ? "Battle started successfully."
        : "Battle started, but no player can act."
    );
}


// 使用卡牌
ActionResult BattleEngine::playCard(
    const PlayerId& playerId,
    CardInstanceId cardInstanceId,
    const TargetRef& target
)
{
    // 1. 检查战斗是否已经开始
    if (!battleStarted_)
    {
        return ActionResult::Failure(
            ActionError::BattleNotStarted,
            "Battle has not started."
        );
    }

    // 2. 检查战斗是否已经结束
    if (isFinished())
    {
        return ActionResult::Failure(
            ActionError::BattleFinished,
            "Battle has already finished."
        );
    }

    // 3. 检查是否处于玩家阶段，以及是否为当前行动玩家
    if (state_.getPhase() != BattlePhase::PlayerTurn ||
        state_.getActivePlayerId() != playerId ||
        !turnManager_.isCurrentPlayer(playerId))
    {
        return ActionResult::Failure(
            ActionError::NotYourTurn,
            "It is not your turn."
        );
    }

    // 4. 创建临时战斗状态
    // 所有效果先在副本上执行，成功后再统一提交
    std::vector<PlayerState> players = state_.getPlayers();
    std::vector<EnemyState> enemies = state_.getEnemies();

    // 5. 查找当前玩家
    int playerIndex = -1;

    for (std::size_t i = 0; i < players.size(); ++i)
    {
        if (players[i].getPlayerId() == playerId)
        {
            playerIndex = static_cast<int>(i);
            break;
        }
    }

    if (playerIndex == -1 ||
        players[playerIndex].getHp() <= 0)
    {
        return ActionResult::Failure(
            ActionError::InvalidPlayer,
            "Player does not exist or is dead."
        );
    }

    PlayerState& actingPlayer = players[playerIndex];

    // 6. 在当前玩家手牌中查找卡牌实例
    const std::vector<CardInstanceState>& hand =
        actingPlayer.getHand();

    auto cardIt = std::find_if(
        hand.begin(),
        hand.end(),
        [cardInstanceId](const CardInstanceState& card)
        {
            return card.getInstanceId() == cardInstanceId;
        }
    );

    if (cardIt == hand.end())
    {
        return ActionResult::Failure(
            ActionError::CardNotInHand,
            "Card is not in player's hand."
        );
    }

    // 保存卡牌实例
    CardInstanceState usedCard = *cardIt;

    // 7. 根据卡牌类型 ID 获取卡牌定义
    const CardDefinition* definition =
        contentProvider_.findCard(usedCard.getCardId());

    if (definition == nullptr)
    {
        return ActionResult::Failure(
            ActionError::CardNotFound,
            "Card definition not found."
        );
    }

    // 8. 检查卡牌费用
    int cost = definition->getCost();

    if (cost < 0)
    {
        return ActionResult::Failure(
            ActionError::CardNotFound,
            "Card has an invalid energy cost."
        );
    }

    if (actingPlayer.getEnergy() < cost)
    {
        return ActionResult::Failure(
            ActionError::NotEnoughEnergy,
            "Not enough energy."
        );
    }

    // 9. 确定卡牌效果的主要目标
    TargetRef effectTarget;

    switch (definition->getTargetType())
    {
    case TargetType::None:
    {
        // 不需要选择目标的卡牌，默认作用于自己
        effectTarget = TargetRef(
            TargetType::Player,
            playerId
        );

        break;
    }

    case TargetType::Player:
    {
        // 检查玩家目标
        if (!target.hasTarget() ||
            target.getType() != TargetType::Player)
        {
            return ActionResult::Failure(
                ActionError::InvalidTarget,
                "Invalid player target."
            );
        }

        bool targetFound = false;

        for (const PlayerState& player : players)
        {
            if (player.getPlayerId() == target.getId() &&
                player.getHp() > 0)
            {
                targetFound = true;
                break;
            }
        }

        if (!targetFound)
        {
            return ActionResult::Failure(
                ActionError::InvalidTarget,
                "Target player does not exist or is dead."
            );
        }

        effectTarget = target;

        break;
    }

    case TargetType::Enemy:
    {
        // 检查敌人目标
        if (!target.hasTarget() ||
            target.getType() != TargetType::Enemy)
        {
            return ActionResult::Failure(
                ActionError::InvalidTarget,
                "Invalid enemy target."
            );
        }

        bool targetFound = false;

        for (const EnemyState& enemy : enemies)
        {
            if (enemy.getEnemyId() == target.getId() &&
                enemy.getHp() > 0)
            {
                targetFound = true;
                break;
            }
        }

        if (!targetFound)
        {
            return ActionResult::Failure(
                ActionError::InvalidTarget,
                "Target enemy does not exist or is dead."
            );
        }

        effectTarget = target;

        break;
    }

    default:
    {
        return ActionResult::Failure(
            ActionError::InvalidTarget,
            "Unsupported target type."
        );
    }
    }

    // 10. 从手牌中移除卡牌，并放入弃牌堆
    std::vector<CardInstanceState> newHand =
        actingPlayer.getHand();

    auto usedCardIt = std::find_if(
        newHand.begin(),
        newHand.end(),
        [cardInstanceId](const CardInstanceState& card)
        {
            return card.getInstanceId() == cardInstanceId;
        }
    );

    if (usedCardIt == newHand.end())
    {
        return ActionResult::Failure(
            ActionError::CardNotInHand,
            "Card disappeared from hand."
        );
    }

    newHand.erase(usedCardIt);

    std::vector<CardInstanceState> newDiscardPile =
        actingPlayer.getDiscardPile();

    newDiscardPile.push_back(usedCard);

    // 先扣除能量，再结算卡牌效果
    actingPlayer = PlayerState(
        actingPlayer.getPlayerId(),
        actingPlayer.getCharacterId(),
        actingPlayer.getHp(),
        actingPlayer.getMaxHp(),
        actingPlayer.getShield(),
        actingPlayer.getPoison(),
        actingPlayer.getEnergy() - cost,
        actingPlayer.getMaxEnergy(),
        actingPlayer.getDeck(),
        actingPlayer.getRelics(),
        newHand,
        actingPlayer.getDrawPile(),
        newDiscardPile,
        actingPlayer.getExhaustPile()
    );

    // 11. 依次结算卡牌中的所有效果
    for (const EffectDefinition& effect : definition->getEffects())
    {
        TargetRef currentTarget = effectTarget;

        // 攻击敌人的同时，如果有指定作用于玩家的效果，
        // 则默认作用于出牌者自己
        if (effect.getTargetType() == TargetType::Player &&
            effectTarget.getType() == TargetType::Enemy)
        {
            currentTarget = TargetRef(
                TargetType::Player,
                playerId
            );
        }

        EffectResolveStatus status =
            EffectResolver::resolve(
                effect,
                currentTarget,
                players,
                enemies
            );

        // 任何效果结算失败，都不提交本次操作
        if (status != EffectResolveStatus::Success)
        {
            switch (status)
            {
            case EffectResolveStatus::InvalidTarget:
                return ActionResult::Failure(
                    ActionError::InvalidTarget,
                    "Card effect has an invalid target."
                );

            case EffectResolveStatus::InvalidValue:
                return ActionResult::Failure(
                    ActionError::InvalidTarget,
                    "Card effect has an invalid value."
                );

            case EffectResolveStatus::UnsupportedEffect:
                return ActionResult::Failure(
                    ActionError::InvalidTarget,
                    "Card contains an unsupported effect."
                );

            default:
                return ActionResult::Failure(
                    ActionError::InvalidTarget,
                    "Card effect resolution failed."
                );
            }
        }
    }

    // 12. 触发卡牌打出事件  只有成功打出卡牌后才触发遗物
    BattleEvent cardPlayedEvent(
        BattleEventType::CardPlayed,
        TargetRef(TargetType::Player, playerId),
        effectTarget,
        cardInstanceId,
        cost
    );

    if (!eventManager_.processEvent(
        cardPlayedEvent,
        players,
        enemies
    ))
    {
        return ActionResult::Failure(
            ActionError::InvalidTarget,
            "Failed to resolve relic effects after card played."
        );
    }

    // 13. 检查战斗结果
    BattleResultType result =
        checkBattleResult(players, enemies);

    if (result != BattleResultType::None)
    {
        // 如果卡牌直接决定了战斗胜负
        state_ = BattleState(
            state_.getRound(),
            PlayerId(),
            BattlePhase::Finished,
            players,
            enemies,
            result
        );

        return ActionResult::Success(
            "Card played. Battle finished."
        );
    }

    // 14. 所有效果结算成功，正式更新战斗状态
    refreshEnemyAttackTargets(players, enemies);
    state_ = BattleState(
        state_.getRound(),
        playerId,
        BattlePhase::PlayerTurn,
        players,
        enemies,
        BattleResultType::None
    );

    return ActionResult::Success(
        "Card played successfully."
    );
}




// 结束当前玩家回合
ActionResult BattleEngine::endTurn(
    const PlayerId& playerId
)
{
    // 1. 检查战斗是否已经开始
    if (!battleStarted_)
    {
        return ActionResult::Failure(
            ActionError::BattleNotStarted,
            "Battle has not started."
        );
    }

    // 2. 检查战斗是否已经结束
    if (isFinished())
    {
        return ActionResult::Failure(
            ActionError::BattleFinished,
            "Battle has already finished."
        );
    }

    // 3. 检查当前是否处于玩家阶段，以及状态中的行动玩家是否一致
    if (state_.getPhase() != BattlePhase::PlayerTurn ||
        state_.getActivePlayerId() != playerId)
    {
        return ActionResult::Failure(
            ActionError::NotYourTurn,
            "It is not the player turn."
        );
    }

    // 4. 检查回合管理器中的当前行动玩家
    if (!turnManager_.isCurrentPlayer(playerId))
    {
        return ActionResult::Failure(
            ActionError::NotYourTurn,
            "It is not your turn."
        );
    }

    // 5. 创建临时战斗状态
    // 遗物效果成功后再统一提交
    std::vector<PlayerState> players =
        state_.getPlayers();

    std::vector<EnemyState> enemies =
        state_.getEnemies();

    // 6. 触发当前玩家回合结束事件
    BattleEvent turnEndedEvent(
        BattleEventType::PlayerTurnEnded,
        TargetRef(TargetType::Player, playerId)
    );

    if (!eventManager_.processEvent(
        turnEndedEvent,
        players,
        enemies
    ))
    {
        return ActionResult::Failure(
            ActionError::InvalidTarget,
            "Failed to resolve relic effects at turn end."
        );
    }

    // 7. 检查遗物效果执行后的战斗结果
    BattleResultType result =
        checkBattleResult(players, enemies);

    if (result != BattleResultType::None)
    {
        state_ = BattleState(
            state_.getRound(),
            PlayerId(),
            BattlePhase::Finished,
            players,
            enemies,
            result
        );

        return ActionResult::Success(
            "Player turn ended. Battle finished."
        );
    }

    // 8. 当前玩家结束行动，切换到下一名玩家
    bool hasNextPlayer = turnManager_.finishCurrentPlayer(players);

    // 9. 激活下一名玩家，并在其回合开始时结算中毒
    PlayerId nextPlayerId;
    BattleResultType turnStartResult = BattleResultType::None;

    if (hasNextPlayer && activateNextPlayerTurn(
        players,
        enemies,
        nextPlayerId,
        turnStartResult
    ))
    {
        refreshEnemyAttackTargets(players, enemies);

        state_ = BattleState(
            state_.getRound(),
            nextPlayerId,
            BattlePhase::PlayerTurn,
            players,
            enemies,
            BattleResultType::None
        );

        return ActionResult::Success(
            "Player turn ended. Next player can act."
        );
    }

    // 回合开始时的中毒可能击败最后一名存活玩家
    if (turnStartResult != BattleResultType::None)
    {
        state_ = BattleState(
            state_.getRound(),
            PlayerId(),
            BattlePhase::Finished,
            players,
            enemies,
            turnStartResult
        );

        return ActionResult::Success(
            "Battle finished at the start of a player turn."
        );
    }

    // 10. 本轮没有其他可行动玩家，进入敌人阶段
    state_ = BattleState(
        state_.getRound(),
        PlayerId(),
        BattlePhase::EnemyTurn,
        players,
        enemies,
        BattleResultType::None
    );

    // 自动执行敌人阶段
    return executeEnemyTurn();
}



// 获取当前战斗状态
const BattleState& BattleEngine::getState() const
{
    return state_;
}


// 判断战斗是否结束
bool BattleEngine::isFinished() const
{
    return state_.getPhase() == BattlePhase::Finished ||
        state_.getResult() != BattleResultType::None;
}


// 寻找当前生命值最低的存活玩家
int BattleEngine::findLowestHpPlayer(
    const std::vector<PlayerState>& players
) const
{
    int targetIndex = -1;

    for (std::size_t i = 0; i < players.size(); ++i)
    {
        // 跳过已经死亡的玩家
        if (players[i].getHp() <= 0)
        {
            continue;
        }

        // 更新生命值最低的玩家
        if (targetIndex == -1 ||
            players[i].getHp() < players[targetIndex].getHp())
        {
            targetIndex = static_cast<int>(i);
        }
    }

    return targetIndex;
}

// 刷新敌人的单体攻击目标
void BattleEngine::refreshEnemyAttackTargets(
    const std::vector<PlayerState>& players,
    std::vector<EnemyState>& enemies
) const
{
    int targetIndex = findLowestHpPlayer(players);

    std::vector<TargetRef> targets;

    if (targetIndex != -1)
    {
        targets.emplace_back(
            TargetType::Player,
            players[targetIndex].getPlayerId()
        );
    }

    for (EnemyState& enemy : enemies)
    {
        // 跳过死亡敌人
        if (enemy.getHp() <= 0)
            continue;

        const EnemyIntent& intent = enemy.getIntent();

        // 跳过非攻击意图和群体攻击意图
        if (intent.getType() != EnemyActionType::Attack ||
            intent.getTargets().size() > 1)
            continue;

        // 保留行动类型和数值，只修改目标
        EnemyIntent newIntent(
            intent.getType(),
            intent.getValue(),
            targets
        );

        // 重新构造敌人状态
        enemy = EnemyState(
            enemy.getEnemyId(),
            enemy.getEnemyTypeId(),
            enemy.getHp(),
            enemy.getMaxHp(),
            enemy.getShield(),
            enemy.getPoison(),
            newIntent
        );
    }
}

// 玩家自己的回合开始时结算中毒
void BattleEngine::resolvePlayerPoisonAtTurnStart(
    PlayerState& player
) const
{
    if (player.getHp() <= 0 || player.getPoison() <= 0)
    {
        return;
    }

    int poison = player.getPoison();
    int hp = (std::max)(0, player.getHp() - poison);

    // 中毒伤害直接扣除生命值，不被护盾抵消；结算后中毒层数减少 1
    int remainingPoison = poison - 1;

    player = PlayerState(
        player.getPlayerId(),
        player.getCharacterId(),
        hp,
        player.getMaxHp(),
        player.getShield(),
        remainingPoison,
        player.getEnergy(),
        player.getMaxEnergy(),
        player.getDeck(),
        player.getRelics(),
        player.getHand(),
        player.getDrawPile(),
        player.getDiscardPile(),
        player.getExhaustPile()
    );
}


// 敌人自己的行动开始时结算中毒
void BattleEngine::resolveEnemyPoisonAtTurnStart(
    EnemyState& enemy
) const
{
    if (enemy.getHp() <= 0 || enemy.getPoison() <= 0)
    {
        return;
    }

    int poison = enemy.getPoison();
    int hp = (std::max)(0, enemy.getHp() - poison);

    // 中毒伤害直接扣除生命值，不被护盾抵消；结算后中毒层数减少 1
    int remainingPoison = poison - 1;

    enemy = EnemyState(
        enemy.getEnemyId(),
        enemy.getEnemyTypeId(),
        hp,
        enemy.getMaxHp(),
        enemy.getShield(),
        remainingPoison,
        enemy.getIntent()
    );
}


// 激活下一名玩家；若其在回合开始时被中毒击败，则跳过该玩家
bool BattleEngine::activateNextPlayerTurn(
    std::vector<PlayerState>& players,
    const std::vector<EnemyState>& enemies,
    PlayerId& activePlayerId,
    BattleResultType& result
)
{
    activePlayerId.clear();
    result = checkBattleResult(players, enemies);

    if (result != BattleResultType::None)
    {
        return false;
    }

    while (turnManager_.hasActivePlayer())
    {
        PlayerId candidateId = turnManager_.getCurrentPlayerId();
        PlayerState* candidate = nullptr;

        for (PlayerState& player : players)
        {
            if (player.getPlayerId() == candidateId)
            {
                candidate = &player;
                break;
            }
        }

        if (candidate == nullptr)
        {
            result = BattleResultType::Defeat;
            return false;
        }

        // 只有真正开始行动的玩家才结算自己的回合开始中毒
        resolvePlayerPoisonAtTurnStart(*candidate);

        result = checkBattleResult(players, enemies);
        if (result != BattleResultType::None)
        {
            return false;
        }

        if (candidate->getHp() > 0)
        {
            activePlayerId = candidateId;
            return true;
        }

        // 中毒击败该玩家：将其本轮行动标记为结束，再寻找下一名玩家
        if (!turnManager_.finishCurrentPlayer(players))
        {
            break;
        }
    }

    result = checkBattleResult(players, enemies);
    return false;
}


// 执行单个敌人的行动
void BattleEngine::executeEnemyAction(
    EnemyState& enemy,
    std::vector<PlayerState>& players
)
{
    // 死亡敌人不能行动
    if (enemy.getHp() <= 0)
    {
        return;
    }

    // 获取当前已经确定的行动意图
    const EnemyIntent intent = enemy.getIntent();

    // 防止负数行动数值
    int value = (std::max)(0, intent.getValue());

    // ==========================================
    // 一、敌人防御：增加自身护盾
    // ==========================================

    if (intent.getType() == EnemyActionType::Defend)
    {
        int shield = enemy.getShield();

        // 防止护盾数值溢出
        shield += (std::min)(
            value,
            (std::numeric_limits<int>::max)() - shield
            );

        enemy = EnemyState(
            enemy.getEnemyId(),
            enemy.getEnemyTypeId(),
            enemy.getHp(),
            enemy.getMaxHp(),
            shield,
            enemy.getPoison(),
            intent
        );

        return;
    }

    // 目前只处理攻击和施加中毒
    if (intent.getType() != EnemyActionType::Attack &&
        intent.getType() != EnemyActionType::ApplyPoison)
    {
        return;
    }

    // ==========================================
    // 二、确定行动目标
    // ==========================================

    std::vector<PlayerState*> targetPlayers;

    // 单体攻击在实际执行时重新选择绝对 HP 最低的存活玩家。
    // 如果意图包含多个目标，则视为明确的群体攻击，保留其目标列表。
    bool useExplicitTargets = intent.hasTargets();

    if (intent.getType() == EnemyActionType::Attack)
    {
        useExplicitTargets =
            intent.hasTargets() && intent.getTargets().size() > 1;
    }

    if (useExplicitTargets)
    {
        std::set<PlayerId> processedTargets;

        for (const TargetRef& target : intent.getTargets())
        {
            if (target.getType() != TargetType::Player ||
                !target.hasTarget())
            {
                continue;
            }

            if (!processedTargets.insert(target.getId()).second)
            {
                continue;
            }

            for (PlayerState& player : players)
            {
                if (player.getPlayerId() == target.getId() &&
                    player.getHp() > 0)
                {
                    targetPlayers.push_back(&player);
                    break;
                }
            }
        }
    }
    else
    {
        // 无指定目标的行动，以及所有单体攻击，均动态选择最低绝对 HP 玩家
        int targetIndex = findLowestHpPlayer(players);

        if (targetIndex != -1)
        {
            targetPlayers.push_back(&players[targetIndex]);
        }
    }

    // 没有有效目标，不执行行动
    if (targetPlayers.empty())
    {
        return;
    }

    // ==========================================
    // 三、对所有目标分别执行行动
    // ==========================================

    for (PlayerState* targetPlayer : targetPlayers)
    {
        PlayerState& player = *targetPlayer;

        int hp = player.getHp();
        int shield = player.getShield();
        int poison = player.getPoison();

        // ------------------------------
        // 攻击：造成伤害
        // ------------------------------

        if (intent.getType() == EnemyActionType::Attack)
        {
            // 护盾优先抵消伤害
            int absorbedDamage = (std::min)(shield, value);

            shield -= absorbedDamage;

            int remainingDamage = value - absorbedDamage;

            // 生命值最低为 0
            hp = (std::max)(0, hp - remainingDamage);
        }

        // ------------------------------
        // 施加中毒
        // ------------------------------

        else if (intent.getType() == EnemyActionType::ApplyPoison)
        {
            // 增加中毒层数，防止整数溢出
            poison += (std::min)(
                value,
                (std::numeric_limits<int>::max)() - poison
                );
        }

        // 重新构造玩家状态
        // 完整保留玩家的其他数据
        player = PlayerState(
            player.getPlayerId(),
            player.getCharacterId(),
            hp,
            player.getMaxHp(),
            shield,
            poison,
            player.getEnergy(),
            player.getMaxEnergy(),
            player.getDeck(),
            player.getRelics(),
            player.getHand(),
            player.getDrawPile(),
            player.getDiscardPile(),
            player.getExhaustPile()
        );
    }
}



// 判断当前战斗结果
BattleResultType BattleEngine::checkBattleResult(
    const std::vector<PlayerState>& players,
    const std::vector<EnemyState>& enemies
) const
{
    bool hasAlivePlayer = false;
    bool hasAliveEnemy = false;

    // 检查是否还有存活玩家
    for (const PlayerState& player : players)
    {
        if (player.getHp() > 0)
        {
            hasAlivePlayer = true;
            break;
        }
    }

    // 检查是否还有存活敌人
    for (const EnemyState& enemy : enemies)
    {
        if (enemy.getHp() > 0)
        {
            hasAliveEnemy = true;
            break;
        }
    }

    // 所有玩家死亡，战斗失败
    if (!hasAlivePlayer)
    {
        return BattleResultType::Defeat;
    }

    // 所有敌人死亡，战斗胜利
    if (!hasAliveEnemy)
    {
        return BattleResultType::Victory;
    }

    // 战斗尚未结束
    return BattleResultType::None;
}


// 开始下一轮战斗
void BattleEngine::beginNextRound(
    std::vector<PlayerState>& players,
    std::vector<EnemyState>& enemies
)
{
    std::mt19937 random(roundShuffleSeed_ + static_cast<uint32_t>(state_.getRound()));
    // Restore energy and deal a fresh hand before the next player phase.
    for (PlayerState& player : players)
    {
        if (player.getHp() <= 0)
        {
            continue;
        }

        auto discard = player.getDiscardPile();
        discard.insert(discard.end(), player.getHand().begin(), player.getHand().end());
        auto draw = player.getDrawPile();
        std::vector<CardInstanceState> hand;
        while (hand.size() < turnHandSize) {
            if (draw.empty()) {
                if (discard.empty()) break;
                draw.swap(discard);
                std::shuffle(draw.begin(), draw.end(), random);
            }
            hand.push_back(draw.back());
            draw.pop_back();
        }
        player = PlayerState(
            player.getPlayerId(),
            player.getCharacterId(),
            player.getHp(),
            player.getMaxHp(),
            player.getShield(),
            player.getPoison(),
            player.getMaxEnergy(),
            player.getMaxEnergy(),
            player.getDeck(),
            player.getRelics(),
            hand,
            draw,
            discard,
            player.getExhaustPile()
        );
    }

    // 2. 计算所有存活敌人的下一轮行动意图
    for (EnemyState& enemy : enemies)
    {
        if (enemy.getHp() <= 0)
        {
            continue;
        }

        // 直接从敌人状态获取敌人类型 ID
        const EnemyTypeId& enemyTypeId =
            enemy.getEnemyTypeId();

        // 获取 B 提供的敌人行为策略
        const IEnemyBehavior* behavior =
            contentProvider_.findEnemyBehavior(enemyTypeId);

        // 暂时没有行为策略时，保留原行动意图
        if (behavior == nullptr)
        {
            continue;
        }

        // 构造敌人行为上下文
        EnemyContext context(
            enemy.getEnemyId(),
            enemy.getHp(),
            enemy.getMaxHp(),
            enemy.getShield(),
            enemy.getPoison(),
            state_.getRound() + 1,
            state_.getActivePlayerId(),
            players
        );

        // 通过多态选择下一轮行动意图
        EnemyIntent nextIntent =
            behavior->selectIntent(context);

        // 更新敌人状态
        enemy = EnemyState(
            enemy.getEnemyId(),
            enemy.getEnemyTypeId(),
            enemy.getHp(),
            enemy.getMaxHp(),
            enemy.getShield(),
            enemy.getPoison(),
            nextIntent
        );
    }

    // 3. 重置玩家行动顺序
    if (!turnManager_.beginNextRound(players))
    {
        state_ = BattleState(
            state_.getRound(),
            PlayerId(),
            BattlePhase::Finished,
            players,
            enemies,
            BattleResultType::Defeat
        );

        return;
    }

    // 4. 开始下一轮第一名玩家的回合，并结算回合开始时的中毒
    PlayerId activePlayerId;
    BattleResultType turnStartResult = BattleResultType::None;

    if (!activateNextPlayerTurn(
        players,
        enemies,
        activePlayerId,
        turnStartResult
    ))
    {
        if (turnStartResult == BattleResultType::None)
        {
            turnStartResult = checkBattleResult(players, enemies);
        }

        if (turnStartResult == BattleResultType::None)
        {
            turnStartResult = BattleResultType::Defeat;
        }

        state_ = BattleState(
            state_.getRound() + 1,
            PlayerId(),
            BattlePhase::Finished,
            players,
            enemies,
            turnStartResult
        );

        return;
    }

    // 5. 更新战斗状态，回合数加 1

    refreshEnemyAttackTargets(players, enemies);

    state_ = BattleState(
        state_.getRound() + 1,
        activePlayerId,
        BattlePhase::PlayerTurn,
        players,
        enemies,
        BattleResultType::None
    );
}


// 执行整个敌人阶段
ActionResult BattleEngine::executeEnemyTurn()
{
    // 检查当前战斗阶段
    if (state_.getPhase() != BattlePhase::EnemyTurn)
    {
        return ActionResult::Failure(
            ActionError::NotYourTurn,
            "It is not the enemy turn."
        );
    }

    // 获取可修改的战斗状态副本
    std::vector<PlayerState> players = state_.getPlayers();
    std::vector<EnemyState> enemies = state_.getEnemies();

    // 检查敌人行动前的战斗结果
    BattleResultType result =
        checkBattleResult(players, enemies);

    // 所有存活敌人依次行动
    for (EnemyState& enemy : enemies)
    {
        // 战斗已经结束，不再继续行动
        if (result != BattleResultType::None)
        {
            break;
        }

        // 跳过死亡敌人
        if (enemy.getHp() <= 0)
        {
            continue;
        }

        // 当前敌人自己的行动开始：先结算中毒
        resolveEnemyPoisonAtTurnStart(enemy);

        // 中毒可能击败当前敌人或最后一名存活敌人
        result = checkBattleResult(players, enemies);
        if (result != BattleResultType::None)
        {
            break;
        }

        // 中毒击败当前敌人时，该敌人跳过本次行动
        if (enemy.getHp() <= 0)
        {
            continue;
        }

        // 执行当前敌人的行动
        executeEnemyAction(enemy, players);

        // 每次敌人行动后检查战斗结果
        result = checkBattleResult(players, enemies);
    }

    // 如果战斗结束，更新最终状态
    if (result != BattleResultType::None)
    {
        state_ = BattleState(
            state_.getRound(),
            PlayerId(),
            BattlePhase::Finished,
            players,
            enemies,
            result
        );

        return ActionResult::Success(
            "Battle finished."
        );
    }

    // 所有敌人行动结束，进入下一轮
    beginNextRound(players, enemies);

    return ActionResult::Success(
        "Enemy turn finished."
    );
}
