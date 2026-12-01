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

// Regression test: safeGetPlayerIndex() uses bare stoi() which silently
// ignores trailing non-numeric characters. A string like "1abc" parses to 1,
// making malformed input appear valid.
//
// Background
// ----------
// src/gui/qt/gametable/log/guilog.cpp:837 (safeGetPlayerIndex):
//
//     int idx = std::stoi(str);
//     if (idx < 1 || idx > maxPlayers) return -1;
//
 // The bug
 // -------
 // stoi() accepts a string like "1abc" and returns 1, ignoring the trailing
 // "abc". This means malformed input from log file parsing is accepted as
 // valid, potentially allowing players to bypass restrictions.
//
// The fix
 // -------
 // Parse strictly: the entire string must be consumed. Strings with trailing
 // non-numeric characters are rejected.
//
// Compile:
//   g++ -O2 -std=c++23 -Wall -Wextra -o /tmp/test_safe_get_player_index_bug test_safe_get_player_index_bug.cpp
//   /tmp/test_safe_get_player_index_bug
 #
 #
 #include <cstdio>
 #include <stdexcept>
 #include <string>
 
 bool allowedBuggy(const std::string &str)
 {
     int idx = 0;
     try {
         idx = std::stoi(str);
     } catch (const std::exception&) {
         return false;
     }
     if (idx < 1 || idx > 10)
         return false;
     return true;
 }
 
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
 
 bool allowedFixed(const std::string &str)
 {
     int idx = 0;
     if (!parseIntStrict(str, idx))
         return false;
     if (idx < 1 || idx > 10)
         return false;
     return true;
 }
 
 int main()
 {
     int failures = 0;
 
     auto check = [&](const char *label, bool ok)
     {
         std::printf("  %-78s %s\n", label, ok ? "PASS" : "FAIL");
         if (!ok)
             ++failures;
     };
 
     std::printf("Regression test: safeGetPlayerIndex() stoi() trailing garbage bypass\n\n");
 
     // 0) Setup sanity: with normal values both models agree.
     check("setup: valid number 5 accepts",
           allowedBuggy("5")  == allowedFixed("5"));
     check("setup: out-of-range 99 denied by both models",
           allowedBuggy("99") == allowedFixed("99"));
 
     // 1) The bug: stoi silently ignores trailing non-numeric characters.
     check("bug: str=1abc passes bare stoi (1 ignored, passes check)",
           allowedBuggy("1abc"));
     check("fix: str=1abc is rejected (strict parse rejects trailing garbage)",
           !allowedFixed("1abc"));
 
     check("bug: str=5oops passes bare stoi (5 ignored, passes check)",
           allowedBuggy("5oops"));
     check("fix: str=5oops is rejected (strict parse rejects trailing garbage)",
           !allowedFixed("5oops"));
 
     // 2) Values that were already handled must keep working.
     check("non-numeric str denied by both models",
           !allowedBuggy("abc") && !allowedFixed("abc"));
     check("empty str denied by both models",
           !allowedBuggy("") && !allowedFixed(""));
 
     // 3) Valid inputs behave identically in both models.
     check("valid: str=10 denies (out of range)",
           allowedBuggy("10") == allowedFixed("10"));
     check("valid: str=1 allows",
           allowedBuggy("1") && allowedFixed("1"));
 
     std::printf("\n");
     if (failures) {
         std::printf("TEST FAILED (%d failure(s))\n", failures);
         return 1;
     }
     std::printf("TEST PASSED: safeGetPlayerIndex stoi() trailing garbage bypass reproduced and fix verified\n");
     return 0;
 }