#pragma once

#include "Adventure/MultiplayerRunCoordinator.h"
#include "Network/NetworkMessage.h"

#include <cstdint>
#include <string>


struct AdventureProtocolResult
{
    bool accepted{false};
    bool stateChanged{false};
    std::string message;
    NetworkMessage response{NetworkMessageType::Error, "invalid", "invalid"};
};

class AdventureProtocolHandler
{
public:
    AdventureProtocolHandler(
        tower::adventure::MultiplayerRunCoordinator& coordinator,
        std::string hostPlayerId,
        std::string remotePlayerId,
        std::uint64_t initialStateVersion = 1
    );

    AdventureProtocolResult handle(const NetworkMessage& request);
    NetworkMessage makeSnapshotFor(
        const PlayerId& viewerPlayerId,
        std::uint64_t requestId = 0
    ) const;
    std::uint64_t getStateVersion() const;
    const std::string& getHostPlayerId() const;
    const std::string& getRemotePlayerId() const;

private:
    AdventureProtocolResult reject(
        const NetworkMessage& request,
        const std::string& code,
        const std::string& message
    ) const;

    tower::adventure::MultiplayerRunCoordinator& coordinator;
    std::string hostPlayerId;
    std::string remotePlayerId;
    std::string selectedNodeId;
    std::uint64_t stateVersion;
};
