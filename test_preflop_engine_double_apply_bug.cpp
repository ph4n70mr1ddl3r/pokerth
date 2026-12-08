/*****************************************************************************
 * PokerTH - The open source texas holdem engine                             *
 * Copyright (C) 2006-2012 Felix Hammer, Florian Thauer, Lothar May          *
 *****************************************************************************/
// Regression test for preflopEngine() double-applying action chip updates.
//
// preflopEngine() calls evaluation(), which already moves chips via the
// delta-based setMySet() and updates myAction/highestSet/minimumRaise.
// It then ran a manual switch that re-applied CALL/RAISE/ALLIN/BET directly
// to mySet/myCash. Because evaluation() had already applied the action, the
// second pass double-applied or clobbered state.
//
// Case A (all-in CALL): evaluation() moves all chips in (mySet becomes
// oldMySet+cash, cash becomes 0) and marks ALLIN. The manual ALLIN branch
// then recomputes mySet = oldMySet + myCash = oldMySet + 0, clobbering the
// contributed chips while leaving cash at 0. Chips vanish.
//
// Case B (non-all-in RAISE): evaluation() applies the raise delta once
// (correct). The manual RAISE branch adds the raise again on top, creating
// chips out of thin air (mySet + myCash exceeds the starting stack).
//
// turnEngine()/riverEngine() only call evaluation() and do not have this
// duplicate switch; the fix is to remove it from preflopEngine() as well.

#include <cstdio>

enum PlayerAction { FOLD = 1, CHECK = 2, CALL = 3, BET = 4, RAISE = 5, ALLIN = 6 };

struct DummyBeRo {
    int highestSet{0};
    int minimumRaise{0};
    bool fullBetRule{false};
    int getHighestSet() const { return highestSet; }
    void setHighestSet(int v) { highestSet = v; }
    int getMinimumRaise() const { return minimumRaise; }
    void setMinimumRaise(int v) { minimumRaise = v; }
    bool getFullBetRule() const { return fullBetRule; }
    void setFullBetRule(bool v) { fullBetRule = v; }
};

struct DummyHand {
    DummyBeRo bero;
    unsigned lastActionPlayerID{999};
    DummyBeRo* getCurrentBeRo() { return &bero; }
    void setLastActionPlayerID(unsigned id) { lastActionPlayerID = id; }
    int getSmallBlind() const { return 10; }
};

struct P {
    int mySet{0};
    int myCash{1000};
    int myLastRelativeSet{0};
    PlayerAction myAction{CALL};
    unsigned myUniqueID{1};
    DummyHand hand;

    // Delta-based, like LocalPlayer/ClientPlayer::setMySet().
    void setMySet(int theValue) {
        if (theValue > myCash) theValue = myCash;
        if (theValue < 0) theValue = 0;
        myLastRelativeSet = theValue;
        mySet += theValue;
        myCash -= theValue;
        if (myCash < 0) myCash = 0;
    }

    // Mirrors LocalPlayer::evaluation() for the cases exercised here.
    void evaluation(int bet, int raise) {
        int highestSet = hand.getCurrentBeRo()->getHighestSet();
        switch (myAction) {
        case FOLD:
        case CHECK:
            break;
        case CALL:
            if (highestSet >= myCash + mySet) {
                setMySet(myCash);
                myAction = ALLIN;
            } else {
                setMySet(highestSet - mySet);
            }
            break;
        case BET:
            if (bet >= myCash) {
                if (myCash < 2 * hand.getSmallBlind()) hand.getCurrentBeRo()->setFullBetRule(true);
                hand.getCurrentBeRo()->setMinimumRaise(myCash);
                setMySet(myCash);
                myAction = ALLIN;
                highestSet = mySet;
            } else {
                hand.getCurrentBeRo()->setMinimumRaise(bet);
                highestSet = mySet;
            }
            hand.setLastActionPlayerID(myUniqueID);
            break;
        case RAISE:
            if (hand.getCurrentBeRo()->getFullBetRule()) {
                if (highestSet >= myCash + mySet) {
                    setMySet(myCash);
                    myAction = ALLIN;
                } else {
                    setMySet(highestSet - mySet);
                    myAction = CALL;
                }
            } else {
                if (raise < hand.getCurrentBeRo()->getMinimumRaise()) raise = hand.getCurrentBeRo()->getMinimumRaise();
                if (highestSet + raise >= myCash + mySet) {
                    if (highestSet + hand.getCurrentBeRo()->getMinimumRaise() > myCash + mySet) {
                        if (highestSet >= myCash + mySet) {
                            setMySet(myCash);
                            myAction = ALLIN;
                        } else {
                            hand.getCurrentBeRo()->setFullBetRule(true);
                            hand.setLastActionPlayerID(myUniqueID);
                            setMySet(myCash);
                            { int _mr = mySet - highestSet; if (_mr > 0) hand.getCurrentBeRo()->setMinimumRaise(_mr); }
                            myAction = ALLIN;
                            highestSet = mySet;
                        }
                    } else {
                        hand.setLastActionPlayerID(myUniqueID);
                        setMySet(myCash);
                        { int _mr = mySet - highestSet; if (_mr > 0) hand.getCurrentBeRo()->setMinimumRaise(_mr); }
                        myAction = ALLIN;
                        highestSet = mySet;
                    }
                } else {
                    hand.getCurrentBeRo()->setMinimumRaise(raise);
                    setMySet(highestSet + raise - mySet);
                    highestSet = mySet;
                    hand.setLastActionPlayerID(myUniqueID);
                }
            }
            break;
        default:
            break;
        }
        hand.getCurrentBeRo()->setHighestSet(highestSet);
    }

