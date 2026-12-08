#pragma once

#include "Network/NetworkManager.h"
#include "Network/RoomProtocolHandler.h"
#include "Network/RoomStateCodec.h"

#include <cstdint>
#include <optional>
#include <queue>
#include <string>


enum class RoomSessionRole
{
    Host,
    Client
};

enum class RoomSessionEventType
{
    Listening,
    Connected,
    RoomStateUpdated,
    CommandRejected,
    StaleStateIgnored,
    Disconnected,
    Error
};

struct RoomSessionEvent
{
    RoomSessionEventType type{RoomSessionEventType::Error};
    std::string detail;
    std::uint64_t requestId{0};
    std::uint64_t stateVersion{0};
};

// Main-thread adapter between NetworkManager and the room protocol layer.
class RoomSessionController
{
public:
    // Creates a host session backed by an authoritative protocol handler.
    RoomSessionController(
        NetworkManager& network,
        RoomProtocolHandler& hostHandler
    );

    // Creates a client session for one stable local player ID.
    RoomSessionController(
        NetworkManager& network,
        std::string clientPlayerId
    );

    RoomSessionRole getRole() const;
    const std::string& getLocalPlayerId() const;

    // Drains currently queued network events. Call once per game frame.
    void update();

    // Sends a client command, or applies and broadcasts a local host command.
    bool submitCommand(
        NetworkMessageType type,
        const std::string& payload = "",
        std::uint64_t requestId = 0
    );

    bool pollEvent(RoomSessionEvent& event);
    const std::optional<RoomSnapshot>& getCurrentRoom() const;
    std::uint64_t getLatestStateVersion() const;

private:
    void handleNetworkEvent(const NetworkEvent& event);
    void handlePacket(const std::string& payload);
    void handleHostRequest(const NetworkMessage& request);
    void publishHostResult(const RoomProtocolResult& result, bool sendToPeer);
    void applyRoomState(const NetworkMessage& message);
    bool sendMessage(const NetworkMessage& message);
    void releaseRemotePlayer();
    void publish(
        RoomSessionEventType type,
        const std::string& detail = "",
        std::uint64_t requestId = 0,
        std::uint64_t stateVersion = 0
    );

    RoomSessionRole role;
    NetworkManager& network;
    RoomProtocolHandler* hostHandler{nullptr};
    std::string localPlayerId;
    std::uint64_t latestStateVersion{0};
    std::optional<RoomSnapshot> currentRoom;
    std::queue<RoomSessionEvent> events;
};
