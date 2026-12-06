#pragma once

#include "cocos2d.h"


class ModeSelectScene : public cocos2d::Scene
{
public:
    static cocos2d::Scene* createScene();
    bool init() override;

    CREATE_FUNC(ModeSelectScene);

private:
    void showSinglePlayerNotice(cocos2d::Ref* sender);
    void openMultiplayer(cocos2d::Ref* sender);
    void goBack(cocos2d::Ref* sender);

    cocos2d::Label* noticeLabel{nullptr};
};
