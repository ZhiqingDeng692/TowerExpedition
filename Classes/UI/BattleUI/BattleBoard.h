#pragma once

#include "cocos2d.h"
#include "UI/BattleUI/PrototypeBattleSession.h"
#include <functional>

class BattleBoard final : public cocos2d::Node {
public:
    CREATE_FUNC(BattleBoard);
    bool init() override;
    void update(float) override;
    void display(const tower::prototype::BattleViewState& state, const std::string& message,
                 bool error, bool waiting = false);
    std::function<void(tower::prototype::BattleAction)> onAction;
    std::function<void()> onLeave;
    std::string title;
    std::string subtitle;
    std::string encounter;
    std::string leaveText;
    bool multiplayer = false;

private:
    void render();
    void selectCard(CardInstanceId instanceId);
    void selectEnemy(const EnemyId& targetId);
    void cancelSelection();
    void changePage(int delta);
    void submit(tower::prototype::BattleAction action);
    void selectPlayer(const PlayerId& id);
    bool beginCardPress(CardInstanceId instanceId, cocos2d::Node* source, const cocos2d::Vec2& world);
    void moveCardPress(const cocos2d::Vec2& world);
    void endCardPress(const cocos2d::Vec2& world);
    void clearDrag();
    void returnDraggedCard(const std::string& reason);
    TargetRef dropTargetAt(const cocos2d::Vec2& canvasPosition) const;
    const tower::prototype::CardViewData* selectedCard() const;

    tower::prototype::BattleViewState state_;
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
