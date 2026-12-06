#include "Scenes/MainMenuScene.h"

#include "Scenes/ModeSelectScene.h"


USING_NS_CC;

namespace
{
constexpr const char* FontPath = "fonts/arial.ttf";

MenuItemLabel* makeMenuItem(
    const std::string& text,
    const ccMenuCallback& callback,
    float fontSize
)
{
    auto label = Label::createWithTTF(text, FontPath, fontSize);
    label->enableShadow(Color4B(0, 0, 0, 140), Size(1.5f, -1.5f));
    return MenuItemLabel::create(label, callback);
}
}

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

    const Size visibleSize = Director::getInstance()->getVisibleSize();
    const Vec2 origin = Director::getInstance()->getVisibleOrigin();
    const Vec2 center(
        origin.x + visibleSize.width * 0.5f,
        origin.y + visibleSize.height * 0.5f
    );

    auto background = LayerColor::create(Color4B(17, 24, 39, 255));
    addChild(background);

    auto accent = DrawNode::create();
    accent->drawSolidRect(
        Vec2(origin.x, origin.y + visibleSize.height * 0.66f),
        Vec2(origin.x + visibleSize.width, origin.y + visibleSize.height),
        Color4F(0.10f, 0.24f, 0.38f, 1.0f)
    );
    addChild(accent);

    auto title = Label::createWithTTF("TOWER EXPEDITION", FontPath, 34);
    title->setPosition(center.x, origin.y + visibleSize.height * 0.77f);
    title->enableShadow(Color4B(0, 0, 0, 180), Size(2.0f, -2.0f));
    addChild(title);

    auto subtitle = Label::createWithTTF(
        "Co-op deckbuilding adventure",
        FontPath,
        15
    );
    subtitle->setTextColor(Color4B(170, 205, 225, 255));
    subtitle->setPosition(center.x, origin.y + visibleSize.height * 0.64f);
    addChild(subtitle);

    auto startItem = makeMenuItem(
        "START",
        CC_CALLBACK_1(MainMenuScene::openModeSelection, this),
        23
    );
    auto quitItem = makeMenuItem(
        "QUIT",
        CC_CALLBACK_1(MainMenuScene::quitGame, this),
        20
    );
    startItem->setPosition(center.x, center.y - 5.0f);
    quitItem->setPosition(center.x, center.y - 62.0f);

    auto menu = Menu::create(startItem, quitItem, nullptr);
    menu->setPosition(Vec2::ZERO);
    addChild(menu);

    auto footer = Label::createWithTTF(
        "Network room prototype",
        FontPath,
        11
    );
    footer->setTextColor(Color4B(115, 135, 155, 255));
    footer->setPosition(center.x, origin.y + 18.0f);
    addChild(footer);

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
