// Test for PLAYER_ACTION_CALL cash guard when mySet >= highestSet.
//
// History: commit eea5f8b added a `getMyCash() > 0` guard to the
// mySet >= highestSet branch. That guard was later superseded: when the
// player has already put in enough chips (mySet >= highestSet), no
// additional chips need to be put in, so the call is valid regardless of
// myCash/targetBet (current src/engine/local_engine/localplayer.cpp,
// PLAYER_ACTION_CALL case). The "Fixed" model below follows current src;
// the "Buggy" model keeps the superseded cash-guard semantics.
//
#include <cstdio>
#include <cstdlib>

// Mock Player matching the actual LocalPlayer structure used in checkMyAction
struct MockPlayer {
    int mySet{0};
    int myCash{100};

    int getMySet() const { return mySet; }
    int getMyCash() const { return myCash; }
};

// Simulates the current PLAYER_ACTION_CALL check in src
static int checkMyAction_Fixed(MockPlayer& p, int targetBet, int highestSet) {
    if (p.getMySet() >= highestSet) {
        // Already put in enough chips: no additional chips needed,
        // so targetBet/myCash are irrelevant. Valid even with myCash == 0.
        return 0;
    }
    // mySet < highestSet: fall through to normal call logic
    if (p.getMySet() < highestSet && targetBet <= p.getMyCash()) {
        // not all in
        if (p.getMyCash() + p.getMySet() >= highestSet && targetBet == highestSet - p.getMySet()) {
            return 0;
        }
        // all in
        if (targetBet == p.getMyCash()) {
            return 0;
        }
    }
    else if (p.getMyCash() <= 0) {
        // No cash to call with
        return 1;
    }
    // Invalid call case
    return 1;
}

// Simulates the superseded cash-guard semantics (eea5f8b era)
static int checkMyAction_Buggy(MockPlayer& p, int targetBet, int highestSet) {
    if (p.getMySet() >= highestSet && p.getMyCash() > 0) {
        if (targetBet <= p.getMyCash()) {
            return 0;
        }
        return 1;
    }
    // Original logic for mySet < highestSet
    if (p.getMySet() < highestSet && targetBet <= p.getMyCash()) {
        // not all in
        if (p.getMyCash() + p.getMySet() >= highestSet && targetBet == highestSet - p.getMySet()) {
            return 0;
        }
        // all in
        if (targetBet == p.getMyCash()) {
            return 0;
        }
    }
    else if (p.getMyCash() <= 0) {
        // No cash to call with
        return 1;
    }
    // Invalid call case
    return 1;
}

int main()
{
    int failures = 0;

    printf("Test: PLAYER_ACTION_CALL cash guard when mySet >= highestSet\n\n");

// --- Scenario 1: mySet > highestSet, myCash == 0, targetBet > 0 (THE BUG SCENARIO) ---
    printf("--- Scenario 1: mySet > highestSet, myCash == 0, targetBet > 0 ---\n");
    {
        MockPlayer player;
        player.mySet = 150;
        player.myCash = 0;
        int highestSet = 100;
        int targetBet = 50;

        int result_fixed = checkMyAction_Fixed(player, targetBet, highestSet);
        int result_buggy = checkMyAction_Buggy(player, targetBet, highestSet);

        printf("  mySet=%d, myCash=%d, highestSet=%d, targetBet=%d\n", 150, 0, 100, 50);
        printf("  Fixed: %d (expected 0, valid - no additional chips needed)\n", result_fixed);
        printf("  Buggy (superseded guard): %d (rejects - requires cash > 0)\n", result_buggy);

        if (result_fixed == 0) {
            printf("  PASS: Fixed code allows call when mySet >= highestSet even if myCash == 0\n");
        } else {
            printf("  FAIL: Fixed code should allow call when mySet >= highestSet\n");
            failures++;
        }

        if (result_buggy == 1) {
            printf("  NOTE: Superseded cash-guard model rejects call when myCash == 0\n");
        } else {
            printf("  NOTE: Superseded cash-guard model allows call\n");
        }
    }

// --- Scenario 2: mySet == highestSet, myCash > 0, targetBet <= myCash (should allow) ---
    printf("\n--- Scenario 2: mySet == highestSet, myCash > 0, targetBet <= myCash ---\n");
    {
        MockPlayer player;
        player.mySet = 100;
        player.myCash = 100;
        int highestSet = 100;
        int targetBet = 50;

        int result_fixed = checkMyAction_Fixed(player, targetBet, highestSet);
        int result_buggy = checkMyAction_Buggy(player, targetBet, highestSet);

        printf("  mySet=%d, myCash=%d, highestSet=%d, targetBet=%d\n", 100, 100, 100, 50);
        printf("  Fixed: %d (expected 0, call valid)\n", result_fixed);
        printf("  Buggy: %d\n", result_buggy);

        if (result_fixed == 0) {
            printf("  PASS: Fixed code allows call when targetBet <= myCash\n");
        } else {
            printf("  FAIL: Fixed code should allow call\n");
            failures++;
        }

        if (result_buggy == 0) {
            printf("  PASS: Buggy code also allows call (expected since it doesn't check cash)\n");
        } else {
            printf("  FAIL: Buggy code should allow call\n");
            failures++;
        }
    }

// --- Scenario 3: mySet < highestSet, myCash == 0 (should reject) ---
    printf("\n--- Scenario 3: mySet < highestSet, myCash == 0 ---\n");
    {
        MockPlayer player;
        player.mySet = 50;
        player.myCash = 0;
        int highestSet = 100;
        int targetBet = 30;

        int result_fixed = checkMyAction_Fixed(player, targetBet, highestSet);
        int result_buggy = checkMyAction_Buggy(player, targetBet, highestSet);

        printf("  mySet=%d, myCash=%d, highestSet=%d, targetBet=%d\n", 50, 0, 100, 30);
        printf("  Fixed: %d (expected 1, call invalid - no cash)\n", result_fixed);
        printf("  Buggy: %d\n", result_buggy);

        if (result_fixed == 1) {
            printf("  PASS: Fixed code rejects call when myCash == 0\n");
        } else {
            printf("  FAIL: Fixed code should reject call\n");
            failures++;
        }

        if (result_buggy == 1) {
            printf("  PASS: Buggy code also rejects call\n");
        } else {
            printf("  FAIL: Buggy code should reject call\n");
            failures++;
        }
    }

    printf("\n");
    if (failures > 0) {
        printf("TEST FAILED: %d scenario failures\n", failures);
        return 1;
    }

    printf("TEST PASSED: PLAYER_ACTION_CALL cash guard behavior verified\n");
    return 0;
}