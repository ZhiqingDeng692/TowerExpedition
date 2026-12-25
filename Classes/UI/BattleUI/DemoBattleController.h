#pragma once

#include "Common/IBattleContentProvider.h"
#include "Common/IBattleController.h"

#include <memory>

namespace tower {
namespace prototype {

// C-local deterministic fixture, not A's BattleEngine.
class DemoBattleController final : public IBattleController {
public:
    explicit DemoBattleController(std::shared_ptr<const IBattleContentProvider> content);
    ActionResult startBattle(const BattleConfig& config,
                            const std::vector<PlayerState>& players) override;
    ActionResult playCard(const PlayerId& playerId, CardInstanceId cardId,
                          const TargetRef& target) override;
    ActionResult endTurn(const PlayerId& playerId) override;
    const BattleState& getState() const override;
    bool isFinished() const override;

private:
    struct DemoEnemy {
        EnemyId id;
        EnemyTypeId typeId;
        int hp = 0;
        int maxHp = 0;
        int shield = 0;
        int poison = 0;
        EnemyIntent intent{EnemyActionType::Attack, 0};
    };
    void dealDemoHand();
    void publish();
    ActionResult validatePlayer(const PlayerId& id) const;
    std::shared_ptr<const IBattleContentProvider> content_;
    BattleState snapshot_{0, "", BattlePhase::NotStarted, {}, {}, BattleResultType::None};
    PlayerId playerId_;
    CharacterId characterId_;
    std::vector<RelicId> relics_;
    int hp_ = 0;
    int maxHp_ = 0;
    int energy_ = 0;
    int maxEnergy_ = 0;
    int shield_ = 0;
    int poison_ = 0;
    int round_ = 0;
    CardInstanceId nextId_ = (CardInstanceId(1) << 40);
    BattlePhase phase_ = BattlePhase::NotStarted;
    BattleResultType result_ = BattleResultType::None;
    std::vector<CardId> deck_;
    std::vector<CardInstanceState> hand_;
    std::vector<CardInstanceState> discardPile_;
    std::vector<DemoEnemy> enemies_;
};

std::shared_ptr<const IBattleContentProvider> createDemoContentProvider();
BattleConfig createDemoBattleConfig();
std::vector<PlayerConfig> createDemoPlayerConfigs();
std::vector<PlayerState> createDemoPlayerStates();

}  // namespace prototype
}  // namespace tower
