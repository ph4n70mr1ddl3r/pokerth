# PokerTH Code Review Findings

**Scope:** `src/gui/qt/`, `src/chatcleaner/`, `src/config/`, `src/load.cpp`, `src/pokerth.cpp`, `src/pokerth_server.cpp`
**Guidelines:** AGENTS.md (C++23, naming conventions, logging, initialization, no `assert`, no `cout/endl`, etc.)

---

## High Severity

### 1. `load.cpp:72-74` — Commented-out debug `cout` violates logging policy
```cpp
/*string packetString;
xer_encode(&asn_DEF_PokerTHMessage, msg, XER_F_BASIC, &net_packet_print_to_string, &packetString);
cout << packetString << endl;*/
```
**Problem:** Stray `cout`/`endl` in commented code. AGENTS.md mandates no `cout`/`endl` in first-party code; use `LOG_ERROR` / `qWarning()`.
**Fix:** Delete the entire commented block.

### 2. `src/gui/qt/gamelobbydialog/gamelobbydialogimpl.cpp:748,779` — Use of `.at(0)` on selection without size check
```cpp
if(selection->selectedRows().at(0).data(Qt::UserRole).toUInt() == gameId)
```
**Problem:** Although guarded by `hasSelection()`, `.at(0)` does bounds checking (throws if empty). Better to use `.first()` or index `[0]` with explicit check. Not a crash risk currently but fragile.
**Fix:** Replace with `selection->selectedRows().first()` or keep `.at(0)` since `hasSelection()` is already checked — but note inconsistency with other sites using `.first()`.

### 3. `pokerth_server.cpp:148-152` — Signal handlers call `LOG_ERROR` (not async-signal-safe)
```cpp
signal(SIGTERM, TerminateHandler);
signal(SIGINT, TerminateHandler);
signal(SIGPIPE, SIG_IGN);
```
**Problem:** `LOG_ERROR` uses stream operators and potentially allocates/locks — undefined behavior if signal interrupts same thread.
**Fix:** In `TerminateHandler`, only set the atomic flag `g_pokerthTerminate = 1;`. Defer logging to the main loop.

### 4. `chatcleaner/textfloodcheck.cpp:63,71,76,80,98,103` — `qDebug()` in production hot path
```cpp
qDebug () << "Add Player: set player floodlevel to " << tmpInfos1.floodLevel;
```
**Problem:** Debug output left in production code; floods logs and impacts performance under load.
**Fix:** Remove or guard with `#ifdef QT_DEBUG` / replace with `qWarning()` if truly needed.

### 5. `src/gui/qt/gametable/log/guilog.cpp:42` — Unused `#include <cstring>`
```cpp
#include <cstring>
```
**Problem:** Header included but no C string functions (`strlen`, `strcpy`, etc.) used in file. Increases compile time.
**Fix:** Remove the include.

---

## Medium Severity

### 6. `load.cpp:197` — Magic number `50` for `LoginsPerLoop`
```cpp
const int LoginsPerLoop = 50;
```
**Problem:** Unexplained constant; should be a named config constant or `#define`.
**Fix:** Move to `ConfigFile` defaults or a shared constant header.

### 7. `src/config/configfile.cpp:201` — Hardcoded config revision
```cpp
configRev = 104;
```
**Problem:** Magic number embedded in constructor. Revision should be defined in a single location (e.g., `configfile.h` as `constexpr int CONFIG_REVISION = 104;`).
**Fix:** Extract to `constexpr` in header.

### 8. `src/config/configfile.cpp:744-750` — `readConfigString()` silently returns empty string on missing key
```cpp
string ConfigFile::readConfigString(string varName) const {
    auto it = configIndexMap.find(varName);
    if (it != configIndexMap.end()) {
        return configBufferList[it->second].defaultValue;
    }
    return "";  // No error log
}
```
**Problem:** Inconsistent with `readConfigInt()` which logs `LOG_ERROR` on missing key. Callers cannot distinguish "empty value" from "key not found".
**Fix:** Add `LOG_ERROR("Config key not found: " << varName);` before returning empty, or return `std::optional<std::string>`.

### 9. `src/gui/qt/gametable/gametableimpl.cpp:1619,1871,3575` — Implicit `toInt()` conversion without `static_cast`
```cpp
int lastBetValue = lastPushButtonBetRaiseString.simplified().remove(QRegularExpression("[^0-9]")).toInt();
```
**Problem:** `QString::toInt()` returns `int`; implicit conversion is technically fine but `static_cast<int>(...)` makes intent explicit per AGENTS.md "Modernize exception specs: use `static_cast`". Also line 3575 repeats `myConfig->readConfigInt()` four times.
**Fix:** Add `static_cast<int>(...)` for clarity. At line 3575, cache `readConfigInt` results in local variables.

