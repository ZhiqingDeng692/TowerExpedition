#pragma once

#include "UI/BattleUI/BattleArt.h"
#include "Content/GameContentProvider.h"

namespace menuArt {
using namespace battleArt;

inline Label* centered(Node* parent, const std::string& text, const Rect& area,
                       float size, const Color3B& color = kText) {
    auto caption = label(parent, text, area.getMinX(), area.getMaxY(), size, color, area.size);
    caption->setAlignment(TextHAlignment::CENTER, TextVAlignment::CENTER);
    return caption;
}

inline void styleButton(ui::Layout* item, const std::string& text, bool enabled, bool primary = false) {
    auto caption = static_cast<Label*>(item->getChildByName("caption"));
    caption->setString(text);
    caption->setTextColor(Color4B(!enabled ? kMuted : primary ? kPanel : kText));
    item->setBackGroundColor(!enabled ? Color3B(233, 231, 217) :
                             primary ? kMint : Color3B(216, 231, 199));
    item->setTouchEnabled(enabled);
}

inline ui::Layout* actionButton(Node* parent, const Rect& area, const std::string& text,
                                const std::function<void()>& action, bool primary = false) {
    auto item = panel(parent, area, kPanel);
    centered(item, text, Rect(Vec2::ZERO, area.size), 21)->setName("caption");
    styleButton(item, text, true, primary);
    item->addClickEventListener([action](Ref*) { action(); });
    return item;
}

// A stepped skyline keeps the scenery aligned with the pixel characters.
inline void landscape(Node* parent) {
    panel(parent, Rect(0, 0, 1280, 720), kBackground);
    auto ink = DrawNode::create();
    parent->addChild(ink);
    auto block = [ink](float x, float y, float width, float height, Color3B color) {
        ink->drawSolidRect(Vec2(x,y), Vec2(x + width,y + height), Color4F(Color4B(color)));
    };
    for (int i = 0; i < 80; ++i) {
        float x = i * 16.f;
        float farHill = 336 - 8.f * std::min(std::abs(i - 11), std::abs(i - 67));
        float nearHill = 216 - 4.f * std::min(std::abs(i - 3), std::abs(i - 75));
        block(x, 0, 16, farHill, Color3B(222, 232, 200));
        block(x, 0, 16, nearHill, Color3B(185, 209, 153));
    }
    block(0, 0, 1280, 88, Color3B(146, 180, 115));
    block(0, 80, 1280, 8, Color3B(200, 221, 143));
    for (float x : {42.f, 132.f, 1150.f, 1240.f}) {
        const float base = (x < 100 || x > 1200) ? 94.f : 58.f;
        block(x-6, base, 12, 42, Color3B(138, 102, 68));
        for (int row = 0; row < 5; ++row) {
            float w = 42.f - 7.f * row;
            block(x-w, base+32+row*19, 2*w, 20, Color3B(89, 141, 92));
            block(x-w, base+32+row*19, w, 20, Color3B(112, 163, 97));
        }
    }
    for (float x : {86.f, 181.f, 235.f, 1050.f, 1104.f, 1208.f}) {
        block(x, 28, 4, 14, kMint);
        block(x-4, 40, 12, 8, Color3B(255, 231, 158));
    }
}

struct RoleStyle {
    CharacterId id;
    std::string hint;
    Color3B ink, tint;
};

inline const std::vector<RoleStyle>& roles() {
    static const std::vector<RoleStyle> list = {
        {"character_warrior", u8"举盾防守，盾击反攻", {145,73,51}, {248,229,203}},
        {"character_ranger", u8"毒箭叠毒，抽牌追击", kMint, {224,237,214}},
        {"character_mage", u8"聚能抽牌，火球爆发", {94,72,146}, {237,228,250}},
        {"character_priest", u8"治疗伤势，为队友加盾", {147,85,66}, {255,230,220}}
    };
    return list;
}

inline const CharacterDefinition& definition(const RoleStyle& role) {
    static const GameContentProvider content;
    return *content.findCharacter(role.id);
}

inline Node* roleCard(Node* parent, size_t index, float y) {
    const auto& style = roles()[index];
    const auto& role = definition(style);
    const float x = 640.f + (float(index) - roles().size() * .5f) * 264.f + 8.f;
    auto card = panel(parent, Rect(x, y, 248, 318), kPanel);
    card->setLocalZOrder(3);
    outline(card, 248, 318, style.ink);
    panel(card, Rect(2, 173, 244, 143), style.tint);
    playerActor(card, Vec2(124, 245), style.id, 126, true);
    centered(card, role.getName(), Rect(0, 132, 248, 40), 28, style.ink);
    centered(card, u8"生命 " + std::to_string(role.getMaxHp()) + u8"    能量 " +
        std::to_string(role.getMaxEnergy()), Rect(0, 101, 248, 30), 18);
    centered(card, style.hint, Rect(0, 70, 248, 30), 17, kMuted);
    return card;
}
} // namespace menuArt
