#pragma once

#include "cocos2d.h"
#include "UI/BattleUI/PrototypeBattleSession.h"
#include "Adventure/RunState.h"

#include <memory>

class BattlePrototypeScene final : public cocos2d::Scene {
public:
    CREATE_FUNC(BattlePrototypeScene);
    bool init() override;
    void update(float dt) override;

private:
    void render();
    void renderAdventure();
    void renderMap();
    void renderChapterMap();
    void startChapter(const CharacterId& character);
    bool chapter_ = false;
    void renderRewards();
    void renderResult();
    void enterNode(const std::string& nodeId);
    void chooseReward(const std::string& offerId, const CardId& cardId);
    void skipReward(const std::string& offerId);
    bool inBattle() const;
    void layoutCanvas();
    void submit(tower::prototype::BattleAction action);
    void resetDemo();
    class BattleBoard* board_ = nullptr;
    std::unique_ptr<tower::prototype::IBattlePresentationSession> session_;
    std::unique_ptr<tower::adventure::RunState> run_;
    std::shared_ptr<const IBattleContentProvider> content_;
    cocos2d::Node* canvas_ = nullptr;
    bool error_ = false;
    std::string message_;
};
