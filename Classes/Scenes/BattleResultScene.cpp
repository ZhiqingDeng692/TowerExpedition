#include "UI/BattleUI/RelicMenu.h"
#include "Scenes/BattleResultScene.h"

#include "Scenes/BattleScene.h"
#include "Scenes/ModeSelectScene.h"

#include <algorithm>
#include <new>
#include <utility>

#include "UI/BattleUI/MenuArt.h"
#include "UI/BattleUI/RewardCard.h"

USING_NS_CC;
using namespace menuArt;

Scene* BattleResultScene::createScene(
    const BattleState& finalState,
    std::unique_ptr<NetworkManager> network,
    const std::string& localPlayerId,
    bool hosting,
    std::unique_ptr<tower::adventure::MultiplayerRunCoordinator> coordinator
)
{
    auto scene = new (std::nothrow) BattleResultScene();
    if (scene && scene->initWithResult(finalState, std::move(network),
        localPlayerId, hosting, std::move(coordinator)))
    {
        scene->autorelease();
        return scene;
    }
    CC_SAFE_DELETE(scene);
    return nullptr;
}

bool BattleResultScene::initWithResult(
    const BattleState& finalState,
    std::unique_ptr<NetworkManager> transferredNetwork,
    const std::string& playerId,
    bool isHosting,
    std::unique_ptr<tower::adventure::MultiplayerRunCoordinator> transferredCoordinator
)
{
    if (!Scene::init() || !transferredNetwork || playerId.empty() ||
        finalState.getPhase() != BattlePhase::Finished ||
        finalState.getResult() == BattleResultType::None ||
        (isHosting && !transferredCoordinator))
        return false;

    network = std::move(transferredNetwork);
    coordinator = std::move(transferredCoordinator);
    localPlayerId = playerId;
    hosting = isHosting;
    victory = finalState.getResult() == BattleResultType::Victory;

    if (hosting)
    {
        const auto players = coordinator->players();
        const auto remote = std::find_if(players.begin(), players.end(),
            [this](const PlayerState& player) { return player.getPlayerId() != localPlayerId; });
        if (remote == players.end()) return false;
        protocol = std::make_unique<AdventureProtocolHandler>(
            *coordinator, localPlayerId, remote->getPlayerId());
        session = std::make_unique<AdventureSessionController>(*network, *protocol);
    }
    else session = std::make_unique<AdventureSessionController>(*network, localPlayerId);

    landscape(this);
    centered(this, victory ? u8"战斗胜利" : u8"战斗失败", Rect(300, 635, 680, 74),
             44, victory ? kMint : kRed);
    centered(this, u8"双人冒险   /   第 " + std::to_string(finalState.getRound()) + u8" 回合",
             Rect(320, 593, 640, 42), 19, kMuted);
    for (const auto& player : finalState.getPlayers())
    {
        const bool local = player.getPlayerId() == localPlayerId;
        auto card = panel(this, Rect(local ? 130.f : 655.f, 467, 495, 116), kPanel);
        const auto* role = content.findCharacter(player.getCharacterId());
        playerActor(card, Vec2(66, 58), player.getCharacterId(), 90, player.getHp() > 0);
        const std::string name = role ? role->getName() : player.getCharacterId();
        auto title = label(card, name + (local ? u8"（你） " : u8"（队友） ") + player.getPlayerId(),
                           134, 102, 21, kText, Size(344, 32));
        title->setOverflow(Label::Overflow::SHRINK);
        healthBar(card, 134, 54, 332, player.getHp(), player.getMaxHp());
        label(card, u8"生命 " + std::to_string(player.getHp()) + " / " +
              std::to_string(player.getMaxHp()), 134, 43, 18, kMuted);
        if (local) label(card, u8"本场牌组 " + std::to_string(player.getDeck().size()) + u8" 张",
                         332, 43, 17, kMuted);
    }
    rewardNotice = centered(this, "", Rect(80, 395, 1120, 70), 23, kMint);
    actions = Node::create();
    addChild(actions);
    actionButton(this, Rect(54, 31, 200, 50), u8"离开冒险", [this]() { returnToModeMenu(nullptr); });

    renderAdventureState();
    scheduleUpdate();
    return true;
}

void BattleResultScene::update(float)
{
    if (!session || !network || transitioning) return;
    session->update();
    AdventureSessionEvent event;
    while (!transitioning && session->pollEvent(event))
    {
        switch (event.type)
        {
        case AdventureSessionEventType::SnapshotUpdated:
            if (session->getSnapshot()->rewardSettled) pending = false;
            renderAdventureState();
            break;
        case AdventureSessionEventType::ActionRejected:
        case AdventureSessionEventType::Error:
            pending = false;
            if (network->getState() != ConnectionState::Connected) disconnected = true;
            renderAdventureState();
            if (!disconnected && victory && session->getSnapshot() && !transitioning)
            {
                rewardNotice->setString(u8"操作未成功，请重新选择。");
                rewardNotice->setTextColor(Color4B(kRed));
            }
            break;
        case AdventureSessionEventType::PeerLeft:
        case AdventureSessionEventType::Disconnected:
            disconnected = true;
            renderAdventureState();
            break;
        case AdventureSessionEventType::Connected: break;
        }
    }
}

