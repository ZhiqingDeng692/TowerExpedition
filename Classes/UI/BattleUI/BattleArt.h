#pragma once
#include "cocos2d.h"
#include "ui/UILayout.h"
#include "ui/UIScale9Sprite.h"
#include "Common/BattleTypes.h"
#include <algorithm>
#include <functional>

namespace battleArt {
using namespace cocos2d;
const Color3B kBackground(250, 246, 233);
const Color3B kPanel(255, 253, 245);
const Color3B kText(62, 78, 61);
const Color3B kMuted(105, 122, 96);
const Color3B kMint(66, 120, 79);
const Color3B kAmber(147, 101, 43);
const Color3B kRed(166, 66, 76);
const int kPageSize = 5;
const float kWidth = 1280;
const float kHeight = 720;
// Desktop window size; the 1280 x 720 layout scales to fit this window.

inline Rect playerBounds() { return Rect(32, 354, 248, 226); }
inline Rect enemyBounds(std::size_t index) { return Rect(628 + static_cast<float>(index) * 316, 354, 304, 226); }

inline Label* label(Node* parent, const std::string& value, float x, float top,
             float size, const Color3B& color = kText, const Size& bounds = Size::ZERO) {
    auto item = Label::createWithSystemFont(value, "Microsoft YaHei", size, bounds,
                                            TextHAlignment::LEFT, TextVAlignment::TOP);
    item->setAnchorPoint(Vec2(0, 1));
    item->setPosition(x, top);
    item->setTextColor(Color4B(color));
    parent->addChild(item, 2);
    return item;
}

inline ui::Layout* panel(Node* parent, const Rect& rect, const Color3B& color) {
    auto item = ui::Layout::create();
    item->setContentSize(rect.size);
    item->setPosition(rect.origin);
    item->setBackGroundColorType(ui::Layout::BackGroundColorType::SOLID);
    item->setBackGroundColor(color);
    parent->addChild(item);
    return item;
}

inline void outline(Node* parent, float w, float h, const Color3B& color) {
    auto lines = DrawNode::create();
    lines->drawRect(Vec2(1, 1), Vec2(w - 1, h - 1), Color4F(Color4B(color)));
    parent->addChild(lines, 3);
}

inline void button(Node* parent, const Rect& rect, const std::string& title,
            bool enabled, const std::function<void()>& callback, bool primary = false) {
    const Color3B fill = enabled ? (primary ? kMint : Color3B(221, 232, 207)) : Color3B(233, 231, 217);
    auto item = panel(parent, rect, fill);
    auto caption = label(item, title, 0, rect.size.height - 9, 18,
                         enabled && primary ? kPanel : enabled ? kText : kMuted,
                         Size(rect.size.width, rect.size.height - 9));
    caption->setAlignment(TextHAlignment::CENTER, TextVAlignment::TOP);
    item->setTouchEnabled(enabled);
    item->addClickEventListener([callback](Ref*) { callback(); });
}

inline void portrait(Node* parent, const Vec2& center, const Color3B& color) {
    auto shape = DrawNode::create();
    const Color4F fill{Color4B(color)};
    shape->drawSolidCircle(center + Vec2(0, 26), 23, 0, 36, fill);
    shape->drawTriangle(center + Vec2(0, 8), center + Vec2(-43, -55),
                        center + Vec2(43, -55), fill);
    parent->addChild(shape);
}

// Optional local art: original sprite sheets stay unchanged and are sliced at runtime.
// Missing packs fall back to geometric placeholders so a fresh clone still runs.
inline Sprite* localSprite(Node* parent, const std::string& path, const Rect& frame,
                    const Vec2& position, float scale) {
    if (!FileUtils::getInstance()->isFileExist(path)) return nullptr;
    auto sprite = Sprite::create(path, frame);
    if (!sprite) return nullptr;
    sprite->getTexture()->setAliasTexParameters();
    sprite->setPosition(position);
    sprite->setScale(scale);
    parent->addChild(sprite, 1);
    return sprite;
}

inline void previewActor(Node* parent, const Vec2& center, const std::string& path,
                  float frameWidth, float frameHeight, int count, float scale,
                  bool alive, bool player) {
    const float inset = player ? 16.f : 0.f;
    const Rect first(inset, inset, frameWidth, frameHeight);
    auto sprite = localSprite(parent, path, first, center + Vec2(0, 3), scale);
    if (!sprite) {
        portrait(parent, center, alive ? Color3B(148, 178, 122) : Color3B(180, 182, 167));
        return;
    }
    if (!alive) { sprite->setOpacity(85); return; }
    Vector<SpriteFrame*> frames;
    const float step = player ? 48.f : frameWidth;
    for (int i = 0; i < count; ++i) {
        frames.pushBack(SpriteFrame::create(path, Rect(inset + i * step, inset, frameWidth, frameHeight)));
    }
    sprite->runAction(RepeatForever::create(Animate::create(Animation::createWithSpriteFrames(frames, 0.14f))));
}

inline void playerActor(Node* parent, const Vec2& center, const CharacterId& role, float height, bool alive) {
    if (role != "character_warrior" && role != "character_ranger") {
        previewActor(parent, center, "LocalPreview/sprout/player.png", 16, 16, 4, height / 16, alive, true);
        return;
    }
    const char* path = role == "character_warrior" ? "Characters/warrior.png" : "Characters/ranger.png";
    auto sprite = Sprite::create(path);
    if (!sprite) {
        portrait(parent, center, kMuted);
        return;
    }
    sprite->getTexture()->setAliasTexParameters();
    sprite->setScale(height / sprite->getContentSize().height);
    sprite->setPosition(center);
    parent->addChild(sprite, 1);
    if (alive) {
        auto lift = MoveBy::create(0.72f, Vec2(0, 2));
        sprite->runAction(RepeatForever::create(Sequence::create(lift, lift->reverse(), nullptr)));
    } else {
        sprite->setOpacity(105);
    }
}

inline void gardenBackdrop(Node* parent) {
    const std::string grass = "LocalPreview/sprout/grass.png";
    if (FileUtils::getInstance()->isFileExist(grass)) {
        auto field = ui::Scale9Sprite::create(grass, Rect(0, 0, 48, 48), Rect(16, 16, 16, 16));
        field->getTexture()->setAliasTexParameters();
        field->setContentSize(Size(308, 60));
        field->setScale(4);
        field->setAnchorPoint(Vec2::ZERO);
        field->setPosition(24, 346);
        parent->addChild(field);
    } else {
        panel(parent, Rect(24, 346, 1232, 240), Color3B(205, 221, 172));
    }
    const std::string decor = "LocalPreview/sprout/decorations.png";
    for (float x : {42.0f, 288.0f, 610.0f, 930.0f, 1237.0f}) {
        localSprite(parent, decor, Rect(80, 0, 16, 16), Vec2(x, 352), 2);
    }
    localSprite(parent, decor, Rect(16, 0, 32, 32), Vec2(58, 475), 2);
    localSprite(parent, decor, Rect(48, 0, 32, 32), Vec2(1215, 475), 2);
}

inline void healthBar(Node* parent, float x, float y, float w, int hp, int maxHp) {
    panel(parent, Rect(x, y, w, 8), Color3B(207, 218, 187));
    if (hp > 0 && maxHp > 0) {
        panel(parent, Rect(x, y, w * std::min(1.0f, static_cast<float>(hp) / maxHp), 8), kMint);
    }
}
}  // namespace battleArt
