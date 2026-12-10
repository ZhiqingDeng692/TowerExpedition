#include "Scenes/MainMenuScene.h"

#include "Scenes/ModeSelectScene.h"


#include "UI/BattleUI/MenuArt.h"

USING_NS_CC;
using namespace menuArt;

Scene* MainMenuScene::createScene()
{
    return MainMenuScene::create();
}

bool MainMenuScene::init()
{
    if (!Scene::init())
    {
        return false;
    }

    landscape(this);
    centered(this, "T O W E R    E X P E D I T I O N", Rect(300, 592, 680, 44), 20, kMint);
    auto title = centered(this, u8"尖塔远征", Rect(250, 478, 780, 112), 80);
    title->enableBold();
    playerActor(this, Vec2(340, 195), "character_warrior", 220, true);
    playerActor(this, Vec2(940, 195), "character_ranger", 220, true);
    actionButton(this, Rect(484, 326, 312, 62), u8"开始冒险",
        [this]() { openModeSelection(nullptr); }, true);
    actionButton(this, Rect(484, 244, 312, 56), u8"退出游戏",
        [this]() { quitGame(nullptr); });

    return true;
}

void MainMenuScene::openModeSelection(Ref*)
{
    Director::getInstance()->replaceScene(
        TransitionFade::create(0.2f, ModeSelectScene::createScene())
    );
}

void MainMenuScene::quitGame(Ref*)
{
    Director::getInstance()->end();
}
