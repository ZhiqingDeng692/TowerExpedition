#include "Adventure/DemoAdventure.h"
#include "UI/BattleUI/DemoBattleController.h"

namespace tower {
namespace adventure {

std::unique_ptr<RunState> createDemoAdventureRun() {
    // Original fixed route for C's prototype. Final node reuses ordinary enemies
    // until B provides a real boss; this does not implement B's boss mechanics.
    const std::vector<MapNode> nodes = {
        {"meadow", u8"花间小径", false, {"crossroads"},
            BattleConfig({EnemyConfig("meadow-slime", "slime")}, 41)},
        {"grove", u8"蘑菇树林", false, {"crossroads"},
            BattleConfig({EnemyConfig("grove-mushroom", "goblin")}, 42)},
        {"crossroads", u8"花园交汇处", false, {"gate"},
            BattleConfig({EnemyConfig("cross-slime", "slime"), EnemyConfig("cross-mushroom", "goblin")}, 43)},
        {"gate", u8"花园尽头", true, {},
            BattleConfig({EnemyConfig("gate-slime", "slime"), EnemyConfig("gate-mushroom", "goblin")}, 44)}
    };
    return std::unique_ptr<RunState>(new RunState(prototype::createDemoPlayerStates(), nodes,
        {"strike", "heavy", "tactical"}, prototype::createDemoContentProvider()));
}

}  // namespace adventure
}  // namespace tower
