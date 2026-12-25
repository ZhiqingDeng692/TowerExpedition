#pragma once

#include "Network/NetworkMessage.h"
#include "Network/RoomManager.h"

#include <string>


enum class RoomMessageSource
{
    LocalHost,
    RemoteClient
};

struct RoomProtocolResult
{
    bool accepted;
    bool stateChanged;
    RoomError error;
    std::string message;
    NetworkMessage response;
};

// Converts validated room protocol messages into authoritative RoomManager calls.
// Call this class on the host game thread, never from the socket worker thread.
class RoomProtocolHandler
{
public:
    RoomProtocolHandler(RoomManager& room, std::string hostPlayerId);

    RoomProtocolResult handle(
        const NetworkMessage& message,
        RoomMessageSource source
    );

    const std::string& getRemotePlayerId() const;
    const std::string& getHostPlayerId() const;

    NetworkMessage makeErrorResponse(
        std::uint64_t requestId,
        RoomError error,
        const std::string& message
    ) const;

private:
    RoomProtocolResult reject(
        const NetworkMessage& request,
        RoomError error,
        const std::string& message
    ) const;
    NetworkMessage makeStateResponse(std::uint64_t requestId) const;

    RoomManager& room;
    std::string hostPlayerId;
    std::string remotePlayerId;
};
