#include "GameContentProvider.h"
#include "ExtraContent.h"

GameContentProvider::GameContentProvider()
{
    // 打击：消耗 1 点能量，对选中的敌人造成 6 点伤害
    cards.emplace(
        "card_strike",
        CardDefinition(
            "card_strike",
            "打击",
            1,
            TargetType::Enemy,
            {
                EffectDefinition(
                    EffectType::Damage,
                    6,
                    TargetType::Enemy
                )
            }
        )
    );

    // 防御：消耗 1 点能量，自己获得 5 点护盾
    cards.emplace(
        "card_defend",
        CardDefinition(
            "card_defend",
            "防御",
            1,
            TargetType::None,
            {
                EffectDefinition(
                    EffectType::GainShield,
                    5,
                    TargetType::Player
                )
            }
        )
    );

    // ==================== 战士专属卡牌 ====================

// 盾击：造成 5 点伤害，自己获得 5 点护盾
    cards.emplace(
        "card_shield_strike",
        CardDefinition(
            "card_shield_strike",
            "盾击",
            1,
            TargetType::Enemy,
            {
                EffectDefinition(EffectType::Damage, 5, TargetType::Enemy),
                EffectDefinition(EffectType::GainShield, 5, TargetType::Player)
            }
        )
    );

    // 坚守：自己获得 9 点护盾
    cards.emplace(
        "card_brace",
        CardDefinition(
            "card_brace",
            "坚守",
            1,
            TargetType::None,
            {
                EffectDefinition(EffectType::GainShield, 9, TargetType::Player)
            }
        )
    );

    // 重斩：对选中的敌人造成 17 点伤害
    cards.emplace(
        "card_heavy_slash",
        CardDefinition(
            "card_heavy_slash",
            "重斩",
            2,
            TargetType::Enemy,
            {
                EffectDefinition(EffectType::Damage, 17, TargetType::Enemy)
            }
        )
    );

    // 迅捷斩：对选中的敌人造成 3 点伤害
    cards.emplace(
        "card_quick_slash",
        CardDefinition(
            "card_quick_slash",
            "迅捷斩",
            0,
            TargetType::Enemy,
            {
                EffectDefinition(EffectType::Damage, 3, TargetType::Enemy)
            }
        )
    );

    // 应急格挡：自己获得 3 点护盾
    cards.emplace(
        "card_emergency_guard",
        CardDefinition(
            "card_emergency_guard",
            "应急格挡",
            0,
            TargetType::None,
            {
                EffectDefinition(EffectType::GainShield, 3, TargetType::Player)
            }
        )
    );

    // 整备：自己获得 4 点护盾，然后抽 2 张牌
    cards.emplace(
        "card_prepare",
        CardDefinition(
            "card_prepare",
            "整备",
            1,
            TargetType::None,
            {
                EffectDefinition(EffectType::GainShield, 4, TargetType::Player),
                EffectDefinition(EffectType::DrawCards, 2, TargetType::Player)
            }
        )
    );

    // 援护：选中的一名玩家获得 8 点护盾，可以选择自己
    cards.emplace(
        "card_cover",
        CardDefinition(
            "card_cover",
            "援护",
            1,
            TargetType::Player,
            {
                EffectDefinition(EffectType::GainShield, 8, TargetType::Player)
            }
        )
    );

    // 突进：对选中的敌人造成 8 点伤害，然后自己抽 1 张牌
    cards.emplace(
        "card_advance",
        CardDefinition(
            "card_advance",
            "突进",
            1,
            TargetType::Enemy,
            {
                EffectDefinition(EffectType::Damage, 8, TargetType::Enemy),
                EffectDefinition(EffectType::DrawCards, 1, TargetType::Player)
            }
        )
    );

    // ==================== 游侠专属卡牌 ====================

    // 毒箭：造成 4 点伤害，再施加 2 层中毒
    cards.emplace(
        "card_poison_arrow",
        CardDefinition(
            "card_poison_arrow",
            "毒箭",
            1,
            TargetType::Enemy,
            {
                EffectDefinition(EffectType::Damage, 4, TargetType::Enemy),
                EffectDefinition(EffectType::ApplyPoison, 2, TargetType::Enemy)
            }
        )
    );

    // 毒雾弹：对选中的一名敌人施加 4 层中毒
    cards.emplace(
        "card_poison_cloud",
        CardDefinition(
            "card_poison_cloud",
            "毒雾弹",
            1,
            TargetType::Enemy,
            {
                EffectDefinition(EffectType::ApplyPoison, 4, TargetType::Enemy)
            }
        )
    );

    // 翻滚：自己获得 8 点护盾
    cards.emplace(
        "card_roll",
        CardDefinition(
            "card_roll",
            "翻滚",
            1,
            TargetType::None,
            {
                EffectDefinition(EffectType::GainShield, 8, TargetType::Player)
            }
        )
    );

    // 轻步：自己获得 5 点护盾，然后抽 1 张牌
    cards.emplace(
        "card_light_step",
        CardDefinition(
            "card_light_step",
            "轻步",
            1,
            TargetType::None,
            {
                EffectDefinition(EffectType::GainShield, 5, TargetType::Player),
                EffectDefinition(EffectType::DrawCards, 1, TargetType::Player)
            }
        )
    );

    // 战术观察：自己抽 3 张牌
    cards.emplace(
        "card_observe",
        CardDefinition(
            "card_observe",
            "战术观察",
            1,
            TargetType::None,
            {
                EffectDefinition(EffectType::DrawCards, 3, TargetType::Player)
            }
        )
    );

    // 浓缩毒剂：对选中的敌人施加 7 层中毒
    cards.emplace(
        "card_concentrated_poison",
        CardDefinition(
            "card_concentrated_poison",
            "浓缩毒剂",
            2,
            TargetType::Enemy,
            {
                EffectDefinition(EffectType::ApplyPoison, 7, TargetType::Enemy)
            }
        )
    );

    // 穿透毒箭：造成 10 点伤害，再施加 3 层中毒
    // 注意：直接伤害不无视护盾
    cards.emplace(
        "card_piercing_poison_arrow",
        CardDefinition(
            "card_piercing_poison_arrow",
            "穿透毒箭",
            2,
            TargetType::Enemy,
            {
                EffectDefinition(EffectType::Damage, 10, TargetType::Enemy),
                EffectDefinition(EffectType::ApplyPoison, 3, TargetType::Enemy)
            }
        )
    );

    // 毒镖：对选中的敌人施加 1 层中毒
    cards.emplace(
        "card_poison_dart",
        CardDefinition(
            "card_poison_dart",
            "毒镖",
            0,
            TargetType::Enemy,
            {
                EffectDefinition(EffectType::ApplyPoison, 1, TargetType::Enemy)
            }
        )
    );

    // ==================== 遗物定义 ====================

// 行军背包：战斗开始时，持有者抽 2 张牌
    relics.emplace(
        "relic_supply_pack",
        RelicDefinition(
            "relic_supply_pack",
            "行军背包",
            BattleEventType::BattleStarted,
            {
                EffectDefinition(
                    EffectType::DrawCards,
                    2,
                    TargetType::Player
                )
            }
        )
    );

    // 守护徽章：持有者成功打出卡牌后，获得 1 点护盾
    relics.emplace(
        "relic_guard_badge",
        RelicDefinition(
            "relic_guard_badge",
            "守护徽章",
            BattleEventType::CardPlayed,
            {
                EffectDefinition(
                    EffectType::GainShield,
                    1,
                    TargetType::Player
                )
            }
        )
    );

    // 毒针机关：持有者回合结束时，对目标敌人施加 1 层中毒
    relics.emplace(
        "relic_poison_device",
        RelicDefinition(
            "relic_poison_device",
            "毒针机关",
            BattleEventType::PlayerTurnEnded,
            {
                EffectDefinition(
                    EffectType::ApplyPoison,
                    1,
                    TargetType::Enemy
                )
            }
        )
    );
    // ==================== 角色定义 ====================

// 战士：80 点生命，3 点最大能量，10 张初始牌
    characters.emplace(
        "character_warrior",
        CharacterDefinition(
            "character_warrior",
            "战士",
            80,
            3,
            {
                "card_strike",
                "card_strike",
                "card_strike",
                "card_strike",

                "card_defend",
                "card_defend",
                "card_defend",
                "card_defend",

                "card_shield_strike",
                "card_brace"
            }
        )
    );

    // 游侠：70 点生命，3 点最大能量，10 张初始牌
    characters.emplace(
        "character_ranger",
        CharacterDefinition(
            "character_ranger",
            "游侠",
            70,
            3,
            {
                "card_strike",
                "card_strike",
                "card_strike",
                "card_strike",

                "card_defend",
                "card_defend",
                "card_defend",
                "card_defend",

                "card_poison_arrow",
                "card_poison_cloud"
            }
        )
    );

    // ==================== 敌人定义 ====================

// 山贼：普通敌人，34 点生命
// 初始意图：攻击，造成 7 点伤害
    enemies.emplace(
        "enemy_bandit",
        EnemyDefinition(
            "enemy_bandit",
            "山贼",
            34,
            EnemyIntent(
                EnemyActionType::Attack,
                7
            )
        )
    );

    // 毒箭手：普通敌人，28 点生命
    // 初始意图：对玩家施加 2 层中毒
    enemies.emplace(
        "enemy_poison_archer",
        EnemyDefinition(
            "enemy_poison_archer",
            "毒箭手",
            28,
            EnemyIntent(
                EnemyActionType::ApplyPoison,
                2
            )
        )
    );

    // 山寨首领：首领，110 点生命
    // 初始意图：攻击，造成 9 点伤害
    enemies.emplace(
        "enemy_bandit_leader",
        EnemyDefinition(
            "enemy_bandit_leader",
            "山寨首领",
            110,
            EnemyIntent(
                EnemyActionType::Attack,
                9
            )
        )
    );
    ExtraContent::registerContent(cards, characters, relics);
}

