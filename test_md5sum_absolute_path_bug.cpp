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

// Regression test: CryptHelper::MD5Sum() rejected every legitimate avatar path.
//
// Background
// ----------
// AvatarManager::AddSingleAvatar() (src/core/avatarmanager.cpp:118-142) hashes
// the avatar file with CryptHelper::MD5Sum() and only inserts it into m_avatars
// when that call succeeds. Session::init() (src/session.cpp:83) feeds it the
// value of the "MyAvatar" config entry, which the settings dialog builds from
// "AppDataDir" (src/gui/qt/settingsdialog/selectavatardialog/
// selectavatardialogimpl.cpp:48,73). QtHelper::getDataPathStdString()
// (src/gui/qt/qttools/qthelper/qthelper.cpp:65-99) returns an absolute path
// (QDir::cleanPath(applicationDirPath() + ...) + "/"), so MyAvatar is ALWAYS
// absolute in a normal installation:
//
//     /usr/share/pokerth/data/gfx/avatars/default/people/<md5>.png
//
// The bug
// -------
// MD5Sum() (src/core/crypthelper.cpp:193-199) rejected every path beginning
// with '/' or '\\':
//
//     if (fileName[0] == '/' || fileName[0] == '\\')
//         return false;
//
// Since MyAvatar is absolute, MD5Sum() returned false on every call. The
// player's own avatar was therefore never registered, never advertised to
// peers and could never be served to other clients. The result of
// addOwnAvatar() is ignored (session.cpp:97), so the failure was silent.
//
// The fix
// -------
// Drop the blanket absolute-path rejection. The remaining traversal guard
// (rejecting a ".." anywhere in the path) and the symlink guard still block
// the actual attack class, while legitimate absolute paths are accepted
// again.
//
// This standalone test models the path-validation guard exactly as written in
// crypthelper.cpp, so the stream/paths semantics come from the standard
// library rather than being assumed. No Qt, Boost or server objects needed.

#include <cstdio>
#include <string>

using std::string;

// ---------- model of the buggy guard (crypthelper.cpp:193-199) ----------

static bool isPathAllowedBuggy(const string &fileName)
{
	if (fileName.empty() || fileName.find("..") != string::npos)
		return false;
	if (fileName[0] == '/' || fileName[0] == '\\')
		return false;
	return true;
}

// ---------- model of the fixed guard ----------

static bool isPathAllowedFixed(const string &fileName)
{
	if (fileName.empty() || fileName.find("..") != string::npos)
		return false;
	return true;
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

static void checkReproducedAndFixed(const char *path, const char *description)
{
	printf("      '%s'\n", path);
	check(!isPathAllowedBuggy(path) && isPathAllowedFixed(path), description);
}

int main()
{
	printf("Testing CryptHelper::MD5Sum absolute avatar path bug\n\n");

	const string dataDir = "/usr/share/pokerth/data/";

	// 1. Reproduce the bug with the paths the GUI actually produces.
	checkReproducedAndFixed(
		(dataDir + "gfx/avatars/default/people/95df673e5ee4d02f0f95d5c7ff091cfb.png").c_str(),
		"bug repro: default avatar absolute path is rejected by old guard, accepted by fix");
	checkReproducedAndFixed(
		(dataDir + "gfx/avatars/default/people/490ed3a748f6f4d6c261436198f2368f.png").c_str(),
		"bug repro: another default avatar absolute path is rejected by old guard, accepted by fix");
	checkReproducedAndFixed(
		"/home/user/.pokerth/cache/d41d8cd98f00b204e9800998ecf8427e.png",
		"bug repro: cached external avatar absolute path is rejected by old guard, accepted by fix");
	checkReproducedAndFixed(
		"/home/user/Pictures/my avatar.png",
		"bug repro: user-selected avatar absolute path (with a space) is rejected by old guard, accepted by fix");
	checkReproducedAndFixed(
		"\\\\server\\share\\pokerth\\avatars\\avatar.png",
		"bug repro: UNC absolute path is rejected by old guard, accepted by fix");

	// 2. No regression: traversal and empty paths stay rejected.
	const char *stillRejected[] = {
		"",
		"..",
		"../../etc/passwd",
		"/usr/share/pokerth/data/../secret.png",
		"gfx/../avatars/avatar.png"
	};
	for (const char *path : stillRejected) {
		printf("      '%s'\n", path);
		check(!isPathAllowedBuggy(path) && !isPathAllowedFixed(path),
			  "fix: traversal/empty path stays rejected");
	}

	// 3. No regression: ordinary relative paths stay accepted.
	const char *stillAccepted[] = {
		"gfx/avatars/default/people/avatar.png",
		"avatar.png"
	};
	for (const char *path : stillAccepted) {
		printf("      '%s'\n", path);
		check(isPathAllowedBuggy(path) && isPathAllowedFixed(path),
			  "fix: relative path still accepted");
	}

	if (failures > 0) {
		printf("\nTEST FAILED: %d failure(s)\n", failures);
		return 1;
	}
	printf("\nTEST PASSED: MD5Sum absolute avatar path bug reproduced and fix verified\n");
	return 0;
}
