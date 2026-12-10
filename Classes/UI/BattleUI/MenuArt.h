#pragma once

#include "UI/BattleUI/BattleArt.h"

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

inline void roleCard(Node* parent, float x, bool warrior) {
    const Color3B accent = warrior ? Color3B(145, 73, 51) : kMint;
    auto card = panel(parent, Rect(x, 274, 458, 248), kPanel);
    outline(card, 458, 248, accent);
    panel(card, Rect(2, 2, 170, 244), warrior ? Color3B(248, 229, 203) : Color3B(224, 237, 214));
    playerActor(card, Vec2(87, 125), warrior ? "character_warrior" : "character_ranger", 145, true);
    label(card, warrior ? u8"战士" : u8"游侠", 196, 222, 32, accent);
    label(card, warrior ? u8"举盾抵挡攻击，\n用盾击反攻。" : u8"用毒箭叠加中毒，\n抽牌寻找下一击。", 196, 161, 19, kMuted);
}
} // namespace menuArt
