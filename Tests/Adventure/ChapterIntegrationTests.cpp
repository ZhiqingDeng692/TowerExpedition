#include "Adventure/ChapterAdventure.h"
#include "Content/GameContentProvider.h"
#include "Core/BattleEngine.h"

#include <algorithm>
#include <cassert>
#include <iostream>
#include <set>

using namespace tower::adventure;

// Drive the adventure independently of the battle engine's turn/deck implementation.
BattleState wonAtHp(const PlayerState& player, int hp) {
    PlayerState survivor(player.getPlayerId(), player.getCharacterId(), hp, player.getMaxHp(),
        0, 0, 0, player.getMaxEnergy(), player.getDeck(), player.getRelics(), {}, {}, {}, {});
    return BattleState(1, "", BattlePhase::Finished, {survivor}, {}, BattleResultType::Victory);
}

void checkChapter(const CharacterId& role, const std::string& firstNode, int hp) {
    auto content = std::make_shared<GameContentProvider>();
    auto run = createChapterRun(role, content);
    assert(run->players().front().getHp() == hp);
    assert(run->players().front().getDeck() == content->findCharacter(role)->getStartingDeck());
    assert(run->players().front().getDeck().size() == 10);
    assert(run->enterNode(firstNode).accepted);
    BattleEngine engine(*content);
    assert(engine.startBattle(run->currentNode()->battle, run->players()).isSuccess());
    const auto& state = engine.getState();
    assert(state.getPhase() == BattlePhase::PlayerTurn && state.getEnemies().size() == 1);
    const auto& opening = state.getPlayers().front();
    assert(opening.getHand().size() == 7 && opening.getDrawPile().size() == 3);
    std::set<CardInstanceId> ids;
    std::multiset<CardId> dealt;
    for (const auto* pile : {&opening.getHand(), &opening.getDrawPile()}) {
        for (const auto& card : *pile) {
            assert(ids.insert(card.getInstanceId()).second);
            dealt.insert(card.getCardId());
        }
    }
    assert(dealt == std::multiset<CardId>(opening.getDeck().begin(), opening.getDeck().end()));
    const auto strike = std::find_if(opening.getHand().begin(), opening.getHand().end(),
        [](const CardInstanceState& card) { return card.getCardId() == "card_strike"; });
    assert(strike != opening.getHand().end());
    const PlayerId actor = opening.getPlayerId();
    assert(engine.playCard(actor, strike->getInstanceId(),
        TargetRef(TargetType::Enemy, state.getEnemies().front().getEnemyId())).isSuccess());
    assert(engine.getState().getPlayers().front().getHand().size() == 6);


    for (int round = 1; round <= 2; ++round) {
        while (engine.getState().getPlayers().front().getEnergy() > 0) {
            const auto& hand = engine.getState().getPlayers().front().getHand();
            const auto card = std::find_if(hand.begin(), hand.end(), [](const CardInstanceState& c) {
                return c.getCardId() == "card_defend" || c.getCardId() == "card_strike";
            });
            assert(card != hand.end());
            TargetRef target;
            if (card->getCardId() == "card_strike")
                target = TargetRef(TargetType::Enemy, state.getEnemies().front().getEnemyId());
            assert(engine.playCard(actor, card->getInstanceId(), target).isSuccess());
        }
        assert(engine.endTurn(actor).isSuccess());
        const auto& refreshed = engine.getState().getPlayers().front();
        std::cout << role << " round " << state.getRound() << " energy=" << refreshed.getEnergy()
                  << " hand=" << refreshed.getHand().size() << std::endl;
        assert(state.getRound() == round + 1 && state.getActivePlayerId() == actor);
        assert(refreshed.getEnergy() == 3 && refreshed.getHand().size() == 5);
    }

    assert(run->finishBattle(wonAtHp(run->players().front(), hp - 5)).accepted);
    const auto first = run->reward();
    assert(std::set<CardId>(first.cards.begin(), first.cards.end()).size() == 3 && first.cards.size() == 3);
    for (const auto& id : first.cards) assert(content->findCard(id));
    assert(run->skipReward(first.id).accepted);
    assert(run->players().front().getRelics().back() == "relic_guard_badge");
    assert(!run->enterNode("pass").accepted && run->coins() == 10);
    assert(run->enterNode("shop").accepted);
    const auto shop = run->reward();
    const bool buy = role == "character_ranger";
    assert(buy ? run->chooseReward(shop.id, shop.cards.front()).accepted : run->skipReward(shop.id).accepted);
    assert(!run->chooseReward(shop.id, shop.cards.front()).accepted);
    assert(run->coins() == (buy ? 0 : 10));
    assert(run->enterNode("pass").accepted && run->currentNode()->battle.getEnemies().size() == 2);
    const int remaining = role == "character_warrior" ? 20 : hp - 1;
    assert(run->finishBattle(wonAtHp(run->players().front(), remaining)).accepted);
    const auto second = run->reward();
    assert(run->chooseReward(second.id, second.cards.front()).accepted);
    assert(!run->skipReward(second.id).accepted);
    const auto& player = run->players().front();
    assert(player.getDeck().size() == (buy ? 12 : 11) && player.getDeck().back() == second.cards.front());
    assert(player.getRelics().size() == 3 && player.getRelics().back() == "relic_poison_device");
    assert(player.getHp() == remaining && !run->enterNode("fort").accepted);
    assert(run->enterNode("camp").accepted && run->phase() == RunPhase::Campfire);
    if (buy) {
        const auto oldDeck = player.getDeck();
        assert(run->useCampfire(CampAction::Upgrade).accepted);
        assert(player.getDeck().size() == oldDeck.size());
        assert(std::count(player.getDeck().begin(), player.getDeck().end(), "card_piercing_poison_arrow") ==
            std::count(oldDeck.begin(), oldDeck.end(), "card_piercing_poison_arrow") + 1);
        assert(player.getHp() == remaining);
    } else {
        assert(run->useCampfire(CampAction::Rest).accepted);
        assert(player.getHp() == 44);
    }
    assert(!run->useCampfire(CampAction::Upgrade).accepted);
    assert(!run->enterNode("east").accepted && run->enterNode("woods").accepted);
    assert(run->finishBattle(wonAtHp(player, 15)).accepted);
    assert(run->skipReward(run->reward().id).accepted);
    assert(run->enterNode("lastfire").accepted);
    const auto count = player.getDeck().size();
    assert(!run->useCampfire(CampAction::Remove, "missing").accepted);
    assert(buy ? run->useCampfire(CampAction::Remove, "card_defend").accepted :
                 run->useCampfire(CampAction::Leave).accepted);
    assert(player.getDeck().size() == count - (buy ? 1 : 0));
    assert(run->enterNode("fort").accepted);
    assert(run->currentNode()->battle.getEnemies().front().getEnemyTypeId() == "enemy_bandit_leader");
    assert(run->finishBattle(wonAtHp(player, 1)).accepted && run->phase() == RunPhase::Victory);
}

int main() {
    checkChapter("character_warrior", "path", 80);
    checkChapter("character_ranger", "grove", 70);
    std::cout << "Chapter integration checks passed.\n";
}
