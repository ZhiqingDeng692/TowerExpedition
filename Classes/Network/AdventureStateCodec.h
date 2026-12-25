#pragma once

#include "Common/BattleTypes.h"

#include <optional>
#include <string>
#include <vector>


struct AdventureSnapshot
{
    PlayerId viewerPlayerId;
    std::string rewardOfferId;
    std::vector<CardId> rewardCards;
    std::vector<RelicId> rewardRelics;
    bool rewardSettled{false};
    bool allRewardsSettled{false};
    std::vector<std::string> availableNodeIds;
    std::string selectedNodeId;
    bool nextBattleReady{false};
};

class AdventureStateCodec
{
public:
    static std::string serialize(const AdventureSnapshot& snapshot);
    static std::optional<AdventureSnapshot> deserialize(
        const std::string& payload,
        std::string& error
    );
};
