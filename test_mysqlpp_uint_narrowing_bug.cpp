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

// Regression test: mysqlpp::String::operator unsigned int() silently narrows
// out-of-range DB values in parseUIntStrict() (src/dbofficial/mysqlpp_compat.h).
//
// Bug
// ---
// The "strict" unsigned parser was:
//
//   out = std::stoul(value, &pos);          // stoul() returns unsigned long
//   return pos == value.size();
//
// `out` is an unsigned int, so the unsigned long result is implicitly narrowed.
// On LP64 (Linux x86-64) unsigned long is 64-bit while unsigned int is 32-bit:
//
//   "4294967296" (2^32)  -> 0            (== DB_ID_INVALID!) but reported OK
//   "-1"                 -> 4294967295   (UINT_MAX)        but reported OK
//
// A malformed/oversized numeric column (e.g. the inserted game id read in
// asyncdbcreategame.cpp: `DB_id insertId = tmpResult[0][0];`) is therefore
// accepted and wrapped instead of being rejected, producing a bogus id.
// Only values beyond ULONG_MAX throw and get rejected - everything in
// (UINT_MAX, ULONG_MAX] silently wraps.
//
// Fix
// ---
// Parse into a full-width unsigned long, reject a leading minus sign, and
// range-check against UINT_MAX *before* narrowing:
//
//   unsigned long parsed = std::stoul(value, &pos);
//   if (pos != value.size() || value[0] == '-'
//           || parsed > std::numeric_limits<unsigned int>::max())
//       return false;
//   out = static_cast<unsigned int>(parsed);
//
// Compile:
//   g++ -std=c++23 -Wall -Wextra -o /tmp/test_mysqlpp_uint_narrowing_bug \
//       test_mysqlpp_uint_narrowing_bug.cpp
//   /tmp/test_mysqlpp_uint_narrowing_bug

#include <cstdio>
#include <fstream>
#include <iterator>
#include <limits>
#include <string>

namespace {

// Faithful model of the buggy parser (mysqlpp_compat.h before the fix).
bool parseUIntBuggy(const std::string &value, unsigned int &out)
{
    if (value.empty())
        return false;
    std::size_t pos = 0;
    try {
        out = std::stoul(value, &pos);   // implicit 64 -> 32 bit narrowing
    } catch (const std::exception &) {
        return false;
    }
    return pos == value.size();
}

// Model of the fixed parser: full-width parse, reject '-', range-check.
bool parseUIntFixed(const std::string &value, unsigned int &out)
{
    if (value.empty())
        return false;
    std::size_t pos = 0;
    try {
        unsigned long parsed = std::stoul(value, &pos);
        if (pos != value.size() || value[0] == '-'
                || parsed > std::numeric_limits<unsigned int>::max())
            return false;
        out = static_cast<unsigned int>(parsed);
    } catch (const std::exception &) {
        return false;
    }
    return true;
}

struct ParseResult {
    bool ok;
    unsigned int value;
};

std::string valueName(unsigned int v)
{
    if (v == 0) return "0 (DB_ID_INVALID)";
    if (v == std::numeric_limits<unsigned int>::max()) return "UINT_MAX (4294967295)";
    return std::to_string(v);
}

std::string findSourceFile()
{
    const char *candidates[] = {
        "src/dbofficial/mysqlpp_compat.h",
        "../src/dbofficial/mysqlpp_compat.h",
        "../../src/dbofficial/mysqlpp_compat.h",
    };
    for (const char *path : candidates) {
        std::ifstream f(path);
        if (f.good()) return path;
    }
    return "";
}

std::string stripWhitespace(const std::string &s)
{
    std::string result;
    for (char c : s) {
        if (c != ' ' && c != '\t' && c != '\n' && c != '\r') result += c;
    }
    return result;
}

} // namespace

int main()
{
    int failures = 0;
    std::printf("mysqlpp::String unsigned-int narrowing regression test\n\n");

    struct Case {
        const char *input;
        bool expectBuggyOk;
        unsigned int expectBuggyVal;
        bool expectFixedOk;
        unsigned int expectFixedVal;
        const char *description;
    };

    const Case cases[] = {
        {"4294967296", true, 0u, false, 0u,
            "2^32 wraps to 0 / DB_ID_INVALID but is reported as parsed"},
        {"-1", true, std::numeric_limits<unsigned int>::max(), false, 0u,
            "negative sign wraps to UINT_MAX but is reported as parsed"},
        {"4294967295", true, std::numeric_limits<unsigned int>::max(),
            true, std::numeric_limits<unsigned int>::max(),
            "UINT_MAX is the largest legal value - both must accept"},
        {"42", true, 42u, true, 42u,
            "ordinary value must still parse identically"},
        {"12abc", false, 12u, false, 0u,
            "trailing garbage must still be rejected (previous fix)"},
        {"18446744073709551616", false, 0u, false, 0u,
            "beyond ULONG_MAX throws and is rejected by both"},
    };

    for (const Case &c : cases) {
        unsigned int buggyVal = 0;
        unsigned int fixedVal = 0;
        const bool buggyOk = parseUIntBuggy(c.input, buggyVal);
        const bool fixedOk = parseUIntFixed(c.input, fixedVal);
        std::printf("input \"%s\" (%s)\n", c.input, c.description);
        std::printf("  buggy: ok=%s value=%s\n",
                    buggyOk ? "true" : "false", valueName(buggyVal).c_str());
        std::printf("  fixed: ok=%s value=%s\n",
                    fixedOk ? "true" : "false", valueName(fixedVal).c_str());
        if (buggyOk != c.expectBuggyOk || buggyVal != c.expectBuggyVal
                || fixedOk != c.expectFixedOk || fixedVal != c.expectFixedVal) {
            std::printf("  FAIL: unexpected result\n");
            ++failures;
        } else {
            std::printf("  PASS\n");
        }
    }

    // Guard the real source so the range check cannot silently regress.
    const std::string path = findSourceFile();
    if (path.empty()) {
        std::printf("\nNOTE: mysqlpp_compat.h not found; skipping source check\n");
    } else {
        std::ifstream f(path);
        const std::string src((std::istreambuf_iterator<char>(f)),
                              std::istreambuf_iterator<char>());
        const std::string flat = stripWhitespace(src);
        const std::string buggyPattern = "out=std::stoul(value,&pos)";
        const std::string parsedPattern = "unsignedlongparsed=std::stoul(value,&pos)";
        const std::string rangePattern =
            "parsed>std::numeric_limits<unsignedint>::max()";
        bool sourceOk = true;
        if (flat.find(buggyPattern) != std::string::npos) {
            std::printf("\nFAIL: source check: narrowing '%s' still present in %s\n",
                        buggyPattern.c_str(), path.c_str());
            sourceOk = false;
        }
        if (flat.find(parsedPattern) == std::string::npos) {
            std::printf("\nFAIL: source check: full-width parse '%s' missing in %s\n",
                        parsedPattern.c_str(), path.c_str());
            sourceOk = false;
        }
        if (flat.find(rangePattern) == std::string::npos) {
            std::printf("\nFAIL: source check: range check '%s' missing in %s\n",
                        rangePattern.c_str(), path.c_str());
            sourceOk = false;
        }
        if (sourceOk) {
            std::printf("\nSource check (%s): full-width parse and UINT_MAX range check present;\n"
                        "  narrowing assignment removed\n", path.c_str());
        } else {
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
