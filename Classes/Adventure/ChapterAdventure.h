#pragma once

#include "Adventure/RunState.h"

namespace tower {
namespace adventure {
std::unique_ptr<RunState> createChapterRun(const CharacterId& character,
    std::shared_ptr<const IBattleContentProvider> content);
std::unique_ptr<RunState> createChapterRun(const PlayerState& initialPlayer,
    std::shared_ptr<const IBattleContentProvider> content);
}
}

