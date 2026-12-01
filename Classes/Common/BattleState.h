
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
    PlayerId playerId;

    int hp;
    int maxHp;

    int shield;
    int poison;

    int energy;
    int maxEnergy;

    std::vector<CardInstanceState> hand;

    int drawPileCount;
    int discardPileCount;
    int exhaustPileCount;

public:
    PlayerState(
        const PlayerId& playerId,
        int hp,
        int maxHp,
        int shield,
        int poison,
        int energy,
        int maxEnergy,
        const std::vector<CardInstanceState>& hand,
        int drawPileCount,
        int discardPileCount,
        int exhaustPileCount
    )
        : playerId(playerId),
        hp(hp),
        maxHp(maxHp),
        shield(shield),
        poison(poison),
        energy(energy),
        maxEnergy(maxEnergy),
        hand(hand),
        drawPileCount(drawPileCount),
        discardPileCount(discardPileCount),
        exhaustPileCount(exhaustPileCount)
    {
    }

    const PlayerId& getPlayerId() const
    {
        return playerId;
    }

    int getHp() const
    {
        return hp;
    }

    int getMaxHp() const
    {
        return maxHp;
    }

    int getShield() const
    {
        return shield;
    }

    int getPoison() const
    {
        return poison;
    }

    int getEnergy() const
    {
        return energy;
    }

    int getMaxEnergy() const
    {
        return maxEnergy;
    }

    const std::vector<CardInstanceState>& getHand() const
    {
        return hand;
    }

    int getDrawPileCount() const
    {
        return drawPileCount;
    }

    int getDiscardPileCount() const
    {
        return discardPileCount;
    }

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
