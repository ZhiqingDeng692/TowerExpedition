#pragma once

#include "cocos2d.h"
#include "UI/BattleUI/PrototypeBattleSession.h"
#include "Adventure/RunState.h"

#include <memory>

class BattlePrototypeScene final : public cocos2d::Scene {
public:
    CREATE_FUNC(BattlePrototypeScene);
    bool init() override;
    void onExit() override;
    void update(float dt) override;

private:
    void render();
    void renderAdventure();
    void renderMap();
    void renderChapterMap();
    void renderCampfire(bool removing);
    void settleCamp(tower::adventure::CampAction action, const CardId& card = {});
    void startChapter(const CharacterId& character);
    bool chapter_ = false;
    void renderRewards();
    void renderResult();
    void enterNode(const std::string& nodeId);
    void chooseReward(const std::string& offerId, const CardId& cardId);
    void skipReward(const std::string& offerId);
    bool inBattle() const;
    void layoutCanvas();
    void selectCard(CardInstanceId instanceId);
    void selectEnemy(const EnemyId& targetId);
    void cancelSelection();
    void changePage(int delta);
    void submit(tower::prototype::BattleAction action);
    void resetDemo();
    bool beginCardPress(CardInstanceId instanceId, cocos2d::Node* source, const cocos2d::Vec2& world);
    void moveCardPress(const cocos2d::Vec2& world);
    void endCardPress(const cocos2d::Vec2& world);
    void clearDrag();
    void returnDraggedCard(const std::string& reason);
    TargetRef dropTargetAt(const cocos2d::Vec2& canvasPosition) const;
    const tower::prototype::CardViewData* selectedCard() const;

    std::unique_ptr<tower::prototype::IBattlePresentationSession> session_;
    std::unique_ptr<tower::adventure::RunState> run_;
    std::shared_ptr<const IBattleContentProvider> content_;
    cocos2d::Node* canvas_ = nullptr;
    cocos2d::Node* dragSource_ = nullptr;
    cocos2d::Node* dragGhost_ = nullptr;
    cocos2d::DrawNode* dragHints_ = nullptr;
    cocos2d::Label* feedbackLabel_ = nullptr;
    cocos2d::Vec2 pressStart_;
    cocos2d::Vec2 returnPosition_;
    bool waiting_ = false;
    bool error_ = false;
    bool dragging_ = false;
    CardInstanceId pressedId_ = 0;
    CardInstanceId selectedId_ = 0;
    int page_ = 0;
    std::string message_;
};
