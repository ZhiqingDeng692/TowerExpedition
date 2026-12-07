#include "Scenes/BattleScene.h"

#include "Scenes/BattleResultScene.h"
#include "Scenes/ModeSelectScene.h"

#include <algorithm>
#include <cctype>
#include <new>
#include <utility>


USING_NS_CC;

namespace
{
constexpr const char* FontPath = "fonts/arial.ttf";
std::string lastBattleInitializationError;

MenuItemLabel* makeItem(
    const std::string& text,
    const ccMenuCallback& callback,
    float size = 14.0f
)
{
    auto label = Label::createWithTTF(text, FontPath, size);
    label->enableShadow(Color4B(0, 0, 0, 150), Size(1.0f, -1.0f));
    return MenuItemLabel::create(label, callback);
}

std::string battleCharacterId(const std::string& roomCharacterId)
{
    if (roomCharacterId == "ironclad" || roomCharacterId == "character_warrior")
        return "character_warrior";
    if (roomCharacterId == "silent" || roomCharacterId == "character_ranger")
        return "character_ranger";
    return roomCharacterId;
}

std::string shortCardName(const std::string& cardId)
{
    constexpr const char* prefix = "card_";
    return cardId.rfind(prefix, 0) == 0 ? cardId.substr(5) : cardId;
}

std::string readableContentName(const std::string& id)
{
    std::string result = id;
    for (const char* prefix : {"card_", "character_", "enemy_"})
    {
        const std::string prefixText(prefix);
        if (result.rfind(prefixText, 0) == 0)
        {
            result.erase(0, prefixText.size());
            break;
        }
    }
    bool capitalize = true;
    for (char& character : result)
    {
        if (character == '_')
        {
            character = ' ';
            capitalize = true;
        }
        else if (capitalize)
        {
            character = static_cast<char>(std::toupper(static_cast<unsigned char>(character)));
            capitalize = false;
        }
    }
    return result;
}

std::string targetText(TargetType target)
{
    switch (target)
    {
    case TargetType::Player: return "player";
    case TargetType::Enemy: return "enemy";
    case TargetType::None: return "automatic";
    }
    return "unknown";
}

std::string effectText(const EffectDefinition& effect)
{
    const std::string value = std::to_string(effect.getValue());
    switch (effect.getType())
    {
    case EffectType::Damage: return "Deal " + value + " damage";
    case EffectType::GainShield: return "Gain " + value + " Block";
    case EffectType::ApplyPoison: return "Apply " + value + " Poison";
    case EffectType::DrawCards: return "Draw " + value + (effect.getValue() == 1 ? " card" : " cards");
    case EffectType::GainEnergy: return "Gain " + value + " Energy";
    case EffectType::Heal: return "Heal " + value + " HP";
    }
    return "Unknown effect";
}

std::string cardDetails(const CardDefinition* definition, const std::string& fallbackId)
{
    if (definition == nullptr) return shortCardName(fallbackId) + " | Definition unavailable";
    std::string result = readableContentName(definition->getId()) + " | Cost " +
        std::to_string(definition->getCost()) + " | Target: " +
        targetText(definition->getTargetType()) + " | ";
    const auto& effects = definition->getEffects();
    for (std::size_t index = 0; index < effects.size(); ++index)
    {
        if (index > 0) result += "; ";
        result += effectText(effects[index]);
    }
    return result;
}

std::string intentText(const EnemyIntent& intent)
{
    switch (intent.getType())
    {
    case EnemyActionType::Attack: return "Attack " + std::to_string(intent.getValue());
    case EnemyActionType::Defend: return "Defend " + std::to_string(intent.getValue());
    case EnemyActionType::ApplyPoison: return "Poison " + std::to_string(intent.getValue());
    }
    return "Unknown";
}

std::string playerSummary(
    const std::string& prefix,
    const std::string& characterName,
    const PlayerState* player
)
{
    if (player == nullptr) return prefix + ": unavailable";
    return prefix + " [" + characterName + "]: " + player->getPlayerId() +
        "  HP " + std::to_string(player->getHp()) + "/" + std::to_string(player->getMaxHp()) +
        "  Block " + std::to_string(player->getShield()) +
        "  Energy " + std::to_string(player->getEnergy()) + "/" + std::to_string(player->getMaxEnergy());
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
        std::uint64_t nextCardInstanceId = 1;
        std::vector<PlayerState> players;
        players.reserve(room.players.size());
        for (const auto& roomPlayer : room.players)
            players.push_back(makeInitialPlayer(roomPlayer, nextCardInstanceId));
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
    std::uint64_t nextCardInstanceId = 1;
    std::vector<PlayerState> players;
    for (const auto& player : coordinator->players())
        players.push_back(makeNextBattlePlayer(player, nextCardInstanceId));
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
    const RoomPlayerSnapshot& roomPlayer,
    std::uint64_t& nextCardInstanceId
) const
{
    const std::string characterId = battleCharacterId(roomPlayer.characterId);
    const CharacterDefinition* character = content->findCharacter(characterId);
    if (character == nullptr)
    {
        return PlayerState(roomPlayer.playerId, characterId, 1, 1, 0, 0, 0, 0,
            {}, {}, {}, {}, {}, {});
    }

    std::vector<CardInstanceState> hand;
    std::vector<CardInstanceState> drawPile;
    const auto& deck = character->getStartingDeck();
    for (std::size_t index = 0; index < deck.size(); ++index)
    {
        CardInstanceState card(nextCardInstanceId++, deck[index]);
        if (index < 5) hand.push_back(card);
        else drawPile.push_back(card);
    }
    return PlayerState(roomPlayer.playerId, characterId,
        character->getMaxHp(), character->getMaxHp(), 0, 0,
        character->getMaxEnergy(), character->getMaxEnergy(),
        deck, {}, hand, drawPile, {}, {});
}

PlayerState BattleScene::makeNextBattlePlayer(
    const PlayerState& player,
    std::uint64_t& nextCardInstanceId
) const
{
    std::vector<CardInstanceState> hand;
    std::vector<CardInstanceState> drawPile;
    const auto& deck = player.getDeck();
    for (std::size_t index = 0; index < deck.size(); ++index)
    {
        CardInstanceState card(nextCardInstanceId++, deck[index]);
        if (index < 5) hand.push_back(card);
        else drawPile.push_back(card);
    }
    return PlayerState(player.getPlayerId(), player.getCharacterId(),
        player.getHp(), player.getMaxHp(), 0, 0,
        player.getMaxEnergy(), player.getMaxEnergy(), deck, player.getRelics(),
        hand, drawPile, {}, {});
}

void BattleScene::buildView()
{
    const Size size = Director::getInstance()->getVisibleSize();
    const Vec2 origin = Director::getInstance()->getVisibleOrigin();
    const float centerX = origin.x + size.width * 0.5f;

    addChild(LayerColor::create(Color4B(22, 24, 34, 255)));
    auto header = DrawNode::create();
    header->drawSolidRect(Vec2(origin.x, origin.y + size.height - 48),
        Vec2(origin.x + size.width, origin.y + size.height), Color4F(0.31f, 0.12f, 0.12f, 1));
    addChild(header);

    auto title = Label::createWithTTF("TOWER EXPEDITION - BATTLE", FontPath, 20);
    title->setPosition(centerX, origin.y + size.height - 24);
    addChild(title);

    turnLabel = Label::createWithTTF("Synchronizing battle...", FontPath, 12);
    turnLabel->setPosition(centerX, origin.y + size.height - 63);
    addChild(turnLabel);

    enemyLabel = Label::createWithTTF("Enemy: waiting for snapshot", FontPath, 14);
    enemyLabel->setTextColor(Color4B(245, 135, 120, 255));
    enemyLabel->setPosition(centerX, origin.y + size.height - 92);
    addChild(enemyLabel, 1);

    auto combatantPanels = DrawNode::create();
    combatantPanels->drawSolidRect(Vec2(origin.x + 8, origin.y + 139),
        Vec2(origin.x + size.width - 8, origin.y + 184), Color4F(0.08f, 0.16f, 0.22f, 0.88f));
    combatantPanels->drawSolidRect(Vec2(origin.x + 8, origin.y + size.height - 111),
        Vec2(origin.x + size.width - 8, origin.y + size.height - 75), Color4F(0.28f, 0.09f, 0.09f, 0.82f));
    addChild(combatantPanels, 0);

    auto localBadge = Label::createWithTTF("P1", FontPath, 10);
    auto allyBadge = Label::createWithTTF("P2", FontPath, 10);
    auto enemyBadge = Label::createWithTTF("ENEMY", FontPath, 9);
    localBadge->setTextColor(Color4B(100, 220, 255, 255));
    allyBadge->setTextColor(Color4B(130, 245, 175, 255));
    enemyBadge->setTextColor(Color4B(255, 150, 125, 255));
    localBadge->setPosition(origin.x + 24, origin.y + 172);
    allyBadge->setPosition(origin.x + 24, origin.y + 150);
    enemyBadge->setPosition(origin.x + 34, origin.y + size.height - 92);
    addChild(localBadge);
    addChild(allyBadge);
    addChild(enemyBadge);

    localLabel = Label::createWithTTF("You: waiting", FontPath, 12);
    allyLabel = Label::createWithTTF("Ally: waiting", FontPath, 12);
    localLabel->setAnchorPoint(Vec2(0, 0.5f));
    allyLabel->setAnchorPoint(Vec2(0, 0.5f));
    localLabel->setPosition(origin.x + 45, origin.y + 172);
    allyLabel->setPosition(origin.x + 45, origin.y + 150);
    addChild(localLabel);
    addChild(allyLabel);

    pilesLabel = Label::createWithTTF("", FontPath, 10);
    pilesLabel->setTextColor(Color4B(150, 175, 195, 255));
    pilesLabel->setPosition(centerX, origin.y + 128);
    addChild(pilesLabel);

    cardDetailsLabel = Label::createWithTTF(
        "Select a card to inspect its cost, target and effects.", FontPath, 9);
    cardDetailsLabel->setDimensions(size.width - 24, 28);
    cardDetailsLabel->setAlignment(TextHAlignment::CENTER, TextVAlignment::CENTER);
    cardDetailsLabel->setTextColor(Color4B(245, 215, 145, 255));
    cardDetailsLabel->setPosition(centerX, origin.y + 53);
    addChild(cardDetailsLabel);

    handRoot = Node::create();
    addChild(handRoot);

    localTargetItem = makeItem("TARGET: YOU",
        CC_CALLBACK_1(BattleScene::chooseLocalTarget, this), 10);
    allyTargetItem = makeItem("TARGET: ALLY",
        CC_CALLBACK_1(BattleScene::chooseAllyTarget, this), 10);
    enemyTargetItem = makeItem("TARGET: BANDIT",
        CC_CALLBACK_1(BattleScene::chooseEnemyTarget, this), 10);
    localTargetItem->setPosition(origin.x + size.width * 0.25f, origin.y + 109);
    allyTargetItem->setPosition(origin.x + size.width * 0.50f, origin.y + 109);
    enemyTargetItem->setPosition(origin.x + size.width * 0.76f, origin.y + 109);
    auto targetMenu = Menu::create(
        localTargetItem, allyTargetItem, enemyTargetItem, nullptr);
    targetMenu->setPosition(Vec2::ZERO);
    addChild(targetMenu);
    clearPendingTarget();

    endTurnItem = makeItem("END TURN", CC_CALLBACK_1(BattleScene::endTurn, this), 14);
    leaveItem = makeItem("LEAVE BATTLE", CC_CALLBACK_1(BattleScene::leaveBattle, this), 11);
    endTurnItem->setPosition(origin.x + size.width - 62, origin.y + 24);
    leaveItem->setPosition(origin.x + 55, origin.y + 24);
    auto menu = Menu::create(endTurnItem, leaveItem, nullptr);
    menu->setPosition(Vec2::ZERO);
    addChild(menu);
    endTurnItem->setEnabled(false);
    endTurnItem->setColor(Color3B(100, 100, 100));

    statusLabel = Label::createWithTTF(
        hosting ? "Battle started. Waiting for peer synchronization." : "Requesting host snapshot...",
        FontPath, 10);
    statusLabel->setDimensions(size.width - 150, 32);
    statusLabel->setAlignment(TextHAlignment::CENTER, TextVAlignment::CENTER);
    statusLabel->setPosition(centerX, origin.y + 16);
    addChild(statusLabel);

    renderState();
}

void BattleScene::update(float)
{
    if (!session) return;
    session->update();
    handleSessionEvents();
}

void BattleScene::handleSessionEvents()
{
    BattleSessionEvent event;
    while (session && session->pollEvent(event))
    {
        switch (event.type)
        {
        case BattleSessionEventType::Connected:
            setStatus("Battle connection active.", Color4B(110, 220, 165, 255));
            break;
        case BattleSessionEventType::SnapshotUpdated:
            clearPendingTarget();
            renderState();
            if (!interactionLocked)
                setStatus("Battle synchronized at state v" + std::to_string(event.stateVersion) + ".",
                    Color4B(110, 220, 165, 255));
            break;
        case BattleSessionEventType::ActionRejected:
            setStatus("Action rejected: " + event.detail, Color4B(240, 110, 105, 255));
            break;
        case BattleSessionEventType::StaleSnapshotIgnored:
            break;
        case BattleSessionEventType::PeerLeft:
            lockBattle("The other player left. Return to the mode menu.",
                Color4B(240, 155, 90, 255));
            break;
        case BattleSessionEventType::Disconnected:
            lockBattle("Battle connection closed. Return to the mode menu.",
                Color4B(240, 155, 90, 255));
            break;
        case BattleSessionEventType::Error:
            setStatus("Battle network error: " + event.detail, Color4B(240, 100, 100, 255));
            break;
        }
    }
}

void BattleScene::renderState()
{
    if (!session || !session->getSnapshotStore().getState()) return;
    const BattleState& state = *session->getSnapshotStore().getState();
    const PlayerState* local = nullptr;
    const PlayerState* ally = nullptr;
    for (const auto& player : state.getPlayers())
    {
        if (player.getPlayerId() == localPlayerId) local = &player;
        else
        {
            ally = &player;
            allyPlayerId = player.getPlayerId();
        }
    }

    turnLabel->setString("Round " + std::to_string(state.getRound()) +
        "  |  Active: " + (state.getActivePlayerId().empty() ? "none" : state.getActivePlayerId()) +
        "  |  state v" + std::to_string(session->getSnapshotStore().getLatestVersion()));
    const CharacterDefinition* localCharacter = local
        ? content->findCharacter(local->getCharacterId()) : nullptr;
    const CharacterDefinition* allyCharacter = ally
        ? content->findCharacter(ally->getCharacterId()) : nullptr;
    localLabel->setString(playerSummary("You",
        localCharacter ? readableContentName(localCharacter->getId()) : "Unknown", local));
    allyLabel->setString(playerSummary("Ally",
        allyCharacter ? readableContentName(allyCharacter->getId()) : "Unknown", ally));

    if (!state.getEnemies().empty())
    {
        const auto& enemy = state.getEnemies().front();
        enemyTargetId = enemy.getEnemyId();
        const EnemyDefinition* definition = content->findEnemy(enemy.getEnemyTypeId());
        enemyLabel->setString((definition ? readableContentName(definition->getId()) : "Enemy") +
            "  HP " + std::to_string(enemy.getHp()) + "/" +
            std::to_string(enemy.getMaxHp()) + "  Block " + std::to_string(enemy.getShield()) +
            "  Poison " + std::to_string(enemy.getPoison()) +
            "  Intent: " + intentText(enemy.getIntent()));
    }
    if (local != nullptr)
    {
        pilesLabel->setString("Draw " + std::to_string(local->getDrawPileCount()) +
            "  |  Discard " + std::to_string(local->getDiscardPileCount()) +
            "  |  Exhaust " + std::to_string(local->getExhaustPileCount()));
    }

    const bool canAct = !interactionLocked &&
        state.getPhase() == BattlePhase::PlayerTurn &&
        state.getActivePlayerId() == localPlayerId;
    endTurnItem->setEnabled(canAct);
    endTurnItem->setColor(canAct ? Color3B::WHITE : Color3B(100, 100, 100));
    rebuildHand(local, state);

    if (state.getPhase() == BattlePhase::Finished)
        prepareBattleResult(state);
}

void BattleScene::rebuildHand(const PlayerState* localPlayer, const BattleState& state)
{
    selectedCardItem = nullptr;
    handItems.clear();
    handRoot->removeAllChildren();
    if (localPlayer == nullptr) return;
    const bool canAct = !interactionLocked &&
        state.getPhase() == BattlePhase::PlayerTurn &&
        state.getActivePlayerId() == localPlayerId;
    const Size size = Director::getInstance()->getVisibleSize();
    const Vec2 origin = Director::getInstance()->getVisibleOrigin();
    const auto& hand = localPlayer->getHand();
    const float spacing = std::min(88.0f, (size.width - 30.0f) /
        static_cast<float>(std::max<std::size_t>(hand.size(), 1)));
    const float startX = origin.x + size.width * 0.5f - spacing * (hand.size() - 1) * 0.5f;

    auto menu = Menu::create();
    menu->setPosition(Vec2::ZERO);
    for (std::size_t i = 0; i < hand.size(); ++i)
    {
        const auto& card = hand[i];
        const CardDefinition* definition = content->findCard(card.getCardId());
        const TargetType targetType = definition ? definition->getTargetType() : TargetType::None;
        const int cost = definition ? definition->getCost() : 0;
        const std::string displayName = definition
            ? readableContentName(definition->getId()) : readableContentName(card.getCardId());
        auto item = makeItem(displayName + " [" + std::to_string(cost) + "]",
            [this, id = card.getInstanceId(), targetType](Ref*) { playCard(id, targetType); }, 10);
        item->setPosition(startX + spacing * i, origin.y + 83);
        item->setEnabled(canAct);
        item->setColor(canAct ? Color3B(235, 220, 175) : Color3B(100, 100, 100));
        menu->addChild(item);
        handItems.emplace(card.getInstanceId(), item);
    }
    handRoot->addChild(menu);
}

void BattleScene::showCardDetails(CardInstanceId cardInstanceId)
{
    if (!cardDetailsLabel || !session || !session->getSnapshotStore().getState()) return;
    const BattleState& state = *session->getSnapshotStore().getState();
    for (const auto& player : state.getPlayers())
    {
        if (player.getPlayerId() != localPlayerId) continue;
        for (const auto& card : player.getHand())
        {
            if (card.getInstanceId() != cardInstanceId) continue;
            cardDetailsLabel->setString(cardDetails(content->findCard(card.getCardId()), card.getCardId()));
            return;
        }
    }
}

void BattleScene::animateCardSelection(CardInstanceId cardInstanceId, bool persistent)
{
    resetCardSelectionVisual();
    const auto found = handItems.find(cardInstanceId);
    if (found == handItems.end()) return;
    selectedCardItem = found->second;
    selectedCardItem->runAction(persistent
        ? static_cast<Action*>(RepeatForever::create(Sequence::create(
            ScaleTo::create(0.22f, 1.13f), ScaleTo::create(0.22f, 1.04f), nullptr)))
        : static_cast<Action*>(Sequence::create(
            ScaleTo::create(0.08f, 0.92f), ScaleTo::create(0.10f, 1.12f),
            ScaleTo::create(0.10f, 1.0f), nullptr)));
}

void BattleScene::resetCardSelectionVisual()
{
    if (!selectedCardItem) return;
    selectedCardItem->stopAllActions();
    selectedCardItem->setScale(1.0f);
    selectedCardItem = nullptr;
}

void BattleScene::playCard(CardInstanceId cardInstanceId, TargetType targetType)
{
    if (interactionLocked || !session || !session->getSnapshotStore().getState()) return;
    showCardDetails(cardInstanceId);
    if (targetType != TargetType::None)
    {
        if (pendingCardInstanceId == cardInstanceId)
        {
            clearPendingTarget();
            setStatus("Card selection cancelled.", Color4B(190, 205, 220, 255));
            return;
        }
        pendingCardInstanceId = cardInstanceId;
        pendingTargetType = targetType;
        animateCardSelection(cardInstanceId, true);
        const bool choosePlayer = targetType == TargetType::Player;
        localTargetItem->setEnabled(choosePlayer);
        allyTargetItem->setEnabled(choosePlayer && !allyPlayerId.empty());
        enemyTargetItem->setEnabled(targetType == TargetType::Enemy && !enemyTargetId.empty());
        localTargetItem->setColor(choosePlayer ? Color3B(120, 220, 255) : Color3B(90, 90, 90));
        allyTargetItem->setColor(choosePlayer && !allyPlayerId.empty()
            ? Color3B(120, 220, 255) : Color3B(90, 90, 90));
        enemyTargetItem->setColor(targetType == TargetType::Enemy && !enemyTargetId.empty()
            ? Color3B(255, 145, 125) : Color3B(90, 90, 90));
        setStatus(choosePlayer
            ? "Choose YOU or ALLY as this card's target."
            : "Choose BANDIT as this card's target.",
            Color4B(245, 205, 110, 255));
        return;
    }

    BattleAction action;
    action.type = BattleActionType::PlayCard;
    action.cardInstanceId = cardInstanceId;
    action.target = TargetRef();
    animateCardSelection(cardInstanceId, false);
    session->submitAction(action, nextRequestId());
}

void BattleScene::chooseLocalTarget(Ref*)
{
    submitPendingTarget(TargetType::Player, localPlayerId);
}

void BattleScene::chooseAllyTarget(Ref*)
{
    submitPendingTarget(TargetType::Player, allyPlayerId);
}

void BattleScene::chooseEnemyTarget(Ref*)
{
    submitPendingTarget(TargetType::Enemy, enemyTargetId);
}

void BattleScene::submitPendingTarget(TargetType type, const std::string& targetId)
{
    if (pendingCardInstanceId == 0 || pendingTargetType != type || targetId.empty() ||
        interactionLocked || !session)
        return;

    BattleAction action;
    action.type = BattleActionType::PlayCard;
    action.cardInstanceId = pendingCardInstanceId;
    action.target = TargetRef(type, targetId);
    clearPendingTarget();
    session->submitAction(action, nextRequestId());
}

void BattleScene::clearPendingTarget()
{
    resetCardSelectionVisual();
    pendingCardInstanceId = 0;
    pendingTargetType = TargetType::None;
    if (localTargetItem)
    {
        localTargetItem->setEnabled(false);
        allyTargetItem->setEnabled(false);
        enemyTargetItem->setEnabled(false);
        localTargetItem->setColor(Color3B(90, 90, 90));
        allyTargetItem->setColor(Color3B(90, 90, 90));
        enemyTargetItem->setColor(Color3B(90, 90, 90));
    }
}

void BattleScene::prepareBattleResult(const BattleState& state)
{
    if (finalBattleState) return;
    finalBattleState = state;
    if (hosting && coordinator && engine)
    {
        const auto progress = coordinator->finishBattle(engine->getState());
        if (!progress.accepted)
            setStatus("Adventure progress error: " + progress.message,
                Color4B(240, 100, 100, 255));
    }
    const bool victory = state.getResult() == BattleResultType::Victory;
    lockBattle(
        victory ? "VICTORY - open the battle results."
                : "DEFEAT - open the battle results.",
        victory ? Color4B(120, 235, 155, 255)
                : Color4B(240, 100, 100, 255));
    if (leaveItem) leaveItem->setString("VIEW RESULTS");
}

void BattleScene::lockBattle(const std::string& reason, const Color4B& color)
{
    interactionLocked = true;
    clearPendingTarget();
    if (endTurnItem)
    {
        endTurnItem->setEnabled(false);
        endTurnItem->setColor(Color3B(100, 100, 100));
    }
    if (leaveItem) leaveItem->setString("RETURN TO MENU");
    if (handRoot)
    {
        for (auto child : handRoot->getChildren())
        {
            auto menu = dynamic_cast<Menu*>(child);
            if (menu) menu->setEnabled(false);
        }
    }
    setStatus(reason, color);
}

void BattleScene::endTurn(Ref*)
{
    if (interactionLocked || !session) return;
    BattleAction action;
    action.type = BattleActionType::EndTurn;
    session->submitAction(action, nextRequestId());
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

void BattleScene::setStatus(const std::string& text, const Color4B& color)
{
    if (!statusLabel) return;
    statusLabel->setString(text);
    statusLabel->setTextColor(color);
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
