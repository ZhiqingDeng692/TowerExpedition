#include "Common/ChapterRelics.h"
#if defined(_MSC_VER) && !defined(_SILENCE_CXX17_ITERATOR_BASE_CLASS_DEPRECATION_WARNING)
#define _SILENCE_CXX17_ITERATOR_BASE_CLASS_DEPRECATION_WARNING
#endif

#include "Network/RoomStateCodec.h"

#include "json/document.h"
#include "json/error/en.h"
#include "json/stringbuffer.h"
#include "json/writer.h"

#include <algorithm>


namespace
{
const char* phaseToString(RoomPhase phase)
{
    switch (phase)
    {
    case RoomPhase::Waiting: return "WAITING";
    case RoomPhase::InGame: return "IN_GAME";
    case RoomPhase::Closed: return "CLOSED";
    default: return nullptr;
    }
}

bool phaseFromString(const std::string& value, RoomPhase& phase)
{
    if (value == "WAITING")
    {
        phase = RoomPhase::Waiting;
        return true;
    }
    if (value == "IN_GAME")
    {
        phase = RoomPhase::InGame;
        return true;
    }
    if (value == "CLOSED")
    {
        phase = RoomPhase::Closed;
        return true;
    }
    return false;
}

bool hasPlayerFields(const rapidjson::Value& player)
{
    return player.IsObject() && player.MemberCount() == 5 && player.HasMember("starter") && player["starter"].IsString() &&
        player.HasMember("playerId") && player.HasMember("characterId") &&
        player.HasMember("host") && player.HasMember("ready");
}
}

std::string RoomStateCodec::serialize(const RoomState& state)
{
    rapidjson::StringBuffer buffer;
    rapidjson::Writer<rapidjson::StringBuffer> writer(buffer);
    writer.StartObject();
    writer.Key("phase");
    writer.String(phaseToString(state.getPhase()));
    writer.Key("players");
    writer.StartArray();
    for (const auto& player : state.getPlayers())
    {
        writer.StartObject();
        writer.Key("playerId");
        writer.String(
            player.getPlayerId().data(),
            static_cast<rapidjson::SizeType>(player.getPlayerId().size())
        );
        writer.Key("characterId");
        writer.String(
            player.getCharacterId().data(),
            static_cast<rapidjson::SizeType>(player.getCharacterId().size())
        );
        writer.Key("starter"); writer.String(player.getStarter().c_str());
        writer.Key("host");
        writer.Bool(player.isHost());
        writer.Key("ready");
        writer.Bool(player.isReady());
        writer.EndObject();
    }
    writer.EndArray();
    writer.EndObject();
    return std::string(buffer.GetString(), buffer.GetSize());
}

std::optional<RoomSnapshot> RoomStateCodec::deserialize(
    const std::string& payload,
    std::uint64_t version,
    std::string& error
)
{
    error.clear();
    if (version == 0)
    {
        error = "Room state version must be greater than zero.";
        return std::nullopt;
    }

    rapidjson::Document document;
    document.Parse(payload.data(), payload.size());
    if (document.HasParseError())
    {
        error = "Invalid room-state JSON at byte " +
            std::to_string(document.GetErrorOffset()) + ": " +
            rapidjson::GetParseError_En(document.GetParseError());
        return std::nullopt;
    }
    if (!document.IsObject() || document.MemberCount() != 2 ||
        !document.HasMember("phase") || !document.HasMember("players"))
    {
        error = "Room state must contain exactly phase and players.";
        return std::nullopt;
    }
    if (!document["phase"].IsString() || !document["players"].IsArray())
    {
        error = "Room-state fields have the wrong type.";
        return std::nullopt;
    }

    RoomSnapshot snapshot;
    snapshot.version = version;
    if (!phaseFromString(
            std::string(
                document["phase"].GetString(),
                document["phase"].GetStringLength()
            ),
            snapshot.phase
        ))
    {
        error = "Room state contains an unknown phase.";
        return std::nullopt;
    }

    const auto& players = document["players"];
    if (players.Size() > RoomState::MaximumPlayers)
    {
        error = "Room state contains too many players.";
        return std::nullopt;
    }

    std::size_t hostCount = 0;
    for (const auto& player : players.GetArray())
    {
        if (!hasPlayerFields(player) || !player["playerId"].IsString() ||
            !player["characterId"].IsString() || !player["host"].IsBool() ||
            !player["ready"].IsBool())
        {
            error = "Room player contains missing or invalid fields.";
            return std::nullopt;
        }

        RoomPlayerSnapshot parsed{
            std::string(
                player["playerId"].GetString(),
                player["playerId"].GetStringLength()
            ),
            std::string(
                player["characterId"].GetString(),
                player["characterId"].GetStringLength()
            ),
            player["host"].GetBool(),
            player["ready"].GetBool(),
            std::string(player["starter"].GetString(), player["starter"].GetStringLength())
        };
        if (parsed.playerId.empty())
        {
            error = "Room player ID must not be empty.";
            return std::nullopt;
        }
        if (parsed.ready && (parsed.characterId.empty() || !chapterRelics::validStarter(parsed.starter)))
        {
            error = "A ready player must have a character.";
            return std::nullopt;
        }
        if (std::any_of(
                snapshot.players.begin(),
                snapshot.players.end(),
                [&parsed](const RoomPlayerSnapshot& existing) {
                    return existing.playerId == parsed.playerId;
                }
            ))
        {
            error = "Room state contains duplicate player IDs.";
            return std::nullopt;
        }
        if (!parsed.characterId.empty() && std::any_of(
                snapshot.players.begin(),
                snapshot.players.end(),
                [&parsed](const RoomPlayerSnapshot& existing) {
                    return existing.characterId == parsed.characterId;
                }
            ))
        {
            error = "Room state contains duplicate character IDs.";
            return std::nullopt;
        }
        if (parsed.host)
        {
            ++hostCount;
        }
        snapshot.players.push_back(std::move(parsed));
    }

    if (snapshot.phase == RoomPhase::Closed)
    {
        if (!snapshot.players.empty())
        {
            error = "A closed room must not contain players.";
            return std::nullopt;
        }
    }
    else if (hostCount != 1)
    {
        error = "An active room must contain exactly one host.";
        return std::nullopt;
    }
    else if (snapshot.phase == RoomPhase::InGame &&
        (snapshot.players.size() != RoomState::MaximumPlayers ||
            !std::all_of(
                snapshot.players.begin(),
                snapshot.players.end(),
                [](const RoomPlayerSnapshot& player) {
                    return player.ready && !player.characterId.empty();
                }
            )))
    {
        error = "An in-game room must contain two ready characters.";
        return std::nullopt;
    }

    return snapshot;
}
