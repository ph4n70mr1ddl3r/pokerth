# AGENTS.md - PokerTH Development Guide

This document provides guidelines for AI agents working on the PokerTH codebase.

## Build Commands

### CMake Build (Primary)

Prerequisites (Qt 6, Boost, protobuf, OpenSSL, cURL, zlib, MariaDB/MySQL) are listed in `BUILD_GUIDE.md`.

```bash
# Configure (Release build)
cmake -DCMAKE_BUILD_TYPE:STRING=Release -S. -B./build -G Ninja

# Build all targets
cmake --build ./build --target all

# Build specific targets
cmake --build ./build --target pokerth_lib
cmake --build ./build --target pokerth_official_server
cmake --build ./build --target pokerth_client
cmake --build ./build --target pokerth_chatcleaner

# Clean rebuild
rm -rf ./build && cmake -DCMAKE_BUILD_TYPE:STRING=Release -S. -B./build -G Ninja
cmake --build ./build --target all
```

### Debug Build

Configure Debug in a separate directory to keep Release and Debug builds side by side. Apply the data setup below to that directory as well (substitute `./build` with `./build-debug`):

```bash
cmake -DCMAKE_BUILD_TYPE:STRING=Debug -S. -B./build-debug -G Ninja
cmake --build ./build-debug --target all
```

### Data Setup (Required once per build directory)

```bash
mkdir -p ./build/share/pokerth
# Copy TLS certs into the build root (the server loads tls/server.crt relative to its working directory) and data into share
cp -r tls/ ./build/
cp -r data ./build/share/pokerth/
mkdir -p ./build/bin
# Create symlink for data directory (required by the server, and by the client on platforms
# that look for data next to the binary).
# Target must be relative to build/bin (the link's directory), not the cwd.
ln -sfn ../share/pokerth/data ./build/bin/data
```

**Note:** The official server also requires MariaDB/MySQL to be running with the schema initialized (see `BUILD_GUIDE.md` for the full database setup).

### Run Server

```bash
./restart_server.sh        # Stops any running instance, then starts the server
./restart_server.sh stop   # Stops the server without restarting it
```

The script changes into `./build` before launching the server so that `tls/server.crt` resolves relative to the build directory.

### Run Client

```bash
./run_client1.sh             # First client instance (isolated HOME in .pokerth_client1/)
./run_client2.sh             # Second client instance (isolated HOME in .pokerth_client2/)
```

## Tests and Linting

**Tests:** CTest-based test suite in `CMakeLists.txt` (`enable_testing()` + `add_test()`). Each test is a standalone `test_*.cpp` program at the repository root, exposed as CMake target `pokerth_test_<name>` and CTest test `<name>`:

```bash
cmake --build ./build --target pokerth_test_<name>          # build one test
ctest --test-dir ./build -R '^<name>$' --output-on-failure  # run one test
ctest --output-on-failure --test-dir ./build                # run all tests
```

Manual testing via client/server instances is still recommended for GUI/server behavior.

**Linting:** No dedicated linting tools (clang-tidy, cpplint, etc.) are configured. Compiler warnings (`-Wall -Wextra`) are enabled for every compile target: `pokerth_lib` (PUBLIC, inherited by dependents), `pokerth_dbofficial`, `pokerth_db`, `pokerth_protocol`, `pokerth_official_server`, `pokerth_chatcleaner`, `pokerth_client`, and all `pokerth_test_*` targets. Manual code review is still expected for deeper analysis.

## Code Style Guidelines

### Copyright Header
All first-party source files under `src/` (excluding `src/third_party/`) and the `.proto` files include the AGPL header below. Existing files preserve their original copyright year range (commonly `2006-2012`; some are `2006-2013` or `2006-2016`); new files use the current range shown here. Root-level `test_*.cpp` harnesses may omit the header.

```cpp
/*****************************************************************************
 * PokerTH - The open source texas holdem engine                             *
 * Copyright (C) 2006-2026 Felix Hammer, Florian Thauer, Lothar May          *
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
 *                                                                           *
 *                                                                           *
 * Additional permission under GNU AGPL version 3 section 7                  *
 *                                                                           *
 * If you modify this program, or any covered work, by linking or            *
 * combining it with the OpenSSL project's OpenSSL library (or a             *
 * modified version of that library), containing parts covered by the        *
 * terms of the OpenSSL or SSLeay licenses, the authors of PokerTH           *
 * (Felix Hammer, Florian Thauer, Lothar May) grant you additional           *
 * permission to convey the resulting work.                                  *
 * Corresponding Source for a non-source form of such a combination          *
 * shall include the source code for the parts of OpenSSL used as well       *
 * as that of the covered work.                                              *
 *****************************************************************************/
```

### C++ Standard
- Use C++23 (`set(CMAKE_CXX_STANDARD 23)` in `CMakeLists.txt`)
- `CMAKE_CXX_STANDARD_REQUIRED ON` and `CMAKE_CXX_EXTENSIONS OFF` are set
- `-fexceptions -frtti` and `-Wno-stringop-overflow` are applied to `pokerth_lib`
- `ENABLE_IPV6` and `HAVE_OPENSSL` are defined on `pokerth_lib` (PUBLIC)

