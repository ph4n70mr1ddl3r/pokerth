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

// Regression test: narrowing of stored long long timestamps to long in
// PlayerData::IsPlayerAllowedToJoinCreateLimitRank().
//
// Bug
// ---
// src/playerdata.cpp:
//
//   long long then = ...;
//   int count = static_cast<int>(std::count_if(m_last_games.begin(),
//       m_last_games.end(), [then](long ts) { return static_cast<long>(ts) > then; }));
//
// m_last_games is std::vector<long long> (src/playerdata.h:141) and AddPlayerLastGame()
// stores static_cast<long long>(time(nullptr)). The count_if lambda nevertheless takes
// its element as `long` and explicitly narrows it again. On platforms where long is
// 32-bit (Windows LLP64, 32-bit Linux) any timestamp beyond 2038 wraps to a negative
// value, so `ts > then` is evaluated against a corrupted value and recent games fall
// outside the window. The rank-limit allow/deny decision (count < maxGames) is then
// wrong. Even on LP64 the cast is erroneous and future-hostile: the element type is
// long long and must be compared as such.
//
// Fix
// ---
// Compare the element at its declared width:
//
//   [then](long long ts) { return ts > then; }
//
// Compile:
//   g++ -std=c++23 -Wall -Wextra -o /tmp/test_playerdata_timestamp_narrowing_bug test_playerdata_timestamp_narrowing_bug.cpp
//   /tmp/test_playerdata_timestamp_narrowing_bug

#include <cstdint>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

// Stand-in for a platform where long is 32-bit (Windows LLP64 / 32-bit Linux).
// Converting a long long epoch timestamp to it wraps for values > INT32_MAX.
using NarrowLong = int32_t;

static NarrowLong narrowToLong(long long value)
{
    return static_cast<NarrowLong>(value);
}

// Model of the buggy count: element is narrowed to `long` before comparison.
static int countRecentBuggy(const std::vector<long long> &lastGames, long long then)
{
    int count = 0;
    for (long long stored : lastGames) {
        if (static_cast<long long>(narrowToLong(stored)) > then) {
            ++count;
        }
    }
    return count;
}

// Model of the fixed count: element compared at its declared long long width.
static int countRecentFixed(const std::vector<long long> &lastGames, long long then)
{
    int count = 0;
    for (long long stored : lastGames) {
        if (stored > then) {
            ++count;
        }
    }
    return count;
}

static std::string findSourceFile()
{
    const char *candidates[] = {
        "src/playerdata.cpp",
        "../src/playerdata.cpp",
        "../../src/playerdata.cpp",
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
    std::printf("PlayerData timestamp-narrowing regression test\n\n");

    // Scenario 1: post-2038 timestamp (2049) within the window of a 2046 "then".
    // The stored value is 2'500'000'000LL; narrowing to 32-bit long wraps it to a
    // negative number so the buggy count drops it. The fixed count keeps it.
    {
        const long long then = 2400000000LL;
        const std::vector<long long> games = {2500000000LL};
        const int buggy = countRecentBuggy(games, then);
        const int fixed = countRecentFixed(games, then);
        std::printf("post-2038 recent game: buggy count=%d fixed count=%d\n", buggy, fixed);
        if (buggy != 0 || fixed != 1) {
            std::printf("  FAIL: expected buggy=0 (wrapped) and fixed=1\n");
            ++failures;
        }

        const int maxGames = 1;
        const bool buggyAllowed = buggy < maxGames;
        const bool fixedAllowed = fixed < maxGames;
        std::printf("  rank-limit decision: buggy allowed=%s fixed allowed=%s\n",
                    buggyAllowed ? "YES" : "no", fixedAllowed ? "YES" : "no");
        if (!buggyAllowed || fixedAllowed) {
            std::printf("  FAIL: expected buggy to wrongly allow, fixed to deny\n");
            ++failures;
        }
    }

    // Scenario 2: normal pre-2038 timestamps must behave identically in both.
    {
        const long long then = 1700000000LL;
        const std::vector<long long> games = {
            1600000000LL,  // older than window
            1750000000LL,  // recent (2025), fits in 32-bit
        };
        const int buggy = countRecentBuggy(games, then);
        const int fixed = countRecentFixed(games, then);
        std::printf("normal timestamps: buggy count=%d fixed count=%d\n", buggy, fixed);
        if (buggy != 1 || fixed != 1 || buggy != fixed) {
            std::printf("  FAIL: expected both counts to be 1\n");
            ++failures;
        }
    }

    // Scenario 3: several wrapped timestamps; buggy undercounts all of them.
    {
        const long long then = 2400000000LL;
        const std::vector<long long> games = {
            2500000000LL,  // 2049 -> wraps negative
            2600000000LL,  // 2052 -> wraps negative
            2300000000LL,  // 2042 -> older than then
        };
        const int buggy = countRecentBuggy(games, then);
        const int fixed = countRecentFixed(games, then);
        std::printf("multiple wrapped timestamps: buggy count=%d fixed count=%d\n", buggy, fixed);
        if (buggy != 0 || fixed != 2) {
            std::printf("  FAIL: expected buggy=0 and fixed=2\n");
            ++failures;
        }
    }

    // Guard the real source so the type-correct comparison cannot silently regress.
    const std::string path = findSourceFile();
    if (path.empty()) {
        std::printf("\nNOTE: playerdata.cpp not found; skipping source check\n");
    } else {
        std::ifstream f(path);
        const std::string src((std::istreambuf_iterator<char>(f)),
                              std::istreambuf_iterator<char>());
        const std::string fixedGuard = "[then](longlongts){returnts>then;}";
        const std::string buggyPattern = "static_cast<long>(ts)";
        const std::string flat = stripWhitespace(src);
        if (flat.find(fixedGuard) == std::string::npos) {
            std::printf("\nFAIL: source check: correct comparison '%s' missing in %s\n",
                        fixedGuard.c_str(), path.c_str());
            ++failures;
        } else if (flat.find(buggyPattern) != std::string::npos) {
            std::printf("\nFAIL: source check: narrowing '%s' still present in %s\n",
                        buggyPattern.c_str(), path.c_str());
            ++failures;
        } else {
            std::printf("\nSource check (%s): long long comparison present, narrowing removed\n",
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
