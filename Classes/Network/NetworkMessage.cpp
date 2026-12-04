#include "Network/NetworkMessage.h"


NetworkMessage::NetworkMessage(
    NetworkMessageType type,
    const std::string& playerId,
    const std::string& payload,
    std::uint64_t requestId,
    std::uint64_t stateVersion
)
    : type(type),
    requestId(requestId),
    playerId(playerId),
    stateVersion(stateVersion),
    payload(payload)
{
}

NetworkMessageType NetworkMessage::getType() const
{
    return type;
}

std::uint64_t NetworkMessage::getRequestId() const
{
    return requestId;
}

const std::string& NetworkMessage::getPlayerId() const
{
    return playerId;
}

std::uint64_t NetworkMessage::getStateVersion() const
{
    return stateVersion;
}

const std::string& NetworkMessage::getPayload() const
{
    return payload;
}

bool NetworkMessage::isValid() const
{
    if (playerId.empty())
    {
        return false;
    }

    switch (type)
    {
    case NetworkMessageType::Connect:
    case NetworkMessageType::CreateRoom:
    case NetworkMessageType::JoinRoom:
    case NetworkMessageType::Ready:
    case NetworkMessageType::CancelReady:
    case NetworkMessageType::StartGame:
    case NetworkMessageType::Disconnect:
        return true;

    case NetworkMessageType::RoomState:
        return !payload.empty();

    case NetworkMessageType::PlayerAction:
        return requestId > 0 && !payload.empty();

    case NetworkMessageType::StateSnapshot:
        return stateVersion > 0 && !payload.empty();

    case NetworkMessageType::ActionRejected:
        return requestId > 0 && !payload.empty();

    case NetworkMessageType::Error:
        return !payload.empty();

    case NetworkMessageType::Unknown:
    default:
        return false;
    }
}
