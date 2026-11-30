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

// Regression test: IRC admin commands with a missing argument reuse the whole
// message as the argument, because tellg() returns -1 at end of stream.
//
// Background
// ----------
// ServerAdminBot::SignalIrcChatMsg() (src/net/serveradminbot.cpp) parses six
// commands that take a free-form remainder argument (kick, removegame, showip,
// bannick, chat and msg) with this fragment, repeated at lines 104-106,
// 114-116, 127-129, 138-140, 229-231 and 238-240:
//
//     istringstream msgStream(msg);
//     string target;
//     msgStream >> target;
//     string command;
//     msgStream >> command;
//     ...
//     while (msgStream.peek() == ' ')
//         msgStream.get();
//     string arg(msgStream.str().substr(
//         static_cast<size_t>(std::max(std::streampos(0), msgStream.tellg()))));
//     if (!arg.empty()) { ... }
//
// The bug
// -------
// When the admin sends a command without an argument (e.g. "Bot: kick"), the
// `>> command` extraction hits end of input and sets eofbit. A subsequent
// peek() also returns EOF, and tellg() on a stream in this state returns
// streampos(-1). std::max(streampos(0), streampos(-1)) is streampos(0), so
// substr(0) returns the ENTIRE original message instead of an empty string.
// The `if (!arg.empty())` guard therefore never fires:
//
//     "Bot: kick"   -> tries to kick a player literally named "Bot: kick"
//     "Bot: chat"   -> broadcasts the literal text "Bot: chat" globally
//     "Bot: msg"    -> pops up a global message box reading "Bot: msg"
//     "Bot: banip"  -> (after its own separate extraction) misparses
//
// A trailing space ("Bot: kick ") is affected too: the space is consumed by
// the loop, the following peek() sets eofbit, and tellg() again returns -1.
//
// The fix
// -------
// Extract the remainder through a helper that checks tellg() for the -1
// sentinel and returns an empty string in that case. The stream itself is
// left untouched, so all commands with a real argument keep their exact
// previous behaviour (including embedded/multiple spaces).
//
// This standalone test uses a real std::istringstream, so the stream-state
// semantics (eofbit, peek(), tellg()) come from the C++ standard library
// rather than being assumed. No Qt, Boost or server objects are required.

#include <algorithm>
#include <cstdio>
#include <sstream>
#include <string>

using std::istringstream;
using std::streampos;
using std::string;

// ---------- model of the buggy extraction (serveradminbot.cpp) ----------

static string extractArgumentBuggy(const string &msg)
{
	istringstream msgStream(msg);
	string target;
	msgStream >> target;
	string command;
	msgStream >> command;
	while (msgStream.peek() == ' ')
		msgStream.get();
	return msgStream.str().substr(static_cast<size_t>(std::max(streampos(0), msgStream.tellg())));
}

// ---------- model of the fixed extraction ----------

static string getStreamRemainder(istringstream &msgStream)
{
	while (msgStream.peek() == ' ')
		msgStream.get();
	const streampos pos = msgStream.tellg();
	if (pos < streampos(0))
		return string();
	return msgStream.str().substr(static_cast<size_t>(pos));
}

static string extractArgumentFixed(const string &msg)
{
	istringstream msgStream(msg);
	string target;
	msgStream >> target;
	string command;
	msgStream >> command;
	return getStreamRemainder(msgStream);
}

// ---------- test harness ----------

static int failures = 0;

static void check(bool condition, const char *message)
{
	if (condition) {
		printf("PASS: %s\n", message);
	} else {
		printf("FAIL: %s\n", message);
		++failures;
	}
}

static void checkArgument(const char *msg, const char *expected)
{
	const string fixed = extractArgumentFixed(msg);
	printf("      '%s' -> '%s'\n", msg, fixed.c_str());
	check(fixed == expected, "fixed extraction returns the expected argument");
}

int main()
{
	printf("Testing IRC admin bot missing-argument bug\n\n");

	// 1. Reproduce the bug on all six affected commands.
	check(extractArgumentBuggy("Bot: kick") == "Bot: kick",
		  "bug repro: 'kick' with no argument yields the whole message");
	check(extractArgumentBuggy("Bot: removegame") == "Bot: removegame",
		  "bug repro: 'removegame' with no argument yields the whole message");
	check(extractArgumentBuggy("Bot: showip") == "Bot: showip",
		  "bug repro: 'showip' with no argument yields the whole message");
	check(extractArgumentBuggy("Bot: bannick") == "Bot: bannick",
		  "bug repro: 'bannick' with no argument yields the whole message");
	check(extractArgumentBuggy("Bot: chat") == "Bot: chat",
		  "bug repro: 'chat' with no argument yields the whole message");
	check(extractArgumentBuggy("Bot: msg") == "Bot: msg",
		  "bug repro: 'msg' with no argument yields the whole message");

	// 2. A trailing space triggers it as well.
	check(extractArgumentBuggy("Bot: kick ") == "Bot: kick ",
		  "bug repro: trailing space still yields the whole message");

	// 3. The fix: a missing argument is empty, so the guard suppresses the action.
	checkArgument("Bot: kick", "");
	checkArgument("Bot: kick ", "");
	checkArgument("Bot: removegame", "");
	checkArgument("Bot: showip", "");
	checkArgument("Bot: bannick", "");
	checkArgument("Bot: chat", "");
	checkArgument("Bot: msg", "");

	// 4. No regression for real arguments: buggy and fixed must agree.
	const char *withArgument[] = {
		"Bot: kick Alice", "Bot: kick  Alice Smith", "Bot: kick Alice ",
		"Bot: removegame Bob", "Bot: showip Carol", "Bot: bannick ^Bot.*",
		"Bot: chat hello world", "Bot: msg Server going down in 5 minutes"
	};
	for (const char *msg : withArgument) {
		const string buggy = extractArgumentBuggy(msg);
		const string fixed = extractArgumentFixed(msg);
		printf("      '%s' -> '%s'\n", msg, fixed.c_str());
		check(!fixed.empty() && buggy == fixed,
			  "fix: a real argument is unchanged from the old behaviour");
	}

	if (failures > 0) {
		printf("\nTEST FAILED: %d failure(s)\n", failures);
		return 1;
	}
	printf("\nTEST PASSED: IRC admin bot missing-argument bug reproduced and fix verified\n");
	return 0;
}
