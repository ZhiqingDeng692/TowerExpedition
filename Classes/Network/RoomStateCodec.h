#pragma once

#include "Network/RoomState.h"

#include <cstdint>
#include <optional>
#include <string>
#include <vector>


struct RoomPlayerSnapshot
{
    std::string playerId;
    std::string characterId;
    bool host{false};
    bool ready{false};
    std::string starter;
};

struct RoomSnapshot
{
    RoomPhase phase{RoomPhase::Waiting};
    std::uint64_t version{0};
    std::vector<RoomPlayerSnapshot> players;
};

class RoomStateCodec
{
public:
    // Serializes the state payload. The version stays in the message envelope.
    static std::string serialize(const RoomState& state);

    // Strictly parses a room-state payload received with an envelope version.
    static std::optional<RoomSnapshot> deserialize(
        const std::string& payload,
        std::uint64_t version,
        std::string& error
    );
};
