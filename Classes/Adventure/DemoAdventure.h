#pragma once

#include "Adventure/RunState.h"

namespace tower {
namespace adventure {

std::unique_ptr<RunState> createDemoAdventureRun();

}  // namespace adventure
}  // namespace tower
