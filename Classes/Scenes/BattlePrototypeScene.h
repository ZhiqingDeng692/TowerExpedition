#pragma once

#include "cocos2d.h"
#include "UI/BattleUI/PrototypeBattleSession.h"

#include <memory>

class BattlePrototypeScene final : public cocos2d::Scene {
public:
    CREATE_FUNC(BattlePrototypeScene);
    bool init() override;
    void onEnter() override;
    void onExit() override;
    void update(float dt) override;

private:
    void render();
    void layoutCanvas();
    void selectCard(CardInstanceId instanceId);
    void selectEnemy(const EnemyId& targetId);
    void cancelSelection();
    void changePage(int delta);
    void submit(tower::prototype::BattleAction action);
    void resetDemo();
    void returnToSample();
    bool beginCardPress(CardInstanceId instanceId, cocos2d::Node* source, const cocos2d::Vec2& world);
    void moveCardPress(const cocos2d::Vec2& world);
    void endCardPress(const cocos2d::Vec2& world);
    void clearDrag();
    void returnDraggedCard(const std::string& reason);
    TargetRef dropTargetAt(const cocos2d::Vec2& canvasPosition) const;
    const tower::prototype::CardViewData* selectedCard() const;

    std::unique_ptr<tower::prototype::IBattlePresentationSession> session_;
    cocos2d::Node* canvas_ = nullptr;
    cocos2d::Node* dragSource_ = nullptr;
    cocos2d::Node* dragGhost_ = nullptr;
    cocos2d::DrawNode* dragHints_ = nullptr;
    cocos2d::Label* feedbackLabel_ = nullptr;
    cocos2d::Vec2 pressStart_;
    cocos2d::Vec2 returnPosition_;
    cocos2d::Size previousFrameSize_;
    bool previousStats_ = false;
    bool waiting_ = false;
    bool error_ = false;
    bool dragging_ = false;
    CardInstanceId pressedId_ = 0;
    CardInstanceId selectedId_ = 0;
    int page_ = 0;
    std::string message_;
};
