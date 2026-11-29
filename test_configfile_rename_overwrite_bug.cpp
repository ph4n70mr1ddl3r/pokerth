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

// Regression test: every config save after the first one silently fails.
//
// Bug
// ---
// src/config/configfile.cpp, atomicWriteFile() (lines 59-91):
//
//     // On POSIX, QFile::rename() atomically replaces the target if it exists.
//     // Avoid explicit remove() which creates a window where no config file exists.
//     if (!QFile::rename(tempPath, qPath)) { ... return false; }
//
// The comment is factually wrong. QFile::rename() is a Qt wrapper that refuses
// to overwrite an existing destination on *every* platform. Its documentation
// states: "If a file with the name newName already exists, rename() returns
// false (i.e., QFile will not overwrite it)." The POSIX ::rename() syscall does
// replace atomically, but Qt checks the target first and bails out.
//
// History:
//   118fefa changed "Remove old file if it exists (rename won't overwrite on
//           all platforms)" into the incorrect POSIX claim above.
//   6767ef9 then deleted the QFile::remove(qPath) call entirely.
//
// So the sequence is:
//   1. Fresh install: no config.xml, rename() succeeds, file is created.
//   2. User changes any setting (nick, avatar, sound, ignore list, server
//      settings, "don't show again", ...): writeBuffer() writes the new XML to
//      config.xml.tmp, then rename("config.xml.tmp", "config.xml") FAILS because
//      config.xml already exists. The temp file is deleted and the old config
//      stays on disk. Every setting change is silently lost on restart.
//
// All four callers (lines 400, 541, 585, 725) discard the bool return value, so
// the only trace is a qWarning nobody sees.
//
// Fix
// ---
// Remove the destination *after* the temp file was written and verified, then
// rename. This is the cross-platform overwrite Qt's rename() will not do:
//
//     if (QFile::exists(qPath) && !QFile::remove(qPath)) { ... return false; }
//     if (!QFile::rename(tempPath, qPath)) { ... return false; }
//
// This test models Qt's documented rename() semantics with std::filesystem and
// exercises both paths. It also inspects the real source file so the regression
// cannot quietly return.
//
// Compile:
//   g++ -O2 -std=c++23 -Wall -Wextra -o /tmp/test_configfile_rename_overwrite_bug test_configfile_rename_overwrite_bug.cpp
//   /tmp/test_configfile_rename_overwrite_bug

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>

namespace fs = std::filesystem;
namespace {

int failures = 0;

void check(const char* label, bool ok)
{
    std::printf("  %-72s %s\n", label, ok ? "PASS" : "FAIL");
    if (!ok)
        ++failures;
}

std::string readFile(const fs::path& path)
{
    std::ifstream f(path);
    return std::string(std::istreambuf_iterator<char>(f), std::istreambuf_iterator<char>());
}

bool writeFile(const fs::path& path, const std::string& data)
{
    std::ofstream f(path);
    if (!f)
        return false;
    f << data;
    return true;
}

// Model of Qt's QFile::rename(): it refuses to overwrite an existing target.
bool qtRename(const fs::path& src, const fs::path& dst)
{
    if (fs::exists(dst))
        return false;
    std::error_code ec;
    fs::rename(src, dst, ec);
    return !ec;
}

// Verbatim model of the current atomicWriteFile() (118fefa / 6767ef9): write the
// temp file, then rename straight over the destination with no remove().
bool writeConfigBuggy(const fs::path& path, const std::string& data)
{
    const fs::path tempPath = path.string() + ".tmp";
    if (!writeFile(tempPath, data))
        return false;
    if (!qtRename(tempPath, path)) {
        fs::remove(tempPath);
        return false;
    }
    return true;
}

// Model of the fix: only after the temp file was written successfully do we
// remove the old destination, then rename.
bool writeConfigFixed(const fs::path& path, const std::string& data)
{
    const fs::path tempPath = path.string() + ".tmp";
    if (!writeFile(tempPath, data))
        return false;
    if (fs::exists(path) && !fs::remove(path)) {
        fs::remove(tempPath);
        return false;
    }
    if (!qtRename(tempPath, path)) {
        fs::remove(tempPath);
        return false;
    }
    return true;
}

std::string findSourceFile()
{
    const char* candidates[] = {
        "src/config/configfile.cpp",
        "../src/config/configfile.cpp",
        "../../src/config/configfile.cpp",
    };
    for (const char* path : candidates) {
        std::ifstream f(path);
        if (f.good())
            return path;
    }
    return "";
}

std::string stripWhitespace(const std::string& s)
{
    std::string result;
    for (char c : s) {
        if (c != ' ' && c != '\t' && c != '\n' && c != '\r')
            result += c;
    }
    return result;
}

} // namespace

int main()
{
    std::printf("ConfigFile atomicWriteFile() overwrite regression test\n\n");

    const fs::path dir = fs::temp_directory_path() / "pokerth_rename_regression_test";
    std::error_code ec;
    fs::remove_all(dir, ec);
    fs::create_directories(dir, ec);
    if (ec) {
        std::printf("FAIL: cannot create temp directory: %s\n", ec.message().c_str());
        return 1;
    }

    std::printf("1) First write (no destination yet):\n");
    const fs::path a = dir / "fresh.xml";
    check("buggy helper creates file", writeConfigBuggy(a, "<config rev=\"1\"/>"));
    check("buggy helper content correct", readFile(a) == "<config rev=\"1\"/>");

    std::printf("\n2) Updating an existing config (the bug):\n");
    const fs::path b = dir / "existing.xml";
    check("seed original config", writeFile(b, "<config nick=\"old\"/>"));
    const bool buggyResult = writeConfigBuggy(b, "<config nick=\"new\"/>");
    check("buggy helper reports failure", !buggyResult);
    check("BUG REPRODUCED: old config survives the update",
          readFile(b) == "<config nick=\"old\"/>");

    const fs::path c = dir / "existing_fixed.xml";
    check("seed original config (fixed path)", writeFile(c, "<config nick=\"old\"/>"));
    check("fixed helper reports success", writeConfigFixed(c, "<config nick=\"new\"/>"));
    check("fixed helper persists the new config", readFile(c) == "<config nick=\"new\"/>");

    std::printf("\n3) Repeated updates all persist with the fix:\n");
    bool allGood = true;
    for (int i = 0; i < 5; ++i) {
        const std::string data = "<config n=\"" + std::to_string(i) + "\"/>";
        allGood = allGood && writeConfigFixed(c, data) && readFile(c) == data;
    }
    check("five sequential saves all persisted", allGood);

    std::printf("\nSource checks\n");
    const std::string path = findSourceFile();
    if (path.empty()) {
        check("configfile.cpp found", false);
    } else {
        std::ifstream f(path);
        const std::string src((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
        const std::string flat = stripWhitespace(src);

        check("destination is removed before QFile::rename",
              flat.find("QFile::remove(qPath)") != std::string::npos);
        check("false 'atomically replaces the target' comment is gone",
              flat.find("atomicallyreplacesthetarget") == std::string::npos);
    }

    fs::remove_all(dir, ec);

    std::printf("\n");
    if (failures) {
        std::printf("TEST FAILED (%d failure(s))\n", failures);
        return 1;
    }
    std::printf("TEST PASSED: config overwrite bug reproduced and fix verified\n");
    return 0;
}
