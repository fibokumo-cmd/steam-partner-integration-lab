# Native C++ Godot GDExtension — Technical Walkthrough

## Purpose

This project demonstrates how to expose a native C++ class to a Godot 4 project through GDExtension and the official `godot-cpp` bindings. It is an engine-extension prototype and a local mock, not a Steamworks integration.

## Architecture

- `src/platform_session.hpp/.cpp`: declares and implements a `PlatformSession` class derived from Godot's `Node`.
- `src/register_types.cpp`: registers the class with ClassDB at the scene initialization level and exports the GDExtension entry point.
- `SConstruct`: builds the shared library against the pinned `godot-cpp` bindings.
- `project/bin/fibonacci_platform.gdextension`: maps the library names to the supported platform/build combinations.
- `project/main.gd`: loads the registered class, creates an instance, connects to its signal, and exercises the exposed methods.

## Native API surface

The class binds these methods for GDScript:

| Method | Behavior |
|---|---|
| `collect_signal()` | Increments the local session score. |
| `reset_session()` | Resets the score and local achievement flag. |
| `get_score()` | Returns the current local score. |
| `is_achievement_unlocked()` | Returns the local mock achievement state. |
| `get_platform_status()` | Returns a status string explicitly identifying the local mock. |

When the score first reaches five, native code emits `achievement_unlocked` with the identifier `SIGNAL_COLLECTOR`. The event is emitted once per session until reset.

## Build and run

1. Install Godot 4.3 or later, Python 3, Git, a C++ toolchain, and SCons.
2. From `godot-cpp-extension/`, clone the pinned bindings:

   ```bash
   git clone --depth 1 --branch 10.0.0-stable https://github.com/godotengine/godot-cpp.git
   python -m pip install scons
   ```

3. Build the Linux debug library:

   ```bash
   scons platform=linux target=template_debug -j2
   ```

4. Open `godot-cpp-extension/project/project.godot` in Godot 4.3+ and run the project. The scene script checks class registration, instantiates `PlatformSession`, connects the signal, calls `collect_signal()` five times, and prints the resulting score and event.

For other targets, use the matching SCons platform and target, and ensure the generated library filename matches the entry in the `.gdextension` configuration.

## Continuous integration

The repository workflow clones the pinned official bindings, runs the Linux debug build, verifies the shared library, imports the project with Godot 4.3 headless, runs a runtime smoke test, and uploads the compiled artifact. Run #18 passed the complete workflow, including class registration, instantiation, native method calls, score validation, and the achievement signal. This verifies the Linux/Godot 4.3 CI environment; it does not establish compatibility with every OS, Godot version, or editor configuration.

## Runtime verification (GitHub Actions run #18 passed)

- [x] Godot 4.3 headless opens the project without a missing extension library.
- [x] `PlatformSession` is registered and instantiated.
- [x] The local mock status string is validated.
- [x] The score reaches five after five calls.
- [x] The `SIGNAL_COLLECTOR` signal is emitted exactly once.

The CI smoke test does not replace a visual editor run or cross-platform testing.

## Design observations

The prototype illustrates the native extension lifecycle boundary, ClassDB registration, method binding, and signal emission. A production platform adapter should keep vendor SDK calls behind a narrow interface and separately handle SDK initialization, callbacks, user/account context, error states, shutdown, platform-specific binaries, and integration tests.

## Scope and limitations

This code does not include Steamworks headers or libraries, does not authenticate Steam users, does not query app ownership, and does not unlock real achievements or submit real leaderboard scores. It does not contact Valve services and is not an official Valve tool. Describe it as a native C++ Godot GDExtension prototype with a local mock platform session.
