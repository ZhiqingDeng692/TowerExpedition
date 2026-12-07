#include "Adventure/RunState.h"

#include <algorithm>
#include <atomic>
#include <set>
#include <random>
#include <stdexcept>

namespace tower {
namespace adventure {
namespace {
std::atomic<unsigned long long> nextRunId{0};

PlayerState withRewards(const PlayerState& player, const std::vector<CardId>& deck,
    const std::vector<RelicId>& relics, int hp) {
    return PlayerState(player.getPlayerId(), player.getCharacterId(), hp, player.getMaxHp(),
        player.getShield(), player.getPoison(), player.getEnergy(), player.getMaxEnergy(), deck,
        relics, player.getHand(), player.getDrawPile(), player.getDiscardPile(), player.getExhaustPile());
}
}  // namespace

RunState::RunState(const std::vector<PlayerState>& initialPlayers, const std::vector<MapNode>& nodes,
    const std::vector<CardId>& rewardPool, std::shared_ptr<const IBattleContentProvider> content)
    : content_(std::move(content)), players_(initialPlayers), nodes_(nodes), rewardPool_(rewardPool),
      runId_(std::to_string(++nextRunId)) {
    if (!content_ || players_.size() != 1 || players_.front().getHp() <= 0 || nodes_.empty() || rewardPool_.empty()) {
        throw std::invalid_argument("Adventure prototype requires one living player, a map and rewards");
    }
    std::set<std::string> ids;
    std::set<std::string> destinations;
    for (auto& node : nodes_) {
        if (node.id.empty() || !ids.insert(node.id).second ||
            ((node.kind == NodeKind::Battle) == node.battle.getEnemies().empty()) ||
            (node.kind == NodeKind::Campfire && !content_->findCard(node.forgedCard)) ||
            (node.finalEncounter != node.next.empty())) {
            throw std::invalid_argument("Invalid adventure node");
        }
        if ((!node.relicReward.empty() && !content_->findRelic(node.relicReward)) ||
            node.supplyPercent < 0 || node.supplyPercent > 100) throw std::invalid_argument("Invalid node reward");
        node.status = NodeStatus::Locked;
        destinations.insert(node.next.begin(), node.next.end());
    }
    for (const auto& id : destinations) {
        if (!ids.count(id)) throw std::invalid_argument("Unknown next node");
    }
    // Validate acyclicity so a malformed map cannot silently create an endless run.
    std::set<std::string> visited;
    while (visited.size() < nodes_.size()) {
        const auto previousSize = visited.size();
        for (const auto& node : nodes_) {
            if (visited.count(node.id)) continue;
            bool ready = true;
            for (const auto& parent : nodes_) {
                if (std::find(parent.next.begin(), parent.next.end(), node.id) != parent.next.end() &&
                    !visited.count(parent.id)) ready = false;
            }
            if (ready) visited.insert(node.id);
        }
        if (visited.size() == previousSize) throw std::invalid_argument("Adventure map contains a cycle");
    }
    for (auto& node : nodes_) {
        if (!destinations.count(node.id)) node.status = NodeStatus::Available;
    }
    for (const auto& id : rewardPool_) {
        if (!content_->findCard(id)) throw std::invalid_argument("Unknown reward card");
    }
}

const MapNode* RunState::currentNode() const {
    const auto node = std::find_if(nodes_.begin(), nodes_.end(), [this](const MapNode& value) {
        return value.id == currentNodeId_;
    });
    return node == nodes_.end() ? nullptr : &*node;
}

int RunState::completedCount() const {
    return static_cast<int>(std::count_if(nodes_.begin(), nodes_.end(), [](const MapNode& node) {
        return node.status == NodeStatus::Completed;
    }));
}

RunFeedback RunState::enterNode(const std::string& nodeId) {
    if (phase_ != RunPhase::Map) return {false, u8"请先完成当前战斗或领取奖励。"};
    auto selected = std::find_if(nodes_.begin(), nodes_.end(), [&nodeId](const MapNode& node) {
        return node.id == nodeId && node.status == NodeStatus::Available;
    });
    if (selected == nodes_.end()) return {false, u8"该节点不可进入，不能跳关或重复挑战。"};
    for (auto& node : nodes_) {
        if (node.status == NodeStatus::Available) node.status = NodeStatus::Skipped;
    }
    selected->status = NodeStatus::InProgress;
    currentNodeId_ = nodeId;
    if (selected->kind == NodeKind::Shop) {
        openOffer();
        return {true, u8"挑选一张职业牌，或保留金币离开。"};
    }
    if (selected->kind == NodeKind::Campfire) {
        phase_ = RunPhase::Campfire;
        return {true, u8"营火旁可以进行一次整备。"};
    }
    phase_ = RunPhase::Battle;
    return {true, u8"进入「" + selected->title + u8"」。"};
}

RunFeedback RunState::useCampfire(CampAction action, const CardId& card) {
    if (phase_ != RunPhase::Campfire) return {false, u8"当前不在营火。"};
    const auto& node = *currentNode();
    const auto& player = players_.front();
    auto deck = player.getDeck();
    int hp = player.getHp();
    std::string message = u8"收拾行囊，继续前进。";
    if (action == CampAction::Rest) {
        int heal = std::min(player.getMaxHp() - hp, player.getMaxHp() * node.supplyPercent / 100);
        hp += heal;
        message = u8"休息恢复了 " + std::to_string(heal) + u8" 点生命。";
    } else if (action == CampAction::Upgrade) {
        auto strike = std::find(deck.begin(), deck.end(), "card_strike");
        if (strike == deck.end()) return {false, u8"没有可以强化的打击。"};
        *strike = node.forgedCard;
        message = u8"一张打击已强化为「" + content_->findCard(*strike)->getName() + u8"」。";
    } else if (action == CampAction::Remove) {
        auto selected = std::find(deck.begin(), deck.end(), card);
        if (selected == deck.end() || deck.size() <= 1) return {false, u8"请选择可移除的卡牌。"};
        deck.erase(selected);
        message = u8"已移除一张「" + content_->findCard(card)->getName() + u8"」。";
    }
    players_.front() = withRewards(player, deck, player.getRelics(), hp);
    completeNode();
    phase_ = RunPhase::Map;
    return {true, message};
}

RunFeedback RunState::finishBattle(const BattleState& snapshot) {
    if (phase_ != RunPhase::Battle || !currentNode()) return {false, u8"当前没有待结算的战斗。"};
    if (snapshot.getPhase() != BattlePhase::Finished || snapshot.getResult() == BattleResultType::None) {
        return {false, u8"战斗尚未结束，不能进入奖励。"};
    }
    if (snapshot.getPlayers().size() != 1 ||
        snapshot.getPlayers().front().getPlayerId() != players_.front().getPlayerId()) {
        return {false, u8"战斗玩家与当前冒险不一致。"};
    }
    players_ = snapshot.getPlayers();  // Own the output before a controller is replaced.
    if (snapshot.getResult() == BattleResultType::Defeat) {
        phase_ = RunPhase::Defeat;
        return {true, u8"冒险暂告一段落，可以重新出发。"};
    }
    if (currentNode()->finalEncounter) {
        completeNode();
        phase_ = RunPhase::Victory;
        return {true, u8"抵达花园尽头，冒险完成！"};
    }
    coins_ += currentNode()->coinReward;
    openOffer();
    return {true, u8"战斗胜利！选择一张牌加入卡组，也可以跳过。"};
}

void RunState::openOffer() {
    reward_.id = runId_ + ":" + currentNodeId_;
    reward_.cards = rewardPool_;
    if (reward_.cards.size() > 3) {
        std::mt19937 random(std::random_device{}());
        std::shuffle(reward_.cards.begin(), reward_.cards.end(), random);
        reward_.cards.resize(3);
    }
    phase_ = RunPhase::Reward;
}

void RunState::completeNode() {
    auto selected = std::find_if(nodes_.begin(), nodes_.end(), [this](const MapNode& node) {
        return node.id == currentNodeId_;
    });
    selected->status = NodeStatus::Completed;
    for (auto& node : nodes_) {
        if (std::find(selected->next.begin(), selected->next.end(), node.id) != selected->next.end()) {
            node.status = NodeStatus::Available;
        }
    }
}

RunFeedback RunState::consumeReward(const std::string& offerId, const CardId* cardId) {
    if (phase_ != RunPhase::Reward || offerId != reward_.id || reward_.id.empty()) {
        return {false, u8"这份奖励已处理或已失效。"};
    }
    const auto& player = players_.front();
    auto deck = player.getDeck();
    if (cardId) {
        if (std::find(reward_.cards.begin(), reward_.cards.end(), *cardId) == reward_.cards.end() ||
            !content_->findCard(*cardId)) return {false, u8"请选择本次奖励中的卡牌。"};
        if (currentNode()->kind == NodeKind::Shop) {
            if (coins_ < shopPrice()) return {false, u8"金币不足。"};
            coins_ -= shopPrice();
        }
        deck.push_back(*cardId);  // Keep duplicates: two identical cards are two deck entries.
    }
    const auto& node = *currentNode();
    auto relics = player.getRelics();
    std::string message = cardId ? u8"卡牌已加入卡组。" : u8"已跳过选牌。";
    if (!node.relicReward.empty() && std::find(relics.begin(), relics.end(), node.relicReward) == relics.end()) {
        relics.push_back(node.relicReward);
        message += u8"获得" + content_->findRelic(node.relicReward)->getName() + u8"。";
    }
    players_.front() = withRewards(player, deck, relics, player.getHp());
    reward_ = RewardOffer{};
    completeNode();
    phase_ = RunPhase::Map;
    return {true, message};
}

RunFeedback RunState::chooseReward(const std::string& offerId, const CardId& cardId) {
    return consumeReward(offerId, &cardId);
}

RunFeedback RunState::skipReward(const std::string& offerId) {
    return consumeReward(offerId, nullptr);
}

}  // namespace adventure
}  // namespace tower

