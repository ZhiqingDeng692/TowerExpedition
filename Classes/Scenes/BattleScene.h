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
#include <unordered_map>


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
        const RoomPlayerSnapshot& roomPlayer,
        std::uint64_t& nextCardInstanceId
    ) const;
    PlayerState makeNextBattlePlayer(
        const PlayerState& player,
        std::uint64_t& nextCardInstanceId
    ) const;
    void buildView();
    void handleSessionEvents();
    void renderState();
    void rebuildHand(const PlayerState* localPlayer, const BattleState& state);
    void showCardDetails(CardInstanceId cardInstanceId);
    void animateCardSelection(CardInstanceId cardInstanceId, bool persistent);
    void resetCardSelectionVisual();
    void playCard(CardInstanceId cardInstanceId, TargetType targetType);
    void chooseLocalTarget(cocos2d::Ref* sender);
    void chooseAllyTarget(cocos2d::Ref* sender);
    void chooseEnemyTarget(cocos2d::Ref* sender);
    void submitPendingTarget(TargetType type, const std::string& targetId);
    void clearPendingTarget();
    void prepareBattleResult(const BattleState& state);
    void lockBattle(const std::string& reason, const cocos2d::Color4B& color);
    void endTurn(cocos2d::Ref* sender);
    void leaveBattle(cocos2d::Ref* sender);
    void setStatus(const std::string& text, const cocos2d::Color4B& color);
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
    CardInstanceId pendingCardInstanceId{0};
    TargetType pendingTargetType{TargetType::None};
    std::string allyPlayerId;
    std::string enemyTargetId;
    std::optional<BattleState> finalBattleState;

    cocos2d::Label* statusLabel{nullptr};
    cocos2d::Label* turnLabel{nullptr};
    cocos2d::Label* localLabel{nullptr};
    cocos2d::Label* allyLabel{nullptr};
    cocos2d::Label* enemyLabel{nullptr};
    cocos2d::Label* pilesLabel{nullptr};
    cocos2d::Label* cardDetailsLabel{nullptr};
    cocos2d::Node* handRoot{nullptr};
    cocos2d::MenuItemLabel* selectedCardItem{nullptr};
    std::unordered_map<CardInstanceId, cocos2d::MenuItemLabel*> handItems;
    cocos2d::MenuItemLabel* endTurnItem{nullptr};
    cocos2d::MenuItemLabel* localTargetItem{nullptr};
    cocos2d::MenuItemLabel* allyTargetItem{nullptr};
    cocos2d::MenuItemLabel* enemyTargetItem{nullptr};
    cocos2d::MenuItemLabel* leaveItem{nullptr};
};
