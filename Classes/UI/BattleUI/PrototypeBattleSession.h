#pragma once

#include "Common/IBattleContentProvider.h"
#include "Common/IBattleController.h"

#include <memory>

// C-local prototype types. These are not the team's public battle protocol.
namespace tower {
namespace prototype {

enum class ActionType { PlayCard, EndTurn };

std::string cardEffectText(const CardDefinition& card);

struct CardViewData {
    CardInstanceId instanceId = 0;
    std::string name;
    std::string description;
    std::string shortEffect;
    int cost = 0;
    int primaryValue = 0;
    bool available = true;
    TargetType target = TargetType::Enemy;
};

struct EnemyViewData {
    EnemyId id;
    EnemyTypeId typeId;
    std::string name;
    std::string intent;
    int hp = 0;
    int maxHp = 0;
    int shield = 0;
    int poison = 0;
};

struct AllyViewData {
    PlayerId id;
    CharacterId role;
    std::string name;
    int hp = 0;
    int maxHp = 0;
    int shield = 0;
    int poison = 0;
    int energy = 0;
    int maxEnergy = 0;
};

struct BattleViewState {
    CharacterId role;
    AllyViewData ally;
    int version = 0;
    PlayerId localPlayerId;
    std::string playerName;
    std::string relicNames;
    std::vector<RelicId> relicIds;
    int turn = 1;
    int hp = 0;
    int maxHp = 0;
    int shield = 0;
    int poison = 0;
    int energy = 0;
    int maxEnergy = 0;
    int drawCount = 0;
    int discardCount = 0;
    bool finished = false;
    bool victory = false;
    bool localTurn = false;
    std::vector<CardViewData> hand;
    std::vector<EnemyViewData> enemies;
    std::vector<std::string> log;
};

BattleViewState makeBattleView(const BattleState& snapshot,
    const IBattleContentProvider& content, const PlayerId& localPlayerId);

struct BattleAction {
    ActionType type = ActionType::PlayCard;
    PlayerId playerId;
    CardInstanceId cardInstanceId = 0;
    TargetRef target;
    int expectedVersion = 0;
};

struct ActionFeedback {
    bool accepted = false;
    std::string message;
};

// C-local presentation adapter. The underlying public controller is replaceable.
class IBattlePresentationSession {
public:
    virtual ~IBattlePresentationSession() = default;
    virtual const BattleViewState& state() const = 0;
    virtual BattleState snapshot() const = 0;
    virtual ActionFeedback submit(const BattleAction& action) = 0;
    virtual void reset() = 0;
};

class BattlePresentationSession final : public IBattlePresentationSession {
public:
    BattlePresentationSession(std::unique_ptr<IBattleController> controller,
        std::shared_ptr<const IBattleContentProvider> content, const BattleConfig& config,
        const std::vector<PlayerState>& initialPlayers, const PlayerId& localPlayerId);
    const BattleViewState& state() const override;
    BattleState snapshot() const override;
    ActionFeedback submit(const BattleAction& action) override;
    void reset() override;

private:
    void refresh();
    void appendLog(const std::string& message);
    std::unique_ptr<IBattleController> controller_;
    std::shared_ptr<const IBattleContentProvider> content_;
    BattleConfig config_;
    std::vector<PlayerState> initialPlayers_;
    PlayerId localPlayerId_;
    BattleViewState state_;
};

std::unique_ptr<IBattlePresentationSession> createDemoBattleSession();

}  // namespace prototype
}  // namespace tower
