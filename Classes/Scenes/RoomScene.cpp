#include "Scenes/RoomScene.h"

#include "Scenes/ModeSelectScene.h"
#include "Scenes/BattleScene.h"
#include "ui/UIScale9Sprite.h"

#include <algorithm>
#include <exception>


USING_NS_CC;

namespace
{
constexpr const char* FontPath = "fonts/arial.ttf";
constexpr std::uint16_t DefaultPort = 34567;

MenuItemLabel* makeItem(
    const std::string& text,
    const ccMenuCallback& callback,
    float fontSize = 15.0f
)
{
    auto label = Label::createWithTTF(text, FontPath, fontSize);
    label->enableShadow(Color4B(0, 0, 0, 150), Size(1.0f, -1.0f));
    return MenuItemLabel::create(label, callback);
}

void setItemEnabled(MenuItemLabel* item, bool enabled)
{
    item->setEnabled(enabled);
    item->setColor(enabled ? Color3B::WHITE : Color3B(95, 105, 115));
}

std::string playerLine(const std::string& prefix, const RoomPlayerSnapshot* player)
{
    if (player == nullptr)
    {
        return prefix + ": waiting...";
    }
    const std::string character = player->characterId.empty()
        ? "no character"
        : player->characterId;
    return prefix + ": " + player->playerId + " | " + character +
        (player->ready ? " | READY" : " | not ready");
}
}

Scene* RoomScene::createScene()
{
    return RoomScene::create();
}

bool RoomScene::init()
{
    if (!Scene::init())
    {
        return false;
    }

    const Size size = Director::getInstance()->getVisibleSize();
    const Vec2 origin = Director::getInstance()->getVisibleOrigin();

    addChild(LayerColor::create(Color4B(16, 25, 38, 255)));
    auto header = DrawNode::create();
    header->drawSolidRect(
        Vec2(origin.x, origin.y + size.height - 54.0f),
        Vec2(origin.x + size.width, origin.y + size.height),
        Color4F(0.08f, 0.22f, 0.35f, 1.0f)
    );
    addChild(header);

    auto title = Label::createWithTTF("MULTIPLAYER ROOM", FontPath, 23);
    title->setPosition(origin.x + size.width * 0.5f, origin.y + size.height - 27.0f);
    addChild(title);

    setupRoot = Node::create();
    roomRoot = Node::create();
    addChild(setupRoot);
    addChild(roomRoot);
    buildSetupView();
    buildRoomView();
    showSetup(true);
    scheduleUpdate();
    return true;
}

