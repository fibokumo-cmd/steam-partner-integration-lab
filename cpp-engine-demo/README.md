# C++ Platform Adapter Demo

A C++17 sample showing how gameplay code can communicate with a game-platform service through an SDK-agnostic interface.

## Architecture

- `IPlatformService`: lifecycle and feature contract consumed by gameplay.
- `PlatformState` and `PlatformResult`: explicit lifecycle states and typed operation outcomes.
- `MockPlatformService`: local implementation for deterministic testing.
- `GameSession`: game logic that requests achievements and score submission without importing vendor SDK headers.

## Lifecycle contract

1. Construct the platform adapter.
2. Call `initialize()` and check its result before using platform features.
3. Call `run_callbacks()` from the application's regular update loop when the adapter is ready.
4. Query user availability and submit supported operations; handle each `PlatformResult`.
5. Call `shutdown()` during orderly application teardown.

A future vendor adapter must map this contract to the lifecycle and threading requirements of the exact SDK version. Callback pumping must occur on the thread required by that SDK. This sample's mock callback pump is a deterministic counter, not a real asynchronous event system.

## Build and test

Requires CMake 3.16+ and a C++17 compiler.

```bash
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
./build/platform_adapter_demo
```

## What the tests cover

- Operations are rejected before initialization.
- Initialization and shutdown transitions.
- User availability while the adapter is ready.
- Typed errors for invalid operations.
- Achievement threshold and duplicate suppression.
- Leaderboard score validation.
- Callback pump behavior while ready and after shutdown.

## Scope and limitations

This is an educational local mock. It does not include or link the Steamworks SDK, authenticate Steam users, check app ownership, unlock live achievements, submit live leaderboard scores, or contact Valve. The callback pump does not implement real SDK callbacks. A genuine adapter requires the authorized SDK, the relevant partner/developer access, and implementation and testing against the official documentation for each supported platform. This is not an official Valve tool and is not affiliated with Valve.
