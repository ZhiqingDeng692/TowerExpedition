#pragma once

#include "Common/IBattleContentProvider.h"
#include "Common/BattleConfig.h"
#include "Common/BattleState.h"

#include <memory>

namespace tower {
namespace adventure {

// C owns this single-player, in-memory adventure state. No Cocos or battle rules.
enum class RunPhase { Map, Battle, Reward, Victory, Defeat };
enum class NodeStatus { Locked, Available, InProgress, Completed, Skipped };

struct MapNode {
    std::string id;
    std::string title;
    bool finalEncounter;
    std::vector<std::string> next;
    BattleConfig battle;
    NodeStatus status = NodeStatus::Locked;
    std::vector<RelicId> relicRewards;
    int floor = 0;
    int lane = 0;
};

struct RewardOffer {
    std::string id;
    std::vector<CardId> cards;
    std::vector<RelicId> relics;
};

struct RunFeedback {
    bool accepted;
    std::string message;
};

class RunState final {
public:
    RunState(const std::vector<PlayerState>& initialPlayers, const std::vector<MapNode>& nodes,
        const std::vector<CardId>& rewardPool, std::shared_ptr<const IBattleContentProvider> content);

    RunPhase phase() const { return phase_; }
    const std::vector<PlayerState>& players() const { return players_; }
    const std::vector<MapNode>& nodes() const { return nodes_; }
    const MapNode* currentNode() const;
    const RewardOffer& reward() const { return reward_; }
    int completedCount() const;
    RunFeedback enterNode(const std::string& nodeId);
    RunFeedback finishBattle(const BattleState& snapshot);
    // offerId guards delayed or duplicate clicks, including clicks from a previous run.
    RunFeedback chooseReward(const std::string& offerId, const CardId& cardId, const RelicId& relic = {});
    RunFeedback skipReward(const std::string& offerId, const RelicId& relic = {});

private:
    void completeNode();
    void openOffer();
    RunFeedback consumeReward(const std::string& offerId, const CardId* cardId, const RelicId& relic);
    std::shared_ptr<const IBattleContentProvider> content_;
    std::vector<PlayerState> players_;
    std::vector<MapNode> nodes_;
    std::vector<CardId> rewardPool_;
    std::string currentNodeId_;
    std::string runId_;
    RewardOffer reward_;
    RunPhase phase_ = RunPhase::Map;
};

}  // namespace adventure
}  // namespace tower

