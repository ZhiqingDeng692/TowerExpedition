#pragma once

#include <cstdint>
#include <string>


// ==================== Network message types ====================

enum class NetworkMessageType
{
    Unknown = 0,
    Connect,
    CreateRoom,
    JoinRoom,
    Ready,
    CancelReady,
    StartGame,
    RoomState,
    PlayerAction,
    StateSnapshot,
    ActionRejected,
    Disconnect,
    Error
};


// ==================== Network message ====================

class NetworkMessage
{
private:
    NetworkMessageType type;
    std::uint64_t requestId;
    std::string playerId;
    std::uint64_t stateVersion;
    std::string payload;

public:
    NetworkMessage(
        NetworkMessageType type,
        const std::string& playerId,
        const std::string& payload = "",
        std::uint64_t requestId = 0,
        std::uint64_t stateVersion = 0
    );

    // Returns the kind of message.
    NetworkMessageType getType() const;

    // Returns the request ID. Zero means that this message is not tied to a request.
    std::uint64_t getRequestId() const;

    // Returns the stable player ID of the sender.
    const std::string& getPlayerId() const;

    // Returns the authoritative state version. Zero means not applicable.
    std::uint64_t getStateVersion() const;

    // Returns the message-specific payload.
    const std::string& getPayload() const;

    // Checks the common envelope and the fields required by this message type.
    bool isValid() const;
};
