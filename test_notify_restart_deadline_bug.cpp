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

// Regression test: notify-restart restarts late whenever the interval does not
// divide the timeout.
//
// Bug
// ---
// src/net/serveradminbot.cpp, ServerAdminBot::NotifyLoop():
//
//     if (m_notifyTimeoutMinutes
//         && m_notifyTimer.elapsed().total_seconds()
//            >= static_cast<long long>(m_notifyCounter) * m_notifyIntervalMinutes * 60) {
//         int remainingMinutes = static_cast<int>(m_notifyTimeoutMinutes
//             - static_cast<long long>(m_notifyCounter) * m_notifyIntervalMinutes);
//         ++m_notifyCounter;
//         ... "N minutes" / "1 minute" notifications ...
//         } else if (remainingMinutes <= 0
//             && m_notifyTimer.elapsed().total_seconds()
//                >= static_cast<long long>(m_notifyTimeoutMinutes) * 60) {
//             ... restart NOW ...
//         }
//     }
//
// The "restart NOW" branch is an `else if` nested inside the interval gate at
// the top of the loop. The gate only opens once elapsed >= counter*interval*60,
// and counter has already been advanced to the value that made remainingMinutes
// <= 0. So restarting requires BOTH elapsed >= timeout*60 AND elapsed >=
// ceil(timeout/interval)*interval*60. The second condition dominates.
//
// `notify-restart 10 3` restarts at 12 minutes, not 10. `notify-restart 10 30`
// (interval longer than the timeout) restarts at 30 minutes -- twenty minutes
// late. `notify-restart 100 30` restarts at 120 minutes. The
// `elapsed >= timeout*60` clause added by commit e5942c6 was meant to make the
// restart happen at the deadline, but the enclosing gate defeats it.
//
// Fix
// ---
// Check the deadline first, outside the interval gate:
//
//     if (m_notifyTimeoutMinutes
//         && m_notifyTimer.elapsed().total_seconds()
//            >= static_cast<long long>(m_notifyTimeoutMinutes) * 60) {
//         ... restart NOW ...
//     } else if (m_notifyTimeoutMinutes
//         && m_notifyTimer.elapsed().total_seconds()
//            >= static_cast<long long>(m_notifyCounter) * m_notifyIntervalMinutes * 60) {
//         ... notifications ...
//     }
//
// Notifications still fire at interval boundaries; the restart now fires at
// the configured deadline regardless of the interval.
//
// This test models both call paths at the real one-second tick rate
// (SERVER_NOTIFY_IRC_BOT_INTERVAL_SEC == 1) and checks the real source file so
// the regression cannot return.
//
// Compile:
//   g++ -std=c++23 -Wall -Wextra -o /tmp/test_notify_restart_deadline_bug test_notify_restart_deadline_bug.cpp
//   /tmp/test_notify_restart_deadline_bug

#include <cstdio>
#include <fstream>
#include <iterator>
#include <string>

struct Case {
    int timeoutMinutes;
    int intervalMinutes;
    long long expectedRestartSecond;
    const char *note;
};

static long long simulateRestartSecond(int timeoutMinutes, int intervalMinutes, bool fixed)
{
    int counter = 0;
    for (long long elapsedSecond = 0; elapsedSecond <= 20000LL; ++elapsedSecond) {
        const long long timeoutSecond = static_cast<long long>(timeoutMinutes) * 60;
        const long long intervalSecond = static_cast<long long>(counter) * intervalMinutes * 60;
        if (fixed) {
            if (elapsedSecond >= timeoutSecond)
                return elapsedSecond;
            if (elapsedSecond >= intervalSecond) {
                const int remainingMinutes = timeoutMinutes - counter * intervalMinutes;
                (void)remainingMinutes;
                ++counter;
            }
        } else if (elapsedSecond >= intervalSecond) {
            const int remainingMinutes = timeoutMinutes - counter * intervalMinutes;
            ++counter;
            if (remainingMinutes <= 0 && elapsedSecond >= timeoutSecond)
                return elapsedSecond;
        }
    }
    return -1;
}

static std::string findSourceFile()
{
    const char *candidates[] = {
        "src/net/serveradminbot.cpp",
        "../src/net/serveradminbot.cpp",
        "../../src/net/serveradminbot.cpp",
    };
    for (const char *path : candidates) {
        std::ifstream f(path);
        if (f.good())
            return path;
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
    const Case cases[] = {
        { 10,  1,  600,  "interval divides timeout: already correct before the fix" },
        { 10,  3,  600,  "ceil(10/3)*3 == 12 -> restarts at 12 minutes" },
        { 5,   2,  300,  "ceil(5/2)*2 == 6 -> restarts at 6 minutes" },
        { 10,  30, 600,  "interval > timeout -> restarts at 30 minutes" },
        { 100, 30, 6000, "ceil(100/30)*30 == 120 -> restarts at 120 minutes" },
    };

    int failures = 0;
    bool reproduced = false;
    std::printf("notify-restart deadline regression test\n\n");

    for (const Case &c : cases) {
        const long long buggy = simulateRestartSecond(c.timeoutMinutes, c.intervalMinutes, false);
        const long long fixed = simulateRestartSecond(c.timeoutMinutes, c.intervalMinutes, true);

        std::printf("timeout=%3d interval=%3d expected=%5llds | buggy=%5llds (%5.1f min) | fixed=%5llds (%5.1f min)  (%s)\n",
                    c.timeoutMinutes, c.intervalMinutes, c.expectedRestartSecond,
                    buggy, buggy / 60.0, fixed, fixed / 60.0, c.note);

        if (fixed != c.expectedRestartSecond) {
            std::printf("  FAIL: fixed path does not restart at the configured deadline\n");
            ++failures;
        }
        if (buggy > c.expectedRestartSecond)
            reproduced = true;
    }

    if (reproduced) {
        std::printf("\n  PASS: buggy path restarted late (bug reproduced)\n");
    } else {
        std::printf("\n  FAIL: test does not reproduce the late-restart bug\n");
        ++failures;
    }

    std::printf("\nSource checks\n");
    const std::string path = findSourceFile();
    if (path.empty()) {
        std::printf("FAIL: serveradminbot.cpp not found\n");
        ++failures;
    } else {
        std::ifstream f(path);
        const std::string src((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
        const std::string flat = stripWhitespace(src);

        const std::string good = "if(m_notifyTimeoutMinutes&&m_notifyTimer.elapsed().total_seconds()>=static_cast<longlong>(m_notifyTimeoutMinutes)*60){GetLobbyThread().SendGlobalChat(\"TheserverwillberestartedNOW.\");";
        if (flat.find(good) != std::string::npos) {
            std::printf("  PASS: deadline-first restart guard found in %s\n", path.c_str());
        } else {
            std::printf("  FAIL: '%s' NOT found in %s\n", good.c_str(), path.c_str());
            ++failures;
        }

        const std::string bad = "elseif(remainingMinutes<=0&&m_notifyTimer.elapsed().total_seconds()>=static_cast<longlong>(m_notifyTimeoutMinutes)*60)";
        if (flat.find(bad) == std::string::npos) {
            std::printf("  PASS: old gated restart branch is gone\n");
        } else {
            std::printf("  FAIL: old gated restart branch still present in %s\n", path.c_str());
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
