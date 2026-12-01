
#pragma once

#include <vector>

#include "BattleTypes.h"
#include "EnemyIntent.h"


// ==================== 卡牌实例状态类 ====================

class CardInstanceState
{
private:
    CardInstanceId instanceId;
    CardId cardId;

public:
    CardInstanceState(
        CardInstanceId instanceId,
        const CardId& cardId
    )
        : instanceId(instanceId),
        cardId(cardId)
    {
    }

    // 获取卡牌实例 ID
    CardInstanceId getInstanceId() const
    {
        return instanceId;
    }

    // 获取卡牌类型 ID
    const CardId& getCardId() const
    {
        return cardId;
    }
};


// ==================== 玩家状态类 ====================

class PlayerState
{
private:
    // 玩家基本信息
    PlayerId playerId;
    CharacterId characterId;

    // 玩家生命属性
    int hp;
    int maxHp;

    // 战斗临时状态
    int shield;
    int poison;

    int energy;
    int maxEnergy;

    // 玩家持久数据
    std::vector<CardId> deck;       // 当前完整卡组
    std::vector<RelicId> relics;    // 当前拥有的遗物

    // 本场战斗中的卡牌状态
    std::vector<CardInstanceState> hand;        // 手牌
    std::vector<CardInstanceState> drawPile;    // 抽牌堆
    std::vector<CardInstanceState> discardPile; // 弃牌堆
    std::vector<CardInstanceState> exhaustPile; // 消耗堆

public:

    // 构造函数
    PlayerState(
        const PlayerId& playerId,
        const CharacterId& characterId,
        int hp,
        int maxHp,
        int shield,
        int poison,
        int energy,
        int maxEnergy,
        const std::vector<CardId>& deck,
        const std::vector<RelicId>& relics,
        const std::vector<CardInstanceState>& hand,
        const std::vector<CardInstanceState>& drawPile,
        const std::vector<CardInstanceState>& discardPile,
        const std::vector<CardInstanceState>& exhaustPile
    )
        : playerId(playerId),
        characterId(characterId),
        hp(hp),
        maxHp(maxHp),
        shield(shield),
        poison(poison),
        energy(energy),
        maxEnergy(maxEnergy),
        deck(deck),
        relics(relics),
        hand(hand),
        drawPile(drawPile),
        discardPile(discardPile),
        exhaustPile(exhaustPile)
    {
    }

    // 获取玩家 ID
    const PlayerId& getPlayerId() const
    {
        return playerId;
    }

    // 获取角色 ID
    const CharacterId& getCharacterId() const
    {
        return characterId;
    }

    // 获取当前生命值
    int getHp() const
    {
        return hp;
    }

    // 获取最大生命值
    int getMaxHp() const
    {
        return maxHp;
    }

    // 获取护盾
    int getShield() const
    {
        return shield;
    }

    // 获取中毒层数
    int getPoison() const
    {
        return poison;
    }

    // 获取当前能量
    int getEnergy() const
    {
        return energy;
    }

    // 获取最大能量
    int getMaxEnergy() const
    {
        return maxEnergy;
    }

    // 获取当前完整卡组
    const std::vector<CardId>& getDeck() const
    {
        return deck;
    }

    // 获取当前拥有的遗物
    const std::vector<RelicId>& getRelics() const
    {
        return relics;
    }

    // 获取手牌
    const std::vector<CardInstanceState>& getHand() const
    {
        return hand;
    }

    // 获取抽牌堆
    const std::vector<CardInstanceState>& getDrawPile() const
    {
        return drawPile;
    }

    // 获取弃牌堆
    const std::vector<CardInstanceState>& getDiscardPile() const
    {
        return discardPile;
    }

    // 获取消耗堆
    const std::vector<CardInstanceState>& getExhaustPile() const
    {
        return exhaustPile;
    }

    // 获取抽牌堆数量
    int getDrawPileCount() const
    {
        return static_cast<int>(drawPile.size());
    }

    // 获取弃牌堆数量
    int getDiscardPileCount() const
    {
        return static_cast<int>(discardPile.size());
    }

    // 获取消耗堆数量
    int getExhaustPileCount() const
    {
        return static_cast<int>(exhaustPile.size());
    }
};


// ==================== 敌人状态类 ====================

class EnemyState
{
private:
    // 敌人基本信息
    EnemyId enemyId;
    EnemyTypeId enemyTypeId;

    // 敌人生命属性
    int hp;
    int maxHp;

    // 敌人战斗状态
    int shield;
    int poison;

    // 当前行动意图
    EnemyIntent intent;

public:

    // 构造函数
    EnemyState(
        const EnemyId& enemyId,
        const EnemyTypeId& enemyTypeId,
        int hp,
        int maxHp,
        int shield,
        int poison,
        const EnemyIntent& intent
    )
        : enemyId(enemyId),
        enemyTypeId(enemyTypeId),
        hp(hp),
        maxHp(maxHp),
        shield(shield),
        poison(poison),
        intent(intent)
    {
    }

    // 获取敌人实例 ID
    const EnemyId& getEnemyId() const
    {
        return enemyId;
    }

    // 获取敌人类型 ID
    const EnemyTypeId& getEnemyTypeId() const
    {
        return enemyTypeId;
    }

    // 获取当前生命值
    int getHp() const
    {
        return hp;
    }

    // 获取最大生命值
    int getMaxHp() const
    {
        return maxHp;
    }

    // 获取护盾
    int getShield() const
    {
        return shield;
    }

    // 获取中毒层数
    int getPoison() const
    {
        return poison;
    }

    // 获取当前行动意图
    const EnemyIntent& getIntent() const
    {
        return intent;
    }
};


// ==================== 战斗状态类 ====================

class BattleState
{
private:
    // 当前回合数
    int round;

    // 当前行动的玩家 ID
    PlayerId activePlayerId;

    // 当前战斗阶段
    BattlePhase phase;

    // 玩家和敌人状态
    std::vector<PlayerState> players;
    std::vector<EnemyState> enemies;

    // 战斗结果
    BattleResultType result;

public:

    // 构造函数
    BattleState(
        int round,
        const PlayerId& activePlayerId,
        BattlePhase phase,
        const std::vector<PlayerState>& players,
        const std::vector<EnemyState>& enemies,
        BattleResultType result
    )
        : round(round),
        activePlayerId(activePlayerId),
        phase(phase),
        players(players),
        enemies(enemies),
        result(result)
    {
    }

    // 获取当前回合数
    int getRound() const
    {
        return round;
    }

    // 获取当前行动的玩家 ID
    const PlayerId& getActivePlayerId() const
    {
        return activePlayerId;
    }

    // 获取当前战斗阶段
    BattlePhase getPhase() const
    {
        return phase;
    }

    // 获取所有玩家状态
    const std::vector<PlayerState>& getPlayers() const
    {
        return players;
    }

    // 获取所有敌人状态
    const std::vector<EnemyState>& getEnemies() const
    {
        return enemies;
    }

    // 获取战斗结果
    BattleResultType getResult() const
    {
        return result;
    }
};
