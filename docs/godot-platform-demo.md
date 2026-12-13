# Godot Platform Adapter Demo — Technical Walkthrough

## Objective

Demonstrate a small game-engine project in which gameplay code communicates with a platform-service abstraction instead of calling platform APIs directly.

## Event flow

1. The main scene creates the mock adapter.
2. The UI subscribes to adapter signals.
3. A player input updates the local game score.
4. Gameplay asks the adapter to submit a stat.
5. Reaching the target score asks the adapter to unlock an achievement.
6. The adapter emits signals and the UI displays the returned events.

## Why use an adapter?

The adapter boundary keeps platform-specific code out of gameplay and presentation logic. In a production integration, the implementation behind the contract would need to handle SDK initialization, callbacks, error states, account context, and platform-specific lifecycle requirements. Those operations are deliberately not simulated as real SDK calls here.

## Manual verification checklist

- [ ] Project opens in Godot 4.x without parse errors.
- [ ] Main scene launches.
- [ ] Player label displays the mock profile.
- [ ] Collecting signals updates the counter.
- [ ] The achievement event appears after the fifth signal.
- [ ] Submitting a score displays the local mock response.
- [ ] Resetting the session returns the counter to zero.

## Honest portfolio description

"Built a small Godot 4 game prototype with event-driven UI and a replaceable platform-service adapter. Implemented a local mock adapter for profile, stat, achievement, and score events. The prototype demonstrates engine workflow and integration architecture; it does not connect to Steamworks or any live platform service."
