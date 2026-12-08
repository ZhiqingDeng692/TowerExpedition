#include "Network/RoomProtocolHandler.h"
#include "Network/RoomStateCodec.h"

#include <iostream>
#include <string>


namespace
{
int failureCount = 0;

void expect(bool condition, const std::string& description)
{
    if (!condition)
    {
        ++failureCount;
        std::cerr << "FAILED: " << description << '\n';
    }
}

void testRemoteJoinAndSnapshot()
{
    RoomManager room("host", {"ironclad", "silent"});
    RoomProtocolHandler handler(room, "host");

    const auto result = handler.handle(
        NetworkMessage(NetworkMessageType::JoinRoom, "guest", "", 1),
        RoomMessageSource::RemoteClient
    );
    expect(result.accepted, "remote guest should join");
    expect(result.stateChanged, "joining should change room state");
    expect(handler.getRemotePlayerId() == "guest", "joined guest should bind connection identity");
    expect(result.response.getType() == NetworkMessageType::RoomState, "join should return room state");
    expect(result.response.getRequestId() == 1, "response should preserve request ID");
    expect(result.response.getStateVersion() == 2, "join snapshot should carry version two");

    std::string error;
    const auto snapshot = RoomStateCodec::deserialize(
        result.response.getPayload(),
        result.response.getStateVersion(),
        error
    );
    expect(snapshot.has_value(), "room snapshot should deserialize: " + error);
    if (snapshot.has_value())
    {
        expect(snapshot->players.size() == 2, "snapshot should contain both players");
        expect(snapshot->phase == RoomPhase::Waiting, "new room should be waiting");
    }
}

void testIdentityAndRoomRuleErrors()
{
    RoomManager room("host", {"ironclad", "silent"});
    RoomProtocolHandler handler(room, "host");

    const auto beforeJoin = handler.handle(
        NetworkMessage(NetworkMessageType::Ready, "guest", "", 2),
        RoomMessageSource::RemoteClient
    );
    expect(!beforeJoin.accepted, "remote player should join before other commands");
    expect(beforeJoin.error == RoomError::UnauthorizedPlayer, "pre-join command should be unauthorized");

    handler.handle(
        NetworkMessage(NetworkMessageType::JoinRoom, "guest", "", 3),
        RoomMessageSource::RemoteClient
    );
    const auto spoofed = handler.handle(
        NetworkMessage(NetworkMessageType::Ready, "host", "", 4),
        RoomMessageSource::RemoteClient
    );
    expect(!spoofed.accepted, "remote player should not impersonate host");
    expect(spoofed.error == RoomError::UnauthorizedPlayer, "host impersonation should be unauthorized");
    expect(spoofed.response.getType() == NetworkMessageType::Error, "rejection should return an error message");
    expect(
        spoofed.response.getPayload().find("UNAUTHORIZED_PLAYER") != std::string::npos,
        "error payload should contain a stable code"
    );

    const auto readyWithoutCharacter = handler.handle(
        NetworkMessage(NetworkMessageType::Ready, "guest", "", 5),
        RoomMessageSource::RemoteClient
    );
    expect(!readyWithoutCharacter.accepted, "guest should not ready without a character");
    expect(
        readyWithoutCharacter.error == RoomError::CharacterRequired,
        "room rule error should propagate through protocol handler"
    );
}

void testReadyAndStartFlow()
{
    RoomManager room("host", {"ironclad", "silent"});
    RoomProtocolHandler handler(room, "host");
    handler.handle(
        NetworkMessage(NetworkMessageType::JoinRoom, "guest", "", 1),
        RoomMessageSource::RemoteClient
    );

    expect(
        handler.handle(
            NetworkMessage(NetworkMessageType::SelectCharacter, "host", "ironclad", 2),
            RoomMessageSource::LocalHost
        ).accepted,
        "host should select a character through the same handler"
    );
    expect(
        handler.handle(
            NetworkMessage(NetworkMessageType::SelectCharacter, "guest", "silent", 3),
            RoomMessageSource::RemoteClient
        ).accepted,
        "guest should select a character"
    );
    expect(
        handler.handle(
            NetworkMessage(NetworkMessageType::Ready, "host", "", 4),
            RoomMessageSource::LocalHost
        ).accepted,
        "host should get ready"
    );
    expect(
        handler.handle(
            NetworkMessage(NetworkMessageType::Ready, "guest", "", 5),
            RoomMessageSource::RemoteClient
        ).accepted,
        "guest should get ready"
    );

    const auto guestStart = handler.handle(
        NetworkMessage(NetworkMessageType::StartGame, "guest", "", 6),
        RoomMessageSource::RemoteClient
    );
    expect(!guestStart.accepted, "guest should not start the game");
    expect(guestStart.error == RoomError::NotHost, "guest start should report NOT_HOST");

    const auto hostStart = handler.handle(
        NetworkMessage(NetworkMessageType::StartGame, "host", "", 7),
        RoomMessageSource::LocalHost
    );
    expect(hostStart.accepted, "ready host should start the game");
    expect(room.getState().getPhase() == RoomPhase::InGame, "room should enter in-game phase");
}

void testDisconnectReleasesIdentity()
{
    RoomManager room("host");
    RoomProtocolHandler handler(room, "host");
    handler.handle(
        NetworkMessage(NetworkMessageType::JoinRoom, "guest", "", 1),
        RoomMessageSource::RemoteClient
    );

    const auto disconnected = handler.handle(
        NetworkMessage(NetworkMessageType::Disconnect, "guest", "", 2),
        RoomMessageSource::RemoteClient
    );
    expect(disconnected.accepted, "guest disconnect should be accepted");
    expect(handler.getRemotePlayerId().empty(), "disconnect should release bound identity");
    expect(!room.getState().isFull(), "disconnect should release room slot");

    const auto replacement = handler.handle(
        NetworkMessage(NetworkMessageType::JoinRoom, "replacement", "", 3),
        RoomMessageSource::RemoteClient
    );
    expect(replacement.accepted, "replacement client should join after disconnect");
}

void testInvalidSnapshotPayloads()
{
    std::string error;
    expect(
        !RoomStateCodec::deserialize("{}", 1, error).has_value(),
        "snapshot with missing fields should be rejected"
    );
    expect(
        !RoomStateCodec::deserialize(
            R"({"phase":"WAITING","players":[{"playerId":"guest","characterId":"","host":false,"ready":false}]})",
            1,
            error
        ).has_value(),
        "active snapshot without a host should be rejected"
    );
    expect(
        !RoomStateCodec::deserialize(
            R"({"phase":"WAITING","players":[]})",
            0,
            error
        ).has_value(),
        "zero snapshot version should be rejected"
    );
    expect(
        !RoomStateCodec::deserialize(
            R"({"phase":"IN_GAME","players":[{"playerId":"host","characterId":"ironclad","host":true,"ready":true}]})",
            2,
            error
        ).has_value(),
        "in-game snapshot without two ready players should be rejected"
    );
}
}

int main()
{
    testRemoteJoinAndSnapshot();
    testIdentityAndRoomRuleErrors();
    testReadyAndStartFlow();
    testDisconnectReleasesIdentity();
    testInvalidSnapshotPayloads();

    if (failureCount == 0)
    {
        std::cout << "All room protocol handler tests passed.\n";
        return 0;
    }

    std::cerr << failureCount << " room protocol handler test(s) failed.\n";
    return 1;
}