    // The buggy preflopEngine() post-evaluation manual switch.
    void buggyPostSwitch(int bet, int raiseAmt, int oldMySet) {
        evaluation(bet, raiseAmt);
        switch (myAction) {
        case CALL: {
            int toCall = hand.getCurrentBeRo()->getHighestSet() - mySet;
            if (toCall > 0) {
                if (toCall > myCash) {
                    mySet = oldMySet + myCash;
                    myCash = 0;
                } else {
                    myCash -= toCall;
                    mySet = hand.getCurrentBeRo()->getHighestSet();
                }
            }
        } break;
        case RAISE: {
            if (mySet >= hand.getCurrentBeRo()->getHighestSet()) {
                mySet = hand.getCurrentBeRo()->getHighestSet() + raiseAmt;
            } else {
                int toCall = hand.getCurrentBeRo()->getHighestSet() - mySet;
                int totalBet = toCall + raiseAmt;
                if (totalBet > 0) {
                    if (totalBet > myCash) {
                        mySet = oldMySet + myCash;
                        myCash = 0;
                    } else {
                        myCash -= totalBet;
                        mySet = hand.getCurrentBeRo()->getHighestSet() + raiseAmt;
                    }
                }
            }
        } break;
        case ALLIN: {
            mySet = oldMySet + myCash;
            myCash = 0;
        } break;
        case BET: {
            if (bet == 0 && mySet > 0) {
                bet = mySet;
            }
            if (bet > 0) {
                if (bet > myCash) {
                    mySet = oldMySet + myCash;
                    myCash = 0;
                } else {
                    myCash -= bet;
                    mySet = oldMySet + bet;
                }
            }
        } break;
        case CHECK:
        case FOLD:
        default:
            break;
        }
        myCash = (myCash < 0 ? 0 : myCash);
        myLastRelativeSet = mySet - oldMySet;
    }

    // Fixed: evaluation() is authoritative; no redundant re-application.
    void fixedPostSwitch(int bet, int raiseAmt, int oldMySet) {
        evaluation(bet, raiseAmt);
        myCash = (myCash < 0 ? 0 : myCash);
        myLastRelativeSet = mySet - oldMySet;
    }
};

int main() {
    int failures = 0;

    // Case A: all-in CALL. Player posted 100, has 200 behind, faces 500.
    // Correct: all-in for 200 more -> mySet=300, cash=0, action ALLIN.
    // Buggy: evaluation() does this, then manual ALLIN branch resets
    // mySet = oldMySet + myCash = 100 + 0 = 100 while cash stays 0 (chips lost).
    {
        P b; b.mySet = 100; b.myCash = 200; b.myAction = CALL;
        b.hand.getCurrentBeRo()->setHighestSet(500);
        b.buggyPostSwitch(0, 0, 100);
        const bool buggyClobbered = (b.mySet == 100 && b.myCash == 0 && b.myAction == ALLIN);

        P f; f.mySet = 100; f.myCash = 200; f.myAction = CALL;
        f.hand.getCurrentBeRo()->setHighestSet(500);
        f.fixedPostSwitch(0, 0, 100);
        const bool fixedOk = (f.mySet == 300 && f.myCash == 0 && f.myAction == ALLIN);

        printf("Case A (all-in CALL): buggyClobbered=%s fixedOk=%s (buggy mySet=%d cash=%d, fixed mySet=%d cash=%d)\n",
               buggyClobbered ? "yes" : "no", fixedOk ? "yes" : "no",
               b.mySet, b.myCash, f.mySet, f.myCash);
        if (!buggyClobbered || !fixedOk) failures++;
    }

    // Case B: non-all-in RAISE. Player posted 10, has 990, highestSet 20,
    // raises by 20 (to 40 total). Correct: mySet=40, cash=960.
    // Buggy: evaluation() applies raise (mySet=40,cash=960), then manual
    // RAISE branch sees mySet>=highestSet and adds raise again:
    // mySet = highestSet + raise = 20+20 = 60, cash still 960 (chips created).
    {
        P b; b.mySet = 10; b.myCash = 990; b.myAction = RAISE;
        b.hand.getCurrentBeRo()->setHighestSet(20);
        b.hand.getCurrentBeRo()->setMinimumRaise(20);
        b.buggyPostSwitch(0, 20, 10);
        const bool buggyInflated = (b.mySet == 60 && b.myCash == 960 && (b.mySet + b.myCash == 1020));

        P f; f.mySet = 10; f.myCash = 990; f.myAction = RAISE;
        f.hand.getCurrentBeRo()->setHighestSet(20);
        f.hand.getCurrentBeRo()->setMinimumRaise(20);
        f.fixedPostSwitch(0, 20, 10);
        const bool fixedOk = (f.mySet == 40 && f.myCash == 960 && (f.mySet + f.myCash == 1000));

        printf("Case B (raise): buggyInflated=%s fixedOk=%s (buggy mySet=%d cash=%d sum=%d, fixed mySet=%d cash=%d sum=%d)\n",
               buggyInflated ? "yes" : "no", fixedOk ? "yes" : "no",
               b.mySet, b.myCash, b.mySet + b.myCash,
               f.mySet, f.myCash, f.mySet + f.myCash);
        if (!buggyInflated || !fixedOk) failures++;
    }

    if (failures) {
        printf("FAIL (%d)\n", failures);
        return 1;
    }
    printf("PASS\n");
    return 0;
}
