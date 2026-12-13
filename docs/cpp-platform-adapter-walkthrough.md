# C++ Platform Adapter — Lifecycle and Integration Boundary

## Objective

Demonstrate a maintainable boundary between gameplay/session logic and a platform SDK using C++17 interfaces, dependency injection, explicit lifecycle management, and typed operation results.

## Architecture

- `IPlatformService`: contract consumed by gameplay; it has initialization, callback-pump, shutdown, user-query, achievement and leaderboard operations.
- `PlatformState`: explicit lifecycle states (`Uninitialized`, `Initializing`, `Ready`, `ShuttingDown`, `Failed`).
- `PlatformResult`: operation success, typed error category, and diagnostic message.
- `MockPlatformService`: local deterministic implementation.
- `GameSession`: uses only the interface and contains no vendor SDK dependencies.

## Lifecycle sequence

1. Construct the concrete adapter.
2. Call `initialize()`; do not use platform operations unless it succeeds.
3. During the application update loop, call `run_callbacks()` only while ready.
4. Check user availability and inspect the result of each feature operation.
5. Call `shutdown()` during orderly teardown.

A real SDK adapter must follow the vendor's exact initialization, callback-thread, callback-pump, and shutdown requirements. This interface is a design boundary, not a claim that every SDK has identical lifecycle semantics.

## Error handling

Operations return a `PlatformResult` rather than a bare boolean. The current mock distinguishes uninitialized use, unavailable user, invalid arguments, and backend rejection. A production adapter should preserve actionable error categories while avoiding sensitive account/session information in logs.

## Validation

The C++ test target checks pre-initialization rejection, initialization, repeated initialization behavior, user availability, achievement threshold and duplicate suppression, leaderboard validation, callback-pump gating, and shutdown behavior.

```bash
cmake -S cpp-engine-demo -B cpp-engine-demo/build
cmake --build cpp-engine-demo/build
ctest --test-dir cpp-engine-demo/build --output-on-failure
```

## Integration mapping (design only)

| Concern | Adapter responsibility | Current implementation |
|---|---|---|
| Startup | Initialize SDK and report availability | Local state transition |
| User identity | Query signed-in platform user | Fixed demo user |
| Achievements | Map stable game IDs and handle SDK result/callback | Local vector |
| Leaderboards | Resolve board and submit score | Local stored values |
| Callbacks | Pump/dispatch according to SDK thread rules | Counter only |
| Shutdown | Release SDK-owned resources in correct order | Local state transition |

## Limitations

This prototype does not include Steamworks headers or libraries, authenticate Steam users, inspect app ownership, unlock real achievements, submit live leaderboard scores, or contact Valve. The callback pump is not a real asynchronous callback system. A genuine integration requires the appropriate SDK and authorized environment, careful adherence to the exact SDK version's documentation, platform-specific builds, and integration tests. Do not describe this project as a live Steamworks integration.
