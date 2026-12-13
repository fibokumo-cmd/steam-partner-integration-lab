# Godot Platform Integration Demo

A small Godot 4 project demonstrating engine-side UI events and a replaceable platform-service adapter.

## Run

1. Install Godot 4.x.
2. Open `project.godot` in the Godot editor.
3. Press **F6** to run the current scene or **F5** to run the project.

No external packages or platform credentials are required.

## Try it

- Select **Collect signal** to increment the in-game counter.
- Each increment emits a mock stat event.
- At five signals, the mock adapter emits an achievement-unlocked event.
- Select **Submit demo score** to emit a local score-submission event.
- Select **Reset session** to restart the local counter.

## Architecture

- `scripts/platform_service.gd`: adapter contract and signals.
- `scripts/mock_platform_service.gd`: local implementation of the contract.
- `scripts/main.gd`: game UI, input handling, and event subscriptions.
- `scenes/main.tscn`: main scene.
- `project.godot`: project and display configuration.

The game talks to the adapter rather than directly to a platform SDK. That separation makes it possible to replace the mock implementation with an authorized platform-specific adapter without coupling game UI code to SDK calls.

## Important scope statement

This project does **not** integrate Steamworks, authenticate a Steam user, query ownership, unlock a real achievement, or submit data to a real leaderboard. All responses are generated locally by the mock adapter. It is a learning prototype, not an official Valve tool and not affiliated with Valve.

A genuine Steam integration would require the appropriate Steamworks partner access, SDK setup, platform-specific implementation, and testing under the relevant distribution and account conditions.
