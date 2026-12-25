#include "UI/BattleUI/RelicMenu.h"
#include "UI/BattleUI/BattleBoard.h"
#include "UI/BattleUI/BattleArt.h"

USING_NS_CC;
using namespace battleArt;
using namespace tower::prototype;

namespace {
Rect allyBounds() { return Rect(300, 354, 304, 226); }
}

bool BattleBoard::init() {
    if (!Node::init()) return false;
    setContentSize(Size(kWidth, kHeight));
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
    scheduleUpdate();
    return true;
}

void BattleBoard::display(const BattleViewState& state, const std::string& message,
                          bool error, bool waiting) {
    if (state.turn != state_.turn || state.localTurn != state_.localTurn) page_ = 0;
    state_ = state;
    selectedId_ = 0;
    message_ = message;
    error_ = error;
    waiting_ = waiting;
    render();
}

void BattleBoard::update(float) {
    auto director = Director::getInstance();
    const Size visible = director->getVisibleSize();
    const float scale = std::min(visible.width / kWidth, visible.height / kHeight);
    this->setScale(scale);
    this->setPosition(director->getVisibleOrigin() +
        Vec2((visible.width - kWidth * scale) / 2, (visible.height - kHeight * scale) / 2));
}

const CardViewData* BattleBoard::selectedCard() const {
    for (const auto& card : state_.hand) {
        if (card.instanceId == selectedId_) return &card;
    }
    return nullptr;
}

