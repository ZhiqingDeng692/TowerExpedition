#if defined(_MSC_VER) && !defined(_SILENCE_CXX17_ITERATOR_BASE_CLASS_DEPRECATION_WARNING)
#define _SILENCE_CXX17_ITERATOR_BASE_CLASS_DEPRECATION_WARNING
#endif

#include "Network/BattleProtocolHandler.h"

#include "Network/BattleActionCodec.h"
#include "Network/BattleStateCodec.h"
#include "json/stringbuffer.h"
#include "json/writer.h"

#include <stdexcept>
#include <utility>


namespace
{
const char* actionErrorCode(ActionError error)
{
    switch (error)
    {
    case ActionError::None: return "NONE";
    case ActionError::InvalidPlayer: return "INVALID_PLAYER";
    case ActionError::NotYourTurn: return "NOT_YOUR_TURN";
    case ActionError::CardNotFound: return "CARD_NOT_FOUND";
    case ActionError::CardNotInHand: return "CARD_NOT_IN_HAND";
    case ActionError::NotEnoughEnergy: return "NOT_ENOUGH_ENERGY";
    case ActionError::InvalidTarget: return "INVALID_TARGET";
    case ActionError::BattleNotStarted: return "BATTLE_NOT_STARTED";
    case ActionError::BattleFinished: return "BATTLE_FINISHED";
    }
    return "UNKNOWN_ACTION_ERROR";
}

std::string rejectionPayload(const std::string& code, const std::string& message)
{
    rapidjson::StringBuffer buffer;
    rapidjson::Writer<rapidjson::StringBuffer> writer(buffer);
    writer.StartObject();
    writer.Key("code"); writer.String(code.c_str());
    writer.Key("message"); writer.String(message.data(), static_cast<rapidjson::SizeType>(message.size()));
    writer.EndObject();
    return std::string(buffer.GetString(), buffer.GetSize());
}
}

BattleProtocolHandler::BattleProtocolHandler(
    IBattleController& controller,
    std::string hostPlayerId,
    std::string remotePlayerId,
    std::uint64_t initialStateVersion
)
    : controller(controller),
      hostPlayerId(std::move(hostPlayerId)),
      remotePlayerId(std::move(remotePlayerId)),
      stateVersion(initialStateVersion)
{
    if (this->hostPlayerId.empty() || this->remotePlayerId.empty() ||
        this->hostPlayerId == this->remotePlayerId || stateVersion == 0)
    {
        throw std::invalid_argument("Battle protocol requires two distinct player IDs and a non-zero version.");
    }
}

BattleProtocolResult BattleProtocolHandler::handle(const NetworkMessage& request)
{
    if (!request.isValid())
        return reject(request, "INVALID_MESSAGE", "Battle message failed validation.");
    if (request.getPlayerId() != hostPlayerId && request.getPlayerId() != remotePlayerId)
        return reject(request, "UNAUTHORIZED_PLAYER", "Player is not part of this battle.");

    // A client sends CONNECT after leaving the room session to request the
    // initial authoritative battle snapshot. It does not change state/version.
    if (request.getType() == NetworkMessageType::Connect)
        return {true, false, "Battle snapshot synchronized.",
            makeSnapshotFor(request.getPlayerId(), request.getRequestId())};
    if (request.getType() != NetworkMessageType::PlayerAction)
        return reject(request, "INVALID_MESSAGE", "Expected CONNECT or PLAYER_ACTION.");

    std::string decodeError;
    auto action = BattleActionCodec::deserialize(request.getPayload(), decodeError);
    if (!action.has_value()) return reject(request, "INVALID_ACTION", decodeError);

    ActionResult result = action->type == BattleActionType::PlayCard
        ? controller.playCard(request.getPlayerId(), action->cardInstanceId, action->target)
        : controller.endTurn(request.getPlayerId());
    if (!result.isSuccess())
        return reject(request, actionErrorCode(result.getError()), result.getMessage());

    ++stateVersion;
    return {true, true, result.getMessage(),
        makeSnapshotFor(request.getPlayerId(), request.getRequestId())};
}

NetworkMessage BattleProtocolHandler::makeSnapshot(std::uint64_t requestId) const
{
    return makeSnapshotFor(hostPlayerId, requestId);
}

NetworkMessage BattleProtocolHandler::makeSnapshotFor(
    const PlayerId& viewerPlayerId,
    std::uint64_t requestId
) const
{
    return NetworkMessage(NetworkMessageType::StateSnapshot, hostPlayerId,
        BattleStateCodec::serializeForPlayer(controller.getState(), viewerPlayerId),
        requestId, stateVersion);
}

std::uint64_t BattleProtocolHandler::getStateVersion() const
{
    return stateVersion;
}

const std::string& BattleProtocolHandler::getHostPlayerId() const
{
    return hostPlayerId;
}

const std::string& BattleProtocolHandler::getRemotePlayerId() const
{
    return remotePlayerId;
}

BattleProtocolResult BattleProtocolHandler::reject(
    const NetworkMessage& request,
    const std::string& code,
    const std::string& message
) const
{
    const NetworkMessageType responseType = request.getRequestId() > 0
        ? NetworkMessageType::ActionRejected
        : NetworkMessageType::Error;
    return {false, false, message,
        NetworkMessage(responseType, hostPlayerId,
            rejectionPayload(code, message), request.getRequestId(), stateVersion)};
}
