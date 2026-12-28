# Code Review Summary - PokerTH (2026-12-28)

## Scope
Review of recent review-fix commits (compile/regression audit) across `src/`,
with checks for consistency, unambiguity, correctness, completeness, efficiency,
and effectiveness against the AGENTS.md guidelines.

## Regressions and Compile Errors Fixed
1. **Compile error** `src/gui/qt/gamelobbydialog/gamelobbydialogimpl.cpp`:
   `gameRemovePlayer()` had an extra closing brace that terminated the function
   before its remaining statements; removed it and restored indentation.
2. **Compile errors / warnings** `src/net/netpacketvalidator.cpp`:
   `ValidateShowMyCardsRequestMessage()` and `ValidateResetTimeoutMessage()`
   used `packet` while the parameter was commented out (`/*packet*/`). Fixed the
   parameter names and removed six unused `const ... &msg` locals flagged by
   `-Wall -Wextra`. Both messages are created via `mutable_*`, so presence
   validation is correct.
3. **Sound settings regression** `src/gui/qt/gametable/gametableimpl.cpp` / `.h`:
   `applySettings()` is the settings-apply path, not a per-hand GUI refresh.
   Gating `reInitSoundEngine()` to run only once prevented sound configuration
   changes from taking effect; restored unconditional reinitialization and
   removed `mySoundEngineInitialized`.
4. **Bet validation regression** `src/engine/local_engine/localplayer.cpp`:
   `PLAYER_ACTION_BET` allowed `targetBet > 0` in the `mySet < highestSet` path
   even when `highestSet > 0` (no cash or opening-bet check). Restored the
   `highestSet == 0` requirement; simplified redundant `smallBlind > 0`
   guards in `preflopEngine()` and added parentheses for clarity.
5. **Caps flood false positives** `src/chatcleaner/capsfloodcheck.cpp`:
   `QChar::isPunct()` treats `_`, `#`, `@`, `/` etc. as delimiters, splitting
   identifiers/handles into long uppercase runs. Restored the explicit ASCII
   delimiter set matching the documented/tested behavior.
6. **Reachability probe loop** `src/load.cpp`:
   Reusing a socket after `close()` caused subsequent endpoints to fail with
   `bad_descriptor`. Each endpoint is now probed with a fresh socket and the
   first reachable endpoint is kept; fixed indentation.

## Correctness, Completeness, Efficiency, and Consistency Fixes
- `src/chatcleaner/cleanerserver.cpp`: handle EOF (`read() == 0`) as a clean
  disconnect without spurious error logging; corrected inaccurate
  `MAX_CLEANER_PACKET_SIZE (16384)` comment (actual value: 512).
- `src/net/chatcleanermanager.cpp`: pass `static_cast<int>(packetSize)` to
  `ParseFromArray()` (which takes `int`) instead of `uint32_t`.
- `src/core/linux/convhelper.cpp`: reuse the existing local `retStr` copy as
  the mutable iconv input buffer instead of allocating a second copy.
- `src/net/clientthread.h`: keep `AveragePing()` returning `unsigned` (matching
  `MinPing()`/`MaxPing()` and callers) while accumulating in
  `unsigned long long` to avoid overflow.
- `src/chatcleaner/messagefilter.cpp`: corrected misleading comment; offence
  priority depends on the `OffenceType` enum ordering.
- `src/chatcleaner/cleanerconfig.cpp`: log `LOG_ERROR` on missing string key,
  matching `readConfigInt()` and `ConfigFile::readConfigString()`.
- `src/engine/local_engine/localbero.cpp`: use an explicit `bool haveFirstSet`
  rather than a `-1` sentinel for the first running player's set.
- `src/config/configfile.cpp`: fixed indentation in `updateConfig()`.
- `AGENTS.md`: corrected claim that `-Wall -Wextra` applies to all targets
  (it is currently set on the test targets).
- `test_call_mySet_greater_cash_edge.cpp`: added missing closing braces so the
  regression test compiles and passes.

## Verification
- All 214 standalone `test_*.cpp` programs compile with `g++ -std=c++23` and
  pass. The full CMake build could not be run in this environment because
  Boost/OpenSSL/Protobuf development headers are not installed.
- Brace balance verified on all modified sources.

## Revision 45 Changes

### 130. Register All Standalone Test Targets (Completeness/Efficiency) - NEW

