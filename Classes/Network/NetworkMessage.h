#pragma once

#include <cstdint>
#include <optional>
#include <string>


// ==================== Network message types ====================

enum class NetworkMessageType
{
    Unknown = 0,
    Connect,
    CreateRoom,
    JoinRoom,
    SelectCharacter,
    Ready,
    CancelReady,
    StartGame,
    RoomState,
    PlayerAction,
    StateSnapshot,
    RewardChoice,
    AdventureSnapshot,
    SelectAdventureNode,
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

    // Serializes a valid message to the stable JSON wire format.
    // Throws std::invalid_argument when the message is not valid.
    std::string serialize() const;

    // Strictly parses and validates a message from the JSON wire format.
    // Returns std::nullopt and a human-readable error for malformed input.
    static std::optional<NetworkMessage> deserialize(
        const std::string& encoded,
        std::string& error
    );
};
