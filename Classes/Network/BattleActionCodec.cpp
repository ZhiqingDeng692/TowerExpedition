#if defined(_MSC_VER) && !defined(_SILENCE_CXX17_ITERATOR_BASE_CLASS_DEPRECATION_WARNING)
#define _SILENCE_CXX17_ITERATOR_BASE_CLASS_DEPRECATION_WARNING
#endif

#include "Network/BattleActionCodec.h"

#include "json/document.h"
#include "json/stringbuffer.h"
#include "json/writer.h"


namespace
{
const char* targetTypeName(TargetType type)
{
    switch (type)
    {
    case TargetType::None: return "NONE";
    case TargetType::Player: return "PLAYER";
    case TargetType::Enemy: return "ENEMY";
    }
    return nullptr;
}

bool parseTargetType(const std::string& value, TargetType& type)
{
    if (value == "NONE") type = TargetType::None;
    else if (value == "PLAYER") type = TargetType::Player;
    else if (value == "ENEMY") type = TargetType::Enemy;
    else return false;
    return true;
}
}

std::string BattleActionCodec::serialize(const BattleAction& action)
{
    rapidjson::StringBuffer buffer;
    rapidjson::Writer<rapidjson::StringBuffer> writer(buffer);
    writer.StartObject();
    writer.Key("action");
    writer.String(action.type == BattleActionType::PlayCard ? "PLAY_CARD" : "END_TURN");
    if (action.type == BattleActionType::PlayCard)
    {
        writer.Key("cardInstanceId");
        writer.Uint64(action.cardInstanceId);
        writer.Key("targetType");
        writer.String(targetTypeName(action.target.getType()));
        writer.Key("targetId");
        writer.String(action.target.getId().c_str());
    }
    writer.EndObject();
    return std::string(buffer.GetString(), buffer.GetSize());
}

std::optional<BattleAction> BattleActionCodec::deserialize(
    const std::string& payload,
    std::string& error
)
{
    error.clear();
    rapidjson::Document document;
    document.Parse(payload.data(), payload.size());
    if (document.HasParseError() || !document.IsObject() ||
        !document.HasMember("action") || !document["action"].IsString())
    {
        error = "Battle action must be a JSON object with a string action field.";
        return std::nullopt;
    }

    const std::string action(document["action"].GetString(), document["action"].GetStringLength());
    if (action == "END_TURN")
    {
        if (document.MemberCount() != 1)
        {
            error = "END_TURN contains unexpected fields.";
            return std::nullopt;
        }
        return BattleAction{};
    }
    if (action != "PLAY_CARD" || document.MemberCount() != 4 ||
        !document.HasMember("cardInstanceId") || !document["cardInstanceId"].IsUint64() ||
        !document.HasMember("targetType") || !document["targetType"].IsString() ||
        !document.HasMember("targetId") || !document["targetId"].IsString())
    {
        error = "PLAY_CARD requires cardInstanceId, targetType and targetId.";
        return std::nullopt;
    }

    TargetType targetType;
    if (!parseTargetType(document["targetType"].GetString(), targetType))
    {
        error = "Unknown target type.";
        return std::nullopt;
    }
    const std::string targetId(document["targetId"].GetString(), document["targetId"].GetStringLength());
    if ((targetType == TargetType::None && !targetId.empty()) ||
        (targetType != TargetType::None && targetId.empty()))
    {
        error = "Target type and target ID do not form a valid target.";
        return std::nullopt;
    }

    BattleAction result;
    result.type = BattleActionType::PlayCard;
    result.cardInstanceId = document["cardInstanceId"].GetUint64();
    result.target = TargetRef(targetType, targetId);
    return result;
}
