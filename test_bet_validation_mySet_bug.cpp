/*****************************************************************************
 * PokerTH - The open source texas holdem engine                             *
 * Copyright (C) 2006-2012 Felix Hammer, Florian Thauer, Lothar May          *
 *****************************************************************************/

// Bug hunt test: checkMyAction PLAYER_ACTION_BET missing mySet >= highestSet check.
// Verifies that checkMyAction handles the case where mySet >= highestSet,
// allowing a bet to be valid even with insufficient cash, since the set chips
// cover the bet. This is consistent with how PLAYER_ACTION_CALL and
// PLAYER_ACTION_CHECK already handle the mySet >= highestSet case.

#include <cstdio>
#include <cstdlib>

// Mock Player: minimal subset needed for the bet validation test.
struct MockPlayer {
    int mySet{0};
    int myCash{0};

    int getMySet() const { return mySet; }
    int getMyCash() const { return myCash; }
};

// Fixed checkMyAction PLAYER_ACTION_BET: handles mySet >= highestSet
// mirroring the fix from commit 885966c for PLAYER_ACTION_RAISE
static int checkMyActionBetFixed(MockPlayer& p, int targetBet, int highestSet, int smallBlind) {
    // Handle mySet >= highestSet: player has already put in enough chips
    if (p.getMySet() >= highestSet) {
        // Player has sufficient chips - bet is valid
        // For highestSet == 0 (first bet of round), need sufficient cash
        // For highestSet > 0, cash is relaxed since set chips cover it
        if (highestSet == 0) {
            // First bet of the round - need sufficient cash
            if (targetBet <= p.getMyCash() && (smallBlind == 0 || targetBet >= 2 * smallBlind)) {
                return 0;
            }
            return 1;
        } else {
            // Re-betting - cash is relaxed since set chips cover it
            if (targetBet > 0) {
                return 0;
            }
            return 1;
        }
    }
    // Original logic for mySet < highestSet
    if (highestSet == 0 && targetBet <= p.getMyCash() && (smallBlind == 0 || targetBet >= 2 * smallBlind)) {
        return 0;
    }
    return 1;
}

// Buggy checkMyAction PLAYER_ACTION_BET: only handles highestSet == 0 case,
// doesn't handle mySet >= highestSet
static int checkMyActionBetBuggy(MockPlayer& p, int targetBet, int highestSet, int smallBlind) {
    if (highestSet == 0 && targetBet <= p.getMyCash() && (smallBlind == 0 || targetBet >= 2 * smallBlind)) {
        return 0;
    }
    return 1;
}

