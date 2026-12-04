// Test for PLAYER_ACTION_BET edge case: bet initialization when mySet changes
// between engine functions and the action() switch case.
//
// This verifies that the bet initialization logic correctly uses the current
// mySet value, not a stale value from before engine functions ran.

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

// Scenario: Engine functions modify mySet before the PLAYER_ACTION_BET switch
// This tests that bet initialization uses the (possibly modified) mySet value
int main()
{
    int failures = 0;

    printf("Bug hunt test: PLAYER_ACTION_BET bet initialization edge case\n\n");

    // --- Scenario: mySet modified by engine functions before action() ---
    printf("--- Scenario (mySet=50 initially, modified to 75 by engine, bet=0) ---\n");
    MockLocalPlayer p;
    p.mySet = 50;
    p.myCash = 100;
    p.oldMySet = 30;
    p.bet = 0;

    // Simulate engine functions modifying mySet
    p.mySet = 75;  // Engine changed mySet from 50 to 75

    // Test fixed code - should initialize bet from the MODIFIED mySet=75
    int cashBefore = p.myCash;
    action_fixed(p);
    printf("  Fixed: myCash=%d (expected %d), mySet=%d (expected %d)\n",
           p.myCash, cashBefore - 75, p.mySet, p.oldMySet + 75);
    // Expected: bet initialized to 75 (current mySet), so myCash -= 75 = 25, mySet = 30 + 75 = 105
    if (p.myCash == cashBefore - 75 && p.mySet == 105) {
        printf("  PASS: Fixed code correctly initializes bet from modified mySet\n");
    } else {
        printf("  FAIL: Fixed code didn't initialize bet from modified mySet\n");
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
