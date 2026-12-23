#include "Common/ChapterRelics.h"
#include "Network/RoomManager.h"

#include <algorithm>
#include <utility>


const char* roomErrorCode(RoomError error)
{
    switch (error)
    {
    case RoomError::None: return "NONE";
    case RoomError::InvalidPlayerId: return "INVALID_PLAYER_ID";
    case RoomError::InvalidCharacterId: return "INVALID_CHARACTER_ID";
    case RoomError::RoomFull: return "ROOM_FULL";
    case RoomError::AlreadyJoined: return "ALREADY_JOINED";
    case RoomError::PlayerNotFound: return "PLAYER_NOT_FOUND";
    case RoomError::CharacterUnavailable: return "CHARACTER_UNAVAILABLE";
    case RoomError::CharacterRequired: return "CHARACTER_REQUIRED";
    case RoomError::NotReady: return "NOT_READY";
    case RoomError::NotHost: return "NOT_HOST";
    case RoomError::RoomNotReady: return "ROOM_NOT_READY";
    case RoomError::RoomNotWaiting: return "ROOM_NOT_WAITING";
    case RoomError::RoomClosed: return "ROOM_CLOSED";
    case RoomError::InvalidMessage: return "INVALID_MESSAGE";
    case RoomError::UnauthorizedPlayer: return "UNAUTHORIZED_PLAYER";
    case RoomError::UnsupportedMessageType: return "UNSUPPORTED_MESSAGE_TYPE";
    default: return "UNKNOWN_ROOM_ERROR";
    }
}

RoomResult::RoomResult(bool success, RoomError error, std::string message)
    : success(success), error(error), message(std::move(message))
{
}

RoomResult RoomResult::Success(const std::string& message)
{
    return RoomResult(true, RoomError::None, message);
}

RoomResult RoomResult::Failure(RoomError error, const std::string& message)
{
    return RoomResult(false, error, message);
}

bool RoomResult::isSuccess() const
{
    return success;
}

RoomError RoomResult::getError() const
{
    return error;
}

const std::string& RoomResult::getMessage() const
{
    return message;
}

RoomManager::RoomManager(
    const std::string& hostPlayerId,
    std::vector<std::string> allowedCharacterIds
)
    : allowedCharacterIds(std::move(allowedCharacterIds))
{
    if (!hostPlayerId.empty())
    {
        state.players.emplace_back(hostPlayerId, true);
        markChanged();
    }
}

const RoomState& RoomManager::getState() const
{
    return state;
}

RoomResult RoomManager::join(const std::string& playerId)
{
    if (state.phase == RoomPhase::Closed)
    {
        return RoomResult::Failure(RoomError::RoomClosed, "Room is closed.");
    }
    if (state.phase != RoomPhase::Waiting)
    {
        return RoomResult::Failure(
            RoomError::RoomNotWaiting,
            "The game has already started."
        );
    }
    if (playerId.empty())
    {
        return RoomResult::Failure(
            RoomError::InvalidPlayerId,
            "Player ID must not be empty."
        );
    }
    if (state.findPlayer(playerId) != nullptr)
    {
        return RoomResult::Failure(
            RoomError::AlreadyJoined,
            "Player has already joined the room."
        );
    }
    if (state.isFull())
    {
        return RoomResult::Failure(RoomError::RoomFull, "Room is full.");
    }

    state.players.emplace_back(playerId, false);
    markChanged();
    return RoomResult::Success("Player joined the room.");
}

RoomResult RoomManager::leave(const std::string& playerId)
{
    RoomPlayerState* player = state.findPlayer(playerId);
    if (player == nullptr)
    {
        return RoomResult::Failure(
            RoomError::PlayerNotFound,
            "Player is not in the room."
        );
    }

    if (player->isHost())
    {
        state.players.clear();
        state.phase = RoomPhase::Closed;
        markChanged();
        return RoomResult::Success("Host closed the room.");
    }

    state.players.erase(
        std::remove_if(
            state.players.begin(),
            state.players.end(),
            [&playerId](const RoomPlayerState& item) {
                return item.getPlayerId() == playerId;
            }
        ),
        state.players.end()
    );
    markChanged();
    return RoomResult::Success("Player left the room.");
}

