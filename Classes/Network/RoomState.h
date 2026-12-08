#pragma once

#include <cstdint>
#include <string>
#include <vector>


enum class RoomPhase
{
    Waiting,
    InGame,
    Closed
};

class RoomPlayerState
{
public:
    RoomPlayerState(std::string playerId, bool host);

    const std::string& getPlayerId() const;
    const std::string& getCharacterId() const;
    bool isHost() const;
    bool isReady() const;

private:
    friend class RoomManager;

    std::string playerId;
    std::string characterId;
    bool host;
    bool ready{false};
};

class RoomState
{
public:
    static constexpr std::size_t MaximumPlayers = 2;

    const std::vector<RoomPlayerState>& getPlayers() const;
    const RoomPlayerState* findPlayer(const std::string& playerId) const;
    RoomPhase getPhase() const;
    std::uint64_t getVersion() const;
    bool isFull() const;

private:
    friend class RoomManager;

    RoomPlayerState* findPlayer(const std::string& playerId);

    std::vector<RoomPlayerState> players;
    RoomPhase phase{RoomPhase::Waiting};
    std::uint64_t version{0};
};
