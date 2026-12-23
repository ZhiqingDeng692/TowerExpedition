#include "Adventure/MultiplayerRunCoordinator.h"

#include <algorithm>
#include <set>
#include <stdexcept>
#include <utility>


namespace tower {
namespace adventure {

MultiplayerRunCoordinator::MultiplayerRunCoordinator(
    const std::vector<PlayerState>& initialPlayers,
    std::shared_ptr<const IBattleContentProvider> provider,
    std::string openingNodeId
)
    : content(std::move(provider))
{
    if (!content || initialPlayers.size() != 2 || openingNodeId.empty())
        throw std::invalid_argument("Multiplayer run requires content and exactly two players.");

    for (const auto& player : initialPlayers)
    {
        if (player.getPlayerId().empty() || runs.count(player.getPlayerId()) > 0)
            throw std::invalid_argument("Multiplayer run player IDs must be unique.");
        auto run = createChapterRun(player, content);
        const auto entered = run->enterNode(openingNodeId);
        if (!entered.accepted || run->phase() != RunPhase::Battle)
            throw std::invalid_argument("Opening multiplayer node must be a shared battle.");
        playerOrder.push_back(player.getPlayerId());
        runs.emplace(player.getPlayerId(), std::move(run));
    }
}

RunFeedback MultiplayerRunCoordinator::finishBattle(const BattleState& snapshot)
{
    if (snapshot.getPhase() != BattlePhase::Finished ||
        snapshot.getResult() == BattleResultType::None ||
        snapshot.getPlayers().size() != runs.size())
        return {false, "Invalid multiplayer battle result."};

    std::set<PlayerId> snapshotPlayers;
    for (const auto& player : snapshot.getPlayers())
    {
        if (!runs.count(player.getPlayerId()) || !snapshotPlayers.insert(player.getPlayerId()).second)
            return {false, "Multiplayer battle players do not match the run."};
    }
    for (const auto& entry : runs)
    {
        if (entry.second->phase() != RunPhase::Battle)
            return {false, "No shared multiplayer battle is awaiting settlement."};
    }

    for (const auto& player : snapshot.getPlayers())
    {
        BattleState individual(snapshot.getRound(), player.getPlayerId(),
            BattlePhase::Finished, {player}, snapshot.getEnemies(), snapshot.getResult());
        const auto result = runs.at(player.getPlayerId())->finishBattle(individual);
        if (!result.accepted) return result;
    }
    return {true, snapshot.getResult() == BattleResultType::Victory
        ? "Multiplayer victory rewards are ready."
        : "The multiplayer expedition has ended."};
}

std::optional<PlayerRewardView> MultiplayerRunCoordinator::rewardFor(
    const PlayerId& playerId
) const
{
    const RunState* run = findRun(playerId);
    if (!run) return std::nullopt;
    if (run->phase() != RunPhase::Reward)
        return PlayerRewardView{playerId, "", {}, true};
    return PlayerRewardView{playerId, run->reward().id, run->reward().cards, false, run->reward().relics};
}

RunFeedback MultiplayerRunCoordinator::chooseReward(
    const PlayerId& playerId,
    const std::string& offerId,
    const std::optional<CardId>& cardId, const RelicId& relic
)
{
    RunState* run = findRun(playerId);
    if (!run) return {false, "Unknown multiplayer reward player."};
    return cardId ? run->chooseReward(offerId, *cardId, relic) : run->skipReward(offerId, relic);
}

bool MultiplayerRunCoordinator::rewardsSettled() const
{
    return std::all_of(runs.begin(), runs.end(), [](const auto& entry) {
        return entry.second->phase() != RunPhase::Reward;
    });
}

std::vector<std::string> MultiplayerRunCoordinator::availableNodeIds() const
{
    std::vector<std::string> result;
    if (runs.empty() || !rewardsSettled()) return result;
    const auto& firstNodes = runs.begin()->second->nodes();
    for (const auto& candidate : firstNodes)
    {
        if (candidate.status != NodeStatus::Available) continue;
        const bool availableToAll = std::all_of(runs.begin(), runs.end(), [&candidate](const auto& entry) {
            const auto& nodes = entry.second->nodes();
            const auto found = std::find_if(nodes.begin(), nodes.end(), [&candidate](const MapNode& node) {
                return node.id == candidate.id;
            });
            return found != nodes.end() && found->status == NodeStatus::Available;
        });
        if (availableToAll) result.push_back(candidate.id);
    }
    return result;
}

std::string MultiplayerRunCoordinator::nodeTitle(const std::string& nodeId) const
{
    for (const auto& node : runs.begin()->second->nodes())
        if (node.id == nodeId) return node.title;
    return nodeId;
}

bool MultiplayerRunCoordinator::isBattleNode(const std::string& nodeId) const
{
    if (runs.empty()) return false;
    const auto& nodes = runs.begin()->second->nodes();
    const auto found = std::find_if(nodes.begin(), nodes.end(), [&nodeId](const MapNode& node) {
        return node.id == nodeId;
    });
    return found != nodes.end();
}

RunFeedback MultiplayerRunCoordinator::enterNode(const std::string& nodeId)
{
    const auto available = availableNodeIds();
    if (std::find(available.begin(), available.end(), nodeId) == available.end())
        return {false, "The chapter node is not available to both players."};

    for (auto& entry : runs)
    {
        const auto result = entry.second->enterNode(nodeId);
        if (!result.accepted) return result;
    }
    return {true, "Both players entered chapter node " + nodeId + "."};
}

const BattleConfig* MultiplayerRunCoordinator::currentBattleConfig() const
{
    if (runs.empty()) return nullptr;
    if (runs.begin()->second->phase() != RunPhase::Battle) return nullptr;
    const MapNode* node = runs.begin()->second->currentNode();
    if (!node) return nullptr;
    return &node->battle;
}

std::vector<PlayerState> MultiplayerRunCoordinator::players() const
{
    std::vector<PlayerState> result;
    result.reserve(playerOrder.size());
    for (const auto& playerId : playerOrder)
        result.push_back(runs.at(playerId)->players().front());
    return result;
}

const RunState* MultiplayerRunCoordinator::findRun(const PlayerId& playerId) const
{
    const auto found = runs.find(playerId);
    return found == runs.end() ? nullptr : found->second.get();
}

RunState* MultiplayerRunCoordinator::findRun(const PlayerId& playerId)
{
    const auto found = runs.find(playerId);
    return found == runs.end() ? nullptr : found->second.get();
}

}  // namespace adventure
}  // namespace tower
