# Native C++ Godot 4 GDExtension

This project builds a native C++ node for Godot using the official `godot-cpp` bindings. It targets the Godot 4.3 GDExtension API baseline.

## What it demonstrates

- Registering a native C++ `Node` with Godot's ClassDB.
- Exposing C++ methods to GDScript.
- Emitting a Godot signal only after the selected backend confirms achievement completion; request acceptance is tracked separately.
- Reusing the same `IPlatformService` interface and backend factory as the standalone C++ demo.
- Keeping the Steamworks SDK optional and disabled by default.

## Prerequisites

- Godot 4.3 or later (standard build with GDExtension support).
- A C++ compiler and platform build tools.
- Python 3, Git, and SCons.
- For optional Steamworks mode only: an official Steamworks SDK package supplied by the developer.

## Get the pinned C++ bindings

From this directory:

```bash
git clone --depth 1 --branch 10.0.0-stable https://github.com/godotengine/godot-cpp.git
python -m pip install scons
```

The build script sets `api_version=4.3`.

## Build with the local mock (default)

From this directory:

```bash
scons platform=linux target=template_debug -j2
```

This build does not include Steamworks headers or link any Steamworks library. The resulting library is written to `project/bin/`.

## Optional Steamworks build

Steamworks is opt-in. The SDK is not downloaded, bundled, or committed by this repository. Obtain and extract the official SDK through the appropriate Steamworks partner channel, then pass its directory explicitly:

```bash
scons platform=linux target=template_debug steamworks=1 steamworks_sdk_root=/absolute/path/to/sdk -j2
```

The SCons configuration checks for the platform-specific SDK header and import/runtime library before compiling. The current SCons integration recognizes Linux x86_64, Windows x64 and macOS SDK library layouts. Use a matching Godot export template and deploy the corresponding Steam runtime library according to the official SDK redistribution requirements. The Linux/macOS build embeds a loader-relative runtime search path; Windows runtime staging must be handled by the packaging step.

To return to mock mode, rebuild without `steamworks=1`. Do not distribute a Steamworks-enabled build until the App ID, partner configuration, platform packaging, and runtime behavior have been validated for the target application.

## Run

Open `project/project.godot` in Godot 4.3+ after building the library. Run the project. The scene-side smoke test creates the registered `PlatformSession`, connects to its `achievement_unlocked` signal, collects five signals, and prints the native score and backend status.

A separate playable scene, `project/game.tscn`, demonstrates a small Signal Sprint loop using the native C++ `PlatformSession` node. Open the project, select `res://game.tscn`, and press F6. The original main scene remains the automated smoke test.

- [Playable scene guide](docs/playable-game-demo.md)
- [Game scene](project/game.tscn)
- [Game controller](project/game.gd)

## Achievement request and recovery lifecycle

The Godot node treats request acceptance and backend confirmation as separate states:

1. Reaching the threshold submits an achievement request.
2. While the backend reports `Pending`, the node suppresses duplicate requests and reports the operation message through `get_platform_status()`.
3. A confirmed `Succeeded` snapshot sets the local confirmed flag and emits `achievement_unlocked` exactly once.
4. A `Failed` or `Cancelled` snapshot clears the in-flight guard without marking the achievement unlocked. The status string includes the backend operation message to support troubleshooting.
5. After a failure, another `collect_signal()` call at or above the threshold can initiate a fresh attempt. A pending request is never retried automatically.

The playable scene refreshes its status label continuously, so pending and failure diagnostics appear without requiring a separate UI action. The local mock confirms immediately; this path validates the shared contract and Godot integration, not Steam persistence.

## Architecture

- `src/platform_session.hpp/.cpp`: native Node-derived class, backed by the shared platform-service factory.
- `src/register_types.hpp/.cpp`: GDExtension entry point and ClassDB registration.
- `SConstruct`: builds the shared SDK-independent service sources; optionally adds the Steamworks adapter when explicitly requested.
- `project/bin/fibonacci_platform.gdextension`: platform library mapping.
- `project/main.gd` and `project/main.tscn`: scene-side smoke test.

## Scope and limitations

Default builds use the local mock backend. Optional Steamworks builds call the Steamworks API, but this repository's Godot scene has not been validated against a real partner App ID, Steam client, or published application. A successful compile does not prove authentication, ownership, achievement configuration, server persistence, leaderboard setup, or release readiness. The Godot-facing achievement signal is emitted only after the SDK-neutral operation snapshot reaches Succeeded. Steamworks request acceptance remains Pending until UserStatsStored_t reports success; failures do not mark the achievement unlocked.

This is not an official Valve tool and is not affiliated with Valve. The GitHub Actions workflow validates the default mock build and smoke test; it does not validate the optional SDK-enabled configuration. Production work still requires platform-specific packaging, SDK/API review, lifecycle/error handling, and integration tests on each supported target.

The headless Godot smoke test waits for the native node's process callback to emit the confirmed achievement signal before asserting the final state. This accounts for scene-tree coroutine ordering without weakening the confirmation requirement. The SDK-independent `async_operation_tests` also cover backend failure, terminal-state protection, reset, and retry transitions.

## Achievement confirmation lifecycle tests

The shared `platform_demo::AchievementConfirmation` controller is used directly by the Godot `PlatformSession` wrapper and is covered by the CTest target `achievement_confirmation_tests`. The test exercises pending-request suppression, backend failure without a false unlock, retry eligibility, one-time success notification, cancellation recovery, and synchronous mock confirmation. This isolates the Godot-facing state-transition policy from the engine runtime while ensuring the same production controller is under test.

Run the complete C++ test suite from `cpp-engine-demo/`:

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
ctest --test-dir build --output-on-failure
```
