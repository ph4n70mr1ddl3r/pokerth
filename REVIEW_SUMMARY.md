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

## Revision 47 Changes (2026-12-29)

### Compile Errors
- `src/chatcleaner/cleanerconfig.cpp`, `src/net/ircthread.cpp`: added missing
  `#include <core/loghelper.h>` (files use `LOG_ERROR`).
- `src/net/servergame.cpp` + `src/net/serverlobbythread.h/.cpp`: fixed the
  `ServerDBGeneric` construction in `InternalStartGame()` (reference `->` use,
  nonexistent `GetInternalServerCallback()`, and `io_context&` vs
  `shared_ptr<io_context>`); added `GetInternalServerCallback()` and
  `GetIOServicePtr()` accessors.

### Correctness and Lifecycle
- `src/session.cpp`: fixed client shutdown deadlock by joining the client
  thread in slices while pumping queued GUI events on the GUI thread (the
  worker may be waiting in `waitForGuiUpdateDone()`).
- `src/engine/local_engine/localbero.*`: restored the separate `firstRun`
  one-shot flag (was merged into `firstRound`, causing the first postflop
  actor to be selected repeatedly), restored `getHighestSet()`-based
  `allHighestSet` comparison (single remaining player case), and removed the
  unused `lastPlayersTurnIt` field.
- `src/engine/local_engine/localplayer.cpp`: tightened `checkMyAction()`
  against crafted CALL/BET/RAISE/ALLIN amounts when `mySet >= highestSet`
  (exact call/all-in amounts, cash checks, minimum-raise enforcement, BET only
  when `highestSet == 0`); `previousPlayerID` now stores `myUniqueID`; added
  division guards, `<climits>`, and stale-doc fixes; removed dead
  `FlopValues[]`, `flopCardsValue()`, `turnCardsValue()`, and unused locals;
  fixed `flopEngine3()` brace placement so `myCash`/`myLastRelativeSet` update
  on folds too.
- `src/engine/local_engine/localboard.cpp`: removed the blanket show-cards
  fallback that revealed every non-folded hand; `test_showcards.cpp` updated
  accordingly.
- `src/gui/qt/gametable/gametableimpl.cpp`: fixed GUI bet/raise delta handling
  after `setMySet()` accumulation contract (`setMySet(betValue)`, all-in at
  `myCash`, cap displayed amounts at `myCash`).
- `src/engine/local_engine/localhand.cpp`: signed/unsigned loop fix; use
  bounds-checked `getCurrentBeRo()` in `switchRounds()`.

### Networking, Validation, Server
- `src/net/clientthread.cpp`: catch-all exception cleanup in `Main()` and
  error reporting/io_context stop when `SetState()`'s `Enter()` throws.
- `src/net/serverlobbythread.cpp`: catch-all cleanup in `Main()`; use
  `MAX_SERVER_PASSWORD_SIZE`; added callback/io_service accessors.
- `src/net/netpacketvalidator.cpp` + `netpacket.h`: added bounds for server
  password (128), avatar type, hand-start plain cards, action/game-state
  enums, card ids, `PlayerResult` fields (cards, best-hand positions, money,
  cardsValue), and blind/action money fields.
- `src/net/webreceivebuffer.cpp`: close session on oversized or invalid
  WebSocket packets (matches TCP transport).
- `src/net/servergame.cpp`: `Exit()` calls `InternalEndGame()` for a still
  running game; `CheckSettings()` validates manual blind values.
- `src/net/serveracceptinterface.h`, `serveraccepthelper.h`,
  `serveracceptwebhelper.*`, `servermanager.cpp`, `src/pokerth_server.cpp`:
  `Listen()` returns `bool`, listener failures are fatal at server startup,
  and startup exceptions are caught with PID cleanup and exit code 1.
- `src/net/servermanager.cpp`: log join timeout in destructor.
- `src/dbofficial/serverdbthread.cpp`: removed stale commented SQL block.

### Config, Docs, Tests, Cleanup
- `src/config/configfile.cpp/.h`, `src/chatcleaner/cleanerconfig.cpp`:
  registered missing `EngineVersion` key (default `0`), bumped
  `CONFIG_REVISION` to 105, and logged missing keys in write functions.
- `BUILD_GUIDE.md`: added Qt 6.7+ requirement note, `libqt6sql6-mysql`, and
  `updatePointsForGame` stored procedure to the schema.
- `AGENTS.md`: removed `load.cpp` from file organization; deleted obsolete
  `src/load.cpp` (referenced missing ASN.1 headers, GSASL removed, protocol
  v2, not in build).
- 47 root `test_*.cpp` harnesses: fixed all `-Wall -Wextra` warnings (unused
  parameters/variables/functions, fallthroughs, comment warnings, printf
  format UB) and strengthened ineffective assertions.

## Verification
- All 214 standalone `test_*.cpp` programs compile cleanly with
  `g++ -std=c++23 -O2 -Wall -Wextra` (0 warnings) and pass.
- Comment/string-aware brace balance verified for all modified first-party
  sources (0 balance, no negative depth; `configfile.cpp` has a pre-existing
  comment-stripping false positive).
- Full CMake build unavailable in this environment (Boost/Qt dev headers
  absent).

## Revision 48 Changes

Consistency pass: replaced Doxygen-only `///` doc comments with `//` in
first-party sources, fixed four-slash comment typos (`////define ...` →
`//define ...`, `//// GAME LOOP` → `// GAME LOOP`), re-indented the
version-migration hack block in `ConfigFile::updateConfig()` to tabs,
corrected the indentation of the list-default statements in the
`writeBuffer()` and else-branch blocks of the same function, and aligned
space-indented continuation comment lines in `startWindowImpl.cpp`.

## Verification (Rev 48)
- No `///` doc comments remain in first-party sources.
- Comment/string-aware brace balance is unchanged for all modified
  first-party sources (0/0/0, except the pre-existing `configfile.cpp`
  false positive).
- Full CMake build unavailable in this environment (Boost/Qt dev headers
  absent).

## Known Residual Issues
- `ClientThread` io_context handlers capture `shared_from_this()` while the
  thread owns the io_context (ownership cycle on disconnect).
- GUI-thread `SendPlayerAction()` reads game state concurrently with
  network-thread mutations.
- `ServerManager`/`Session` worst-case lobby join timeout cannot safely destroy
  the io_service while the thread is stuck.

## Conclusion
Revision 47 fixed two compile-breaking errors, a client shutdown deadlock,
critical LocalBeRo turn-order/`allHighestSet` bugs, overly permissive action
validation, GUI bet sizing, show-card leakage, protocol validator gaps,
startup error handling, and test-suite warning/effectiveness issues. Revision
48 normalized comment syntax (`///` → `//`, `////` typos → `//`) and
re-indented the blocks that had been inserted with space indentation.
Residual architectural limitations are listed above; the working tree is
otherwise ready for continued development.
