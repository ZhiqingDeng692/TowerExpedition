#include "Adventure/ChapterAdventure.h"

#include <stdexcept>

namespace tower {
namespace adventure {

std::unique_ptr<RunState> createChapterRun(const CharacterId& character,
    std::shared_ptr<const IBattleContentProvider> content) {
    const auto* role = content ? content->findCharacter(character) : nullptr;
    if (!role) throw std::invalid_argument("Missing chapter character");
    PlayerState player("player-one", character, role->getMaxHp(), role->getMaxHp(), 0, 0,
        role->getMaxEnergy(), role->getMaxEnergy(), role->getStartingDeck(),
        {"relic_supply_pack"}, {}, {}, {}, {});
    return createChapterRun(player, std::move(content));
}

std::unique_ptr<RunState> createChapterRun(const PlayerState& initialPlayer,
    std::shared_ptr<const IBattleContentProvider> content) {
    const CharacterId& character = initialPlayer.getCharacterId();
    const auto* role = content ? content->findCharacter(character) : nullptr;
    if (!role || initialPlayer.getPlayerId().empty() || initialPlayer.getHp() <= 0)
        throw std::invalid_argument("Missing chapter player or character");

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
    const CardId upgrade = character == "character_warrior" ? "card_heavy_slash" : "card_piercing_poison_arrow";
    const EnemyConfig bandit("bandit", "enemy_bandit"), archer("archer", "enemy_poison_archer");
    const EnemyConfig leader("leader", "enemy_bandit_leader");
    std::vector<MapNode> nodes;
    auto battle = [&](int floor, int lane, std::string id, std::string title, std::vector<std::string> next,
                      std::vector<EnemyConfig> enemies, RelicId relic = {}) {
        const bool boss = next.empty();
        nodes.push_back({id, title, boss, next, BattleConfig(enemies, 40 + floor * 5 + lane),
            NodeStatus::Locked, relic, 0, NodeKind::Battle, boss ? 0 : 10, {}, floor, lane});
    };
    auto stop = [&](int floor, int lane, std::string id, NodeKind kind, std::vector<std::string> next) {
        const bool camp = kind == NodeKind::Campfire;
        nodes.push_back({id, camp ? u8"营火" : u8"商店", false, next, BattleConfig({}, 0),
            NodeStatus::Locked, {}, 30, kind, 0, upgrade, floor, lane});
    };
    battle(1, 0, "path", u8"花径山贼", {"shop", "fire1"}, {bandit}, "relic_guard_badge");
    battle(1, 2, "grove", u8"林间箭手", {"shop", "fire1", "ridge"}, {archer}, "relic_guard_badge");
    battle(1, 4, "bridge", u8"桥头山贼", {"fire1", "ridge"}, {bandit}, "relic_guard_badge");
    stop(2, 0, "shop", NodeKind::Shop, {"pass", "ravine"});
    stop(2, 2, "fire1", NodeKind::Campfire, {"pass", "ravine", "lookout"});
    battle(2, 4, "ridge", u8"松林箭手", {"ravine", "lookout"}, {archer});
    battle(3, 0, "pass", u8"山道伏兵", {"camp", "market"}, {bandit, archer}, "relic_poison_device");
    battle(3, 2, "ravine", u8"溪谷伏兵", {"camp", "market", "bank"}, {archer, bandit}, "relic_poison_device");
    battle(3, 4, "lookout", u8"哨塔伏兵", {"market", "bank"}, {bandit, archer}, "relic_poison_device");
    stop(4, 0, "camp", NodeKind::Campfire, {"west", "woods"});
    stop(4, 2, "market", NodeKind::Shop, {"west", "woods", "east"});
    stop(4, 4, "bank", NodeKind::Campfire, {"woods", "east"});
    battle(5, 0, "west", u8"西门守卫", {"lastfire"}, {bandit});
    battle(5, 2, "woods", u8"林中巡卫", {"lastfire", "outpost"}, {archer});
    battle(5, 4, "east", u8"东门守卫", {"lastfire", "outpost"}, {bandit});
    stop(6, 1, "lastfire", NodeKind::Campfire, {"fort"});
    stop(6, 3, "outpost", NodeKind::Shop, {"fort"});
    battle(7, 2, "fort", u8"山寨首领", {}, {leader});
    return std::unique_ptr<RunState>(new RunState({initialPlayer}, nodes, pool, content));
}
}
}

