# Optional Steamworks SDK adapter

This directory contains an **opt-in** native adapter implementation. The default mock build does not need the Steamworks SDK and remains suitable for ordinary CI.

## Requirements

- Authorized access to the official Steamworks SDK and the app's partner configuration.
- A supported desktop platform and a C++17 compiler.
- Steam client running for runtime initialization.
- An App ID configured for development, plus a development account that has access to it.
- Published achievement and leaderboard API names configured in Steamworks.

Do not commit the SDK, redistributable binaries, private partner data, or a real `steam_appid.txt` to this repository.

## Configure

Set `STEAMWORKS_SDK_ROOT` to the extracted SDK root (the directory containing `public/` and `redistributable_bin/`).

Linux x86_64:

```bash
cmake -S . -B build-steam \
  -DPLATFORM_DEMO_ENABLE_STEAMWORKS=ON \
  -DSTEAMWORKS_SDK_ROOT=/path/to/sdk
cmake --build build-steam --config Release
./build-steam/steamworks_adapter_smoke
```

Windows x64 (Developer PowerShell / Visual Studio generator):

```powershell
cmake -S . -B build-steam -A x64 -DPLATFORM_DEMO_ENABLE_STEAMWORKS=ON -DSTEAMWORKS_SDK_ROOT=C:/path/to/sdk
cmake --build build-steam --config Release
```

macOS:

```bash
cmake -S . -B build-steam -DPLATFORM_DEMO_ENABLE_STEAMWORKS=ON -DSTEAMWORKS_SDK_ROOT=/path/to/sdk
cmake --build build-steam --config Release
```

The optional library target is named `platform_demo_steamworks`; `steamworks_adapter_smoke` is a small executable that initializes the SDK, queries the local user, pumps one callback cycle, and shuts down. The standard mock library and tests remain available in the same build tree. On Windows, run `build-steam/Release/steamworks_adapter_smoke.exe`.

## Runtime notes

- The host application must call `initialize()` before platform operations.
- Call `run_callbacks()` regularly from the game/main thread.
- Call `shutdown()` during orderly application teardown.
- For local development, create `steam_appid.txt` beside the executable with only the authorized development App ID. Keep it out of version control and remove it from shipped depots.
- The adapter returns from `unlock_achievement()` when Steam accepts the local SetAchievement/StoreStats requests. Check `last_achievement_store_result()` after callbacks to observe the server storage result.
- `submit_score()` starts an asynchronous leaderboard lookup followed by a score upload. Check `last_leaderboard_result()` after callbacks to observe final completion. The implementation uses KeepBest.
- Leaderboards must already exist in the Steamworks app configuration. The implementation deliberately uses FindLeaderboard rather than creating new boards.

## Important limitations

This opt-in source is a first integration adapter, not a complete production SDK integration. It has not been compiled or run here because the official SDK and an authorized Steam test environment were not supplied. The interface's existing synchronous result type means async completion is exposed through adapter-specific status accessors; a production-facing API should evolve into explicit operation handles/events. There is no retry queue, durable outbox, ownership validation, server authentication, anti-cheat validation, or trusted leaderboard submission path. Steam's API rate limits and callback semantics must be respected.

The default mock backend remains the CI-tested implementation. Do not claim live Steamworks validation until the opt-in target is built against the official SDK and exercised with an authorized test App ID/account.
