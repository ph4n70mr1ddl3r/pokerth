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

// Regression test: irc_auto_rename_nick() loses the "|Lobby" marker when it
// makes room for a numeric suffix on a max-length nick, so the rename cycle
// resets to the first branch and never increments the suffix.
//
// Background
// ----------
// irc_auto_rename_nick() (src/net/ircthread.cpp:108) renames the bot when its
// nick collides. On the first collision it appends IRC_RENAME_ATTACH == "|Lobby"
// (6 chars). For an original nick of 11+ characters the result is exactly
// IRC_MAX_NICK_LEN == 16 characters, e.g. "VeryLongPlayerNa" ->
// "VeryLongPl|Lobby".
//
// On the next collision the else branch adds a numeric suffix. Because the
// nick is already 16 characters long it first makes room by truncating it:
//
//     if (context->nick.length() >= IRC_MAX_NICK_LEN)
//         context->nick = context->nick.substr(0, IRC_MAX_NICK_LEN - 1);
//     context->nick = context->nick + "1";
//
// The bug
// -------
// substr(0, 15) keeps the FIRST 15 characters, i.e. it cuts the last character
// off the end. Since "|Lobby" itself sits at the end of the nick, it is mangled
// into "|Lobb", and the appended suffix produces "VeryLongPl|Lobb1".
//
// On the following collision the branch selector
//
//     if (context->nick.find(IRC_RENAME_ATTACH) == string::npos)
//
// no longer finds the complete "|Lobby" string, so the function takes the
// FIRST branch again: it truncates to 10 chars and appends a fresh "|Lobby",
// returning to "VeryLongPl|Lobby". The cycle then repeats forever between
// exactly two nicks. The suffix never advances past "1", so after the five
// allowed rename attempts the bot still has not tried "VeryLongPl|Lobb2",
// "...3", etc., and gives up with irc_cmd_quit() even though free nicks remain.
//
// The existing test_irc_rename_maxlen_noop_bug.cpp only checks that each
// attempt differs from the immediately previous one, which the two-state
// oscillation satisfies, so it does not catch this defect.
//
// The fix
// -------
// Make room by removing characters from the FRONT of the nick instead of the
// end, so the "|Lobby" marker at the tail is preserved:
//
//     if (context->nick.length() >= IRC_MAX_NICK_LEN)
//         context->nick = context->nick.substr(context->nick.length() - (IRC_MAX_NICK_LEN - 1));
//
// Now the else branch is selected on every later collision and the trailing
// digit is incremented ("...|Lobby1", "...|Lobby2", ...).
//
// This standalone test models the complete nick-mangling state machine (no
// Qt, Boost or libircclient needed), reproduces the oscillation, verifies the
// fix, checks trailing-'9' and short-nick cases, and inspects the real source
// so the regression cannot silently return.
//
// Compile:
//   g++ -O2 -std=c++23 -Wall -Wextra -o /tmp/test_irc_rename_marker_loss_bug test_irc_rename_marker_loss_bug.cpp
//   /tmp/test_irc_rename_marker_loss_bug

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <set>
#include <string>
#include <vector>

