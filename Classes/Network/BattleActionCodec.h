#pragma once

#include "Common/BattleTypes.h"

#include <cstdint>
#include <optional>
#include <string>


enum class BattleActionType
{
    PlayCard,
    EndTurn
};

struct BattleAction
{
    BattleActionType type{BattleActionType::EndTurn};
    CardInstanceId cardInstanceId{0};
    TargetRef target;
};

class BattleActionCodec
{
public:
    static std::string serialize(const BattleAction& action);
    static std::optional<BattleAction> deserialize(
        const std::string& payload,
        std::string& error
    );
};
