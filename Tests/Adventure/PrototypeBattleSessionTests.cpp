#include "UI/BattleUI/PrototypeBattleSession.h"
#include "UI/BattleUI/DemoBattleController.h"

#include <cassert>
#include <iostream>

using namespace tower::prototype;

// A deliberately different controller proves the view adapter does not calculate
// fixture rules or assume player order, numeric IDs, fixed max energy or enemy order.
class RecordingController final : public IBattleController {
public:
    PlayerId receivedPlayer;
    CardInstanceId receivedCard = 0;
    TargetRef receivedTarget;
    std::vector<PlayerState> receivedInitialPlayers;
    static CardInstanceId largeId() { return (CardInstanceId(1) << 55) + 9; }
    ActionResult startBattle(const BattleConfig&, const std::vector<PlayerState>& players) override {
        receivedInitialPlayers = players;
        snapshot_ = makeState(41, 7, true, true);
        return ActionResult::Success("fixture ready");
    }
    ActionResult playCard(const PlayerId& player, CardInstanceId card, const TargetRef& target) override {
        receivedPlayer = player;
        receivedCard = card;
        receivedTarget = target;
        snapshot_ = makeState(30, 2, true, false);
        return ActionResult::Success("fixture applied");
    }
    ActionResult endTurn(const PlayerId&) override {
        snapshot_ = makeState(30, 2, false, false);
        return ActionResult::Failure(ActionError::NotYourTurn, "not-your-turn");
    }
    const BattleState& getState() const override { return snapshot_; }
    bool isFinished() const override { return false; }

private:
    static BattleState makeState(int hp, int energy, bool localTurn, bool includeHand) {
        std::vector<CardInstanceState> hand;
        if (includeHand) {
            hand.emplace_back(largeId(), "strike");
            hand.emplace_back(largeId() + 1, "unknown-content");
        }
        return BattleState(4, localTurn ? "player-one" : "other-player", BattlePhase::PlayerTurn,
            {PlayerState("other-player", "warrior", 11, 20, 0, 0, 1, 2, {}, {}, {}, {}, {}, {}),
             PlayerState("player-one", includeHand ? "warrior" : "unknown-character", hp, 93, 12, 3, energy, 9,
                {"strike"}, includeHand ? std::vector<RelicId>{"badge", "unknown-relic"} : std::vector<RelicId>{"ring"},
                hand, pile(12, 100), pile(8, 200), pile(2, 300))},
            {EnemyState("new-enemy-b", "goblin", 9, 35, 4, 5, EnemyIntent(EnemyActionType::ApplyPoison, 4,
                {TargetRef(TargetType::Player, "player-one"), TargetRef(TargetType::Player, "other-player")})),
             EnemyState("new-enemy-a", "slime", 10, 30, 0, 0, EnemyIntent(EnemyActionType::Attack, 17))},
            BattleResultType::None);
    }
    static std::vector<CardInstanceState> pile(int count, CardInstanceId firstId) {
        std::vector<CardInstanceState> result;
        for (int i = 0; i < count; ++i) result.emplace_back(firstId + i, "strike");
        return result;
    }
    BattleState snapshot_{0, "", BattlePhase::NotStarted, {}, {}, BattleResultType::None};
};

void checkAdapterBoundary() {
    auto content = createDemoContentProvider();
    auto recording = new RecordingController();
    BattlePresentationSession adapter(std::unique_ptr<IBattleController>(recording), content,
                                     createDemoBattleConfig(), createDemoPlayerStates(), "player-one");
    assert(recording->receivedInitialPlayers.size() == 1);
    assert(recording->receivedInitialPlayers.front().getHp() == 62);
    const auto initial = adapter.state();
    assert(initial.hp == 41 && initial.maxHp == 93 && initial.poison == 3);
    assert(initial.energy == 7 && initial.maxEnergy == 9 && initial.localTurn);
    assert(initial.drawCount == 12 && initial.discardCount == 8);
    assert(initial.hand[0].instanceId == RecordingController::largeId());
    assert(!initial.hand[1].available);
    assert(initial.enemies[0].name == content->findEnemy("goblin")->getName());
    assert(initial.enemies[0].intent.find("4") != std::string::npos);
    assert(initial.enemies[0].intent.find(u8"你") != std::string::npos);
    assert(initial.enemies[0].intent.find("other-player") != std::string::npos);
    assert(initial.playerName == content->findCharacter("warrior")->getName());
    assert(initial.relicNames.find("unknown-relic") != std::string::npos);

    BattleAction action;
    action.playerId = initial.localPlayerId;
    action.cardInstanceId = initial.hand[0].instanceId;
    action.target = TargetRef(TargetType::Enemy, initial.enemies[0].id);
    action.expectedVersion = initial.version;
    assert(adapter.submit(action).accepted);
    assert(recording->receivedPlayer == "player-one");
    assert(recording->receivedCard == RecordingController::largeId());
    assert(recording->receivedTarget.getType() == TargetType::Enemy);
    assert(recording->receivedTarget.getId() == "new-enemy-b");
    assert(adapter.state().hp == 30 && adapter.state().energy == 2 && adapter.state().hand.empty());
    assert(adapter.state().playerName == "unknown-character");
    assert(adapter.state().relicNames == content->findRelic("ring")->getName());
    assert(initial.hp == 41 && initial.hand.size() == 2);  // Owned copy survived snapshot replacement.

    action.type = ActionType::EndTurn;
    action.expectedVersion = adapter.state().version;
    const auto rejected = adapter.submit(action);
    assert(!rejected.accepted && rejected.message == "not-your-turn");
    assert(!adapter.state().localTurn);
}