namespace {

constexpr int kMaxNickLen = 16;
const char kAttach[] = "|Lobby";

// Models one nick-mangling step of irc_auto_rename_nick().
// fixed == false: current source, truncate from the end (loses the marker).
// fixed == true:  truncate from the front (keeps the marker).
std::string renameOnce(std::string nick, bool fixed)
{
    if (nick.find(kAttach) == std::string::npos) {
        if (static_cast<int>(nick.length()) + (static_cast<int>(sizeof(kAttach)) - 1) > kMaxNickLen)
            nick = nick.substr(0, kMaxNickLen - (static_cast<int>(sizeof(kAttach)) - 1));
        nick += kAttach;
    } else {
        if (std::isdigit(static_cast<unsigned char>(nick.back()))) {
            if (nick.back() != '9') {
                nick.back() = static_cast<char>(nick.back() + 1);
            } else {
                if (static_cast<int>(nick.length()) >= kMaxNickLen)
                    nick = fixed ? nick.substr(nick.length() - (kMaxNickLen - 1))
                                 : nick.substr(0, kMaxNickLen - 1);
                nick += "0";
            }
        } else {
            if (static_cast<int>(nick.length()) >= kMaxNickLen)
                nick = fixed ? nick.substr(nick.length() - (kMaxNickLen - 1))
                             : nick.substr(0, kMaxNickLen - 1);
            nick += "1";
        }
    }
    return nick;
}

bool containsAttach(const std::string &s)
{
    return s.find(kAttach) != std::string::npos;
}

int failures = 0;

void check(const char *label, bool ok)
{
    std::printf("  %-76s %s\n", label, ok ? "PASS" : "FAIL");
    if (!ok)
        ++failures;
}

std::string findSourceFile()
{
    const char *candidates[] = {
        "src/net/ircthread.cpp",
        "../src/net/ircthread.cpp",
        "../../src/net/ircthread.cpp",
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
    std::printf("Regression test: IRC auto-rename marker loss at IRC_MAX_NICK_LEN=%d\n\n", kMaxNickLen);

    const std::string longNick = "VeryLongPlayerNa"; // 16 chars, no marker

    // 1) First collision is identical in both models and fills the nick exactly.
    const std::string first = renameOnce(longNick, false);
    check("first collision yields a 16-char nick ending in |Lobby",
          first.size() == static_cast<std::size_t>(kMaxNickLen) && containsAttach(first));
    check("fixed model keeps the first collision unchanged",
          renameOnce(longNick, true) == first);

    // 2) Drive five consecutive collisions under persistent name clashes.
    std::vector<std::string> buggySeq{longNick};
    std::vector<std::string> fixedSeq{longNick};
    for (int i = 0; i < 5; ++i) {
        buggySeq.push_back(renameOnce(buggySeq.back(), false));
        fixedSeq.push_back(renameOnce(fixedSeq.back(), true));
    }

    std::printf("  buggy sequence:\n");
    for (const auto &n : buggySeq)
        std::printf("    %s\n", n.c_str());
    std::printf("  fixed sequence:\n");
    for (const auto &n : fixedSeq)
        std::printf("    %s\n", n.c_str());

    std::set<std::string> buggyUnique(buggySeq.begin() + 1, buggySeq.end());
    std::set<std::string> fixedUnique(fixedSeq.begin() + 1, fixedSeq.end());

    // The old test passes on this because consecutive entries always differ.
    bool buggyOscillates = true;
    for (std::size_t i = 3; i < buggySeq.size(); ++i)
        if (buggySeq[i] != buggySeq[i - 2])
            buggyOscillates = false;
    check("bug repro: rename cycles back to a previous nick (period 2)", buggyOscillates);
    check("bug repro: current logic produces at most 2 distinct nicks", buggyUnique.size() <= 2);
    check("bug repro: marker is lost on the second collision", !containsAttach(buggySeq[2]));

    // The fixed logic must produce a fresh nick on every attempt.
    check("fix: all five attempts produce distinct nicks", fixedUnique.size() == 5);
    check("fix: no attempt repeats an earlier nick",
          fixedUnique.size() == static_cast<std::size_t>(5) &&
              std::adjacent_find(fixedSeq.begin() + 1, fixedSeq.end()) == fixedSeq.end());
    check("fix: the |Lobby marker survives every collision",
          containsAttach(fixedSeq[2]) && containsAttach(fixedSeq.back()));
    check("fix: numeric suffix actually advances past 1",
          fixedSeq.back().back() >= '4' && std::isdigit(static_cast<unsigned char>(fixedSeq.back().back())));

    // 3) Bounds: no generated nick may exceed IRC_MAX_NICK_LEN.
    bool allWithin = true;
    for (const auto &n : buggySeq)
        if (n.size() > static_cast<std::size_t>(kMaxNickLen))
            allWithin = false;
    for (const auto &n : fixedSeq)
        if (n.size() > static_cast<std::size_t>(kMaxNickLen))
            allWithin = false;
    check("both models stay within IRC_MAX_NICK_LEN", allWithin);

    // 4) Trailing-'9' case at max length: the cut character is the digit, not
    // part of the marker, so both models must keep the marker here.
    const std::string nineNick = "abcdefghi|Lobby9"; // 9 + 6 + 1 == 16
    check("setup: trailing-'9' nick is exactly 16 chars",
          nineNick.size() == static_cast<std::size_t>(kMaxNickLen));
    const std::string nineBuggy = renameOnce(nineNick, false);
    const std::string nineFixed = renameOnce(nineNick, true);
    check("trailing-'9': both models keep the marker and change the nick",
          containsAttach(nineBuggy) && containsAttach(nineFixed) &&
              nineBuggy != nineNick && nineFixed != nineNick &&
              nineBuggy.size() <= static_cast<std::size_t>(kMaxNickLen) &&
              nineFixed.size() <= static_cast<std::size_t>(kMaxNickLen));

    // 5) No regression for short nicks: both models behave identically.
    const std::string shortNick = "Alice";
    check("short nick: attach path unchanged",
          renameOnce(shortNick, false) == "Alice|Lobby" &&
              renameOnce(shortNick, true) == "Alice|Lobby");
    check("short nick: numeric suffix path unchanged",
          renameOnce(renameOnce(shortNick, false), false) == "Alice|Lobby1" &&
              renameOnce(renameOnce(shortNick, true), true) == "Alice|Lobby1");

    // 6) Verify the real source uses the front-preserving truncation.
    const std::string path = findSourceFile();
    if (path.empty()) {
        std::printf("\nNOTE: ircthread.cpp not found; skipping source check\n");
    } else {
        std::ifstream f(path);
        const std::string src((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
        const std::string good = "context->nick.substr(context->nick.length() - (IRC_MAX_NICK_LEN - 1))";
        const std::string bad = "context->nick.substr(0, IRC_MAX_NICK_LEN - 1)";

        std::printf("\nSource check (%s)\n", path.c_str());
        const std::size_t goodCount =
            src.find(good) != std::string::npos
                ? 1 + (src.find(good, src.find(good) + 1) != std::string::npos)
                : 0;
        check("fix: front-preserving truncation present in both append sites", goodCount == 2);
        check("fix: end-truncating form is gone", src.find(bad) == std::string::npos);
    }

    std::printf("\n");
    if (failures) {
        std::printf("TEST FAILED (%d failure(s))\n", failures);
        return 1;
    }
    std::printf("TEST PASSED: IRC auto-rename marker loss reproduced and fix verified\n");
    return 0;
}
