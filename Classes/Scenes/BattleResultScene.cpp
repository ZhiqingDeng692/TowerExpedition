#include "Scenes/BattleResultScene.h"

#include "Scenes/BattleScene.h"
#include "Scenes/ModeSelectScene.h"

#include <algorithm>
#include <new>
#include <utility>

USING_NS_CC;

namespace
{
constexpr const char* FontPath = "fonts/arial.ttf";

std::string playerResultLine(const PlayerState& player, const std::string& localPlayerId)
{
    const bool local = player.getPlayerId() == localPlayerId;
    return (local ? "YOU  " : "ALLY  ") + player.getPlayerId() +
        "  |  HP " + std::to_string(player.getHp()) + "/" +
        std::to_string(player.getMaxHp()) + "  |  Cards " +
        (local ? std::to_string(player.getDeck().size()) : "hidden");
}

std::string shortName(const std::string& id)
{
    const auto separator = id.find('_');
    return separator == std::string::npos ? id : id.substr(separator + 1);
}
}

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

    const Size size = Director::getInstance()->getVisibleSize();
    const Vec2 origin = Director::getInstance()->getVisibleOrigin();
    const float centerX = origin.x + size.width * 0.5f;
    addChild(LayerColor::create(Color4B(18, 23, 32, 255)));
    auto header = LayerColor::create(victory
        ? Color4B(38, 112, 78, 255) : Color4B(132, 48, 55, 255), size.width, 82);
    header->setPosition(origin.x, origin.y + size.height - 82);
    addChild(header);
    auto title = Label::createWithTTF(victory ? "VICTORY" : "DEFEAT", FontPath, 34);
    title->setPosition(centerX, origin.y + size.height - 43);
    addChild(title);
    auto round = Label::createWithTTF(
        "Battle completed in round " + std::to_string(finalState.getRound()), FontPath, 13);
    round->setPosition(centerX, origin.y + size.height - 101);
    addChild(round);

    float y = origin.y + size.height - 138;
    for (const auto& player : finalState.getPlayers())
    {
        auto summary = Label::createWithTTF(playerResultLine(player, localPlayerId), FontPath, 11);
        summary->setPosition(centerX, y);
        addChild(summary);
        y -= 32.0f;
    }

    rewardNotice = Label::createWithTTF(
        victory ? "Synchronizing rewards..." : "The expedition has ended.", FontPath, 11);
    rewardNotice->setDimensions(size.width - 40, 45);
    rewardNotice->setAlignment(TextHAlignment::CENTER, TextVAlignment::CENTER);
    rewardNotice->setPosition(centerX, origin.y + 102);
    addChild(rewardNotice);

    auto leave = MenuItemLabel::create(
        Label::createWithTTF("LEAVE EXPEDITION", FontPath, 11),
        CC_CALLBACK_1(BattleResultScene::returnToModeMenu, this));
    leave->setPosition(centerX, origin.y + 22);
    auto leaveMenu = Menu::create(leave, nullptr);
    leaveMenu->setPosition(Vec2::ZERO);
    addChild(leaveMenu);

    renderAdventureState();
    scheduleUpdate();
    return true;
}

void BattleResultScene::update(float)
{
    if (!session || transitioning) return;
    session->update();
    AdventureSessionEvent event;
    while (session->pollEvent(event))
    {
        switch (event.type)
        {
        case AdventureSessionEventType::SnapshotUpdated: renderAdventureState(); break;
        case AdventureSessionEventType::ActionRejected:
            rewardNotice->setString("Request rejected: " + event.detail);
            rewardNotice->setTextColor(Color4B(240, 100, 100, 255));
            if (actionMenu) actionMenu->setEnabled(true);
            break;
        case AdventureSessionEventType::PeerLeft:
        case AdventureSessionEventType::Disconnected:
            rewardNotice->setString("Connection closed. Leave the expedition.");
            rewardNotice->setTextColor(Color4B(240, 150, 95, 255));
            if (actionMenu) actionMenu->setEnabled(false);
            break;
        case AdventureSessionEventType::Error:
            rewardNotice->setString("Network error: " + event.detail);
            rewardNotice->setTextColor(Color4B(240, 100, 100, 255));
            if (actionMenu) actionMenu->setEnabled(true);
            break;
        case AdventureSessionEventType::Connected: break;
        }
    }
}

