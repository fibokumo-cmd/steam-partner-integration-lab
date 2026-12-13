# Native Godot C++ GDExtension: Technical Walkthrough

## Goal

Load a C++-implemented Node into a Godot 4 project at runtime, expose methods to GDScript, and emit a signal from native code.

## Runtime path

1. Godot reads `project/bin/fibonacci_platform.gdextension`.
2. The loader resolves the native shared library for the current platform.
3. Godot calls `fibonacci_platform_library_init`.
4. The extension registers `PlatformSession` with ClassDB at scene initialization.
5. GDScript instantiates the native class and calls its methods.
6. After five calls to `collect_signal()`, native C++ emits `achievement_unlocked`.

## Design choices

The native node owns only a small example state machine. GDScript is responsible for scene orchestration and displaying/logging the result. This gives a concrete example of a scripting/native boundary without mixing the engine API into unrelated game logic.

## Build and validation

The GitHub Actions workflow clones the official `godot-cpp` bindings, installs SCons, compiles the Linux debug shared library, and checks that the expected library file exists. This validates compilation and artifact production; it does not yet launch Godot headlessly or verify loading inside the editor.

Local build commands are in [the extension README](../godot-cpp-extension/README.md).

## Compatibility and limitations

The extension targets the Godot 4.3 API baseline. Godot documents that extensions targeting earlier minor versions generally have broader forward compatibility than extensions built against newer APIs. Always validate against the earliest Godot version you claim to support.

This is a genuine native Godot extension sample, but it is not a Steamworks SDK adapter. A live platform integration would require the authorized SDK, the appropriate account/partner access, and platform-specific implementation and testing.
