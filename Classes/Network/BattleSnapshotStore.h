#pragma once

#include "Common/BattleState.h"
#include "Network/NetworkMessage.h"

#include <cstdint>
#include <optional>
#include <string>


enum class SnapshotApplyResult
{
    Applied,
    Stale,
    Invalid
};

class BattleSnapshotStore
{
public:
    SnapshotApplyResult apply(const NetworkMessage& message, std::string& error);
    std::uint64_t getLatestVersion() const;
    const std::optional<BattleState>& getState() const;

private:
    std::uint64_t latestVersion{0};
    std::optional<BattleState> state;
};
