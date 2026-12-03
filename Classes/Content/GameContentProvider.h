#pragma once

#include <map>

#include "../Common/IBattleContentProvider.h"
#include "BanditBehavior.h"
#include "PoisonArcherBehavior.h"
#include "BanditLeaderBehavior.h"

class GameContentProvider : public IBattleContentProvider
{
private:
    // 保存卡牌 ID 和对应的卡牌定义
    std::map<CardId, CardDefinition> cards;
    std::map<RelicId, RelicDefinition> relics;
    std::map<CharacterId, CharacterDefinition> characters;
    std::map<EnemyTypeId, EnemyDefinition> enemies;
    BanditBehavior banditBehavior;
    PoisonArcherBehavior poisonArcherBehavior;
    BanditLeaderBehavior banditLeaderBehavior;

public:
    // 创建内容提供者时，准备卡牌数据
    GameContentProvider();

    // 根据 ID 查找卡牌
    const CardDefinition* findCard(
        const CardId& id
    ) const override;

    // 根据 ID 查找角色
    const CharacterDefinition* findCharacter(
        const CharacterId& id
    ) const override;

    // 根据 ID 查找敌人
    const EnemyDefinition* findEnemy(
        const EnemyTypeId& id
    ) const override;

    // 根据 ID 查找遗物
    const RelicDefinition* findRelic(
        const RelicId& id
    ) const override;

    // 根据敌人类型 ID 查找敌人行为
    const IEnemyBehavior* findEnemyBehavior(
        const EnemyTypeId& id
    ) const override;
};