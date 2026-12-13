# C++ Platform Adapter Demo

A C++17 sample showing how gameplay code can communicate with a game-platform service through an SDK-agnostic interface.

## Architecture

- `IPlatformService`: lifecycle and feature contract consumed by gameplay.
- `PlatformState` and `PlatformResult`: explicit lifecycle states and typed operation outcomes.
- `MockPlatformService`: local implementation for deterministic testing.
- `SteamworksPlatformService`: optional SDK-backed implementation, built only when explicitly enabled and an official SDK path is supplied.
- `GameSession`: game logic that requests achievements and score submission without importing vendor SDK headers.
- `AsyncOperation`: SDK-independent pending/success/failure/cancel state tracker.
- `IPlatformService::achievement_operation()`: SDK-neutral snapshot that exposes whether an achievement request is pending or confirmed, without leaking vendor SDK types.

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
- Direct mock-service checks for pre-initialization rejection, user state, invalid inputs, achievement idempotency, score recording, callback pumping, and idempotent shutdown.

## Scope and limitations

This is an educational local mock. It does not include or link the Steamworks SDK, authenticate Steam users, check app ownership, unlock live achievements, submit live leaderboard scores, or contact Valve. The callback pump does not implement real SDK callbacks. A genuine adapter requires the authorized SDK, the relevant partner/developer access, and implementation and testing against the official documentation for each supported platform. This is not an official Valve tool and is not affiliated with Valve.


## Optional Steamworks SDK adapter

The repository now includes an opt-in `SteamworksPlatformService` implementation. The default build remains SDK-free and continues to use the mock backend.

See [Steamworks adapter setup and limitations](STEAMWORKS_INTEGRATION.md).

To compile the optional adapter, obtain the official SDK through your authorized developer access and configure:

```bash
cmake -S . -B build-steam -DPLATFORM_DEMO_ENABLE_STEAMWORKS=ON -DSTEAMWORKS_SDK_ROOT=/path/to/steamworks_sdk
cmake --build build-steam --config Release
```

This builds the `platform_demo_steamworks` library against the SDK found under the supplied root. It has not been compiled or runtime-tested in this repository environment because no SDK package or authorized Steam test environment was supplied. The standard mock build remains the verified CI path.

Achievement requests distinguish immediate request acceptance from eventual completion. The shared interface exposes an `AsyncOperationSnapshot`; the mock completes immediately, while Steamworks remains Pending until `UserStatsStored_t` reports success or failure. Consumers must not display an achievement as unlocked merely because `unlock_achievement()` returned success.


## Asynchronous integration test harness

The callback-driven adapter now maps achievement-store and leaderboard outcomes into an SDK-independent operation tracker. This makes pending, success, failure, duplicate callback, and shutdown-cancellation transitions testable without requiring the Steamworks SDK.

Run the state-machine suite with the normal CMake/CTest commands above. See [the async integration test harness](docs/async-integration-test-harness.md).

These tests validate the shared state tracker and mock-independent lifecycle rules. They are not a substitute for testing callbacks against the official Steamworks SDK and an authorized development app.


## Selectable platform backends

The demo now creates its platform implementation through `create_platform_service()`. The mock is always available. An SDK-enabled build selects the Steamworks adapter; a build without the official SDK reports that the Steamworks backend is unavailable rather than silently falling back to mock behavior. See [backend selection architecture](docs/backend-selection.md). A factory test is registered with CTest.
