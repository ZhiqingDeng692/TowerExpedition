#pragma once
#include <string>
#include <vector>

namespace chapterRelics {
inline const std::vector<std::string>& choices(int floor) {
    static const std::vector<std::string> start{"relic_supply_pack", "relic_iron_helm"};
    static const std::vector<std::string> first{"relic_guard_badge", "relic_throwing_knife", "relic_travel_kit"};
    static const std::vector<std::string> second{"relic_poison_device", "relic_buckler"};
    static const std::vector<std::string> none;
    return floor == 0 ? start : floor == 1 ? first : floor == 2 ? second : none;
}
inline bool validStarter(const std::string& id) {
    for (const auto& relic : choices(0)) if (id == relic) return true;
    return false;
}
}
