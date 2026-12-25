#pragma once

#include "Network/RoomState.h"

#include <string>
#include <vector>


enum class RoomError
{
    None,
    InvalidPlayerId,
    InvalidCharacterId,
    RoomFull,
    AlreadyJoined,
    PlayerNotFound,
    CharacterUnavailable,
    CharacterRequired,
    NotReady,
    NotHost,
    RoomNotReady,
    RoomNotWaiting,
    RoomClosed,
    InvalidMessage,
    UnauthorizedPlayer,
    UnsupportedMessageType
};

// Returns a stable protocol-facing code for a room error.
const char* roomErrorCode(RoomError error);

class RoomResult
{
public:
    static RoomResult Success(const std::string& message = "");
    static RoomResult Failure(RoomError error, const std::string& message);

    bool isSuccess() const;
    RoomError getError() const;
    const std::string& getMessage() const;

private:
    RoomResult(bool success, RoomError error, std::string message);

    bool success;
    RoomError error;
    std::string message;
};

// Owns the authoritative room state. Call this class only on the host.
class RoomManager
{
public:
    explicit RoomManager(
        const std::string& hostPlayerId,
        std::vector<std::string> allowedCharacterIds = {}
    );

    const RoomState& getState() const;
    RoomResult join(const std::string& playerId);
    RoomResult leave(const std::string& playerId);
    RoomResult selectCharacter(
        const std::string& playerId,
        const std::string& characterId
    );
    RoomResult setReady(const std::string& playerId, bool ready, const std::string& starter = {});
    RoomResult startGame(const std::string& requesterId);
    bool canStart() const;

private:
    bool isCharacterAllowed(const std::string& characterId) const;
    bool isCharacterTaken(
        const std::string& characterId,
        const std::string& exceptPlayerId
    ) const;
    void markChanged();

    RoomState state;
    std::vector<std::string> allowedCharacterIds;
};
