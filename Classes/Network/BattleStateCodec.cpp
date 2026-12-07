#if defined(_MSC_VER) && !defined(_SILENCE_CXX17_ITERATOR_BASE_CLASS_DEPRECATION_WARNING)
#define _SILENCE_CXX17_ITERATOR_BASE_CLASS_DEPRECATION_WARNING
#endif

#include "Network/BattleStateCodec.h"

#include "json/document.h"
#include "json/stringbuffer.h"
#include "json/writer.h"

#include <unordered_set>


namespace
{
using Writer = rapidjson::Writer<rapidjson::StringBuffer>;

const char* phaseName(BattlePhase value)
{
    switch (value)
    {
    case BattlePhase::NotStarted: return "NOT_STARTED";
    case BattlePhase::PlayerTurn: return "PLAYER_TURN";
    case BattlePhase::EnemyTurn: return "ENEMY_TURN";
    case BattlePhase::Finished: return "FINISHED";
    }
    return nullptr;
}

const char* resultName(BattleResultType value)
{
    switch (value)
    {
    case BattleResultType::None: return "NONE";
    case BattleResultType::Victory: return "VICTORY";
    case BattleResultType::Defeat: return "DEFEAT";
    }
    return nullptr;
}

const char* targetName(TargetType value)
{
    switch (value)
    {
    case TargetType::None: return "NONE";
    case TargetType::Player: return "PLAYER";
    case TargetType::Enemy: return "ENEMY";
    }
    return nullptr;
}

const char* intentName(EnemyActionType value)
{
    switch (value)
    {
    case EnemyActionType::Attack: return "ATTACK";
    case EnemyActionType::Defend: return "DEFEND";
    case EnemyActionType::ApplyPoison: return "APPLY_POISON";
    }
    return nullptr;
}

void writeString(Writer& writer, const std::string& value)
{
    writer.String(value.data(), static_cast<rapidjson::SizeType>(value.size()));
}

void writeCards(Writer& writer, const std::vector<CardInstanceState>& cards)
{
    writer.StartArray();
    for (const auto& card : cards)
    {
        writer.StartObject();
        writer.Key("instanceId"); writer.Uint64(card.getInstanceId());
        writer.Key("cardId"); writeString(writer, card.getCardId());
        writer.EndObject();
    }
    writer.EndArray();
}

void writeStrings(Writer& writer, const std::vector<std::string>& values)
{
    writer.StartArray();
    for (const auto& value : values) writeString(writer, value);
    writer.EndArray();
}

bool exactMembers(const rapidjson::Value& value, rapidjson::SizeType count)
{
    return value.IsObject() && value.MemberCount() == count;
}

bool readStringArray(const rapidjson::Value& value, std::vector<std::string>& output)
{
    if (!value.IsArray()) return false;
    for (const auto& item : value.GetArray())
    {
        if (!item.IsString()) return false;
        output.emplace_back(item.GetString(), item.GetStringLength());
    }
    return true;
}

bool readCards(const rapidjson::Value& value, std::vector<CardInstanceState>& output)
{
    if (!value.IsArray()) return false;
    std::unordered_set<CardInstanceId> ids;
    for (const auto& item : value.GetArray())
    {
        if (!exactMembers(item, 2) || !item.HasMember("instanceId") ||
            !item["instanceId"].IsUint64() || !item.HasMember("cardId") ||
            !item["cardId"].IsString() || item["cardId"].GetStringLength() == 0)
        {
            return false;
        }
        const auto id = item["instanceId"].GetUint64();
        if (!ids.insert(id).second) return false;
        output.emplace_back(id, std::string(item["cardId"].GetString(), item["cardId"].GetStringLength()));
    }
    return true;
}

bool parsePhase(const std::string& value, BattlePhase& output)
{
    if (value == "NOT_STARTED") output = BattlePhase::NotStarted;
    else if (value == "PLAYER_TURN") output = BattlePhase::PlayerTurn;
    else if (value == "ENEMY_TURN") output = BattlePhase::EnemyTurn;
    else if (value == "FINISHED") output = BattlePhase::Finished;
    else return false;
    return true;
}

bool parseResult(const std::string& value, BattleResultType& output)
{
    if (value == "NONE") output = BattleResultType::None;
    else if (value == "VICTORY") output = BattleResultType::Victory;
    else if (value == "DEFEAT") output = BattleResultType::Defeat;
    else return false;
    return true;
}

bool parseTarget(const std::string& value, TargetType& output)
{
    if (value == "NONE") output = TargetType::None;
    else if (value == "PLAYER") output = TargetType::Player;
    else if (value == "ENEMY") output = TargetType::Enemy;
    else return false;
    return true;
}

bool parseIntent(const std::string& value, EnemyActionType& output)
{
    if (value == "ATTACK") output = EnemyActionType::Attack;
    else if (value == "DEFEND") output = EnemyActionType::Defend;
    else if (value == "APPLY_POISON") output = EnemyActionType::ApplyPoison;
    else return false;
    return true;
}
}

