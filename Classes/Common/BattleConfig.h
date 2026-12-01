
#pragma once

#include <string>
#include <vector>
#include <cstdint>

#include "BattleTypes.h"


// ==================== 玩家初始配置类 ====================

class PlayerConfig
{
private:
    PlayerId playerId;
    CharacterId characterId;

    std::vector<RelicId> relicIds;  // 初始遗物

public:
    PlayerConfig(
        const PlayerId& playerId,
        const CharacterId& characterId,
        const std::vector<RelicId>& relicIds = {}
    )
        : playerId(playerId),
          characterId(characterId),
          relicIds(relicIds)
    {
    }

    const PlayerId& getPlayerId() const
    {
        return playerId;
    }

    const CharacterId& getCharacterId() const
    {
        return characterId;
    }

    const std::vector<RelicId>& getRelicIds() const
    {
        return relicIds;
    }
};


// ==================== 敌人初始配置类 ====================

class EnemyConfig
{
private:
    EnemyId enemyId;
    EnemyTypeId enemyTypeId;

public:
    EnemyConfig(
        const EnemyId& enemyId,
        const EnemyTypeId& enemyTypeId
    )
        : enemyId(enemyId),
        enemyTypeId(enemyTypeId)
    {
    }

    const EnemyId& getEnemyId() const
    {
        return enemyId;
    }

    const EnemyTypeId& getEnemyTypeId() const
    {
        return enemyTypeId;
    }
};


// ==================== 战斗配置类 ====================

class BattleConfig
{
private:
    std::vector<EnemyConfig> enemies;

    uint32_t randomSeed;

public:
    BattleConfig(
        const std::vector<EnemyConfig>& enemies,
        uint32_t randomSeed = 0
    )
        : enemies(enemies),
        randomSeed(randomSeed)
    {
    }

    const std::vector<EnemyConfig>& getEnemies() const
    {
        return enemies;
    }

    uint32_t getRandomSeed() const
    {
        return randomSeed;
    }
};
