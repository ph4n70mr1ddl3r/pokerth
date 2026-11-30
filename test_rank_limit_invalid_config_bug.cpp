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

// Regression test: PlayerData::IsPlayerAllowedToJoinCreateLimitRank() uses a
// bare stoi() on the ServerLimitRankNum / ServerLimitRankPeriod config strings.
// stoi() accepts a leading sign and silently ignores trailing non-numeric text,
// and the result is never sanity-checked. A negative or zero period therefore
// pushes the cutoff timestamp into the future, so no stored game ever counts
// and EVERY player is allowed into ranking games -- the server policy limit is
// completely bypassed.
//
// Background
// ----------
// src/playerdata.cpp:280 (IsPlayerAllowedToJoinCreateLimitRank):
//
//     int periodMinutes = 0;
//     int maxGames = 0;
//     try {
//         periodMinutes = stoi(period);
//         maxGames = stoi(num);
//     } catch (const std::exception&) {
//         return false;
//     }
//     long long then = (long long)time(nullptr) - (long long)periodMinutes * 60LL;
//     int count = count_if(m_last_games, [then](long long ts) { return ts > then; });
//     if (count < maxGames) retVal = true;
//
// The bug
// -------
// The try/catch only rejects strings that are not numeric AT ALL. It does not
// reject values that parse to something nonsensical:
//
//   period = "-1"      -> then = now + 60  -> count == 0  -> allowed always
//   period = "0"       -> then = now       -> count == 0  -> allowed always
//   num    = "99abc"   -> stoi returns 99, trailing garbage ignored -> limit
//                         is inflated to 99 and everyone is allowed
//   period = "-5oops"  -> stoi returns -5, trailing garbage ignored -> bypass
//
// These strings come straight from the server config via readConfigString()
// (src/net/serverlobbythread.cpp:1453/1505/1544), so a typo or a deliberately
// crafted value disables the ranking-game limit.
//
// The fix
// -------
// Parse strictly (reject leftover characters) and sanity-check the result:
//
//     if (!parseIntStrict(period, periodMinutes) || !parseIntStrict(num, maxGames))
//         return false;
//     if (periodMinutes <= 0 || maxGames < 0)
//         return false;
//
// Invalid / nonsensical config now fails closed (nobody is admitted) instead
// of silently opening ranking games to everybody.
//
// This standalone test models both the buggy and fixed state machines (no Qt,
// Boost, DB or network needed), reproduces the bypass, verifies the fix,
// checks valid and boundary inputs, and inspects the real source so the
// regression cannot silently return.
//
// Compile:
//   g++ -O2 -std=c++23 -Wall -Wextra -o /tmp/test_rank_limit_invalid_config_bug test_rank_limit_invalid_config_bug.cpp
//   /tmp/test_rank_limit_invalid_config_bug

#include <algorithm>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

const long long kNow = 2000000000LL;

// Ten ranking games all played within the last 10 minutes.
std::vector<long long> recentGames()
{
    std::vector<long long> v;
    for (int i = 0; i < 10; ++i)
        v.push_back(kNow - (i + 1) * 60LL);
    return v;
}

int failures = 0;

void check(const char *label, bool ok)
{
    std::printf("  %-78s %s\n", label, ok ? "PASS" : "FAIL");
    if (!ok)
        ++failures;
}

// Current source: bare stoi(), no validation beyond catching exceptions.
bool allowedBuggy(const std::string &num, const std::string &period,
                  const std::vector<long long> &timestamps)
{
    int periodMinutes = 0;
    int maxGames = 0;
    try {
        periodMinutes = std::stoi(period);
        maxGames = std::stoi(num);
    } catch (const std::exception&) {
        return false;
    }

    const long long then = static_cast<long long>(kNow) -
                           static_cast<long long>(periodMinutes) * 60LL;
    const int count = static_cast<int>(std::count_if(
        timestamps.begin(), timestamps.end(),
        [then](long long ts) { return ts > then; }));

    return count < maxGames;
}

// Strict integer parse: the whole string must be consumed.
bool parseIntStrict(const std::string &value, int &out)
{
    if (value.empty())
        return false;
    std::size_t pos = 0;
    try {
        out = std::stoi(value, &pos);
    } catch (const std::exception&) {
        return false;
    }
    return pos == value.size();
}

// Fixed source: strict parse plus a sanity check on the parsed values.
bool allowedFixed(const std::string &num, const std::string &period,
                  const std::vector<long long> &timestamps)
{
    int periodMinutes = 0;
    int maxGames = 0;
    if (!parseIntStrict(period, periodMinutes) || !parseIntStrict(num, maxGames))
        return false;
    if (periodMinutes <= 0 || maxGames < 0)
        return false;

    const long long then = static_cast<long long>(kNow) -
                           static_cast<long long>(periodMinutes) * 60LL;
    const int count = static_cast<int>(std::count_if(
        timestamps.begin(), timestamps.end(),
        [then](long long ts) { return ts > then; }));

    return count < maxGames;
}

