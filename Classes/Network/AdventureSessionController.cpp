#include "Network/AdventureSessionController.h"

#include <stdexcept>
#include <utility>


AdventureSessionController::AdventureSessionController(
    NetworkManager& manager,
    AdventureProtocolHandler& handler
)
    : host(true), network(manager), hostHandler(&handler),
      localPlayerId(handler.getHostPlayerId())
{
    applySnapshot(handler.makeSnapshotFor(localPlayerId));
}

AdventureSessionController::AdventureSessionController(
    NetworkManager& manager,
    std::string playerId
)
    : network(manager), localPlayerId(std::move(playerId))
{
    if (localPlayerId.empty()) throw std::invalid_argument("Adventure player ID cannot be empty.");
    sendMessage(NetworkMessage(NetworkMessageType::Connect, localPlayerId, "", 1));
}

void AdventureSessionController::update()
{
    NetworkEvent event;
    while (network.pollEvent(event))
    {
        switch (event.type)
        {
        case NetworkEventType::Listening: break;
        case NetworkEventType::Connected:
            publish(AdventureSessionEventType::Connected, event.payload);
            break;
        case NetworkEventType::PacketReceived: handlePacket(event.payload); break;
        case NetworkEventType::Disconnected:
            publish(AdventureSessionEventType::Disconnected, event.message); break;
        case NetworkEventType::Error:
            publish(AdventureSessionEventType::Error, event.message); break;
        }
    }
    if (!host && !snapshot && network.getState() == ConnectionState::Connected &&
        ++synchronizationTicks % 60 == 0)
        sendMessage(NetworkMessage(NetworkMessageType::Connect,
            localPlayerId, "", 1 + synchronizationTicks));
}

bool AdventureSessionController::submitRewardChoice(
    const std::string& offerId,
    const std::optional<CardId>& cardId, const RelicId& relicId,
    std::uint64_t requestId
)
{
    return submit(NetworkMessage(NetworkMessageType::RewardChoice, localPlayerId,
        AdventureActionCodec::serializeRewardChoice({offerId, cardId, relicId}), requestId));
}

bool AdventureSessionController::selectNode(
    const std::string& nodeId,
    std::uint64_t requestId
)
{
    return submit(NetworkMessage(NetworkMessageType::SelectAdventureNode, localPlayerId,
        AdventureActionCodec::serializeNodeChoice(nodeId), requestId));
}

bool AdventureSessionController::notifyLeaving(std::uint64_t requestId)
{
    return sendMessage(NetworkMessage(NetworkMessageType::Disconnect,
        localPlayerId, "", requestId));
}

bool AdventureSessionController::pollEvent(AdventureSessionEvent& event)
{
    if (events.empty()) return false;
    event = std::move(events.front());
    events.pop();
    return true;
}

bool AdventureSessionController::isHost() const { return host; }
const std::optional<AdventureSnapshot>& AdventureSessionController::getSnapshot() const
{
    return snapshot;
}
std::uint64_t AdventureSessionController::getStateVersion() const { return stateVersion; }

bool AdventureSessionController::submit(const NetworkMessage& request)
{
    if (!request.isValid())
    {
        publish(AdventureSessionEventType::Error, "Adventure request failed validation.",
            request.getRequestId());
        return false;
    }
    if (!host) return sendMessage(request);
    const auto result = hostHandler->handle(request);
    if (!result.accepted)
    {
        publish(AdventureSessionEventType::ActionRejected, result.response.getPayload(),
            result.response.getRequestId(), result.response.getStateVersion());
        return false;
    }
    applySnapshot(result.response);
    if (network.getState() == ConnectionState::Connected)
        sendMessage(hostHandler->makeSnapshotFor(
            hostHandler->getRemotePlayerId(), request.getRequestId()));
    return true;
}

void AdventureSessionController::handlePacket(const std::string& payload)
{
    std::string error;
    const auto message = NetworkMessage::deserialize(payload, error);
    if (!message)
    {
        publish(AdventureSessionEventType::Error, error);
        return;
    }
    if (message->getType() == NetworkMessageType::Disconnect)
    {
        publish(AdventureSessionEventType::PeerLeft, "The other player left the expedition.",
            message->getRequestId(), message->getStateVersion());
        return;
    }
    if (host)
    {
        const auto result = hostHandler->handle(*message);
        sendMessage(result.response);
        if (result.accepted)
            applySnapshot(hostHandler->makeSnapshotFor(
                localPlayerId, result.response.getRequestId()));
        else
            publish(AdventureSessionEventType::ActionRejected, result.response.getPayload(),
                result.response.getRequestId(), result.response.getStateVersion());
        return;
    }
    if (message->getType() == NetworkMessageType::AdventureSnapshot) applySnapshot(*message);
    else if (message->getType() == NetworkMessageType::ActionRejected)
        publish(AdventureSessionEventType::ActionRejected, message->getPayload(),
            message->getRequestId(), message->getStateVersion());
    else publish(AdventureSessionEventType::Error,
        "Client received an unsupported adventure response.",
        message->getRequestId(), message->getStateVersion());
}

void AdventureSessionController::applySnapshot(const NetworkMessage& message)
{
    if (message.getType() != NetworkMessageType::AdventureSnapshot)
    {
        publish(AdventureSessionEventType::Error, "Expected an adventure snapshot.");
        return;
    }
    if (message.getStateVersion() <= stateVersion)
        return;
    std::string error;
    const auto decoded = AdventureStateCodec::deserialize(message.getPayload(), error);
    if (!decoded || decoded->viewerPlayerId != localPlayerId)
    {
        publish(AdventureSessionEventType::Error,
            decoded ? "Adventure snapshot viewer does not match local player." : error,
            message.getRequestId(), message.getStateVersion());
        return;
    }
    snapshot = *decoded;
    stateVersion = message.getStateVersion();
    publish(AdventureSessionEventType::SnapshotUpdated, "Adventure state updated.",
        message.getRequestId(), stateVersion);
}

bool AdventureSessionController::sendMessage(const NetworkMessage& message)
{
    if (network.getState() != ConnectionState::Connected ||
        !network.sendPayload(message.serialize()))
    {
        publish(AdventureSessionEventType::Error,
            "Cannot send adventure message while disconnected.",
            message.getRequestId(), message.getStateVersion());
        return false;
    }
    return true;
}

void AdventureSessionController::publish(
    AdventureSessionEventType type,
    const std::string& detail,
    std::uint64_t requestId,
    std::uint64_t version
)
{
    events.push({type, detail, requestId, version});
}
