#pragma once

#include "Adventure/MultiplayerRunCoordinator.h"
#include "Content/GameContentProvider.h"
#include "Core/BattleEngine.h"
#include "Network/BattleProtocolHandler.h"
#include "Network/BattleSessionController.h"
#include "Network/NetworkManager.h"
#include "Network/RoomStateCodec.h"
#include "cocos2d.h"

#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include "UI/BattleUI/BattleBoard.h"


class BattleScene : public cocos2d::Scene
{
public:
    static cocos2d::Scene* createScene(
        std::unique_ptr<NetworkManager> network,
        const RoomSnapshot& room,
        const std::string& localPlayerId,
        bool hosting
    );
    static cocos2d::Scene* createContinuedScene(
        std::unique_ptr<NetworkManager> network,
        const std::string& localPlayerId,
        bool hosting,
        std::unique_ptr<tower::adventure::MultiplayerRunCoordinator> coordinator
    );
    static const std::string& getLastInitializationError();

    void update(float delta) override;
    void onExit() override;

private:
    bool initWithContext(
        std::unique_ptr<NetworkManager> network,
        const RoomSnapshot& room,
        const std::string& localPlayerId,
        bool hosting
    );
    bool initWithRunContext(
        std::unique_ptr<NetworkManager> network,
        const std::string& localPlayerId,
        bool hosting,
        std::unique_ptr<tower::adventure::MultiplayerRunCoordinator> coordinator
    );
    bool startAuthoritativeBattle();
    PlayerState makeInitialPlayer(
        const RoomPlayerSnapshot& roomPlayer
    ) const;
    PlayerState makeNextBattlePlayer(
        const PlayerState& player
    ) const;
    void buildView();
    void handleSessionEvents();
    void renderState(const std::string& message = {}, bool error = false);
    void leaveBattle(cocos2d::Ref* sender);
    std::uint64_t nextRequestId();

    // Declaration order keeps dependencies alive until their users are destroyed.
    std::unique_ptr<NetworkManager> network;
    std::shared_ptr<GameContentProvider> content;
    std::unique_ptr<tower::adventure::MultiplayerRunCoordinator> coordinator;
    std::unique_ptr<BattleEngine> engine;
    std::unique_ptr<BattleProtocolHandler> protocol;
    std::unique_ptr<BattleSessionController> session;

    std::string localPlayerId;
    bool hosting{false};
    bool leaving{false};
    bool interactionLocked{false};
    std::uint64_t requestCounter{2};
    BattleBoard* board = nullptr;
    bool pendingAction = false;
    std::optional<BattleState> finalBattleState;
};