void BattleResultScene::renderAdventureState()
{
    actions->removeAllChildren();
    rewardNotice->setTextColor(Color4B(kMint));
    if (!victory)
    {
        rewardNotice->setString(u8"本次冒险结束，返回模式选择后可以重新出发。");
        return;
    }
    if (disconnected)
    {
        removeChildByName("relicPicker");
        rewardNotice->setString(u8"队友已离开或连接已断开，请离开冒险。");
        rewardNotice->setTextColor(Color4B(kRed));
        return;
    }
    if (!session->getSnapshot() || pending)
    {
        rewardNotice->setString(u8"正在同步奖励…");
        return;
    }
    const auto& state = *session->getSnapshot();
    if (state.nextBattleReady)
    {
        enterNextBattle();
        return;
    }
    if (!state.rewardSettled)
    {
        rewardNotice->setString(state.rewardRelics.empty() ? u8"选择一张牌加入你的牌组，或跳过选牌" : u8"选牌或跳过后，再挑选一件遗物");
        const float first = 640.f - (static_cast<float>(state.rewardCards.size()) - 1.f) * 193.f - 174.f;
        for (std::size_t i = 0; i < state.rewardCards.size(); ++i)
        {
            const auto& id = state.rewardCards[i];
            const auto* card = content.findCard(id);
            if (!card) continue;
            rewardCard(actions, Vec2(first + 386.f * static_cast<float>(i), 140), *card,
                u8"选择并加入卡组", true, [this, offer = state.rewardOfferId, id]() {
                    chooseReward(offer, id);
                });
        }
        actionButton(actions, Rect(520, 31, 240, 50), u8"跳过选牌",
            [this, offer = state.rewardOfferId]() { chooseReward(offer, std::nullopt); });
        return;
    }

    rewardNotice->setString(rewardSummary.empty() ? u8"战斗已结算" : rewardSummary);
    auto route = panel(actions, Rect(220, 176, 840, 190), kPanel);
    if (!state.allRewardsSettled)
        centered(route, u8"等待队友选择奖励…", Rect(0, 55, 840, 80), 25);
    else if (state.availableNodeIds.empty())
        centered(route, u8"山寨首领已被击败，双人冒险通关！", Rect(0, 55, 840, 80), 23);
    else if (!hosting)
        centered(route, u8"双方已完成选择，等待房主选择下一战。", Rect(0, 55, 840, 80), 23);
    else
    {
        centered(route, u8"双方已完成选择，请选择下一战", Rect(0, 105, 840, 64), 23);
        const float width = std::min(260.f, 780.f / static_cast<float>(state.availableNodeIds.size()));
        float x = (840.f - width * static_cast<float>(state.availableNodeIds.size())) / 2.f;
        for (const auto& id : state.availableNodeIds)
        {
            actionButton(route, Rect(x + 8, 35, width - 16, 56), coordinator->nodeTitle(id),
                         [this, id]() { selectNode(id); }, true);
            x += width;
        }
    }
}

void BattleResultScene::chooseReward(const std::string& offerId, const std::optional<CardId>& cardId)
{
    if (pending || transitioning || disconnected) return;
    if (!session->getSnapshot()) return;
    auto apply = [this, offerId, cardId](RelicId relic) {
        if (pending || transitioning || disconnected) return;
        const auto* card = cardId ? content.findCard(*cardId) : nullptr;
        rewardSummary = card ? u8"「" + card->getName() + u8"」已加入你的牌组" : u8"已跳过选牌";
        if (!relic.empty()) rewardSummary += u8" · 获得" + std::string(relicMenu::entry(relic).name);
        pending = session->submitRewardChoice(offerId, cardId, relic, nextRequestId());
        if (pending) renderAdventureState();
    };
    const auto& relics = session->getSnapshot()->rewardRelics;
    if (relics.empty()) apply({});
    else relicMenu::choose(this, relics, u8"战利品 · 选择你的遗物", apply);
}

void BattleResultScene::selectNode(const std::string& nodeId)
{
    if (pending || transitioning || disconnected || !hosting) return;
    pending = session->selectNode(nodeId, nextRequestId());
}

void BattleResultScene::enterNextBattle()
{
    if (transitioning || !network) return;
    transitioning = true;
    Scene* next = BattleScene::createContinuedScene(
        std::move(network), localPlayerId, hosting, std::move(coordinator));
    if (!next)
    {
        transitioning = false;
        actions->removeAllChildren();
        rewardNotice->setString(u8"下一场战斗加载失败，请离开冒险。");
        rewardNotice->setTextColor(Color4B(kRed));
        return;
    }
    Director::getInstance()->replaceScene(TransitionFade::create(0.25f, next));
}

void BattleResultScene::returnToModeMenu(Ref*)
{
    if (transitioning) return;
    transitioning = true;
    if (session && network && network->getState() == ConnectionState::Connected)
        session->notifyLeaving(nextRequestId());
    if (network) network->stop();
    Director::getInstance()->replaceScene(
        TransitionFade::create(0.2f, ModeSelectScene::createScene()));
}

std::uint64_t BattleResultScene::nextRequestId() { return requestCounter++; }

void BattleResultScene::onExit()
{
    if (network) network->stop();
    session.reset();
    protocol.reset();
    coordinator.reset();
    network.reset();
    Scene::onExit();
}