void RoomScene::buildSetupView()
{
    const Size size = Director::getInstance()->getVisibleSize();
    const Vec2 origin = Director::getInstance()->getVisibleOrigin();
    const float labelX = origin.x + 72.0f;
    const float inputX = origin.x + size.width * 0.61f;

    const struct Field
    {
        const char* label;
        float y;
    } fields[] = {
        {"Player ID", origin.y + 225.0f},
        {"Host IPv4", origin.y + 180.0f},
        {"Port", origin.y + 135.0f}
    };
    for (const auto& field : fields)
    {
        auto label = Label::createWithTTF(field.label, FontPath, 14);
        label->setAnchorPoint(Vec2(0.0f, 0.5f));
        label->setPosition(labelX, field.y);
        setupRoot->addChild(label);
    }

    playerIdInput = createInput(
        setupRoot,
        Vec2(inputX, fields[0].y),
        Size(205.0f, 30.0f),
        "player_1",
        "stable player ID",
        ui::EditBox::InputMode::SINGLE_LINE
    );
    hostIpInput = createInput(
        setupRoot,
        Vec2(inputX, fields[1].y),
        Size(205.0f, 30.0f),
        "127.0.0.1",
        "host IPv4",
        ui::EditBox::InputMode::SINGLE_LINE
    );
    portInput = createInput(
        setupRoot,
        Vec2(inputX, fields[2].y),
        Size(205.0f, 30.0f),
        std::to_string(DefaultPort),
        "1-65535",
        ui::EditBox::InputMode::NUMERIC
    );

    auto host = makeItem("HOST ROOM", CC_CALLBACK_1(RoomScene::hostRoom, this), 17);
    auto join = makeItem("JOIN ROOM", CC_CALLBACK_1(RoomScene::joinRoom, this), 17);
    auto back = makeItem("BACK", CC_CALLBACK_1(RoomScene::goBack, this), 14);
    host->setPosition(origin.x + size.width * 0.34f, origin.y + 82.0f);
    join->setPosition(origin.x + size.width * 0.68f, origin.y + 82.0f);
    back->setPosition(origin.x + size.width * 0.5f, origin.y + 22.0f);
    auto menu = Menu::create(host, join, back, nullptr);
    menu->setPosition(Vec2::ZERO);
    setupRoot->addChild(menu);

    auto hint = Label::createWithTTF(
        "Use 127.0.0.1 for two windows on this PC",
        FontPath,
        11
    );
    hint->setTextColor(Color4B(130, 155, 175, 255));
    hint->setPosition(origin.x + size.width * 0.5f, origin.y + 108.0f);
    setupRoot->addChild(hint);

    setupStatusLabel = Label::createWithTTF("", FontPath, 11);
    setupStatusLabel->setDimensions(size.width - 30.0f, 25.0f);
    setupStatusLabel->setAlignment(
        TextHAlignment::CENTER,
        TextVAlignment::CENTER
    );
    setupStatusLabel->setTextColor(Color4B(235, 100, 100, 255));
    setupStatusLabel->setPosition(
        origin.x + size.width * 0.5f,
        origin.y + 51.0f
    );
    setupRoot->addChild(setupStatusLabel);
}

void RoomScene::buildRoomView()
{
    const Size size = Director::getInstance()->getVisibleSize();
    const Vec2 origin = Director::getInstance()->getVisibleOrigin();
    const float centerX = origin.x + size.width * 0.5f;

    statusLabel = Label::createWithTTF("", FontPath, 12);
    statusLabel->setDimensions(size.width - 30.0f, 36.0f);
    statusLabel->setAlignment(TextHAlignment::CENTER, TextVAlignment::CENTER);
    statusLabel->setPosition(centerX, origin.y + size.height - 78.0f);
    roomRoot->addChild(statusLabel);

    phaseLabel = Label::createWithTTF("WAITING", FontPath, 13);
    phaseLabel->setTextColor(Color4B(100, 200, 235, 255));
    phaseLabel->setPosition(centerX, origin.y + size.height - 105.0f);
    roomRoot->addChild(phaseLabel);

    hostPlayerLabel = Label::createWithTTF("Host: waiting...", FontPath, 13);
    guestPlayerLabel = Label::createWithTTF("Guest: waiting...", FontPath, 13);
    hostPlayerLabel->setAnchorPoint(Vec2(0.0f, 0.5f));
    guestPlayerLabel->setAnchorPoint(Vec2(0.0f, 0.5f));
    hostPlayerLabel->setPosition(origin.x + 30.0f, origin.y + 180.0f);
    guestPlayerLabel->setPosition(origin.x + 30.0f, origin.y + 153.0f);
    roomRoot->addChild(hostPlayerLabel);
    roomRoot->addChild(guestPlayerLabel);

    ironcladItem = makeItem(
        "WARRIOR",
        CC_CALLBACK_1(RoomScene::selectIronclad, this),
        14
    );
    silentItem = makeItem(
        "RANGER",
        CC_CALLBACK_1(RoomScene::selectSilent, this),
        14
    );
    readyItem = makeItem(
        "READY",
        CC_CALLBACK_1(RoomScene::toggleReady, this),
        15
    );
    startItem = makeItem(
        "START GAME",
        CC_CALLBACK_1(RoomScene::startGame, this),
        15
    );
    auto leave = makeItem("LEAVE", CC_CALLBACK_1(RoomScene::leaveRoom, this), 13);

    ironcladItem->setPosition(origin.x + size.width * 0.32f, origin.y + 112.0f);
    silentItem->setPosition(origin.x + size.width * 0.68f, origin.y + 112.0f);
    readyItem->setPosition(origin.x + size.width * 0.32f, origin.y + 72.0f);
    startItem->setPosition(origin.x + size.width * 0.68f, origin.y + 72.0f);
    leave->setPosition(centerX, origin.y + 31.0f);

    auto menu = Menu::create(
        ironcladItem,
        silentItem,
        readyItem,
        startItem,
        leave,
        nullptr
    );
    menu->setPosition(Vec2::ZERO);
    roomRoot->addChild(menu);

    setItemEnabled(ironcladItem, false);
    setItemEnabled(silentItem, false);
    setItemEnabled(readyItem, false);
    setItemEnabled(startItem, false);
}

