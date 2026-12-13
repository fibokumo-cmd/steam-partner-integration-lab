# Signal Sprint: playable Godot + native C++ demo

## Overview

Signal Sprint is a small playable Godot 4 scene backed by the repository's native C++ GDExtension. It demonstrates a simple game loop and the boundary between engine UI code and a native platform-session object.

## Run it

1. Build the native extension using the steps in the parent [GDExtension README](../README.md).
2. Open `project/project.godot` in Godot 4.3 or later.
3. In the Godot editor's FileSystem panel, open `res://game.tscn`.
4. Press **F6** (Run Current Scene). The existing main scene remains the automated extension smoke test; do not replace it.
5. Press **Collect Signal** five times. The C++ node requests the `SIGNAL_COLLECTOR` achievement. The Godot signal is emitted only after the backend reports successful completion; an accepted asynchronous request is not treated as unlocked.
6. Press **Reset Session** to reset the native session.

## Architecture

- `project/game.tscn`: separate playable scene.
- `project/game.gd`: creates the UI, handles button input and displays state.
- `src/platform_session.cpp`: owns the score and achievement threshold in native C++.
- `src/platform_session.hpp`: exposes the native node methods.
- `project/main.tscn` and `project/main.gd`: retained as the deterministic headless CI smoke test.

## Current behavior

- Score state is held by the native C++ `PlatformSession`.
- The achievement request starts when the score reaches five. The achievement event is emitted once only after the backend confirms success.
- The reset button resets native score and achievement state.
- The best score shown is held in GDScript memory for the current scene session only; it is not persisted to disk or a platform account.
- Platform status is explicitly local/mock.

## Scope

This scene does not use Steamworks or connect to Valve. It does not authenticate users, check ownership, write live achievements, submit leaderboards, or save progress remotely. The mock achievement is a local demonstration of the integration boundary. Steamworks mode remains pending until the user-stats callback confirms persistence.

The scene is separate from the automated smoke-test main scene, so the existing CI validation remains unchanged.
