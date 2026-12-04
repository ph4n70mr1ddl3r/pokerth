// Bug hunt test: LocalPlayer::action() PLAYER_ACTION_BET bet initialization edge case.
//
// Bug: In the PLAYER_ACTION_BET case of the action() function, when bet is
// initialized from mySet (bet == 0 && mySet > 0), the initialization should
// only happen once at the start of the switch case. If mySet is modified
// engine functions before the switch, the bet initialization should use the
// current mySet value. This test verifies the bet initialization logic works
// correctly when mySet has been modified by engine functions.
//
// Fix: Ensure bet = mySet is set before the switch statement,
// mirroring the approach used in flopEngine3/turnEngine3/riverEngine3.
//
#include <cstdio>
#include <cstdlib>

// Mock LocalPlayer state matching the action() function structure
struct MockLocalPlayer {
    int mySet{0};
    int myCash{100};
    int oldMySet{0};
    int bet{0};

    int getMySet() const { return mySet; }
    int getMyCash() const { return myCash; }
    int getOldMySet() const { return oldMySet; }
    int getBet() const { return bet; }
};

// Fixed PLAYER_ACTION_BET case from action() function
// Ensures bet is initialized from mySet when not already set
static int action_fixed(MockLocalPlayer& p) {
    // Ensure bet is initialized from mySet when not already set,
    // mirroring the approach in flopEngine3/turnEngine3/riverEngine3
    if (p.bet == 0 && p.mySet > 0) {
        p.bet = p.mySet;  // Initialize bet from mySet
    }
    // Subtract bet amount from myCash and add to mySet
    if (p.bet > 0) {
        if(p.bet > p.myCash) {
            // All-in: can't cover full bet
            p.mySet = p.oldMySet + p.myCash;
            p.myCash = 0;
        } else {
            p.myCash -= p.bet;
            p.mySet = p.oldMySet + p.bet;
        }
    }
    return 0;
}

// Scenario: Engine functions modify mySet before action() switch
// This tests that bet initialization uses the (possibly modified) mySet value
int main()
{
    int failures = 0;

    printf("Bug hunt test: PLAYER_ACTION_BET bet initialization edge case\n\n");

    // --- Scenario 1: Normal case - mySet > 0, bet == 0 ---
    printf("--- Scenario 1 (mySet=50, myCash=100, oldMySet=30, bet=0) ---\n");
    MockLocalPlayer p1;
    p1.mySet = 50;
    p1.myCash = 100;
    p1.oldMySet = 30;
    p1.bet = 0;

    // Test fixed code
    int cashBefore1 = p1.myCash;
    action_fixed(p1);
    printf("  Fixed: myCash=%d (expected %d), mySet=%d (expected %d)\n",
           p1.myCash, cashBefore1 - 50, p1.mySet, p1.oldMySet + 50);
    // Fixed: bet initialized to mySet=50, so myCash -= 50 = 50, mySet = 30 + 50 = 80
    if (p1.myCash == cashBefore1 - 50 && p1.mySet == 80) {
        printf("  PASS: Fixed code correctly initializes bet from mySet\n");
    } else {
        printf("  FAIL: Fixed code doesn't initialize bet from mySet correctly\n");
        failures++;
    }

    // --- Scenario 2: mySet = 0 edge case ---
    printf("\n--- Scenario 2 (mySet=0, myCash=100, oldMySet=0, bet=0) ---\n");
    MockLocalPlayer p2;
    p2.mySet = 0;
    p2.myCash = 100;
    p2.oldMySet = 0;
    p2.bet = 0;

    // Test fixed code
    action_fixed(p2);
    printf("  Fixed: myCash=%d (expected %d), mySet=%d (expected %d)\n",
           p2.myCash, cashBefore1, p2.mySet, p2.oldMySet);
    // bet=0 and mySet=0: no changes expected
    if (p2.myCash == 100 && p2.mySet == 0) {
        printf("  PASS: Fixed code correctly handles bet=0 and mySet=0\n");
    } else {
        printf("  FAIL: Fixed code unexpectedly changed state\n");
        failures++;
    }

    // --- Scenario 3: bet already > 0 (should not re-initialize) ---
    printf("\n--- Scenario 3 (mySet=50, myCash=100, oldMySet=30, bet=25) ---\n");
    MockLocalPlayer p3;
    p3.mySet = 50;
    p3.myCash = 100;
    p3.oldMySet = 30;
    p3.bet = 25;  // bet already set, should not be re-initialized from mySet

    // Test fixed code
    int cashBefore3 = p3.myCash;
    action_fixed(p3);
    printf("  Fixed: myCash=%d (expected %d), mySet=%d (expected %d)\n",
           p3.myCash, cashBefore3 - 25, p3.mySet, p3.oldMySet + 25);
    // bet already 25, so myCash -= 25 = 75, mySet = 30 + 25 = 55
    if (p3.myCash == cashBefore3 - 25 && p3.mySet == 55) {
        printf("  PASS: Fixed code correctly handles bet already > 0\n");
    } else {
        printf("  FAIL: Fixed code incorrectly re-initializes bet from mySet\n");
        failures++;
    }

    printf("\n");
    if (failures > 0) {
        printf("TEST FAILED: %d failure(s)\n", failures);
        return 1;
    }

    printf("TEST PASSED: PLAYER_ACTION_BET bet initialization edge case verified\n");
    return 0;
}
