// Test for LocalPlayer/ClientPlayer::setMySet() delta accumulation bug.
//
// Bug: setMySet() receives a delta (chips to add this action) but stores it as
// the absolute mySet ("mySet = theValue"). When a player has already posted
// chips this round (e.g. small blind) and then calls, the previous contribution
// is lost from mySet. Cash is deducted correctly (delta), so mySet and cash
// diverge and the pot/board accounting becomes wrong.
//
// Example: SB posts 10 (mySet=10, cash=990). SB calls BB=20 by calling
// setMySet(highestSet - mySet) = setMySet(10). Correct result: mySet=20,
// cash=980. Buggy result: mySet=10 (overwritten), cash=980.

#include <cstdio>

struct PlayerState {
    int mySet{0};
    int myCash{0};
    int myLastRelativeSet{0};

    // Buggy (current): overwrites mySet with the delta.
    void setMySetBuggy(int theValue) {
        if (theValue > myCash) theValue = myCash;
        if (theValue < 0) theValue = 0;
        myLastRelativeSet = theValue;
        mySet = theValue;
        myCash -= theValue;
        if (myCash < 0) myCash = 0;
    }

    // Fixed: accumulates the delta into mySet.
    void setMySetFixed(int theValue) {
        if (theValue > myCash) theValue = myCash;
        if (theValue < 0) theValue = 0;
        myLastRelativeSet = theValue;
        mySet += theValue;
        myCash -= theValue;
        if (myCash < 0) myCash = 0;
    }
};

static int runScenario(const char* name, void (PlayerState::*fn)(int))
{
    int failures = 0;

    // Scenario A: small blind posts 10, then calls to 20.
    {
        PlayerState p;
        p.myCash = 1000;
        p.mySet = 0;
        (p.*fn)(10); // post SB
        int toCall = 20 - p.mySet;
        (p.*fn)(toCall); // call BB

        const int expSet = 20;
        const int expCash = 980;
        const int expLast = 10;
        if (p.mySet != expSet || p.myCash != expCash || p.myLastRelativeSet != expLast) {
            printf("  FAIL %s A (SB post then call): mySet=%d (exp %d), myCash=%d (exp %d), lastRel=%d (exp %d)\n",
                   name, p.mySet, expSet, p.myCash, expCash, p.myLastRelativeSet, expLast);
            failures++;
        } else {
            printf("  PASS %s A (SB post then call)\n", name);
        }
    }

    // Scenario B: post BB 20, then face raise to 60 and call (add 40).
    {
        PlayerState p;
        p.myCash = 1000;
        p.mySet = 0;
        (p.*fn)(20); // post BB
        int toCall = 60 - p.mySet;
        (p.*fn)(toCall); // call raise

        const int expSet = 60;
        const int expCash = 940;
        if (p.mySet != expSet || p.myCash != expCash) {
            printf("  FAIL %s B (BB then call raise): mySet=%d (exp %d), myCash=%d (exp %d)\n",
                   name, p.mySet, expSet, p.myCash, expCash);
            failures++;
        } else {
            printf("  PASS %s B (BB then call raise)\n", name);
        }
    }

    // Scenario C: all-in from SB after posting (delta = remaining cash).
    {
        PlayerState p;
        p.myCash = 1000;
        p.mySet = 0;
        (p.*fn)(10); // post SB
        int allInDelta = p.myCash; // call all-in for remaining
        (p.*fn)(allInDelta);

        const int expSet = 1000;
        const int expCash = 0;
        if (p.mySet != expSet || p.myCash != expCash) {
            printf("  FAIL %s C (SB then all-in): mySet=%d (exp %d), myCash=%d (exp %d)\n",
                   name, p.mySet, expSet, p.myCash, expCash);
            failures++;
        } else {
            printf("  PASS %s C (SB then all-in)\n", name);
        }
    }

    return failures;
}

int main()
{
    printf("Testing setMySet() delta accumulation (SB-call regression)\n\n");

    printf("Buggy version (expects failures):\n");
    int buggyFailures = runScenario("buggy", &PlayerState::setMySetBuggy);
    printf("Buggy failures: %d\n\n", buggyFailures);

    printf("Fixed version (expects passes):\n");
    int fixedFailures = runScenario("fixed", &PlayerState::setMySetFixed);
    printf("Fixed failures: %d\n\n", fixedFailures);

    if (buggyFailures == 0) {
        printf("ERROR: buggy version did not expose the bug\n");
        return 1;
    }
    if (fixedFailures != 0) {
        printf("ERROR: fixed version still failing\n");
        return 1;
    }

    printf("TEST PASSED: bug exposed and fix verified\n");
    return 0;
}
