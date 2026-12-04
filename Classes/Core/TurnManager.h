
#pragma once

#include <vector>
#include <set>
#include <cstddef>

#include "../Common/BattleState.h"

// 回合管理器
class TurnManager
{
public:

    //构造函数
    TurnManager();

    // 初始化玩家行动顺序
    bool initialize(const std::vector<PlayerState>& players);

    // 判断指定玩家是否正在行动
    bool isCurrentPlayer(const PlayerId& playerId) const;

    // 获取当前行动玩家
    const PlayerId& getCurrentPlayerId() const;

    // 当前玩家结束行动，切换到下一名玩家
    // 返回 true 表示还有玩家需要行动
    // 返回 false 表示本轮所有玩家均已行动结束
    bool finishCurrentPlayer(
        const std::vector<PlayerState>& players
    );

    // 开始下一轮玩家阶段
    bool beginNextRound(
        const std::vector<PlayerState>& players
    );

    // 判断是否存在当前行动玩家
    bool hasActivePlayer() const;

private:

    // 玩家行动顺序
    std::vector<PlayerId> playerOrder_;

    // 本轮已经结束行动的玩家
    std::set<PlayerId> endedPlayers_;

    // 当前玩家在行动顺序中的位置
    std::size_t currentIndex_;

    // 当前行动玩家 ID
    PlayerId activePlayerId_;

    // 是否已经初始化
    bool initialized_;

    // 判断玩家是否存活
    bool isPlayerAlive(
        const PlayerId& playerId,
        const std::vector<PlayerState>& players
    ) const;

    // 查找下一名可以行动的玩家
    bool findNextAvailable(
        std::size_t startIndex,
        const std::vector<PlayerState>& players,
        std::size_t& resultIndex
    ) const;
};
