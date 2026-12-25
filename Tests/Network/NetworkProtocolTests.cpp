#include "Network/NetworkMessage.h"
#include "Network/NetworkEventQueue.h"
#include "Network/NetworkManager.h"
#include "Network/PacketCodec.h"
#include "Network/TcpSocket.h"

#include <array>
#include <chrono>
#include <cstdint>
#include <iostream>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>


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

void testNetworkMessageValidation()
{
    expect(
        NetworkMessage(NetworkMessageType::Ready, "player_1").isValid(),
        "ready message should be valid"
    );
    expect(
        !NetworkMessage(NetworkMessageType::Unknown, "player_1").isValid(),
        "unknown message type should be rejected"
    );
    expect(
        !NetworkMessage(NetworkMessageType::Ready, "").isValid(),
        "message without player ID should be rejected"
    );
    expect(
        NetworkMessage(
            NetworkMessageType::PlayerAction,
            "player_1",
            "play-card",
            42
        ).isValid(),
        "player action with request ID and payload should be valid"
    );
    expect(
        !NetworkMessage(
            NetworkMessageType::PlayerAction,
            "player_1",
            "play-card"
        ).isValid(),
        "player action without request ID should be rejected"
    );
    expect(
        NetworkMessage(
            NetworkMessageType::StateSnapshot,
            "host",
            "state",
            0,
            17
        ).isValid(),
        "state snapshot with a version and payload should be valid"
    );
    expect(
        NetworkMessage(NetworkMessageType::RewardChoice, "player_1", "choice", 43).isValid(),
        "reward choice should require a request ID and payload"
    );
    expect(
        NetworkMessage(NetworkMessageType::AdventureSnapshot, "host", "progress", 0, 18).isValid(),
        "adventure snapshot should require a version and payload"
    );
    expect(
        NetworkMessage(
            NetworkMessageType::SelectCharacter,
            "player_1",
            "ironclad"
        ).isValid(),
        "character selection should require a character payload"
    );
    expect(
        !NetworkMessage(NetworkMessageType::RoomState, "host", "state").isValid(),
        "room state without a version should be rejected"
    );
}

void testNetworkMessageSerialization()
{
    const NetworkMessage original(
        NetworkMessageType::PlayerAction,
        "player_2",
        "{\"cardId\":\"strike\\n1\",\"targetId\":\"enemy_1\"}",
        42,
        17
    );

    const std::string encoded = original.serialize();
    std::string error;
    const auto decoded = NetworkMessage::deserialize(encoded, error);
    expect(decoded.has_value(), "serialized message should deserialize: " + error);
    if (decoded.has_value())
    {
        expect(decoded->getType() == original.getType(), "message type should round-trip");
        expect(decoded->getRequestId() == 42, "request ID should round-trip");
        expect(decoded->getPlayerId() == "player_2", "player ID should round-trip");
        expect(decoded->getStateVersion() == 17, "state version should round-trip");
        expect(decoded->getPayload() == original.getPayload(), "payload should round-trip");
    }

    const NetworkMessage selection(
        NetworkMessageType::SelectCharacter,
        "player_1",
        "ironclad"
    );
    const auto decodedSelection = NetworkMessage::deserialize(selection.serialize(), error);
    expect(
        decodedSelection.has_value() &&
            decodedSelection->getType() == NetworkMessageType::SelectCharacter,
        "select-character message should round-trip"
    );

    const NetworkMessage adventure(
        NetworkMessageType::SelectAdventureNode, "host", R"({"nodeId":"ridge"})", 44);
    const auto decodedAdventure = NetworkMessage::deserialize(adventure.serialize(), error);
    expect(decodedAdventure &&
        decodedAdventure->getType() == NetworkMessageType::SelectAdventureNode &&
        decodedAdventure->getRequestId() == 44,
        "adventure node selection should round-trip"
    );
}

