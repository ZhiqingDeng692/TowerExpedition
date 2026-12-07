#include "Network/BattleSessionController.h"

#include <stdexcept>
#include <utility>


BattleSessionController::BattleSessionController(
    NetworkManager& network,
    BattleProtocolHandler& hostHandler
)
    : role(BattleSessionRole::Host),
      network(network),
      hostHandler(&hostHandler),
      localPlayerId(hostHandler.getHostPlayerId())
{
    applySnapshot(hostHandler.makeSnapshotFor(localPlayerId));
}

BattleSessionController::BattleSessionController(
    NetworkManager& network,
    std::string clientPlayerId
)
    : role(BattleSessionRole::Client),
      network(network),
      localPlayerId(std::move(clientPlayerId))
{
    if (localPlayerId.empty())
        throw std::invalid_argument("Client player ID must not be empty.");

    // The room START_GAME snapshot is delivered before this controller is
    // created, so the host is already ready to answer the synchronization.
    sendMessage(NetworkMessage(NetworkMessageType::Connect, localPlayerId, "", 1));
}

void BattleSessionController::update()
{
    NetworkEvent event;
    while (network.pollEvent(event))
    {
        switch (event.type)
        {
        case NetworkEventType::Listening:
            break;
        case NetworkEventType::Connected:
            publish(BattleSessionEventType::Connected, event.payload);
            if (role == BattleSessionRole::Host)
                sendMessage(hostHandler->makeSnapshotFor(hostHandler->getRemotePlayerId()));
            break;
        case NetworkEventType::PacketReceived:
            handlePacket(event.payload);
            break;
        case NetworkEventType::Disconnected:
            publish(BattleSessionEventType::Disconnected, event.message);
            break;
        case NetworkEventType::Error:
            publish(BattleSessionEventType::Error, event.message);
            break;
        }
    }
    if (role == BattleSessionRole::Client && !snapshots.getState() &&
        network.getState() == ConnectionState::Connected &&
        ++synchronizationTicks % 60 == 0)
        sendMessage(NetworkMessage(NetworkMessageType::Connect,
            localPlayerId, "", 1 + synchronizationTicks));
}

bool BattleSessionController::submitAction(const BattleAction& action, std::uint64_t requestId)
{
    NetworkMessage request(NetworkMessageType::PlayerAction, localPlayerId,
        BattleActionCodec::serialize(action), requestId);
    if (!request.isValid())
    {
        publish(BattleSessionEventType::Error, "Battle action failed validation.", requestId);
        return false;
    }
    if (role == BattleSessionRole::Client) return sendMessage(request);

    const auto result = hostHandler->handle(request);
    if (result.accepted)
    {
        applySnapshot(result.response);
        if (network.getState() == ConnectionState::Connected)
            sendMessage(hostHandler->makeSnapshotFor(
                hostHandler->getRemotePlayerId(), requestId));
    }
    else
    {
        publish(BattleSessionEventType::ActionRejected, result.response.getPayload(),
            result.response.getRequestId(), result.response.getStateVersion());
    }
    return result.accepted;
}

bool BattleSessionController::notifyLeaving(std::uint64_t requestId)
{
    return sendMessage(NetworkMessage(
        NetworkMessageType::Disconnect,
        localPlayerId,
        "",
        requestId
    ));
}

bool BattleSessionController::pollEvent(BattleSessionEvent& event)
{
    if (events.empty()) return false;
    event = std::move(events.front());
    events.pop();
    return true;
}

BattleSessionRole BattleSessionController::getRole() const { return role; }
const std::string& BattleSessionController::getLocalPlayerId() const { return localPlayerId; }
const BattleSnapshotStore& BattleSessionController::getSnapshotStore() const { return snapshots; }

void BattleSessionController::handlePacket(const std::string& payload)
{
    std::string error;
    const auto message = NetworkMessage::deserialize(payload, error);
    if (!message)
    {
        publish(BattleSessionEventType::Error, error);
        return;
    }
    if (message->getType() == NetworkMessageType::Disconnect)
    {
        publish(BattleSessionEventType::PeerLeft,
            "The other player left the battle.",
            message->getRequestId(),
            message->getStateVersion());
        return;
    }
    if (role == BattleSessionRole::Host)
    {
        const auto result = hostHandler->handle(*message);
        sendMessage(result.response);
        if (result.accepted)
            applySnapshot(hostHandler->makeSnapshotFor(
                localPlayerId, result.response.getRequestId()));
        else publish(BattleSessionEventType::ActionRejected, result.response.getPayload(),
            result.response.getRequestId(), result.response.getStateVersion());
        return;
    }
    if (message->getType() == NetworkMessageType::StateSnapshot) applySnapshot(*message);
    else if (message->getType() == NetworkMessageType::ActionRejected)
        publish(BattleSessionEventType::ActionRejected, message->getPayload(),
            message->getRequestId(), message->getStateVersion());
    else publish(BattleSessionEventType::Error, "Client received an unsupported battle response.",
        message->getRequestId(), message->getStateVersion());
}

void BattleSessionController::applySnapshot(const NetworkMessage& message)
{
    std::string error;
    const auto result = snapshots.apply(message, error);
    if (result == SnapshotApplyResult::Applied)
        publish(BattleSessionEventType::SnapshotUpdated, "Battle state updated.",
            message.getRequestId(), message.getStateVersion());
    else if (result == SnapshotApplyResult::Stale)
        publish(BattleSessionEventType::StaleSnapshotIgnored, "Ignored stale battle snapshot.",
            message.getRequestId(), message.getStateVersion());
    else publish(BattleSessionEventType::Error, error,
        message.getRequestId(), message.getStateVersion());
}

bool BattleSessionController::sendMessage(const NetworkMessage& message)
{
    if (network.getState() != ConnectionState::Connected)
    {
        publish(BattleSessionEventType::Error, "Cannot send a battle message while disconnected.",
            message.getRequestId(), message.getStateVersion());
        return false;
    }
    if (!network.sendPayload(message.serialize()))
    {
        publish(BattleSessionEventType::Error, "Failed to send battle message.",
            message.getRequestId(), message.getStateVersion());
        return false;
    }
    return true;
}

void BattleSessionController::publish(BattleSessionEventType type, const std::string& detail,
    std::uint64_t requestId, std::uint64_t stateVersion)
{
    events.push({type, detail, requestId, stateVersion});
}
