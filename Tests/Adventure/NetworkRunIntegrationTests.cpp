#include <set>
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

void testNetworkPlayerRewardFlow(const CharacterId& id, const std::string& prefix)
{
    auto content = std::make_shared<GameContentProvider>();
    const CharacterDefinition* character = content->findCharacter(id);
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
    if (offer.cards.empty()) return;
    for (const auto& card : offer.cards)
        expect(content->findCard(card) && card.find(prefix) == 0, "unexpected reward for " + id);
    const std::size_t oldDeckSize = run->players().front().getDeck().size();
    expect(!run->chooseReward(offer.id, offer.cards.front(), "relic_buckler").accepted &&
        run->players().front().getDeck().size() == oldDeckSize, "wrong-floor relic cannot partially claim a card");
    expect(run->chooseReward(offer.id, offer.cards.front(), "relic_throwing_knife").accepted,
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
        hostReward->cards.front(), "relic_guard_badge").accepted,
        "a client must not claim another player's reward offer");
    expect(coordinator.chooseReward("host", hostReward->offerId,
        hostReward->cards.front(), "relic_guard_badge").accepted,
        "host should claim a card from the host offer");
    expect(coordinator.chooseReward("guest", guestReward->offerId, std::nullopt, "relic_travel_kit").accepted,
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

void testRelicEffects()
{
    auto content = std::make_shared<GameContentProvider>();
    const auto solo = tower::adventure::createChapterRun("character_mage", content, "relic_iron_helm");
    expect(solo->players().front().getRelics() == std::vector<RelicId>{"relic_iron_helm"}, "single starter");
    for (const auto& node : solo->nodes())
        expect(node.relicRewards == chapterRelics::choices(node.floor), "wrong relics for " + node.id);
    const std::vector<CardId> strikes(10, "card_strike");
    const PlayerState host("host", "character_warrior", 78, 80, 0, 0, 3, 3, strikes,
        {"relic_iron_helm", "relic_throwing_knife", "relic_buckler"}, {}, {}, {}, {});
    const PlayerState guest("guest", "character_ranger", 68, 70, 0, 0, 3, 3, strikes,
        {"relic_supply_pack", "relic_guard_badge", "relic_poison_device"}, {}, {}, {}, {});
    tower::adventure::MultiplayerRunCoordinator run({host, guest}, content);
    BattleEngine engine(*content);
    const auto& config = *run.currentBattleConfig();
    const auto started = engine.startBattle(config, run.players());
    expect(started.isSuccess(), "relic battle starts");
    if (!started.isSuccess()) return;
    const auto& state = engine.getState();
    const auto& players = state.getPlayers();
    expect(players[0].getShield() == 8 && players[0].getHand().size() == 5 &&
        players[1].getShield() == 0 && players[1].getHand().size() == 7, "helm and backpack");
    const auto target = TargetRef(TargetType::Enemy, state.getEnemies().front().getEnemyId());
    const int hp = state.getEnemies().front().getHp();
    expect(engine.playCard("host", players[0].getHand().front().getInstanceId(), target).isSuccess() &&
        state.getEnemies().front().getHp() == hp - 7, "strike plus knife");
    expect(engine.endTurn("host").isSuccess() && players[0].getShield() == 11,
        "buckler adds three before teammate turn");
    expect(engine.playCard("guest", players[1].getHand().front().getInstanceId(), target).isSuccess() &&
        players[1].getShield() == 1 && state.getEnemies().front().getHp() == hp - 13, "badge and no borrowed knife");
    expect(engine.endTurn("guest").isSuccess() && state.getEnemies().front().getHp() == hp - 14,
        "poison device damages at enemy turn start");
    for (int health : {50, 78}) {
        const PlayerState medic("host", "character_warrior", health, 80, 0, 0, 3, 3, strikes,
            {"relic_travel_kit"}, {}, {}, {}, {});
        BattleEngine recovery(*content);
        expect(recovery.startBattle(config, {medic}).isSuccess() &&
            recovery.getState().getPlayers().front().getHp() == std::min(80, health + 5), "kit healing capped at max HP");
    }
}

void testPriestSupport(const CardId& spell)
{
    auto content = std::make_shared<GameContentProvider>();
    const PlayerState priest("host", "character_priest", 72, 72, 0, 0, 3, 3,
        std::vector<CardId>(10, spell), {}, {}, {}, {}, {});
    const auto mage = networkPlayer("guest", *content->findCharacter("character_mage"), 50);
    tower::adventure::MultiplayerRunCoordinator run({priest, mage}, content);
    BattleEngine engine(*content);
    const auto start = engine.startBattle(*run.currentBattleConfig(), run.players());
    expect(start.isSuccess(), "priest and mage should enter battle");
    if (!start.isSuccess()) return;
    const auto before = engine.getState().getPlayers();
    if (before.front().getHand().empty()) { expect(false, "empty priest hand"); return; }
    const auto result = engine.playCard("host", before.front().getHand().front().getInstanceId(),
        TargetRef(TargetType::Player, "guest"));
    expect(result.isSuccess(), "support spell failed: " + result.getMessage());
    const auto& after = engine.getState().getPlayers();
    const bool heal = spell == "card_priest_heal";
    expect(after[1].getHp() == before[1].getHp() + (heal ? 3 : 0) &&
        after[1].getShield() == before[1].getShield() + (heal ? 2 : 4) &&
        after[1].getHand().size() == before[1].getHand().size() + (heal ? 0 : 1),
        "mage should receive " + spell);
    expect(after[0].getEnergy() == before[0].getEnergy() - 1 &&
        after[0].getHand().size() + 1 == before[0].getHand().size(), "priest pays for spell");
}

void testOpeningBattleCanStartFromRunPlayers(const CharacterId& first, const CharacterId& second)
{
    auto content = std::make_shared<GameContentProvider>();
    const auto* hostRole = content->findCharacter(first);
    const auto* guestRole = content->findCharacter(second);
    expect(hostRole && guestRole, "missing character");
    if (!hostRole || !guestRole) return;
    tower::adventure::MultiplayerRunCoordinator coordinator({
        PlayerState("player_1", hostRole->getId(), hostRole->getMaxHp(), hostRole->getMaxHp(),
            0, 0, hostRole->getMaxEnergy(), hostRole->getMaxEnergy(),
            hostRole->getStartingDeck(), {}, {}, {}, {}, {}),
        PlayerState("player_2", guestRole->getId(), guestRole->getMaxHp(), guestRole->getMaxHp(),
            0, 0, guestRole->getMaxEnergy(), guestRole->getMaxEnergy(),
            guestRole->getStartingDeck(), {}, {}, {}, {}, {})
    }, content);
    BattleEngine engine(*content);
    const auto result = engine.startBattle(*coordinator.currentBattleConfig(), coordinator.players());
    expect(result.isSuccess(), "room characters should start the opening battle: " + result.getMessage());
    std::set<CardInstanceId> ids;
    for (const auto& player : engine.getState().getPlayers()) {
        expect(player.getHand().size() == 5 && player.getDrawPile().size() == 5,
            "each network player should have five opening cards and five in reserve");
        for (const auto* pile : {&player.getHand(), &player.getDrawPile()})
            for (const auto& card : *pile)
                expect(ids.insert(card.getInstanceId()).second, "card IDs must be unique across players");
    }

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
    expect(initial->rewardRelics == chapterRelics::choices(1), "host sends first-floor relics");

    const auto hostReward = coordinator.rewardFor("host");
    expect(hostReward && !hostReward->cards.empty(), "host reward should exist for spoof test");
    if (!hostReward || hostReward->cards.empty()) return;
    const NetworkMessage stolenChoice(NetworkMessageType::RewardChoice, "guest",
        AdventureActionCodec::serializeRewardChoice(
            {hostReward->offerId, hostReward->cards.front(), "relic_throwing_knife"}), 1);
    const auto stolen = protocol.handle(stolenChoice);
    expect(!stolen.accepted && protocol.getStateVersion() == 7,
        "guest must not claim the host reward or advance the state version");

    const NetworkMessage guestSkip(NetworkMessageType::RewardChoice, "guest",
        AdventureActionCodec::serializeRewardChoice({initial->rewardOfferId, std::nullopt, "relic_travel_kit"}), 2);
    expect(protocol.handle(guestSkip).accepted && protocol.getStateVersion() == 8,
        "guest should settle its own reward through the wire protocol");
    const NetworkMessage earlyNode(NetworkMessageType::SelectAdventureNode, "host",
        AdventureActionCodec::serializeNodeChoice("ridge"), 3);
    expect(!protocol.handle(earlyNode).accepted,
        "host cannot advance while the other reward remains pending");

    const NetworkMessage hostChoice(NetworkMessageType::RewardChoice, "host",
        AdventureActionCodec::serializeRewardChoice(
            {hostReward->offerId, hostReward->cards.front(), "relic_throwing_knife"}), 4);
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
    expect(players.size() == 2 && players[0].getRelics().back() == "relic_throwing_knife" &&
        players[1].getRelics().back() == "relic_travel_kit", "private relic choices persist");
    expect(players.size() == 2 && players[0].getDeck().size() ==
        warrior->getStartingDeck().size() + 1 && players[1].getHp() == 44,
        "next battle should preserve claimed cards and authoritative survivor HP");
    expect(coordinator.finishBattle(BattleState(3, "host", BattlePhase::Finished,
        players, {}, BattleResultType::Victory)).accepted, "ridge victory opens second rewards");
    AdventureProtocolHandler second(coordinator, "host", "guest");
    for (const std::string player : {"host", "guest"}) {
        auto offer = AdventureStateCodec::deserialize(second.makeSnapshotFor(player).getPayload(), error);
        expect(offer && offer->rewardRelics == chapterRelics::choices(2), "ridge offers both relics");
        if (!offer) return;
        auto claim = [&](const RelicId& relic) {
            return second.handle(NetworkMessage(NetworkMessageType::RewardChoice, player,
                AdventureActionCodec::serializeRewardChoice({offer->rewardOfferId, std::nullopt, relic}), 11)).accepted;
        };
        expect(!claim("") && !claim("relic_guard_badge"), "cannot omit or substitute a relic");
        expect(claim("relic_buckler") && !claim("relic_buckler"), "one second-floor reward per player");
    }
    expect(coordinator.rewardsSettled(), "both players can choose the same relic");
    for (const auto& player : coordinator.players())
        expect(player.getRelics().size() == 3 && player.getRelics().back() == "relic_buckler",
            "each player keeps all three relics");
}
}

int main()
{
    testNetworkPlayerRewardFlow("character_warrior", "card_");
    testNetworkPlayerRewardFlow("character_mage", "card_mage_");
    testNetworkPlayerRewardFlow("character_priest", "card_priest_");
    testRelicEffects();
    testPriestSupport("card_priest_heal");
    testPriestSupport("card_priest_prayer");
    testHostAuthoritativeMultiplayerProgress();
    const std::vector<CharacterId> roles{"character_warrior", "character_ranger", "character_mage", "character_priest"};
    for (const auto& first : roles)
        for (const auto& second : roles)
            if (first != second) testOpeningBattleCanStartFromRunPlayers(first, second);
    testAdventureWireProtocol();
    if (failures == 0)
    {
        std::cout << "All network run integration tests passed.\n";
        return 0;
    }
    std::cerr << failures << " network run integration test(s) failed.\n";
    return 1;
}
