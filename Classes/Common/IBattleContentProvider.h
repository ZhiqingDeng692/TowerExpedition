
#pragma once

#include <string>
#include <vector>

#include "BattleTypes.h"
#include "BattleEvents.h"
#include "IEnemyBehavior.h"
#include "EnemyIntent.h"


// ==================== 效果类型 ====================

enum class EffectType
{
    Damage,         // 造成伤害
    GainShield,     // 获得护盾
    ApplyPoison,    // 施加中毒
    DrawCards,      // 抽取卡牌
    GainEnergy,     // 增加能量
    Heal            // 恢复生命
};


// ==================== 效果定义类 ====================

class EffectDefinition
{
private:
    EffectType type;
    int value;
    TargetType targetType;

public:
    EffectDefinition(
        EffectType type,
        int value,
        TargetType targetType = TargetType::None
    )
        : type(type),
        value(value),
        targetType(targetType)
    {
    }

    EffectType getType() const
    {
        return type;
    }

    int getValue() const
    {
        return value;
    }

    TargetType getTargetType() const
    {
        return targetType;
    }
};


// ==================== 卡牌定义类 ====================

class CardDefinition
{
private:
    CardId id;
    std::string name;

    int cost;
    TargetType targetType;

    std::vector<EffectDefinition> effects;

public:
    CardDefinition(
        const CardId& id,
        const std::string& name,
        int cost,
        TargetType targetType,
        const std::vector<EffectDefinition>& effects
    )
        : id(id),
        name(name),
        cost(cost),
        targetType(targetType),
        effects(effects)
    {
    }

    const CardId& getId() const
    {
        return id;
    }

    const std::string& getName() const
    {
        return name;
    }

    int getCost() const
    {
        return cost;
    }

    TargetType getTargetType() const
    {
        return targetType;
    }

    const std::vector<EffectDefinition>& getEffects() const
    {
        return effects;
    }
};


// ==================== 角色定义类 ====================

class CharacterDefinition
{
private:
    CharacterId id;
    std::string name;

    int maxHp;
    int maxEnergy;

    std::vector<CardId> startingDeck;

public:
    CharacterDefinition(
        const CharacterId& id,
        const std::string& name,
        int maxHp,
        int maxEnergy,
        const std::vector<CardId>& startingDeck
    )
        : id(id),
        name(name),
        maxHp(maxHp),
        maxEnergy(maxEnergy),
        startingDeck(startingDeck)
    {
    }

    const CharacterId& getId() const
    {
        return id;
    }

    const std::string& getName() const
    {
        return name;
    }

    int getMaxHp() const
    {
        return maxHp;
    }

    int getMaxEnergy() const
    {
        return maxEnergy;
    }

    const std::vector<CardId>& getStartingDeck() const
    {
        return startingDeck;
    }
};


// ==================== 敌人定义类 ====================


class EnemyDefinition
{
private:
    EnemyTypeId id;
    std::string name;

    int maxHp;

    EnemyIntent initialIntent;

public:
    EnemyDefinition(
        const EnemyTypeId& id,
        const std::string& name,
        int maxHp,
        const EnemyIntent& initialIntent
    )
        : id(id),
        name(name),
        maxHp(maxHp),
        initialIntent(initialIntent)
    {
    }

    const EnemyTypeId& getId() const
    {
        return id;
    }

    const std::string& getName() const
    {
        return name;
    }

    int getMaxHp() const
    {
        return maxHp;
    }

    const EnemyIntent& getInitialIntent() const
    {
        return initialIntent;
    }
};



// ==================== 遗物定义类 ====================

class RelicDefinition
{
private:
    RelicId id;
    std::string name;

    BattleEventType triggerEvent;

    std::vector<EffectDefinition> effects;

public:
    RelicDefinition(
        const RelicId& id,
        const std::string& name,
        BattleEventType triggerEvent,
        const std::vector<EffectDefinition>& effects
    )
        : id(id),
        name(name),
        triggerEvent(triggerEvent),
        effects(effects)
    {
    }

    const RelicId& getId() const
    {
        return id;
    }

    const std::string& getName() const
    {
        return name;
    }

    BattleEventType getTriggerEvent() const
    {
        return triggerEvent;
    }

    const std::vector<EffectDefinition>& getEffects() const
    {
        return effects;
    }
};


// ==================== 战斗内容提供接口 ====================

class IBattleContentProvider
{
public:

    virtual ~IBattleContentProvider() = default;

    // 获取卡牌定义
    virtual const CardDefinition* findCard(
        const CardId& id
    ) const = 0;

    // 获取角色定义
    virtual const CharacterDefinition* findCharacter(
        const CharacterId& id
    ) const = 0;

    // 获取敌人定义
    virtual const EnemyDefinition* findEnemy(
        const EnemyTypeId& id
    ) const = 0;

    // 获取遗物定义
    virtual const RelicDefinition* findRelic(
        const RelicId& id
    ) const = 0;

    // 获取敌人行为策略
    virtual const IEnemyBehavior* findEnemyBehavior(
        const EnemyTypeId& id
    ) const = 0;
};
