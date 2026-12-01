
#pragma once

#include <string>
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

    CardInstanceId getInstanceId() const
    {
        return instanceId;
    }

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
    std::vector<CardInstanceState> hand;

    int drawPileCount;
    int discardPileCount;
    int exhaustPileCount;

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
        int drawPileCount,
        int discardPileCount,
        int exhaustPileCount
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
        drawPileCount(drawPileCount),
        discardPileCount(discardPileCount),
        exhaustPileCount(exhaustPileCount)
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

    // 获取抽牌堆数量
    int getDrawPileCount() const
    {
        return drawPileCount;
    }

    // 获取弃牌堆数量
    int getDiscardPileCount() const
    {
        return discardPileCount;
    }

    // 获取消耗堆数量
    int getExhaustPileCount() const
    {
        return exhaustPileCount;
    }
};



// ==================== 敌人状态类 ====================

class EnemyState
{
private:
    EnemyId enemyId;

    int hp;
    int maxHp;

    int shield;
    int poison;

    EnemyIntent intent;   // 当前行动意图

public:

    // 构造函数
    EnemyState(
        const EnemyId& enemyId,
        int hp,
        int maxHp,
        int shield,
        int poison,
        const EnemyIntent& intent
    )
        : enemyId(enemyId),
        hp(hp),
        maxHp(maxHp),
        shield(shield),
        poison(poison),
        intent(intent)
    {
    }

    // 获取敌人 ID
    const EnemyId& getEnemyId() const
    {
        return enemyId;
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
    int round;

    PlayerId activePlayerId;

    BattlePhase phase;

    std::vector<PlayerState> players;
    std::vector<EnemyState> enemies;

    BattleResultType result;

public:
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

    int getRound() const
    {
        return round;
    }

    const PlayerId& getActivePlayerId() const
    {
        return activePlayerId;
    }

    BattlePhase getPhase() const
    {
        return phase;
    }

    const std::vector<PlayerState>& getPlayers() const
    {
        return players;
    }

    const std::vector<EnemyState>& getEnemies() const
    {
        return enemies;
    }

    BattleResultType getResult() const
    {
        return result;
    }
};
