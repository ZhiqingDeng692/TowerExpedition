#if defined(_MSC_VER) && !defined(_SILENCE_CXX17_ITERATOR_BASE_CLASS_DEPRECATION_WARNING)
#define _SILENCE_CXX17_ITERATOR_BASE_CLASS_DEPRECATION_WARNING
#endif

#include "Network/AdventureStateCodec.h"

#include "json/document.h"
#include "json/stringbuffer.h"
#include "json/writer.h"


std::string AdventureStateCodec::serialize(const AdventureSnapshot& snapshot)
{
    rapidjson::StringBuffer buffer;
    rapidjson::Writer<rapidjson::StringBuffer> writer(buffer);
    writer.StartObject();
    writer.Key("viewerPlayerId"); writer.String(snapshot.viewerPlayerId.c_str());
    writer.Key("rewardOfferId"); writer.String(snapshot.rewardOfferId.c_str());
    writer.Key("rewardCards"); writer.StartArray();
    for (const auto& card : snapshot.rewardCards) writer.String(card.c_str());
    writer.EndArray();
    writer.Key("rewardRelics"); writer.StartArray();
    for (const auto& relic : snapshot.rewardRelics) writer.String(relic.c_str());
    writer.EndArray();
    writer.Key("rewardSettled"); writer.Bool(snapshot.rewardSettled);
    writer.Key("allRewardsSettled"); writer.Bool(snapshot.allRewardsSettled);
    writer.Key("availableNodeIds"); writer.StartArray();
    for (const auto& node : snapshot.availableNodeIds) writer.String(node.c_str());
    writer.EndArray();
    writer.Key("selectedNodeId"); writer.String(snapshot.selectedNodeId.c_str());
    writer.Key("nextBattleReady"); writer.Bool(snapshot.nextBattleReady);
    writer.EndObject();
    return std::string(buffer.GetString(), buffer.GetSize());
}

std::optional<AdventureSnapshot> AdventureStateCodec::deserialize(
    const std::string& payload,
    std::string& error
)
{
    error.clear();
    rapidjson::Document d;
    d.Parse(payload.data(), payload.size());
    if (d.HasParseError() || !d.IsObject() || d.MemberCount() != 9 ||
        !d.HasMember("rewardRelics") || !d["rewardRelics"].IsArray() ||
        !d.HasMember("viewerPlayerId") || !d["viewerPlayerId"].IsString() ||
        !d.HasMember("rewardOfferId") || !d["rewardOfferId"].IsString() ||
        !d.HasMember("rewardCards") || !d["rewardCards"].IsArray() ||
        !d.HasMember("rewardSettled") || !d["rewardSettled"].IsBool() ||
        !d.HasMember("allRewardsSettled") || !d["allRewardsSettled"].IsBool() ||
        !d.HasMember("availableNodeIds") || !d["availableNodeIds"].IsArray() ||
        !d.HasMember("selectedNodeId") || !d["selectedNodeId"].IsString() ||
        !d.HasMember("nextBattleReady") || !d["nextBattleReady"].IsBool())
    {
        error = "Adventure snapshot has an invalid schema.";
        return std::nullopt;
    }
    AdventureSnapshot result;
    result.viewerPlayerId.assign(d["viewerPlayerId"].GetString(), d["viewerPlayerId"].GetStringLength());
    result.rewardOfferId.assign(d["rewardOfferId"].GetString(), d["rewardOfferId"].GetStringLength());
    result.rewardSettled = d["rewardSettled"].GetBool();
    result.allRewardsSettled = d["allRewardsSettled"].GetBool();
    result.selectedNodeId.assign(d["selectedNodeId"].GetString(), d["selectedNodeId"].GetStringLength());
    result.nextBattleReady = d["nextBattleReady"].GetBool();
    for (const auto& value : d["rewardCards"].GetArray())
    {
        if (!value.IsString()) { error = "Reward card IDs must be strings."; return std::nullopt; }
        result.rewardCards.emplace_back(value.GetString(), value.GetStringLength());
    }
    for (const auto& value : d["rewardRelics"].GetArray())
    {
        if (!value.IsString()) { error = "Invalid relic ID."; return std::nullopt; }
        result.rewardRelics.emplace_back(value.GetString(), value.GetStringLength());
    }
    for (const auto& value : d["availableNodeIds"].GetArray())
    {
        if (!value.IsString()) { error = "Adventure node IDs must be strings."; return std::nullopt; }
        result.availableNodeIds.emplace_back(value.GetString(), value.GetStringLength());
    }
    if (result.viewerPlayerId.empty() ||
        (result.rewardSettled && (!result.rewardOfferId.empty() || !result.rewardCards.empty() || !result.rewardRelics.empty())) ||
        (result.nextBattleReady && result.selectedNodeId.empty()))
    {
        error = "Adventure snapshot fields are inconsistent.";
        return std::nullopt;
    }
    return result;
}
