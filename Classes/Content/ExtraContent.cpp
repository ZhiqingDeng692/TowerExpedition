#include "ExtraContent.h"
#include <stdexcept>

namespace
{
    using E = EffectType;
    using T = TargetType;
    using Effects = std::vector<EffectDefinition>;

    // 奥术回响只属于法师专属牌。生成定义时附加一次，界面和引擎读同一份数据。
    CardDefinition mageCard(const CardId& id, const char* name, int cost,
                            T target, Effects effects)
    {
        if (cost >= 2)
            effects.emplace_back(E::DrawCards, 1, T::Player);
        return CardDefinition(id, name, cost, target, effects);
    }

    // 祝福只属于牧师的治疗牌。满血时也能获得护盾。
    // 现有治疗牌均选择一名存活玩家，治疗和护盾作用于同一个人。
    CardDefinition healingCard(const CardId& id, const char* name, int cost,
                               int healing)
    {
        return CardDefinition(id, name, cost, T::Player, {
            {E::Heal, healing, T::Player},
            {E::GainShield, 2, T::Player}
        });
    }

    const std::vector<CardDefinition>& mageCards()
    {
        static const std::vector<CardDefinition> data = {
            // 初始牌
            mageCard("card_mage_fireball", "火球术", 2, T::Enemy,
                     {{E::Damage, 15, T::Enemy}}),
            mageCard("card_mage_focus", "聚能", 0, T::None,
                     {{E::GainEnergy, 1, T::Player}}),
            // 战后可选
            mageCard("card_mage_spark", "火花", 0, T::Enemy,
                     {{E::Damage, 3, T::Enemy}}),
            mageCard("card_mage_frost", "冰甲术", 2, T::None,
                     {{E::GainShield, 13, T::Player}}),
            mageCard("card_mage_bolt", "闪电箭", 1, T::Enemy,
                     {{E::Damage, 9, T::Enemy}}),
            mageCard("card_mage_insight", "魔法研习", 1, T::None,
                     {{E::DrawCards, 2, T::Player}, {E::GainShield, 3, T::Player}}),
            mageCard("card_mage_barrier", "法力屏障", 1, T::None,
                     {{E::GainShield, 4, T::Player}, {E::GainEnergy, 1, T::Player}}),
            mageCard("card_mage_meteor", "陨石术", 3, T::Enemy,
                     {{E::Damage, 24, T::Enemy}})
        };
        return data;
    }

    const std::vector<CardDefinition>& priestCards()
    {
        static const std::vector<CardDefinition> data = {
            // 初始牌
            healingCard("card_priest_heal", "治疗术", 1, 3),
            {"card_priest_smite", "惩击", 1, T::Enemy,
                {{E::Damage, 8, T::Enemy}}},
            // 战后可选
            healingCard("card_priest_great_heal", "强效治疗", 2, 7),
            {"card_priest_shelter", "庇护", 2, T::Player,
                {{E::GainShield, 15, T::Player}}},
            {"card_priest_prayer", "祈祷", 1, T::Player,
                {{E::GainShield, 4, T::Player}, {E::DrawCards, 1, T::Player}}},
            {"card_priest_charm", "护身符", 0, T::Player,
                {{E::GainShield, 3, T::Player}}},
            {"card_priest_judgment", "审判", 2, T::Enemy,
                {{E::Damage, 13, T::Enemy}, {E::GainShield, 5, T::Player}}},
            {"card_priest_hymn", "赞歌", 1, T::None,
                {{E::DrawCards, 2, T::Player}}}
        };
        return data;
    }

    template<class Definition>
    void addUnique(std::map<std::string, Definition>& table, const Definition& def)
    {
        if (!table.emplace(def.getId(), def).second)
            throw std::logic_error("Duplicate content ID: " + def.getId());
    }
}

namespace ExtraContent
{
    void registerContent(std::map<CardId, CardDefinition>& cards,
                         std::map<CharacterId, CharacterDefinition>& characters,
                         std::map<RelicId, RelicDefinition>& relics)
    {
        for (const auto& card : mageCards()) addUnique(cards, card);
        for (const auto& card : priestCards()) addUnique(cards, card);

        addUnique(characters, CharacterDefinition("character_mage", "法师", 65, 3, {
            "card_strike", "card_strike", "card_strike", "card_strike",
            "card_defend", "card_defend", "card_defend", "card_defend",
            "card_mage_fireball", "card_mage_focus"
        }));
        addUnique(characters, CharacterDefinition("character_priest", "牧师", 72, 3, {
            "card_strike", "card_strike", "card_strike", "card_strike",
            "card_defend", "card_defend", "card_defend", "card_defend",
            "card_priest_heal", "card_priest_smite"
        }));

        using Event = BattleEventType;
        addUnique(relics, RelicDefinition("relic_iron_helm", "铁盔", Event::BattleStarted,
            {{E::GainShield, 8, T::Player}}));
        addUnique(relics, RelicDefinition("relic_travel_kit", "旅行药箱", Event::BattleStarted,
            {{E::Heal, 5, T::Player}}));
        addUnique(relics, RelicDefinition("relic_throwing_knife", "飞刀", Event::CardPlayed,
            {{E::Damage, 1, T::Enemy}}));
        addUnique(relics, RelicDefinition("relic_buckler", "小圆盾", Event::PlayerTurnEnded,
            {{E::GainShield, 3, T::Player}}));
    }

    std::vector<CardId> rewardPool(const CharacterId& characterId)
    {
        std::vector<CardId> ids;
        if (characterId != "character_mage" && characterId != "character_priest")
            return ids;
        const auto& pool = characterId == "character_mage" ? mageCards() : priestCards();
        for (const auto& card : pool) ids.push_back(card.getId());
        return ids;
    }

    TargetRef lowestHpEnemy(const std::vector<EnemyState>& enemies)
    {
        const EnemyState* best = nullptr;
        for (const auto& enemy : enemies)
        {
            if (enemy.getHp() <= 0) continue;
            // 只在严格更低时替换，并列时保留列表靠前的敌人。
            if (!best || enemy.getHp() < best->getHp()) best = &enemy;
        }
        return best ? TargetRef(TargetType::Enemy, best->getEnemyId()) : TargetRef();
    }
}
