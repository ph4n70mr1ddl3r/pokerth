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

// Regression test: out-of-range QStringList::at() in nickname auto-completion
// when the current word has no matches but a stale match list is cached.
//
// Bug
// ---
// src/gui/qt/chattools/chattools.cpp, ChatTools::nickAutoCompletition():
//
//   if (nickAutoCompletitionCounter == 0) {
//       ... build matchStringList ...
//       if (!matchStringList.isEmpty()) {                 // (A)
//           lastChatString = myChatStringList.join(" ");
//           lastMatchStringList = matchStringList;
//       }
//   }
//   if (!lastMatchStringList.isEmpty() &&
//           nickAutoCompletitionCounter < lastMatchStringList.size()) {
//       if (nickAutoCompletitionCounter == 0) {
//           lastChatString = myChatStringList.join(" ");
//           lastMatchStringList = matchStringList;           // (B) may be empty
//       }
//       myLineEdit->setText(lastMatchStringList.at(counter) + ...);  // (C)
//   }
//
// lastMatchStringList and counter are persistent members. (A) only refreshes
// the cached list when the current word has matches; when it has none the stale
// list from a previous Tab cycle survives and passes the guard at (B). Then
// (B) overwrites it with the *empty* current match list and (C) calls at(0) on
// an empty list -> assertion failure (debug) / undefined behaviour (release).
//
// The lobby chat connects textEdited() -> setChatTextEdited() (counter = 0) and
// Tab -> nickAutoCompletition(), so the crash is reachable by: complete a nick,
// edit the text, type a prefix with no matching nick, press Tab again.
//
// Fix
// ---
// Bail out before touching cached state when there is nothing to complete:
//
//   if (matchStringList.isEmpty()) {
//       return;
//   }
//
// and stop reassigning lastMatchStringList inside the completion block.
//
// Compile:
//   g++ -std=c++23 -Wall -Wextra -o /tmp/test_nick_autocomplete_stale_match_oob test_nick_autocomplete_stale_match_oob.cpp
//   /tmp/test_nick_autocomplete_stale_match_oob

#include <cstdio>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

struct CompletionState
{
    std::vector<std::string> lastMatches;
    std::string lastChatString;
    int counter = 0;
    bool oob = false;
};

static std::string joinTokens(const std::vector<std::string> &tokens)
{
    std::string result;
    for (size_t i = 0; i < tokens.size(); ++i) {
        if (i != 0) result += " ";
        result += tokens[i];
    }
    return result;
}

static std::string at(const std::vector<std::string> &list, int index, bool &oob)
{
    if (index < 0 || static_cast<size_t>(index) >= list.size()) {
        oob = true;
        return "<out-of-range>";
    }
    return list[static_cast<size_t>(index)];
}

// Model of ChatTools::nickAutoCompletition(). `fixed` selects the corrected
// version with the early return when the current word has no matches.
static std::string complete(CompletionState &state,
                            const std::vector<std::string> &tokens,
                            const std::vector<std::string> &matches,
                            bool fixed)
{
    std::string result;

    if (state.counter == 0) {
        if (fixed) {
            if (matches.empty()) {
                return result;
            }
            state.lastChatString = joinTokens(tokens);
            state.lastMatches = matches;
        } else {
            if (!matches.empty()) {
                state.lastChatString = joinTokens(tokens);
                state.lastMatches = matches;
            }
        }
    }

    if (!state.lastMatches.empty() &&
            state.counter < static_cast<int>(state.lastMatches.size())) {
        std::vector<std::string> withoutLast(tokens);
        if (!withoutLast.empty()) withoutLast.pop_back();

        if (state.counter == 0) {
            state.lastChatString = joinTokens(withoutLast);
            if (!fixed) {
                state.lastMatches = matches;
            }
        }

        const std::string picked = at(state.lastMatches, state.counter, state.oob);
        if (state.lastChatString.empty()) {
            result = picked + ": ";
        } else {
            result = state.lastChatString + " " + picked + " ";
        }
        ++state.counter;
    }

    return result;
}

