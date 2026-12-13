# Native Godot C++ GDExtension

This folder contains a Godot 4 GDExtension written in C++ using the official `godot-cpp` bindings.

## Build prerequisites

- Godot 4.3 or newer (the extension targets the Godot 4.3 GDExtension API).
- A C++ compiler and Python.
- SCons (`python -m pip install scons`).
- The official `godot-cpp` source checked out in this folder.

From this directory:

```bash
git clone --depth 1 --branch 10.0.0-stable https://github.com/godotengine/godot-cpp.git
scons platform=linux target=template_debug api_version=4.3
```

The build produces a shared library under `../bin`. For another platform, use the corresponding SCons `platform` and `target` values and update the library mapping in `../bin/platform_bridge.gdextension` if needed.

## Run the native scene

After building the library, open the parent `godot-demo/project.godot` in Godot 4.3+ and run `scenes/native_platform_demo.tscn`.

The registered `PlatformBridge` class is instantiated from GDScript. The UI calls native C++ methods; C++ emits Godot signals for mock achievement and score events.

## Scope

This is a native engine extension and a local-only mock adapter. It does not include, link, or initialize Steamworks; it does not authenticate Steam users, check game ownership, unlock live achievements, or submit to a live leaderboard. It contacts no Valve service. The extension is not an official Valve tool and is not affiliated with Valve.
