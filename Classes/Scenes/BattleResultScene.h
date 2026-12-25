#pragma once

#include "Adventure/MultiplayerRunCoordinator.h"
#include "Common/BattleState.h"
#include "Content/GameContentProvider.h"
#include "Network/AdventureProtocolHandler.h"
#include "Network/AdventureSessionController.h"
#include "Network/NetworkManager.h"
#include "cocos2d.h"

#include <cstdint>
#include <memory>
#include <string>

class BattleResultScene : public cocos2d::Scene
{
public:
    static cocos2d::Scene* createScene(
        const BattleState& finalState,
        std::unique_ptr<NetworkManager> network,
        const std::string& localPlayerId,
        bool hosting,
        std::unique_ptr<tower::adventure::MultiplayerRunCoordinator> coordinator
    );
    void update(float delta) override;
    void onExit() override;

private:
    bool initWithResult(
        const BattleState& finalState,
        std::unique_ptr<NetworkManager> network,
        const std::string& localPlayerId,
        bool hosting,
        std::unique_ptr<tower::adventure::MultiplayerRunCoordinator> coordinator
    );
    void renderAdventureState();
    void chooseReward(const std::string& offerId, const std::optional<CardId>& cardId);
    void selectNode(const std::string& nodeId);
    void enterNextBattle();
    void returnToModeMenu(cocos2d::Ref* sender);
    std::uint64_t nextRequestId();

    std::unique_ptr<NetworkManager> network;
    std::unique_ptr<tower::adventure::MultiplayerRunCoordinator> coordinator;
    std::unique_ptr<AdventureProtocolHandler> protocol;
    std::unique_ptr<AdventureSessionController> session;
    std::string localPlayerId;
    bool hosting{false};
    bool victory{false};
    bool transitioning{false};
    std::uint64_t requestCounter{100};
    cocos2d::Label* rewardNotice{nullptr};
    cocos2d::Node* actions{nullptr};
    GameContentProvider content;
    std::string rewardSummary;
    bool pending{false};
    bool disconnected{false};
};
