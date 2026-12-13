# C++ Platform Adapter Demo

A small, engine-agnostic C++17 sample showing how game-session logic can communicate with a platform through an interface rather than depending directly on a vendor SDK.

## Architecture

- `IPlatformService`: the contract consumed by game-session code.
- `MockPlatformService`: local implementation used for this demo.
- `GameSession`: increments a score, reports an achievement once the configured threshold is reached, and submits the current score through the interface.
- `platform_demo_tests`: verifies threshold behavior, one-time achievement reporting, score submission, and basic input validation.

This separation is useful in game-engine projects because gameplay code can depend on a stable abstraction while platform-specific code is isolated behind an adapter.

## Build and run

Requires CMake 3.16+ and a C++17 compiler.

```bash
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
./build/platform_adapter_demo
```

On Windows, run the executable from the generated build directory (for example, `build/Debug/platform_adapter_demo.exe` with a multi-configuration generator).

## Important scope statement

This is a local educational prototype. The mock adapter does not load or link Steamworks SDK libraries, authenticate a Steam account, query ownership, unlock a real achievement, or submit to a live leaderboard. No Valve service is contacted. A genuine adapter would require the appropriate platform SDK, partner access where applicable, SDK-version-specific implementation, and testing in an authorized environment. This project is not an official Valve tool and is not affiliated with Valve.
