#pragma once

#include "Adventure/ChapterAdventure.h"

#include <map>
#include <optional>
#include <string>
#include <vector>


namespace tower {
namespace adventure {

struct PlayerRewardView
{
    PlayerId playerId;
    std::string offerId;
    std::vector<CardId> cards;
    bool settled{false};
    std::vector<RelicId> relics;
};

// Host-authoritative adapter that composes one of C's RunState instances per
// network player while keeping node selection and battle results shared.
class MultiplayerRunCoordinator final
{
public:
    MultiplayerRunCoordinator(
        const std::vector<PlayerState>& initialPlayers,
        std::shared_ptr<const IBattleContentProvider> content,
        std::string openingNodeId = "bridge"
    );

    RunFeedback finishBattle(const BattleState& snapshot);
    std::optional<PlayerRewardView> rewardFor(const PlayerId& playerId) const;
    RunFeedback chooseReward(
        const PlayerId& playerId,
        const std::string& offerId,
        const std::optional<CardId>& cardId, const RelicId& relic = {}
    );
    bool rewardsSettled() const;
    std::vector<std::string> availableNodeIds() const;
    std::string nodeTitle(const std::string& nodeId) const;
    bool isBattleNode(const std::string& nodeId) const;
    RunFeedback enterNode(const std::string& nodeId);
    const BattleConfig* currentBattleConfig() const;
    std::vector<PlayerState> players() const;

private:
    const RunState* findRun(const PlayerId& playerId) const;
    RunState* findRun(const PlayerId& playerId);

    std::shared_ptr<const IBattleContentProvider> content;
    std::vector<PlayerId> playerOrder;
    std::map<PlayerId, std::unique_ptr<RunState>> runs;
};

}  // namespace adventure
}  // namespace tower
