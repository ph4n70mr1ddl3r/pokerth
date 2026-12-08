// Test for setMySet() delta/accumulation semantics.
//
// setMySet(theValue) takes a DELTA (chips to add this action). It must
// accumulate into mySet (mySet += theValue) and deduct from myCash, while
// recording myLastRelativeSet = theValue. It must NOT overwrite mySet with the
// delta, because callers pass deltas like (highestSet - mySet) when chips were
// already committed earlier in the betting round (e.g. blinds).
//
#include <cstdio>
#include <cstdlib>

struct MockClientPlayer {
    int mySet{0};
    int myCash{1000};
    int myLastRelativeSet{0};

    int getMySet() const { return mySet; }
    int getMyCash() const { return myCash; }
    int getLastRelativeSet() const { return myLastRelativeSet; }
};

// Buggy: mySet = theValue (overwrites, loses previous round contribution)
static int processSetMySetBug(MockClientPlayer& p, int theValue) {
    if (theValue > p.myCash) theValue = p.myCash;
    if (theValue < 0) theValue = 0;
    p.myLastRelativeSet = theValue;
    p.mySet = theValue;  // BUG: overwrites instead of accumulating delta
    p.myCash -= theValue;
    if (p.myCash < 0) p.myCash = 0;
    return 0;
}

// Fixed: mySet += theValue (accumulates delta)
static int processSetMySetFixed(MockClientPlayer& p, int theValue) {
    if (theValue > p.myCash) theValue = p.myCash;
    if (theValue < 0) theValue = 0;
    p.myLastRelativeSet = theValue;
    p.mySet += theValue;  // FIX: accumulate delta
    p.myCash -= theValue;
    if (p.myCash < 0) p.myCash = 0;
    return 0;
}

int main()
{
    int failures = 0;

    printf("Testing setMySet() delta accumulation semantics\n\n");

    // --- Scenario 1: add delta on top of existing mySet (SB posts 10, then calls +30) ---
    printf("--- Scenario 1 (mySet=50, myCash=100, theValue=30 delta) ---\n");
    MockClientPlayer p1;
    p1.mySet = 50;
    p1.myCash = 100;

    int cashBefore1 = p1.myCash;
    int setBefore1 = p1.mySet;

    processSetMySetBug(p1, 30);
    printf("  Buggy: mySet=%d (overwrote to 30), myCash=%d (expected %d)\n",
           p1.mySet, p1.myCash, cashBefore1 - 30);
    if (p1.mySet == 30 && p1.myCash == cashBefore1 - 30) {
        printf("  BUG CONFIRMED: overwrite lost previous contribution (50)\n");
    } else {
        printf("  Bug NOT confirmed (unexpected)\n");
        failures++;
    }

    // Reset and test fix
    p1.mySet = setBefore1;
    p1.myCash = cashBefore1;
    processSetMySetFixed(p1, 30);
    printf("  Fixed: mySet=%d (expected %d), myCash=%d (expected %d)\n",
           p1.mySet, setBefore1 + 30, p1.myCash, cashBefore1 - 30);
    if (p1.mySet == setBefore1 + 30 && p1.myCash == cashBefore1 - 30) {
        printf("  PASS: Fixed code accumulates delta into mySet\n");
    } else {
        printf("  FAIL: Fix didn't work as expected\n");
        failures++;
    }

    // --- Scenario 2: delta larger than cash is clamped ---
    printf("\n--- Scenario 2 (mySet=50, myCash=100, theValue=200 delta, clamp to cash) ---\n");
    MockClientPlayer p2;
    p2.mySet = 50;
    p2.myCash = 100;

    int cashBefore2 = p2.myCash;
    int setBefore2 = p2.mySet;
    processSetMySetFixed(p2, 200);
    printf("  Fixed: mySet=%d (expected %d), myCash=%d (expected 0)\n",
           p2.mySet, setBefore2 + cashBefore2, p2.myCash);
    if (p2.mySet == setBefore2 + cashBefore2 && p2.myCash == 0) {
        printf("  PASS: clamp + accumulate works\n");
    } else {
        printf("  FAIL: clamp/accumulate incorrect\n");
        failures++;
    }

    // --- Scenario 3: negative delta clamped to 0 ---
    printf("\n--- Scenario 3 (mySet=50, myCash=100, theValue=-10) ---\n");
    MockClientPlayer p3;
    p3.mySet = 50;
    p3.myCash = 100;

    int cashBefore3 = p3.myCash;
    int setBefore3 = p3.mySet;
    processSetMySetFixed(p3, -10);
    printf("  Fixed: mySet=%d (expected %d), myCash=%d (expected %d)\n",
           p3.mySet, setBefore3, p3.myCash, cashBefore3);
    if (p3.mySet == setBefore3 && p3.myCash == cashBefore3) {
        printf("  PASS: negative clamped, no change\n");
    } else {
        printf("  FAIL: negative handling incorrect\n");
        failures++;
    }

    // --- Scenario 4: all-in delta equals remaining cash ---
    printf("\n--- Scenario 4 (mySet=50, myCash=30, theValue=30) ---\n");
    MockClientPlayer p4;
    p4.mySet = 50;
    p4.myCash = 30;

    int setBefore4 = p4.mySet;
    processSetMySetFixed(p4, 30);
    printf("  Fixed: mySet=%d (expected %d), myCash=%d (expected 0)\n",
           p4.mySet, setBefore4 + 30, p4.myCash);
    if (p4.mySet == setBefore4 + 30 && p4.myCash == 0) {
        printf("  PASS: all-in delta accumulates correctly\n");
    } else {
        printf("  FAIL: all-in incorrect\n");
        failures++;
    }

    printf("\n");
    if (failures > 0) {
        printf("TEST FAILED: %d scenario failures\n", failures);
        return 1;
    }

    printf("TEST PASSED: setMySet() delta accumulation semantics verified\n");
    return 0;
}