void BattleResultScene::renderAdventureState()
{
    if (actionMenu)
    {
        actionMenu->removeFromParent();
        actionMenu = nullptr;
    }
    if (!victory)
    {
        rewardNotice->setString("The expedition has ended. Leave to try again.");
        return;
    }
    if (!session || !session->getSnapshot())
    {
        rewardNotice->setString("Synchronizing rewards with the host...");
        return;
    }
    const auto& state = *session->getSnapshot();
    if (state.nextBattleReady)
    {
        enterNextBattle();
        return;
    }

    const Size size = Director::getInstance()->getVisibleSize();
    const Vec2 origin = Director::getInstance()->getVisibleOrigin();
    const float centerX = origin.x + size.width * 0.5f;
    actionMenu = Menu::create();
    actionMenu->setPosition(Vec2::ZERO);

    if (!state.rewardSettled)
    {
        rewardNotice->setString("Choose one private card reward or skip.");
        rewardNotice->setTextColor(Color4B(245, 210, 125, 255));
        const float spacing = std::min(130.0f, (size.width - 40.0f) /
            static_cast<float>(std::max<std::size_t>(state.rewardCards.size(), 1)));
        const float startX = centerX - spacing * (state.rewardCards.size() - 1) * 0.5f;
        for (std::size_t index = 0; index < state.rewardCards.size(); ++index)
        {
            const CardId cardId = state.rewardCards[index];
            auto item = MenuItemLabel::create(
                Label::createWithTTF(shortName(cardId), FontPath, 10),
                [this, offerId = state.rewardOfferId, cardId](Ref*) {
                    chooseReward(offerId, cardId);
                });
            item->setPosition(startX + spacing * index, origin.y + 70);
            actionMenu->addChild(item);
        }
        auto skip = MenuItemLabel::create(Label::createWithTTF("SKIP", FontPath, 9),
            [this, offerId = state.rewardOfferId](Ref*) { skipReward(offerId); });
        skip->setPosition(centerX, origin.y + 47);
        actionMenu->addChild(skip);
    }
    else if (!state.allRewardsSettled)
    {
        rewardNotice->setString("Reward settled. Waiting for the other player...");
        rewardNotice->setTextColor(Color4B(120, 220, 170, 255));
    }
    else if (!hosting)
        rewardNotice->setString("Both rewards settled. Waiting for the host to choose the next battle...");
    else
    {
        rewardNotice->setString("Both rewards settled. Choose the next battle.");
        const float spacing = 120.0f;
        const float startX = centerX - spacing * (state.availableNodeIds.size() - 1) * 0.5f;
        for (std::size_t index = 0; index < state.availableNodeIds.size(); ++index)
        {
            const std::string nodeId = state.availableNodeIds[index];
            auto item = MenuItemLabel::create(
                Label::createWithTTF("ENTER " + shortName(nodeId), FontPath, 11),
                [this, nodeId](Ref*) { selectNode(nodeId); });
            item->setPosition(startX + spacing * index, origin.y + 64);
            actionMenu->addChild(item);
        }
    }
    addChild(actionMenu);
}

void BattleResultScene::chooseReward(const std::string& offerId, const CardId& cardId)
{
    if (actionMenu) actionMenu->setEnabled(false);
    session->submitRewardChoice(offerId, cardId, nextRequestId());
}

void BattleResultScene::skipReward(const std::string& offerId)
{
    if (actionMenu) actionMenu->setEnabled(false);
    session->submitRewardChoice(offerId, std::nullopt, nextRequestId());
}

void BattleResultScene::selectNode(const std::string& nodeId)
{
    if (actionMenu) actionMenu->setEnabled(false);
    session->selectNode(nodeId, nextRequestId());
}

void BattleResultScene::enterNextBattle()
{
    if (transitioning || !network) return;
    transitioning = true;
    Scene* next = BattleScene::createContinuedScene(
        std::move(network), localPlayerId, hosting, std::move(coordinator));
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