**Issue:** 152 of 214 `test_*.cpp` root files were never wired into
`CMakeLists.txt`, leaving them invisible to `ctest`. All standalone
sources compile with `g++ -std=c++23 -Wall -Wextra` and pass.

**Fix:** Appended 152 `add_executable(pokerth_test_<name> test_<name>.cpp)`,
`target_compile_options(... PRIVATE -Wall -Wextra)`, and
`add_test(NAME <name> COMMAND pokerth_test_<name>)` blocks before the final
`add_subdirectory(src)` line. Total registered executables: **216**
(64 original + 152 new). Pre-existing targets `river_engine3_call_bug` /
`turn_engine3_call_double_bug` left untouched.

**Files Modified This Revision**

| File | Change | Revision |
|------|--------|----------|
| `CMakeLists.txt` | Add 152 unregistered test target blocks | **NEW (Rev 45)** |

## Revision 46 Changes (2026-12-28)

### Review Findings and Fixes
- **Compile error** `src/engine/local_engine/localplayer.cpp`: `BIG_BLIND_BUTTON`
  was declared inside `LocalPlayer::action()` but used in `preflopEngine()`
  (7 sites). Replaced with `BUTTON_BIG_BLIND`; removed dead `oldMySet`/`bet`
  locals and leftover bet-initialization block in `action()`.
- **Thread join semantics** `src/core/thread.cpp`: `Thread::Join()` detached
  and cleared `m_threadObj` on timeout, so `Session::terminateNetworkClient()`'s
  retry `Join(THREAD_WAIT_INFINITE)` was a no-op and the client could be
  destroyed while a detached thread was still running; the server termination
  poll also reported success after detaching. Join now keeps the handle until
  actual termination, then joins and resets it (exception-safe detach fallback).
- **Heads-up UI consistency**: updated 800x480 player-count spinboxes
  (maximum/value 10 -> 2) to match `MAX_NUMBER_OF_PLAYERS`.
- **`src/load.cpp`**: fixed `curEndpoint` type (`results_type::iterator`
  instead of a range), simplified endpoint probing, added session connect
  error check, and replaced hardcoded 10-player table arithmetic with
  `MAX_NUMBER_OF_PLAYERS`.
- **Manual blinds**: added shared `MAX_NUM_MANUAL_BLINDS` in `game_defs.h`
  used by both dialogs, `NetPacketValidator`, and `ServerGame::CheckSettings()`;
  changed `count() == 30` to `>=`; deleted items returned by `takeItem()` in
  both blinds dialogs and guarded/deleted `takeTopLevelItem()` in
  `gameLobbyDialogImpl::removePlayer()`; removed stale commented constants in
  `netpacket.h`.
- **GUI member initialization**: initialized `myW`, `myContextMenuEnabled`, and
  `myId` in `MyAvatarLabel`; initialized `myW`, fixed initializer order, and
  removed unused `timeOutAnimationKickOnTimer` in `MyTimeoutLabel`; initialized
  all `MyCardsPixmapLabel` members and removed dead `stopFlipCards`.
- **Config/DB consistency**: list readers in `ConfigFile` and `CleanerConfig`
  now log missing keys like scalar readers; removed dead
  `ServerDBThread::m_previouslyConnected`; fixed `configfile.cpp` `#else`
  indentation; removed duplicate `<core/avatarmanager.h>` include.
- **Test repair**: `test_netpacketvalidator_upper_bound_bug.cpp` source check
  updated to the actual `static_cast<size_t>(l.size())` loop form and now
  asserts the old signed loop is absent.
- **Docs/scripts**: added required Qt dev packages and corrected symlink/demo
  password in `BUILD_GUIDE.md`; removed unused Boost `filesystem` in
  `GEMINI.md`; noted `qInfo()` in `AGENTS.md`; removed stale "No cd" comment
  and post-exit messages from `restart_server.sh`; restored `cd ..` before tar
  and preserved the generated tarball in `src_create_release.sh`; aligned
  startwindow doc-comment indentation.

## Verification
- All 214 standalone `test_*.cpp` programs compile cleanly with
  `g++ -std=c++23 -Wall -Wextra` and pass.

## Conclusion
The Revision 46 findings (including a compile error in `localplayer.cpp` and
the thread-join lifetime race) have been resolved. The working tree is clean
of known review findings and ready for continued development.
