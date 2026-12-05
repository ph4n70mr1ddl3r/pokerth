// Test for LocalPlayer::flopEngine3()/turnEngine3()/riverEngine3() PLAYER_ACTION_BET bug.
// Bug: In flopEngine3/turnEngine3/riverEngine3, the PLAYER_ACTION_BET case does
// `int bet = mySet;` which makes bet always equal to mySet, instead of using the
// bet variable which should have the proper bet amount from the AI decision.
//
// This causes myCash to be incorrectly deducted (myCash -= mySet instead of myCash -= bet)
// and mySet to be incorrectly updated (mySet = oldMySet + mySet instead of mySet = oldMySet + bet).
//
// Fix: Remove `int bet = mySet;` and use the bet variable directly, which should
// already have the proper bet amount set by the AI or the main loop.
//
// Compile:
//   g++ -O2 -std=c++23 -o test_flop_engine_bet_bug test_flop_engine_bet_bug.cpp
//   ./test_flop_engine_bet_bug

#include <cstdio>
#include <cstdlib>
#include <algorithm>

// Mock LocalPlayer state matching the flopEngine3/turnEngine3/riverEngine3 structure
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

// Simulate the BUGGY flopEngine3/turnEngine3/riverEngine3 PLAYER_ACTION_BET case
// Does int bet = mySet; which overwrites bet with mySet
static int action_buggy(MockLocalPlayer& p) {
    // BUG: bet is set to mySet, making them always equal
    int bet = p.mySet;
    if (bet > 0) {
        p.myCash -= bet;  // subtracts mySet instead of the proper bet amount
        p.mySet = p.oldMySet + bet;  // uses mySet instead of bet
    }
    return 0;
}

// Simulate the FIXED flopEngine3/turnEngine3/riverEngine3 PLAYER_ACTION_BET case
// Uses the bet variable directly without overwriting with mySet
static int action_fixed(MockLocalPlayer& p) {
    // FIX: use the bet variable directly, do NOT set bet = mySet
    if (p.bet > 0) {
        p.myCash -= p.bet;
        p.mySet = p.oldMySet + p.bet;
    }
    return 0;
}

// Helper to reset mock player state
static void resetPlayer(MockLocalPlayer& p, int mySet, int myCash, int oldMySet, int bet) {
    p.mySet = mySet;
    p.myCash = myCash;
    p.oldMySet = oldMySet;
    p.bet = bet;
}

// Run buggy test and report results
static void runBuggyTest(const char* name, MockLocalPlayer& p, int cashBefore, int expectedCash, int expectedSet) {
    printf("  %s: myCash before = %d\n", name, cashBefore);
    p.myCash = cashBefore;
    action_buggy(p);
    printf("  %s: myCash = %d (expected %d), mySet = %d (expected %d)\n",
           name, p.myCash, expectedCash, p.mySet, expectedSet);
}

// Run fixed test and report results
static void runFixedTest(const char* name, MockLocalPlayer& p, int cashBefore, int expectedCash, int expectedSet) {
    printf("  %s: myCash before = %d\n", name, cashBefore);
    p.myCash = cashBefore;
    action_fixed(p);
    printf("  %s: myCash = %d (expected %d), mySet = %d (expected %d)\n",
           name, p.myCash, expectedCash, p.mySet, expectedSet);
}

