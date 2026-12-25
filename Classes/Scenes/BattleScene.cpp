#include "Scenes/BattleScene.h"

#include "Scenes/BattleResultScene.h"
#include "Scenes/ModeSelectScene.h"

#include <algorithm>
#include <new>
#include <utility>


USING_NS_CC;

namespace
{
std::string lastBattleInitializationError;

std::string battleCharacterId(const std::string& roomCharacterId)
{
    if (roomCharacterId == "ironclad" || roomCharacterId == "character_warrior")
        return "character_warrior";
    if (roomCharacterId == "silent" || roomCharacterId == "character_ranger")
        return "character_ranger";
    return roomCharacterId;
}

}

Scene* BattleScene::createScene(
    std::unique_ptr<NetworkManager> network,
    const RoomSnapshot& room,
    const std::string& localPlayerId,
    bool hosting
)
{
    lastBattleInitializationError.clear();
    auto scene = new (std::nothrow) BattleScene();
    if (scene != nullptr && scene->initWithContext(
        std::move(network), room, localPlayerId, hosting))
    {
        scene->autorelease();
        return scene;
    }
    CC_SAFE_DELETE(scene);
    return nullptr;
}

Scene* BattleScene::createContinuedScene(
    std::unique_ptr<NetworkManager> network,
    const std::string& localPlayerId,
    bool hosting,
    std::unique_ptr<tower::adventure::MultiplayerRunCoordinator> coordinator
)
{
    lastBattleInitializationError.clear();
    auto scene = new (std::nothrow) BattleScene();
    if (scene != nullptr && scene->initWithRunContext(
        std::move(network), localPlayerId, hosting, std::move(coordinator)))
    {
        scene->autorelease();
        return scene;
    }
    CC_SAFE_DELETE(scene);
    return nullptr;
}

bool BattleScene::initWithContext(
    std::unique_ptr<NetworkManager> transferredNetwork,
    const RoomSnapshot& room,
    const std::string& playerId,
    bool isHosting
)
{
    if (!Scene::init())
    {
        lastBattleInitializationError = "Cocos scene initialization failed.";
        return false;
    }
    if (!transferredNetwork || playerId.empty() || room.players.size() != 2)
    {
        lastBattleInitializationError = "Battle requires a network connection, local player ID and two room players.";
        return false;
    }

    network = std::move(transferredNetwork);
    localPlayerId = playerId;
    hosting = isHosting;
    content = std::make_shared<GameContentProvider>();

    if (hosting)
    {
        std::vector<PlayerState> players;
        players.reserve(room.players.size());
        for (const auto& roomPlayer : room.players)
            players.push_back(makeInitialPlayer(roomPlayer));
        coordinator = std::make_unique<tower::adventure::MultiplayerRunCoordinator>(
            players, content);
        if (!startAuthoritativeBattle()) return false;
        const auto remote = std::find_if(room.players.begin(), room.players.end(),
            [this](const RoomPlayerSnapshot& player) { return player.playerId != localPlayerId; });
        if (remote == room.players.end())
        {
            lastBattleInitializationError = "The remote room player could not be identified.";
            return false;
        }
        protocol = std::make_unique<BattleProtocolHandler>(
            *engine, localPlayerId, remote->playerId, 1);
        session = std::make_unique<BattleSessionController>(*network, *protocol);
    }
    else
    {
        session = std::make_unique<BattleSessionController>(*network, localPlayerId);
    }

    buildView();
    scheduleUpdate();
    return true;
}

bool BattleScene::initWithRunContext(
    std::unique_ptr<NetworkManager> transferredNetwork,
    const std::string& playerId,
    bool isHosting,
    std::unique_ptr<tower::adventure::MultiplayerRunCoordinator> transferredCoordinator
)
{
    if (!Scene::init() || !transferredNetwork || playerId.empty() ||
        (isHosting && !transferredCoordinator))
        return false;
    network = std::move(transferredNetwork);
    localPlayerId = playerId;
    hosting = isHosting;
    content = std::make_shared<GameContentProvider>();
    coordinator = std::move(transferredCoordinator);
    if (hosting)
    {
        if (!startAuthoritativeBattle()) return false;
        const auto players = coordinator->players();
        const auto remote = std::find_if(players.begin(), players.end(),
            [this](const PlayerState& player) { return player.getPlayerId() != localPlayerId; });
        if (remote == players.end()) return false;
        protocol = std::make_unique<BattleProtocolHandler>(
            *engine, localPlayerId, remote->getPlayerId(), 1);
        session = std::make_unique<BattleSessionController>(*network, *protocol);
    }
    else session = std::make_unique<BattleSessionController>(*network, localPlayerId);
    buildView();
    scheduleUpdate();
    return true;
}

bool BattleScene::startAuthoritativeBattle()
{
    if (!coordinator || !coordinator->currentBattleConfig())
    {
        lastBattleInitializationError = "The shared adventure has no current battle configuration.";
        return false;
    }
    engine = std::make_unique<BattleEngine>(*content);
    std::vector<PlayerState> players;
    for (const auto& player : coordinator->players())
        players.push_back(makeNextBattlePlayer(player));
    const auto result = engine->startBattle(*coordinator->currentBattleConfig(), players);
    if (!result.isSuccess())
        lastBattleInitializationError = "Battle engine rejected the opening state: " + result.getMessage();
    return result.isSuccess();
}

