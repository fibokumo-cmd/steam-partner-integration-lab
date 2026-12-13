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

The repository workflow clones the pinned official bindings, runs the Linux debug build, verifies that the expected shared library exists, and uploads it as an artifact. A green build confirms compilation and artifact creation; it does not prove that the extension loads in the Godot editor or that runtime behavior works on every target.

## Manual runtime verification

- [ ] Godot opens the project without reporting a missing extension library.
- [ ] The output confirms that the `PlatformSession` class is registered.
- [ ] The local mock status string is printed.
- [ ] The score reaches five after five calls.
- [ ] The `SIGNAL_COLLECTOR` signal is printed once.
- [ ] Resetting the session clears the score and local achievement flag if tested interactively.

## Design observations

The prototype illustrates the native extension lifecycle boundary, ClassDB registration, method binding, and signal emission. A production platform adapter should keep vendor SDK calls behind a narrow interface and separately handle SDK initialization, callbacks, user/account context, error states, shutdown, platform-specific binaries, and integration tests.

## Scope and limitations

This code does not include Steamworks headers or libraries, does not authenticate Steam users, does not query app ownership, and does not unlock real achievements or submit real leaderboard scores. It does not contact Valve services and is not an official Valve tool. Describe it as a native C++ Godot GDExtension prototype with a local mock platform session.
