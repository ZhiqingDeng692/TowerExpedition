#pragma once

#include "../Common/IBattleContentProvider.h"
#include <map>
#include <vector>

namespace ExtraContent
{
    // 在 GameContentProvider 构造函数的最后调用一次。
    void registerContent(std::map<CardId, CardDefinition>& cards,
                         std::map<CharacterId, CharacterDefinition>& characters,
                         std::map<RelicId, RelicDefinition>& relics);

    // C 可直接使用。返回候选全集，由冒险层决定如何抽选。
    // 仅涵盖本次的两种新职业。其他职业返回空列表，保留原来的取牌逻辑。
    std::vector<CardId> rewardPool(const CharacterId& characterId);

    // A 可复用这个纯函数解析飞刀和毒针机关的目标。无目标时返回空引用。
    TargetRef lowestHpEnemy(const std::vector<EnemyState>& enemies);
}
