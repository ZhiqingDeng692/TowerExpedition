#pragma once

#include "Network/NetworkManager.h"
#include "Network/RoomManager.h"
#include "Network/RoomProtocolHandler.h"
#include "Network/RoomSessionController.h"
#include "cocos2d.h"
#include "ui/UIEditBox/UIEditBox.h"
#include "ui/UILayout.h"

#include <cstdint>
#include <memory>
#include <string>


class RoomScene : public cocos2d::Scene
{
public:
    static cocos2d::Scene* createScene();
    bool init() override;
    void update(float delta) override;
    void onExit() override;

    CREATE_FUNC(RoomScene);

private:
    void buildSetupView();
    void buildRoomView();
    cocos2d::ui::EditBox* createInput(
        cocos2d::Node* parent,
        const cocos2d::Vec2& position,
        const cocos2d::Size& size,
        const std::string& value,
        const std::string& placeholder,
        cocos2d::ui::EditBox::InputMode mode
    );

    void hostRoom(cocos2d::Ref* sender);
    void joinRoom(cocos2d::Ref* sender);
    void selectIronclad(cocos2d::Ref* sender);
    void selectSilent(cocos2d::Ref* sender);
    void toggleReady(cocos2d::Ref* sender);
    void startGame(cocos2d::Ref* sender);
    void leaveRoom(cocos2d::Ref* sender);
    void goBack(cocos2d::Ref* sender);

    void handleSessionEvents();
    void refreshRoomView();
    void enterBattle(const RoomSnapshot& room);
    void showSetup(bool visible);
    void setStatus(const std::string& text, const cocos2d::Color4B& color);
    void stopNetwork();
    bool readSetup(std::string& playerId, std::uint16_t& port, const char* defaultId);
    std::uint64_t nextRequestId();

    cocos2d::Node* setupRoot{nullptr};
    cocos2d::Node* roomRoot{nullptr};
    cocos2d::ui::EditBox* playerIdInput{nullptr};
    cocos2d::ui::EditBox* hostIpInput{nullptr};
    cocos2d::ui::EditBox* portInput{nullptr};
    cocos2d::Label* setupStatusLabel{nullptr};
    cocos2d::Label* statusLabel{nullptr};
    cocos2d::Label* hostPlayerLabel{nullptr};
    cocos2d::Label* guestPlayerLabel{nullptr};
    cocos2d::Label* phaseLabel{nullptr};
    cocos2d::ui::Layout* ironcladItem{nullptr};
    cocos2d::ui::Layout* silentItem{nullptr};
    cocos2d::ui::Layout* readyItem{nullptr};
    cocos2d::ui::Layout* startItem{nullptr};

    bool hosting{false};
    bool joinSent{false};
    bool leaving{false};
    bool enteringBattle{false};
    std::uint64_t requestCounter{1};
    std::string activePlayerId;

    std::unique_ptr<NetworkManager> network;
    std::unique_ptr<RoomManager> roomManager;
    std::unique_ptr<RoomProtocolHandler> protocolHandler;
    std::unique_ptr<RoomSessionController> session;
};
