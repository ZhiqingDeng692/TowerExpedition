#pragma once

#include "UI/BattleUI/BattleArt.h"
#include "UI/BattleUI/PrototypeBattleSession.h"

namespace battleArt {
inline void rewardCard(Node* parent, const Vec2& origin, const CardDefinition& card,
                       const std::string& caption, bool enabled, const std::function<void()>& choose) {
    auto item = panel(parent, Rect(origin, Size(348, 250)), kPanel);
    outline(item, 348, 250, Color3B(190, 207, 174));
    const bool attack = card.getTargetType() == TargetType::Enemy;
    panel(item, Rect(2, 199, 344, 49), attack ? Color3B(245, 222, 204) : Color3B(220, 234, 205));
    label(item, std::to_string(card.getCost()) + u8" 费", 24, 238, 20, kMint);
    label(item, attack ? u8"单个敌人" : card.getTargetType() == TargetType::Player ?
          u8"指定玩家" : u8"无需选人", 235, 235, 17, kText);
    label(item, card.getName(), 24, 187, 30);
    label(item, tower::prototype::cardEffectText(card), 24, 134, 20, kMuted, Size(300, 62));
    button(item, Rect(24, 20, 300, 44), caption, enabled, choose, true);
}
} // namespace battleArt
