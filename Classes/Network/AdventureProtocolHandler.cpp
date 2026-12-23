#if defined(_MSC_VER) && !defined(_SILENCE_CXX17_ITERATOR_BASE_CLASS_DEPRECATION_WARNING)
#define _SILENCE_CXX17_ITERATOR_BASE_CLASS_DEPRECATION_WARNING
#endif

#include "Network/AdventureProtocolHandler.h"

#include "Network/AdventureActionCodec.h"
#include "Network/AdventureStateCodec.h"
#include "json/stringbuffer.h"
#include "json/writer.h"

#include <stdexcept>
#include <utility>


namespace
{
std::string rejectionPayload(const std::string& code, const std::string& message)
{
    rapidjson::StringBuffer buffer;
    rapidjson::Writer<rapidjson::StringBuffer> writer(buffer);
    writer.StartObject();
    writer.Key("code"); writer.String(code.c_str());
    writer.Key("message"); writer.String(message.c_str());
    writer.EndObject();
    return std::string(buffer.GetString(), buffer.GetSize());
}
}

AdventureProtocolHandler::AdventureProtocolHandler(
    tower::adventure::MultiplayerRunCoordinator& runCoordinator,
    std::string hostId,
    std::string remoteId,
    std::uint64_t initialStateVersion
)
    : coordinator(runCoordinator),
      hostPlayerId(std::move(hostId)),
      remotePlayerId(std::move(remoteId)),
      stateVersion(initialStateVersion)
{
    if (hostPlayerId.empty() || remotePlayerId.empty() ||
        hostPlayerId == remotePlayerId || stateVersion == 0)
        throw std::invalid_argument("Adventure protocol requires two distinct players and a version.");
    if (!coordinator.rewardFor(hostPlayerId) || !coordinator.rewardFor(remotePlayerId))
        throw std::invalid_argument("Adventure protocol players must belong to the run.");
}

AdventureProtocolResult AdventureProtocolHandler::handle(const NetworkMessage& request)
{
    if (!request.isValid())
        return reject(request, "INVALID_MESSAGE", "Adventure message failed validation.");
    if (request.getPlayerId() != hostPlayerId && request.getPlayerId() != remotePlayerId)
        return reject(request, "UNAUTHORIZED_PLAYER", "Player is not part of this expedition.");
    if (request.getType() == NetworkMessageType::Connect)
        return {true, false, "Adventure state synchronized.",
            makeSnapshotFor(request.getPlayerId(), request.getRequestId())};

    if (request.getType() == NetworkMessageType::RewardChoice)
    {
        std::string error;
        const auto choice = AdventureActionCodec::deserializeRewardChoice(request.getPayload(), error);
        if (!choice) return reject(request, "INVALID_REWARD_CHOICE", error);
        const auto result = coordinator.chooseReward(
            request.getPlayerId(), choice->offerId, choice->cardId, choice->relicId);
        if (!result.accepted) return reject(request, "REWARD_REJECTED", result.message);
        ++stateVersion;
        return {true, true, result.message,
            makeSnapshotFor(request.getPlayerId(), request.getRequestId())};
    }

    if (request.getType() == NetworkMessageType::SelectAdventureNode)
    {
        if (request.getPlayerId() != hostPlayerId)
            return reject(request, "HOST_ONLY", "Only the host can select the next chapter node.");
        if (!coordinator.rewardsSettled())
            return reject(request, "REWARDS_PENDING", "Both players must settle rewards first.");
        std::string error;
        const auto nodeId = AdventureActionCodec::deserializeNodeChoice(request.getPayload(), error);
        if (!nodeId) return reject(request, "INVALID_NODE_CHOICE", error);
        if (!coordinator.isBattleNode(*nodeId))
            return reject(request, "NON_BATTLE_NODE", "Core network flow currently requires a battle node.");
        const auto result = coordinator.enterNode(*nodeId);
        if (!result.accepted) return reject(request, "NODE_REJECTED", result.message);
        selectedNodeId = *nodeId;
        ++stateVersion;
        return {true, true, result.message,
            makeSnapshotFor(request.getPlayerId(), request.getRequestId())};
    }

    return reject(request, "INVALID_MESSAGE",
        "Expected CONNECT, REWARD_CHOICE or SELECT_ADVENTURE_NODE.");
}

NetworkMessage AdventureProtocolHandler::makeSnapshotFor(
    const PlayerId& viewerPlayerId,
    std::uint64_t requestId
) const
{
    if (viewerPlayerId != hostPlayerId && viewerPlayerId != remotePlayerId)
        throw std::invalid_argument("Cannot create an adventure snapshot for an unknown player.");
    const auto reward = coordinator.rewardFor(viewerPlayerId);
    AdventureSnapshot snapshot;
    snapshot.viewerPlayerId = viewerPlayerId;
    snapshot.rewardSettled = !reward || reward->settled;
    if (reward && !reward->settled)
    {
        snapshot.rewardOfferId = reward->offerId;
        snapshot.rewardCards = reward->cards;
        snapshot.rewardRelics = reward->relics;
    }
    snapshot.allRewardsSettled = coordinator.rewardsSettled();
    for (const auto& nodeId : coordinator.availableNodeIds())
        if (coordinator.isBattleNode(nodeId)) snapshot.availableNodeIds.push_back(nodeId);
    snapshot.selectedNodeId = selectedNodeId;
    snapshot.nextBattleReady = !selectedNodeId.empty() && coordinator.currentBattleConfig();
    return NetworkMessage(NetworkMessageType::AdventureSnapshot, hostPlayerId,
        AdventureStateCodec::serialize(snapshot), requestId, stateVersion);
}

std::uint64_t AdventureProtocolHandler::getStateVersion() const
{
    return stateVersion;
}

const std::string& AdventureProtocolHandler::getHostPlayerId() const { return hostPlayerId; }
const std::string& AdventureProtocolHandler::getRemotePlayerId() const { return remotePlayerId; }

AdventureProtocolResult AdventureProtocolHandler::reject(
    const NetworkMessage& request,
    const std::string& code,
    const std::string& message
) const
{
    const auto type = request.getRequestId() > 0
        ? NetworkMessageType::ActionRejected : NetworkMessageType::Error;
    return {false, false, message,
        NetworkMessage(type, hostPlayerId, rejectionPayload(code, message),
            request.getRequestId(), stateVersion)};
}
