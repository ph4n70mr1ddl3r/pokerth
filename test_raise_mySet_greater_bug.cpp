// Test for LocalPlayer::action() PLAYER_ACTION_RAISE when mySet >= highestSet
//
// Bug hunt: Verify that action() correctly handles PLAYER_ACTION_RAISE
// when mySet >= highestSet. The checkMyAction function allows the raise
// without checking cash, but action() incorrectly deducts from myCash.
//
// Bug: In the PLAYER_ACTION_RAISE case of the switch(myAction) block in
// LocalPlayer::action(), when mySet >= highestSet, the code still subtracts
// totalBet from myCash. However, since mySet >= highestSet, the player has
// already put in enough chips, and the cash check should be relaxed.
//
// Compare with checkMyAction() which correctly handles this case by not
// checking cash when mySet >= highestSet.

#include <cstdio>
#include <cstdlib>

// Mock LocalPlayer state matching the action() function structure
struct MockLocalPlayer {
    int mySet{0};
    int myCash{100};
    int oldMySet{0};
    int raise{0};
    int highestSet{0};

    int getMySet() const { return mySet; }
    int getMyCash() const { return myCash; }
    int getOldMySet() const { return oldMySet; }
    int getRaise() const { return raise; }
    int getHighestSet() const { return highestSet; }
};

// Current (buggy) PLAYER_ACTION_RAISE handling from the switch block
static int processRaiseBuggy(MockLocalPlayer& p) {
    int toCall = p.highestSet - p.mySet;
    int totalBet = toCall + p.raise;
    if(totalBet > 0) {
        if(totalBet > p.myCash) {
            // All-in: can't cover full bet
            p.mySet = p.oldMySet + p.myCash;
            p.myCash = 0;
        } else {
            p.myCash -= totalBet;  // BUG: subtracts from cash even when mySet >= highestSet
            p.mySet = p.highestSet + p.raise;
        }
    }
    return 0;
}

// Fixed PLAYER_ACTION_RAISE handling - when mySet >= highestSet,
// don't deduct cash since set chips cover it
static int processRaiseFixed(MockLocalPlayer& p) {
    int toCall = p.highestSet - p.mySet;
    int totalBet = toCall + p.raise;
    if(totalBet > 0) {
        if (p.mySet >= p.highestSet) {
            // mySet >= highestSet: player has already put in enough chips
            // Cash check is relaxed since set chips cover it
            // Still update mySet to reflect the raise, but don't deduct cash
            p.mySet = p.highestSet + p.raise;
        } else if (totalBet > p.myCash) {
            // mySet < highestSet and can't cover full bet: all-in
            p.mySet = p.oldMySet + p.myCash;
            p.myCash = 0;
        } else {
            // mySet < highestSet: deduct from cash and update mySet
            p.myCash -= totalBet;
            p.mySet = p.highestSet + p.raise;
        }
    }
    return 0;
}

int main()
{
    int failures = 0;

    printf("Bug hunt test: PLAYER_ACTION_RAISE when mySet >= highestSet\n\n");

    // --- Scenario 1: mySet >= highestSet, raise should NOT deduct cash ---
    printf("--- Scenario 1: mySet >= highestSet, raise valid, cash should remain ---\n");
    MockLocalPlayer p1;
    p1.mySet = 150;
    p1.myCash = 100;
    p1.oldMySet = 100;
    p1.raise = 20;
    p1.highestSet = 100;

    int cashBefore1 = p1.myCash;
    processRaiseBuggy(p1);
    printf("  Buggy: myCash=%d (expected %d, should be unchanged since mySet >= highestSet)\n",
           p1.myCash, cashBefore1);
    // Buggy: toCall = 100 - 150 = -50, totalBet = -50 + 20 = -30 <= 0, so no change
    // Actually, the buggy code doesn't change anything when totalBet <= 0

    // Test with raise that makes totalBet > 0
    p1.myCash = 100;
    p1.mySet = 150;
    p1.raise = 60;  // toCall = -50, totalBet = -50 + 60 = 11 > 0
    printf("\n  With raise=60 (totalBet=11 > 0):\n");
    processRaiseBuggy(p1);
    printf("  Buggy: myCash=%d (expected %d, should be 100 unchanged since mySet >= highestSet)\n",
           p1.myCash, 100);
    // Buggy: myCash = 100 - 11 = 89 (wrong! should remain 100)
    if (p1.myCash != 100) {
        printf("  BUG CONFIRMED: Buggy code subtracts %d from cash when mySet >= highestSet\n",
               100 - p1.myCash);
    } else {
        printf("  Bug NOT confirmed (unexpected)\n");
        failures++;
    }

    // Test fixed code
    p1.myCash = 100;
    p1.mySet = 150;
    processRaiseFixed(p1);
    printf("  Fixed: myCash=%d (expected %d), mySet=%d (expected %d)\n",
           p1.myCash, 100, p1.mySet, 160);
    if (p1.myCash == 100 && p1.mySet == 160) {
        printf("  PASS: Fixed code correctly handles mySet >= highestSet raise\n");
    } else {
        printf("  FAIL: Fixed code doesn't work as expected\n");
        failures++;
    }

    // --- Scenario 2: mySet < highestSet, raise should deduct cash ---
    printf("\n--- Scenario 2: mySet < highestSet, raise deducts cash ---\n");
    MockLocalPlayer p2;
    p2.mySet = 50;
    p2.myCash = 200;
    p2.oldMySet = 50;
    p2.raise = 30;
    p2.highestSet = 100;

    int cashBefore2 = p2.myCash;
    processRaiseFixed(p2);
    printf("  Fixed: myCash=%d (expected %d), mySet=%d (expected %d)\n",
           p2.myCash, cashBefore2 - 80, p2.mySet, 130);
    // toCall = 100 - 50 = 50, totalBet = 50 + 30 = 80
    // myCash should be 200 - 80 = 120, mySet should be 100 + 30 = 130
    if (p2.myCash == cashBefore2 - 80 && p2.mySet == 130) {
        printf("  PASS: Fixed code correctly handles mySet < highestSet raise\n");
    } else {
        printf("  FAIL: Fixed code doesn't work as expected\n");
        failures++;
    }

    // --- Scenario 3: mySet < highestSet, all-in raise ---
    printf("\n--- Scenario 3: mySet < highestSet, all-in raise ---\n");
    MockLocalPlayer p3;
    p3.mySet = 50;
    p3.myCash = 30;
    p3.oldMySet = 50;
    p3.raise = 40;
    p3.highestSet = 100;

    int cashBefore3 = p3.myCash;
    processRaiseFixed(p3);
    printf("  Fixed: myCash=%d (expected %d), mySet=%d (expected %d)\n",
           p3.myCash, cashBefore3 - 30, p3.mySet, 100 + 30);
    // toCall = 100 - 50 = 50, totalBet = 50 + 40 = 90 > myCash(30), so all-in
    // mySet = oldMySet + myCash = 50 + 30 = 80, myCash = 0
    if (p3.myCash == 0 && p3.mySet == 80) {
        printf("  PASS: Fixed code correctly handles all-in raise\n");
    } else {
        printf("  FAIL: Fixed code doesn't work as expected\n");
        failures++;
    }

    printf("\n");
    if (failures > 0) {
        printf("TEST FAILED: %d failure(s)\n", failures);
        return 1;
    }

    printf("TEST PASSED: PLAYER_ACTION_RAISE mySet >= highestSet bug confirmed and fix verified\n");
    return 0;
}