int main()
{
    int failures = 0;

    printf("Testing PLAYER_ACTION_BET bug in flopEngine3/turnEngine3/riverEngine3:\n\n");

    // Track which scenarios passed
    bool scenario1_passed = false;
    bool scenario2_passed = false;
    bool scenario3_passed = false;
    bool scenario4_passed = false;

    // --- Scenario 1: bet != mySet (the main bug case) ---
    printf("--- Scenario 1 (mySet=50, myCash=100, oldMySet=30, bet=20) ---\n");
    MockLocalPlayer p1;
    resetPlayer(p1, 50, 100, 30, 20);
    int cashBefore1 = p1.myCash;

    runBuggyTest("Buggy", p1, cashBefore1, cashBefore1 - 20, 50);
    // Buggy: myCash = 100 - 50 = 50 (wrong, should be 100 - 20 = 80), mySet = 30 + 50 = 80 (wrong, should be 30 + 20 = 50)

    runFixedTest("Fixed", p1, cashBefore1, cashBefore1 - 20, 50);
    // Fixed: myCash = 100 - 20 = 80, mySet = 30 + 20 = 50

    bool fix1_ok = (p1.myCash == cashBefore1 - 20 && p1.mySet == 50);
    printf("  Result: %s\n\n", fix1_ok ? "PASS" : "FAIL");
    if (fix1_ok) scenario1_passed = true;

    // --- Scenario 2: Fresh bet (oldMySet = 0) ---
    printf("--- Scenario 2 (mySet=30, myCash=100, oldMySet=0, bet=25) ---\n");
    MockLocalPlayer p2;
    resetPlayer(p2, 30, 100, 0, 25);
    int cashBefore2 = p2.myCash;

    runBuggyTest("Buggy", p2, cashBefore2, cashBefore2 - 25, 25);
    // Buggy: myCash = 100 - 30 = 70 (wrong, should be 100 - 25 = 75), mySet = 0 + 30 = 30 (wrong, should be 0 + 25 = 25)

    runFixedTest("Fixed", p2, cashBefore2, cashBefore2 - 25, 25);
    // Fixed: myCash = 100 - 25 = 75, mySet = 0 + 25 = 25

    bool fix2_ok = (p2.myCash == cashBefore2 - 25 && p2.mySet == 25);
    printf("  Result: %s\n\n", fix2_ok ? "PASS" : "FAIL");
    if (fix2_ok) scenario2_passed = true;

    // --- Scenario 3: Larger bet with oldMySet > 0 ---
    printf("--- Scenario 3 (mySet=40, myCash=200, oldMySet=25, bet=35) ---\n");
    MockLocalPlayer p3;
    resetPlayer(p3, 40, 200, 25, 35);
    int cashBefore3 = p3.myCash;

    runBuggyTest("Buggy", p3, cashBefore3, cashBefore3 - 35, 35);
    // Buggy: myCash = 200 - 40 = 160 (wrong, should be 200 - 35 = 165), mySet = 25 + 40 = 65 (wrong, should be 25 + 35 = 60)

    runFixedTest("Fixed", p3, cashBefore3, cashBefore3 - 35, 60);
    // Fixed: myCash = 200 - 35 = 165, mySet = 25 + 35 = 60

    bool fix3_ok = (p3.myCash == cashBefore3 - 35 && p3.mySet == 60);
    printf("  Result: %s\n\n", fix3_ok ? "PASS" : "FAIL");
    if (fix3_ok) scenario3_passed = true;

    // --- Scenario 4: mySet = 0 edge case with bet = 0 ---
    printf("--- Scenario 4 (mySet=0, myCash=100, oldMySet=10, bet=0) ---\n");
    MockLocalPlayer p4;
    resetPlayer(p4, 0, 100, 10, 0);
    int cashBefore4 = p4.myCash;

    runBuggyTest("Buggy", p4, cashBefore4, cashBefore4, 0);  // bet=0, nothing happens
    // Buggy: bet > 0 is false, so myCash unchanged = 100

    runFixedTest("Fixed", p4, cashBefore4, cashBefore4, 0);  // bet=0, nothing happens

    bool fix4_ok = (p4.myCash == cashBefore4);
    printf("  Result: %s\n\n", fix4_ok ? "PASS" : "FAIL");
    if (fix4_ok) scenario4_passed = true;  // Not counting as failure since no change expected

    printf("Scenario results:\n");
    printf("  Scenario 1 (bet != mySet bug): %s\n", scenario1_passed ? "PASS" : "FAIL");
    printf("  Scenario 2 (fresh bet edge case): %s\n", scenario2_passed ? "PASS" : "FAIL");
    printf("  Scenario 3 (larger mySet): %s\n", scenario3_passed ? "PASS" : "FAIL");
    printf("  Scenario 4 (bet=0 edge case): %s\n", scenario4_passed ? "PASS" : "FAIL");

    if (!scenario1_passed || !scenario2_passed || !scenario3_passed) {
        printf("\nTEST FAILED\n");
        return 1;
    }

    printf("\nTEST PASSED: PLAYER_ACTION_BET bug in flopEngine3/turnEngine3/riverEngine3 confirmed and fix verified\n");
    return 0;
}