### Naming Conventions
- **Classes**: PascalCase (e.g., `Game`, `PlayerInterface`, `ClientCallback`)
- **Functions**: camelCase (e.g., `getPlayerData()`, `signalNetClientConnect()`)
- **Variables**: camelCase (e.g., `gameId`, `currentHandId`, `startQuantityPlayers`)
- **Member variables**: match the surrounding module's prefix:
  - `my` in `engine/`, `gui/`, and most of `config/` (e.g., `myFactory`, `myLog`, `myConfig`).
  - `m_` in `net/`, `core/`, `db/`, `dbofficial/`, and parts of `chatcleaner/` (e.g., `m_ioService`, `m_authenticated`, `m_cacheDir`).
  - Within an existing class, match its existing prefix rather than changing styles.
- **Constants**: UPPER_SNAKE_CASE (e.g., `MAX_NUMBER_OF_PLAYERS`)
- **Interfaces**: Suffix with `Interface` (e.g., `PlayerInterface`, `BoardInterface`)
- **Callbacks**: Prefix with `Signal` (e.g., `SignalNetClientConnect()`)

### File Organization
- Source lives under `src/`: top-level files (`session.*`, `pokerth.cpp`, `pokerth_server.cpp`, `load.cpp`) and modules (`engine/`, `engine/local_engine/`, `engine/network_engine/`, `gui/`, `gui/generic/`, `gui/qt/`, `net/`, `config/`, `core/`, `db/`, `dbofficial/`, `chatcleaner/`). Implementations sit next to their headers.
- Third-party and generated code lives under `src/third_party/`; do not edit generated protobuf files.
- Include order: project headers first, then third-party/Boost, then standard library headers.
- Use forward declarations where possible to reduce includes.

### Imports and Dependencies
```cpp
#include "game.h"                  // Project header (same module)
#include <enginefactory.h>         // Project header (different module)
#include <boost/shared_ptr.hpp>    // Boost
#include <string>                  // STL
#include <iostream>                // STL
```
- Avoid `using namespace std;` in headers (no header currently uses it)
- Allowed in `.cpp` files after includes

### Error Handling
- Use exceptions for exceptional conditions: `LocalException` (`src/engine/local_engine/localexception.h`), `NetException` (`src/net/netexception.h`), both derived from `PokerTHException` (`src/core/pokerthexception.h`)
- Throw with file/line info and an error ID (engine error IDs are defined in `src/engine/local_engine/engine_msg.h`):
  `throw LocalException(__FILE__, __LINE__, ERR_DEALER_NOT_FOUND);`
- `NetException` also takes an OS error code (use `0` when not applicable):
  `throw NetException(__FILE__, __LINE__, ERR_SOCK_TRANSFER_OPEN_FAILED, 0);`
- Modernize exception specs: use `noexcept` instead of `throw()`
- Initialize all variables at declaration: `int i = 0;`

### Qt Conventions
- Qt6 required (minimum 6.7.0). Required components: Core, Sql, Xml, WebSockets, Widgets, Svg, Network, Qml. Optional components: Quick, QuickControls2, LinguistTools, Multimedia.
- Use Qt's signal/slot mechanism for GUI events
- Use the `Q_OBJECT` macro in classes with signals/slots
- Follow the existing `my` member naming in `src/gui/qt` (see Naming Conventions)

### Memory Management
- Use `boost::shared_ptr<T>` for shared ownership.
- Use raw pointers only for non-owning references.
- Prefer smart pointers (e.g., `std::unique_ptr`, `boost::shared_ptr`) or Qt's parent-child ownership for widgets; avoid manual `new`/`delete`.
- After deleting a pointer, set it to `nullptr` (or use `std::unique_ptr` to manage lifetime automatically).

### Protobuf
- Protocol files: `pokerth.proto`, `chatcleaner.proto`
- CMake calls `protobuf_generate_cpp()` and writes generated code to `src/third_party/protobuf/` (gitignored; do not edit by hand)

### Logging
- Use the `Log` class from `src/engine/log.h` where a log object is passed around
- Use `LOG_ERROR`, `LOG_MSG`, and `LOG_VERBOSE` (from `src/core/loghelper.h`) for logging; do not use `cout`/`endl`
- Use `qWarning()` for Qt error paths; `qDebug()` or `qInfo()` for informational output only
- Avoid debug-only code paths guarded by compile-time flags; use runtime logging instead

### Common Issues
- **Avatar directory missing**: Ensure the data symlink (`./build/bin/data` -> `../share/pokerth/data`) exists and the data directory contains the avatar files before starting the server.
- **Port in use**: If the server fails to start because the port is already bound, stop any existing instance with `./restart_server.sh stop` (or check the PID file under `~/.pokerth/log-files/`) before restarting.
- **Database**: MariaDB/MySQL must be running and the schema initialized; refer to `BUILD_GUIDE.md` for details.
- **.gitignore**: The required patterns are already present: `build*/` (covers `build/` and other build directories), `*.o`, `*.obj`, and `*.exe`. Do not commit build artifacts.

## Known Gaps
- Integration tests that launch the server and client processes, and automated GUI tests, are not yet implemented; manual testing is required for those flows.
