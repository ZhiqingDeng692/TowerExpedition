#pragma once

#include "Common/BattleState.h"

#include <optional>
#include <string>


class BattleStateCodec
{
public:
    static std::string serialize(const BattleState& state);
    static std::string serializeForPlayer(
        const BattleState& state,
        const PlayerId& viewerPlayerId
    );
    static std::optional<BattleState> deserialize(
        const std::string& payload,
        std::string& error
    );
};
