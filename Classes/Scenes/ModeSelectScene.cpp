#include "Scenes/ModeSelectScene.h"

#include "Scenes/MainMenuScene.h"
#include "Scenes/BattlePrototypeScene.h"
#include "Scenes/RoomScene.h"


#include "UI/BattleUI/MenuArt.h"

USING_NS_CC;
using namespace menuArt;

Scene* ModeSelectScene::createScene()
{
    return ModeSelectScene::create();
}

bool ModeSelectScene::init()
{
    if (!Scene::init())
    {
        return false;
    }

    landscape(this);
    centered(this, u8"选择冒险模式", Rect(290, 560, 700, 80), 42);
    for (bool solo : {true, false}) {
        float x = solo ? 186.f : 666.f;
        auto card = panel(this, Rect(x, 210, 428, 316), kPanel);
        outline(card, 428, 316, kMint);
        playerActor(card, Vec2(solo ? 214.f : 160.f, 222), "character_warrior", 128, true);
        if (!solo) playerActor(card, Vec2(268, 222), "character_ranger", 128, true);
        centered(card, solo ? u8"独自探索山道，构筑自己的牌组" : u8"和队友轮流出牌，共同挑战山道",
                 Rect(14, 92, 400, 50), 19, kMuted);
        actionButton(card, Rect(52, 24, 324, 56), solo ? u8"单人冒险" : u8"双人联机",
            [this, solo]() {
                if (solo) openSinglePlayer(nullptr);
                else openMultiplayer(nullptr);
            }, true);
    }
    actionButton(this, Rect(534, 110, 212, 52), u8"返回主菜单", [this]() { goBack(nullptr); });

    return true;
}

void ModeSelectScene::openSinglePlayer(Ref*)
{
    Director::getInstance()->replaceScene(
        TransitionFade::create(0.2f, BattlePrototypeScene::create())
    );
}

void ModeSelectScene::openMultiplayer(Ref*)
{
    Director::getInstance()->replaceScene(
        TransitionFade::create(0.2f, RoomScene::createScene())
    );
}

void ModeSelectScene::goBack(Ref*)
{
    Director::getInstance()->replaceScene(
        TransitionFade::create(0.2f, MainMenuScene::createScene())
    );
}
