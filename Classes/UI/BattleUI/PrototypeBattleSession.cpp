#include "UI/BattleUI/PrototypeBattleSession.h"

#include <algorithm>

namespace tower {
namespace prototype {
namespace {
ActionFeedback feedback(bool accepted, const std::string& message) {
    ActionFeedback result;
    result.accepted = accepted;
    result.message = message;
    return result;
}
}  // namespace

DemoBattleSession::DemoBattleSession() { reset(); }

const BattleViewState& DemoBattleSession::state() const { return state_; }

void DemoBattleSession::reset() {
    const int version = state_.version + 1;
    state_ = BattleViewState();
    state_.version = version;
    EnemyViewData slime;
    slime.id = 10;
    slime.name = u8"史莱姆";
    slime.intent = u8"攻击 8";
    slime.hp = 22;
    slime.maxHp = 30;
    slime.poison = 2;
    state_.enemies.push_back(slime);
    EnemyViewData goblin;
    goblin.id = 20;
    goblin.name = u8"哥布林";
    goblin.intent = u8"获得护盾 6";
    goblin.hp = goblin.maxHp = 35;
    state_.enemies.push_back(goblin);
    dealDemoHand();
    appendLog(u8"演示开始：请选择手牌。");
}

void DemoBattleSession::dealDemoHand() {
    state_.hand.clear();
    const char* names[] = {u8"打击", u8"防御", u8"重击", u8"蓄力重击",
                           u8"打击", u8"防御", u8"战术防御", u8"打击"};
    const int costs[] = {1, 1, 2, 4, 1, 1, 1, 1};
    const int values[] = {6, 5, 12, 24, 6, 5, 7, 6};
    for (int i = 0; i < 8; ++i) {
        CardViewData card;
        card.instanceId = nextInstanceId_++;
        card.name = names[i];
        card.cost = costs[i];
        card.demoValue = values[i];
        card.target = (i == 1 || i == 5 || i == 6) ? TargetType::Self : TargetType::Enemy;
        if (i == 6) {
            card.description = u8"演示：获得 7 点护盾。长文本会在详情区换行；先选择，再点击右侧确认出牌。";
        } else if (card.target == TargetType::Self) {
            card.description = u8"演示：获得 5 点护盾。无需选择敌人，点击确认出牌。";
        } else {
            card.description = u8"演示：对一个敌人造成 " + std::to_string(card.demoValue) + u8" 点伤害。请选择敌人。";
        }
        state_.hand.push_back(card);
    }
}

void DemoBattleSession::appendLog(const std::string& message) {
    state_.log.push_back(message);
    if (state_.log.size() > 4) state_.log.erase(state_.log.begin());
}

ActionFeedback DemoBattleSession::submit(const BattleAction& action) {
    if (action.expectedVersion != state_.version) return feedback(false, u8"状态已更新，请重新选择。");
    if (state_.finished) return feedback(false, u8"演示战斗已结束，请重置或返回。");
    if (action.playerId != state_.localPlayerId) return feedback(false, u8"不能操作其他玩家的牌。");

    if (action.type == ActionType::EndTurn) {
        // Minimal, deterministic feedback fixture. A will own the actual turn rules.
        appendLog(u8"结束回合，演示敌人行动。");
        if (state_.enemies[0].hp > 0) {
            const int absorbed = std::min(state_.shield, 8);
            state_.shield -= absorbed;
            state_.hp = std::max(0, state_.hp - (8 - absorbed));
        }
        if (state_.enemies[1].hp > 0) state_.enemies[1].shield += 6;
        state_.discardCount += static_cast<int>(state_.hand.size());
        if (state_.hp == 0) {
            state_.finished = true;
            appendLog(u8"演示失败：点击重置可重新体验。");
        } else {
            ++state_.turn;
            state_.shield = 0;
            state_.energy = 3;
            dealDemoHand();
            appendLog(u8"新回合：刷新演示手牌和能量。");
        }
        ++state_.version;
        return feedback(true, state_.finished ? u8"演示失败，请重置。" : u8"已进入你的下一回合。");
    }

    const auto card = std::find_if(state_.hand.begin(), state_.hand.end(),
        [&action](const CardViewData& value) { return value.instanceId == action.cardInstanceId; });
    if (card == state_.hand.end()) return feedback(false, u8"这张牌已不在手牌中。");
    if (card->cost > state_.energy) return feedback(false, u8"能量不足：没有消耗卡牌或能量。");
    auto enemy = state_.enemies.end();
    if (card->target == TargetType::Enemy) {
        enemy = std::find_if(state_.enemies.begin(), state_.enemies.end(),
            [&action](const EnemyViewData& value) { return value.id == action.targetId; });
        if (enemy == state_.enemies.end() || enemy->hp <= 0) {
            return feedback(false, u8"请选择仍然存活的敌人。");
        }
    } else if (action.targetId != state_.localPlayerId) {
        return feedback(false, u8"这张牌只能对自己使用。");
    }

    // All validation precedes changes, so failed commands leave the snapshot intact.
    const std::string name = card->name;
    state_.energy -= card->cost;
    if (enemy != state_.enemies.end()) {
        const int absorbed = std::min(enemy->shield, card->demoValue);
        enemy->shield -= absorbed;
        enemy->hp = std::max(0, enemy->hp - (card->demoValue - absorbed));
        if (enemy->id == 20 && enemy->hp > 0 && enemy->hp <= 15) enemy->intent = u8"获得护盾 6 · 低血量展示";
    } else {
        state_.shield += card->demoValue;
    }
    state_.hand.erase(card);
    ++state_.discardCount;
    ++state_.version;
    appendLog(u8"打出「" + name + u8"」。");
    state_.victory = std::all_of(state_.enemies.begin(), state_.enemies.end(),
        [](const EnemyViewData& value) { return value.hp == 0; });
    state_.finished = state_.victory;
    if (state_.victory) appendLog(u8"演示胜利：点击重置可重新体验。");
    return feedback(true, state_.victory ? u8"演示胜利！可重置或返回示例。" : u8"已出牌，请继续操作。");
}

}  // namespace prototype
}  // namespace tower
