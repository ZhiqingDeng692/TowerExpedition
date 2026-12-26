#include "UI/BattleUI/RelicMenu.h"
#include "Scenes/RoomScene.h"

#include "Scenes/ModeSelectScene.h"
#include "Scenes/BattleScene.h"
#include "ui/UIScale9Sprite.h"

#include <algorithm>
#include <exception>


#include "UI/BattleUI/MenuArt.h"

USING_NS_CC;
using namespace menuArt;

namespace
{
constexpr const char* RoomFontName = "Microsoft YaHei";
constexpr std::uint16_t DefaultPort = 34567;

std::string playerLine(const std::string& prefix, const RoomPlayerSnapshot* player,
                       const PlayerId& localId)
{
    if (!player) return prefix + u8"    等待加入…";
    std::string role = u8"待选角";
    for (const auto& style : roles())
        if (player->characterId == style.id) role = definition(style).getName();
    if (player->ready) role += " · " + std::string(relicMenu::entry(player->starter).name);
    return prefix + (player->playerId == localId ? u8"（你）" : " ") + player->playerId +
        "  /  " + role + (player->ready ? u8"  已准备" : u8"  未准备");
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

    landscape(this);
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
    centered(setupRoot, u8"双人联机", Rect(360, 594, 560, 76), 42);
    auto form = panel(setupRoot, Rect(268, 154, 744, 422), kPanel);
    outline(form, 744, 422, kMint);
    label(form, u8"玩家 ID", 68, 377, 21);
    label(form, u8"房主 IPv4", 68, 305, 21);
    label(form, u8"端口", 68, 233, 21);
    const Size field(436, 46);
    playerIdInput = createInput(form, Vec2(458, 362), field, "", "player_1 / player_2",
                                ui::EditBox::InputMode::SINGLE_LINE);
    hostIpInput = createInput(form, Vec2(458, 290), field, "127.0.0.1", "IPv4",
                              ui::EditBox::InputMode::SINGLE_LINE);
    portInput = createInput(form, Vec2(458, 218), field, std::to_string(DefaultPort), "1-65535",
                            ui::EditBox::InputMode::NUMERIC);
    label(form, u8"ID 留空自动分配。加入时填写房主的局域网地址和相同的端口。", 68, 166, 18, kMuted);
    label(form, u8"在同一台电脑上测试时，地址用 127.0.0.1。", 68, 137, 18, kMuted);
    actionButton(form, Rect(68, 32, 292, 56), u8"创建房间", [this]() { hostRoom(nullptr); }, true);
    actionButton(form, Rect(384, 32, 292, 56), u8"加入房间", [this]() { joinRoom(nullptr); }, true);
    setupStatusLabel = centered(setupRoot, "", Rect(170, 100, 940, 52), 19, kRed);
    actionButton(setupRoot, Rect(528, 36, 224, 50), u8"返回模式选择", [this]() { goBack(nullptr); });
}

void RoomScene::buildRoomView()
{
    phaseLabel = centered(roomRoot, u8"双人冒险", Rect(290, 622, 700, 72), 38);
    hostPlayerLabel = centered(roomRoot, "", Rect(164, 542, 458, 66), 19);
    guestPlayerLabel = centered(roomRoot, "", Rect(658, 542, 458, 66), 19);
    hostPlayerLabel->enableWrap(false);
    guestPlayerLabel->enableWrap(false);
    hostPlayerLabel->setOverflow(Label::Overflow::SHRINK);
    guestPlayerLabel->setOverflow(Label::Overflow::SHRINK);
    for (size_t i = 0; i < roles().size(); ++i) {
        const auto& style = roles()[i];
        auto card = roleCard(roomRoot, i, 222);
        roleItems.push_back(actionButton(card, Rect(14, 14, 220, 46), u8"选择" + definition(style).getName(),
            [this, id = style.id]() {
                if (session) session->submitCommand(NetworkMessageType::SelectCharacter, id, nextRequestId());
            }));
    }
    panel(roomRoot, Rect(164, 157, 952, 52), kPanel);
    statusLabel = centered(roomRoot, "", Rect(176, 157, 928, 52), 18, kMint);
    statusLabel->setOverflow(Label::Overflow::SHRINK);
    actionButton(roomRoot, Rect(164, 82, 200, 54), u8"离开房间", [this]() { leaveRoom(nullptr); });
    readyItem = actionButton(roomRoot, Rect(576, 82, 252, 54), u8"准备",
        [this]() { toggleReady(nullptr); });
    startItem = actionButton(roomRoot, Rect(852, 82, 264, 54), u8"开始冒险",
        [this]() { startGame(nullptr); });
    for (auto item : roleItems) item->setTouchEnabled(false);
    readyItem->setTouchEnabled(false);
    startItem->setTouchEnabled(false);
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
    auto field = panel(parent, Rect(position - Vec2(size) * 0.5f, size), kBackground);
    outline(field, size.width, size.height, Color3B(185, 202, 162));
    auto edit = ui::EditBox::create(size, ui::Scale9Sprite::create());
    edit->setPosition(position);
    edit->setFontName(RoomFontName);
    edit->setFontSize(20);
    edit->setFontColor(kText);
    edit->setPlaceholderFontName(RoomFontName);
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
    if (!readSetup(playerId, port, "player_1"))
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
    std::vector<CharacterId> allowed;
    for (const auto& style : roles()) allowed.push_back(style.id);
    roomManager = std::make_unique<RoomManager>(activePlayerId, std::move(allowed));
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
        setupStatusLabel->setString(u8"创建房间失败，请重新尝试。");
        stopNetwork();
        return;
    }

