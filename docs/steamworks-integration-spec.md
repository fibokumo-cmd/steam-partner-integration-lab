# Steamworks Integration Specification

**Status:** Design specification — not an SDK implementation  
**Target language:** C++  
**Current adapter:** `cpp-engine-demo/`  
**Scope:** Client-side initialization, local-user availability, achievements, leaderboards, callback dispatch, diagnostics, and shutdown.

## 1. Purpose and non-goals

This document defines how a future Steamworks-backed adapter could implement the existing `IPlatformService` boundary without leaking Steamworks types into gameplay code.

It is a design and review artifact. The repository currently contains a local mock adapter only. No Steamworks SDK headers or libraries are included, no Steam client is contacted, and no live account, ownership, achievement, or leaderboard state is queried.

This specification does not cover server-side ticket validation, multiplayer authentication, inventory, purchases, matchmaking, Steam Cloud, or deployment packaging.

## 2. Official API references

The implementation must be checked against the documentation and headers shipped with the exact SDK version selected for the project.

- [Steamworks API Overview](https://partner.steamgames.com/doc/sdk/api)
- [steam_api.h reference](https://partner.steamgames.com/doc/api/steam_api)
- [ISteamUser reference](https://partner.steamgames.com/doc/api/ISteamUser)
- [ISteamUserStats reference](https://partner.steamgames.com/doc/api/ISteamUserStats)
- [Step by Step: Stats and Achievements](https://partner.steamgames.com/doc/features/achievements/stats_guide)
- [Step by Step: Leaderboards](https://partner.steamgames.com/doc/features/leaderboards/guide)

## 3. Proposed component boundary

```text
Game / Godot GDExtension
        |
        v
IPlatformService (existing C++ interface)
        |
        v
SteamworksPlatformService (future implementation)
        |
        +-- steam_api.h lifecycle functions
        +-- ISteamUser local-user queries
        +-- ISteamUserStats achievements and leaderboards
        +-- callback/result handlers
```

Gameplay code should depend only on the project's platform interface and result types. Steamworks handles, callback structs, and header dependencies should remain inside the adapter implementation.

The mock implementation remains the default for unit tests and for environments without the Steamworks SDK.

## 4. Lifecycle and state mapping

| Adapter phase | Proposed Steamworks operation | Required behavior |
|---|---|---|
| Startup preflight | Optional `SteamAPI_RestartAppIfNecessary(app_id)` where appropriate | If it requests a relaunch, stop the current process promptly. Decide launch policy per product. |
| Initialize | `SteamAPI_Init()` | Treat false as initialization failure; preserve a safe non-Steam fallback if the game supports one. |
| Ready | Access Steam interfaces only after successful initialization | Create callback listeners only after initialization. |
| Frame/update loop | `SteamAPI_RunCallbacks()` | Pump regularly; the official docs describe once per render frame as common practice. |
| Shutdown | Destroy callback-owning objects, then `SteamAPI_Shutdown()` | Stop dispatch before releasing SDK state; perform during process shutdown. |

The official API reference documents `SteamAPI_Init`, `SteamAPI_RunCallbacks`, `SteamAPI_RestartAppIfNecessary`, and `SteamAPI_Shutdown`. Callback handlers run in the thread context where `SteamAPI_RunCallbacks` is called. The initial implementation should therefore pump callbacks on the game/main thread and dispatch application events there.

The adapter must be idempotent where practical: repeated initialization while ready must not initialize the SDK twice, and shutdown must not release resources that were never acquired. The precise behavior of partial initialization failure must be implemented and tested against the selected SDK.

## 5. User availability and identity

After successful initialization, the adapter may query `SteamUser()` for the current local user. `ISteamUser::GetSteamID()` returns the account currently logged into the Steam client. `ISteamUser::BLoggedOn()` reports whether the client is connected to Steam servers.

Important distinction: a disconnected client does not necessarily mean every local Steamworks feature is unavailable. The official documentation notes that API calls requiring a live connection perform their own checks and advises against indiscriminately disabling all functionality when connectivity is lost.

Proposed mapping:

- `current_user()`: return a stable application-level identity only when the interface is available; do not expose Steamworks types outside the adapter.
- `is_signed_in`: represent whether a usable local Steam user is available, not proof of ownership or authorization for a separate backend.
- Connectivity: expose separately from local identity in a future richer status type.
- Do not treat a Steam ID as proof of game ownership. Ownership checks and server-side authentication are outside this specification.

## 6. Achievements and stats

The future adapter should use `ISteamUserStats` and application-configured API names.

Proposed operation flow:

1. Validate the achievement API name against the application's known configuration.
2. Call `SetAchievement(name)`.
3. If the call succeeds, schedule `StoreStats()` at an appropriate major state change.
4. Observe the relevant result callbacks and report persistence success or failure separately from the local set request.
5. Avoid repeated `StoreStats()` calls at high frequency; Valve's documentation warns that this operation can be rate-limited and recommends calls on the order of minutes, at major state changes.

A successful `SetAchievement` call updates Steam's in-memory state; it is not by itself proof that the server has permanently stored the achievement. The adapter must not report durable unlock success until the storage result is known.

Achievement API names must exist in the Steamworks App Admin configuration and the changes must be published. The application should maintain a controlled mapping from game-level achievement identifiers to configured Steam API names.

## 7. Leaderboards

Leaderboards are configured per application in Steamworks. Their sort method, display type, read permissions, and write permissions are product configuration, not arbitrary runtime choices.

Proposed flow:

1. Validate the requested logical leaderboard ID against a local allow-list.
2. Resolve it with `ISteamUserStats::FindLeaderboard`.
3. Treat the lookup as asynchronous and retain its call-result handler for the lifetime of the request.
4. After a successful lookup, submit a score with `UploadLeaderboardScore`.
5. Handle the asynchronous upload result, including I/O failure and the server-reported success flag.
6. Return a request/operation identifier to gameplay if the interface is extended for asynchronous completion.

Do not report a leaderboard score as uploaded merely because the request was accepted locally. The upload callback determines the final result.

The leaderboard configuration may use Trusted writes, in which case client-side score uploads are not accepted as the authority; the trusted Web API route must be designed separately. This project does not implement that server-side path.

## 8. Callback ownership and threading

- Construct callback listener objects only after Steamworks initialization.
- Keep callback listener objects alive until their pending operations have completed or been safely cancelled according to the SDK's rules.
- Destroy listeners before calling `SteamAPI_Shutdown()`.
- Pump callbacks on one designated thread initially (the game/main thread).
- Convert callback payloads into application-owned result/event types before passing them to gameplay or UI.
- Never retain pointers into callback payloads beyond their documented lifetime.
- Guard against callbacks arriving after a scene or request owner has been destroyed.

The official overview describes the `STEAM_CALLBACK` pattern and notes that callback dispatch occurs in the thread context that calls `SteamAPI_RunCallbacks`.

## 9. Error and recovery model

The current `PlatformResult` categories provide a starting point. A production adapter should preserve actionable failure distinctions, for example:

- SDK not initialized.
- Required Steam interface unavailable.
- Local user unavailable.
- Steam client disconnected.
- Invalid or unconfigured achievement/leaderboard identifier.
- Asynchronous operation failed or returned an I/O failure.
- Backend rejected the operation.
- Operation timed out or owner was destroyed before completion.

Do not collapse every failure into a generic boolean. Do not retry non-idempotent operations blindly. Retry policy must be specific to each API operation and its documented semantics.

Diagnostics must not log authentication tickets, session tokens, credentials, or other secrets. Prefer operation names, sanitized IDs, result codes, and correlation IDs.

## 10. Build and dependency strategy

When a genuine integration is authorized and the SDK is available:

1. Pin and record the exact Steamworks SDK version used for the build.
2. Keep SDK paths configurable; do not commit SDK binaries or secrets to the repository.
3. Add a separate opt-in CMake target for the Steamworks adapter, disabled by default.
4. Keep the mock target buildable on CI agents that do not have the SDK.
5. Add platform-specific library and runtime deployment configuration based on the official SDK package.
6. Verify redistributable runtime files and packaging rules against the SDK documentation before distribution.

Do not add a fake `steam_api.h`, guessed library names, or a stub that could be mistaken for a real SDK implementation.

## 11. Verification plan

### Mock/unit tests (available without Steamworks)

- State transitions and repeated init/shutdown behavior.
- Calls rejected before initialization.
- Input validation and stable logical-ID mapping.
- Callback dispatch gating and event ownership.
- Achievement request accepted vs. persisted result represented as separate states.
- Leaderboard lookup vs. upload completion represented as separate states.
- Listener destruction and shutdown ordering.

### Authorized SDK integration tests (future)

- Steam client absent.
- Steam client present and user signed in.
- Steam client temporarily disconnected and reconnected.
- Missing/invalid development App ID configuration.
- Achievement name absent or unpublished.
- Achievement store success and failure callbacks.
- Leaderboard not found, successful lookup, successful upload, and upload failure.
- Application shutdown with outstanding asynchronous operations.
- Supported OS/compiler/runtime combinations.

Tests requiring a real Steam client, App ID, configured achievements, or leaderboards must run only in an authorized developer environment. CI without those prerequisites should test the mock and compile the opt-in adapter only when the SDK is provisioned securely.

## 12. Acceptance criteria for a real integration

A future implementation is not complete until:

- It builds against a pinned official SDK version on each declared target platform.
- SDK initialization and shutdown are verified in an authorized environment.
- Callback ownership and thread behavior are covered by tests.
- Achievement persistence is distinguished from local request acceptance.
- Leaderboard lookup and upload completion are handled asynchronously.
- Runtime deployment and redistributable requirements are documented.
- The root README clearly distinguishes mock tests from real Steamworks integration tests.

## 13. Current implementation status

| Capability | Status |
|---|---|
| SDK-agnostic C++ interface | Implemented |
| Mock lifecycle and typed errors | Implemented |
| Mock achievements and score submission | Implemented |
| Official Steamworks API mapping | Documented here |
| Steamworks SDK dependency | Not added |
| Live Steam client initialization | Not implemented |
| Live achievements and leaderboards | Not implemented |
| Authorized SDK integration tests | Not run |

**Portfolio statement:** This repository demonstrates a tested C++ platform-adapter architecture and a documented Steamworks integration plan. It is not currently a Steamworks-integrated game or an official Valve tool.
