#include "Network/BattleActionCodec.h"
#include "Network/BattleProtocolHandler.h"
#include "Network/BattleSnapshotStore.h"
#include "Network/BattleStateCodec.h"
#include "Content/GameContentProvider.h"
#include "Core/BattleEngine.h"

#include <iostream>
#include <string>


namespace
{
int failures = 0;

void expect(bool condition, const std::string& description)
{
    if (!condition)
    {
        ++failures;
        std::cerr << "FAILED: " << description << '\n';
    }
}

PlayerState player(const std::string& id, CardInstanceId cardId)
{
    return PlayerState(id, "ironclad", 70, 80, 3, 0, 2, 3,
        {"strike"}, {"burning_blood"},
        {CardInstanceState(cardId, "strike")}, {}, {}, {});
}

BattleState state()
{
    return BattleState(2, "host", BattlePhase::PlayerTurn,
        {player("host", 101), player("guest", 202)},
        {EnemyState("slime-1", "slime", 18, 24, 0, 1,
            EnemyIntent(EnemyActionType::Attack, 6, {TargetRef(TargetType::Player, "host")}))},
        BattleResultType::None);
}

class FakeBattleController : public IBattleController
{
public:
    ActionResult startBattle(const BattleConfig&, const std::vector<PlayerState>&) override
    {
        return ActionResult::Success();
    }

    ActionResult playCard(const PlayerId& playerId, CardInstanceId cardId, const TargetRef& target) override
    {
        lastPlayer = playerId;
        lastCard = cardId;
        lastTarget = target;
        return nextResult;
    }

    ActionResult endTurn(const PlayerId& playerId) override
    {
        lastPlayer = playerId;
        ++endTurnCalls;
        return nextResult;
    }

    const BattleState& getState() const override { return battleState; }
    bool isFinished() const override { return false; }

