# Native C++ Godot 4 GDExtension

This project builds a native C++ node for Godot using the official `godot-cpp` bindings. It targets the Godot 4.3 GDExtension API baseline.

## What it demonstrates

- Registering a native C++ `Node` with Godot's ClassDB.
- Exposing C++ methods to GDScript.
- Emitting a Godot signal from native C++ code when a mock achievement threshold is reached.
- Keeping game-session state in native code.
- Building a shared library with SCons and the official bindings.

## Prerequisites

- Godot 4.3 or later (standard build with GDExtension support).
- A C++ compiler and platform build tools.
- Python 3, Git, and SCons.

## Get the pinned C++ bindings

From this directory:

```bash
git clone --depth 1 --branch 10.0.0-stable https://github.com/godotengine/godot-cpp.git
python -m pip install scons
```

The build script sets `api_version=4.3`. The official `godot-cpp` v10 line supports Godot 4.3 and later; extensions built against an earlier API baseline are generally more compatible with later minor releases than the reverse.

## Build

From this directory:

```bash
scons platform=linux target=template_debug -j2
```

The resulting library is written to `project/bin/`, where the `.gdextension` file expects it. For Windows, use a Windows C++ toolchain and `scons platform=windows target=template_debug`; use the matching release target for release builds.

## Run

Open `project/project.godot` in Godot 4.3+ after building the library. Run the project. The scene-side smoke test creates the registered `PlatformSession`, connects to its `achievement_unlocked` signal, collects five signals, and prints the native score and mock event to the output panel.

## Playable game scene

A separate playable scene, `project/game.tscn`, demonstrates a small Signal Sprint loop using the native C++ `PlatformSession` node. Open the project, select `res://game.tscn`, and press F6. The original main scene remains unchanged as the automated headless smoke test.

- [Playable scene guide](docs/playable-game-demo.md)
- [Game scene](project/game.tscn)
- [Game controller](project/game.gd)

## Architecture

- `src/platform_session.hpp/.cpp`: native Node-derived class, backed by the shared `IPlatformService` mock.
- `src/register_types.hpp/.cpp`: GDExtension entry point and ClassDB registration.
- `SConstruct`: build script against pinned `godot-cpp` plus the shared SDK-independent platform-service sources.
- `project/bin/fibonacci_platform.gdextension`: platform library mapping.
- `project/main.gd` and `project/main.tscn`: scene-side smoke test.

## Scope and limitations

This is a native Godot extension using the shared `IPlatformService` abstraction with its local mock backend. It does not use Steamworks, authenticate a Steam user, inspect game ownership, unlock a real platform achievement, submit a live leaderboard score, or contact Valve. It is not an official Valve tool and is not affiliated with Valve.

The GitHub Actions workflow compiles the Linux shared library, imports the project with Godot 4.3 headless, then launches the project and verifies class registration, native object instantiation, method calls, a final score of five, and exactly one achievement signal. This runtime smoke test passed in GitHub Actions run #18. You can also open the project in the Godot editor for a visual inspection. Production work would also require platform-specific builds, lifecycle/error handling, and integration tests for each supported target.
