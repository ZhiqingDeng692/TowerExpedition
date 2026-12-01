#include "UI/BattleUI/DemoBattleController.h"

#include <algorithm>
#include <map>
#include <limits>
#include <set>

namespace tower {
namespace prototype {
namespace {
class DemoContentProvider final : public IBattleContentProvider {
public:
    DemoContentProvider() {
        addCard("strike", u8"打击", 1, TargetType::Enemy, EffectType::Damage, 6);
        addCard("guard", u8"防御", 1, TargetType::Player, EffectType::GainShield, 5);
        addCard("heavy", u8"重击", 2, TargetType::Enemy, EffectType::Damage, 12);
        addCard("charged", u8"蓄力重击", 4, TargetType::Enemy, EffectType::Damage, 24);
        addCard("tactical", u8"战术防御", 1, TargetType::Player, EffectType::GainShield, 7);
        characters_.emplace("warrior", CharacterDefinition("warrior", u8"小猫旅人", 80, 3,
            {"strike", "guard", "heavy", "charged", "strike", "guard", "tactical", "strike"}));
        enemies_.emplace("slime", EnemyDefinition("slime", u8"史莱姆", 30, EnemyIntent(EnemyActionType::Attack, 8)));
        enemies_.emplace("goblin", EnemyDefinition("goblin", u8"蘑菇精", 35, EnemyIntent(EnemyActionType::Defend, 6)));
        relics_.emplace("badge", RelicDefinition("badge", u8"守护徽章", BattleEventType::BattleStarted, {}));
        relics_.emplace("ring", RelicDefinition("ring", u8"荆棘之戒", BattleEventType::CardPlayed, {}));
    }
    const CardDefinition* findCard(const CardId& id) const override { return find(cards_, id); }
    const CharacterDefinition* findCharacter(const CharacterId& id) const override { return find(characters_, id); }
    const EnemyDefinition* findEnemy(const EnemyTypeId& id) const override { return find(enemies_, id); }
    const RelicDefinition* findRelic(const RelicId& id) const override { return find(relics_, id); }
    const IEnemyBehavior* findEnemyBehavior(const EnemyTypeId&) const override { return nullptr; }

private:
    template <typename T>
    static const T* find(const std::map<std::string, T>& values, const std::string& id) {
        const auto entry = values.find(id);
        return entry == values.end() ? nullptr : &entry->second;
    }
    void addCard(const CardId& id, const std::string& name, int cost, TargetType target, EffectType effect, int value) {
        cards_.emplace(id, CardDefinition(id, name, cost, target, {EffectDefinition(effect, value, target)}));
    }
    std::map<CardId, CardDefinition> cards_;
    std::map<CharacterId, CharacterDefinition> characters_;
    std::map<EnemyTypeId, EnemyDefinition> enemies_;
    std::map<RelicId, RelicDefinition> relics_;
};
}  // namespace

std::shared_ptr<const IBattleContentProvider> createDemoContentProvider() {
    return std::make_shared<DemoContentProvider>();
}

BattleConfig createDemoBattleConfig() {
    return BattleConfig({EnemyConfig("enemy-slime-a", "slime"), EnemyConfig("enemy-goblin-b", "goblin")}, 42);
}

std::vector<PlayerConfig> createDemoPlayerConfigs() {
    return {PlayerConfig("player-one", "warrior",
        {"strike", "guard", "heavy", "charged", "strike", "guard", "tactical", "strike"}, {"badge", "ring"})};
}

std::vector<PlayerState> createDemoPlayerStates() {
    return {PlayerState("player-one", 62, 80, 5, 0, 3, 3, {}, 5, 0, 0)};
}

DemoBattleController::DemoBattleController(std::shared_ptr<const IBattleContentProvider> content,
    const std::vector<PlayerConfig>& playerConfigs)
    : content_(std::move(content)), playerConfigs_(playerConfigs) {}

ActionResult DemoBattleController::startBattle(const BattleConfig& config, const std::vector<PlayerState>& players) {
    if (!content_ || players.size() != 1 || config.getEnemies().empty()) {
        return ActionResult::Failure(ActionError::InvalidPlayer, u8"演示控制器需要一个玩家和至少一个敌人。");
    }
    const auto& incoming = players.front();
    const auto metadata = std::find_if(playerConfigs_.begin(), playerConfigs_.end(),
        [&incoming](const PlayerConfig& value) { return value.getPlayerId() == incoming.getPlayerId(); });
    if (metadata == playerConfigs_.end() || incoming.getMaxHp() <= 0 || incoming.getHp() <= 0 ||
        incoming.getHp() > incoming.getMaxHp() || incoming.getMaxEnergy() < 0 || incoming.getEnergy() < 0 ||
        incoming.getEnergy() > incoming.getMaxEnergy() || incoming.getShield() < 0 || incoming.getPoison() < 0 ||
        incoming.getDrawPileCount() < 0 || incoming.getDiscardPileCount() < 0 || incoming.getExhaustPileCount() < 0) {
        return ActionResult::Failure(ActionError::InvalidPlayer, u8"传入的玩家状态或演示内容关联无效。");
    }
    const auto& player = *metadata;
    const auto* character = content_->findCharacter(player.getCharacterId());
    if (player.getPlayerId().empty() || !character || player.getStartingDeck().empty()) {
        return ActionResult::Failure(ActionError::InvalidPlayer, u8"演示玩家或角色配置不完整。");
    }
    for (const auto& id : player.getStartingDeck()) {
        const auto* card = content_->findCard(id);
        if (!card || card->getCost() < 0) return ActionResult::Failure(ActionError::CardNotFound, u8"演示卡牌配置无效。");
    }
    std::set<CardInstanceId> instanceIds;
    CardInstanceId nextId = nextId_;
    for (const auto& instance : incoming.getHand()) {
        if (!content_->findCard(instance.getCardId()) || instance.getInstanceId() == std::numeric_limits<CardInstanceId>::max() ||
            !instanceIds.insert(instance.getInstanceId()).second) {
            return ActionResult::Failure(ActionError::CardNotFound, u8"传入手牌的定义或实例 ID 无效。");
        }
        nextId = std::max(nextId, instance.getInstanceId() + 1);
    }
    std::vector<DemoEnemy> enemies;
    std::set<EnemyId> ids;
    for (const auto& entry : config.getEnemies()) {
        const auto* definition = content_->findEnemy(entry.getEnemyTypeId());
        if (!definition || entry.getEnemyId().empty() || !ids.insert(entry.getEnemyId()).second) {
            return ActionResult::Failure(ActionError::InvalidTarget, u8"演示敌人配置无效。");
        }
        DemoEnemy enemy;
        enemy.id = entry.getEnemyId();
        enemy.maxHp = definition->getMaxHp();
        enemy.hp = entry.getEnemyTypeId() == "slime" ? std::min(22, enemy.maxHp) : enemy.maxHp;
        enemy.poison = entry.getEnemyTypeId() == "slime" ? 2 : 0;  // Display only.
        enemy.intent = definition->getInitialIntent();
        enemies.push_back(enemy);
    }
    playerId_ = player.getPlayerId();
    maxHp_ = incoming.getMaxHp();
    hp_ = incoming.getHp();
    maxEnergy_ = incoming.getMaxEnergy();
    energy_ = incoming.getEnergy();
    shield_ = incoming.getShield();
    poison_ = incoming.getPoison();
    drawCount_ = incoming.getDrawPileCount();
    discard_ = incoming.getDiscardPileCount();
    exhaustCount_ = incoming.getExhaustPileCount();
    round_ = 1;
    phase_ = BattlePhase::PlayerTurn;
    result_ = BattleResultType::None;
    deck_ = player.getStartingDeck();
    enemies_ = std::move(enemies);
    hand_ = incoming.getHand();
    nextId_ = nextId;
    // An empty input hand starts the existing display fixture, not a real deck system.
    if (hand_.empty()) dealDemoHand();
    publish();
    return ActionResult::Success(u8"演示开始：通过公共战斗接口操作。");
}

void DemoBattleController::dealDemoHand() {
    hand_.clear();
    for (const auto& id : deck_) hand_.emplace_back(nextId_++, id);
}

void DemoBattleController::publish() {
    std::vector<PlayerState> players;
    players.emplace_back(playerId_, hp_, maxHp_, shield_, poison_, energy_, maxEnergy_, hand_,
                         drawCount_, discard_, exhaustCount_);
    std::vector<EnemyState> enemies;
    for (const auto& enemy : enemies_) {
        enemies.emplace_back(enemy.id, enemy.hp, enemy.maxHp, enemy.shield, enemy.poison, enemy.intent);
    }
    snapshot_ = BattleState(round_, playerId_, phase_, players, enemies, result_);
}

ActionResult DemoBattleController::validatePlayer(const PlayerId& id) const {
    if (phase_ == BattlePhase::NotStarted) return ActionResult::Failure(ActionError::BattleNotStarted, u8"战斗尚未开始。");
    if (isFinished()) return ActionResult::Failure(ActionError::BattleFinished, u8"演示已结束，请重置。");
    if (id != playerId_) return ActionResult::Failure(ActionError::InvalidPlayer, u8"不能操作其他玩家的牌。");
    if (phase_ != BattlePhase::PlayerTurn) return ActionResult::Failure(ActionError::NotYourTurn, u8"尚未轮到你行动。");
    return ActionResult::Success();
}

ActionResult DemoBattleController::playCard(const PlayerId& playerId, CardInstanceId cardId, const TargetRef& target) {
    const auto validPlayer = validatePlayer(playerId);
    if (!validPlayer.isSuccess()) return validPlayer;
    const auto instance = std::find_if(hand_.begin(), hand_.end(), [cardId](const CardInstanceState& card) {
        return card.getInstanceId() == cardId;
    });
    if (instance == hand_.end()) return ActionResult::Failure(ActionError::CardNotInHand, u8"这张牌已不在手牌中。");
    const auto* card = content_->findCard(instance->getCardId());
    if (!card) return ActionResult::Failure(ActionError::CardNotFound, u8"找不到卡牌定义。");
    if (card->getCost() > energy_) return ActionResult::Failure(ActionError::NotEnoughEnergy, u8"能量不足，没有消耗卡牌或能量。");
    auto enemy = enemies_.end();
    if (card->getTargetType() == TargetType::Enemy) {
        enemy = std::find_if(enemies_.begin(), enemies_.end(), [&target](const DemoEnemy& value) {
            return value.id == target.getId();
        });
        if (target.getType() != TargetType::Enemy || enemy == enemies_.end() || enemy->hp <= 0) {
            return ActionResult::Failure(ActionError::InvalidTarget, u8"请选择仍然存活的敌人。");
        }
    } else if (card->getTargetType() == TargetType::Player) {
        if (target.getType() != TargetType::Player || target.getId() != playerId_) {
            return ActionResult::Failure(ActionError::InvalidTarget, u8"演示中的防御牌只对自己使用。");
        }
    } else if (target.getType() != TargetType::None) {
        return ActionResult::Failure(ActionError::InvalidTarget, u8"这张牌无需目标。");
    }
    for (const auto& effect : card->getEffects()) {
        if (effect.getValue() < 0 ||
            (effect.getType() == EffectType::Damage && enemy == enemies_.end()) ||
            (effect.getType() == EffectType::GainShield && card->getTargetType() != TargetType::Player) ||
            (effect.getType() != EffectType::Damage && effect.getType() != EffectType::GainShield)) {
            return ActionResult::Failure(ActionError::InvalidTarget, u8"该效果超出演示控制器范围。");
        }
    }
    energy_ -= card->getCost();
    for (const auto& effect : card->getEffects()) {
        if (effect.getType() == EffectType::Damage) {
            const int absorbed = std::min(enemy->shield, effect.getValue());
            enemy->shield -= absorbed;
            enemy->hp = std::max(0, enemy->hp - (effect.getValue() - absorbed));
        } else {
            shield_ += effect.getValue();
        }
    }
    hand_.erase(instance);
    ++discard_;
    if (std::all_of(enemies_.begin(), enemies_.end(), [](const DemoEnemy& value) { return value.hp == 0; })) {
        phase_ = BattlePhase::Finished;
        result_ = BattleResultType::Victory;
    }
    publish();
    return ActionResult::Success(isFinished() ? u8"演示胜利！可重置或返回。" : u8"打出「" + card->getName() + u8"」。");
}

ActionResult DemoBattleController::endTurn(const PlayerId& playerId) {
    const auto validPlayer = validatePlayer(playerId);
    if (!validPlayer.isSuccess()) return validPlayer;
    for (auto& enemy : enemies_) {
        if (enemy.hp <= 0) continue;
        if (enemy.intent.getType() == EnemyActionType::Attack) {
            const int absorbed = std::min(shield_, enemy.intent.getValue());
            shield_ -= absorbed;
            hp_ = std::max(0, hp_ - (enemy.intent.getValue() - absorbed));
        } else if (enemy.intent.getType() == EnemyActionType::Defend) {
            enemy.shield += enemy.intent.getValue();
        }
    }
    discard_ += static_cast<int>(hand_.size());
    if (hp_ == 0) {
        phase_ = BattlePhase::Finished;
        result_ = BattleResultType::Defeat;
    } else {
        ++round_;
        shield_ = 0;
        energy_ = maxEnergy_;
        dealDemoHand();
    }
    publish();
    return ActionResult::Success(isFinished() ? u8"演示失败，请重置。" : u8"演示敌人行动完成，新回合已恢复能量和手牌。");
}

const BattleState& DemoBattleController::getState() const { return snapshot_; }
const std::vector<PlayerState>& DemoBattleController::getPlayerStates() const { return snapshot_.getPlayers(); }
bool DemoBattleController::isFinished() const { return phase_ == BattlePhase::Finished; }

}  // namespace prototype
}  // namespace tower
