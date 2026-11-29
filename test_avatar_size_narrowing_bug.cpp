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

// Regression test: narrowing of a 64-bit avatar file size to `unsigned` before
// range validation in AvatarManager::OpenAvatarFileForChunkRead().
//
// Bug
// ---
// src/core/avatarmanager.cpp:
//
//   std::streamoff posDiff(endPos - startPos);   // 64-bit on LP64
//   if (posDiff < 0) { ... return retVal; }
//   outFileSize = static_cast<unsigned>(posDiff); // narrowed to 32-bit FIRST
//   if (outFileSize >= MIN_AVATAR_FILE_SIZE && outFileSize <= MAX_AVATAR_FILE_SIZE) {
//
// MIN_AVATAR_FILE_SIZE == 32 and MAX_AVATAR_FILE_SIZE == 30720
// (src/core/avatarmanager.h:46-47). The only pre-narrowing check is `posDiff < 0`,
// so any 64-bit size that is congruent to a value in [32, 30720] modulo 2^32
// wraps to a valid-looking `unsigned`. For example a file of 2^32+40 bytes
// becomes outFileSize == 40 and passes validation. AvatarFileToNetPackets()
// (same file, ~line 212) then declares avatarsize=40 in the header, reads only
// 40 bytes and `fileSize != totalBytesRead` succeeds, so a corrupt, truncated
// "avatar" is served to clients. Negative sizes and ordinary sizes behave
// correctly; only wrap-around sizes are misvalidated.
//
// Fix
// ---
// Validate the size at its native 64-bit width before narrowing it:
//
//   std::streamoff posDiff(endPos - startPos);
//   if (posDiff < MIN_AVATAR_FILE_SIZE || posDiff > MAX_AVATAR_FILE_SIZE) {
//       LOG_ERROR("Invalid avatar file size");
//       return retVal;
//   }
//   outFileSize = static_cast<unsigned>(posDiff);
//
// Compile:
//   g++ -std=c++23 -Wall -Wextra -o /tmp/test_avatar_size_narrowing_bug test_avatar_size_narrowing_bug.cpp
//   /tmp/test_avatar_size_narrowing_bug

#include <cstdint>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <string>

static constexpr std::int64_t MIN_AVATAR_FILE_SIZE = 32;
static constexpr std::int64_t MAX_AVATAR_FILE_SIZE = 30720;

// Stand-in for `unsigned` (32-bit on all supported platforms).
static std::uint32_t narrowToUnsigned(std::int64_t value)
{
    return static_cast<std::uint32_t>(value);
}

// Model of the buggy validation: narrow to unsigned first, then range-check.
static bool isSizeValidBuggy(std::int64_t posDiff)
{
    if (posDiff < 0) return false;
    const std::uint32_t fileSize = narrowToUnsigned(posDiff);
    return fileSize >= MIN_AVATAR_FILE_SIZE && fileSize <= MAX_AVATAR_FILE_SIZE;
}

// Model of the fixed validation: range-check at native width, then narrow.
static bool isSizeValidFixed(std::int64_t posDiff)
{
    if (posDiff < MIN_AVATAR_FILE_SIZE || posDiff > MAX_AVATAR_FILE_SIZE) return false;
    return true;
}

static std::string findSourceFile()
{
    const char *candidates[] = {
        "src/core/avatarmanager.cpp",
        "../src/core/avatarmanager.cpp",
        "../../src/core/avatarmanager.cpp",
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

static int checkCase(const char *name, std::int64_t size, bool expectedBuggy, bool expectedFixed)
{
    const bool buggy = isSizeValidBuggy(size);
    const bool fixed = isSizeValidFixed(size);
    std::printf("%-34s size=%-12lld buggy=%-3s fixed=%-3s\n",
                name, static_cast<long long>(size),
                buggy ? "yes" : "no", fixed ? "yes" : "no");
    if (buggy != expectedBuggy || fixed != expectedFixed) {
        std::printf("  FAIL: expected buggy=%s fixed=%s\n",
                    expectedBuggy ? "yes" : "no", expectedFixed ? "yes" : "no");
        return 1;
    }
    return 0;
}

int main()
{
    int failures = 0;
    std::printf("AvatarManager file-size narrowing regression test\n\n");

    // Ordinary sizes: both implementations agree.
    failures += checkCase("empty file", 0, false, false);
    failures += checkCase("below minimum", 31, false, false);
    failures += checkCase("exactly minimum", 32, true, true);
    failures += checkCase("ordinary avatar", 4096, true, true);
    failures += checkCase("exactly maximum", 30720, true, true);
    failures += checkCase("above maximum", 30721, false, false);
    failures += checkCase("negative size", -1, false, false);

    // Wrap-around sizes: the bug accepts them, the fix rejects them.
    const std::int64_t twoPow32 = 1LL << 32;
    failures += checkCase("2^32 + 40 (wraps to 40)", twoPow32 + 40, true, false);
    failures += checkCase("2^32 + 100 (wraps to 100)", twoPow32 + 100, true, false);
    failures += checkCase("2^32 + 30720 (wraps to max)", twoPow32 + 30720, true, false);
    failures += checkCase("2^32 + 30721 (wraps past max)", twoPow32 + 30721, false, false);

    // Demonstrate the downstream consequence: the header advertises the
    // wrapped size while the stream really contains the full file.
    {
        const std::int64_t actualSize = twoPow32 + 40;
        const std::uint32_t declaredSize = narrowToUnsigned(actualSize);
        std::printf("\nwrap-around file: actual=%lld bytes, declared=%u bytes\n",
                    static_cast<long long>(actualSize), declaredSize);
        if (!isSizeValidBuggy(actualSize) || declaredSize != 40 || isSizeValidFixed(actualSize)) {
            std::printf("  FAIL: bug must accept a wrapped 40-byte declaration, fix must reject\n");
            ++failures;
        }
    }

    // Guard the real source so the type-correct validation cannot regress.
    const std::string path = findSourceFile();
    if (path.empty()) {
        std::printf("\nNOTE: avatarmanager.cpp not found; skipping source check\n");
    } else {
        std::ifstream f(path);
        const std::string src((std::istreambuf_iterator<char>(f)),
                              std::istreambuf_iterator<char>());
        const std::string flat = stripWhitespace(src);
        const std::string fixedGuard =
            "if(posDiff<MIN_AVATAR_FILE_SIZE||posDiff>MAX_AVATAR_FILE_SIZE)";
        const std::string buggyGuard =
            "outFileSize=static_cast<unsigned>(posDiff);if(outFileSize>=MIN_AVATAR_FILE_SIZE&&outFileSize<=MAX_AVATAR_FILE_SIZE)";
        if (flat.find(fixedGuard) == std::string::npos) {
            std::printf("\nFAIL: source check: native-width validation '%s' missing in %s\n",
                        fixedGuard.c_str(), path.c_str());
            ++failures;
        } else if (flat.find(buggyGuard) != std::string::npos) {
            std::printf("\nFAIL: source check: narrow-before-validate pattern still present in %s\n",
                        path.c_str());
            ++failures;
        } else {
            std::printf("\nSource check (%s): native-width validation present, "
                        "narrow-before-validate removed\n", path.c_str());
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
