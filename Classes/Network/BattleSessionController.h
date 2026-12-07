#pragma once

#include "Network/BattleActionCodec.h"
#include "Network/BattleProtocolHandler.h"
#include "Network/BattleSnapshotStore.h"
#include "Network/NetworkManager.h"

#include <cstdint>
#include <queue>
#include <string>


enum class BattleSessionRole
{
    Host,
    Client
};

enum class BattleSessionEventType
{
    Connected,
    SnapshotUpdated,
    ActionRejected,
    StaleSnapshotIgnored,
    PeerLeft,
    Disconnected,
    Error
};

struct BattleSessionEvent
{
    BattleSessionEventType type{BattleSessionEventType::Error};
    std::string detail;
    std::uint64_t requestId{0};
    std::uint64_t stateVersion{0};
};

// Main-thread adapter for authoritative battle actions and snapshots.
// Create it after the room enters IN_GAME and stop polling the room session.
class BattleSessionController
{
public:
    BattleSessionController(NetworkManager& network, BattleProtocolHandler& hostHandler);
    BattleSessionController(NetworkManager& network, std::string clientPlayerId);

    void update();
    bool submitAction(const BattleAction& action, std::uint64_t requestId);
    bool notifyLeaving(std::uint64_t requestId);
    bool pollEvent(BattleSessionEvent& event);

    BattleSessionRole getRole() const;
    const std::string& getLocalPlayerId() const;
    const BattleSnapshotStore& getSnapshotStore() const;

private:
    void handlePacket(const std::string& payload);
    void applySnapshot(const NetworkMessage& message);
    bool sendMessage(const NetworkMessage& message);
    void publish(BattleSessionEventType type, const std::string& detail = "",
        std::uint64_t requestId = 0, std::uint64_t stateVersion = 0);

    BattleSessionRole role;
    NetworkManager& network;
    BattleProtocolHandler* hostHandler{nullptr};
    std::string localPlayerId;
    BattleSnapshotStore snapshots;
    std::queue<BattleSessionEvent> events;
    unsigned int synchronizationTicks{0};
};
