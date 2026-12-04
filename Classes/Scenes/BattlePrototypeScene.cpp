#include "Scenes/BattlePrototypeScene.h"

#include "HelloWorldScene.h"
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
const float kWindowWidth = 1600;
const float kWindowHeight = 900;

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

void BattlePrototypeScene::onEnter() {
    Scene::onEnter();
    auto director = Director::getInstance();
    previousStats_ = director->isDisplayStats();
    director->setDisplayStats(false);
    previousFrameSize_ = director->getOpenGLView()->getFrameSize();
#if CC_TARGET_PLATFORM == CC_PLATFORM_WIN32
    director->getOpenGLView()->setFrameSize(kWindowWidth, kWindowHeight);
#endif
    layoutCanvas();
}

void BattlePrototypeScene::onExit() {
    unschedule("prototype-submit");
    clearDrag();
    auto director = Director::getInstance();
    director->setDisplayStats(previousStats_);
#if CC_TARGET_PLATFORM == CC_PLATFORM_WIN32
    director->getOpenGLView()->setFrameSize(previousFrameSize_.width, previousFrameSize_.height);
#endif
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
        label(canvas_, u8"山道要塞 · 选择角色", 365, 550, 38);
        int x = 340;
        for (const CharacterId id : {"character_warrior", "character_ranger"}) {
            const auto* role = content_->findCharacter(id);
            button(canvas_, Rect(x, 360, 268, 70), role->getName() + u8" · 生命 " +
                std::to_string(role->getMaxHp()), true, [this, id]() { startChapter(id); }, true);
            x += 320;
        }
        button(canvas_, Rect(490, 230, 300, 52), u8"练习冒险（演示卡组）", true, [this]() {
            chapter_ = false;
            content_ = createDemoContentProvider();
            run_ = createDemoAdventureRun();
            message_ = u8"请选择一条练习路线。";
            render();
        });
        button(canvas_, Rect(490, 142, 300, 48), u8"返回首页", true, [this]() { returnToSample(); });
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
    button(canvas_, Rect(972, 652, 126, 40), u8"返回示例", true, [this]() { returnToSample(); });
    button(canvas_, Rect(1112, 652, 136, 40), u8"重新冒险", true, [this]() { resetDemo(); });
    label(canvas_, run_->currentNode()->title + u8"     回合 " + std::to_string(state.turn) +
        (state.finished ? u8"  /  已结束" : waiting_ ? u8"  /  等待反馈…" : state.localTurn ? u8"  /  你的回合" : u8"  /  等待行动者"),
        32, 611, 20, kMint);
    label(canvas_, u8"遗物：" + state.relicNames, 820, 611, 17, kMuted);

    auto player = panel(canvas_, playerBounds(), kPanel);
    player->setBackGroundColorOpacity(180);
    if (canAct && selected && selected->target == TargetType::Player) outline(player, 248, 226, kMint);
    label(player, state.playerName + u8"  /  本地玩家", 18, 210, 20);
    previewActor(player, Vec2(124, 126), "LocalPreview/sprout/player.png", 16, 16, 4, 6, state.hp > 0, true);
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
    panel(canvas_, Rect(0, 0, kWidth, kHeight), kBackground);
    label(canvas_, chapter_ ? u8"尖塔远征  /  山道要塞" : u8"尖塔远征  /  春日花园", 32, 692, 28);
    label(canvas_, chapter_ ? content_->findCharacter(run_->players().front().getCharacterId())->getName() : u8"小猫旅人的花园漫步", 32, 650, 16, kMuted);
    button(canvas_, Rect(972, 652, 126, 40), u8"返回示例", true, [this]() { returnToSample(); });
    button(canvas_, Rect(1112, 652, 136, 40), u8"重新冒险", true, [this]() { resetDemo(); });
    const auto& player = run_->players().front();
    auto summary = panel(canvas_, Rect(32, 558, 1216, 62), Color3B(229, 237, 211));
    label(summary, u8"生命 " + std::to_string(player.getHp()) + " / " + std::to_string(player.getMaxHp()) +
        u8"      卡组 " + std::to_string(player.getDeck().size()) + u8" 张      已完成 " +
        std::to_string(run_->completedCount()) + u8" / 3 处", 20, 42, 20, kMint);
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
    label(canvas_, chapter_ ? u8"组合战后领取补给，再前往山寨首领。" : u8"练习冒险 · 演示卡组", 32, 23, 15, kMuted);
    label(canvas_, "Art: Cup Nooble / Faultbox", 1005, 23, 13, kMuted);
}

