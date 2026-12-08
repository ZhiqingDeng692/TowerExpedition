#include "Scenes/ModeSelectScene.h"

#include "Scenes/MainMenuScene.h"
#include "Scenes/RoomScene.h"


USING_NS_CC;

namespace
{
constexpr const char* FontPath = "fonts/arial.ttf";

MenuItemLabel* makeItem(
    const std::string& text,
    const ccMenuCallback& callback,
    float fontSize = 20.0f
)
{
    auto label = Label::createWithTTF(text, FontPath, fontSize);
    label->enableShadow(Color4B(0, 0, 0, 140), Size(1.0f, -1.0f));
    return MenuItemLabel::create(label, callback);
}
}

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

    const Size size = Director::getInstance()->getVisibleSize();
    const Vec2 origin = Director::getInstance()->getVisibleOrigin();
    const float centerX = origin.x + size.width * 0.5f;

    addChild(LayerColor::create(Color4B(20, 29, 43, 255)));

    auto title = Label::createWithTTF("SELECT MODE", FontPath, 28);
    title->setPosition(centerX, origin.y + size.height - 48.0f);
    addChild(title);

    auto single = makeItem(
        "SINGLE PLAYER",
        CC_CALLBACK_1(ModeSelectScene::showSinglePlayerNotice, this)
    );
    auto multiplayer = makeItem(
        "MULTIPLAYER ROOM",
        CC_CALLBACK_1(ModeSelectScene::openMultiplayer, this)
    );
    auto back = makeItem(
        "BACK",
        CC_CALLBACK_1(ModeSelectScene::goBack, this),
        16
    );
    single->setPosition(centerX, origin.y + size.height * 0.60f);
    multiplayer->setPosition(centerX, origin.y + size.height * 0.43f);
    back->setPosition(centerX, origin.y + 42.0f);

    auto menu = Menu::create(single, multiplayer, back, nullptr);
    menu->setPosition(Vec2::ZERO);
    addChild(menu);

    noticeLabel = Label::createWithTTF("", FontPath, 12);
    noticeLabel->setTextColor(Color4B(245, 190, 90, 255));
    noticeLabel->setDimensions(size.width - 50.0f, 42.0f);
    noticeLabel->setAlignment(TextHAlignment::CENTER, TextVAlignment::CENTER);
    noticeLabel->setPosition(centerX, origin.y + 82.0f);
    addChild(noticeLabel);

    return true;
}

void ModeSelectScene::showSinglePlayerNotice(Ref*)
{
    noticeLabel->setString(
        "Single-player adventure will be connected by the adventure module."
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
