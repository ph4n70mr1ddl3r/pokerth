# AGENTS.md - PokerTH Development Guide

This document provides guidelines for AI agents working on the PokerTH codebase.

## Build Commands

### CMake Build (Primary)

```bash
# Configure (Release build)
cmake -DCMAKE_BUILD_TYPE:STRING=Release -S. -B./build -G Ninja

# Build all targets
cmake --build ./build --config Release --target all

# Build specific targets
cmake --build ./build --target pokerth_lib
cmake --build ./build --target pokerth_official_server
cmake --build ./build --target pokerth_client

# Clean rebuild
rm -rf ./build && cmake -DCMAKE_BUILD_TYPE:STRING=Release -S. -B./build -G Ninja
cmake --build ./build --config Release --target all
```

### Debug Build

```bash
cmake -DCMAKE_BUILD_TYPE:STRING=Debug -S. -B./build -G Ninja
cmake --build ./build --config Debug --target all
```

### Data Setup (Required after build)

```bash
mkdir -p ./build/share/pokerth
# Copy TLS certs into build root (server expects tls/server.crt relative to cwd) and data into share
cp -r tls/ ./build/
cp -r data ./build/share/pokerth/
mkdir -p ./build/bin
# Create symlink for data directory (required by client and server to locate avatars).
# Target must be relative to build/bin (the link's directory), not the cwd.
ln -sfn ../share/pokerth/data ./build/bin/data
```

**Note:** The official server also requires MariaDB/MySQL to be running with the schema initialized (see `BUILD_GUIDE.md` for the full database setup).

### Run Server

```bash
./restart_server.sh   # Stops any running instance, then starts the server
```

### Run Client

```bash
./run_client1.sh             # First client instance
./run_client2.sh             # Second client instance
```

## Tests and Linting

**Tests:** CTest-based test suite in `CMakeLists.txt` (enable_testing + `add_test`). Build individual test targets with `cmake --build ./build --target pokerth_test_<name>` or run all with `ctest --output-on-failure --test-dir ./build`. Manual testing via client/server instances is still recommended for GUI/server behavior.

**Linting:** No dedicated linting tools (clang-tidy, cpplint, etc.) are currently configured. Compiler warnings (`-Wall -Wextra`) are enabled for **all** compile targets via CMake (libraries, server, client, chat cleaner, and tests) – as verified against `CMakeLists.txt` and sub‑directories (`pokerth_lib`, `pokerth_dbofficial`, `pokerth_db`, `pokerth_protocol`, `pokerth_official_server`, `pokerth_chatcleaner`, `pokerth_client`, and all test targets) – so no targets lack warning coverage. Manual code review is still recommended for deeper analysis.

## Code Style Guidelines

### Copyright Header
All source files must include the AGPL header:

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
- Use C++23 (`set(CMAKE_CXX_STANDARD 23)` in CMakeLists.txt)
- Enable exceptions and RTTI: `-fexceptions -frtti` (applied to `pokerth_lib`)
- Warning suppression: `-Wno-stringop-overflow` (applied to `pokerth_lib`)
- Compile definitions: `ENABLE_IPV6`, `HAVE_OPENSSL` (applied to `pokerth_lib`)
- `CMAKE_CXX_EXTENSIONS OFF` and `CMAKE_CXX_STANDARD_REQUIRED ON` are set

### Naming Conventions
- **Classes**: PascalCase (e.g., `Game`, `PlayerInterface`, `ClientCallback`)
- **Functions**: camelCase (e.g., `getPlayerData()`, `signalNetClientConnect()`)
- **Variables**: camelCase (e.g., `gameId`, `currentHandId`, `startQuantityPlayers`)
- **Member variables**: 
  - Non‑Qt members: prefix with `my` (e.g., `myFactory`, `myLog`).
  - Qt widget members: prefix with `m_` (e.g., `m_button`, `m_label`).
- **Constants**: UPPER_SNAKE_CASE (e.g., `MAX_NUMBER_OF_PLAYERS`)
- **Interfaces**: Suffix with `Interface` (e.g., `PlayerInterface`, `BoardInterface`)
- **Callbacks**: Prefix with `Signal` (e.g., `SignalNetClientConnect()`)

### File Organization
- Headers in `src/` with subdirectories by module (engine/, net/, gui/, config/, core/)
- Implementation matches header location
- Include order: project headers first, then Boost, then system/STL
- Use forward declarations where possible to reduce includes

### Imports and Dependencies
```cpp
#include "game.h"                  // Project header (same module)
#include <enginefactory.h>         // Project header (different module)
#include <boost/shared_ptr.hpp>    // Boost
#include <string>                  // STL
#include <iostream>                // STL
```
- Avoid `using namespace std;` in headers
- Allowed in `.cpp` files after includes

### Error Handling
- Use exceptions for exceptional conditions (see `LocalException`, `NetException`)
- Throw with file/line info: `throw LocalException(__FILE__, __LINE__, ERR_DEALER_NOT_FOUND);`
- Use custom exception classes from `src/core/pokerthexception.h` and `src/net/netexception.h`
- Modernize exception specs: use `noexcept` instead of `throw()`
- Initialize all variables at declaration: `int i = 0;`

### Qt Conventions
- Qt6 required (minimum 6.7.0)
- Use Qt's signal/slot mechanism for GUI events
- Prefix member variables with `m_` for Qt widget members
- Use `Q_OBJECT` macro in classes with signals/slots
- Follow Qt naming for UI elements

### Memory Management
- Use `boost::shared_ptr<T>` for shared ownership.
- Use raw pointers only for non‑owning references.
- Prefer smart pointers (e.g., `std::unique_ptr`, `boost::shared_ptr`) or Qt's parent‑child ownership for widgets; avoid manual `new`/`delete`.
- After deleting a pointer, set it to `nullptr` (or use `std::unique_ptr` to manage lifetime automatically).

### Protobuf
- Protocol files: `pokerth.proto`, `chatcleaner.proto`
- Generated code in `src/third_party/protobuf/`
- Regenerate with: `protobuf_generate_cpp()` in CMakeLists.txt

### Logging
- Use the `Log` class from `src/engine/log.h`
- Use `LOG_ERROR` (from `src/core/loghelper.h`) for error reporting; do not use `cout`/`endl`
- Use `qWarning()` for Qt error paths; `qDebug()` is for informational output only
- Do not reintroduce debug-only code paths guarded by compile-time flags; use runtime logging instead

### Common Issues
- **Avatar directory missing**: Ensure the data symlink (`./build/bin/data`) points to the `data` directory and that the `data` directory contains the avatar files before starting the server.
- **Port in use**: If the server fails to start because the port is already bound, stop any existing instance (e.g., by checking the PID file or running `./restart_server.sh`) before restarting.
- **Database**: MariaDB/MySQL must be running and the schema initialized; refer to BUILD_GUIDE.md for details.
- **.gitignore**: The required patterns are already present: `build*/` (covers `build/`), `*.o`, `*.obj`, and `*.exe`. Do not commit build artifacts.

## Additional Recommendations
- `-Wall -Wextra` are already passed to all compile targets (libraries, server, client, chat cleaner, tests) via CMake; no change needed.
- Include integration tests that launch server and client processes, and consider automated GUI tests for the client if applicable.
- Verify that `ENABLE_IPV6` and `HAVE_OPENSSL` are defined in CMakeLists.txt before building.
