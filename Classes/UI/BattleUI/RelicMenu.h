#pragma once
#include "UI/BattleUI/MenuArt.h"
#include "Common/ChapterRelics.h"

namespace relicMenu {
using namespace menuArt;

struct Entry {
    const char* name;
    const char* effect;
    const char* pixels;
};

inline Entry entry(const RelicId& id) {
    if (id == "relic_supply_pack") return {u8"行军背包", u8"战斗开始时额外抽 2 张牌",
        "....####...." "...#....#..." "..########.." ".#aaaaaaab#." ".#ayaaaayb#." ".#bbbbbbbb#." ".#aa#yy#ab#." ".#ab####bb#." ".#abaaaabb#." ".#abaaaabb#." "..########.." "............"};
    if (id == "relic_iron_helm") return {u8"铁盔", u8"战斗开始时获得 8 点护盾",
        ".....##....." "...##yy##..." "..#wwyysg#.." ".#wssyyssg#." ".#wssyyssg#." ".#yyyyyyyy#." ".####yy####." ".#sg#yy#sg#." ".#sg#yy#sg#." "..#g####g#.." "...#....#..." "............"};
    if (id == "relic_guard_badge") return {u8"守护徽章", u8"每打出一张牌，获得 1 点护盾",
        ".....##....." "...##yy##..." ".##yywwyy##." ".#yggwwggy#." ".#ygwwwwgy#." ".#ywwwwwwy#." ".#ygwwwwgy#." "..#ygwwgy#.." "...#yyyy#..." "..#rr##rr#.." "..###..###.." "............"};
    if (id == "relic_throwing_knife") return {u8"飞刀", u8"每次出牌后，对生命最低的敌人造成 1 点伤害",
        ".........###" "........#ws#" ".......#wsg#" "......#wsg#." ".....#wsg#.." "..##.#sg#..." "..#y#sg#...." "...#yy#....." "..#ab#y#...." ".#ab#.##...." "#yy#........" ".##........."};
    if (id == "relic_travel_kit") return {u8"旅行药箱", u8"战斗开始时恢复 5 点生命，不超过生命上限",
        "....####...." "...#....#..." ".##########." "#wwwwwwwwws#" "#wwwrrrwwws#" "#wwwrrrwwws#" "#wrrrrrrrws#" "#wrrrrrrrws#" "#wwwrrrwwws#" "#wwwrrrwwws#" ".#ssssssss#." "..########.."};
    if (id == "relic_poison_device") return {u8"毒针机关", u8"回合结束时，对生命最低的敌人施加 1 层中毒",
        "..........##" ".........#s#" "........#s#." "....##.#s#.." "....#s#g#..." ".....#sg#..." "....#v#ss#.." "...#vvv###.." ".##vvv#....." ".#s#v#......" "#s#s#....v.." "##.#........"};
    if (id == "relic_buckler") return {u8"小圆盾", u8"自己的回合结束时获得 3 点护盾",
        "....####...." "..##yyyy##.." ".#yybbbbby#." ".#ybaaaaby#." "#yba####aby#" "#yba#ws#aby#" "#yba#sg#aby#" "#yba####aby#" ".#ybaaaaby#." ".#yybbbbyy#." "..##yyyy##.." "....####...."};
    return {"", "", ""};
}

inline void icon(Node* parent, const Entry& info, Vec2 center, float step) {
    const std::string keys = "#abysgwrv";
    const Color3B palette[] = {{66,54,62},{201,128,65},{137,80,58},{251,192,71},
        {161,193,200},{88,125,146},{255,250,223},{207,75,73},{125,183,75}};
    auto ink = DrawNode::create();
    parent->addChild(ink);
    for (int i = 0; info.pixels[i]; ++i) {
        const auto index = keys.find(info.pixels[i]);
        if (index == std::string::npos) continue;
        const auto p = center + Vec2(i%12-6, 5-i/12) * step;
        ink->drawSolidRect(p, p + Vec2(step,step), Color4F(Color4B(palette[index])));
    }
}

inline void choose(Node* parent, const std::vector<RelicId>& ids, const std::string& title,
                   std::function<void(RelicId)> commit) {
    auto shade = panel(parent, Rect(0,0,1280,720), Color3B(33,48,42));
    shade->setName("relicPicker");
    shade->setLocalZOrder(100);
    shade->setBackGroundColorOpacity(226);
    shade->setTouchEnabled(true);
    shade->setSwallowTouches(true);
    centered(shade, title, Rect(0,561,1280,76), 36, kPanel);
    centered(shade, u8"选择一件遗物，本次冒险中持续生效", Rect(0,514,1280,40), 19, Color3B(224,237,214));
    float x = 640.f - ids.size()*192.f + 12.f;
    for (const auto& id : ids) {
        const auto info = entry(id);
        auto card = panel(shade, Rect(x,186,360,296), kPanel);
        panel(card, Rect(0,184,360,112), Color3B(226,237,213));
        icon(card, info, Vec2(180,240), 7);
        centered(card, info.name, Rect(10,132,340,48), 28, kMint);
        centered(card, info.effect, Rect(28,74,304,58), 18);
        actionButton(card, Rect(32,18,296,46), u8"携带" + std::string(info.name),
            [shade,commit,id]() {
                auto apply = commit;
                auto selected = id;
                shade->removeFromParent();
                apply(selected);
            }, true);
        x += 384;
    }
    actionButton(shade, Rect(520,93,240,50), u8"返回重选", [shade]() { shade->removeFromParent(); });
}
}
