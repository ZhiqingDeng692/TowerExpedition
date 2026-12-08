#include "Network/RoomSessionController.h"

#include <chrono>
#include <cstdint>
#include <iostream>
#include <string>
#include <thread>


namespace
{
int failureCount = 0;

void expect(bool condition, const std::string& description)
{
    if (!condition)
    {
        ++failureCount;
        std::cerr << "FAILED: " << description << '\n';
    }
}

bool waitForEvent(
    RoomSessionController& target,
    RoomSessionEventType expected,
    RoomSessionEvent& result,
    RoomSessionController* peer = nullptr,
    int timeoutMilliseconds = 2500
)
{
    const auto deadline = std::chrono::steady_clock::now() +
        std::chrono::milliseconds(timeoutMilliseconds);
    while (std::chrono::steady_clock::now() < deadline)
    {
        target.update();
        if (peer != nullptr)
        {
            peer->update();
        }

        RoomSessionEvent event;
        while (target.pollEvent(event))
        {
            if (event.type == expected)
            {
                result = std::move(event);
                return true;
            }
            if (event.type == RoomSessionEventType::Error)
            {
                std::cerr << "Session error: " << event.detail << '\n';
            }
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }
    return false;
}

void pumpUntilVersion(
    RoomSessionController& host,
    RoomSessionController& client,
    std::uint64_t expectedVersion
)
{
    const auto deadline = std::chrono::steady_clock::now() +
        std::chrono::milliseconds(2500);
    while (std::chrono::steady_clock::now() < deadline &&
        client.getLatestStateVersion() < expectedVersion)
    {
        host.update();
        client.update();
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }
    expect(
        client.getLatestStateVersion() == expectedVersion,
        "client should reach room version " + std::to_string(expectedVersion)
    );
}

void testHostClientRoomFlow()
{
#ifdef _WIN32
    NetworkManager hostNetwork;
    NetworkManager clientNetwork;
    RoomManager room("host", {"ironclad", "silent"});
    RoomProtocolHandler protocol(room, "host");
    RoomSessionController host(hostNetwork, protocol);
    RoomSessionController client(clientNetwork, "guest");
    RoomSessionEvent event;

    expect(hostNetwork.startHost(0), "host network worker should start");
    expect(
        waitForEvent(host, RoomSessionEventType::Listening, event),
        "host session should report listening"
    );
    if (event.detail.empty())
    {
        hostNetwork.stop();
        return;
    }

    const auto port = static_cast<std::uint16_t>(std::stoul(event.detail));
    expect(
        clientNetwork.connectToHost("127.0.0.1", port, 1000),
        "client network worker should start"
    );
    expect(
        waitForEvent(client, RoomSessionEventType::Connected, event, &host),
        "client session should connect"
    );

    expect(
        client.submitCommand(NetworkMessageType::JoinRoom, "", 1),
        "client should send join command"
    );
    pumpUntilVersion(host, client, 2);
    expect(
        client.getCurrentRoom().has_value() &&
            client.getCurrentRoom()->players.size() == 2,
        "client should receive both room players"
    );

    expect(
        client.submitCommand(NetworkMessageType::SelectCharacter, "silent", 2),
        "client should send character selection"
    );
    pumpUntilVersion(host, client, 3);

    expect(
        host.submitCommand(NetworkMessageType::SelectCharacter, "ironclad", 3),
        "host should select a character"
    );
    pumpUntilVersion(host, client, 4);

    expect(
        host.submitCommand(NetworkMessageType::Ready, "", 4),
        "host should become ready"
    );
    pumpUntilVersion(host, client, 5);
    expect(
        client.submitCommand(NetworkMessageType::Ready, "", 5),
        "client should become ready"
    );
    pumpUntilVersion(host, client, 6);

    expect(
        client.submitCommand(NetworkMessageType::StartGame, "", 6),
        "client start request should be sent"
    );
    expect(
        waitForEvent(
            client,
            RoomSessionEventType::CommandRejected,
            event,
            &host
        ),
        "guest start request should be rejected"
    );
    expect(
        event.detail.find("NOT_HOST") != std::string::npos,
        "guest rejection should contain NOT_HOST"
    );

    expect(
        host.submitCommand(NetworkMessageType::StartGame, "", 7),
        "host should start the ready room"
    );
    pumpUntilVersion(host, client, 7);
    expect(
        client.getCurrentRoom()->phase == RoomPhase::InGame,
        "client should receive in-game room phase"
    );

    const std::string currentPayload = RoomStateCodec::serialize(room.getState());
    const NetworkMessage stale(
        NetworkMessageType::RoomState,
        "host",
        currentPayload,
        8,
        6
    );
    expect(hostNetwork.sendPayload(stale.serialize()), "host should send stale test state");
    expect(
        waitForEvent(
            client,
            RoomSessionEventType::StaleStateIgnored,
            event,
            &host
        ),
        "client should explicitly ignore stale room state"
    );
    expect(client.getLatestStateVersion() == 7, "stale state should not replace version seven");

    clientNetwork.stop();
    expect(
        waitForEvent(host, RoomSessionEventType::Disconnected, event),
        "host should observe abrupt client disconnect"
    );
    expect(!room.getState().isFull(), "disconnect should release guest room slot");
    expect(protocol.getRemotePlayerId().empty(), "disconnect should release remote identity");
    hostNetwork.stop();
#endif
}
}

int main()
{
    testHostClientRoomFlow();

    if (failureCount == 0)
    {
        std::cout << "All room session controller tests passed.\n";
        return 0;
    }

    std::cerr << failureCount << " room session controller test(s) failed.\n";
    return 1;
}
