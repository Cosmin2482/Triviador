# 🎮 Triviador Multiplayer Game (Modern C++ Server + WPF Client)

A modular, modern C++ implementation of a multiplayer trivia game.  
**Server**: C++20 + Boost.Asio + nlohmann/json (lobby, multiple sessions, time-limited rounds, speed-based scoring).  
**Clients**: C++ console client and **.NET 8 WPF UI** client.  
**Tests**: Catch2 tests for core game mechanics.  
**Data**: `questions.json` with 110+ demo questions.

## Quickstart

### Build & Run the Server
Requirements: CMake ≥ 3.16, C++20 compiler, Boost (system), nlohmann/json (via vcpkg or package manager).
```bash
cd server
mkdir build && cd build
cmake -DCMAKE_TOOLCHAIN_FILE=$VCPKG_ROOT/scripts/buildsystems/vcpkg.cmake ..
cmake --build . -j
./triviador_server
```
The server listens on **TCP 5555** and loads `../data/questions.json`.

### Run the Console Client
```bash
cd client/console
mkdir build && cd build
cmake -DCMAKE_TOOLCHAIN_FILE=$VCPKG_ROOT/scripts/buildsystems/vcpkg.cmake ..
cmake --build . -j
./triviador_client
```
Type: `questionId answerIndex timeTakenSec` (e.g., `12 0 3.2`).

### Run the WPF Client (.NET 8)
```bash
cd client/wpf
dotnet build
dotnet run
```
- Click **Connect**, then **Join Lobby**.  
- Choose quickly — **faster = more points**.

## Architecture
- **Server**
  - `Lobby` manages games and auto-starts sessions when min players join.
  - `GameSession` handles questions, timers, and scoring.
  - `QuestionRepository` reads JSON questions (id, text, 4 options, correct index, time limit).
  - Protocol: length-prefixed frame: `[uint32 length][1 byte type][UTF-8 JSON payload]`.
- **Console Client**: Minimal CLI to interact quickly.
- **WPF Client**: Rich UI with question view, 4 answer buttons, live timer bar, and scoreboard.

## Tests (Catch2)
```bash
cd tests
mkdir build && cd build
cmake -DCMAKE_TOOLCHAIN_FILE=$VCPKG_ROOT/scripts/buildsystems/vcpkg.cmake ..
cmake --build . -j
ctest
```

## Notes
- Install dependencies with **vcpkg**:
  - `vcpkg install boost-asio boost-system nlohmann-json catch2`
- For production, add authentication, persistent storage, and WebSocket/gRPC clients.

© 2025 Cosmin Gavrilă