ui::EditBox* RoomScene::createInput(
    Node* parent,
    const Vec2& position,
    const Size& size,
    const std::string& value,
    const std::string& placeholder,
    ui::EditBox::InputMode mode
)
{
    auto panel = DrawNode::create();
    panel->drawSolidRect(
        Vec2(position.x - size.width * 0.5f, position.y - size.height * 0.5f),
        Vec2(position.x + size.width * 0.5f, position.y + size.height * 0.5f),
        Color4F(0.12f, 0.18f, 0.25f, 1.0f)
    );
    parent->addChild(panel);

    auto edit = ui::EditBox::create(size, ui::Scale9Sprite::create());
    edit->setPosition(position);
    edit->setFontName(FontPath);
    edit->setFontSize(14);
    edit->setFontColor(Color3B::WHITE);
    edit->setPlaceholderFontName(FontPath);
    edit->setPlaceholderFontSize(13);
    edit->setPlaceHolder(placeholder.c_str());
    edit->setText(value.c_str());
    edit->setInputMode(mode);
    edit->setInputFlag(ui::EditBox::InputFlag::SENSITIVE);
    parent->addChild(edit);
    return edit;
}

void RoomScene::hostRoom(Ref*)
{
    std::string playerId;
    std::uint16_t port = 0;
    if (!readSetup(playerId, port))
    {
        return;
    }
    setupStatusLabel->setString("");

    stopNetwork();
    activePlayerId = playerId;
    hosting = true;
    joinSent = false;
    leaving = false;
    network = std::make_unique<NetworkManager>();
    roomManager = std::make_unique<RoomManager>(
        activePlayerId,
        std::vector<std::string>{"character_warrior", "character_ranger"}
    );
    protocolHandler = std::make_unique<RoomProtocolHandler>(
        *roomManager,
        activePlayerId
    );
    session = std::make_unique<RoomSessionController>(
        *network,
        *protocolHandler
    );

    if (!network->startHost(port))
    {
        setupStatusLabel->setString("Could not start the host worker.");
        stopNetwork();
        return;
    }

    showSetup(false);
    hostPlayerLabel->setString("Host: " + activePlayerId + " | no character | not ready");
    guestPlayerLabel->setString("Guest: waiting...");
    setStatus("Starting host...", Color4B(245, 200, 105, 255));
    setItemEnabled(ironcladItem, true);
    setItemEnabled(silentItem, true);
    setItemEnabled(readyItem, false);
    setItemEnabled(startItem, false);
}

void RoomScene::joinRoom(Ref*)
{
    std::string playerId;
    std::uint16_t port = 0;
    if (!readSetup(playerId, port))
    {
        return;
    }
    setupStatusLabel->setString("");
    const std::string address = hostIpInput->getText();
    if (address.empty())
    {
        setupStatusLabel->setString("Host IPv4 must not be empty.");
        return;
    }

    stopNetwork();
    activePlayerId = playerId;
    hosting = false;
    joinSent = false;
    leaving = false;
    network = std::make_unique<NetworkManager>();
    session = std::make_unique<RoomSessionController>(*network, activePlayerId);
    if (!network->connectToHost(address, port, 4000))
    {
        setupStatusLabel->setString("Could not start the connection worker.");
        stopNetwork();
        return;
    }

    showSetup(false);
    hostPlayerLabel->setString("Host: connecting...");
    guestPlayerLabel->setString("Guest: " + activePlayerId);
    setStatus("Connecting to " + address + "...", Color4B(245, 200, 105, 255));
}

