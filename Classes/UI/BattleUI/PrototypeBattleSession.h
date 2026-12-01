#pragma once

#include <string>
#include <vector>

// C-local prototype types. These are not the team's public battle protocol.
namespace tower {
namespace prototype {

enum class TargetType { Enemy, Self };
enum class ActionType { PlayCard, EndTurn };

struct CardViewData {
    int instanceId = 0;
    std::string name;
    std::string description;
    int cost = 0;
    int demoValue = 0;
    TargetType target = TargetType::Enemy;
};

struct EnemyViewData {
    int id = 0;
    std::string name;
    std::string intent;
    int hp = 0;
    int maxHp = 0;
    int shield = 0;
    int poison = 0;
};

struct BattleViewState {
    int version = 0;
    int localPlayerId = 1;
    int turn = 1;
    int hp = 62;
    int maxHp = 80;
    int shield = 5;
    int energy = 3;
    int drawCount = 5;
    int discardCount = 0;
    bool finished = false;
    bool victory = false;
    std::vector<CardViewData> hand;
    std::vector<EnemyViewData> enemies;
    std::vector<std::string> log;
};

struct BattleAction {
    ActionType type = ActionType::PlayCard;
    int playerId = 1;
    int cardInstanceId = 0;
    int targetId = 0;
    int expectedVersion = 0;
};

struct ActionFeedback {
    bool accepted = false;
    std::string message;
};

// Replace this adapter after discussing A/D's actual interfaces.
// The scene only reads snapshots and submits actions; it never changes HP/energy.
class IBattlePresentationSession {
public:
    virtual ~IBattlePresentationSession() = default;
    virtual const BattleViewState& state() const = 0;
    virtual ActionFeedback submit(const BattleAction& action) = 0;
    virtual void reset() = 0;
};

// Deliberately incomplete display simulator: no real deck, poison, relic or net rules.
class DemoBattleSession final : public IBattlePresentationSession {
public:
    DemoBattleSession();
    const BattleViewState& state() const override;
    ActionFeedback submit(const BattleAction& action) override;
    void reset() override;

private:
    void dealDemoHand();
    void appendLog(const std::string& message);
    BattleViewState state_;
    int nextInstanceId_ = 100;
};

}  // namespace prototype
}  // namespace tower
