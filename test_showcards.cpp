// Test for LocalBoard::determinePlayerNeedToShowCards() show-list selection.
//
// At a non-all-in showdown, only players that need to reveal cards (the last
// aggressor and players whose hand/contribution level can win a pot) must be
// added to playerNeedToShowCards. Losing players with a lower hand value and
// no larger contribution must not be revealed.
//
// This test replicates the level-iteration logic from
// src/engine/local_engine/localboard.cpp with mock players and verifies:
//   - last aggressor and the best hand are included
//   - lower-valued players that cannot win a pot are excluded
//   - folded players are skipped
//   - equal-valued players are all included
//   - a player with a higher contribution than a lower level is included

#include <cstdio>
#include <cstdlib>
#include <algorithm>
#include <list>

enum PlayerAction {
    PLAYER_ACTION_NONE = 0,
    PLAYER_ACTION_FOLD = 1,
    PLAYER_ACTION_CHECK = 2,
    PLAYER_ACTION_CALL = 3,
    PLAYER_ACTION_BET = 4,
    PLAYER_ACTION_RAISE = 5,
    PLAYER_ACTION_ALLIN = 6
};

struct MockPlayer {
    int uniqueId;
    int cardsValue;
    int roundStartCash;
    int cash;
    PlayerAction action;

    MockPlayer(int id, int value, int rsc, int c, PlayerAction a)
        : uniqueId(id), cardsValue(value), roundStartCash(rsc), cash(c), action(a) {}

    int getMyUniqueID() const { return uniqueId; }
    int getMyCardsValueInt() const { return cardsValue; }
    int getMyRoundStartCash() const { return roundStartCash; }
    int getMyCash() const { return cash; }
    PlayerAction getMyAction() const { return action; }
};

// Replicates LocalBoard::determinePlayerNeedToShowCards() non-all-in path.
// lastActionPlayer is the first element of players.
static void determinePlayerNeedToShowCards(const std::list<MockPlayer>& players,
                                           std::list<unsigned>& showList) {
    showList.clear();
    if (players.empty()) return;

    auto it_c = players.begin();
    const MockPlayer& lastAction = *it_c;

    struct Level { int first; int second; };
    std::list<Level> level;

    level.push_back({lastAction.cardsValue, std::max(0, lastAction.roundStartCash - lastAction.cash)});
    showList.push_back(static_cast<unsigned>(lastAction.uniqueId));

    auto level_it = level.begin();
    auto next_level_it = level.begin();

    ++it_c;
    for (unsigned i = 0; i < players.size(); i++) {
        if (it_c == players.end()) it_c = players.begin();
        const MockPlayer& p = *it_c;

        if (p.getMyAction() != PLAYER_ACTION_FOLD) {
            for (level_it = level.begin(); level_it != level.end(); ++level_it) {
                int pvalue = p.getMyCardsValueInt();
                int pbet = std::max(0, p.getMyRoundStartCash() - p.getMyCash());
                if (pvalue > (*level_it).first) {
                    next_level_it = level_it;
                    ++next_level_it;
                    if (next_level_it == level.end()) {
                        showList.push_back(static_cast<unsigned>(p.getMyUniqueID()));
                        Level tmp;
                        tmp.first = pvalue;
                        tmp.second = pbet;
                        level.push_back(tmp);
                        break;
                    }
                } else {
                    if (pvalue == (*level_it).first) {
                        next_level_it = level_it;
                        ++next_level_it;
                        if (next_level_it == level.end() || pbet > (*next_level_it).second) {
                            showList.push_back(static_cast<unsigned>(p.getMyUniqueID()));
                            if (pbet > (*level_it).second) {
                                (*level_it).second = pbet;
                            }
                        }
                        break;
                    } else {
                        if (pbet > (*level_it).second) {
                            showList.push_back(static_cast<unsigned>(p.getMyUniqueID()));
                            Level tmp;
                            tmp.first = pvalue;
                            tmp.second = pbet;
                            level.insert(level_it, tmp);
                            break;
                        }
                    }
                }
            }
        }
        ++it_c;
    }

    showList.sort();
    showList.unique();
}

