#pragma once

#include "Common/BattleTypes.h"

#include <optional>
#include <string>


struct RewardChoiceAction
{
    std::string offerId;
    std::optional<CardId> cardId;
    RelicId relicId;
};

class AdventureActionCodec
{
public:
    static std::string serializeRewardChoice(const RewardChoiceAction& action);
    static std::optional<RewardChoiceAction> deserializeRewardChoice(
        const std::string& payload,
        std::string& error
    );
    static std::string serializeNodeChoice(const std::string& nodeId);
    static std::optional<std::string> deserializeNodeChoice(
        const std::string& payload,
        std::string& error
    );
};
