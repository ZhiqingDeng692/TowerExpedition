#include "Adventure/ChapterAdventure.h"
#include "Adventure/MultiplayerRunCoordinator.h"
#include "Content/GameContentProvider.h"
#include "Core/BattleEngine.h"
#include "Network/AdventureActionCodec.h"
#include "Network/AdventureProtocolHandler.h"
#include "Network/AdventureStateCodec.h"

#include <algorithm>
#include <iostream>
#include <memory>
#include <string>


namespace
{
int failures = 0;

void expect(bool condition, const std::string& description)
{
    if (!condition)
    {
        ++failures;
        std::cerr << "FAILED: " << description << '\n';
    }
}

void testNetworkPlayerRewardFlow()
{
    auto content = std::make_shared<GameContentProvider>();
    const CharacterDefinition* character = content->findCharacter("character_warrior");
    expect(character != nullptr, "network run character should exist");
    if (!character) return;

    const PlayerState initial("network-host", character->getId(),
        character->getMaxHp(), character->getMaxHp(), 0, 0,
        character->getMaxEnergy(), character->getMaxEnergy(),
        character->getStartingDeck(), {"relic_supply_pack"}, {}, {}, {}, {});
    auto run = tower::adventure::createChapterRun(initial, content);
    expect(run->players().front().getPlayerId() == "network-host",
        "chapter integration should preserve the network player ID");
    expect(run->enterNode("path").accepted,
        "network player should enter the shared opening encounter");

    const PlayerState survivor("network-host", character->getId(), 63,
        character->getMaxHp(), 0, 0, 3, character->getMaxEnergy(),
        character->getStartingDeck(), {"relic_supply_pack"}, {}, {}, {}, {});
    const BattleState victory(3, "network-host", BattlePhase::Finished,
        {survivor}, {}, BattleResultType::Victory);
    expect(run->finishBattle(victory).accepted,
        "network battle result should enter the C reward flow");
    expect(run->phase() == tower::adventure::RunPhase::Reward &&
        !run->reward().id.empty() && !run->reward().cards.empty(),
        "victory should create a guarded card reward offer");

    const auto offer = run->reward();
    const std::size_t oldDeckSize = run->players().front().getDeck().size();
    expect(run->chooseReward(offer.id, offer.cards.front()).accepted,
        "network player should be able to claim one offered card");
    expect(run->players().front().getDeck().size() == oldDeckSize + 1,
        "claimed reward should persist in C's run state");
    expect(!run->chooseReward(offer.id, offer.cards.front()).accepted,
        "the same network reward must not be claimed twice");
}

PlayerState networkPlayer(
    const std::string& playerId,
    const CharacterDefinition& character,
    int hp
)
{
    return PlayerState(playerId, character.getId(), hp, character.getMaxHp(), 0, 0,
        character.getMaxEnergy(), character.getMaxEnergy(), character.getStartingDeck(),
        {"relic_supply_pack"}, {}, {}, {}, {});
}

void testHostAuthoritativeMultiplayerProgress()
{
    auto content = std::make_shared<GameContentProvider>();
    const auto* warrior = content->findCharacter("character_warrior");
    const auto* ranger = content->findCharacter("character_ranger");
    expect(warrior && ranger, "both multiplayer chapter characters should exist");
    if (!warrior || !ranger) return;

    const std::vector<PlayerState> initial = {
        networkPlayer("host", *warrior, warrior->getMaxHp()),
        networkPlayer("guest", *ranger, ranger->getMaxHp())
    };
    tower::adventure::MultiplayerRunCoordinator coordinator(initial, content);
    const BattleConfig* opening = coordinator.currentBattleConfig();
    expect(opening && opening->getEnemies().size() == 1 &&
        opening->getEnemies().front().getEnemyTypeId() == "enemy_bandit",
        "the shared opening node should match the network bandit battle");

    const std::vector<PlayerState> survivors = {
        networkPlayer("host", *warrior, 61),
        networkPlayer("guest", *ranger, 54)
    };
    const BattleState victory(4, "host", BattlePhase::Finished, survivors, {},
        BattleResultType::Victory);
    expect(coordinator.finishBattle(victory).accepted,
        "host should settle one shared result into both C run states");

    const auto hostReward = coordinator.rewardFor("host");
    const auto guestReward = coordinator.rewardFor("guest");
    expect(hostReward && guestReward && !hostReward->settled && !guestReward->settled,
        "each network player should receive a private reward offer");
    if (!hostReward || !guestReward || hostReward->cards.empty()) return;
    expect(!coordinator.chooseReward("guest", hostReward->offerId,
        hostReward->cards.front()).accepted,
        "a client must not claim another player's reward offer");
    expect(coordinator.chooseReward("host", hostReward->offerId,
        hostReward->cards.front()).accepted,
        "host should claim a card from the host offer");
    expect(coordinator.chooseReward("guest", guestReward->offerId, std::nullopt).accepted,
        "guest should be able to skip the guest offer");
    expect(coordinator.rewardsSettled(),
        "the host should detect when both reward decisions are complete");

    const auto available = coordinator.availableNodeIds();
    expect(std::find(available.begin(), available.end(), "ridge") != available.end(),
        "shared progress should expose the next battle node");
    expect(coordinator.enterNode("ridge").accepted,
        "host should move both players into one shared next node");
    const BattleConfig* next = coordinator.currentBattleConfig();
    expect(next && next->getEnemies().size() == 1 &&
        next->getEnemies().front().getEnemyTypeId() == "enemy_poison_archer",
        "the coordinator should provide the next authoritative battle config");
    const auto updatedPlayers = coordinator.players();
    expect(updatedPlayers[0].getPlayerId() == "host" &&
        updatedPlayers[0].getDeck().size() == warrior->getStartingDeck().size() + 1,
        "the next battle players should include the claimed reward");
    expect(updatedPlayers[1].getPlayerId() == "guest" &&
        updatedPlayers[1].getHp() == 54,
        "the next battle players should preserve guest identity and survivor HP");
}

void testOpeningBattleCanStartFromRunPlayers()
{
    auto content = std::make_shared<GameContentProvider>();
    const auto* warrior = content->findCharacter("character_warrior");
    const auto* ranger = content->findCharacter("character_ranger");
    if (!warrior || !ranger) return;
    tower::adventure::MultiplayerRunCoordinator coordinator({
        PlayerState("player_1", warrior->getId(), warrior->getMaxHp(), warrior->getMaxHp(),
            0, 0, warrior->getMaxEnergy(), warrior->getMaxEnergy(),
            warrior->getStartingDeck(), {}, {}, {}, {}, {}),
        PlayerState("player_2", ranger->getId(), ranger->getMaxHp(), ranger->getMaxHp(),
            0, 0, ranger->getMaxEnergy(), ranger->getMaxEnergy(),
            ranger->getStartingDeck(), {}, {}, {}, {}, {})
    }, content);
    std::uint64_t instanceId = 1;
    std::vector<PlayerState> battlePlayers;
    for (const auto& player : coordinator.players())
    {
        std::vector<CardInstanceState> hand;
        std::vector<CardInstanceState> draw;
        for (std::size_t index = 0; index < player.getDeck().size(); ++index)
        {
            CardInstanceState card(instanceId++, player.getDeck()[index]);
            (index < 5 ? hand : draw).push_back(card);
        }
        battlePlayers.emplace_back(player.getPlayerId(), player.getCharacterId(),
            player.getHp(), player.getMaxHp(), 0, 0,
            player.getMaxEnergy(), player.getMaxEnergy(), player.getDeck(),
            player.getRelics(), hand, draw, std::vector<CardInstanceState>{},
            std::vector<CardInstanceState>{});
    }
    BattleEngine engine(*content);
    const auto result = engine.startBattle(*coordinator.currentBattleConfig(), battlePlayers);
    expect(result.isSuccess(), "room characters should start the opening battle: " + result.getMessage());
}

void testAdventureWireProtocol()
{
    auto content = std::make_shared<GameContentProvider>();
    const auto* warrior = content->findCharacter("character_warrior");
    const auto* ranger = content->findCharacter("character_ranger");
    if (!warrior || !ranger) return;
    tower::adventure::MultiplayerRunCoordinator coordinator({
        networkPlayer("host", *warrior, 60),
        networkPlayer("guest", *ranger, 50)
    }, content);
    const BattleState victory(3, "host", BattlePhase::Finished, {
        networkPlayer("host", *warrior, 57),
        networkPlayer("guest", *ranger, 44)
    }, {}, BattleResultType::Victory);
    expect(coordinator.finishBattle(victory).accepted,
        "wire protocol fixture should reach multiplayer rewards");
    AdventureProtocolHandler protocol(coordinator, "host", "guest", 7);

    std::string error;
    const auto initialMessage = protocol.makeSnapshotFor("guest");
    const auto initial = AdventureStateCodec::deserialize(initialMessage.getPayload(), error);
    expect(initial && initial->viewerPlayerId == "guest" &&
        !initial->rewardSettled && !initial->rewardOfferId.empty() &&
        !initial->rewardCards.empty(),
        "guest snapshot should contain only the guest's actionable reward");
    if (!initial) return;

    const auto hostReward = coordinator.rewardFor("host");
    expect(hostReward && !hostReward->cards.empty(), "host reward should exist for spoof test");
    if (!hostReward || hostReward->cards.empty()) return;
    const NetworkMessage stolenChoice(NetworkMessageType::RewardChoice, "guest",
        AdventureActionCodec::serializeRewardChoice(
            {hostReward->offerId, hostReward->cards.front()}), 1);
    const auto stolen = protocol.handle(stolenChoice);
    expect(!stolen.accepted && protocol.getStateVersion() == 7,
        "guest must not claim the host reward or advance the state version");

    const NetworkMessage guestSkip(NetworkMessageType::RewardChoice, "guest",
        AdventureActionCodec::serializeRewardChoice({initial->rewardOfferId, std::nullopt}), 2);
    expect(protocol.handle(guestSkip).accepted && protocol.getStateVersion() == 8,
        "guest should settle its own reward through the wire protocol");
    const NetworkMessage earlyNode(NetworkMessageType::SelectAdventureNode, "host",
        AdventureActionCodec::serializeNodeChoice("ridge"), 3);
    expect(!protocol.handle(earlyNode).accepted,
        "host cannot advance while the other reward remains pending");

    const NetworkMessage hostChoice(NetworkMessageType::RewardChoice, "host",
        AdventureActionCodec::serializeRewardChoice(
            {hostReward->offerId, hostReward->cards.front()}), 4);
    expect(protocol.handle(hostChoice).accepted && protocol.getStateVersion() == 9,
        "host should claim its private reward through the wire protocol");
    const NetworkMessage guestNode(NetworkMessageType::SelectAdventureNode, "guest",
        AdventureActionCodec::serializeNodeChoice("ridge"), 5);
    expect(!protocol.handle(guestNode).accepted,
        "remote player must not select the shared next node");
    const NetworkMessage nonBattle(NetworkMessageType::SelectAdventureNode, "host",
        AdventureActionCodec::serializeNodeChoice("fire1"), 6);
    const auto rejectedNonBattle = protocol.handle(nonBattle);
    const auto stillAvailable = coordinator.availableNodeIds();
    expect(!rejectedNonBattle.accepted && protocol.getStateVersion() == 9 &&
        std::find(stillAvailable.begin(), stillAvailable.end(), "ridge") != stillAvailable.end(),
        "core protocol should reject non-battle nodes without mutating progress");

    const NetworkMessage nextBattle(NetworkMessageType::SelectAdventureNode, "host",
        AdventureActionCodec::serializeNodeChoice("ridge"), 7);
    const auto advanced = protocol.handle(nextBattle);
    const auto guestReadyMessage = protocol.makeSnapshotFor("guest");
    const auto guestReady = AdventureStateCodec::deserialize(guestReadyMessage.getPayload(), error);
    expect(advanced.accepted && protocol.getStateVersion() == 10 && guestReady &&
        guestReady->rewardSettled && guestReady->allRewardsSettled &&
        guestReady->selectedNodeId == "ridge" && guestReady->nextBattleReady,
        "host node choice should produce a synchronized next-battle snapshot");
    const auto players = coordinator.players();
    expect(players.size() == 2 && players[0].getDeck().size() ==
        warrior->getStartingDeck().size() + 1 && players[1].getHp() == 44,
        "next battle should preserve claimed cards and authoritative survivor HP");
}
}

int main()
{
    testNetworkPlayerRewardFlow();
    testHostAuthoritativeMultiplayerProgress();
    testOpeningBattleCanStartFromRunPlayers();
    testAdventureWireProtocol();
    if (failures == 0)
    {
        std::cout << "All network run integration tests passed.\n";
        return 0;
    }
    std::cerr << failures << " network run integration test(s) failed.\n";
    return 1;
}