### 10. `src/config/configfile.cpp:357` — Unnecessary full copy of `configList` to `configBufferList`
```cpp
configBufferList = configList;
```
**Problem:** Copy-constructs all `ConfigInfo` objects. Could use `std::move` (C++23) or swap.
**Fix:** `configBufferList = std::move(configList);` (if `configList` no longer needed) or `configBufferList.swap(configList);`.

### 11. `src/config/configfile.cpp:54, 57` — `using namespace std;` in `.cpp`
```cpp
using namespace std;
```
**Problem:** AGENTS.md permits in `.cpp` but discourages; namespace pollution risks with Qt types.
**Fix:** Remove and qualify `std::` explicitly (or keep per team preference — low priority).

### 12. `chatcleaner/cleanerserver.cpp:120` — `read()` return value misinterpreted
```cpp
qint64 bytesRead = tcpSocket->read(...);
bool error = bytesRead < 1;
```
**Problem:** `bytesRead == 0` means peer closed connection cleanly (EOF), not an error. Treated same as `-1` (error).
**Fix:** `bool error = bytesRead < 0;`

### 13. `chatcleaner/cleanerserver.cpp:305` — Redundant bounds check
```cpp
if (rawSize > MAX_CLEANER_PACKET_SIZE || rawSize > std::numeric_limits<uint32_t>::max())
```
**Problem:** `MAX_CLEANER_PACKET_SIZE` is defined as 16384 (<< `UINT32_MAX`). Second condition never triggers.
**Fix:** Remove `|| rawSize > std::numeric_limits<uint32_t>::max()`.

### 14. `chatcleaner/capsfloodcheck.cpp:46-50` — Manual punctuation check instead of `QChar::isPunct()`
```cpp
bool isPunctuation(QChar c) {
    return c == QLatin1Char('.') || c == QLatin1Char(',') ...;
}
```
**Problem:** Hardcodes ASCII punctuation; misses Unicode punctuation. Qt provides `QChar::isPunct()`.
**Fix:** Return `c.isPunct();` (or combine with explicit allow-list if only specific chars desired).

### 15. `pokerth.cpp:143, 285` — `using namespace std;` in both GUI variants
```cpp
using namespace std;
```
**Problem:** Same as #11 — namespace pollution in large files.
**Fix:** Qualify `std::` explicitly.

### 16. `src/gui/qt/gametable/gametableimpl.cpp:3575` — Repeated `readConfigInt()` calls in condition
```cpp
if(!myGameTableStyle->getIfFixedWindowSize().toInt() &&
   myConfig->readConfigInt("GameTableHeightSave") <= myGameTableStyle->getMaximumWindowHeight().toInt() &&
   myConfig->readConfigInt("GameTableHeightSave") >= myGameTableStyle->getMinimumWindowHeight().toInt() &&
   myConfig->readConfigInt("GameTableWidthSave") <= myGameTableStyle->getMaximumWindowWidth().toInt() &&
   myConfig->readConfigInt("GameTableWidthSave") >= myGameTableStyle->getMinimumWindowWidth().toInt())
```
**Problem:** Four repeated map lookups (`readConfigInt` locks mutex each time). Cache values in locals.

### 17. `src/gui/qt/logfiledialog/logfiledialog.cpp:286` — `qDebug()` with trailing newline
```cpp
qDebug() << hash << "\n";
```
**Problem:** `qDebug()` adds its own newline; redundant `"\n"` produces double spacing. Also per AGENTS.md, `qDebug()` is for informational output only; error paths should use `qWarning()`.

---

## Low Severity / Style

### 18. `src/pokerth.cpp:52` — `QGuiApplication::setApplicationName` before `QApplication` construction
```cpp
QGuiApplication::setApplicationName("PokerTH");
QApplication app(argc, argv);
```
**Problem:** Works (static method) but confusing; `QApplication` inherits `QGuiApplication`. No functional issue.
**Fix:** Keep or add comment clarifying intent.

### 19. `src/config/configfile.cpp:621` — Implicit `int` → `QString` in `setAttribute`
```cpp
confElement0.setAttribute("value", configRev);
```
**Problem:** `QDomElement::setAttribute` takes `QString`; `int` implicitly converts via `QString::number()`. Works but implicit.
**Fix:** `confElement0.setAttribute("value", QString::number(configRev));` for clarity.

### 20. `chatcleaner/cleanerserver.cpp:193-196` — `volatile` for constant-time comparison
```cpp
volatile unsigned char eb = ...
volatile unsigned char rb = ...
result |= eb ^ rb;
```
**Problem:** `volatile` does not guarantee constant-time execution (compiler may optimize). Use `CRYPTO_memcmp` or similar if timing attacks are a real threat. Comment on line 197 says "Use bitwise & instead of logical &&" — that part is correct.
**Fix:** Replace with proper constant-time memcmp or accept `memcmp` (unlikely to be exploited in chat cleaner context).

