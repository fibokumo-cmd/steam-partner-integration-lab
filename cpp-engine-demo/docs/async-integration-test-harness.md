# Asynchronous integration test harness

## Purpose

This SDK-independent harness tests the lifecycle rules used by callback-driven platform operations. It provides deterministic coverage for request acceptance, duplicate submissions, success/failure callbacks, cancellation during shutdown, and late callbacks.

The reusable `AsyncOperation` tracker is intentionally independent of Steamworks headers so it can run in ordinary CI without the proprietary SDK package or a Steam client.

## State model

```text
Idle --begin--> Pending
Pending --callback success--> Succeeded
Pending --callback failure--> Failed
Pending --shutdown--> Cancelled
Succeeded / Failed / Cancelled --reset--> Idle
```

Invalid transitions are rejected. A pending operation cannot be replaced or reset. A late callback cannot change a terminal state.

## Run

From `cpp-engine-demo/`:

```bash
cmake -S . -B build
cmake --build build --config Release
ctest --test-dir build --output-on-failure
```

CTest runs both the existing game-session tests and `async_operation_tests`.

## Coverage

- Empty operation identifiers are rejected.
- Duplicate starts do not overwrite pending work.
- Pending operations cannot be reset.
- Success and failure callbacks are terminal.
- A failed achievement operation can be reset and retried with the same operation identifier.
- Duplicate/late callbacks are ignored.
- Shutdown cancellation is terminal.
- A completed operation can be reset and reused.

## Scope

These are deterministic state-machine tests, not live Steamworks integration tests. They do not initialize Steam, contact Steam servers, validate partner configuration, or prove the proprietary SDK adapter compiles. The optional adapter maps its callback outcomes to this tracker; SDK-specific behavior still requires a build using the official SDK and an authorized test application/account.