std::string BattleStateCodec::serialize(const BattleState& state)
{
    return serializeForPlayer(state, "");
}

std::string BattleStateCodec::serializeForPlayer(
    const BattleState& state,
    const PlayerId& viewerPlayerId
)
{
    rapidjson::StringBuffer buffer;
    Writer writer(buffer);
    const std::vector<std::string> hiddenStrings;
    const std::vector<CardInstanceState> hiddenCards;
    writer.StartObject();
    writer.Key("round"); writer.Int(state.getRound());
    writer.Key("activePlayerId"); writeString(writer, state.getActivePlayerId());
    writer.Key("phase"); writer.String(phaseName(state.getPhase()));
    writer.Key("result"); writer.String(resultName(state.getResult()));
    writer.Key("players"); writer.StartArray();
    for (const auto& player : state.getPlayers())
    {
        const bool includePrivateState = viewerPlayerId.empty() ||
            player.getPlayerId() == viewerPlayerId;
        writer.StartObject();
        writer.Key("playerId"); writeString(writer, player.getPlayerId());
        writer.Key("characterId"); writeString(writer, player.getCharacterId());
        writer.Key("hp"); writer.Int(player.getHp());
        writer.Key("maxHp"); writer.Int(player.getMaxHp());
        writer.Key("shield"); writer.Int(player.getShield());
        writer.Key("poison"); writer.Int(player.getPoison());
        writer.Key("energy"); writer.Int(player.getEnergy());
        writer.Key("maxEnergy"); writer.Int(player.getMaxEnergy());
        writer.Key("deck"); writeStrings(writer,
            includePrivateState ? player.getDeck() : hiddenStrings);
        writer.Key("relics"); writeStrings(writer, player.getRelics());
        writer.Key("hand"); writeCards(writer,
            includePrivateState ? player.getHand() : hiddenCards);
        writer.Key("drawPile"); writeCards(writer,
            includePrivateState ? player.getDrawPile() : hiddenCards);
        writer.Key("discardPile"); writeCards(writer, player.getDiscardPile());
        writer.Key("exhaustPile"); writeCards(writer, player.getExhaustPile());
        writer.EndObject();
    }
    writer.EndArray();
    writer.Key("enemies"); writer.StartArray();
    for (const auto& enemy : state.getEnemies())
    {
        writer.StartObject();
        writer.Key("enemyId"); writeString(writer, enemy.getEnemyId());
        writer.Key("enemyTypeId"); writeString(writer, enemy.getEnemyTypeId());
        writer.Key("hp"); writer.Int(enemy.getHp());
        writer.Key("maxHp"); writer.Int(enemy.getMaxHp());
        writer.Key("shield"); writer.Int(enemy.getShield());
        writer.Key("poison"); writer.Int(enemy.getPoison());
        writer.Key("intent"); writer.StartObject();
        writer.Key("type"); writer.String(intentName(enemy.getIntent().getType()));
        writer.Key("value"); writer.Int(enemy.getIntent().getValue());
        writer.Key("targets"); writer.StartArray();
        for (const auto& target : enemy.getIntent().getTargets())
        {
            writer.StartObject();
            writer.Key("type"); writer.String(targetName(target.getType()));
            writer.Key("id"); writeString(writer, target.getId());
            writer.EndObject();
        }
        writer.EndArray(); writer.EndObject(); writer.EndObject();
    }
    writer.EndArray(); writer.EndObject();
    return std::string(buffer.GetString(), buffer.GetSize());
}

