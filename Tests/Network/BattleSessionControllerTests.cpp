#include "Network/BattleSessionController.h"

#include <chrono>
#include <cstdint>
#include <iostream>
#include <string>
#include <thread>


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

PlayerState player(const std::string& id, CardInstanceId instanceId)
{
    return PlayerState(id, "character_warrior", 80, 80, 0, 0, 3, 3,
        {"card_strike"}, {}, {CardInstanceState(instanceId, "card_strike")},
        {}, {}, {});
}

class FakeController : public IBattleController
{
public:
    ActionResult startBattle(const BattleConfig&, const std::vector<PlayerState>&) override
    { return ActionResult::Success(); }
    ActionResult playCard(const PlayerId&, CardInstanceId, const TargetRef&) override
    { return ActionResult::Success("card accepted"); }
    ActionResult endTurn(const PlayerId&) override
    { return ActionResult::Success("turn ended"); }
    const BattleState& getState() const override { return state; }
    bool isFinished() const override { return false; }

    BattleState state{1, "host", BattlePhase::PlayerTurn,
        {player("host", 1), player("guest", 2)},
        {EnemyState("enemy_1", "enemy_bandit", 34, 34, 0, 0,
            EnemyIntent(EnemyActionType::Attack, 7))},
        BattleResultType::None};
};

bool waitForNetworkState(NetworkManager& first, NetworkManager& second)
{
    const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(2);
    while (std::chrono::steady_clock::now() < deadline)
    {
        if (first.getState() == ConnectionState::Connected &&
            second.getState() == ConnectionState::Connected)
            return true;
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }
    return false;
}

bool waitForEvent(BattleSessionController& host, BattleSessionController& client,
    BattleSessionController& target, BattleSessionEventType type,
    BattleSessionEvent& result)
{
    const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(2);
    while (std::chrono::steady_clock::now() < deadline)
    {
        host.update();
        client.update();
        BattleSessionEvent event;
        while (target.pollEvent(event))
        {
            if (event.type == type)
            {
                result = std::move(event);
                return true;
            }
            if (event.type == BattleSessionEventType::Error)
                std::cerr << "Session error: " << event.detail << '\n';
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }
    return false;
}

void testBattleSessionFlow()
{
#ifdef _WIN32
    NetworkManager hostNetwork;
    NetworkManager clientNetwork;
    expect(hostNetwork.startHost(0), "battle host should start");

    NetworkEvent listening;
    const auto listenDeadline = std::chrono::steady_clock::now() + std::chrono::seconds(2);
    while (std::chrono::steady_clock::now() < listenDeadline)
    {
        if (hostNetwork.pollEvent(listening) && listening.type == NetworkEventType::Listening)
            break;
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }
    expect(listening.type == NetworkEventType::Listening && !listening.payload.empty(),
        "battle host should publish its port");
    if (listening.payload.empty()) return;

    const auto port = static_cast<std::uint16_t>(std::stoul(listening.payload));
    expect(clientNetwork.connectToHost("127.0.0.1", port, 1000),
        "battle client should start connecting");
    expect(waitForNetworkState(hostNetwork, clientNetwork),
        "battle TCP peers should connect");

    FakeController controller;
    BattleProtocolHandler protocol(controller, "host", "guest", 1);
    BattleSessionController host(hostNetwork, protocol);
    BattleSessionController client(clientNetwork, "guest");
    BattleSessionEvent event;
    expect(waitForEvent(host, client, client,
        BattleSessionEventType::SnapshotUpdated, event),
        "client should receive the initial battle snapshot");
    expect(client.getSnapshotStore().getLatestVersion() == 1,
        "initial battle snapshot should have version one");
    const auto& clientState = client.getSnapshotStore().getState();
    expect(clientState && clientState->getPlayers().size() == 2 &&
        clientState->getPlayers()[0].getHand().empty() &&
        clientState->getPlayers()[1].getHand().size() == 1,
        "client snapshot should expose only the client's private hand");
    const auto& hostState = host.getSnapshotStore().getState();
    expect(hostState && hostState->getPlayers().size() == 2 &&
        hostState->getPlayers()[0].getHand().size() == 1 &&
        hostState->getPlayers()[1].getHand().empty(),
        "host snapshot should expose only the host's private hand");

    BattleAction endTurn;
    endTurn.type = BattleActionType::EndTurn;
    expect(client.submitAction(endTurn, 20), "client should send a battle action");
    expect(waitForEvent(host, client, client,
        BattleSessionEventType::SnapshotUpdated, event),
        "client should receive the authoritative action snapshot");
    expect(client.getSnapshotStore().getLatestVersion() == 2,
        "accepted action should advance client battle version");
    const auto& updatedClientState = client.getSnapshotStore().getState();
    const auto& updatedHostState = host.getSnapshotStore().getState();
    expect(updatedClientState && updatedClientState->getPlayers()[0].getHand().empty() &&
        updatedClientState->getPlayers()[1].getHand().size() == 1,
        "remote action response should remain filtered for the client");
    expect(updatedHostState && updatedHostState->getPlayers()[0].getHand().size() == 1 &&
        updatedHostState->getPlayers()[1].getHand().empty(),
        "remote action should refresh a separately filtered host snapshot");

    expect(client.notifyLeaving(21), "client should send a normal leave notification");
    expect(waitForEvent(host, client, host,
        BattleSessionEventType::PeerLeft, event),
        "host should distinguish a normal peer leave");

    clientNetwork.stop();
    hostNetwork.stop();
#endif
}
}

int main()
{
    testBattleSessionFlow();
    if (failures == 0)
    {
        std::cout << "All battle session controller tests passed.\n";
        return 0;
    }
    std::cerr << failures << " battle session controller test(s) failed.\n";
    return 1;
}
