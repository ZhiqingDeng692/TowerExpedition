#include "Network/RoomSessionController.h"

#include <stdexcept>
#include <utility>


RoomSessionController::RoomSessionController(
    NetworkManager& network,
    RoomProtocolHandler& hostHandler
)
    : role(RoomSessionRole::Host),
      network(network),
      hostHandler(&hostHandler),
      localPlayerId(hostHandler.getHostPlayerId())
{
}

RoomSessionController::RoomSessionController(
    NetworkManager& network,
    std::string clientPlayerId
)
    : role(RoomSessionRole::Client),
      network(network),
      localPlayerId(std::move(clientPlayerId))
{
    if (localPlayerId.empty())
    {
        throw std::invalid_argument("Client player ID must not be empty.");
    }
}

RoomSessionRole RoomSessionController::getRole() const
{
    return role;
}

const std::string& RoomSessionController::getLocalPlayerId() const
{
    return localPlayerId;
}

void RoomSessionController::update()
{
    NetworkEvent event;
    while (network.pollEvent(event))
    {
        handleNetworkEvent(event);
    }
}

bool RoomSessionController::submitCommand(
    NetworkMessageType type,
    const std::string& payload,
    std::uint64_t requestId
)
{
    const NetworkMessage request(
        type,
        localPlayerId,
        payload,
        requestId
    );
    if (!request.isValid())
    {
        publish(
            RoomSessionEventType::Error,
            "Room command failed validation.",
            requestId
        );
        return false;
    }

    if (role == RoomSessionRole::Host)
    {
        const RoomProtocolResult result = hostHandler->handle(
            request,
            RoomMessageSource::LocalHost
        );
        publishHostResult(result, result.accepted && result.stateChanged);
        return result.accepted;
    }

    return sendMessage(request);
}

bool RoomSessionController::pollEvent(RoomSessionEvent& event)
{
    if (events.empty())
    {
        return false;
    }
    event = std::move(events.front());
    events.pop();
    return true;
}

const std::optional<RoomSnapshot>& RoomSessionController::getCurrentRoom() const
{
    return currentRoom;
}

std::uint64_t RoomSessionController::getLatestStateVersion() const
{
    return latestStateVersion;
}

void RoomSessionController::handleNetworkEvent(const NetworkEvent& event)
{
    switch (event.type)
    {
    case NetworkEventType::Listening:
        publish(RoomSessionEventType::Listening, event.payload);
        break;
    case NetworkEventType::Connected:
        publish(RoomSessionEventType::Connected, event.payload);
        break;
    case NetworkEventType::PacketReceived:
        handlePacket(event.payload);
        break;
    case NetworkEventType::Disconnected:
        releaseRemotePlayer();
        publish(RoomSessionEventType::Disconnected, event.message);
        break;
    case NetworkEventType::Error:
        releaseRemotePlayer();
        publish(RoomSessionEventType::Error, event.message);
        break;
    }
}

void RoomSessionController::handlePacket(const std::string& payload)
{
    std::string error;
    const auto message = NetworkMessage::deserialize(payload, error);
    if (!message.has_value())
    {
        publish(RoomSessionEventType::Error, error);
        if (role == RoomSessionRole::Host)
        {
            sendMessage(hostHandler->makeErrorResponse(
                0,
                RoomError::InvalidMessage,
                error
            ));
        }
        return;
    }

    if (role == RoomSessionRole::Host)
    {
        handleHostRequest(*message);
        return;
    }

    if (message->getType() == NetworkMessageType::RoomState)
    {
        applyRoomState(*message);
    }
    else if (message->getType() == NetworkMessageType::Error)
    {
        publish(
            RoomSessionEventType::CommandRejected,
            message->getPayload(),
            message->getRequestId(),
            message->getStateVersion()
        );
    }
    else
    {
        publish(
            RoomSessionEventType::Error,
            "Client received an unsupported room response.",
            message->getRequestId(),
            message->getStateVersion()
        );
    }
}

void RoomSessionController::handleHostRequest(const NetworkMessage& request)
{
    const RoomProtocolResult result = hostHandler->handle(
        request,
        RoomMessageSource::RemoteClient
    );
    publishHostResult(result, true);
}

void RoomSessionController::publishHostResult(
    const RoomProtocolResult& result,
    bool sendToPeer
)
{
    if (sendToPeer && network.getState() == ConnectionState::Connected)
    {
        sendMessage(result.response);
    }

    if (result.accepted)
    {
        applyRoomState(result.response);
    }
    else
    {
        publish(
            RoomSessionEventType::CommandRejected,
            result.response.getPayload(),
            result.response.getRequestId(),
            result.response.getStateVersion()
        );
    }
}

void RoomSessionController::applyRoomState(const NetworkMessage& message)
{
    if (message.getStateVersion() <= latestStateVersion)
    {
        publish(
            RoomSessionEventType::StaleStateIgnored,
            "Ignored stale room state.",
            message.getRequestId(),
            message.getStateVersion()
        );
        return;
    }

    std::string error;
    auto snapshot = RoomStateCodec::deserialize(
        message.getPayload(),
        message.getStateVersion(),
        error
    );
    if (!snapshot.has_value())
    {
        publish(
            RoomSessionEventType::Error,
            error,
            message.getRequestId(),
            message.getStateVersion()
        );
        return;
    }

    latestStateVersion = message.getStateVersion();
    currentRoom = std::move(snapshot);
    publish(
        RoomSessionEventType::RoomStateUpdated,
        "Room state updated.",
        message.getRequestId(),
        latestStateVersion
    );
}

bool RoomSessionController::sendMessage(const NetworkMessage& message)
{
    if (network.getState() != ConnectionState::Connected)
    {
        publish(
            RoomSessionEventType::Error,
            "Cannot send a room message while disconnected.",
            message.getRequestId(),
            message.getStateVersion()
        );
        return false;
    }
    if (!network.sendPayload(message.serialize()))
    {
        publish(
            RoomSessionEventType::Error,
            "Failed to send room message.",
            message.getRequestId(),
            message.getStateVersion()
        );
        return false;
    }
    return true;
}

void RoomSessionController::releaseRemotePlayer()
{
    if (role != RoomSessionRole::Host || hostHandler->getRemotePlayerId().empty())
    {
        return;
    }

    const NetworkMessage disconnect(
        NetworkMessageType::Disconnect,
        hostHandler->getRemotePlayerId()
    );
    const auto result = hostHandler->handle(
        disconnect,
        RoomMessageSource::RemoteClient
    );
    publishHostResult(result, false);
}

void RoomSessionController::publish(
    RoomSessionEventType type,
    const std::string& detail,
    std::uint64_t requestId,
    std::uint64_t stateVersion
)
{
    events.push({type, detail, requestId, stateVersion});
}