std::string findSourceFile()
{
    const char *candidates[] = {
        "src/playerdata.cpp",
        "../src/playerdata.cpp",
        "../../src/playerdata.cpp",
    };
    for (const char *path : candidates) {
        std::ifstream f(path);
        if (f.good())
            return path;
    }
    return "";
}

} // namespace

int main()
{
    std::printf("Regression test: rank-limit bypass via invalid ServerLimitRank* config\n\n");

    const std::vector<long long> games = recentGames();

    // 0) Setup sanity: with the documented defaults (num=4, period=60) a
    //    player who already played 10 games in the period must be rejected,
    //    and both models agree.
    check("setup: 10 recent games counted with defaults",
          std::count_if(games.begin(), games.end(), [](long long ts) {
              return ts > kNow - 60LL * 60;
          }) == 10);
    check("setup: defaults deny the player in both models",
          !allowedBuggy("4", "60", games) && !allowedFixed("4", "60", games));

    // 1) Reproduce the bypass: non-positive period pushes the cutoff forward.
    check("bug repro: period=-1 bypasses the limit (buggy allows)",
          allowedBuggy("4", "-1", games));
    check("fix: period=-1 is rejected (player denied)",
          !allowedFixed("4", "-1", games));
    check("bug repro: period=0 bypasses the limit (buggy allows)",
          allowedBuggy("4", "0", games));
    check("fix: period=0 is rejected (player denied)",
          !allowedFixed("4", "0", games));
    check("bug repro: period=-5oops bypasses via sign + trailing garbage",
          allowedBuggy("4", "-5oops", games));
    check("fix: period=-5oops is rejected",
          !allowedFixed("4", "-5oops", games));

    // 2) Trailing garbage in num silently inflates the allowance.
    check("bug repro: num=99abc inflates limit to 99 (buggy allows)",
          allowedBuggy("99abc", "60", games));
    check("fix: num=99abc is rejected (player denied)",
          !allowedFixed("99abc", "60", games));

    // 3) Values that were already handled must keep working.
    check("non-numeric num is denied by both models",
          !allowedBuggy("abc", "60", games) && !allowedFixed("abc", "60", games));
    check("empty num is denied by both models",
          !allowedBuggy("", "60", games) && !allowedFixed("", "60", games));

    // 4) Valid and boundary inputs behave identically in both models.
    check("valid: num=10 denies exactly-10 boundary",
          !allowedBuggy("10", "60", games) && !allowedFixed("10", "60", games));
    check("valid: num=11 allows", 
          allowedBuggy("11", "60", games) && allowedFixed("11", "60", games));
    check("valid: num=0 denies all (limit effectively disabled)",
          !allowedBuggy("0", "60", games) && !allowedFixed("0", "60", games));
    std::vector<long long> freshGames;
    for (int i = 0; i < 10; ++i)
        freshGames.push_back(kNow - (i + 1) * 5LL); // within the last minute
    check("valid: period=1 counts games in the last minute",
          allowedBuggy("4", "1", freshGames) == false &&
          allowedFixed("4", "1", freshGames) == false);
    int parsed = 0;
    check("strict parse accepts leading whitespace (unchanged behavior)",
          parseIntStrict(" 60", parsed) && parsed == 60 &&
          parseIntStrict("4", parsed) && parsed == 4);

    // 5) Verify the real source uses strict parsing + sanity checks.
    const std::string path = findSourceFile();
    if (path.empty()) {
        std::printf("\nNOTE: playerdata.cpp not found; skipping source check\n");
    } else {
        std::ifstream f(path);
        const std::string src((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());

        std::printf("\nSource check (%s)\n", path.c_str());
        check("fix: parseIntStrict helper is present",
              src.find("bool parseIntStrict") != std::string::npos);
        check("fix: whole-string consumption is checked",
              src.find("pos == value.size()") != std::string::npos);
        check("fix: non-positive period / negative num is rejected",
              src.find("periodMinutes <= 0 || maxGames < 0") != std::string::npos);
        check("fix: bare stoi(period) is gone",
              src.find("stoi(period);") == std::string::npos &&
              src.find("stoi(num);") == std::string::npos);
    }

    std::printf("\n");
    if (failures) {
        std::printf("TEST FAILED (%d failure(s))\n", failures);
        return 1;
    }
    std::printf("TEST PASSED: rank-limit config bypass reproduced and fix verified\n");
    return 0;
}
