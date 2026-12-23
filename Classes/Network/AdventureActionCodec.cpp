#if defined(_MSC_VER) && !defined(_SILENCE_CXX17_ITERATOR_BASE_CLASS_DEPRECATION_WARNING)
#define _SILENCE_CXX17_ITERATOR_BASE_CLASS_DEPRECATION_WARNING
#endif

#include "Network/AdventureActionCodec.h"

#include "json/document.h"
#include "json/stringbuffer.h"
#include "json/writer.h"


std::string AdventureActionCodec::serializeRewardChoice(const RewardChoiceAction& action)
{
    rapidjson::StringBuffer buffer;
    rapidjson::Writer<rapidjson::StringBuffer> writer(buffer);
    writer.StartObject();
    writer.Key("offerId"); writer.String(action.offerId.c_str());
    writer.Key("relicId"); writer.String(action.relicId.c_str());
    writer.Key("cardId");
    if (action.cardId) writer.String(action.cardId->c_str());
    else writer.Null();
    writer.EndObject();
    return std::string(buffer.GetString(), buffer.GetSize());
}

std::optional<RewardChoiceAction> AdventureActionCodec::deserializeRewardChoice(
    const std::string& payload,
    std::string& error
)
{
    error.clear();
    rapidjson::Document document;
    document.Parse(payload.data(), payload.size());
    if (document.HasParseError() || !document.IsObject() || document.MemberCount() != 3 ||
        !document.HasMember("relicId") || !document["relicId"].IsString() ||
        !document.HasMember("offerId") || !document["offerId"].IsString() ||
        !document.HasMember("cardId") ||
        (!document["cardId"].IsNull() && !document["cardId"].IsString()))
    {
        error = "Reward choice requires offerId, relicId and nullable cardId.";
        return std::nullopt;
    }
    RewardChoiceAction action;
    action.relicId.assign(document["relicId"].GetString(), document["relicId"].GetStringLength());
    action.offerId.assign(document["offerId"].GetString(), document["offerId"].GetStringLength());
    if (action.offerId.empty())
    {
        error = "Reward offer ID cannot be empty.";
        return std::nullopt;
    }
    if (document["cardId"].IsString())
    {
        action.cardId = std::string(document["cardId"].GetString(),
            document["cardId"].GetStringLength());
        if (action.cardId->empty())
        {
            error = "Reward card ID cannot be empty.";
            return std::nullopt;
        }
    }
    return action;
}

std::string AdventureActionCodec::serializeNodeChoice(const std::string& nodeId)
{
    rapidjson::StringBuffer buffer;
    rapidjson::Writer<rapidjson::StringBuffer> writer(buffer);
    writer.StartObject();
    writer.Key("nodeId"); writer.String(nodeId.c_str());
    writer.EndObject();
    return std::string(buffer.GetString(), buffer.GetSize());
}

std::optional<std::string> AdventureActionCodec::deserializeNodeChoice(
    const std::string& payload,
    std::string& error
)
{
    error.clear();
    rapidjson::Document document;
    document.Parse(payload.data(), payload.size());
    if (document.HasParseError() || !document.IsObject() || document.MemberCount() != 1 ||
        !document.HasMember("nodeId") || !document["nodeId"].IsString())
    {
        error = "Node choice requires exactly one string nodeId.";
        return std::nullopt;
    }
    std::string nodeId(document["nodeId"].GetString(), document["nodeId"].GetStringLength());
    if (nodeId.empty())
    {
        error = "Node ID cannot be empty.";
        return std::nullopt;
    }
    return nodeId;
}
