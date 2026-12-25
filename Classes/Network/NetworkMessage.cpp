#if defined(_MSC_VER) && !defined(_SILENCE_CXX17_ITERATOR_BASE_CLASS_DEPRECATION_WARNING)
#define _SILENCE_CXX17_ITERATOR_BASE_CLASS_DEPRECATION_WARNING
#endif

#include "Network/NetworkMessage.h"

#include "json/document.h"
#include "json/error/en.h"
#include "json/stringbuffer.h"
#include "json/writer.h"

#include <stdexcept>
#include <utility>


namespace
{
const char* messageTypeToString(NetworkMessageType type)
{
    switch (type)
    {
    case NetworkMessageType::Connect: return "CONNECT";
    case NetworkMessageType::CreateRoom: return "CREATE_ROOM";
    case NetworkMessageType::JoinRoom: return "JOIN_ROOM";
    case NetworkMessageType::SelectCharacter: return "SELECT_CHARACTER";
    case NetworkMessageType::Ready: return "READY";
    case NetworkMessageType::CancelReady: return "CANCEL_READY";
    case NetworkMessageType::StartGame: return "START_GAME";
    case NetworkMessageType::RoomState: return "ROOM_STATE";
    case NetworkMessageType::PlayerAction: return "PLAYER_ACTION";
    case NetworkMessageType::StateSnapshot: return "STATE_SNAPSHOT";
    case NetworkMessageType::RewardChoice: return "REWARD_CHOICE";
    case NetworkMessageType::AdventureSnapshot: return "ADVENTURE_SNAPSHOT";
    case NetworkMessageType::SelectAdventureNode: return "SELECT_ADVENTURE_NODE";
    case NetworkMessageType::ActionRejected: return "ACTION_REJECTED";
    case NetworkMessageType::Disconnect: return "DISCONNECT";
    case NetworkMessageType::Error: return "ERROR";
    case NetworkMessageType::Unknown:
    default:
        return nullptr;
    }
}

NetworkMessageType messageTypeFromString(const std::string& type)
{
    if (type == "CONNECT") return NetworkMessageType::Connect;
    if (type == "CREATE_ROOM") return NetworkMessageType::CreateRoom;
    if (type == "JOIN_ROOM") return NetworkMessageType::JoinRoom;
    if (type == "SELECT_CHARACTER") return NetworkMessageType::SelectCharacter;
    if (type == "READY") return NetworkMessageType::Ready;
    if (type == "CANCEL_READY") return NetworkMessageType::CancelReady;
    if (type == "START_GAME") return NetworkMessageType::StartGame;
    if (type == "ROOM_STATE") return NetworkMessageType::RoomState;
    if (type == "PLAYER_ACTION") return NetworkMessageType::PlayerAction;
    if (type == "STATE_SNAPSHOT") return NetworkMessageType::StateSnapshot;
    if (type == "REWARD_CHOICE") return NetworkMessageType::RewardChoice;
    if (type == "ADVENTURE_SNAPSHOT") return NetworkMessageType::AdventureSnapshot;
    if (type == "SELECT_ADVENTURE_NODE") return NetworkMessageType::SelectAdventureNode;
    if (type == "ACTION_REJECTED") return NetworkMessageType::ActionRejected;
    if (type == "DISCONNECT") return NetworkMessageType::Disconnect;
    if (type == "ERROR") return NetworkMessageType::Error;
    return NetworkMessageType::Unknown;
}

bool hasRequiredEnvelopeFields(const rapidjson::Document& document)
{
    return document.MemberCount() == 5 &&
        document.HasMember("type") &&
        document.HasMember("requestId") &&
        document.HasMember("playerId") &&
        document.HasMember("stateVersion") &&
        document.HasMember("payload");
}
}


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

    case NetworkMessageType::SelectCharacter:
        return !payload.empty();

    case NetworkMessageType::RoomState:
        return stateVersion > 0 && !payload.empty();

    case NetworkMessageType::PlayerAction:
    case NetworkMessageType::RewardChoice:
    case NetworkMessageType::SelectAdventureNode:
        return requestId > 0 && !payload.empty();

    case NetworkMessageType::StateSnapshot:
    case NetworkMessageType::AdventureSnapshot:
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

std::string NetworkMessage::serialize() const
{
    if (!isValid())
    {
        throw std::invalid_argument("Cannot serialize an invalid network message.");
    }

    const char* typeName = messageTypeToString(type);
    if (typeName == nullptr)
    {
        throw std::invalid_argument("Cannot serialize an unknown message type.");
    }

    rapidjson::StringBuffer buffer;
    rapidjson::Writer<rapidjson::StringBuffer> writer(buffer);
    writer.StartObject();
    writer.Key("type");
    writer.String(typeName);
    writer.Key("requestId");
    writer.Uint64(requestId);
    writer.Key("playerId");
    writer.String(playerId.data(), static_cast<rapidjson::SizeType>(playerId.size()));
    writer.Key("stateVersion");
    writer.Uint64(stateVersion);
    writer.Key("payload");
    writer.String(payload.data(), static_cast<rapidjson::SizeType>(payload.size()));
    writer.EndObject();

    return std::string(buffer.GetString(), buffer.GetSize());
}

std::optional<NetworkMessage> NetworkMessage::deserialize(
    const std::string& encoded,
    std::string& error
)
{
    error.clear();
    if (encoded.empty())
    {
        error = "Network message is empty.";
        return std::nullopt;
    }

    rapidjson::Document document;
    document.Parse(encoded.data(), encoded.size());
    if (document.HasParseError())
    {
        error = "Invalid JSON at byte " +
            std::to_string(document.GetErrorOffset()) + ": " +
            rapidjson::GetParseError_En(document.GetParseError());
        return std::nullopt;
    }
    if (!document.IsObject())
    {
        error = "Network message root must be a JSON object.";
        return std::nullopt;
    }
    if (!hasRequiredEnvelopeFields(document))
    {
        error = "Network message must contain exactly the five envelope fields.";
        return std::nullopt;
    }

    const auto& typeValue = document["type"];
    const auto& requestIdValue = document["requestId"];
    const auto& playerIdValue = document["playerId"];
    const auto& stateVersionValue = document["stateVersion"];
    const auto& payloadValue = document["payload"];
    if (!typeValue.IsString() || !requestIdValue.IsUint64() ||
        !playerIdValue.IsString() || !stateVersionValue.IsUint64() ||
        !payloadValue.IsString())
    {
        error = "Network message envelope contains a field with the wrong type.";
        return std::nullopt;
    }

    const NetworkMessageType parsedType = messageTypeFromString(
        std::string(typeValue.GetString(), typeValue.GetStringLength())
    );
    if (parsedType == NetworkMessageType::Unknown)
    {
        error = "Network message contains an unknown type.";
        return std::nullopt;
    }

    NetworkMessage message(
        parsedType,
        std::string(playerIdValue.GetString(), playerIdValue.GetStringLength()),
        std::string(payloadValue.GetString(), payloadValue.GetStringLength()),
        requestIdValue.GetUint64(),
        stateVersionValue.GetUint64()
    );
    if (!message.isValid())
    {
        error = "Network message fields are not valid for its type.";
        return std::nullopt;
    }

    return message;
}
