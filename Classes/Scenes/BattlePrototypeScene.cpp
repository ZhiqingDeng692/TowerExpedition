#include "Scenes/BattlePrototypeScene.h"
#include "Scenes/ModeSelectScene.h"

#include "Adventure/DemoAdventure.h"
#include "Adventure/ChapterAdventure.h"
#include "Content/GameContentProvider.h"
#include "Core/BattleEngine.h"
#include "UI/BattleUI/DemoBattleController.h"
#include "ui/UILayout.h"
#include "ui/UIScale9Sprite.h"

#include <algorithm>
#include <functional>

USING_NS_CC;
using namespace tower::prototype;
using namespace tower::adventure;

namespace {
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

Rect playerBounds() { return Rect(32, 354, 248, 226); }
Rect enemyBounds(std::size_t index) { return Rect(628 + index * 316, 354, 304, 226); }

Label* label(Node* parent, const std::string& value, float x, float top,
             float size, const Color3B& color = kText, const Size& bounds = Size::ZERO) {
    auto item = Label::createWithSystemFont(value, "Microsoft YaHei", size, bounds,
                                            TextHAlignment::LEFT, TextVAlignment::TOP);
    item->setAnchorPoint(Vec2(0, 1));
    item->setPosition(x, top);
    item->setTextColor(Color4B(color));
    parent->addChild(item, 2);
    return item;
}

ui::Layout* panel(Node* parent, const Rect& rect, const Color3B& color) {
    auto item = ui::Layout::create();
    item->setContentSize(rect.size);
    item->setPosition(rect.origin);
    item->setBackGroundColorType(ui::Layout::BackGroundColorType::SOLID);
    item->setBackGroundColor(color);
    parent->addChild(item);
    return item;
}

void outline(Node* parent, float w, float h, const Color3B& color) {
    auto lines = DrawNode::create();
    lines->drawRect(Vec2(1, 1), Vec2(w - 1, h - 1), Color4F(Color4B(color)));
    parent->addChild(lines, 3);
}

void returnToModeMenu() {
    Director::getInstance()->replaceScene(TransitionFade::create(0.2f, ModeSelectScene::createScene()));
}

void button(Node* parent, const Rect& rect, const std::string& title,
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

void portrait(Node* parent, const Vec2& center, const Color3B& color) {
    auto shape = DrawNode::create();
    const Color4F fill{Color4B(color)};
    shape->drawSolidCircle(center + Vec2(0, 26), 23, 0, 36, fill);
    shape->drawTriangle(center + Vec2(0, 8), center + Vec2(-43, -55),
                        center + Vec2(43, -55), fill);
    parent->addChild(shape);
}

// Optional local art: original sprite sheets stay unchanged and are sliced at runtime.
// Missing packs fall back to geometric placeholders so a fresh clone still runs.
Sprite* localSprite(Node* parent, const std::string& path, const Rect& frame,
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

void previewActor(Node* parent, const Vec2& center, const std::string& path,
                  int frameWidth, int frameHeight, int count, float scale,
                  bool alive, bool player) {
    const int inset = player ? 16 : 0;
    const Rect first(inset, inset, frameWidth, frameHeight);
    auto sprite = localSprite(parent, path, first, center + Vec2(0, 3), scale);
    if (!sprite) {
        portrait(parent, center, alive ? Color3B(148, 178, 122) : Color3B(180, 182, 167));
        return;
    }
    if (!alive) { sprite->setOpacity(85); return; }
    Vector<SpriteFrame*> frames;
    const int step = player ? 48 : frameWidth;
    for (int i = 0; i < count; ++i) {
        frames.pushBack(SpriteFrame::create(path, Rect(inset + i * step, inset, frameWidth, frameHeight)));
    }
    sprite->runAction(RepeatForever::create(Animate::create(Animation::createWithSpriteFrames(frames, 0.14f))));
}

void playerActor(Node* parent, const Vec2& center, const CharacterId& role, float height, bool alive) {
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

void gardenBackdrop(Node* parent) {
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

void healthBar(Node* parent, float x, float y, float w, int hp, int maxHp) {
    panel(parent, Rect(x, y, w, 8), Color3B(207, 218, 187));
    if (hp > 0 && maxHp > 0) {
        panel(parent, Rect(x, y, w * std::min(1.0f, static_cast<float>(hp) / maxHp), 8), kMint);
    }
}
}  // namespace

bool BattlePrototypeScene::init() {
    if (!Scene::init()) return false;
    content_ = std::make_shared<GameContentProvider>();
    canvas_ = Node::create();
    canvas_->setContentSize(Size(kWidth, kHeight));
    addChild(canvas_);
    message_ = u8"选择花间小径或蘑菇树林，开始这次冒险。";

    auto keys = EventListenerKeyboard::create();
    keys->onKeyReleased = [this](EventKeyboard::KeyCode key, Event*) {
        if (key == EventKeyboard::KeyCode::KEY_ESCAPE) cancelSelection();
        if (key == EventKeyboard::KeyCode::KEY_LEFT_ARROW) changePage(-1);
        if (key == EventKeyboard::KeyCode::KEY_RIGHT_ARROW) changePage(1);
    };
    _eventDispatcher->addEventListenerWithSceneGraphPriority(keys, this);
    auto mouse = EventListenerMouse::create();
    mouse->onMouseUp = [this](EventMouse* event) {
        if (event->getMouseButton() == EventMouse::MouseButton::BUTTON_RIGHT) cancelSelection();
    };
    _eventDispatcher->addEventListenerWithSceneGraphPriority(mouse, this);
    render();
    scheduleUpdate();
    return true;
}

void BattlePrototypeScene::onExit() {
    unschedule("prototype-submit");
    clearDrag();
    Scene::onExit();
}

void BattlePrototypeScene::layoutCanvas() {
    auto director = Director::getInstance();
    const Size visible = director->getVisibleSize();
    const float scale = std::min(visible.width / kWidth, visible.height / kHeight);
    canvas_->setScale(scale);
    canvas_->setPosition(director->getVisibleOrigin() +
        Vec2((visible.width - kWidth * scale) / 2, (visible.height - kHeight * scale) / 2));
}

void BattlePrototypeScene::update(float) { layoutCanvas(); }

const CardViewData* BattlePrototypeScene::selectedCard() const {
    if (!inBattle()) return nullptr;
    for (const auto& card : session_->state().hand) {
        if (card.instanceId == selectedId_) return &card;
    }
    return nullptr;
}

void BattlePrototypeScene::render() {
    clearDrag();
    canvas_->removeAllChildren();
    feedbackLabel_ = nullptr;
    if (!run_) {
        panel(canvas_, Rect(0, 0, kWidth, kHeight), kBackground);
        gardenBackdrop(canvas_);
        label(canvas_, u8"山道要塞 · 选择角色", 165, 665, 36);
        float x = 165;
        for (const CharacterId id : {"character_warrior", "character_ranger"}) {
            const auto* role = content_->findCharacter(id);
            const bool warrior = id == "character_warrior";
            const Color3B accent = warrior ? Color3B(145, 73, 51) : kMint;
            auto card = panel(canvas_, Rect(x, 258, 458, 305), kPanel);
            outline(card, 458, 305, accent);
            panel(card, Rect(2, 2, 178, 301), warrior ? Color3B(248, 229, 203) : Color3B(224, 237, 214));
            playerActor(card, Vec2(91, 155), id, 155, true);
            label(card, role->getName(), 202, 267, 32, accent);
            label(card, u8"生命 " + std::to_string(role->getMaxHp()) + u8"   能量 " +
                std::to_string(role->getMaxEnergy()), 203, 212, 18);
            label(card, warrior ? u8"举盾挡下攻击，\n再用盾击还手。" : u8"用毒箭叠加中毒，\n靠抽牌寻找下一击。", 203, 160, 18, kMuted);
            button(card, Rect(202, 30, 226, 46), u8"选择" + role->getName(), true,
                [this, id]() { startChapter(id); }, true);
            x += 492;
        }
        button(canvas_, Rect(490, 165, 300, 52), u8"练习冒险（演示卡组）", true, [this]() {
            chapter_ = false;
            content_ = createDemoContentProvider();
            run_ = createDemoAdventureRun();
            message_ = u8"请选择一条练习路线。";
            render();
        });
        button(canvas_, Rect(490, 96, 300, 48), u8"返回模式选择", true, returnToModeMenu);
        layoutCanvas();
        return;
    }
    if (!inBattle()) {
        renderAdventure();
        layoutCanvas();
        return;
    }
    const auto& state = session_->state();
    const bool canAct = !waiting_ && !state.finished && state.localTurn;
    if (!selectedCard()) selectedId_ = 0;
    const CardViewData* selected = selectedCard();
    const int pageCount = std::max(1, (static_cast<int>(state.hand.size()) + kPageSize - 1) / kPageSize);
    page_ = std::max(0, std::min(page_, pageCount - 1));

    panel(canvas_, Rect(0, 0, kWidth, kHeight), kBackground);
    gardenBackdrop(canvas_);
    label(canvas_, chapter_ ? u8"尖塔远征  /  山道要塞" : u8"尖塔远征  /  春日花园", 32, 692, 28);
    label(canvas_, chapter_ ? content_->findCharacter(run_->players().front().getCharacterId())->getName() : u8"小猫旅人的花园漫步", 32, 650, 16, kMuted);
    button(canvas_, Rect(1112, 652, 136, 40), u8"重新冒险", true, [this]() { resetDemo(); });
    label(canvas_, run_->currentNode()->title + u8"     回合 " + std::to_string(state.turn) +
        (state.finished ? u8"  /  已结束" : waiting_ ? u8"  /  等待反馈…" : state.localTurn ? u8"  /  你的回合" : u8"  /  等待行动者"),
        32, 611, 20, kMint);
    label(canvas_, u8"遗物：" + state.relicNames, 820, 611, 17, kMuted);

    auto player = panel(canvas_, playerBounds(), kPanel);
    player->setBackGroundColorOpacity(180);
    if (canAct && selected && selected->target == TargetType::Player) outline(player, 248, 226, kMint);
    label(player, state.playerName + u8"  /  本地玩家", 18, 210, 20);
    playerActor(player, Vec2(124, 126), run_->players().front().getCharacterId(), 98, state.hp > 0);
    healthBar(player, 18, 55, 212, state.hp, state.maxHp);
    label(player, u8"生命 " + std::to_string(state.hp) + " / " + std::to_string(state.maxHp), 18, 47, 18);
    label(player, u8"护盾 " + std::to_string(state.shield) + u8"   中毒 " + std::to_string(state.poison), 18, 23, 16, kMuted);

    auto log = panel(canvas_, Rect(300, 354, 304, 226), kPanel);
    label(log, u8"操作日志", 18, 210, 20);
    float logTop = 174;
    for (const auto& item : state.log) {
        label(log, item, 18, logTop, 16, kMuted, Size(268, 38));
        logTop -= 39;
    }

    for (std::size_t i = 0; i < state.enemies.size(); ++i) {
        const auto& enemy = state.enemies[i];
        const bool targetable = canAct && selected && selected->target == TargetType::Enemy && enemy.hp > 0;
        auto item = panel(canvas_, enemyBounds(i), kPanel);
        item->setBackGroundColorOpacity(180);
        if (targetable) outline(item, 304, 226, kMint);
        label(item, enemy.hp > 0 ? u8"意图：" + enemy.intent : u8"已击败", 16, 210, 18,
              enemy.hp > 0 ? kAmber : kMuted);
        const bool slime = enemy.typeId == "slime" || enemy.typeId == "enemy_bandit";
        previewActor(item, Vec2(152, 126), slime ? "LocalPreview/pocket-witch/slime-pink.png" :
            "LocalPreview/pocket-witch/mushroom-red.png", slime ? 12 : 18, slime ? 14 : 21,
            slime ? 16 : 11, slime ? 7 : 5, enemy.hp > 0, false);
        label(item, enemy.name, 16, 92, 19);
        healthBar(item, 16, 55, 272, enemy.hp, enemy.maxHp);
        label(item, u8"生命 " + std::to_string(enemy.hp) + " / " + std::to_string(enemy.maxHp), 16, 47, 18);
        label(item, u8"护盾 " + std::to_string(enemy.shield) + u8"   中毒 " + std::to_string(enemy.poison),
              16, 23, 16, kMuted);
        item->setTouchEnabled(canAct);
        const EnemyId targetId = enemy.id;
        item->addClickEventListener([this, targetId](Ref*) { selectEnemy(targetId); });
    }

    panel(canvas_, Rect(32, 298, 1216, 42), error_ ? Color3B(248, 227, 218) : Color3B(229, 237, 211));
    feedbackLabel_ = label(canvas_, message_, 46, 331, 18, error_ ? kRed : kMint, Size(1188, 32));
    if (selected) {
        label(canvas_, selected->name + u8"  ·  费用 " + std::to_string(selected->cost) + u8"  |  " + selected->description,
              220, 281, 17, kText, Size(1028, 57));
    } else {
        label(canvas_, u8"拖动攻击牌到敌人，防御牌到自己；点击手牌可查看完整说明。", 220, 272, 18, kMuted);
    }

    label(canvas_, u8"能量", 36, 220, 18, kMuted);
    label(canvas_, std::to_string(state.energy) + " / " + std::to_string(state.maxEnergy), 36, 187, 36, kMint);
    label(canvas_, u8"抽牌堆  " + std::to_string(state.drawCount), 36, 123, 18);
    label(canvas_, u8"弃牌堆  " + std::to_string(state.discardCount), 36, 91, 18);
    label(canvas_, u8"手牌  " + std::to_string(state.hand.size()), 36, 59, 18);

    const int begin = page_ * kPageSize;
    const int end = std::min(begin + kPageSize, static_cast<int>(state.hand.size()));
    for (int index = begin; index < end; ++index) {
        const auto& card = state.hand[index];
        const bool chosen = card.instanceId == selectedId_;
        auto item = panel(canvas_, Rect(220 + (index - begin) * 166, chosen ? 62 : 48, 154, 172),
                          chosen ? Color3B(228, 240, 210) : kPanel);
        outline(item, 154, 172, chosen ? kMint : Color3B(207, 218, 187));
        panel(item, Rect(2, 132, 150, 38), card.target == TargetType::Enemy ?
              Color3B(245, 222, 204) : Color3B(220, 234, 205));
        if (chosen) outline(item, 154, 172, kMint);
        label(item, std::to_string(card.cost) + u8" 费" + (card.cost > state.energy ? u8" · 不足" : ""),
              12, 158, 17, card.cost > state.energy ? kRed : kMint);
        label(item, card.name, 12, 117, 22, kText, Size(130, 36));
        label(item, card.shortEffect, 12, 74, 17, kText, Size(130, 38));
        label(item, card.target == TargetType::Player ? u8"目标：自己" :
              card.target == TargetType::None ? u8"无需选人" : u8"目标：单个敌人", 12, 34, 15, kMuted);
        const CardInstanceId id = card.instanceId;
        // A raw touch listener keeps receiving moves/releases outside the card.
        // Widget click callbacks alone treat an outside release as cancellation.
        auto touches = EventListenerTouchOneByOne::create();
        touches->setSwallowTouches(true);
        touches->onTouchBegan = [this, item, id](Touch* touch, Event*) {
            const Vec2 point = item->convertToNodeSpace(touch->getLocation());
            if (!Rect(Vec2::ZERO, item->getContentSize()).containsPoint(point)) return false;
            return beginCardPress(id, item, touch->getLocation());
        };
        touches->onTouchMoved = [this](Touch* touch, Event*) { moveCardPress(touch->getLocation()); };
        touches->onTouchEnded = [this](Touch* touch, Event*) { endCardPress(touch->getLocation()); };
        touches->onTouchCancelled = [this](Touch*, Event*) {
            clearDrag();
            cancelSelection();
        };
        _eventDispatcher->addEventListenerWithSceneGraphPriority(touches, item);
    }
    const bool confirm = canAct && selected && selected->available &&
        (selected->target == TargetType::Player || selected->target == TargetType::None);
    button(canvas_, Rect(1080, 187, 168, 44), u8"确认出牌", confirm, [this]() {
        BattleAction action;
        action.cardInstanceId = selectedId_;
        action.target = TargetRef(selectedCard()->target, selectedCard()->target == TargetType::None ? "" : session_->state().localPlayerId);
        submit(action);
    }, true);
    button(canvas_, Rect(1080, 128, 168, 44), u8"结束回合", canAct, [this]() {
        BattleAction action;
        action.type = ActionType::EndTurn;
        submit(action);
    });
    button(canvas_, Rect(1080, 64, 78, 40), u8"上一页", !waiting_ && page_ > 0, [this]() { changePage(-1); });
    button(canvas_, Rect(1170, 64, 78, 40), u8"下一页", !waiting_ && page_ + 1 < pageCount, [this]() { changePage(1); });
    label(canvas_, u8"手牌第 " + std::to_string(page_ + 1) + " / " + std::to_string(pageCount) + u8" 页", 1080, 50, 16, kMuted);
    label(canvas_, u8"拖到目标松开出牌 · 右键 / Esc 取消 · ← → 翻页", 32, 23, 15, kMuted);
    label(canvas_, "Art: Cup Nooble / Faultbox", 1005, 23, 13, kMuted);
    layoutCanvas();
}

bool BattlePrototypeScene::inBattle() const {
    return session_ && run_ && run_->phase() == RunPhase::Battle;
}

void BattlePrototypeScene::renderAdventure() {
    if (chapter_ && run_->phase() == RunPhase::Map) { renderChapterMap(); return; }
    if (run_->phase() == RunPhase::Campfire) { renderCampfire(false); return; }
    panel(canvas_, Rect(0, 0, kWidth, kHeight), kBackground);
    label(canvas_, chapter_ ? u8"尖塔远征  /  山道要塞" : u8"尖塔远征  /  春日花园", 32, 692, 28);
    label(canvas_, chapter_ ? content_->findCharacter(run_->players().front().getCharacterId())->getName() : u8"小猫旅人的花园漫步", 32, 650, 16, kMuted);
    button(canvas_, Rect(1112, 652, 136, 40), u8"重新冒险", true, [this]() { resetDemo(); });
    const auto& player = run_->players().front();
    auto summary = panel(canvas_, Rect(32, 558, 1216, 62), Color3B(229, 237, 211));
    label(summary, u8"生命 " + std::to_string(player.getHp()) + " / " + std::to_string(player.getMaxHp()) +
        u8"      卡组 " + std::to_string(player.getDeck().size()) + u8" 张      已完成 " +
        std::to_string(run_->completedCount()) + (chapter_ ? u8" / 7 处    金币 " + std::to_string(run_->coins()) : u8" / 3 处"), 20, 42, 20, kMint);
    std::string relics;
    for (const auto& id : player.getRelics()) {
        const auto* definition = content_->findRelic(id);
        if (!relics.empty()) relics += " / ";
        relics += definition ? definition->getName() : id;
    }
    label(summary, u8"遗物：" + relics, 720, 40, 18, kMuted);
    if (run_->phase() == RunPhase::Map) renderMap();
    else if (run_->phase() == RunPhase::Reward) renderRewards();
    else renderResult();
    label(canvas_, message_, 40, 75, 18, error_ ? kRed : kMint, Size(1190, 52));
    label(canvas_, chapter_ ? u8"营火可休息、强化或移除一张牌。" : u8"练习冒险 · 演示卡组", 32, 23, 15, kMuted);
    label(canvas_, "Art: Cup Nooble / Faultbox", 1005, 23, 13, kMuted);
}

void BattlePrototypeScene::startChapter(const CharacterId& character) {
    chapter_ = true;
    run_ = createChapterRun(character, content_);
    message_ = u8"选择一条山道前往要塞。";
    render();
}

namespace {
Vec2 mapPoint(const MapNode& node) {
    return Vec2(432 + 167 * node.lane, 104 + 82 * (node.floor - 1));
}

void drawMapMark(DrawNode* ink, Vec2 p, NodeKind kind, bool boss, Color4F c) {
    auto stroke = [&](int x, int y, int xx, int yy) {
        ink->drawSegment(p + Vec2(x,y), p + Vec2(xx,yy), 1.8f, c);
    };
    if (boss) {
        for (int x : {-12, 0, 12}) ink->drawSolidCircle(p + Vec2(x,6), 2, 0, 10, c);
        stroke(-12,5,-9,-6); stroke(-9,-6,9,-6); stroke(9,-6,12,5);
        stroke(-12,5,-5,0); stroke(-5,0,0,7); stroke(0,7,5,0); stroke(5,0,12,5);
    } else if (kind == NodeKind::Campfire) {
        ink->drawTriangle(p+Vec2(-8,-4), p+Vec2(1,12), p+Vec2(8,-4), c);
        stroke(-9,-8,9,-5); stroke(-9,-5,9,-8);
    } else if (kind == NodeKind::Shop) {
        stroke(-10,2,10,2); stroke(-10,2,-6,8); stroke(-6,8,7,8); stroke(7,8,10,2);
        stroke(-7,1,-7,-8); stroke(7,1,7,-8); stroke(-7,-8,7,-8);
    } else {
        stroke(-8,-8,8,8); stroke(-8,8,8,-8); stroke(-9,-3,-3,-9); stroke(3,-9,9,-3);
    }
}
}

void BattlePrototypeScene::renderChapterMap() {
    panel(canvas_, Rect(0,0,kWidth,kHeight), Color3B(36,58,49));
    auto side = panel(canvas_, Rect(24,24,289,672), Color3B(248,241,217));
    label(side, u8"山道要塞", 24, 637, 32);
    const auto& player = run_->players().front();
    label(side, content_->findCharacter(player.getCharacterId())->getName(), 26, 578, 24, kMint);
    label(side, u8"生命 " + std::to_string(player.getHp()) + " / " + std::to_string(player.getMaxHp()) +
        u8"    金币 " + std::to_string(run_->coins()), 26, 531, 18);
    label(side, u8"已走过 " + std::to_string(run_->completedCount()) + u8" / 7 层", 26, 490, 18);
    label(side, u8"从山脚向上行进。\n沿虚线选择金圈地点。", 26, 426, 18);
    label(side, u8"营火 · 休息、强化或删牌\n商店 · 购买职业牌", 26, 317, 17, kMuted);
    label(side, message_, 26, 195, 16, kMint, Size(235,104));
    button(side, Rect(24,26,241,44), u8"重新冒险", true, [this](){ resetDemo(); });
    const auto& nodes = run_->nodes();
    auto ink = DrawNode::create(); canvas_->addChild(ink);
    for (const auto& node : nodes) {
        for (const auto& id : node.next) {
            const auto next = std::find_if(nodes.begin(),nodes.end(),[&](const MapNode& n){return n.id==id;});
            const Vec2 a = mapPoint(node), b = mapPoint(*next), delta = b-a;
            const bool active = node.status == NodeStatus::Completed &&
                (next->status == NodeStatus::Completed || next->status == NodeStatus::Available);
            const Color4F color = active ? Color4F(1,.77f,.4f,1) : Color4F(.50f,.58f,.45f,1);
            const float length = delta.length();
            for (float d=0; d<length; d+=12) {
                ink->drawSegment(a+delta*(d/length), a+delta*(std::min(d+6,length)/length), 1, color);
            }
        }
    }
    for (const auto& node : nodes) {
        const Vec2 p = mapPoint(node);
        const bool available = node.status == NodeStatus::Available;
        const bool done = node.status == NodeStatus::Completed;
        const Color4F ring = available ? Color4F(1,.78f,.39f,1) :
            done ? Color4F(.62f,.88f,.66f,1) : Color4F(.38f,.49f,.39f,1);
        ink->drawSolidCircle(p, node.finalEncounter ? 26 : 22, 0, 40, ring);
        ink->drawSolidCircle(p, node.finalEncounter ? 23 : 19, 0, 40, Color4F(.16f,.23f,.19f,1));
        drawMapMark(ink,p,node.kind,node.finalEncounter,ring);
        auto name = label(canvas_,node.title,p.x-73,p.y-23,15,
            available ? Color3B(255,222,154) : Color3B(201,216,194),Size(146,24));
        name->setAlignment(TextHAlignment::CENTER,TextVAlignment::TOP);
        if (available) {
            auto hit = ui::Layout::create(); hit->setContentSize(Size(124,68));
            hit->setPosition(p-Vec2(62,41)); canvas_->addChild(hit,4); hit->setTouchEnabled(true);
            const auto id=node.id;
            hit->addClickEventListener([this,id](Ref*){ enterNode(id); });
        }
    }
}

void BattlePrototypeScene::settleCamp(CampAction action, const CardId& card) {
    auto result = run_->useCampfire(action, card);
    message_ = result.message;
    error_ = !result.accepted;
    render();
}

void BattlePrototypeScene::renderCampfire(bool removing) {
    canvas_->removeAllChildren();
    panel(canvas_, Rect(0,0,kWidth,kHeight), Color3B(38,58,48));
    auto sheet = panel(canvas_, Rect(265,95,750,532), kPanel);
    auto flame = DrawNode::create(); sheet->addChild(flame);
    drawMapMark(flame,Vec2(375,475),NodeKind::Campfire,false,Color4F(.84f,.46f,.16f,1));
    auto title = label(sheet, removing ? u8"选择移除的牌" : u8"林间营火", 0,445,32,kText,Size(750,55));
    title->setAlignment(TextHAlignment::CENTER,TextVAlignment::TOP);
    const auto& player=run_->players().front();
    const auto& deck=player.getDeck();
    if (removing) {
        std::vector<CardId> shown;
        for (const auto& id : deck) {
            if (std::find(shown.begin(),shown.end(),id)!=shown.end()) continue;
            const int i=static_cast<int>(shown.size()); shown.push_back(id);
            button(sheet,Rect(55+(i%3)*218,315-(i/3)*63,204,49),
                content_->findCard(id)->getName()+u8" ×"+std::to_string(std::count(deck.begin(),deck.end(),id)),
                true,[this,id](){settleCamp(CampAction::Remove,id);});
        }
        button(sheet,Rect(216,39,318,46),u8"返回营火",true,[this](){renderCampfire(false);});
        return;
    }
    int heal=std::min(player.getMaxHp()-player.getHp(),player.getMaxHp()*run_->currentNode()->supplyPercent/100);
    label(sheet,u8"每次停留可进行一项整备",255,382,20,kMuted);
    button(sheet,Rect(145,278,460,54),u8"休息 · 恢复 "+std::to_string(heal)+u8" 点生命",heal>0,[this](){settleCamp(CampAction::Rest);});
    button(sheet,Rect(145,209,460,54),u8"强化 · 打击 → "+content_->findCard(run_->currentNode()->forgedCard)->getName(),
        std::find(deck.begin(),deck.end(),"card_strike")!=deck.end(),[this](){settleCamp(CampAction::Upgrade);});
    button(sheet,Rect(145,140,460,54),u8"移除一张牌",deck.size()>1,[this](){renderCampfire(true);});
    button(sheet,Rect(216,39,318,46),u8"直接离开",true,[this](){settleCamp(CampAction::Leave);});
}

void BattlePrototypeScene::renderMap() {
    label(canvas_, u8"选择下一处地点", 40, 534, 24);
    label(canvas_, u8"两条起始路线任选其一；完成奖励后，解锁后续地点。", 40, 497, 17, kMuted);
    const std::vector<Rect> bounds = {Rect(230, 345, 260, 110), Rect(230, 195, 260, 110),
                           Rect(605, 270, 260, 110), Rect(980, 270, 260, 110)};
    const auto& nodes = run_->nodes();
    auto lines = DrawNode::create();
    canvas_->addChild(lines);
    for (std::size_t i = 0; i < nodes.size(); ++i) {
        for (const auto& id : nodes[i].next) {
            for (std::size_t j = 0; j < nodes.size(); ++j) {
                if (nodes[j].id != id) continue;
                lines->drawSegment(Vec2(bounds[i].getMaxX(), bounds[i].getMidY()),
                    Vec2(bounds[j].getMinX(), bounds[j].getMidY()), 2,
                    Color4F(Color4B(nodes[i].status == NodeStatus::Completed ? kMint : Color3B(205, 214, 192))));
            }
        }
    }
    const float startX = chapter_ ? 64 : 105;
    for (int i = 0; i < 2; ++i) {
        lines->drawSegment(Vec2(startX + 24, 330), Vec2(bounds[i].getMinX(), bounds[i].getMidY()),
            2, Color4F(Color4B(kMuted)));
    }
    playerActor(canvas_, Vec2(startX, 330), run_->players().front().getCharacterId(), 83, true);
    label(canvas_, u8"出发", startX - 22, 255, 19);
    for (std::size_t i = 0; i < nodes.size(); ++i) {
        const auto& node = nodes[i];
        const bool available = node.status == NodeStatus::Available;
        auto item = panel(canvas_, bounds[i], available ? Color3B(221, 232, 207) : kPanel);
        outline(item, bounds[i].size.width, bounds[i].size.height, available || node.status == NodeStatus::Completed ? kMint : Color3B(207, 218, 187));
        label(item, node.title, 18, 92, 23, node.status == NodeStatus::Skipped ? kMuted : kText);
        const std::string status = available ? u8"可进入 · 点击开始" : node.status == NodeStatus::Completed ?
            u8"已完成" : node.status == NodeStatus::Skipped ? u8"本次未选择" : u8"尚未解锁";
        label(item, status, 18, 53, 18, available ? kMint : kMuted);
        std::string detail = node.finalEncounter ? u8"首领战" : u8"普通战斗 · 战后选牌";
        if (node.kind == NodeKind::Shop) detail = u8"职业牌 · 10 金币";
        label(item, detail, 12, 26, 15, kMuted);
        item->setTouchEnabled(available);
        const auto id = node.id;
        item->addClickEventListener([this, id](Ref*) { enterNode(id); });
    }
    std::string deck;
    for (const auto& id : run_->players().front().getDeck()) {
        const auto* card = content_->findCard(id);
        if (!deck.empty()) deck += u8" · ";
        deck += card ? card->getName() : id;
    }
    label(canvas_, u8"当前卡组：" + deck, 40, 155, 17, kMuted, Size(1190, 64));
}

void BattlePrototypeScene::renderRewards() {
    const bool shop = run_->currentNode()->kind == NodeKind::Shop;
    label(canvas_, shop ? u8"花径商店" : u8"战斗胜利  /  选择一张新卡牌", 40, 534, 26, kMint);
    label(canvas_, shop ? u8"可购买一张职业牌，购买后继续上路。" : u8"选择后立即加入当前卡组，下一场可以使用。", 40, 493, 17, kMuted);
    const auto offerId = run_->reward().id;
    const auto& cards = run_->reward().cards;
    for (std::size_t i = 0; i < cards.size(); ++i) {
        const auto* card = content_->findCard(cards[i]);
        if (!card) continue;
        auto item = panel(canvas_, Rect(64 + static_cast<float>(i) * 402, 204, 348, 250), kPanel);
        outline(item, 348, 250, Color3B(190, 207, 174));
        label(item, std::to_string(card->getCost()) + u8" 费", 24, 228, 20, kMint);
        label(item, card->getName(), 24, 187, 30);
        std::string description;
        for (const auto& effect : card->getEffects()) {
            if (!description.empty()) description += u8"；";
            const auto type = effect.getType();
            description += type == EffectType::Damage ? u8"造成伤害 " :
                type == EffectType::GainShield ? u8"获得护盾 " :
                type == EffectType::ApplyPoison ? u8"施加中毒 " :
                type == EffectType::DrawCards ? u8"抽牌 " : u8"效果数值 ";
            description += std::to_string(effect.getValue());
        }
        label(item, description, 24, 134, 20, kMuted, Size(300, 58));
        const auto cardId = cards[i];
        button(item, Rect(24, 24, 300, 44), shop ? u8"购买 · 10 金币" : u8"选择并加入卡组", !shop || run_->coins() >= RunState::shopPrice(),
            [this, offerId, cardId]() { chooseReward(offerId, cardId); }, true);
    }
    button(canvas_, Rect(520, 117, 240, 48), shop ? u8"离开商店" : u8"跳过这次奖励", true,
        [this, offerId]() { skipReward(offerId); });
}

void BattlePrototypeScene::renderResult() {
    const bool won = run_->phase() == RunPhase::Victory;
    auto result = panel(canvas_, Rect(220, 180, 840, 330), kPanel);
    playerActor(result, Vec2(420, 204), run_->players().front().getCharacterId(), 104, won);
    label(result, won ? u8"冒险完成！" : u8"这次冒险结束了", 220, 310, 32, won ? kMint : kRed);
    label(result, won ? u8"你已走完本章路线。" : u8"休息一下，再选一条路线重新出发吧。",
        160, 128, 22, kMuted);
    button(result, Rect(125, 38, 244, 50), u8"返回模式选择", true, returnToModeMenu);
    button(result, Rect(395, 38, 320, 50), u8"重新开始一次冒险", true, [this]() { resetDemo(); }, true);
}

void BattlePrototypeScene::enterNode(const std::string& nodeId) {
    if (run_->phase() != RunPhase::Map) return;
    const auto& nodes = run_->nodes();
    const auto node = std::find_if(nodes.begin(), nodes.end(), [&nodeId](const MapNode& value) {
        return value.id == nodeId && value.status == NodeStatus::Available;
    });
    if (node == nodes.end()) return;
    if (node->kind != NodeKind::Battle) {
        const auto result = run_->enterNode(nodeId);
        error_ = !result.accepted;
        message_ = result.message;
        render();
        return;
    }
    // Initialize successfully before committing the route selection.
    std::unique_ptr<IBattleController> controller;
    if (chapter_) controller.reset(new BattleEngine(*content_));
    else controller.reset(new DemoBattleController(content_));
    auto candidate = std::unique_ptr<IBattlePresentationSession>(new BattlePresentationSession(
        std::move(controller), content_, node->battle, run_->players(), run_->players().front().getPlayerId()));
    if (candidate->snapshot().getPhase() == BattlePhase::NotStarted) {
        error_ = true;
        message_ = u8"战斗初始化失败，请检查演示内容。";
        render();
        return;
    }
    const auto entered = run_->enterNode(nodeId);
    if (!entered.accepted) return;
    session_ = std::move(candidate);
    selectedId_ = page_ = 0;
    waiting_ = error_ = false;
    message_ = entered.message + u8"拖动攻击牌到敌人，防御牌到自己。";
    if (chapter_ && session_->state().hand.empty()) {
        message_ = u8"战斗引擎返回了空的开局手牌。可重新冒险并选择练习卡组。";
    }
    render();
}

void BattlePrototypeScene::chooseReward(const std::string& offerId, const CardId& cardId) {
    const auto result = run_->chooseReward(offerId, cardId);
    message_ = result.message;
    error_ = !result.accepted;
    render();
}

void BattlePrototypeScene::skipReward(const std::string& offerId) {
    const auto result = run_->skipReward(offerId);
    message_ = result.message;
    error_ = !result.accepted;
    render();
}

void BattlePrototypeScene::selectCard(CardInstanceId instanceId) {
    if (!inBattle() || waiting_ || session_->state().finished || !session_->state().localTurn) return;
    if (selectedId_ == instanceId) { cancelSelection(); return; }
    selectedId_ = instanceId;
    const auto* card = selectedCard();
    if (!card) { selectedId_ = 0; return; }
    if (!card->available) {
        error_ = true;
        message_ = u8"缺少卡牌定义，暂不可使用。";
        render();
        return;
    }
    error_ = card->cost > session_->state().energy;
    message_ = error_ ? u8"这张牌能量不足，提交时将被拒绝；当前没有消耗任何资源。" :
        card->target == TargetType::Enemy ? u8"点击或拖到青色边框的敌人；右键或 Esc 取消。" : u8"拖到自己身上，或点击右侧确认出牌。";
    render();
}

bool BattlePrototypeScene::beginCardPress(CardInstanceId instanceId, Node* source, const Vec2& world) {
    if (!inBattle() || waiting_ || session_->state().finished || !session_->state().localTurn || pressedId_ != 0) return false;
    pressedId_ = instanceId;
    pressStart_ = world;
    dragSource_ = source;
    returnPosition_ = source->getPosition() + Vec2(77, 86);
    return true;
}

TargetRef BattlePrototypeScene::dropTargetAt(const Vec2& position) const {
    const auto* card = selectedCard();
    if (!card || !card->available) return TargetRef();
    const auto& state = session_->state();
    if (card->target != TargetType::Enemy) {
        return playerBounds().containsPoint(position) ? TargetRef(TargetType::Player, state.localPlayerId) : TargetRef();
    }
    for (std::size_t i = 0; i < state.enemies.size(); ++i) {
        if (state.enemies[i].hp > 0 && enemyBounds(i).containsPoint(position)) return TargetRef(TargetType::Enemy, state.enemies[i].id);
    }
    return TargetRef();
}

void BattlePrototypeScene::moveCardPress(const Vec2& world) {
    if (!pressedId_ || waiting_) return;
    const Vec2 position = canvas_->convertToNodeSpace(world);
    if (!dragging_) {
        // Measure in the stable design canvas, including under window scaling.
        const Vec2 start = canvas_->convertToNodeSpace(pressStart_);
        if (position.distance(start) < 12.0f) return;
        selectedId_ = pressedId_;
        const auto* card = selectedCard();
        if (!card) { clearDrag(); return; }
        dragging_ = true;
        dragSource_->setCascadeOpacityEnabled(true);
        dragSource_->setOpacity(70);
        auto ghost = panel(canvas_, Rect(0, 0, 154, 172), Color3B(228, 240, 210));
        ghost->setAnchorPoint(Vec2(0.5f, 0.5f));
        ghost->setLocalZOrder(20);
        outline(ghost, 154, 172, kMint);
        label(ghost, std::to_string(card->cost) + u8" 费", 12, 158, 18, kMint);
        label(ghost, card->name, 12, 117, 22, kText, Size(130, 36));
        label(ghost, card->target == TargetType::Enemy ? u8"拖向敌人" : u8"拖向自己", 12, 67, 20);
        label(ghost, u8"松开出牌", 12, 32, 17, kMuted);
        dragGhost_ = ghost;
        dragHints_ = DrawNode::create();
        canvas_->addChild(dragHints_, 15);
    }
    dragGhost_->setPosition(Vec2(std::max(80.0f, std::min(position.x - 90, 1200.0f)),
                                 std::max(90.0f, std::min(position.y, 620.0f))));
    const auto* card = selectedCard();
    const TargetRef target = dropTargetAt(position);
    const bool enoughEnergy = card && card->available && card->cost <= session_->state().energy;
    const bool valid = target.hasTarget() && enoughEnergy;
    dragHints_->clear();
    const Color4F targetColor{Color4B(valid ? kMint : kAmber)};
    if (card && card->target != TargetType::Enemy) {
        const Rect rect = playerBounds();
        dragHints_->drawRect(rect.origin, rect.origin + Vec2(rect.size), targetColor);
    } else {
        for (std::size_t i = 0; i < session_->state().enemies.size(); ++i) {
            if (session_->state().enemies[i].hp <= 0) continue;
            const Rect rect = enemyBounds(i);
            dragHints_->drawRect(rect.origin, rect.origin + Vec2(rect.size),
                Color4F(Color4B(session_->state().enemies[i].id == target.getId() ? kMint : kAmber)));
        }
    }
    dragHints_->drawSegment(returnPosition_, position, 1.5f, Color4F(Color4B(valid ? kMint : kMuted)));
    dragHints_->drawCircle(position, 10, 0, 24, false, Color4F(Color4B(valid ? kMint : kRed)));
    feedbackLabel_->setString(!enoughEnergy ? u8"能量不足，松开后卡牌将返回手牌。" :
        valid ? u8"目标有效：松开鼠标出牌；右键或 Esc 取消。" : u8"请拖到正确目标；在空白或错误目标上松开会回手。");
    feedbackLabel_->setTextColor(Color4B(valid ? kMint : kAmber));
}

void BattlePrototypeScene::endCardPress(const Vec2& world) {
    if (!pressedId_) return;
    if (!dragging_) {
        const CardInstanceId id = pressedId_;
        const Vec2 point = dragSource_->convertToNodeSpace(world);
        const bool inside = Rect(Vec2::ZERO, dragSource_->getContentSize()).containsPoint(point);
        clearDrag();
        if (inside) selectCard(id);
        return;
    }
    const TargetRef target = dropTargetAt(canvas_->convertToNodeSpace(world));
    const auto* card = selectedCard();
    if (!target.hasTarget() || !card || card->cost > session_->state().energy) {
        returnDraggedCard(card && card->cost > session_->state().energy ?
            u8"能量不足，卡牌已回手，没有消耗资源。" : u8"目标无效，卡牌已回手，没有消耗资源。");
        return;
    }
    BattleAction action;
    action.cardInstanceId = pressedId_;
    action.target = card->target == TargetType::None ? TargetRef() : target;
    clearDrag();
    submit(action);
}

void BattlePrototypeScene::clearDrag() {
    if (dragSource_) dragSource_->setOpacity(255);
    if (dragGhost_) dragGhost_->removeFromParent();
    if (dragHints_) dragHints_->removeFromParent();
    dragSource_ = dragGhost_ = nullptr;
    dragHints_ = nullptr;
    pressedId_ = 0;
    dragging_ = false;
}

void BattlePrototypeScene::returnDraggedCard(const std::string& reason) {
    auto ghost = dragGhost_;
    dragGhost_ = nullptr;
    clearDrag();
    selectedId_ = 0;
    message_ = reason;
    error_ = true;
    feedbackLabel_->setString(reason);
    feedbackLabel_->setTextColor(Color4B(kRed));
    waiting_ = true;
    ghost->runAction(Sequence::create(MoveTo::create(0.16f, returnPosition_), CallFunc::create([this]() {
        waiting_ = false;
        render();
    }), nullptr));
}

void BattlePrototypeScene::selectEnemy(const EnemyId& targetId) {
    if (!inBattle() || waiting_ || session_->state().finished || !session_->state().localTurn) return;
    const auto* card = selectedCard();
    if (!card || !card->available || card->target != TargetType::Enemy) {
        error_ = true;
        message_ = u8"请先选择一张需要敌人目标的卡牌。";
        render();
        return;
    }
    BattleAction action;
    action.cardInstanceId = selectedId_;
    action.target = TargetRef(TargetType::Enemy, targetId);
    submit(action);
}

void BattlePrototypeScene::cancelSelection() {
    if (!inBattle() || waiting_) return;
    selectedId_ = 0;
    error_ = false;
    message_ = session_->state().finished ? u8"演示已结束，请重置或返回。" : u8"已取消选择。请选择手牌。";
    render();
}

void BattlePrototypeScene::changePage(int delta) {
    if (!inBattle() || waiting_) return;
    const int count = std::max(1, (static_cast<int>(session_->state().hand.size()) + kPageSize - 1) / kPageSize);
    page_ = std::max(0, std::min(page_ + delta, count - 1));
    selectedId_ = 0;
    error_ = false;
    message_ = u8"已翻页，请选择手牌。";
    render();
}

void BattlePrototypeScene::submit(BattleAction action) {
    if (!inBattle() || waiting_ || session_->state().finished || !session_->state().localTurn) return;
    action.expectedVersion = session_->state().version;
    action.playerId = session_->state().localPlayerId;
    const auto result = session_->submit(action);
    error_ = !result.accepted;
    message_ = result.message;
    if (result.accepted) selectedId_ = 0;
    const auto& state = session_->state();
    if (state.finished) {
        const auto completed = run_->finishBattle(session_->snapshot());
        error_ = !completed.accepted;
        message_ = completed.message;
        page_ = 0;
    } else if (result.accepted && action.type == ActionType::EndTurn && state.localTurn) {
        page_ = 0;
        message_ = u8"第 " + std::to_string(state.turn) + u8" 回合：能量 " +
            std::to_string(state.energy) + " / " + std::to_string(state.maxEnergy) +
            u8"，手牌 " + std::to_string(state.hand.size()) + u8" 张。";
    }
    render();
}

void BattlePrototypeScene::resetDemo() {
    unschedule("prototype-submit");
    clearDrag();
    session_.reset();
    run_.reset();
    content_ = std::make_shared<GameContentProvider>();
    waiting_ = error_ = false;
    selectedId_ = page_ = 0;
    message_ = u8"新的冒险已开始。请选择一条路线，卡组和进度已恢复初始状态。";
    render();
}