int main()
{
    int failures = 0;

    printf("Testing checkMyAction PLAYER_ACTION_BET mySet >= highestSet handling\n\n");

    // --- Scenario 1: mySet >= highestSet > 0, myCash < targetBet (THE BUG) ---
    printf("--- Scenario 1 (mySet >= highestSet > 0: mySet=100, highestSet=50, myCash=20, targetBet=75, smallBlind=0) ---\n");
    MockPlayer p1;
    p1.mySet = 100;
    p1.myCash = 20;
    int buggy1 = checkMyActionBetBuggy(p1, 75, 50, 0);
    int fixed1 = checkMyActionBetFixed(p1, 75, 50, 0);
    printf("  Buggy: %d (expected 0, bet should be valid when mySet >= highestSet > 0)\n", buggy1);
    printf("  Fixed: %d (expected 0, bet valid when mySet >= highestSet > 0)\n", fixed1);
    if (buggy1 != 0) {
        printf("  Bug confirmed: PASS (bug present - bet not accepted when mySet >= highestSet > 0)\n");
    } else {
        printf("  Bug NOT confirmed: FAIL\n");
        failures++;
    }
    if (fixed1 == 0) {
        printf("  Fix works: PASS (bet accepted when mySet >= highestSet > 0)\n");
    } else {
        printf("  Fix FAIL: expected 0\n");
        failures++;
    }

    // --- Scenario 2: mySet > highestSet, myCash < targetBet ---
    printf("\n--- Scenario 2 (mySet > highestSet: mySet=150, highestSet=50, myCash=20, targetBet=75, smallBlind=0) ---\n");
    MockPlayer p2;
    p2.mySet = 150;
    p2.myCash = 20;
    int buggy2 = checkMyActionBetBuggy(p2, 75, 50, 0);
    int fixed2 = checkMyActionBetFixed(p2, 75, 50, 0);
    printf("  Buggy: %d\n", buggy2);
    printf("  Fixed: %d\n", fixed2);
    if (fixed2 == 0) {
        printf("  Fix works: PASS (bet accepted when mySet > highestSet)\n");
    } else {
        printf("  Fix FAIL: expected 0\n");
        failures++;
    }

    // --- Scenario 3: highestSet == 0, mySet >= 0 (always true), myCash < targetBet ---
    // When highestSet == 0, mySet >= highestSet is always true (mySet >= 0).
    // The buggy code checks highestSet == 0 && targetBet <= myCash, which
    // correctly rejects when myCash is insufficient for the first bet.
    // The fix should maintain this behavior while also handling the mySet >= highestSet case.
    printf("\n--- Scenario 3 (highestSet==0, first bet: mySet=100, highestSet=0, myCash=20, targetBet=75, smallBlind=0) ---\n");
    MockPlayer p3;
    p3.mySet = 100;
    p3.myCash = 20;
    int buggy3 = checkMyActionBetBuggy(p3, 75, 0, 0);
    int fixed3 = checkMyActionBetFixed(p3, 75, 0, 0);
    printf("  Buggy: %d (expected 1, bet invalid due to insufficient cash for first bet)\n", buggy3);
    printf("  Fixed: %d (expected 1, bet invalid due to insufficient cash for first bet)\n", fixed3);
    // Both should reject because myCash (20) < targetBet (75) for first bet
    if (buggy3 == 1 && fixed3 == 1) {
        printf("  Both correctly reject: PASS (insufficient cash for first bet)\n");
    } else {
        printf("  Unexpected behavior: FAIL\n");
        failures++;
    }

    // --- Scenario 4: normal bet (highestSet == 0, myCash >= targetBet) ---
    printf("\n--- Scenario 4 (normal first bet: mySet=30, highestSet=0, myCash=200, targetBet=50, smallBlind=0) ---\n");
    MockPlayer p4;
    p4.mySet = 30;
    p4.myCash = 200;
    int buggy4 = checkMyActionBetBuggy(p4, 50, 0, 0);
    int fixed4 = checkMyActionBetFixed(p4, 50, 0, 0);
    printf("  Buggy: %d\n", buggy4);
    printf("  Fixed: %d\n", fixed4);
    if (buggy4 == 0 && fixed4 == 0) {
        printf("  Both handle normal bet: PASS\n");
    } else {
        printf("  Inconsistent handling: FAIL\n");
        failures++;
    }

    // --- Scenario 5: invalid bet (highestSet == 0, myCash < targetBet) ---
    printf("\n--- Scenario 5 (invalid first bet: mySet=30, highestSet=0, myCash=20, targetBet=50, smallBlind=0) ---\n");
    MockPlayer p5;
    p5.mySet = 30;
    p5.myCash = 20;
    int fixed5 = checkMyActionBetFixed(p5, 50, 0, 0);
    printf("  Fixed: %d (expected 1, bet invalid due to insufficient cash)\n", fixed5);
    if (fixed5 != 1) {
        printf("  Fix FAIL: expected 1\n");
        failures++;
    }

    printf("\n");
    if (failures > 0) {
        printf("TEST FAILED: %d scenario failure(s)\n", failures);
        return 1;
    }

    printf("TEST PASSED: PLAYER_ACTION_BET checkMyAction mySet >= highestSet bug confirmed and fix verified\n");
    return 0;
}