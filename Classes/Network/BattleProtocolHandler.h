#pragma once

#include "Common/IBattleController.h"
#include "Network/NetworkMessage.h"

#include <cstdint>
#include <string>


struct BattleProtocolResult
{
    bool accepted{false};
    bool stateChanged{false};
    std::string message;
    NetworkMessage response{NetworkMessageType::Error, "invalid", "invalid"};
};

class BattleProtocolHandler
{
public:
    BattleProtocolHandler(
        IBattleController& controller,
        std::string hostPlayerId,
        std::string remotePlayerId,
        std::uint64_t initialStateVersion = 1
    );

    BattleProtocolResult handle(const NetworkMessage& request);
    NetworkMessage makeSnapshot(std::uint64_t requestId = 0) const;
    NetworkMessage makeSnapshotFor(
        const PlayerId& viewerPlayerId,
        std::uint64_t requestId = 0
    ) const;
    std::uint64_t getStateVersion() const;
    const std::string& getHostPlayerId() const;
    const std::string& getRemotePlayerId() const;

private:
    BattleProtocolResult reject(
        const NetworkMessage& request,
        const std::string& code,
        const std::string& message
    ) const;

    IBattleController& controller;
    std::string hostPlayerId;
    std::string remotePlayerId;
    std::uint64_t stateVersion;
};
