#include "Adventure/ChapterAdventure.h"

#include "Content/ExtraContent.h"
#include <stdexcept>

namespace tower {
namespace adventure {

std::unique_ptr<RunState> createChapterRun(const CharacterId& character,
    std::shared_ptr<const IBattleContentProvider> content, const RelicId& starter) {
    const auto* role = content ? content->findCharacter(character) : nullptr;
    if (!chapterRelics::validStarter(starter) || !content || !content->findRelic(starter)) throw std::invalid_argument("Invalid starting relic");
    if (!role) throw std::invalid_argument("Missing chapter character");
    PlayerState player("player-one", character, role->getMaxHp(), role->getMaxHp(), 0, 0,
        role->getMaxEnergy(), role->getMaxEnergy(), role->getStartingDeck(),
        {starter}, {}, {}, {}, {});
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
        pool = ExtraContent::rewardPool(character);
        if (pool.empty()) throw std::invalid_argument("No chapter reward pool for character");
    }
    const EnemyConfig bandit("bandit", "enemy_bandit"), archer("archer", "enemy_poison_archer");
    const EnemyConfig leader("leader", "enemy_bandit_leader");
    std::vector<MapNode> nodes;
    auto battle = [&](int floor, int lane, std::string id, std::string title, std::vector<std::string> next,
                      std::vector<EnemyConfig> enemies) {
        const bool boss = next.empty();
        nodes.push_back({id, title, boss, next, BattleConfig(enemies, 40 + floor * 5 + lane),
            NodeStatus::Locked, chapterRelics::choices(floor), floor, lane});
    };
    battle(1, 1, "path", u8"花径山贼", {"pass", "ravine"}, {bandit});
    battle(1, 3, "grove", u8"林间箭手", {"ravine", "lookout"}, {archer});
    battle(1, 5, "bridge", u8"桥头山贼", {"lookout", "ridge"}, {bandit});
    battle(2, 0, "pass", u8"山道伏兵", {"west", "woods"}, {bandit, archer});
    battle(2, 2, "ravine", u8"溪谷伏兵", {"west", "woods"}, {archer, bandit});
    battle(2, 4, "lookout", u8"哨塔伏兵", {"woods", "east"}, {bandit, archer});
    battle(2, 6, "ridge", u8"松林箭手", {"woods", "east"}, {archer});
    battle(3, 1, "west", u8"西门守卫", {"fort"}, {bandit});
    battle(3, 3, "woods", u8"林中巡卫", {"fort"}, {archer});
    battle(3, 5, "east", u8"东门守卫", {"fort"}, {bandit});
    battle(4, 3, "fort", u8"山寨首领", {}, {leader});
    return std::unique_ptr<RunState>(new RunState({initialPlayer}, nodes, pool, content));
}
}
}