static bool contains(const std::list<unsigned>& l, unsigned id) {
    return std::find(l.begin(), l.end(), id) != l.end();
}

int main() {
    int failures = 0;

    // --- Scenario 1: last aggressor + best hand shown; losing players hidden ---
    // P10 (last action): value 50, contributed 50
    // P20: value 200, contributed 200
    // P30: value 150, contributed 100 (loses to P20, cannot win a pot)
    // P40: value 20, contributed 5 (loses to everyone)
    {
        std::list<MockPlayer> players;
        players.push_back(MockPlayer(10, 50, 100, 50, PLAYER_ACTION_CALL));
        players.push_back(MockPlayer(20, 200, 200, 0, PLAYER_ACTION_CALL));
        players.push_back(MockPlayer(30, 150, 150, 50, PLAYER_ACTION_CALL));
        players.push_back(MockPlayer(40, 20, 50, 45, PLAYER_ACTION_CALL));

        std::list<unsigned> showList;
        determinePlayerNeedToShowCards(players, showList);

        printf("Scenario 1 (show only required players): count=%zu\n", showList.size());
        bool ok = showList.size() == 2
                  && contains(showList, 10) && contains(showList, 20)
                  && !contains(showList, 30) && !contains(showList, 40);
        printf("  %s\n", ok ? "PASS" : "FAIL");
        if (!ok) failures++;
    }

    // --- Scenario 2: folded players skipped; lower hand with same bet hidden ---
    {
        std::list<MockPlayer> players;
        players.push_back(MockPlayer(10, 100, 100, 0, PLAYER_ACTION_CALL));
        players.push_back(MockPlayer(20, 90, 100, 0, PLAYER_ACTION_FOLD));
        players.push_back(MockPlayer(30, 80, 100, 0, PLAYER_ACTION_CALL));

        std::list<unsigned> showList;
        determinePlayerNeedToShowCards(players, showList);

        printf("Scenario 2 (folded/lower hand excluded): count=%zu\n", showList.size());
        bool ok = showList.size() == 1 && contains(showList, 10);
        printf("  %s\n", ok ? "PASS" : "FAIL");
        if (!ok) failures++;
    }

    // --- Scenario 3: equal hand values are all shown ---
    {
        std::list<MockPlayer> players;
        players.push_back(MockPlayer(10, 100, 100, 0, PLAYER_ACTION_CALL));
        players.push_back(MockPlayer(20, 100, 100, 0, PLAYER_ACTION_CALL));
        players.push_back(MockPlayer(30, 100, 100, 0, PLAYER_ACTION_CALL));

        std::list<unsigned> showList;
        determinePlayerNeedToShowCards(players, showList);

        printf("Scenario 3 (equal values): count=%zu\n", showList.size());
        bool ok = showList.size() == 3;
        printf("  %s\n", ok ? "PASS" : "FAIL");
        if (!ok) failures++;
    }

    // --- Scenario 4: lower value but greater contribution wins a side pot ---
    // P10 (last action): value 100, contributed 10
    // P20: value 50, contributed 100 -> in the level loop, pbet > level.second,
    // so the player is inserted into the show list.
    {
        std::list<MockPlayer> players;
        players.push_back(MockPlayer(10, 100, 100, 90, PLAYER_ACTION_CALL));
        players.push_back(MockPlayer(20, 50, 100, 0, PLAYER_ACTION_CALL));

        std::list<unsigned> showList;
        determinePlayerNeedToShowCards(players, showList);

        printf("Scenario 4 (higher contribution side pot): count=%zu\n", showList.size());
        bool ok = showList.size() == 2 && contains(showList, 10) && contains(showList, 20);
        printf("  %s\n", ok ? "PASS" : "FAIL");
        if (!ok) failures++;
    }

    if (failures > 0) {
        printf("\nTEST FAILED: %d scenario failures\n", failures);
        return 1;
    }

    printf("\nTEST PASSED: determinePlayerNeedToShowCards selects the correct show list\n");
    return 0;
}
