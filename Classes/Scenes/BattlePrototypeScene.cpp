#include "Scenes/BattlePrototypeScene.h"
#include "Scenes/ModeSelectScene.h"

#include "Adventure/DemoAdventure.h"
#include "Adventure/ChapterAdventure.h"
#include "Content/GameContentProvider.h"
#include "Core/BattleEngine.h"
#include "UI/BattleUI/DemoBattleController.h"
#include "UI/BattleUI/BattleBoard.h"
#include "UI/BattleUI/BattleArt.h"
#include "UI/BattleUI/RewardCard.h"

#include <algorithm>
#include <functional>

USING_NS_CC;
using namespace tower::prototype;
using namespace tower::adventure;

using namespace battleArt;

namespace {
void returnToModeMenu() {
    Director::getInstance()->replaceScene(TransitionFade::create(0.2f, ModeSelectScene::createScene()));
}

}

bool BattlePrototypeScene::init() {
    if (!Scene::init()) return false;
    content_ = std::make_shared<GameContentProvider>();
    canvas_ = Node::create();
    canvas_->setContentSize(Size(kWidth, kHeight));
    addChild(canvas_);
    message_ = u8"选择花间小径或蘑菇树林，开始这次冒险。";

    render();
    scheduleUpdate();
    return true;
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

void BattlePrototypeScene::render() {
    canvas_->setVisible(!inBattle());
    if (inBattle()) {
        if (!board_) {
            board_ = BattleBoard::create();
            addChild(board_);
            board_->onAction = [this](BattleAction action) { submit(action); };
            board_->onLeave = [this]() { resetDemo(); };
            board_->leaveText = u8"重新冒险";
            board_->title = chapter_ ? u8"尖塔远征  /  山道要塞" : u8"尖塔远征  /  春日花园";
            board_->subtitle = chapter_ ? session_->state().playerName : u8"小猫旅人的花园漫步";
            board_->encounter = run_->currentNode()->title;
        }
        board_->display(session_->state(), message_, error_);
        return;
    }
    if (board_) {
        board_->removeFromParent();
        board_ = nullptr;
    }
    canvas_->removeAllChildren();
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
    renderAdventure();
    layoutCanvas();
}

bool BattlePrototypeScene::inBattle() const {
    return session_ && run_ && run_->phase() == RunPhase::Battle;
}

void BattlePrototypeScene::renderAdventure() {
    if (chapter_ && run_->phase() == RunPhase::Map) { renderChapterMap(); return; }
    panel(canvas_, Rect(0, 0, kWidth, kHeight), kBackground);
    label(canvas_, chapter_ ? u8"尖塔远征  /  山道要塞" : u8"尖塔远征  /  春日花园", 32, 692, 28);
    label(canvas_, chapter_ ? content_->findCharacter(run_->players().front().getCharacterId())->getName() : u8"小猫旅人的花园漫步", 32, 650, 16, kMuted);
    button(canvas_, Rect(1112, 652, 136, 40), u8"重新冒险", true, [this]() { resetDemo(); });
    const auto& player = run_->players().front();
    auto summary = panel(canvas_, Rect(32, 558, 1216, 62), Color3B(229, 237, 211));
    label(summary, u8"生命 " + std::to_string(player.getHp()) + " / " + std::to_string(player.getMaxHp()) +
        u8"      卡组 " + std::to_string(player.getDeck().size()) + u8" 张      已完成 " +
        std::to_string(run_->completedCount()) + (chapter_ ? u8" / 4 层" : u8" / 3 处"), 20, 42, 20, kMint);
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
    label(canvas_, chapter_ ? u8"击败山寨首领即可通关。" : u8"练习冒险 · 演示卡组", 32, 23, 15, kMuted);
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
    return Vec2(430.f + 114.f * node.lane, 104.f + 164.f * (node.floor - 1));
}

void drawMapMark(DrawNode* ink, Vec2 p, bool boss, Color4F c) {
    auto stroke = [&](int x, int y, int xx, int yy) {
        ink->drawSegment(p + Vec2(x,y), p + Vec2(xx,yy), 1.8f, c);
    };
    if (boss) {
        for (int x : {-12, 0, 12}) ink->drawSolidCircle(p + Vec2(x,6), 2, 0, 10, c);
        stroke(-12,5,-9,-6); stroke(-9,-6,9,-6); stroke(9,-6,12,5);
        stroke(-12,5,-5,0); stroke(-5,0,0,7); stroke(0,7,5,0); stroke(5,0,12,5);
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
    label(side, u8"生命 " + std::to_string(player.getHp()) + " / " + std::to_string(player.getMaxHp()), 26, 531, 18);
    label(side, u8"已走过 " + std::to_string(run_->completedCount()) + u8" / 4 层", 26, 490, 18);
    label(side, u8"从山脚向上行进。\n沿虚线选择金圈地点。", 26, 426, 18);
    label(side, u8"卡组 " + std::to_string(player.getDeck().size()) + u8" 张", 26, 317, 18, kMuted);
    label(side, u8"击败山寨首领即可通关。", 26, 273, 17, kMuted);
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
        drawMapMark(ink,p,node.finalEncounter,ring);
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
    label(canvas_, u8"战斗胜利  /  选择一张新卡牌", 40, 534, 26, kMint);
    label(canvas_, u8"选择后立即加入当前卡组，下一场可以使用。", 40, 493, 17, kMuted);
    const auto offerId = run_->reward().id;
    const auto& cards = run_->reward().cards;
    for (std::size_t i = 0; i < cards.size(); ++i) {
        const auto* card = content_->findCard(cards[i]);
        if (!card) continue;
        const auto cardId = cards[i];
        rewardCard(canvas_, Vec2(64 + static_cast<float>(i) * 402, 204), *card,
            u8"选择并加入卡组", true,
            [this, offerId, cardId]() { chooseReward(offerId, cardId); });
    }
    button(canvas_, Rect(520, 117, 240, 48), u8"跳过这次奖励", true,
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
    error_ = false;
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

void BattlePrototypeScene::submit(BattleAction action) {
    const auto result = session_->submit(action);
    error_ = !result.accepted;
    message_ = result.message;
    const auto& state = session_->state();
    if (state.finished) {
        const auto completed = run_->finishBattle(session_->snapshot());
        error_ = !completed.accepted;
        message_ = completed.message;
    } else if (result.accepted && action.type == ActionType::EndTurn && state.localTurn) {
        message_ = u8"第 " + std::to_string(state.turn) + u8" 回合：能量 " +
            std::to_string(state.energy) + " / " + std::to_string(state.maxEnergy) +
            u8"，手牌 " + std::to_string(state.hand.size()) + u8" 张。";
    }
    render();
}

void BattlePrototypeScene::resetDemo() {
    session_.reset();
    run_.reset();
    content_ = std::make_shared<GameContentProvider>();
    error_ = false;
    message_ = u8"新的冒险已开始。请选择一条路线，卡组和进度已恢复初始状态。";
    render();
}