const std::string& BattleScene::getLastInitializationError()
{
    return lastBattleInitializationError;
}

PlayerState BattleScene::makeInitialPlayer(
    const RoomPlayerSnapshot& roomPlayer
) const
{
    const std::string characterId = battleCharacterId(roomPlayer.characterId);
    const CharacterDefinition* character = content->findCharacter(characterId);
    if (character == nullptr)
    {
        return PlayerState(roomPlayer.playerId, characterId, 1, 1, 0, 0, 0, 0,
            {}, {}, {}, {}, {}, {});
    }

    const auto& deck = character->getStartingDeck();
    return PlayerState(roomPlayer.playerId, characterId,
        character->getMaxHp(), character->getMaxHp(), 0, 0,
        character->getMaxEnergy(), character->getMaxEnergy(),
        deck, {roomPlayer.starter}, {}, {}, {}, {});
}

PlayerState BattleScene::makeNextBattlePlayer(
    const PlayerState& player
) const
{
    const auto& deck = player.getDeck();
    return PlayerState(player.getPlayerId(), player.getCharacterId(),
        player.getHp(), player.getMaxHp(), 0, 0,
        player.getMaxEnergy(), player.getMaxEnergy(), deck, player.getRelics(),
        {}, {}, {}, {});
}

void BattleScene::buildView()
{
    board = BattleBoard::create();
    addChild(board);
    board->multiplayer = true;
    board->title = u8"尖塔远征  /  山道要塞";
    board->encounter = u8"双人冒险";
    board->onLeave = [this]() { leaveBattle(nullptr); };
    board->onAction = [this](const tower::prototype::BattleAction& input) {
        if (pendingAction || interactionLocked || leaving || !session) return;
        BattleAction action;
        action.type = input.type == tower::prototype::ActionType::EndTurn
            ? BattleActionType::EndTurn : BattleActionType::PlayCard;
        action.cardInstanceId = input.cardInstanceId;
        action.target = input.target;
        pendingAction = session->submitAction(action, nextRequestId());
        if (pendingAction && !hosting) renderState(u8"正在同步行动…");
    };
    renderState();
}

void BattleScene::update(float)
{
    if (!session || leaving) return;
    session->update();
    handleSessionEvents();
}

void BattleScene::handleSessionEvents()
{
    BattleSessionEvent event;
    while (session->pollEvent(event))
    {
        switch (event.type)
        {
        case BattleSessionEventType::SnapshotUpdated:
            pendingAction = false;
            renderState();
            break;
        case BattleSessionEventType::ActionRejected:
        case BattleSessionEventType::Error:
            pendingAction = false;
            renderState(u8"操作失败 · " + event.detail, true);
            break;
        case BattleSessionEventType::PeerLeft:
        case BattleSessionEventType::Disconnected:
            interactionLocked = true;
            pendingAction = false;
            renderState(u8"队友已离开或连接已断开，请返回模式选择。", true);
            break;
        case BattleSessionEventType::Connected:
        case BattleSessionEventType::StaleSnapshotIgnored:
            break;
        }
    }
}

void BattleScene::renderState(const std::string& message, bool error)
{
    const auto& snapshot = session->getSnapshotStore().getState();
    tower::prototype::BattleViewState view;
    std::string status = message;
    if (snapshot)
    {
        view = tower::prototype::makeBattleView(*snapshot, *content, localPlayerId);
        board->subtitle = u8"你 · " + localPlayerId + u8"      队友 · " + view.ally.id;
        if (view.finished && !finalBattleState)
        {
            finalBattleState = *snapshot;
            interactionLocked = true;
            if (hosting && coordinator && engine)
            {
                const auto progress = coordinator->finishBattle(engine->getState());
                if (!progress.accepted)
                {
                    status = u8"冒险进度更新失败 · " + progress.message;
                    error = true;
                }
            }
        }
        if (status.empty())
            status = view.finished ? (view.victory ? u8"战斗胜利！点击右上角查看结算。" : u8"战斗失败，点击右上角查看结算。")
                : view.localTurn ? u8"轮到你了，请选择手牌。" : u8"队友正在行动，请等待回合切换。";
    }
    else if (status.empty()) status = u8"正在同步战斗…";
    board->leaveText = finalBattleState ? u8"查看结算" : interactionLocked ? u8"返回菜单" : u8"离开战斗";
    if (interactionLocked) view.localTurn = false;
    board->display(view, status, error, pendingAction);
}

void BattleScene::leaveBattle(Ref*)
{
    if (leaving) return;
    leaving = true;
    Scene* destination = nullptr;
    if (finalBattleState)
    {
        destination = BattleResultScene::createScene(
            *finalBattleState, std::move(network), localPlayerId, hosting,
            std::move(coordinator));
    }
    else
    {
        if (session && network && network->getState() == ConnectionState::Connected)
            session->notifyLeaving(nextRequestId());
        if (network) network->stop();
        destination = ModeSelectScene::createScene();
    }
    Director::getInstance()->replaceScene(TransitionFade::create(0.2f, destination));
}

std::uint64_t BattleScene::nextRequestId() { return requestCounter++; }

void BattleScene::onExit()
{
    if (network) network->stop();
    session.reset();
    protocol.reset();
    engine.reset();
    coordinator.reset();
    content.reset();
    network.reset();
    Scene::onExit();
}