void RoomScene::selectIronclad(Ref*)
{
    if (session)
    {
        session->submitCommand(
            NetworkMessageType::SelectCharacter,
            "character_warrior",
            nextRequestId()
        );
    }
}

void RoomScene::selectSilent(Ref*)
{
    if (session)
    {
        session->submitCommand(
            NetworkMessageType::SelectCharacter,
            "character_ranger",
            nextRequestId()
        );
    }
}

void RoomScene::toggleReady(Ref*)
{
    if (!session || !session->getCurrentRoom().has_value())
    {
        return;
    }
    const auto& players = session->getCurrentRoom()->players;
    const auto local = std::find_if(
        players.begin(),
        players.end(),
        [this](const RoomPlayerSnapshot& player) {
            return player.playerId == activePlayerId;
        }
    );
    if (local == players.end())
    {
        return;
    }
    session->submitCommand(
        local->ready ? NetworkMessageType::CancelReady : NetworkMessageType::Ready,
        "",
        nextRequestId()
    );
}

void RoomScene::startGame(Ref*)
{
    if (session)
    {
        session->submitCommand(
            NetworkMessageType::StartGame,
            "",
            nextRequestId()
        );
    }
}

void RoomScene::leaveRoom(Ref*)
{
    if (leaving)
    {
        return;
    }
    leaving = true;
    if (session && network && network->getState() == ConnectionState::Connected)
    {
        session->submitCommand(
            NetworkMessageType::Disconnect,
            "",
            nextRequestId()
        );
    }
    goBack(nullptr);
}

void RoomScene::goBack(Ref*)
{
    stopNetwork();
    Director::getInstance()->replaceScene(
        TransitionFade::create(0.2f, ModeSelectScene::createScene())
    );
}

void RoomScene::update(float)
{
    if (!session || enteringBattle)
    {
        return;
    }
    session->update();
    handleSessionEvents();
}

void RoomScene::handleSessionEvents()
{
    RoomSessionEvent event;
    while (session && session->pollEvent(event))
    {
        switch (event.type)
        {
        case RoomSessionEventType::Listening:
            setStatus("Hosting on port " + event.detail, Color4B(100, 220, 160, 255));
            break;
        case RoomSessionEventType::Connected:
            if (hosting)
            {
                setStatus("Client connected. Waiting for join request...", Color4B(100, 220, 160, 255));
            }
            else if (!joinSent)
            {
                joinSent = session->submitCommand(
                    NetworkMessageType::JoinRoom,
                    "",
                    nextRequestId()
                );
                setStatus("Connected. Joining room...", Color4B(100, 220, 160, 255));
            }
            break;
        case RoomSessionEventType::RoomStateUpdated:
            refreshRoomView();
            break;
        case RoomSessionEventType::CommandRejected:
            setStatus("Request rejected: " + event.detail, Color4B(235, 110, 110, 255));
            break;
        case RoomSessionEventType::StaleStateIgnored:
            break;
        case RoomSessionEventType::Disconnected:
            setStatus("Peer disconnected.", Color4B(235, 145, 90, 255));
            refreshRoomView();
            break;
        case RoomSessionEventType::Error:
            setStatus("Network error: " + event.detail, Color4B(235, 100, 100, 255));
            break;
        }
    }
}