std::optional<BattleState> BattleStateCodec::deserialize(
    const std::string& payload,
    std::string& error
)
{
    error.clear();
    rapidjson::Document doc;
    doc.Parse(payload.data(), payload.size());
    if (doc.HasParseError() || !exactMembers(doc, 6) ||
        !doc.HasMember("round") || !doc["round"].IsInt() || doc["round"].GetInt() < 0 ||
        !doc.HasMember("activePlayerId") || !doc["activePlayerId"].IsString() ||
        !doc.HasMember("phase") || !doc["phase"].IsString() ||
        !doc.HasMember("result") || !doc["result"].IsString() ||
        !doc.HasMember("players") || !doc["players"].IsArray() ||
        !doc.HasMember("enemies") || !doc["enemies"].IsArray())
    {
        error = "Battle snapshot has an invalid root shape.";
        return std::nullopt;
    }

    BattlePhase phase;
    BattleResultType result;
    if (!parsePhase(doc["phase"].GetString(), phase) ||
        !parseResult(doc["result"].GetString(), result))
    {
        error = "Battle snapshot contains an unknown phase or result.";
        return std::nullopt;
    }

    std::vector<PlayerState> players;
    std::unordered_set<std::string> playerIds;
    for (const auto& item : doc["players"].GetArray())
    {
        const char* ints[] = {"hp", "maxHp", "shield", "poison", "energy", "maxEnergy"};
        const char* arrays[] = {"deck", "relics", "hand", "drawPile", "discardPile", "exhaustPile"};
        if (!exactMembers(item, 14) || !item.HasMember("playerId") || !item["playerId"].IsString() ||
            item["playerId"].GetStringLength() == 0 || !item.HasMember("characterId") ||
            !item["characterId"].IsString())
        {
            error = "Battle snapshot contains an invalid player."; return std::nullopt;
        }
        bool valid = true;
        for (const char* name : ints) valid = valid && item.HasMember(name) && item[name].IsInt();
        for (const char* name : arrays) valid = valid && item.HasMember(name) && item[name].IsArray();
        if (!valid) { error = "Battle player fields have invalid types."; return std::nullopt; }
        const std::string id(item["playerId"].GetString(), item["playerId"].GetStringLength());
        if (!playerIds.insert(id).second) { error = "Duplicate battle player ID."; return std::nullopt; }
        std::vector<std::string> deck, relics;
        std::vector<CardInstanceState> hand, draw, discard, exhaust;
        if (!readStringArray(item["deck"], deck) || !readStringArray(item["relics"], relics) ||
            !readCards(item["hand"], hand) || !readCards(item["drawPile"], draw) ||
            !readCards(item["discardPile"], discard) || !readCards(item["exhaustPile"], exhaust))
        {
            error = "Battle player contains an invalid card collection."; return std::nullopt;
        }
        players.emplace_back(id, std::string(item["characterId"].GetString(), item["characterId"].GetStringLength()),
            item["hp"].GetInt(), item["maxHp"].GetInt(), item["shield"].GetInt(), item["poison"].GetInt(),
            item["energy"].GetInt(), item["maxEnergy"].GetInt(), deck, relics, hand, draw, discard, exhaust);
    }

    std::vector<EnemyState> enemies;
    std::unordered_set<std::string> enemyIds;
    for (const auto& item : doc["enemies"].GetArray())
    {
        if (!exactMembers(item, 7) || !item.HasMember("enemyId") || !item["enemyId"].IsString() ||
            item["enemyId"].GetStringLength() == 0 || !item.HasMember("enemyTypeId") ||
            !item["enemyTypeId"].IsString() || !item.HasMember("hp") || !item["hp"].IsInt() ||
            !item.HasMember("maxHp") || !item["maxHp"].IsInt() || !item.HasMember("shield") ||
            !item["shield"].IsInt() || !item.HasMember("poison") || !item["poison"].IsInt() ||
            !item.HasMember("intent") || !exactMembers(item["intent"], 3))
        { error = "Battle snapshot contains an invalid enemy."; return std::nullopt; }
        const auto& intentValue = item["intent"];
        if (!intentValue.HasMember("type") || !intentValue["type"].IsString() ||
            !intentValue.HasMember("value") || !intentValue["value"].IsInt() ||
            !intentValue.HasMember("targets") || !intentValue["targets"].IsArray())
        { error = "Enemy intent is invalid."; return std::nullopt; }
        EnemyActionType intentType;
        if (!parseIntent(intentValue["type"].GetString(), intentType))
        { error = "Unknown enemy intent type."; return std::nullopt; }
        std::vector<TargetRef> targets;
        for (const auto& target : intentValue["targets"].GetArray())
        {
            if (!exactMembers(target, 2) || !target.HasMember("type") || !target["type"].IsString() ||
                !target.HasMember("id") || !target["id"].IsString())
            { error = "Enemy intent target is invalid."; return std::nullopt; }
            TargetType targetType;
            const std::string targetId(target["id"].GetString(), target["id"].GetStringLength());
            if (!parseTarget(target["type"].GetString(), targetType) || targetType == TargetType::None || targetId.empty())
            { error = "Enemy intent target is invalid."; return std::nullopt; }
            targets.emplace_back(targetType, targetId);
        }
        const std::string enemyId(item["enemyId"].GetString(), item["enemyId"].GetStringLength());
        if (!enemyIds.insert(enemyId).second) { error = "Duplicate enemy ID."; return std::nullopt; }
        enemies.emplace_back(enemyId,
            std::string(item["enemyTypeId"].GetString(), item["enemyTypeId"].GetStringLength()),
            item["hp"].GetInt(), item["maxHp"].GetInt(), item["shield"].GetInt(), item["poison"].GetInt(),
            EnemyIntent(intentType, intentValue["value"].GetInt(), targets));
    }

    const std::string active(doc["activePlayerId"].GetString(), doc["activePlayerId"].GetStringLength());
    if (phase == BattlePhase::PlayerTurn && playerIds.count(active) == 0)
    { error = "Active player is not present in the snapshot."; return std::nullopt; }
    return BattleState(doc["round"].GetInt(), active, phase, players, enemies, result);
}
