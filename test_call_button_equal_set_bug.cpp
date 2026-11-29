/*****************************************************************************
 * PokerTH - The open source texas holdem engine                             *
 * Copyright (C) 2006-2012 Felix Hammer, Florian Thauer, Lothar May          *
 *                                                                           *
 * This program is free software: you can redistribute it and/or modify      *
 * it under the terms of the GNU Affero General Public License as            *
 * published by the Free Software Foundation, either version 3 of the        *
 * License, or (at your option) any later version.                           *
 *                                                                           *
 * This program is distributed in the hope that it will be useful,           *
 * but WITHOUT ANY WARRANTY; without even the implied warranty of            *
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the             *
 * GNU Affero General Public License for more details.                       *
 *                                                                           *
 * You should have received a copy of the GNU Affero General Public License  *
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.     *
 *****************************************************************************/

// Regression test: the Call button label disappears when the human player's
// set already equals the current highest set on flop/turn/river.
//
// Bug
// ---
// src/gui/qt/gametable/gametableimpl.cpp, gameTableImpl::provideMyActions():
//
//     } else { // flop,turn,river
//         if (highestSet == 0) {
//             pushButtonCallCheckString = CheckString;
//             pushButtonBetRaiseString = BetString + ...;
//         }
//         if (highestSet > 0 && highestSet > humanPlayer->getMySet()) {
//             pushButtonCallCheckString = CallString + ...;
//             ...
//         }
//     }
//
// There are three relevant states: highestSet == 0 (Check), highestSet > mySet
// (Call), and highestSet == mySet > 0. The last state is handled by neither
// branch, so pushButtonCallCheckString stays empty and line 1593 assigns that
// empty string to the button:
//
//     pushButton_CallCheck->setText(pushButtonCallCheckString);
//
// This is reachable in heads-up pots and after all-in calls: the player still
// has a decision to make but is shown a blank Call/Check button.
//
// History
// -------
// Commit 13fcf40 ("Fix Call button not showing in heads-up flop when BB bets")
// changed the strict '>' to '>='. Commit 6ea64cf ("Cleanup: Remove temporary
// debug files and outdated test infrastructure") reverted that one-liner as
// collateral damage while reverting a large batch of other changes, silently
// reintroducing the bug.
//
// Fix
// ---
//     if (highestSet > 0 && highestSet >= humanPlayer->getMySet()) {
//
// This test models the label selection for both variants, asserts the fixed
// variant always produces a usable label, and verifies the real source file so
// the regression cannot silently return.
//
// Compile:
//   g++ -std=c++23 -Wall -Wextra -o /tmp/test_call_button_equal_set_bug test_call_button_equal_set_bug.cpp
//   /tmp/test_call_button_equal_set_bug

#include <cstdio>
#include <fstream>
#include <iterator>
#include <string>

// Model of the Call/Check button-label selection in the flop/turn/river branch
// of gameTableImpl::provideMyActions(). `fixed` selects the corrected '>='
// comparison instead of the regressed '>' comparison.
static std::string callCheckLabel(int highestSet, int humanSet, int callAmount, bool fixed)
{
    std::string label;

    if (highestSet == 0) {
        label = "Check";
    }

    const bool callCase = fixed
        ? (highestSet > 0 && highestSet >= humanSet)
        : (highestSet > 0 && highestSet > humanSet);
    if (callCase) {
        label = "Call\n$" + std::to_string(callAmount);
    }

    return label;
}

struct Case {
    int highestSet;
    int humanSet;
    int callAmount;
    const char *expected;
    const char *note;
};

static std::string findSourceFile()
{
    const char *candidates[] = {
        "src/gui/qt/gametable/gametableimpl.cpp",
        "../src/gui/qt/gametable/gametableimpl.cpp",
        "../../src/gui/qt/gametable/gametableimpl.cpp",
    };
    for (const char *path : candidates) {
        std::ifstream f(path);
        if (f.good()) return path;
    }
    return "";
}

int main()
{
    const Case cases[] = {
        {    0,    0,   0, "Check",     "no bet yet: Check" },
        {   20,    0,  20, "Call\n$20", "facing a bet with nothing committed" },
        {   40,   10,  30, "Call\n$30", "facing a bet with a partial set" },
        {   20,   20,   0, "Call\n$0",  "regression: set equals highest set" },
        {  100,  100,   0, "Call\n$0",  "regression: all-in call matched exactly" },
        { 2000, 2000,   0, "Call\n$0",  "regression: large matched pot" },
    };

    int failures = 0;
    std::printf("Call button equal-set regression test\n\n");

    for (const Case &c : cases) {
        const std::string buggyLabel = callCheckLabel(c.highestSet, c.humanSet, c.callAmount, false);
        const std::string fixedLabel = callCheckLabel(c.highestSet, c.humanSet, c.callAmount, true);

        std::printf("highest=%4d mySet=%4d | buggy: %-12s | fixed: %-12s  (%s)\n",
                    c.highestSet, c.humanSet,
                    buggyLabel.empty() ? "<empty>" : buggyLabel.c_str(),
                    fixedLabel.empty() ? "<empty>" : fixedLabel.c_str(),
                    c.note);

        if (fixedLabel != c.expected) {
            std::printf("  FAIL: fixed branch should produce '%s'\n", c.expected);
            ++failures;
        }
    }

    // The equal-set state must actually be broken in the old variant and fixed
    // in the new one, otherwise this test is not exercising the regression.
    if (callCheckLabel(20, 20, 0, false).empty()) {
        std::printf("\nBuggy variant leaves the Call/Check button label empty for equal sets (expected).\n");
    } else {
        std::printf("\nFAIL: buggy variant did not reproduce the empty-label bug.\n");
        ++failures;
    }
    if (callCheckLabel(20, 20, 0, true) != "Call\n$0") {
        std::printf("FAIL: fixed variant does not produce a usable Call label.\n");
        ++failures;
    }

    // Guard the real source file so the regression cannot creep back in.
    const std::string path = findSourceFile();
    if (path.empty()) {
        std::printf("NOTE: gametableimpl.cpp not found; skipping source check\n");
    } else {
        std::ifstream f(path);
        const std::string src((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
        const std::string good = "getHighestSet() > 0 && currentHand->getCurrentBeRo()->getHighestSet() >= humanPlayer->getMySet()";
        const std::string bad = "getHighestSet() > 0 && currentHand->getCurrentBeRo()->getHighestSet() > humanPlayer->getMySet()";

        if (src.find(good) == std::string::npos) {
            std::printf("FAIL: source check: expected '%s' in %s\n", good.c_str(), path.c_str());
            ++failures;
        } else {
            std::printf("\nSource check (%s): '>=' Call-button guard present\n", path.c_str());
        }
        if (src.find(bad) != std::string::npos) {
            std::printf("FAIL: source check: regressed '>' guard still present in %s\n", path.c_str());
            ++failures;
        }
    }

    std::printf("\n");
    if (failures == 0) {
        std::printf("ALL TESTS PASSED\n");
        return 0;
    }
    std::printf("TESTS FAILED: %d failures\n", failures);
    return 1;
}
