#include "Adventure/DemoAdventure.h"
#include "UI/BattleUI/DemoBattleController.h"
#include "UI/BattleUI/PrototypeBattleSession.h"

#include <algorithm>
#include <cassert>
#include <iostream>

using namespace tower::adventure;
using namespace tower::prototype;

const MapNode& node(const RunState& run, const std::string& id) {
    const auto found = std::find_if(run.nodes().begin(), run.nodes().end(), [&id](const MapNode& value) {
        return value.id == id;
    });
    assert(found != run.nodes().end());
    return *found;
}

BattleState finishEncounter(RunState& run, bool win = true) {
    const auto before = run.players().front();
    auto content = createDemoContentProvider();
    BattlePresentationSession session(std::unique_ptr<IBattleController>(new DemoBattleController(content)),
        content, run.currentNode()->battle, run.players(), before.getPlayerId());
    const auto start = session.snapshot();
    assert(start.getPlayers().front().getHp() == before.getHp());
    assert(start.getPlayers().front().getDeck() == before.getDeck());
    assert(start.getPlayers().front().getRelics() == before.getRelics());
    assert(start.getPlayers().front().getHand().size() == before.getDeck().size());
    assert(!run.finishBattle(start).accepted);  // Cannot bypass the fight.
    for (int step = 0; step < 250 && !session.state().finished; ++step) {
        const auto state = session.state();
        BattleAction action;
        action.type = ActionType::EndTurn;
        action.playerId = state.localPlayerId;
        action.expectedVersion = state.version;
        if (win) {
            const CardViewData* best = nullptr;
            for (const auto& card : state.hand) {
                if (card.target == TargetType::Enemy && card.cost <= state.energy &&
                    (!best || card.primaryValue > best->primaryValue)) best = &card;
            }
            if (best) {
                const auto enemy = std::find_if(state.enemies.begin(), state.enemies.end(), [](const EnemyViewData& value) {
                    return value.hp > 0;
                });
                assert(enemy != state.enemies.end());
                action.type = ActionType::PlayCard;
                action.cardInstanceId = best->instanceId;
                action.target = TargetRef(TargetType::Enemy, enemy->id);
            }
        }
        assert(session.submit(action).accepted);
    }
    const auto finished = session.snapshot();
    assert(finished.getPhase() == BattlePhase::Finished);
    assert(finished.getResult() == (win ? BattleResultType::Victory : BattleResultType::Defeat));
    return finished;  // Controller is destroyed; the returned snapshot owns its data.
}

void checkRoute(const std::string& branch, bool skipFirst) {
    auto run = createDemoAdventureRun();
    assert(run->phase() == RunPhase::Map && run->players().front().getDeck().size() == 8);
    assert(!run->enterNode("gate").accepted && !run->enterNode("missing").accepted);
    assert(run->enterNode(branch).accepted);
    const auto other = branch == "meadow" ? "grove" : "meadow";
    assert(node(*run, other).status == NodeStatus::Skipped);
    assert(!run->enterNode(other).accepted);

    const auto finished = finishEncounter(*run);
    const auto originalDeck = finished.getPlayers().front().getDeck();
    assert(run->finishBattle(finished).accepted);
    assert(run->players().front().getHp() == finished.getPlayers().front().getHp());
    assert(run->phase() == RunPhase::Reward && run->completedCount() == 0);
    assert(!run->finishBattle(finished).accepted);  // Only one completion notification.
    const auto offer = run->reward();
    assert(!run->chooseReward(offer.id, "guard").accepted);  // Not among this offer's cards.
    assert(run->players().front().getDeck() == originalDeck);
    assert(!run->enterNode("crossroads").accepted);  // Reward must be settled first.
    assert(skipFirst ? run->skipReward(offer.id).accepted : run->chooseReward(offer.id, "heavy").accepted);
    assert(run->completedCount() == 1 && run->phase() == RunPhase::Map);
    assert(run->players().front().getDeck().size() == originalDeck.size() + (skipFirst ? 0 : 1));
    if (!skipFirst) {
        assert(std::count(run->players().front().getDeck().begin(), run->players().front().getDeck().end(), "heavy") == 2);
    }
    assert(!run->chooseReward(offer.id, "heavy").accepted);
    assert(!run->skipReward(offer.id).accepted);
    assert(!run->enterNode(branch).accepted && !run->enterNode(other).accepted);
    assert(!run->enterNode("gate").accepted);

    assert(run->enterNode("crossroads").accepted);
    assert(run->finishBattle(finishEncounter(*run)).accepted);
    assert(!run->chooseReward(offer.id, "heavy").accepted);  // Old offer cannot consume a new one.
    const auto nextOffer = run->reward();
    const auto beforeSkip = run->players().front().getDeck();
    assert(run->skipReward(nextOffer.id).accepted);
    assert(run->players().front().getDeck() == beforeSkip);
    assert(run->completedCount() == 2 && node(*run, "gate").status == NodeStatus::Available);
    assert(run->enterNode("gate").accepted);
    const auto finalBattle = finishEncounter(*run);
    assert(run->finishBattle(finalBattle).accepted);
    assert(run->phase() == RunPhase::Victory && run->completedCount() == 3);
    assert(run->reward().id.empty());
    assert(!run->enterNode(branch).accepted && !run->finishBattle(finalBattle).accepted);

    auto restarted = createDemoAdventureRun();
    assert(restarted->players().front().getHp() == 62 && restarted->players().front().getDeck().size() == 8);
    assert(restarted->completedCount() == 0 && node(*restarted, other).status == NodeStatus::Available);
    assert(restarted->enterNode(branch).accepted);
    assert(restarted->finishBattle(finishEncounter(*restarted)).accepted);
    assert(restarted->reward().id != offer.id);
    assert(!restarted->chooseReward(offer.id, "heavy").accepted);  // Previous run's delayed click.
}

int main() {
    checkRoute("meadow", false);
    checkRoute("grove", true);
    auto failed = createDemoAdventureRun();
    assert(failed->enterNode("meadow").accepted);
    auto output = finishEncounter(*failed, false);
    const auto wrongPlayer = PlayerState("other-player", "warrior", 0, 80, 0, 0, 0, 3, {}, {}, {}, {}, {}, {});
    const BattleState foreign(1, "other-player", BattlePhase::Finished, {wrongPlayer}, {}, BattleResultType::Defeat);
    assert(!failed->finishBattle(foreign).accepted);
    assert(failed->phase() == RunPhase::Battle);
    assert(failed->finishBattle(output).accepted);
    assert(failed->phase() == RunPhase::Defeat && failed->players().front().getHp() == 0);
    assert(failed->completedCount() == 0 && failed->reward().id.empty());
    assert(node(*failed, "meadow").status == NodeStatus::InProgress);
    assert(!failed->enterNode("crossroads").accepted && !failed->skipReward("").accepted);
    std::cout << "Adventure checks passed: both branches, real prototype battles, reward carry, duplicate/stale offers, "
        "skip, progression, victory, defeat and fresh restart.\n";
}
