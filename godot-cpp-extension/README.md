# Native C++ Godot 4 GDExtension

This project adds a native C++ node to Godot through the official `godot-cpp` bindings. It targets the Godot 4.3 GDExtension API for a conservative compatibility baseline.

## What it demonstrates

- Registering a native C++ class with Godot's ClassDB.
- Exposing C++ methods to GDScript.
- Emitting a Godot signal from native C++ code.
- Keeping a small game-session state machine in C++.
- Building a shared library with SCons and godot-cpp.

## Prerequisites

- Godot 4.3 or later (use a compatible standard build).
- A C++17 compiler and platform build tools.
- Python 3 and SCons.
- Git.

## Get the C++ bindings

From this directory:

```bash
git clone --depth 1 https://github.com/godotengine/godot-cpp.git
```

The build script targets API 4.3. The bindings repository is maintained by the Godot project; use its versioning guidance if changing the API baseline.

## Build

From this directory:

```bash
python -m pip install scons
scons platform=linux
```

For Windows, use an appropriate Windows C++ toolchain and run `scons platform=windows`.

## Run

Open `project/project.godot` in Godot 4.3+ and run the project. The console should report that the native extension loaded, print a score of five, and show the mock achievement signal.

## Architecture

- `src/platform_session.*`: native Node-derived class, callable methods, state and signal.
- `src/register_types.*`: extension entry point and ClassDB registration.
- `project/bin/fibonacci_platform.gdextension`: maps Godot platform targets to built shared libraries.
- `project/main.gd`: minimal scene-side smoke test.

## Scope and limitations

This is a local demonstration. It does not use Steamworks, authenticate a user, inspect game ownership, unlock a real platform achievement, submit a live leaderboard score, or contact Valve. The status string explicitly identifies the adapter as a local mock. This repository is not an official Valve tool and is not affiliated with Valve.

The sample is intentionally small. Production extensions should add platform-specific builds, lifecycle/error handling, API compatibility tests, and integration tests on each supported target.