void testInvalidSerializedMessages()
{
    std::string error;
    expect(
        !NetworkMessage::deserialize("{not-json", error).has_value() && !error.empty(),
        "malformed JSON should be rejected with an error"
    );
    expect(
        !NetworkMessage::deserialize(
            R"({"type":"READY","requestId":0,"playerId":"player_1","stateVersion":0})",
            error
        ).has_value(),
        "message with a missing payload field should be rejected"
    );
    expect(
        !NetworkMessage::deserialize(
            R"({"type":"READY","requestId":"0","playerId":"player_1","stateVersion":0,"payload":""})",
            error
        ).has_value(),
        "message with the wrong request ID type should be rejected"
    );
    expect(
        !NetworkMessage::deserialize(
            R"({"type":"NOT_A_MESSAGE","requestId":0,"playerId":"player_1","stateVersion":0,"payload":""})",
            error
        ).has_value(),
        "unknown message type should be rejected"
    );
    expect(
        !NetworkMessage::deserialize(
            R"({"type":"PLAYER_ACTION","requestId":0,"playerId":"player_1","stateVersion":0,"payload":"play-card"})",
            error
        ).has_value(),
        "semantically invalid message should be rejected"
    );

    bool threw = false;
    try
    {
        NetworkMessage(NetworkMessageType::Ready, "").serialize();
    }
    catch (const std::invalid_argument&)
    {
        threw = true;
    }
    expect(threw, "serializing an invalid message should throw");
}

void testPacketEncoding()
{
    PacketCodec codec;
    const auto encoded = codec.encode("abc");
    expect(encoded.size() == 7, "encoded packet should include a 4-byte header");
    expect(
        encoded[0] == 0 && encoded[1] == 0 && encoded[2] == 0 && encoded[3] == 3,
        "packet length should use big-endian byte order"
    );
}

void testSplitPacket()
{
    PacketCodec codec;
    const auto encoded = codec.encode("split-message");
    std::vector<std::string> packets;

    expect(codec.append(encoded.data(), 2, packets), "first partial read should succeed");
    expect(packets.empty(), "partial header should not produce a packet");
    expect(
        codec.append(encoded.data() + 2, encoded.size() - 2, packets),
        "second partial read should succeed"
    );
    expect(
        packets.size() == 1 && packets[0] == "split-message",
        "split packet should be reconstructed"
    );
}

void testCombinedPackets()
{
    PacketCodec codec;
    auto first = codec.encode("one");
    const auto second = codec.encode("two");
    first.insert(first.end(), second.begin(), second.end());

    std::vector<std::string> packets;
    expect(codec.append(first, packets), "combined packet read should succeed");
    expect(
        packets.size() == 2 && packets[0] == "one" && packets[1] == "two",
        "combined TCP read should produce both packets"
    );
}

void testInvalidPacketLengths()
{
    PacketCodec codec(8);
    std::vector<std::string> packets;
    const PacketCodec::ByteBuffer emptyPacket = {0, 0, 0, 0};
    const PacketCodec::ByteBuffer oversizedPacket = {0, 0, 0, 9};

    expect(!codec.append(emptyPacket, packets), "empty packet should be rejected");
    expect(
        !codec.append(oversizedPacket, packets),
        "oversized packet should be rejected"
    );

    bool threw = false;
    try
    {
        codec.encode("");
    }
    catch (const std::invalid_argument&)
    {
        threw = true;
    }
    expect(threw, "encoding an empty payload should throw");
}

void testNetworkEventQueue()
{
    NetworkEventQueue queue;
    queue.push({NetworkEventType::Connected, "", 0, "connected"});
    queue.push({NetworkEventType::PacketReceived, "payload", 0, ""});

    expect(queue.size() == 2, "event queue should report its size");
    const auto events = queue.drain();
    expect(events.size() == 2, "drain should return every queued event");
    expect(
        events[0].type == NetworkEventType::Connected &&
            events[1].payload == "payload",
        "event queue should preserve insertion order"
    );
    expect(queue.size() == 0, "drain should empty the event queue");
}

