#include "Adventure/ChapterAdventure.h"

#include <stdexcept>

namespace tower {
namespace adventure {

std::unique_ptr<RunState> createChapterRun(const CharacterId& character,
    std::shared_ptr<const IBattleContentProvider> content) {
    const auto* role = content ? content->findCharacter(character) : nullptr;
    if (!role) throw std::invalid_argument("Missing chapter character");

    std::vector<CardId> pool;
    if (character == "character_warrior") {
        pool = {"card_shield_strike", "card_brace", "card_heavy_slash", "card_quick_slash",
                "card_emergency_guard", "card_prepare", "card_cover", "card_advance"};
    } else if (character == "character_ranger") {
        pool = {"card_poison_arrow", "card_poison_cloud", "card_roll", "card_light_step",
                "card_observe", "card_concentrated_poison", "card_piercing_poison_arrow", "card_poison_dart"};
    } else {
        throw std::invalid_argument("No chapter reward pool for character");
    }
    PlayerState player("player-one", character, role->getMaxHp(), role->getMaxHp(), 0, 0,
        role->getMaxEnergy(), role->getMaxEnergy(), role->getStartingDeck(), {"relic_supply_pack"}, {}, {}, {}, {});
    const std::vector<MapNode> nodes = {
        {"path", u8"花径 · 山贼", false, {"pass"}, BattleConfig({EnemyConfig("bandit", "enemy_bandit")}, 41),
            NodeStatus::Locked, "relic_guard_badge"},
        {"grove", u8"林间 · 毒箭手", false, {"pass"}, BattleConfig({EnemyConfig("archer", "enemy_poison_archer")}, 42),
            NodeStatus::Locked, "relic_guard_badge"},
        {"pass", u8"山道关口", false, {"fort"}, BattleConfig({EnemyConfig("bandit", "enemy_bandit"),
            EnemyConfig("archer", "enemy_poison_archer")}, 43), NodeStatus::Locked, "relic_poison_device", 30},
        {"fort", u8"要塞 · 山寨首领", true, {}, BattleConfig({EnemyConfig("leader", "enemy_bandit_leader")}, 44)}
    };
    return std::unique_ptr<RunState>(new RunState({player}, nodes, pool, content));
}
}
}
