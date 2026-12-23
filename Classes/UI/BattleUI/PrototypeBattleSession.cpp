#include "UI/BattleUI/PrototypeBattleSession.h"
#include "UI/BattleUI/DemoBattleController.h"

#include <stdexcept>

namespace tower {
namespace prototype {
namespace {
std::string effectText(const EffectDefinition& effect) {
    switch (effect.getType()) {
    case EffectType::Damage: return u8"造成伤害 " + std::to_string(effect.getValue());
    case EffectType::GainShield: return u8"获得护盾 " + std::to_string(effect.getValue());
    case EffectType::ApplyPoison: return u8"施加中毒 " + std::to_string(effect.getValue());
    case EffectType::DrawCards: return u8"抽牌 " + std::to_string(effect.getValue());
    case EffectType::GainEnergy: return u8"获得能量 " + std::to_string(effect.getValue());
    case EffectType::Heal: return u8"恢复生命 " + std::to_string(effect.getValue());
    }
    return u8"未知效果";
}

std::string intentText(const EnemyIntent& intent) {
    switch (intent.getType()) {
    case EnemyActionType::Attack: return u8"攻击 " + std::to_string(intent.getValue());
    case EnemyActionType::Defend: return u8"获得护盾 " + std::to_string(intent.getValue());
    case EnemyActionType::ApplyPoison: return u8"施加中毒 " + std::to_string(intent.getValue());
    }
    return u8"未知意图";
}

ActionFeedback feedback(bool accepted, const std::string& message) {
    ActionFeedback value;
    value.accepted = accepted;
    value.message = message;
    return value;
}
}  // namespace

std::string cardEffectText(const CardDefinition& card) {
    std::string description;
    for (const auto& effect : card.getEffects()) {
        if (!description.empty()) description += u8"；";
        description += effectText(effect);
    }
    return description;
}

BattlePresentationSession::BattlePresentationSession(std::unique_ptr<IBattleController> controller,
    std::shared_ptr<const IBattleContentProvider> content, const BattleConfig& config,
    const std::vector<PlayerState>& initialPlayers, const PlayerId& localPlayerId)
    : controller_(std::move(controller)), content_(std::move(content)), config_(config),
      initialPlayers_(initialPlayers), localPlayerId_(localPlayerId) {
    if (!controller_ || !content_) throw std::invalid_argument("Battle adapter needs controller and content");
    reset();
}

const BattleViewState& BattlePresentationSession::state() const { return state_; }
BattleState BattlePresentationSession::snapshot() const { return controller_->getState(); }

BattleViewState makeBattleView(const BattleState& snapshot,
    const IBattleContentProvider& content, const PlayerId& localPlayerId) {
    BattleViewState state;
    state.localPlayerId = localPlayerId;
    state.turn = snapshot.getRound();
    state.finished = snapshot.getPhase() == BattlePhase::Finished;
    state.victory = snapshot.getResult() == BattleResultType::Victory;
    state.localTurn = snapshot.getPhase() == BattlePhase::PlayerTurn && snapshot.getActivePlayerId() == localPlayerId;
    state.playerName = localPlayerId;
    bool foundLocal = false;
    for (const auto& player : snapshot.getPlayers()) {
        const auto* character = content.findCharacter(player.getCharacterId());
        if (player.getPlayerId() != localPlayerId) {
            state.ally = {player.getPlayerId(), player.getCharacterId(),
                character ? character->getName() : player.getCharacterId(),
                player.getHp(), player.getMaxHp(), player.getShield(), player.getPoison(),
                player.getEnergy(), player.getMaxEnergy()};
            continue;
        }
        foundLocal = true;
        state.role = player.getCharacterId();
        state.playerName = character ? character->getName() : player.getCharacterId();
        state.relicIds = player.getRelics();
        for (const auto& id : player.getRelics()) {
            const auto* relic = content.findRelic(id);
            if (!state.relicNames.empty()) state.relicNames += " / ";
            state.relicNames += relic ? relic->getName() : id;
        }
        state.hp = player.getHp();
        state.maxHp = player.getMaxHp();
        state.shield = player.getShield();
        state.poison = player.getPoison();
        state.energy = player.getEnergy();
        state.maxEnergy = player.getMaxEnergy();
        state.drawCount = player.getDrawPileCount();
        state.discardCount = player.getDiscardPileCount();
        for (const auto& instance : player.getHand()) {
            CardViewData view;
            view.instanceId = instance.getInstanceId();
            const auto* card = content.findCard(instance.getCardId());
            if (card) {
                view.name = card->getName();
                view.cost = card->getCost();
                view.target = card->getTargetType();
                view.description = cardEffectText(*card);
                if (!card->getEffects().empty()) {
                    view.primaryValue = card->getEffects().front().getValue();
                    view.shortEffect = effectText(card->getEffects().front());
                } else {
                    view.shortEffect = u8"无直接效果";
                }
            } else {
                view.name = instance.getCardId();
                view.description = u8"缺少卡牌定义，暂不可使用。";
                view.available = false;
                view.shortEffect = u8"缺少定义";
            }
            state.hand.push_back(view);
        }
    }
    if (!foundLocal || state.hp <= 0) state.localTurn = false;
    for (const auto& enemy : snapshot.getEnemies()) {
        EnemyViewData view;
        view.id = enemy.getEnemyId();
        view.typeId = enemy.getEnemyTypeId();
        view.name = view.id;
        const auto* definition = content.findEnemy(enemy.getEnemyTypeId());
        if (definition) view.name = definition->getName();
        view.hp = enemy.getHp();
        view.maxHp = enemy.getMaxHp();
        view.shield = enemy.getShield();
        view.poison = enemy.getPoison();
        view.intent = intentText(enemy.getIntent());
        if (enemy.getIntent().hasTargets()) {
            view.intent += u8" → ";
            bool first = true;
            for (const auto& target : enemy.getIntent().getTargets()) {
                if (!first) view.intent += " / ";
                first = false;
                if (target.getType() == TargetType::Player && target.getId() == localPlayerId) view.intent += u8"你";
                else if (target.getType() == TargetType::Enemy && target.getId() == enemy.getEnemyId()) view.intent += u8"自身";
                else view.intent += target.getId();
            }
        }
        state.enemies.push_back(view);
    }
    return state;
}

void BattlePresentationSession::refresh() {
    auto next = makeBattleView(controller_->getState(), *content_, localPlayerId_);
    next.version = state_.version;
    next.log = std::move(state_.log);
    state_ = std::move(next);
}

void BattlePresentationSession::reset() {
    const auto result = controller_->startBattle(config_, initialPlayers_);
    ++state_.version;  // Local UI revision, not a network snapshot version.
    state_.log.clear();
    refresh();
    appendLog(result.getMessage());
    if (!result.isSuccess()) state_.localTurn = false;
}

void BattlePresentationSession::appendLog(const std::string& message) {
    state_.log.push_back(message);
    if (state_.log.size() > 4) state_.log.erase(state_.log.begin());
}

ActionFeedback BattlePresentationSession::submit(const BattleAction& action) {
    if (action.expectedVersion != state_.version) return feedback(false, u8"状态已更新，请重新选择。");
    // Rules belong to the controller, not this presentation adapter.
    const auto result = action.type == ActionType::EndTurn ? controller_->endTurn(action.playerId) :
        controller_->playCard(action.playerId, action.cardInstanceId, action.target);
    refresh();
    if (result.isSuccess()) {
        ++state_.version;
        appendLog(result.getMessage());
    }
    return feedback(result.isSuccess(), result.getMessage());
}

std::unique_ptr<IBattlePresentationSession> createDemoBattleSession() {
    auto content = createDemoContentProvider();
    std::unique_ptr<IBattleController> controller(new DemoBattleController(content));
    return std::unique_ptr<IBattlePresentationSession>(new BattlePresentationSession(
        std::move(controller), content, createDemoBattleConfig(), createDemoPlayerStates(), "player-one"));
}

}  // namespace prototype
}  // namespace tower
