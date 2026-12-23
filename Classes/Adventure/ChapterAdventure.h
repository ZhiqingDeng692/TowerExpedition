#pragma once

#include "Adventure/RunState.h"
#include "Common/ChapterRelics.h"

namespace tower {
namespace adventure {
std::unique_ptr<RunState> createChapterRun(const CharacterId& character,
    std::shared_ptr<const IBattleContentProvider> content, const RelicId& starter = "relic_supply_pack");
std::unique_ptr<RunState> createChapterRun(const PlayerState& initialPlayer,
    std::shared_ptr<const IBattleContentProvider> content);
}
}