void RoomScene::refreshRoomView()
{
    if (!session || !session->getCurrentRoom().has_value())
    {
        return;
    }
    const RoomSnapshot& room = *session->getCurrentRoom();
    const RoomPlayerSnapshot* host = nullptr;
    const RoomPlayerSnapshot* guest = nullptr;
    const RoomPlayerSnapshot* local = nullptr;
    for (const auto& player : room.players)
    {
        if (player.host)
        {
            host = &player;
        }
        else
        {
            guest = &player;
        }
        if (player.playerId == activePlayerId)
        {
            local = &player;
        }
    }

    hostPlayerLabel->setString(playerLine("Host", host));
    guestPlayerLabel->setString(playerLine("Guest", guest));

    if (room.phase == RoomPhase::Waiting)
    {
        phaseLabel->setString("WAITING  |  state v" + std::to_string(room.version));
        setStatus("Choose a character and ready up.", Color4B(150, 205, 230, 255));
    }
    else if (room.phase == RoomPhase::InGame)
    {
        phaseLabel->setString("IN GAME  |  state v" + std::to_string(room.version));
        setStatus(
            "Room start accepted. Entering battle...",
            Color4B(100, 220, 160, 255)
        );
        enterBattle(room);
        return;
    }
    else
    {
        phaseLabel->setString("CLOSED");
        setStatus("The room has been closed.", Color4B(235, 145, 90, 255));
    }

    const bool waiting = room.phase == RoomPhase::Waiting;
    const bool hasLocalCharacter = local != nullptr && !local->characterId.empty();
    setItemEnabled(ironcladItem, waiting && local != nullptr);
    setItemEnabled(silentItem, waiting && local != nullptr);
    setItemEnabled(readyItem, waiting && hasLocalCharacter);
    readyItem->setString(local != nullptr && local->ready ? "CANCEL READY" : "READY");

    const bool canStart = hosting && waiting && room.players.size() == 2 &&
        std::all_of(
            room.players.begin(),
            room.players.end(),
            [](const RoomPlayerSnapshot& player) {
                return player.ready && !player.characterId.empty();
            }
        );
    setItemEnabled(startItem, canStart);
}

void RoomScene::enterBattle(const RoomSnapshot& room)
{
    if (enteringBattle || !network) return;
    enteringBattle = true;

    // room normally aliases RoomSessionController::currentRoom. Preserve it
    // before destroying the session that owns the snapshot.
    const RoomSnapshot battleRoom = room;

    // Stop the room layer from consuming packets, but keep the established
    // NetworkManager alive and transfer it to the battle scene.
    session.reset();
    protocolHandler.reset();
    roomManager.reset();
    Scene* battle = BattleScene::createScene(
        std::move(network), battleRoom, activePlayerId, hosting);
    if (battle == nullptr)
    {
        enteringBattle = false;
        const std::string& detail = BattleScene::getLastInitializationError();
        setStatus(detail.empty() ? "Could not initialize the battle scene."
            : "Battle initialization failed: " + detail,
            Color4B(235, 100, 100, 255));
        return;
    }
    Director::getInstance()->replaceScene(TransitionFade::create(0.25f, battle));
}

void RoomScene::showSetup(bool visible)
{
    setupRoot->setVisible(visible);
    roomRoot->setVisible(!visible);
}

void RoomScene::setStatus(const std::string& text, const Color4B& color)
{
    if (statusLabel == nullptr)
    {
        return;
    }
    statusLabel->setString(text);
    statusLabel->setTextColor(color);
}

void RoomScene::stopNetwork()
{
    if (network)
    {
        network->stop();
    }
    session.reset();
    protocolHandler.reset();
    roomManager.reset();
    network.reset();
}

bool RoomScene::readSetup(std::string& playerId, std::uint16_t& port)
{
    playerId = playerIdInput->getText();
    if (playerId.empty())
    {
        setupStatusLabel->setString("Player ID must not be empty.");
        return false;
    }

    try
    {
        const unsigned long value = std::stoul(portInput->getText());
        if (value == 0 || value > 65535)
        {
            throw std::out_of_range("port");
        }
        port = static_cast<std::uint16_t>(value);
    }
    catch (const std::exception&)
    {
        setupStatusLabel->setString("Port must be between 1 and 65535.");
        return false;
    }
    return true;
}

std::uint64_t RoomScene::nextRequestId()
{
    return requestCounter++;
}

void RoomScene::onExit()
{
    stopNetwork();
    Scene::onExit();
}