BattleAction play(const IBattlePresentationSession& demo, CardInstanceId cardId, const std::string& targetId) {
    BattleAction action;
    action.cardInstanceId = cardId;
    action.playerId = demo.state().localPlayerId;
    action.target = TargetRef(targetId == demo.state().localPlayerId ? TargetType::Player : TargetType::Enemy, targetId);
    action.expectedVersion = demo.state().version;
    return action;
}

BattleAction endTurn(const IBattlePresentationSession& demo) {
    BattleAction action;
    action.type = ActionType::EndTurn;
    action.playerId = demo.state().localPlayerId;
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
    checkAdapterBoundary();
    auto content = createDemoContentProvider();
    DemoBattleController fixture(content);
    IBattleController& publicController = fixture;
    assert(publicController.playCard("player-one", 123, TargetRef()).getError() == ActionError::BattleNotStarted);
    assert(publicController.startBattle(createDemoBattleConfig(), createDemoPlayerStates()).isSuccess());
    const auto instance = publicController.getState().getPlayers()[0].getHand()[0].getInstanceId();
    assert(publicController.playCard("player-one", instance, TargetRef(TargetType::Player, "enemy-slime-a")).getError()
        == ActionError::InvalidTarget);
    assert(publicController.getState().getPlayers()[0].getEnergy() == 3);

    // A battle's output states can now initialize the next battle without losing HP.
    assert(publicController.endTurn("player-one").isSuccess());
    const auto carriedPlayers = publicController.getState().getPlayers();
    assert(carriedPlayers.front().getHp() == 54);
    assert(publicController.startBattle(createDemoBattleConfig(), carriedPlayers).isSuccess());
    assert(publicController.getState().getPlayers().front().getHp() == 54);
    assert(carriedPlayers.front().getHp() == 54);  // Caller owns an independent copy.
    const auto beforeInvalidStart = publicController.getState().getPlayers();
    assert(!publicController.startBattle(createDemoBattleConfig(), {}).isSuccess());
    assert(publicController.getState().getPlayers().front().getHp() == beforeInvalidStart.front().getHp());

    // Model a between-battle reward: the current deck/relics differ from the defaults.
    const std::vector<CardId> rewardedDeck = {"guard", "strike", "heavy", "guard"};
    const std::vector<RelicId> rewardedRelics = {"ring"};
    const std::vector<PlayerState> supplied = {PlayerState("player-one", "warrior", 42, 95, 4, 2, 1, 5,
        rewardedDeck, rewardedRelics, {CardInstanceState((CardInstanceId(1) << 50), "charged")},
        {CardInstanceState(90, "charged")}, {CardInstanceState(91, "charged")}, {CardInstanceState(92, "charged")})};
    assert(publicController.startBattle(createDemoBattleConfig(), supplied).isSuccess());
    const auto started = publicController.getState().getPlayers().front();
    assert(started.getHp() == 42 && started.getMaxHp() == 95);
    assert(started.getCharacterId() == "warrior");
    assert(started.getDeck() == rewardedDeck && started.getRelics() == rewardedRelics);
    assert(started.getShield() == 0 && started.getPoison() == 0);
    assert(started.getMaxEnergy() == 5 && started.getEnergy() == 5);
    assert(started.getDrawPile().empty() && started.getDiscardPile().empty() && started.getExhaustPile().empty());
    assert(started.getHand().size() == rewardedDeck.size());
    for (std::size_t i = 0; i < rewardedDeck.size(); ++i) {
        assert(started.getHand()[i].getCardId() == rewardedDeck[i]);
        assert(started.getHand()[i].getInstanceId() != supplied.front().getHand().front().getInstanceId());
    }
    assert(publicController.playCard("player-one", started.getHand()[0].getInstanceId(),
        TargetRef(TargetType::Player, "player-one")).isSuccess());
    const auto afterGuard = publicController.getState().getPlayers().front();
    assert(afterGuard.getDiscardPileCount() == 1);
    assert(afterGuard.getDiscardPile().front().getInstanceId() == started.getHand()[0].getInstanceId());
    assert(afterGuard.getDeck() == rewardedDeck);  // Playing does not delete from the persistent deck.
    assert(publicController.endTurn("player-one").isSuccess());
    const auto nextPlayers = publicController.getState().getPlayers();
    assert(publicController.startBattle(createDemoBattleConfig(), nextPlayers).isSuccess());
    const auto second = publicController.getState().getPlayers().front();
    assert(second.getHp() == nextPlayers.front().getHp());
    assert(second.getDeck() == rewardedDeck && second.getRelics() == rewardedRelics);
    assert(second.getHand().front().getInstanceId() > nextPlayers.front().getHand().back().getInstanceId());
    assert(second.getDiscardPile().empty());

    // Adapter display must also use the updated PlayerState, not initial PlayerConfig.
    BattlePresentationSession rewarded(std::unique_ptr<IBattleController>(new DemoBattleController(content)),
        content, createDemoBattleConfig(), nextPlayers, "player-one");
    assert(rewarded.state().hp == nextPlayers.front().getHp());
    assert(rewarded.state().hand.size() == rewardedDeck.size());
    assert(rewarded.state().relicNames == content->findRelic("ring")->getName());

    auto session = createDemoBattleSession();
    auto& demo = *session;
    auto before = demo.state();
    assert(before.localPlayerId == "player-one");
    assert(before.hand[0].instanceId > UINT32_MAX);
    assert(before.hand.size() > 5);  // The UI fixture must exercise hand pagination.
    auto invalid = play(demo, before.hand[3].instanceId, "enemy-slime-a");  // Cost 4, energy 3.
    assert(!demo.submit(invalid).accepted);
    expectUnchanged(before, demo.state());
    invalid = play(demo, before.hand[0].instanceId, "missing-enemy");
    assert(!demo.submit(invalid).accepted);
    expectUnchanged(before, demo.state());
    invalid = play(demo, before.hand[1].instanceId, "enemy-slime-a");  // Self card, enemy target.
    assert(!demo.submit(invalid).accepted);
    expectUnchanged(before, demo.state());
    invalid = play(demo, before.hand[0].instanceId, "enemy-slime-a");
    invalid.playerId = "other-player";
    assert(!demo.submit(invalid).accepted);
    expectUnchanged(before, demo.state());

    auto command = play(demo, before.hand[0].instanceId, "enemy-slime-a");
    assert(demo.submit(command).accepted);
    assert(demo.state().energy == before.energy - before.hand[0].cost);
    assert(demo.state().enemies[0].hp == before.enemies[0].hp - before.hand[0].primaryValue);
    before = demo.state();
    assert(!demo.submit(command).accepted);  // Duplicate/stale request.
    expectUnchanged(before, demo.state());
    command.expectedVersion = demo.state().version;
    assert(!demo.submit(command).accepted);  // Removed instance cannot be reused.
    expectUnchanged(before, demo.state());

    const CardInstanceId guardId = demo.state().hand[0].instanceId;
    assert(demo.submit(play(demo, guardId, "player-one")).accepted);
    assert(demo.state().shield == 5);
    const CardInstanceId oldId = demo.state().hand[0].instanceId;
    assert(demo.submit(endTurn(demo)).accepted);
    assert(demo.state().turn == 2 && demo.state().energy == 3);
    assert(demo.state().hand[0].instanceId != oldId);
    assert(demo.state().enemies[1].shield == 6);
    before = demo.state();
    assert(demo.submit(play(demo, before.hand[0].instanceId, "enemy-goblin-b")).accepted);
    assert(demo.state().enemies[1].hp == before.enemies[1].hp);  // Shield absorbed the hit.
    assert(demo.state().enemies[1].shield == 0);

    const int previousVersion = demo.state().version;
    demo.reset();
    assert(demo.state().version > previousVersion);
    assert(demo.state().hp == 62 && demo.state().hand.size() == 8);
    for (int step = 0; step < 200 && !demo.state().finished; ++step) {
        EnemyId targetId;
        for (const auto& enemy : demo.state().enemies) {
            if (enemy.hp > 0) { targetId = enemy.id; break; }
        }
        CardInstanceId cardId = 0;
        int bestValue = 0;
        for (const auto& card : demo.state().hand) {
            if (card.target == TargetType::Enemy && card.cost <= demo.state().energy && card.primaryValue > bestValue) {
                cardId = card.instanceId;
                bestValue = card.primaryValue;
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
    std::cout << "Prototype session checks passed: V1.3 mapping, persistent HP/deck/relics, temporary reset, "
        "rejected actions, stale IDs, shield, reset, victory, defeat.\n";
}
