#include "Network/BattleSnapshotStore.h"

#include "Network/BattleStateCodec.h"


SnapshotApplyResult BattleSnapshotStore::apply(
    const NetworkMessage& message,
    std::string& error
)
{
    error.clear();
    if (message.getType() != NetworkMessageType::StateSnapshot || !message.isValid())
    {
        error = "Message is not a valid battle state snapshot.";
        return SnapshotApplyResult::Invalid;
    }
    if (message.getStateVersion() <= latestVersion)
    {
        return SnapshotApplyResult::Stale;
    }

    auto decoded = BattleStateCodec::deserialize(message.getPayload(), error);
    if (!decoded.has_value())
    {
        return SnapshotApplyResult::Invalid;
    }
    state = std::move(decoded);
    latestVersion = message.getStateVersion();
    return SnapshotApplyResult::Applied;
}

std::uint64_t BattleSnapshotStore::getLatestVersion() const
{
    return latestVersion;
}

const std::optional<BattleState>& BattleSnapshotStore::getState() const
{
    return state;
}
