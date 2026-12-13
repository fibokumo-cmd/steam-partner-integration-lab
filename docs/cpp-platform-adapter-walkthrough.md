# C++ Platform Adapter Walkthrough

## Objective

Demonstrate a maintainable boundary between gameplay/session logic and platform services using C++17 interfaces and dependency injection.

## Request flow

1. The application constructs a platform adapter.
2. The game session receives it through the `IPlatformService` interface.
3. Gameplay calls `collect_signal()` without knowing which platform implementation is present.
4. Once the threshold is reached, the session requests an achievement event through the interface.
5. Score submission follows the same boundary.

In this repository, the concrete implementation is `MockPlatformService`, which stores results in local memory.

## Why the interface matters

A vendor SDK should not be spread throughout gameplay code. A narrow adapter boundary makes platform-specific behavior easier to isolate, test, replace, and review. It also makes failure handling and platform differences easier to reason about.

## Validation

The test executable checks that the achievement is reported at the threshold and only once, that the current score is submitted with the requested leaderboard identifier, and that invalid score submissions are rejected by the mock.

Run:

```bash
cmake -S cpp-engine-demo -B cpp-engine-demo/build
cmake --build cpp-engine-demo/build
ctest --test-dir cpp-engine-demo/build --output-on-failure
```

## Limitations and next engineering step

This sample is engine-agnostic rather than a compiled Godot GDExtension or a Steamworks integration. The next step for an authorized integration would be to implement a concrete adapter against the exact SDK version and platform documentation, then add initialization, callback pumping, shutdown, error handling, and integration tests. Do not represent this mock as a live integration.