static std::string findSourceFile()
{
    const char *candidates[] = {
        "src/gui/qt/chattools/chattools.cpp",
        "../src/gui/qt/chattools/chattools.cpp",
        "../../src/gui/qt/chattools/chattools.cpp",
    };
    for (const char *path : candidates) {
        std::ifstream f(path);
        if (f.good()) return path;
    }
    return "";
}

static std::string stripWhitespace(const std::string &s)
{
    std::string result;
    for (char c : s) {
        if (c != ' ' && c != '\t' && c != '\n' && c != '\r') result += c;
    }
    return result;
}

int main()
{
    int failures = 0;
    std::printf("nickAutoCompletition stale-match out-of-range regression test\n\n");

    // Scenario 1: reproduce the crash and verify it is gone.
    {
        CompletionState buggy;
        buggy.lastMatches = {"alice"};
        (void)complete(buggy, {"zzz"}, {}, false);
        std::printf("buggy (stale list, no matches): oob=%s\n",
                    buggy.oob ? "YES (crash)" : "no");
        if (!buggy.oob) {
            std::printf("  FAIL: buggy variant did not reproduce the out-of-range access\n");
            ++failures;
        }

        CompletionState fixed;
        fixed.lastMatches = {"alice"};
        const std::string result = complete(fixed, {"zzz"}, {}, true);
        std::printf("fixed (stale list, no matches): oob=%s result='%s'\n",
                    fixed.oob ? "YES" : "no", result.c_str());
        if (fixed.oob) {
            std::printf("  FAIL: fixed variant still accesses the list out of range\n");
            ++failures;
        }
        if (!result.empty()) {
            std::printf("  FAIL: fixed variant should not complete anything\n");
            ++failures;
        }
    }

    // Scenario 2: a normal single-match completion must behave identically.
    {
        CompletionState buggy;
        CompletionState fixed;
        const std::string b = complete(buggy, {"ali"}, {"alice"}, false);
        const std::string f = complete(fixed, {"ali"}, {"alice"}, true);
        std::printf("normal single match: buggy='%s' fixed='%s'\n", b.c_str(), f.c_str());
        if (b != "alice: " || f != "alice: " || buggy.oob || fixed.oob) {
            std::printf("  FAIL: normal completion changed\n");
            ++failures;
        }
    }

    // Scenario 3: cycling through two matches across repeated Tab presses.
    {
        CompletionState buggy;
        CompletionState fixed;
        const std::string b1 = complete(buggy, {"ali"}, {"alice", "alicia"}, false);
        const std::string b2 = complete(buggy, {"ali"}, {}, false);
        const std::string f1 = complete(fixed, {"ali"}, {"alice", "alicia"}, true);
        const std::string f2 = complete(fixed, {"ali"}, {}, true);
        std::printf("cycle: buggy=('%s','%s') fixed=('%s','%s')\n",
                    b1.c_str(), b2.c_str(), f1.c_str(), f2.c_str());
        if (b1 != f1 || b2 != f2 || f1 != "alice: " || f2 != "alicia: " ||
                buggy.oob || fixed.oob) {
            std::printf("  FAIL: match cycling changed\n");
            ++failures;
        }
    }

    // Guard the real source so the early return cannot silently disappear.
    const std::string path = findSourceFile();
    if (path.empty()) {
        std::printf("\nNOTE: chattools.cpp not found; skipping source check\n");
    } else {
        std::ifstream f(path);
        const std::string src((std::istreambuf_iterator<char>(f)),
                              std::istreambuf_iterator<char>());
        const std::string guard = "if(matchStringList.isEmpty()){return;}";
        if (stripWhitespace(src).find(guard) == std::string::npos) {
            std::printf("\nFAIL: source check: early return '%s' missing in %s\n",
                        guard.c_str(), path.c_str());
            ++failures;
        } else {
            std::printf("\nSource check (%s): early return on empty matches present\n",
                        path.c_str());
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
