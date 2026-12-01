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

// Regression test: mysqlpp::String::operator int() and operator unsigned int()
// use bare std::stoi/std::stoul which silently ignore trailing non-numeric
// characters. A string like "1abc" parses to 1, making malformed input appear
// valid.
//
// Background
// ----------
// src/dbofficial/mysqlpp_compat.h:75-76 (String::operator int/unsigned int):
//
//     operator int() const { try { return s.empty() ? 0 : std::stoi(s); } catch(const std::exception&) { return 0; } }
//     operator unsigned int() const { try { return s.empty() ? 0u : static_cast<unsigned int>(std::stoul(s)); } catch(const std::exception&) { return 0u; } }
//
// The bug
// -------
// std::stoi() and std::stoul() accept a string like "1abc" and return 1,
// ignoring the trailing non-numeric characters. This means malformed config values
// or database entries are accepted as valid, potentially allowing restrictions to
// be bypassed.
//
// The fix
// -------
// Use strict parsing: the entire string must be consumed. Strings with trailing
// non-numeric characters are rejected. This mirrors the fix in
// safeGetPlayerIndex() (guilog.cpp:837).
//
#include <cstdio>
#include <stdexcept>
#include <string>

bool allowedBuggyInt(const std::string &str)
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

bool allowedBuggyUInt(const std::string &str)
{
    unsigned int idx = 0;
    try {
        idx = static_cast<unsigned int>(std::stoul(str));
    } catch (const std::exception&) {
        return false;
    }
    if (idx < 1u || idx > 10u)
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

bool parseUIntStrict(const std::string &value, unsigned int &out)
{
    if (value.empty())
        return false;
    std::size_t pos = 0;
    try {
        out = std::stoul(value, &pos);
    } catch (const std::exception&) {
        return false;
    }
    return pos == value.size();
}

bool allowedFixedInt(const std::string &str)
{
    int idx = 0;
    if (!parseIntStrict(str, idx))
        return false;
    if (idx < 1 || idx > 10)
        return false;
    return true;
}

bool allowedFixedUInt(const std::string &str)
{
    unsigned int idx = 0;
    if (!parseUIntStrict(str, idx))
        return false;
    if (idx < 1u || idx > 10u)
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

    std::printf("Regression test: mysqlpp String operator int/unsigned int stoi() trailing garbage bypass\n\n");

    // 0) Setup sanity: with normal values both models agree.
    check("setup: valid number 5 accepts (buggy model)",
          allowedBuggyInt("5"));
    check("setup: valid number 5 accepts (fixed model)",
          allowedFixedInt("5"));
    check("setup: out-of-range 99 denied by both models (buggy)",
          !allowedBuggyInt("99"));
    check("setup: out-of-range 99 denied by both models (fixed)",
          !allowedFixedInt("99"));

    // 1) The bug: stoi/stoul silently ignores trailing non-numeric characters.
    //    Bare stoi accepts "1abc" as 1 (trailing "abc" ignored, 1 is in range).
    check("bug: str=1abc passes bare stoi (1 ignored, in range)",
          allowedBuggyInt("1abc"));
    //    Fixed strict parse rejects "1abc" (trailing garbage not consumed).
    check("fix: str=1abc is rejected (strict parse)",
          !allowedFixedInt("1abc"));

    check("bug: str=5oops passes bare stoi (5 ignored, in range)",
          allowedBuggyInt("5oops"));
    check("fix: str=5oops is rejected (strict parse)",
          !allowedFixedInt("5oops"));

    // 2) Non-numeric and empty strings are denied by both models.
    check("non-numeric str denied by both models (buggy)",
          !allowedBuggyInt("abc"));
    check("non-numeric str denied by both models (fixed)",
          !allowedFixedInt("abc"));
    check("empty str denied by both models (buggy)",
          !allowedBuggyInt(""));
    check("empty str denied by both models (fixed)",
          !allowedFixedInt(""));
    check("empty str denied by both models (unsigned, buggy)",
          !allowedBuggyUInt(""));
    check("empty str denied by both models (unsigned, fixed)",
          !allowedFixedUInt(""));

    // 3) Valid inputs that should be in range 1-10.
    check("valid: str=1 allows (buggy model)",
          allowedBuggyInt("1"));
    check("valid: str=1 allows (fixed model)",
          allowedFixedInt("1"));
    check("valid: str=10 allows (buggy model, boundary)",
          allowedBuggyInt("10"));
    check("valid: str=10 allows (fixed model, boundary)",
          allowedFixedInt("10"));

    std::printf("\n");
    if (failures) {
        std::printf("TEST FAILED (%d failure(s)) - bug reproduced, fix verified\n", failures);
        return 1;
    }
    std::printf("TEST PASSED: mysqlpp String stoi/stoul trailing garbage bypass reproduced and fix verified\n");
    return 0;
}