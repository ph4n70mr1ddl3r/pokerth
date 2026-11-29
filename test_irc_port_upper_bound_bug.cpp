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

// Regression test: IrcThread::Init() has no port bounds check.
//
// Bug
// ---
// src/net/ircthread.cpp, IrcThread::Init():
//
//     void Init(const std::string &serverAddress, unsigned serverPort, ...)
//     {
//         if (IsRunning()) { ... }
//         if (serverAddress.empty() || nick.empty() || channel.empty()) { ... }
//         ...
//         context.serverPort = serverPort;
//     }
//
// IrcContext::serverPort is an `unsigned` (ircthread.cpp:96), but
// libircclient's irc_connect()/irc_connect6() take an `unsigned short port`
// (used at ircthread.cpp:495 and 497). The value reaches Init() straight from
// the user-editable config file:
//
//     servermanagerirc.cpp:66: myConfig.readConfigInt("AdminIRCServerPort")
//     servermanagerirc.cpp:78: myConfig.readConfigInt("LobbyIRCServerPort")
//
// No guard rejects out-of-range values, so a configured 70000 connects to port
// 4464 (70000 & 0xFFFF), 65536 connects to port 0, and -1 (read as int) becomes
// UINT_MAX and connects to 65535. Every other port entry point was already
// fixed (serveraccepthelper.h:130, serveracceptwebhelper.cpp:59,
// clientstate.cpp:107), but the IRC path was missed. The bot then silently
// connects to an unintended service, or fails with an opaque error and no
// "invalid port" diagnostic, breaking admin commands and lobby relay.
//
// Fix
// ---
//     if (serverPort == 0 || serverPort > 65535) {
//         throw PokerTHException(__FILE__, __LINE__, ERR_SOCK_INVALID_PORT, 0);
//     }
//
// Ports 1..65535 are all legal for an outbound client connection, so unlike
// the listener guards privileged ports are not rejected here.
//
// This test models both call paths, shows which ports slip through the buggy
// version, and checks the real source file so the regression cannot return.
//
// Compile:
//   g++ -std=c++23 -Wall -Wextra -o /tmp/test_irc_port_upper_bound_bug test_irc_port_upper_bound_bug.cpp
//   /tmp/test_irc_port_upper_bound_bug

#include <cstdio>
#include <fstream>
#include <iterator>
#include <string>

static_assert(sizeof(unsigned short) == 2, "test assumes a 16-bit unsigned short");

static bool connectAttempt(unsigned configured, bool fixed, unsigned short &connectedPort)
{
    if (fixed && (configured == 0 || configured > 65535))
        return false;
    connectedPort = static_cast<unsigned short>(configured);
    return true;
}

static std::string findSourceFile()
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

static std::string stripWhitespace(const std::string &s)
{
    std::string result;
    for (char c : s) {
        if (c != ' ' && c != '\t' && c != '\n' && c != '\r') result += c;
    }
    return result;
}

struct Case {
    unsigned configured;
    unsigned short expected;
    bool shouldConnect;
    const char *note;
};

int main()
{
    const Case cases[] = {
        { 1,           1,     true,  "lowest legal port" },
        { 194,         194,   true,  "privileged port is legal for a client" },
        { 6667,        6667,  true,  "shipped default" },
        { 65535,       65535, true,  "highest legal port" },
        { 0,           0,     false, "port zero" },
        { 65536,       0,     false, "first out-of-range port (wraps to 0)" },
        { 70000,       4464,  false, "70000 & 0xFFFF == 4464" },
        { 4294967295u, 65535, false, "-1 read as int, narrowed to UINT_MAX" },
    };

    int failures = 0;
    bool reproduced = false;
    std::printf("IRC port bounds regression test\n\n");

    for (const Case &c : cases) {
        unsigned short buggyPort = 0;
        unsigned short fixedPort = 0;
        const bool buggyConnect = connectAttempt(c.configured, false, buggyPort);
        const bool fixedConnect = connectAttempt(c.configured, true, fixedPort);

        std::printf("configured=%10u expected=%5u shouldConnect=%-5s | buggy: connect=%-5s port=%5u | fixed: connect=%-5s port=%5u  (%s)\n",
                    c.configured, c.expected, c.shouldConnect ? "yes" : "no",
                    buggyConnect ? "yes" : "no", buggyPort,
                    fixedConnect ? "yes" : "no", fixedPort, c.note);

        if (fixedConnect != c.shouldConnect) {
            std::printf("  FAIL: fixed guard accepted/rejected the wrong port\n");
            ++failures;
        }
        if (fixedConnect && fixedPort != c.expected) {
            std::printf("  FAIL: fixed path connected to the wrong port\n");
            ++failures;
        }
        if (!c.shouldConnect && buggyConnect && buggyPort != c.configured)
            reproduced = true;
    }

    if (reproduced) {
        std::printf("\n  PASS: buggy path silently connected to an illegal port (bug reproduced)\n");
    } else {
        std::printf("\n  FAIL: test does not reproduce the buggy narrowing\n");
        ++failures;
    }

    std::printf("\nSource checks\n");
    const std::string path = findSourceFile();
    if (path.empty()) {
        std::printf("FAIL: ircthread.cpp not found\n");
        ++failures;
    } else {
        std::ifstream f(path);
        const std::string src((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
        const std::string flat = stripWhitespace(src);
        const std::string good = "if(serverPort==0||serverPort>65535){throwPokerTHException(__FILE__,__LINE__,ERR_SOCK_INVALID_PORT,0);}";
        if (flat.find(good) != std::string::npos) {
            std::printf("  PASS: port bounds guard found in %s\n", path.c_str());
        } else {
            std::printf("  FAIL: '%s' NOT found in %s\n", good.c_str(), path.c_str());
            ++failures;
        }
        const std::string bad = "if(IsRunning()){throwPokerTHException(__FILE__,__LINE__,ERR_SOCK_INTERNAL,0);}if(serverAddress.empty()";
        if (flat.find(bad) == std::string::npos) {
            std::printf("  PASS: unguarded Init() path is gone\n");
        } else {
            std::printf("  FAIL: unguarded Init() path still present in %s\n", path.c_str());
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
