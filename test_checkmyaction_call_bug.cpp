// Test for checkMyAction PLAYER_ACTION_CALL fix:
// Change the condition from targetBet == highestSet - mySet
// to targetBet >= highestSet - mySet && myCash + mySet >= highestSet

#include <cstdio>
#include <cstdlib>

// Original (buggy) checkMyAction PLAYER_ACTION_CALL implementation
int checkMyActionCall_buggy(int mySet, int myCash, int highestSet, int targetBet) {
    if (mySet >= highestSet) {
        return 0;  // call valid, no chips needed
    }
    else if(myCash > 0 && targetBet <= myCash) {
        // not all in
        if(myCash + mySet >= highestSet && targetBet == highestSet - mySet) {
            return 0;
        }
        // all in
        if(targetBet == myCash) {
            return 0;
        }
    }
    else if(myCash <= 0) {
        return 1;
    }
    return 1;
}

// Fixed checkMyAction PLAYER_ACTION_CALL implementation
// Fix: allow call when player can afford it (myCash + mySet >= highestSet)
// and targetBet is at least the call amount (targetBet >= highestSet - mySet)
int checkMyActionCall_fixed(int mySet, int myCash, int highestSet, int targetBet) {
    if (mySet >= highestSet) {
        return 0;  // call valid, no chips needed
    }
    else if(myCash > 0 && targetBet <= myCash) {
        // not all in - player has enough cash
        if(myCash + mySet >= highestSet && targetBet >= highestSet - mySet) {
            return 0;  // call valid - player can afford and bets enough
        }
        // all in
        if(targetBet == myCash) {
            return 0;
        }
    }
    else if(myCash <= 0) {
        return 1;
    }
    return 1;
}

int main()
{
    int failures = 0;
    
    printf("Testing checkMyAction PLAYER_ACTION_CALL bug fix\n\n");
    
    // Scenario 1: mySet < highestSet, myCash > 0, targetBet == highestSet - mySet (exact call)
    printf("--- Scenario 1 (exact call: mySet=50, myCash=100, highestSet=100, targetBet=50) ---\n");
    {
        int result_buggy = checkMyActionCall_buggy(50, 100, 100, 50);
        int result_fixed = checkMyActionCall_fixed(50, 100, 100, 50);
        printf("  Buggy: %s\n", result_buggy == 0 ? "call allowed" : "call rejected");
        printf("  Fixed: %s\n", result_fixed == 0 ? "call allowed" : "call rejected");
        if (result_buggy != result_fixed) {
            printf("  DIFFERENCE: buggy and fixed give different results\n");
            failures++;
        }
    }
    
    // Scenario 2: mySet < highestSet, myCash > 0, targetBet < highestSet - mySet
    // (player bets less than needed to call)
    printf("\n--- Scenario 2 (under-bet: mySet=50, myCash=100, highestSet=100, targetBet=30) ---\n");
    {
        int result_buggy = checkMyActionCall_buggy(50, 100, 100, 30);
        int result_fixed = checkMyActionCall_fixed(50, 100, 100, 30);
        printf("  Buggy: %s\n", result_buggy == 0 ? "call allowed" : "call rejected");
        printf("  Fixed: %s\n", result_fixed == 0 ? "call allowed" : "call rejected");
        // Fixed should reject since targetBet (30) < highestSet - mySet (50)
        if (result_fixed != 1) {
            printf("  FIX FAIL: fixed should reject under-bet but allowed\n");
            failures++;
        }
    }
    
    // Scenario 3: mySet < highestSet, myCash > 0, targetBet > highestSet - mySet
    // (player bets more than needed to call)
    printf("\n--- Scenario 3 (over-bet: mySet=50, myCash=100, highestSet=100, targetBet=70) ---\n");
    {
        int result_buggy = checkMyActionCall_buggy(50, 100, 100, 70);
        int result_fixed = checkMyActionCall_fixed(50, 100, 100, 70);
        printf("  Buggy: %s\n", result_buggy == 0 ? "call allowed" : "call rejected");
        printf("  Fixed: %s\n", result_fixed == 0 ? "call allowed" : "call rejected");
        // Fixed should reject since targetBet (70) > highestSet - mySet (50) but <= myCash (100)
        // Actually, fixed should allow since targetBet (70) >= highestSet - mySet (50) && myCash + mySet (150) >= highestSet (100)
        if (result_fixed != 0) {
            printf("  FIX FAIL: fixed should allow over-bet call but rejected\n");
            failures++;
        }
    }
    
    // Scenario 4: mySet < highestSet, myCash > 0, targetBet > myCash (all-in)
    printf("\n--- Scenario 4 (all-in call: mySet=50, myCash=50, highestSet=100, targetBet=50) ---\n");
    {
        int result_buggy = checkMyActionCall_buggy(50, 50, 100, 50);
        int result_fixed = checkMyActionCall_fixed(50, 50, 100, 50);
        printf("  Buggy: %s\n", result_buggy == 0 ? "call allowed" : "call rejected");
        printf("  Fixed: %s\n", result_fixed == 0 ? "call allowed" : "call rejected");
        if (result_buggy != result_fixed) {
            printf("  DIFFERENCE: buggy and fixed give different results\n");
            failures++;
        }
    }
    
    // Scenario 5: mySet < highestSet, myCash == 0, targetBet == 0
    printf("\n--- Scenario 5 (no cash: mySet=50, myCash=0, highestSet=100, targetBet=0) ---\n");
    {
        int result_buggy = checkMyActionCall_buggy(50, 0, 100, 0);
        int result_fixed = checkMyActionCall_fixed(50, 0, 100, 0);
        printf("  Buggy: %s\n", result_buggy == 0 ? "call allowed" : "call rejected");
        printf("  Fixed: %s\n", result_fixed == 0 ? "call allowed" : "call rejected");
        // Both should reject since myCash <= 0
        if (result_buggy != result_fixed) {
            printf("  DIFFERENCE: buggy and fixed give different results\n");
            failures++;
        }
    }
    
    printf("\n");
    if (failures > 0) {
        printf("TEST FAILED: %d failure(s)\n", failures);
        return 1;
    }
    printf("TEST PASSED: checkMyAction PLAYER_ACTION_CALL bug fix verified\n");
    return 0;
}
