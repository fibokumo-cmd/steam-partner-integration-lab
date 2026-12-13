# Godot C++ GDExtension Walkthrough

## Architecture

`PlatformBridge` is a native C++ `Node` registered at the scene initialization level. Godot's ClassDB exposes its methods to GDScript. The bridge emits typed signals when the local mock accepts an achievement or score event.

## Call direction

- GDScript creates `PlatformBridge`.
- GDScript calls `report_achievement()` or `submit_score()`.
- C++ validates basic arguments and emits an engine signal.
- GDScript receives the signal and can update UI or game state.

## Why GDExtension

GDExtension allows native code to extend Godot without rebuilding the engine. It provides a clean place to isolate native integrations and performance-sensitive components. The project pins the matching `godot-cpp` 4.3 stable binding source because the extension API and generated bindings should match the target Godot release.

## Production hardening still required

- Add platform-specific build and packaging jobs.
- Implement lifecycle/error handling for the real platform SDK adapter.
- Handle asynchronous callbacks on the correct thread and lifecycle.
- Add integration tests in a controlled environment.
- Verify binary compatibility and distribution for every target platform.

No Steamworks SDK code is included. This scaffold must not be described as a live Steam integration.
