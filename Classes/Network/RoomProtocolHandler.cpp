#if defined(_MSC_VER) && !defined(_SILENCE_CXX17_ITERATOR_BASE_CLASS_DEPRECATION_WARNING)
#define _SILENCE_CXX17_ITERATOR_BASE_CLASS_DEPRECATION_WARNING
#endif

#include "Network/RoomProtocolHandler.h"

#include "Network/RoomStateCodec.h"
#include "json/stringbuffer.h"
#include "json/writer.h"

#include <stdexcept>
#include <utility>


RoomProtocolHandler::RoomProtocolHandler(
    RoomManager& room,
    std::string hostPlayerId
)
    : room(room), hostPlayerId(std::move(hostPlayerId))
{
    const RoomPlayerState* host = room.getState().findPlayer(this->hostPlayerId);
    if (this->hostPlayerId.empty() || host == nullptr || !host->isHost())
    {
        throw std::invalid_argument(
            "RoomProtocolHandler requires the authoritative room host ID."
        );
    }
}

RoomProtocolResult RoomProtocolHandler::handle(
    const NetworkMessage& message,
    RoomMessageSource source
)
{
    if (!message.isValid())
    {
        return reject(
            message,
            RoomError::InvalidMessage,
            "Network message failed validation."
        );
    }

    if (source == RoomMessageSource::LocalHost)
    {
        if (message.getPlayerId() != hostPlayerId)
        {
            return reject(
                message,
                RoomError::UnauthorizedPlayer,
                "Local room command must belong to the host."
            );
        }
    }
    else
    {
        if (message.getPlayerId() == hostPlayerId)
        {
            return reject(
                message,
                RoomError::UnauthorizedPlayer,
                "Remote client cannot use the host player ID."
            );
        }
        if (remotePlayerId.empty())
        {
            if (message.getType() != NetworkMessageType::JoinRoom)
            {
                return reject(
                    message,
                    RoomError::UnauthorizedPlayer,
                    "Remote client must join before sending room commands."
                );
            }
        }
        else if (message.getPlayerId() != remotePlayerId)
        {
            return reject(
                message,
                RoomError::UnauthorizedPlayer,
                "Remote command player ID does not match the connected player."
            );
        }
    }

    const std::uint64_t versionBefore = room.getState().getVersion();
    RoomResult operation = RoomResult::Failure(
        RoomError::UnsupportedMessageType,
        "Message type is not a room command."
    );
    switch (message.getType())
    {
    case NetworkMessageType::JoinRoom:
        operation = room.join(message.getPlayerId());
        break;
    case NetworkMessageType::SelectCharacter:
        operation = room.selectCharacter(
            message.getPlayerId(),
            message.getPayload()
        );
        break;
    case NetworkMessageType::Ready:
        operation = room.setReady(message.getPlayerId(), true, message.getPayload());
        break;
    case NetworkMessageType::CancelReady:
        operation = room.setReady(message.getPlayerId(), false);
        break;
    case NetworkMessageType::StartGame:
        operation = room.startGame(message.getPlayerId());
        break;
    case NetworkMessageType::Disconnect:
        operation = room.leave(message.getPlayerId());
        break;
    default:
        break;
    }

    if (!operation.isSuccess())
    {
        return reject(
            message,
            operation.getError(),
            operation.getMessage()
        );
    }

    if (source == RoomMessageSource::RemoteClient &&
        message.getType() == NetworkMessageType::JoinRoom)
    {
        remotePlayerId = message.getPlayerId();
    }
    if (source == RoomMessageSource::RemoteClient &&
        message.getType() == NetworkMessageType::Disconnect)
    {
        remotePlayerId.clear();
    }

    const bool stateChanged = room.getState().getVersion() != versionBefore;
    return {
        true,
        stateChanged,
        RoomError::None,
        operation.getMessage(),
        makeStateResponse(message.getRequestId())
    };
}

const std::string& RoomProtocolHandler::getRemotePlayerId() const
{
    return remotePlayerId;
}

const std::string& RoomProtocolHandler::getHostPlayerId() const
{
    return hostPlayerId;
}

RoomProtocolResult RoomProtocolHandler::reject(
    const NetworkMessage& request,
    RoomError error,
    const std::string& message
) const
{
    return {
        false,
        false,
        error,
        message,
        makeErrorResponse(request.getRequestId(), error, message)
    };
}

NetworkMessage RoomProtocolHandler::makeStateResponse(std::uint64_t requestId) const
{
    const RoomState& state = room.getState();
    return NetworkMessage(
        NetworkMessageType::RoomState,
        hostPlayerId,
        RoomStateCodec::serialize(state),
        requestId,
        state.getVersion()
    );
}

NetworkMessage RoomProtocolHandler::makeErrorResponse(
    std::uint64_t requestId,
    RoomError error,
    const std::string& message
) const
{
    rapidjson::StringBuffer buffer;
    rapidjson::Writer<rapidjson::StringBuffer> writer(buffer);
    writer.StartObject();
    writer.Key("code");
    writer.String(roomErrorCode(error));
    writer.Key("message");
    writer.String(
        message.data(),
        static_cast<rapidjson::SizeType>(message.size())
    );
    writer.EndObject();

    return NetworkMessage(
        NetworkMessageType::Error,
        hostPlayerId,
        std::string(buffer.GetString(), buffer.GetSize()),
        requestId,
        room.getState().getVersion()
    );
}
