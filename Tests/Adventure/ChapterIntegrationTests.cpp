#include "Adventure/ChapterAdventure.h"
#include "Content/GameContentProvider.h"
#include "Core/BattleEngine.h"

#include <cassert>
#include <iostream>
#include <set>

using namespace tower::adventure;

// Drive the adventure independently of the battle engine's turn/deck implementation.
BattleState wonAtHp(const PlayerState& player, int hp) {
    PlayerState survivor(player.getPlayerId(), player.getCharacterId(), hp, player.getMaxHp(),
        0, 0, 0, player.getMaxEnergy(), player.getDeck(), player.getRelics(), {}, {}, {}, {});
    return BattleState(1, "", BattlePhase::Finished, {survivor}, {}, BattleResultType::Victory);
}

void checkChapter(const CharacterId& role, const std::string& firstNode, int hp) {
    auto content = std::make_shared<GameContentProvider>();
    auto run = createChapterRun(role, content);
    assert(run->players().front().getHp() == hp);
    assert(run->players().front().getDeck() == content->findCharacter(role)->getStartingDeck());
    assert(run->players().front().getDeck().size() == 10);
    assert(run->enterNode(firstNode).accepted);
    BattleEngine engine(*content);
    assert(engine.startBattle(run->currentNode()->battle, run->players()).isSuccess());
    const auto& state = engine.getState();
    assert(state.getPhase() == BattlePhase::PlayerTurn && state.getEnemies().size() == 1);
    std::cout << role << " opening hand: " << state.getPlayers().front().getHand().size() << '\n';

    assert(run->finishBattle(wonAtHp(run->players().front(), hp - 5)).accepted);
    const auto first = run->reward();
    assert(std::set<CardId>(first.cards.begin(), first.cards.end()).size() == 3 && first.cards.size() == 3);
    for (const auto& id : first.cards) assert(content->findCard(id));
    assert(run->skipReward(first.id).accepted);
    assert(run->players().front().getRelics().back() == "relic_guard_badge");
    assert(run->enterNode("pass").accepted && run->currentNode()->battle.getEnemies().size() == 2);
    const int remaining = role == "character_warrior" ? 20 : hp - 1;
    assert(run->finishBattle(wonAtHp(run->players().front(), remaining)).accepted);
    const auto second = run->reward();
    assert(run->chooseReward(second.id, second.cards.front()).accepted);
    assert(!run->skipReward(second.id).accepted);
    const auto& player = run->players().front();
    assert(player.getDeck().size() == 11 && player.getDeck().back() == second.cards.front());
    assert(player.getRelics().size() == 3 && player.getRelics().back() == "relic_poison_device");
    assert(player.getHp() == (remaining == 20 ? 44 : hp));
    assert(run->enterNode("fort").accepted);
    assert(run->currentNode()->battle.getEnemies().front().getEnemyTypeId() == "enemy_bandit_leader");
    assert(run->finishBattle(wonAtHp(player, 1)).accepted && run->phase() == RunPhase::Victory);
}

int main() {
    checkChapter("character_warrior", "path", 80);
    checkChapter("character_ranger", "grove", 70);
    std::cout << "Chapter integration checks passed.\n";
}