void BattlePrototypeScene::startChapter(const CharacterId& character) {
    chapter_ = true;
    run_ = createChapterRun(character, content_);
    message_ = u8"选择一条山道前往要塞。";
    render();
}

void BattlePrototypeScene::renderMap() {
    label(canvas_, u8"选择下一处地点", 40, 534, 24);
    label(canvas_, u8"两条起始路线任选其一；完成奖励后，解锁后续地点。", 40, 497, 17, kMuted);
    const Rect bounds[] = {Rect(230, 345, 260, 110), Rect(230, 195, 260, 110),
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
    lines->drawSegment(Vec2(130, 325), Vec2(230, 400), 2, Color4F(Color4B(kMuted)));
    lines->drawSegment(Vec2(130, 325), Vec2(230, 250), 2, Color4F(Color4B(kMuted)));
    previewActor(canvas_, Vec2(105, 330), "LocalPreview/sprout/player.png", 16, 16, 4, 5, true, true);
    label(canvas_, u8"出发", 80, 255, 19);
    for (std::size_t i = 0; i < nodes.size(); ++i) {
        const auto& node = nodes[i];
        const bool available = node.status == NodeStatus::Available;
        auto item = panel(canvas_, bounds[i], available ? Color3B(221, 232, 207) : kPanel);
        outline(item, 260, 110, available || node.status == NodeStatus::Completed ? kMint : Color3B(207, 218, 187));
        label(item, node.title, 18, 92, 23, node.status == NodeStatus::Skipped ? kMuted : kText);
        const std::string status = available ? u8"可进入 · 点击开始" : node.status == NodeStatus::Completed ?
            u8"已完成" : node.status == NodeStatus::Skipped ? u8"本次未选择" : u8"尚未解锁";
        label(item, status, 18, 53, 18, available ? kMint : kMuted);
        label(item, node.finalEncounter ? (chapter_ ? u8"首领战" : u8"最终练习战") : u8"普通战斗 · 战后选牌", 18, 26, 15, kMuted);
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
    label(canvas_, u8"战斗胜利  /  选择一张新卡牌", 40, 534, 26, kMint);
    label(canvas_, u8"选择后立即加入当前卡组，下一场可以使用。生命保持战斗结束时的数值。", 40, 493, 17, kMuted);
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
        button(item, Rect(24, 24, 300, 44), u8"选择并加入卡组", true,
            [this, offerId, cardId]() { chooseReward(offerId, cardId); }, true);
    }
    button(canvas_, Rect(520, 117, 240, 48), u8"跳过这次奖励", true,
        [this, offerId]() { skipReward(offerId); });
}

void BattlePrototypeScene::renderResult() {
    const bool won = run_->phase() == RunPhase::Victory;
    auto result = panel(canvas_, Rect(220, 180, 840, 330), kPanel);
    previewActor(result, Vec2(420, 204), "LocalPreview/sprout/player.png", 16, 16, 4, 6, won, true);
    label(result, won ? u8"冒险完成！" : u8"这次冒险结束了", 220, 310, 32, won ? kMint : kRed);
    label(result, won ? u8"你已走完本章路线。" : u8"休息一下，再选一条路线重新出发吧。",
        160, 128, 22, kMuted);
    button(result, Rect(260, 38, 320, 50), u8"重新开始一次冒险", true, [this]() { resetDemo(); }, true);
}

void BattlePrototypeScene::enterNode(const std::string& nodeId) {
    if (run_->phase() != RunPhase::Map) return;
    const auto& nodes = run_->nodes();
    const auto node = std::find_if(nodes.begin(), nodes.end(), [&nodeId](const MapNode& value) {
        return value.id == nodeId && value.status == NodeStatus::Available;
    });
    if (node == nodes.end()) return;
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
    waiting_ = true;
    error_ = false;
    message_ = u8"等待演示控制器反馈…操作暂时锁定。";
    render();
    // Scene-owned scheduling is cancelled on exit/reset. No raw scene callback in a network thread.
    scheduleOnce([this, action](float) {
        const auto result = session_->submit(action);
        waiting_ = false;
        error_ = !result.accepted;
        message_ = result.message;
        if (result.accepted) selectedId_ = 0;
        if (session_->state().finished) {
            const auto completed = run_->finishBattle(session_->snapshot());
            error_ = !completed.accepted;
            message_ = completed.message;
            page_ = 0;
        }
        render();
    }, 0.45f, "prototype-submit");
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

void BattlePrototypeScene::returnToSample() {
    unschedule("prototype-submit");
    Director::getInstance()->replaceScene(HelloWorld::createScene());
}