const CardDefinition* GameContentProvider::findCard(
    const CardId& id
) const
{
    auto it = cards.find(id);

    if (it == cards.end())
    {
        return nullptr;
    }

    return &it->second;
}

const CharacterDefinition* GameContentProvider::findCharacter(
    const CharacterId& id
) const
{
    auto it = characters.find(id);

    if (it == characters.end())
    {
        return nullptr;
    }

    return &it->second;
}

const EnemyDefinition* GameContentProvider::findEnemy(
    const EnemyTypeId& id
) const
{
    auto it = enemies.find(id);

    if (it == enemies.end())
    {
        return nullptr;
    }

    return &it->second;
}

const RelicDefinition* GameContentProvider::findRelic(
    const RelicId& id
) const
{
    auto it = relics.find(id);

    if (it == relics.end())
    {
        return nullptr;
    }

    return &it->second;
}

const IEnemyBehavior* GameContentProvider::findEnemyBehavior(
    const EnemyTypeId& id
) const
{
    if (id == "enemy_bandit")
    {
        return &banditBehavior;
    }

    if (id == "enemy_poison_archer")
    {
        return &poisonArcherBehavior;
    }

    if (id == "enemy_bandit_leader")
    {
        return &banditLeaderBehavior;
    }
    // 其他未实现的敌人行为
    return nullptr;
}