    BattleState battleState{state()};
    ActionResult nextResult{ActionResult::Success("accepted")};
    std::string lastPlayer;
    CardInstanceId lastCard{0};
    TargetRef lastTarget;
    int endTurnCalls{0};
};

void testActionCodec()
{
    BattleAction original;
    original.type = BattleActionType::PlayCard;
    original.cardInstanceId = 101;
    original.target = TargetRef(TargetType::Enemy, "slime-1");
    std::string error;
    const auto decoded = BattleActionCodec::deserialize(BattleActionCodec::serialize(original), error);
    expect(decoded.has_value(), "play-card action should round-trip: " + error);
    if (decoded)
    {
        expect(decoded->cardInstanceId == 101, "card instance ID should round-trip");
        expect(decoded->target.getType() == TargetType::Enemy, "target type should round-trip");
        expect(decoded->target.getId() == "slime-1", "target ID should round-trip");
    }
    expect(!BattleActionCodec::deserialize(
        R"({"action":"PLAY_CARD","cardInstanceId":1,"targetType":"ENEMY","targetId":""})", error),
        "empty enemy target ID should be rejected");
}

void testStateCodec()
{
    std::string error;
    const auto decoded = BattleStateCodec::deserialize(BattleStateCodec::serialize(state()), error);
    expect(decoded.has_value(), "battle state should round-trip: " + error);
    if (decoded)
    {
        expect(decoded->getRound() == 2, "round should round-trip");
        expect(decoded->getPlayers().size() == 2, "players should round-trip");
        expect(decoded->getEnemies().size() == 1, "enemies should round-trip");
        expect(decoded->getEnemies()[0].getIntent().getValue() == 6, "enemy intent should round-trip");
    }
    expect(!BattleStateCodec::deserialize("{}", error), "incomplete state should be rejected");

    const auto guestView = BattleStateCodec::deserialize(
        BattleStateCodec::serializeForPlayer(state(), "guest"), error);
    expect(guestView.has_value(), "filtered guest snapshot should deserialize: " + error);
    if (guestView && guestView->getPlayers().size() == 2)
    {
        expect(guestView->getPlayers()[0].getHand().empty() &&
            guestView->getPlayers()[0].getDeck().empty(),
            "guest snapshot should hide the host hand and deck");
        expect(guestView->getPlayers()[1].getHand().size() == 1 &&
            guestView->getPlayers()[1].getHand()[0].getInstanceId() == 202,
            "guest snapshot should preserve the guest private card state");
    }
}

void testAuthorityAndRejection()
{
    FakeBattleController controller;
    BattleProtocolHandler handler(controller, "host", "guest", 5);
    const auto synchronized = handler.handle(
        NetworkMessage(NetworkMessageType::Connect, "guest", "", 9));
    expect(synchronized.accepted && !synchronized.stateChanged,
        "battle client should request the initial snapshot without changing state");
    expect(synchronized.response.getType() == NetworkMessageType::StateSnapshot &&
        synchronized.response.getStateVersion() == 5,
        "initial synchronization should return the current snapshot version");
    std::string snapshotError;
    const auto synchronizedState = BattleStateCodec::deserialize(
        synchronized.response.getPayload(), snapshotError);
    expect(synchronizedState.has_value(),
        "filtered synchronization snapshot should deserialize: " + snapshotError);
    if (synchronizedState && synchronizedState->getPlayers().size() == 2)
    {
        expect(synchronizedState->getPlayers()[0].getHand().empty(),
            "remote synchronization should hide the host hand");
        expect(synchronizedState->getPlayers()[1].getHand().size() == 1,
            "remote synchronization should include the remote player's hand");
    }
    BattleAction play;
    play.type = BattleActionType::PlayCard;
    play.cardInstanceId = 202;
    play.target = TargetRef(TargetType::Enemy, "slime-1");
    const auto accepted = handler.handle(NetworkMessage(NetworkMessageType::PlayerAction,
        "guest", BattleActionCodec::serialize(play), 10));
    expect(accepted.accepted, "valid player action should be accepted");
    expect(controller.lastPlayer == "guest" && controller.lastCard == 202,
        "authoritative controller should receive the action");
    expect(accepted.response.getType() == NetworkMessageType::StateSnapshot,
        "successful action should return a snapshot");
    expect(accepted.response.getStateVersion() == 6, "successful action should increment version");

    controller.nextResult = ActionResult::Failure(ActionError::NotYourTurn, "wait for your turn");
    const auto rejected = handler.handle(NetworkMessage(NetworkMessageType::PlayerAction,
        "guest", BattleActionCodec::serialize(BattleAction{}), 11));
    expect(!rejected.accepted, "controller rejection should propagate");
    expect(rejected.response.getType() == NetworkMessageType::ActionRejected,
        "failed action should return ACTION_REJECTED");
    expect(rejected.response.getPayload().find("NOT_YOUR_TURN") != std::string::npos,
        "rejection should contain a stable error code");
    expect(handler.getStateVersion() == 6, "rejected action should not increment version");

    const auto stranger = handler.handle(NetworkMessage(NetworkMessageType::PlayerAction,
        "stranger", BattleActionCodec::serialize(BattleAction{}), 12));
    expect(!stranger.accepted && stranger.response.getPayload().find("UNAUTHORIZED_PLAYER") != std::string::npos,
        "unknown player should be rejected before controller execution");
}

void testSnapshotVersionFilter()
{
    FakeBattleController controller;
    BattleProtocolHandler handler(controller, "host", "guest", 3);
    BattleSnapshotStore store;
    std::string error;
    expect(store.apply(handler.makeSnapshot(), error) == SnapshotApplyResult::Applied,
        "first snapshot should be applied: " + error);
    expect(store.getLatestVersion() == 3, "snapshot version should be stored");
    expect(store.apply(handler.makeSnapshot(), error) == SnapshotApplyResult::Stale,
        "same-version snapshot should be ignored");
    const NetworkMessage malformed(NetworkMessageType::StateSnapshot, "host", "{}", 0, 4);
    expect(store.apply(malformed, error) == SnapshotApplyResult::Invalid,
        "newer malformed snapshot should be rejected");
    expect(store.getLatestVersion() == 3, "malformed snapshot must not advance version");
}

void testRealBattleEngineIntegration()
{
    GameContentProvider content;
    BattleEngine engine(content);
    const std::vector<PlayerState> players = {
        PlayerState("host", "character_warrior", 80, 80, 0, 0, 3, 3,
            {"card_strike"}, {}, {}, {}, {}, {}),
        PlayerState("guest", "character_ranger", 70, 70, 0, 0, 3, 3,
            {"card_strike"}, {}, {}, {}, {}, {})
    };
    const auto started = engine.startBattle(
        BattleConfig({EnemyConfig("enemy_1", "enemy_bandit")}, 7), players);
    expect(started.isSuccess(), "real battle engine should start with network scene data");

    BattleProtocolHandler handler(engine, "host", "guest", 1);
    BattleAction strike;
    strike.type = BattleActionType::PlayCard;
    const auto& hand = engine.getState().getPlayers().front().getHand();
    expect(hand.size() == 1, "engine should deal the host card");
    if (hand.empty()) return;
    strike.cardInstanceId = hand.front().getInstanceId();
    strike.target = TargetRef(TargetType::Enemy, "enemy_1");
    const auto result = handler.handle(NetworkMessage(NetworkMessageType::PlayerAction,
        "host", BattleActionCodec::serialize(strike), 30));
    expect(result.accepted, "real battle engine should accept a valid network card action");
    expect(result.response.getStateVersion() == 2,
        "real engine action should produce the next authoritative version");

    std::string error;
    const auto snapshot = BattleStateCodec::deserialize(result.response.getPayload(), error);
    expect(snapshot.has_value(), "real engine snapshot should deserialize: " + error);
    if (snapshot && !snapshot->getEnemies().empty())
    {
        expect(snapshot->getEnemies().front().getHp() == 28,
            "card_strike should reduce the official bandit from 34 HP to 28 HP");
        expect(snapshot->getPlayers().front().getEnergy() == 2,
            "card_strike should consume one energy in the authoritative snapshot");
    }
}
}

int main()
{
    testActionCodec();
    testStateCodec();
    testAuthorityAndRejection();
    testSnapshotVersionFilter();
    testRealBattleEngineIntegration();

    if (failures == 0)
    {
        std::cout << "All battle protocol tests passed.\n";
        return 0;
    }
    std::cerr << failures << " battle protocol test(s) failed.\n";
    return 1;
}