void testTcpLoopback()
{
#ifdef _WIN32
    std::string error;
    TcpSocket listener;
    expect(
        listener.bindAndListen(0, 1, error),
        "loopback listener should start: " + error
    );
    if (!listener.isValid())
    {
        return;
    }

    const std::uint16_t port = listener.getLocalPort(error);
    expect(port != 0, "listener should receive an ephemeral port: " + error);

    bool serverSucceeded = false;
    std::string serverError;
    std::thread server([&]() {
        std::string peerAddress;
        std::uint16_t peerPort = 0;
        TcpSocket peer = listener.accept(peerAddress, peerPort, serverError);
        if (!peer.isValid())
        {
            return;
        }

        std::array<std::uint8_t, 5> buffer{};
        std::size_t receivedTotal = 0;
        while (receivedTotal < buffer.size())
        {
            const int received = peer.receive(
                buffer.data() + receivedTotal,
                buffer.size() - receivedTotal,
                serverError
            );
            if (received <= 0)
            {
                return;
            }
            receivedTotal += static_cast<std::size_t>(received);
        }

        const std::string request(buffer.begin(), buffer.end());
        const std::string response = request == "hello" ? "world" : "error";
        serverSucceeded = peer.sendAll(
            reinterpret_cast<const std::uint8_t*>(response.data()),
            response.size(),
            serverError
        );
    });

    TcpSocket client;
    const bool connected = client.connect("127.0.0.1", port, error);
    expect(connected, "client should connect to loopback listener: " + error);

    if (connected)
    {
        const std::string request = "hello";
        expect(
            client.sendAll(
                reinterpret_cast<const std::uint8_t*>(request.data()),
                request.size(),
                error
            ),
            "client sendAll should write the full message: " + error
        );

        std::array<std::uint8_t, 5> response{};
        const int received = client.receive(response.data(), response.size(), error);
        expect(received == 5, "client should receive the server reply: " + error);
        expect(
            std::string(response.begin(), response.end()) == "world",
            "loopback response should match"
        );
    }
    else
    {
        listener.close();
    }

    client.shutdown();
    server.join();
    expect(serverSucceeded, "server should receive and reply: " + serverError);
#endif
}

bool waitForEvent(
    NetworkManager& manager,
    NetworkEventType expectedType,
    NetworkEvent& result,
    int timeoutMilliseconds = 2000
)
{
    const auto deadline = std::chrono::steady_clock::now() +
        std::chrono::milliseconds(timeoutMilliseconds);

    while (std::chrono::steady_clock::now() < deadline)
    {
        NetworkEvent event;
        while (manager.pollEvent(event))
        {
            if (event.type == expectedType)
            {
                result = std::move(event);
                return true;
            }
            if (event.type == NetworkEventType::Error)
            {
                std::cerr << "NetworkManager error: " << event.message << '\n';
            }
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }

    return false;
}

void testNetworkManagerLoopback()
{
#ifdef _WIN32
    NetworkManager host;
    NetworkManager client;
    NetworkEvent event;

    expect(host.startHost(0), "network manager host worker should start");
    const bool listening = waitForEvent(host, NetworkEventType::Listening, event);
    expect(listening, "host should publish a listening event");
    if (!listening)
    {
        host.stop();
        return;
    }

    const auto port = static_cast<std::uint16_t>(std::stoul(event.payload));
    expect(
        client.connectToHost("127.0.0.1", port, 1000),
        "client worker should start"
    );
    expect(
        waitForEvent(client, NetworkEventType::Connected, event),
        "client should publish a connected event"
    );
    expect(
        waitForEvent(host, NetworkEventType::Connected, event),
        "host should publish a connected event"
    );

    expect(client.sendPayload("framed-request"), "client should send a framed payload");
    expect(
        waitForEvent(host, NetworkEventType::PacketReceived, event),
        "host should receive the framed payload"
    );
    expect(event.payload == "framed-request", "host payload should match");

    expect(host.sendPayload("framed-response"), "host should send a framed payload");
    expect(
        waitForEvent(client, NetworkEventType::PacketReceived, event),
        "client should receive the framed response"
    );
    expect(event.payload == "framed-response", "client payload should match");

    client.stop();
    host.stop();
    expect(
        client.getState() == ConnectionState::Disconnected &&
            host.getState() == ConnectionState::Disconnected,
        "both managers should stop cleanly"
    );
#endif
}
}

int main()
{
    testNetworkMessageValidation();
    testNetworkMessageSerialization();
    testInvalidSerializedMessages();
    testPacketEncoding();
    testSplitPacket();
    testCombinedPackets();
    testInvalidPacketLengths();
    testNetworkEventQueue();
    testTcpLoopback();
    testNetworkManagerLoopback();

    if (failureCount == 0)
    {
        std::cout << "All network protocol tests passed.\n";
        return 0;
    }

    std::cerr << failureCount << " network protocol test(s) failed.\n";
    return 1;
}
