#pragma once

#include "Network/AdventureActionCodec.h"
#include "Network/AdventureProtocolHandler.h"
#include "Network/AdventureStateCodec.h"
#include "Network/NetworkManager.h"

#include <cstdint>
#include <optional>
#include <queue>
#include <string>


enum class AdventureSessionEventType
{
    Connected,
    SnapshotUpdated,
    ActionRejected,
    PeerLeft,
    Disconnected,
    Error
};

struct AdventureSessionEvent
{
    AdventureSessionEventType type{AdventureSessionEventType::Error};
    std::string detail;
    std::uint64_t requestId{0};
    std::uint64_t stateVersion{0};
};

class AdventureSessionController
{
public:
    AdventureSessionController(NetworkManager& network, AdventureProtocolHandler& hostHandler);
    AdventureSessionController(NetworkManager& network, std::string clientPlayerId);

    void update();
    bool submitRewardChoice(const std::string& offerId,
        const std::optional<CardId>& cardId, const RelicId& relicId, std::uint64_t requestId);
    bool selectNode(const std::string& nodeId, std::uint64_t requestId);
    bool notifyLeaving(std::uint64_t requestId);
    bool pollEvent(AdventureSessionEvent& event);

    bool isHost() const;
    const std::optional<AdventureSnapshot>& getSnapshot() const;
    std::uint64_t getStateVersion() const;

private:
    bool submit(const NetworkMessage& request);
    void handlePacket(const std::string& payload);
    void applySnapshot(const NetworkMessage& message);
    bool sendMessage(const NetworkMessage& message);
    void publish(AdventureSessionEventType type, const std::string& detail = "",
        std::uint64_t requestId = 0, std::uint64_t stateVersion = 0);

    bool host{false};
    NetworkManager& network;
    AdventureProtocolHandler* hostHandler{nullptr};
    std::string localPlayerId;
    std::optional<AdventureSnapshot> snapshot;
    std::uint64_t stateVersion{0};
    std::queue<AdventureSessionEvent> events;
    unsigned int synchronizationTicks{0};
};