void BattleBoard::render() {
    clearDrag();
    this->removeAllChildren();
    feedbackLabel_ = nullptr;
    const auto& state = state_;
    const bool canAct = !waiting_ && !state.finished && state.localTurn;
    if (!selectedCard()) selectedId_ = 0;
    const CardViewData* selected = selectedCard();
    const int pageCount = std::max(1, (static_cast<int>(state.hand.size()) + kPageSize - 1) / kPageSize);
    page_ = std::max(0, std::min(page_, pageCount - 1));

    panel(this, Rect(0, 0, kWidth, kHeight), kBackground);
    gardenBackdrop(this);
    label(this, title, 32, 692, 28);
    label(this, subtitle, 32, 650, 16, kMuted);
    button(this, Rect(1112, 652, 136, 40), leaveText, true, onLeave, state.finished);
    label(this, encounter + u8"     回合 " + std::to_string(state.turn) +
        (state.finished ? u8"  /  已结束" : state.localPlayerId.empty() ? "" : waiting_ ? u8"  /  等待反馈…" :
         state.localTurn ? u8"  /  你的回合" : u8"  /  队友回合"),
        32, 611, 20, kMint);
    if (!state.relicIds.empty() && relicMenu::entry(state.relicIds.front()).name[0]) {
        float x = 1248.f - 160.f * state.relicIds.size();
        for (const auto& id : state.relicIds) {
            const auto info = relicMenu::entry(id);
            auto chip = panel(this, Rect(x,592,152,42), kPanel);
            relicMenu::icon(chip, info, Vec2(25,21), 3);
            label(chip, info.name, 52, 32, 18, kMint);
            auto tip = panel(this, Rect(676,642,424,60), Color3B(224,237,214));
            relicMenu::centered(tip, info.effect, Rect(8,0,408,60), 17);
            tip->setVisible(false);
            auto hover = EventListenerMouse::create();
            hover->onMouseMove = [chip, tip](EventMouse* e) {
                tip->setVisible(Rect(Vec2::ZERO, chip->getContentSize()).containsPoint(
                    chip->convertToNodeSpace(e->getLocationInView())));
            };
            _eventDispatcher->addEventListenerWithSceneGraphPriority(hover, chip);
            x += 160;
        }
    } else if (!state.relicNames.empty()) label(this, u8"遗物：" + state.relicNames, 820, 611, 17, kMuted);

    auto player = panel(this, playerBounds(), kPanel);
    player->setBackGroundColorOpacity(180);
    if (canAct && selected && selected->target == TargetType::Player) outline(player, 248, 226, kMint);
    label(player, state.playerName + u8"  /  本地玩家", 18, 210, 20);
    playerActor(player, Vec2(124, 126), state.role, 98, state.hp > 0);
    healthBar(player, 18, 55, 212, state.hp, state.maxHp);
    label(player, u8"生命 " + std::to_string(state.hp) + " / " + std::to_string(state.maxHp), 18, 47, 18);
    label(player, u8"护盾 " + std::to_string(state.shield) + u8"   中毒 " + std::to_string(state.poison), 18, 23, 16, kMuted);

    const bool choosePlayer = canAct && selected && selected->target == TargetType::Player;
    player->setTouchEnabled(choosePlayer);
    player->addClickEventListener([this](Ref*) { selectPlayer(state_.localPlayerId); });
    if (multiplayer && !state.ally.id.empty()) {
        const auto& ally = state.ally;
        auto partner = panel(this, allyBounds(), kPanel);
        partner->setBackGroundColorOpacity(180);
        const bool targetable = choosePlayer && ally.hp > 0;
        if (targetable) outline(partner, 304, 226, kMint);
        label(partner, ally.name + u8"  /  队友", 18, 210, 20);
        label(partner, u8"能量 " + std::to_string(ally.energy) + " / " +
            std::to_string(ally.maxEnergy), 194, 208, 16, kMint);
        playerActor(partner, Vec2(152, 126), ally.role, 98, ally.hp > 0);
        healthBar(partner, 18, 55, 268, ally.hp, ally.maxHp);
        label(partner, u8"生命 " + std::to_string(ally.hp) + " / " + std::to_string(ally.maxHp), 18, 47, 18);
        label(partner, u8"护盾 " + std::to_string(ally.shield) + u8"   中毒 " +
              std::to_string(ally.poison), 18, 23, 16, kMuted);
        partner->setTouchEnabled(targetable);
        partner->addClickEventListener([this](Ref*) { selectPlayer(state_.ally.id); });
    } else if (!multiplayer) {
        auto log = panel(this, Rect(300, 354, 304, 226), kPanel);
        label(log, u8"操作日志", 18, 210, 20);
        float logTop = 174;
        for (const auto& item : state.log) {
            label(log, item, 18, logTop, 16, kMuted, Size(268, 38));
            logTop -= 39;
        }
    }

    for (std::size_t i = 0; i < state.enemies.size(); ++i) {
        const auto& enemy = state.enemies[i];
        const bool targetable = canAct && selected && selected->target == TargetType::Enemy && enemy.hp > 0;
        auto item = panel(this, enemyBounds(i), kPanel);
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

    panel(this, Rect(32, 298, 1216, 42), error_ ? Color3B(248, 227, 218) : Color3B(229, 237, 211));
    feedbackLabel_ = label(this, message_, 46, 331, 18, error_ ? kRed : kMint, Size(1188, 32));
    if (selected) {
        label(this, selected->name + u8"  ·  费用 " + std::to_string(selected->cost) + u8"  |  " + selected->description,
              220, 281, 17, kText, Size(1028, 57));
    } else {
        label(this, multiplayer ? u8"将牌拖到目标身上，或点选手牌后点击目标。无需选人的牌可直接确认。" : u8"拖动攻击牌到敌人，防御牌到自己；点击手牌可查看完整说明。", 220, 272, 18, kMuted);
    }

    label(this, u8"能量", 36, 220, 18, kMuted);
    label(this, std::to_string(state.energy) + " / " + std::to_string(state.maxEnergy), 36, 187, 36, kMint);
    label(this, u8"抽牌堆  " + std::to_string(state.drawCount), 36, 123, 18);
    label(this, u8"弃牌堆  " + std::to_string(state.discardCount), 36, 91, 18);
    label(this, u8"手牌  " + std::to_string(state.hand.size()), 36, 59, 18);

    const int begin = page_ * kPageSize;
    const int end = std::min(begin + kPageSize, static_cast<int>(state.hand.size()));
    for (int index = begin; index < end; ++index) {
        const auto& card = state.hand[index];
        const bool chosen = card.instanceId == selectedId_;
        auto item = panel(this, Rect(220 + (index - begin) * 166, chosen ? 62 : 48, 154, 172),
                          chosen ? Color3B(228, 240, 210) : kPanel);
        outline(item, 154, 172, chosen ? kMint : Color3B(207, 218, 187));
        panel(item, Rect(2, 132, 150, 38), card.target == TargetType::Enemy ?
              Color3B(245, 222, 204) : Color3B(220, 234, 205));
        if (chosen) outline(item, 154, 172, kMint);
        label(item, std::to_string(card.cost) + u8" 费" + (card.cost > state.energy ? u8" · 不足" : ""),
              12, 158, 17, card.cost > state.energy ? kRed : kMint);
        label(item, card.name, 12, 117, 22, kText, Size(130, 36));
        label(item, card.shortEffect, 12, 74, 17, kText, Size(130, 38));
        label(item, card.target == TargetType::Player ? (multiplayer ? u8"自己或队友" : u8"目标：自己") :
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
    button(this, Rect(1080, 187, 168, 44), choosePlayer && multiplayer ? u8"对自己使用" : u8"确认出牌", confirm, [this]() {
        BattleAction action;
        action.cardInstanceId = selectedId_;
        action.target = TargetRef(selectedCard()->target, selectedCard()->target == TargetType::None ? "" : state_.localPlayerId);
        submit(action);
    }, true);
    button(this, Rect(1080, 128, 168, 44), u8"结束回合", canAct, [this]() {
        BattleAction action;
        action.type = ActionType::EndTurn;
        submit(action);
    });
    button(this, Rect(1080, 64, 78, 40), u8"上一页", !waiting_ && page_ > 0, [this]() { changePage(-1); });
    button(this, Rect(1170, 64, 78, 40), u8"下一页", !waiting_ && page_ + 1 < pageCount, [this]() { changePage(1); });
    label(this, u8"手牌第 " + std::to_string(page_ + 1) + " / " + std::to_string(pageCount) + u8" 页", 1080, 50, 16, kMuted);
    label(this, u8"拖到目标松开出牌 · 右键 / Esc 取消 · ← → 翻页", 32, 23, 15, kMuted);
    label(this, "Art: Cup Nooble / Faultbox", 1005, 23, 13, kMuted);
    update(0);
}

void BattleBoard::selectCard(CardInstanceId instanceId) {
    if (waiting_ || state_.finished || !state_.localTurn) return;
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
    error_ = card->cost > state_.energy;
    message_ = error_ ? u8"这张牌能量不足，提交时将被拒绝；当前没有消耗任何资源。" :
        card->target == TargetType::Enemy ? u8"点击或拖到青色边框的敌人；右键或 Esc 取消。" :
        multiplayer && card->target == TargetType::Player ? u8"点击或拖到自己或队友身上。" :
        u8"拖到自己身上，或点击右侧确认出牌。";
    render();
}

bool BattleBoard::beginCardPress(CardInstanceId instanceId, Node* source, const Vec2& world) {
    if (waiting_ || state_.finished || !state_.localTurn || pressedId_ != 0) return false;
    pressedId_ = instanceId;
    pressStart_ = world;
    dragSource_ = source;
    returnPosition_ = source->getPosition() + Vec2(77, 86);
    return true;
}

TargetRef BattleBoard::dropTargetAt(const Vec2& position) const {
    const auto* card = selectedCard();
    if (!card || !card->available) return TargetRef();
    const auto& state = state_;
    if (multiplayer && card->target == TargetType::Player && state.ally.hp > 0 &&
        allyBounds().containsPoint(position)) return TargetRef(TargetType::Player, state.ally.id);
    if (card->target != TargetType::Enemy) {
        return playerBounds().containsPoint(position) ? TargetRef(TargetType::Player, state.localPlayerId) : TargetRef();
    }
    for (std::size_t i = 0; i < state.enemies.size(); ++i) {
        if (state.enemies[i].hp > 0 && enemyBounds(i).containsPoint(position)) return TargetRef(TargetType::Enemy, state.enemies[i].id);
    }
    return TargetRef();
}

void BattleBoard::moveCardPress(const Vec2& world) {
    if (!pressedId_ || waiting_) return;
    const Vec2 position = this->convertToNodeSpace(world);
    if (!dragging_) {
        // Measure in the stable design canvas, including under window scaling.
        const Vec2 start = this->convertToNodeSpace(pressStart_);
        if (position.distance(start) < 12.0f) return;
        selectedId_ = pressedId_;
        const auto* card = selectedCard();
        if (!card) { clearDrag(); return; }
        dragging_ = true;
        dragSource_->setCascadeOpacityEnabled(true);
        dragSource_->setOpacity(70);
        auto ghost = panel(this, Rect(0, 0, 154, 172), Color3B(228, 240, 210));
        ghost->setAnchorPoint(Vec2(0.5f, 0.5f));
        ghost->setLocalZOrder(20);
        outline(ghost, 154, 172, kMint);
        label(ghost, std::to_string(card->cost) + u8" 费", 12, 158, 18, kMint);
        label(ghost, card->name, 12, 117, 22, kText, Size(130, 36));
        label(ghost, card->target == TargetType::Enemy ? u8"拖向敌人" :
              multiplayer && card->target == TargetType::Player ? u8"自己或队友" : u8"拖向自己", 12, 67, 20);
        label(ghost, u8"松开出牌", 12, 32, 17, kMuted);
        dragGhost_ = ghost;
        dragHints_ = DrawNode::create();
        this->addChild(dragHints_, 15);
    }
    dragGhost_->setPosition(Vec2(std::max(80.0f, std::min(position.x - 90, 1200.0f)),
                                 std::max(90.0f, std::min(position.y, 620.0f))));
    const auto* card = selectedCard();
    const TargetRef target = dropTargetAt(position);
    const bool enoughEnergy = card && card->available && card->cost <= state_.energy;
    const bool valid = target.hasTarget() && enoughEnergy;
    dragHints_->clear();

    if (card && card->target != TargetType::Enemy) {
        const Rect rect = playerBounds();
        dragHints_->drawRect(rect.origin, rect.origin + Vec2(rect.size),
            Color4F(Color4B(valid && target.getId() == state_.localPlayerId ? kMint : kAmber)));
        if (multiplayer && card->target == TargetType::Player && state_.ally.hp > 0) {
            const Rect ally = allyBounds();
            dragHints_->drawRect(ally.origin, ally.origin + Vec2(ally.size),
                Color4F(Color4B(valid && target.getId() == state_.ally.id ? kMint : kAmber)));
        }
    } else {
        for (std::size_t i = 0; i < state_.enemies.size(); ++i) {
            if (state_.enemies[i].hp <= 0) continue;
            const Rect rect = enemyBounds(i);
            dragHints_->drawRect(rect.origin, rect.origin + Vec2(rect.size),
                Color4F(Color4B(state_.enemies[i].id == target.getId() ? kMint : kAmber)));
        }
    }
    dragHints_->drawSegment(returnPosition_, position, 1.5f, Color4F(Color4B(valid ? kMint : kMuted)));
    dragHints_->drawCircle(position, 10, 0, 24, false, Color4F(Color4B(valid ? kMint : kRed)));
    feedbackLabel_->setString(!enoughEnergy ? u8"能量不足，松开后卡牌将返回手牌。" :
        valid ? u8"目标有效：松开鼠标出牌；右键或 Esc 取消。" : u8"请拖到正确目标；在空白或错误目标上松开会回手。");
    feedbackLabel_->setTextColor(Color4B(valid ? kMint : kAmber));
}

void BattleBoard::endCardPress(const Vec2& world) {
    if (!pressedId_) return;
    if (!dragging_) {
        const CardInstanceId id = pressedId_;
        const Vec2 point = dragSource_->convertToNodeSpace(world);
        const bool inside = Rect(Vec2::ZERO, dragSource_->getContentSize()).containsPoint(point);
        clearDrag();
        if (inside) selectCard(id);
        return;
    }
    const TargetRef target = dropTargetAt(this->convertToNodeSpace(world));
    const auto* card = selectedCard();
    if (!target.hasTarget() || !card || card->cost > state_.energy) {
        returnDraggedCard(card && card->cost > state_.energy ?
            u8"能量不足，卡牌已回手，没有消耗资源。" : u8"目标无效，卡牌已回手，没有消耗资源。");
        return;
    }
    BattleAction action;
    action.cardInstanceId = pressedId_;
    action.target = card->target == TargetType::None ? TargetRef() : target;
    clearDrag();
    submit(action);
}

void BattleBoard::clearDrag() {
    if (dragSource_) dragSource_->setOpacity(255);
    if (dragGhost_) dragGhost_->removeFromParent();
    if (dragHints_) dragHints_->removeFromParent();
    dragSource_ = dragGhost_ = nullptr;
    dragHints_ = nullptr;
    pressedId_ = 0;
    dragging_ = false;
}

void BattleBoard::returnDraggedCard(const std::string& reason) {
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

void BattleBoard::selectPlayer(const PlayerId& id) {
    const auto* card = selectedCard();
    if (!card || card->target != TargetType::Player) return;
    BattleAction action;
    action.cardInstanceId = selectedId_;
    action.target = TargetRef(TargetType::Player, id);
    submit(action);
}

void BattleBoard::selectEnemy(const EnemyId& targetId) {
    if (waiting_ || state_.finished || !state_.localTurn) return;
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

void BattleBoard::cancelSelection() {
    if (waiting_ || !state_.localTurn || state_.finished) return;
    selectedId_ = 0;
    error_ = false;
    message_ = u8"已取消选择。请选择手牌。";
    render();
}

void BattleBoard::changePage(int delta) {
    if (waiting_ || state_.finished) return;
    const int count = std::max(1, (static_cast<int>(state_.hand.size()) + kPageSize - 1) / kPageSize);
    if (page_ + delta < 0 || page_ + delta >= count) return;
    page_ = std::max(0, std::min(page_ + delta, count - 1));
    selectedId_ = 0;
    if (state_.localTurn) {
        error_ = false;
        message_ = u8"已翻页，请选择手牌。";
    }
    render();
}

void BattleBoard::submit(BattleAction action) {
    if (waiting_ || !state_.localTurn || state_.finished) return;
    action.expectedVersion = state_.version;
    action.playerId = state_.localPlayerId;
    onAction(action);
}
