#include "UI/BattleUI/PrototypeBattleSession.h"

#include <cassert>
#include <iostream>

using namespace tower::prototype;

BattleAction play(const DemoBattleSession& demo, int cardId, int targetId) {
    BattleAction action;
    action.cardInstanceId = cardId;
    action.targetId = targetId;
    action.expectedVersion = demo.state().version;
    return action;
}

BattleAction endTurn(const DemoBattleSession& demo) {
    BattleAction action;
    action.type = ActionType::EndTurn;
    action.expectedVersion = demo.state().version;
    return action;
}

void expectUnchanged(const BattleViewState& before, const BattleViewState& after) {
    assert(before.version == after.version);
    assert(before.energy == after.energy && before.hp == after.hp);
    assert(before.shield == after.shield && before.turn == after.turn);
    assert(before.discardCount == after.discardCount && before.drawCount == after.drawCount);
    assert(before.log == after.log);
    assert(before.finished == after.finished && before.victory == after.victory);
    assert(before.hand.size() == after.hand.size());
    assert(before.enemies.size() == after.enemies.size());
    for (std::size_t i = 0; i < before.hand.size(); ++i) {
        assert(before.hand[i].instanceId == after.hand[i].instanceId);
    }
    for (std::size_t i = 0; i < before.enemies.size(); ++i) {
        assert(before.enemies[i].hp == after.enemies[i].hp);
        assert(before.enemies[i].shield == after.enemies[i].shield);
        assert(before.enemies[i].intent == after.enemies[i].intent);
    }
}

int main() {
    DemoBattleSession demo;
    auto before = demo.state();
    assert(before.hand.size() > 5);  // The UI fixture must exercise hand pagination.
    auto invalid = play(demo, before.hand[3].instanceId, 10);  // Cost 4, energy 3.
    assert(!demo.submit(invalid).accepted);
    expectUnchanged(before, demo.state());
    invalid = play(demo, before.hand[0].instanceId, 999);
    assert(!demo.submit(invalid).accepted);
    expectUnchanged(before, demo.state());
    invalid = play(demo, before.hand[1].instanceId, 10);  // Self card, enemy target.
    assert(!demo.submit(invalid).accepted);
    expectUnchanged(before, demo.state());
    invalid = play(demo, before.hand[0].instanceId, 10);
    invalid.playerId = 2;
    assert(!demo.submit(invalid).accepted);
    expectUnchanged(before, demo.state());

    auto command = play(demo, before.hand[0].instanceId, 10);
    assert(demo.submit(command).accepted);
    assert(demo.state().energy == before.energy - before.hand[0].cost);
    assert(demo.state().enemies[0].hp == before.enemies[0].hp - before.hand[0].demoValue);
    before = demo.state();
    assert(!demo.submit(command).accepted);  // Duplicate/stale request.
    expectUnchanged(before, demo.state());
    command.expectedVersion = demo.state().version;
    assert(!demo.submit(command).accepted);  // Removed instance cannot be reused.
    expectUnchanged(before, demo.state());

    const int guardId = demo.state().hand[0].instanceId;
    assert(demo.submit(play(demo, guardId, 1)).accepted);
    assert(demo.state().shield == 10);
    const int oldId = demo.state().hand[0].instanceId;
    assert(demo.submit(endTurn(demo)).accepted);
    assert(demo.state().turn == 2 && demo.state().energy == 3);
    assert(demo.state().hand[0].instanceId != oldId);
    assert(demo.state().enemies[1].shield == 6);
    before = demo.state();
    assert(demo.submit(play(demo, before.hand[0].instanceId, 20)).accepted);
    assert(demo.state().enemies[1].hp == before.enemies[1].hp);  // Shield absorbed the hit.
    assert(demo.state().enemies[1].shield == 0);

    const int previousVersion = demo.state().version;
    demo.reset();
    assert(demo.state().version > previousVersion);
    assert(demo.state().hp == 62 && demo.state().hand.size() == 8);
    for (int step = 0; step < 200 && !demo.state().finished; ++step) {
        int targetId = 0;
        for (const auto& enemy : demo.state().enemies) {
            if (enemy.hp > 0) { targetId = enemy.id; break; }
        }
        int cardId = 0;
        int bestValue = 0;
        for (const auto& card : demo.state().hand) {
            if (card.target == TargetType::Enemy && card.cost <= demo.state().energy && card.demoValue > bestValue) {
                cardId = card.instanceId;
                bestValue = card.demoValue;
            }
        }
        assert(demo.submit(cardId ? play(demo, cardId, targetId) : endTurn(demo)).accepted);
    }
    assert(demo.state().finished && demo.state().victory);
    before = demo.state();
    assert(!demo.submit(endTurn(demo)).accepted);
    expectUnchanged(before, demo.state());

    demo.reset();
    for (int step = 0; step < 30 && !demo.state().finished; ++step) {
        assert(demo.submit(endTurn(demo)).accepted);
    }
    assert(demo.state().finished && !demo.state().victory && demo.state().hp == 0);
    std::cout << "Prototype session checks passed: rejected actions, stale IDs, shield, reset, victory, defeat.\n";
}
