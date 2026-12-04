
#include "TurnManager.h"

TurnManager::TurnManager()
    : currentIndex_(0),
    initialized_(false)
{
}

// 初始化玩家行动顺序
bool TurnManager::initialize(
    const std::vector<PlayerState>& players
)
{
    playerOrder_.clear();
    endedPlayers_.clear();

    for (const PlayerState& player : players)
    {
        if (player.getHp() > 0)
        {
            playerOrder_.push_back(player.getPlayerId());
        }
    }

    if (playerOrder_.empty())
    {
        initialized_ = false;
        activePlayerId_.clear();
        return false;
    }

    currentIndex_ = 0;
    activePlayerId_ = playerOrder_[0];
    initialized_ = true;

    return true;
}

// 判断指定玩家是否正在行动
bool TurnManager::isCurrentPlayer(
    const PlayerId& playerId
) const
{
    return initialized_ &&
        activePlayerId_ == playerId;
}

// 获取当前行动玩家
const PlayerId& TurnManager::getCurrentPlayerId() const
{
    return activePlayerId_;
}

// 判断玩家是否存活
bool TurnManager::isPlayerAlive(
    const PlayerId& playerId,
    const std::vector<PlayerState>& players
) const
{
    for (const PlayerState& player : players)
    {
        if (player.getPlayerId() == playerId)
        {
            return player.getHp() > 0;
        }
    }

    return false;
}

// 查找下一名可以行动的玩家
bool TurnManager::findNextAvailable(
    std::size_t startIndex,
    const std::vector<PlayerState>& players,
    std::size_t& resultIndex
) const
{
    for (std::size_t i = startIndex;
        i < playerOrder_.size();
        ++i)
    {
        const PlayerId& id = playerOrder_[i];

        if (endedPlayers_.find(id) == endedPlayers_.end() &&
            isPlayerAlive(id, players))
        {
            resultIndex = i;
            return true;
        }
    }

    return false;
}

// 当前玩家结束行动，寻找下一名玩家
bool TurnManager::finishCurrentPlayer(
    const std::vector<PlayerState>& players
)
{
    if (!initialized_ || activePlayerId_.empty())
    {
        return false;
    }

    endedPlayers_.insert(activePlayerId_);

    std::size_t nextIndex = 0;

    if (findNextAvailable(
        currentIndex_ + 1,
        players,
        nextIndex
    ))
    {
        currentIndex_ = nextIndex;
        activePlayerId_ = playerOrder_[currentIndex_];

        return true;
    }

    // 所有玩家均已结束行动
    activePlayerId_.clear();

    return false;
}

// 开始下一轮
bool TurnManager::beginNextRound(
    const std::vector<PlayerState>& players
)
{
    if (!initialized_)
    {
        return false;
    }

    endedPlayers_.clear();

    std::size_t nextIndex = 0;

    if (!findNextAvailable(0, players, nextIndex))
    {
        activePlayerId_.clear();
        return false;
    }

    currentIndex_ = nextIndex;
    activePlayerId_ = playerOrder_[currentIndex_];

    return true;
}

// 判断是否存在当前行动玩家
bool TurnManager::hasActivePlayer() const
{
    return initialized_ && !activePlayerId_.empty();
}