### 21. `src/config/configfile.cpp:664` — Redundant `firstChildElement` call in migration loop
```cpp
QDomElement oldConfList = oldDoc.documentElement().firstChildElement("Configuration").firstChildElement(QString::fromStdString(configList[i].name));
```
**Problem:** Same query repeated from line 658; could reuse `oldConf` variable.
**Fix:** Cache the element pointer.

### 22. `src/gui/qt/startwindow/startwindowimpl.cpp:222` — `qDebug()` for update message
```cpp
qDebug() << updateHackMessage;
```
**Problem:** Informational message in production; use `qInfo()` or remove.

### 23. `src/gui/qt/gametable/gametableimpl.cpp:605` — Sound engine re-initialized on every `initGui()`
```cpp
mySoundEventHandler->reInitSoundEngine();
```
**Problem:** Called on every GUI re-init (e.g., new hand). Should only reinitialize if sound config changed.
**Fix:** Track initialization state; call only when needed.

### 24. `src/chatcleaner/messagefilter.cpp:84-88` — Offence priority order unclear
```cpp
if(myBadWordCheck->run(msg)) offence = BAD_WORD;
if(myCapsFloodCheck->run(msg) && offence < CAPS_FLOOD) offence = CAPS_FLOOD;
if(myLetterRepeatingCheck->run(msg) && offence < LETTER_REPEATING) offence = LETTER_REPEATING;
if(myUrlCheck->run(msg) && offence < URL) offence = URL;
if(myTextFloodCheck->run(playerId) && offence < TEXT_FLOOD_LINES) offence = TEXT_FLOOD_LINES;
```
**Problem:** Priority depends on enum values (`NONE=0, BAD_WORD=1, ...`). If enum order changes, logic breaks silently. Should use explicit priority array or function.

### 25. `src/load.cpp:176-183` — Connect-then-immediately-close loop for reachability test
```cpp
while (error && endpoint_iterator != end) {
    curEndpoint = endpoint_iterator++;
    tmpSocket.connect(*curEndpoint, error);
    tmpSocket.close();  // Closes even on success!
}
```
**Problem:** On successful connect, socket is closed immediately. The actual session sockets (line 208) re-connect to `curEndpoint`. Works but wasteful and confusing.
**Fix:** Break loop on success; reuse connected socket or document intent clearly.

---

## Summary Table

| # | File | Line(s) | Severity | Category |
|---|------|---------|----------|----------|
| 1 | load.cpp | 72-74 | High | Logging policy |
| 2 | gamelobbydialogimpl.cpp | 748,779 | High | Bounds safety |
| 3 | pokerth_server.cpp | 148-152 | High | Signal safety |
| 4 | textfloodcheck.cpp | 63-103 | High | Debug in prod |
| 5 | guilog.cpp | 42 | High | Unused include |
| 6 | load.cpp | 197 | Medium | Magic number |
| 7 | configfile.cpp | 201 | Medium | Magic number |
| 8 | configfile.cpp | 744-750 | Medium | Error handling |
| 9 | gametableimpl.cpp | 1619,1871,3575 | Medium | Implicit cast |
| 10 | configfile.cpp | 357 | Medium | Unnecessary copy |
| 11 | configfile.cpp | 54,57 | Low | Namespace |
| 12 | cleanerserver.cpp | 120 | Medium | Read semantics |
| 13 | cleanerserver.cpp | 305 | Low | Redundant check |
| 14 | capsfloodcheck.cpp | 46-50 | Medium | Unicode support |
| 15 | pokerth.cpp | 143,285 | Low | Namespace |
| 16 | gametableimpl.cpp | 3575 | Medium | Repeated lookup |
| 17 | logfiledialog.cpp | 286 | Low | Logging style |
| 18 | pokerth.cpp | 52 | Low | Clarity |
| 19 | configfile.cpp | 621 | Low | Implicit conversion |
| 20 | cleanerserver.cpp | 193-196 | Low | Constant-time |
| 21 | configfile.cpp | 664 | Low | Redundant lookup |
| 22 | startwindowimpl.cpp | 222 | Low | Logging style |
| 23 | gametableimpl.cpp | 605 | Medium | Efficiency |
| 24 | messagefilter.cpp | 84-88 | Low | Fragile enum logic |
| 25 | load.cpp | 176-183 | Low | Clarity/waste |

---

## Recommendations Priority Order

1. **Immediate (High):** Fix signal handler logging, remove `cout`/`qDebug` from production paths, remove unused include.
2. **Short-term (Medium):** Extract magic numbers, fix `readConfigString` error reporting, fix `read()` EOF handling, cache repeated config lookups.
3. **Long-term (Low):** Namespace hygiene, constant-time memcmp, enum-based priority refactor, redundant copy elimination.