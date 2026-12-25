#include "Network/RoomState.h"

#include <algorithm>
#include <utility>


RoomPlayerState::RoomPlayerState(std::string playerId, bool host)
    : playerId(std::move(playerId)), host(host)
{
}

const std::string& RoomPlayerState::getPlayerId() const
{
    return playerId;
}

const std::string& RoomPlayerState::getCharacterId() const
{
    return characterId;
}

bool RoomPlayerState::isHost() const
{
    return host;
}

bool RoomPlayerState::isReady() const
{
    return ready;
}

const std::vector<RoomPlayerState>& RoomState::getPlayers() const
{
    return players;
}

const RoomPlayerState* RoomState::findPlayer(const std::string& playerId) const
{
    const auto player = std::find_if(
        players.begin(),
        players.end(),
        [&playerId](const RoomPlayerState& item) {
            return item.getPlayerId() == playerId;
        }
    );
    return player == players.end() ? nullptr : &*player;
}

RoomPlayerState* RoomState::findPlayer(const std::string& playerId)
{
    const auto player = std::find_if(
        players.begin(),
        players.end(),
        [&playerId](const RoomPlayerState& item) {
            return item.getPlayerId() == playerId;
        }
    );
    return player == players.end() ? nullptr : &*player;
}

RoomPhase RoomState::getPhase() const
{
    return phase;
}

std::uint64_t RoomState::getVersion() const
{
    return version;
}

bool RoomState::isFull() const
{
    return players.size() >= MaximumPlayers;
}