    showSetup(false);
    hostPlayerLabel->setString(u8"房主（你）  " + activePlayerId);
    guestPlayerLabel->setString(u8"队友    等待加入…");
    setStatus(u8"正在创建房间…", Color4B(kAmber));
    for (size_t i = 0; i < roles().size(); ++i)
        styleButton(roleItems[i], u8"选择" + definition(roles()[i]).getName(), true);
    styleButton(readyItem, u8"准备", false);
    styleButton(startItem, u8"开始冒险", false);
}

void RoomScene::joinRoom(Ref*)
{
    std::string playerId;
    std::uint16_t port = 0;
    if (!readSetup(playerId, port, "player_2"))
    {
        return;
    }
    setupStatusLabel->setString("");
    const std::string address = hostIpInput->getText();
    if (address.empty())
    {
        setupStatusLabel->setString(u8"请填写房主的 IPv4 地址。");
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
        setupStatusLabel->setString(u8"连接失败，请检查房主地址和端口。");
        stopNetwork();
        return;
    }

    showSetup(false);
    hostPlayerLabel->setString(u8"房主    正在连接…");
    guestPlayerLabel->setString(u8"队友（你）  " + activePlayerId);
    setStatus(u8"正在连接 " + address + "…", Color4B(kAmber));
    for (size_t i = 0; i < roles().size(); ++i)
        styleButton(roleItems[i], u8"选择" + definition(roles()[i]).getName(), false);
    styleButton(readyItem, u8"准备", false);
    styleButton(startItem, u8"等待房主开始", false);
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
    if (local->ready) {
        session->submitCommand(NetworkMessageType::CancelReady, "", nextRequestId());
        return;
    }
    relicMenu::choose(roomRoot, chapterRelics::choices(0), u8"准备出发 · 选择初始遗物",
        [this](RelicId starter) {
            if (session) session->submitCommand(NetworkMessageType::Ready, starter, nextRequestId());
        });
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
            setStatus(u8"房间已创建，等待队友加入。端口 " + event.detail, Color4B(kMint));
            break;
        case RoomSessionEventType::Connected:
            if (hosting)
            {
                setStatus(u8"队友正在加入房间…", Color4B(kMint));
            }
            else if (!joinSent)
            {
                joinSent = session->submitCommand(
                    NetworkMessageType::JoinRoom,
                    "",
                    nextRequestId()
                );
                setStatus(u8"连接成功，正在加入房间…", Color4B(kMint));
            }
            break;
        case RoomSessionEventType::RoomStateUpdated:
            refreshRoomView();
            break;
        case RoomSessionEventType::CommandRejected:
            setStatus(u8"操作未成功 · " + event.detail, Color4B(kRed));
            break;
        case RoomSessionEventType::StaleStateIgnored:
            break;
        case RoomSessionEventType::Disconnected:
            roomRoot->removeChildByName("relicPicker");
            refreshRoomView();
            setStatus(u8"连接已断开，请离开房间后重新连接。", Color4B(kRed));
            for (auto item : roleItems) item->setTouchEnabled(false);
            readyItem->setTouchEnabled(false);
            startItem->setTouchEnabled(false);
            break;
        case RoomSessionEventType::Error:
            setStatus(u8"网络连接失败 · " + event.detail, Color4B(kRed));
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

    hostPlayerLabel->setString(playerLine(u8"房主", host, activePlayerId));
    guestPlayerLabel->setString(playerLine(u8"成员", guest, activePlayerId));
    if (room.phase == RoomPhase::InGame)
    {
        phaseLabel->setString(u8"正在出发");
        setStatus(u8"正在进入战斗…", Color4B(kMint));
        enterBattle(room);
        return;
    }

    const bool waiting = room.phase == RoomPhase::Waiting;
    const auto* partner = hosting ? guest : host;
    const bool hasLocalCharacter = local && !local->characterId.empty();
    auto updateRole = [&](ui::Layout* item, const std::string& id, const std::string& caption) {
        const bool mine = local && local->characterId == id;
        const bool taken = partner && partner->characterId == id;
        styleButton(item, mine ? u8"你已选择" : taken ? u8"队友已选" : caption,
                    waiting && local && !taken, mine);
        if (mine) item->setTouchEnabled(false);
    };
    for (size_t i = 0; i < roles().size(); ++i)
        updateRole(roleItems[i], roles()[i].id, u8"选择" + definition(roles()[i]).getName());
    styleButton(readyItem, local && local->ready ? u8"取消准备" : u8"准备",
                waiting && hasLocalCharacter, local && !local->ready);

    const bool canStart = hosting && waiting && room.players.size() == 2 &&
        std::all_of(
            room.players.begin(),
            room.players.end(),
            [](const RoomPlayerSnapshot& player) {
                return player.ready && !player.characterId.empty();
            }
        );
    styleButton(startItem, hosting ? u8"开始冒险" : u8"等待房主开始", canStart, true);
    phaseLabel->setString(waiting ? u8"双人冒险  /  选择角色" : u8"房间已关闭");
    if (!waiting) setStatus(u8"房间已关闭，请离开后重新连接。", Color4B(kRed));
    else if (!partner) setStatus(u8"等待队友加入，你可以先选择角色。", Color4B(kMint));
    else if (!hasLocalCharacter) setStatus(u8"请选择一个角色，两位玩家需要选择不同的职业。", Color4B(kMint));
    else if (!local->ready) setStatus(u8"点击准备选择初始遗物。", Color4B(kMint));
    else if (!partner->ready) setStatus(u8"你已准备，正在等待队友。", Color4B(kMint));
    else setStatus(hosting ? u8"两人都已准备，可以开始冒险了！" : u8"两人都已准备，等待房主开始。", Color4B(kMint));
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
        setStatus(detail.empty() ? u8"无法进入战斗。"
            : u8"进入战斗失败 · " + detail,
            Color4B(kRed));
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

bool RoomScene::readSetup(std::string& playerId, std::uint16_t& port, const char* defaultId)
{
    playerId = playerIdInput->getText();
    if (playerId.empty()) playerId = defaultId;

    try
    {
        const std::string portText = portInput->getText();
        if (portText.find_first_not_of("0123456789") != std::string::npos)
            throw std::invalid_argument("port");
        const unsigned long value = std::stoul(portText);
        if (value == 0 || value > 65535)
        {
            throw std::out_of_range("port");
        }
        port = static_cast<std::uint16_t>(value);
    }
    catch (const std::exception&)
    {
        setupStatusLabel->setString(u8"请输入 1 到 65535 之间的端口号。");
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
