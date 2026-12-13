# Godot shared platform-service bridge

The native Godot `PlatformSession` now delegates platform operations to the same
SDK-independent `IPlatformService` interface and `create_platform_service()`
factory used by `cpp-engine-demo`.

## Current behavior

- The GDExtension constructs the shared factory with `PlatformBackend::Mock`.
- The shared `MockPlatformService` owns initialization, local user state,
  achievement records, score submission behavior, and callback-pump accounting.
- `PlatformSession` retains game-round score/progress and emits its Godot signal
  only after the backend accepts the achievement request.
- Destruction shuts down the service.
- The SCons build compiles the common service implementation directly from
  `../cpp-engine-demo/src`; it does not maintain a second copy.

## Deliberate boundary

This is a shared C++ abstraction with a local mock backend, not a live Steam
integration. The GDExtension build does not define
`PLATFORM_DEMO_WITH_STEAMWORKS`, include Steamworks headers, or link Steamworks.
Selecting a real backend in the Godot extension is a separate opt-in task that
must explicitly configure the official SDK and its platform-specific runtime.
No authentication, ownership checks, real achievement unlocks, or live
leaderboard submissions occur here.

## Build

From `godot-cpp-extension/`, clone the pinned official `godot-cpp` bindings
as described in the project README, then run:

```bash
scons platform=linux target=template_debug -j2
```

The existing Godot CI workflow compiles and runs the native extension smoke
test. A successful compile validates the bridge's C++ linkage; the Godot
headless smoke test validates registration and the existing native-node
contract. It does not establish a live Steamworks integration.