RoomResult RoomManager::selectCharacter(
    const std::string& playerId,
    const std::string& characterId
)
{
    if (state.phase != RoomPhase::Waiting)
    {
        return RoomResult::Failure(
            state.phase == RoomPhase::Closed
                ? RoomError::RoomClosed
                : RoomError::RoomNotWaiting,
            "Characters can only be selected while waiting."
        );
    }

    RoomPlayerState* player = state.findPlayer(playerId);
    if (player == nullptr)
    {
        return RoomResult::Failure(
            RoomError::PlayerNotFound,
            "Player is not in the room."
        );
    }
    if (!isCharacterAllowed(characterId))
    {
        return RoomResult::Failure(
            RoomError::InvalidCharacterId,
            "Character ID is not allowed."
        );
    }
    if (isCharacterTaken(characterId, playerId))
    {
        return RoomResult::Failure(
            RoomError::CharacterUnavailable,
            "Character is already selected by another player."
        );
    }

    if (player->characterId == characterId)
    {
        return RoomResult::Success("Character selection is unchanged.");
    }

    player->starter.clear();
    player->characterId = characterId;
    player->ready = false;
    markChanged();
    return RoomResult::Success("Character selected.");
}

RoomResult RoomManager::setReady(const std::string& playerId, bool ready, const std::string& starter)
{
    if (state.phase != RoomPhase::Waiting)
    {
        return RoomResult::Failure(
            state.phase == RoomPhase::Closed
                ? RoomError::RoomClosed
                : RoomError::RoomNotWaiting,
            "Ready state can only change while waiting."
        );
    }

    RoomPlayerState* player = state.findPlayer(playerId);
    if (player == nullptr)
    {
        return RoomResult::Failure(
            RoomError::PlayerNotFound,
            "Player is not in the room."
        );
    }
    if (ready && player->characterId.empty())
    {
        return RoomResult::Failure(
            RoomError::CharacterRequired,
            "Select a character before getting ready."
        );
    }
    // Older room clients sent an empty Ready payload.
    const std::string selected = starter.empty() ? "relic_supply_pack" : starter;
    if (ready && !chapterRelics::validStarter(selected))
        return RoomResult::Failure(RoomError::InvalidMessage, "Invalid starting relic.");
    if (player->ready == ready)
    {
        return RoomResult::Success("Ready state is unchanged.");
    }

    player->starter = ready ? selected : "";
    player->ready = ready;
    markChanged();
    return RoomResult::Success(ready ? "Player is ready." : "Player is not ready.");
}

RoomResult RoomManager::startGame(const std::string& requesterId)
{
    if (state.phase != RoomPhase::Waiting)
    {
        return RoomResult::Failure(
            state.phase == RoomPhase::Closed
                ? RoomError::RoomClosed
                : RoomError::RoomNotWaiting,
            "Room is not waiting to start."
        );
    }

    const RoomPlayerState* requester = state.findPlayer(requesterId);
    if (requester == nullptr)
    {
        return RoomResult::Failure(
            RoomError::PlayerNotFound,
            "Player is not in the room."
        );
    }
    if (!requester->isHost())
    {
        return RoomResult::Failure(
            RoomError::NotHost,
            "Only the host can start the game."
        );
    }
    if (!canStart())
    {
        return RoomResult::Failure(
            RoomError::RoomNotReady,
            "Both players must select characters and get ready."
        );
    }

    state.phase = RoomPhase::InGame;
    markChanged();
    return RoomResult::Success("Game started.");
}

bool RoomManager::canStart() const
{
    if (state.phase != RoomPhase::Waiting || !state.isFull())
    {
        return false;
    }

    return std::all_of(
        state.players.begin(),
        state.players.end(),
        [](const RoomPlayerState& player) {
            return !player.getCharacterId().empty() && player.isReady();
        }
    );
}

bool RoomManager::isCharacterAllowed(const std::string& characterId) const
{
    if (characterId.empty())
    {
        return false;
    }
    return allowedCharacterIds.empty() ||
        std::find(
            allowedCharacterIds.begin(),
            allowedCharacterIds.end(),
            characterId
        ) != allowedCharacterIds.end();
}

bool RoomManager::isCharacterTaken(
    const std::string& characterId,
    const std::string& exceptPlayerId
) const
{
    return std::any_of(
        state.players.begin(),
        state.players.end(),
        [&characterId, &exceptPlayerId](const RoomPlayerState& player) {
            return player.getPlayerId() != exceptPlayerId &&
                player.getCharacterId() == characterId;
        }
    );
}

void RoomManager::markChanged()
{
    ++state.version;
}
