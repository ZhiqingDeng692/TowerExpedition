#include "Network/RoomManager.h"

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

RoomManager makeRoom()
{
    return RoomManager("host", {"ironclad", "silent"});
}

void testJoinRules()
{
    RoomManager room = makeRoom();
    expect(room.getState().getPlayers().size() == 1, "host should occupy one slot");
    expect(room.getState().getVersion() == 1, "creating a room should set version one");
    expect(room.join("guest").isSuccess(), "guest should be able to join");
    expect(room.getState().isFull(), "two-player room should become full");
    expect(
        room.join("guest").getError() == RoomError::AlreadyJoined,
        "duplicate player ID should be rejected before the full-room check"
    );
    expect(
        room.join("third").getError() == RoomError::RoomFull,
        "third player should be rejected"
    );
}

void testCharacterAndReadyRules()
{
    RoomManager room = makeRoom();
    room.join("guest");

    expect(
        room.setReady("host", true).getError() == RoomError::CharacterRequired,
        "player must select a character before getting ready"
    );
    expect(
        room.selectCharacter("host", "unknown").getError() ==
            RoomError::InvalidCharacterId,
        "unknown character should be rejected"
    );
    expect(
        room.selectCharacter("host", "ironclad").isSuccess(),
        "host should select an available character"
    );
    expect(
        room.selectCharacter("guest", "ironclad").getError() ==
            RoomError::CharacterUnavailable,
        "two players should not select the same character"
    );
    expect(
        room.selectCharacter("guest", "silent").isSuccess(),
        "guest should select the remaining character"
    );
    expect(room.setReady("host", true).isSuccess(), "host should get ready");
    expect(room.setReady("guest", true).isSuccess(), "guest should get ready");
    expect(room.canStart(), "room should start when both players are ready");

    const std::uint64_t versionBeforeNoOp = room.getState().getVersion();
    expect(room.setReady("guest", true).isSuccess(), "repeated ready should be harmless");
    expect(
        room.getState().getVersion() == versionBeforeNoOp,
        "unchanged ready state should not increase the version"
    );

    expect(
        room.selectCharacter("guest", "ironclad").getError() ==
            RoomError::CharacterUnavailable,
        "failed selection should keep the current ready state"
    );
    expect(
        room.getState().findPlayer("guest")->isReady(),
        "failed selection should not clear ready state"
    );
}

void testStartRules()
{
    RoomManager room = makeRoom();
    room.join("guest");
    room.selectCharacter("host", "ironclad");
    room.selectCharacter("guest", "silent");
    room.setReady("host", true);
    room.setReady("guest", true);

    expect(
        room.startGame("guest").getError() == RoomError::NotHost,
        "guest must not start the game"
    );
    expect(room.startGame("host").isSuccess(), "host should start a ready room");
    expect(
        room.getState().getPhase() == RoomPhase::InGame,
        "room should enter the in-game phase"
    );
    expect(
        room.join("late-player").getError() == RoomError::RoomNotWaiting,
        "new players must not join after the game starts"
    );
}

void testLeaveRules()
{
    RoomManager room = makeRoom();
    room.join("guest");
    expect(room.leave("guest").isSuccess(), "guest should leave the room");
    expect(!room.getState().isFull(), "guest leave should free a slot");
    expect(room.join("replacement").isSuccess(), "replacement guest should join");

    expect(room.leave("host").isSuccess(), "host should close the room on leave");
    expect(
        room.getState().getPhase() == RoomPhase::Closed &&
            room.getState().getPlayers().empty(),
        "host leave should close and clear the room"
    );
    expect(
        room.join("late-player").getError() == RoomError::RoomClosed,
        "closed room should reject joins"
    );
}
}

int main()
{
    testJoinRules();
    testCharacterAndReadyRules();
    testStartRules();
    testLeaveRules();

    if (failureCount == 0)
    {
        std::cout << "All room manager tests passed.\n";
        return 0;
    }

    std::cerr << failureCount << " room manager test(s) failed.\n";
    return 1;
}
