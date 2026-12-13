# Steam Partner Integration Lab

A C++17 command-line diagnostic prototype and support documentation demonstrating a structured approach to investigating common Steam game-launch and partner-integration support cases.

## What this demonstrates
- Translating a support report into a reproducible diagnostic checklist.
- Validating local preconditions before escalating a platform issue.
- Producing actionable, non-sensitive diagnostic output.
- Documenting a support workflow and sample case clearly.

## Project structure
```
.
├── CMakeLists.txt
├── README.md
├── src/main.cpp
└── docs/
    ├── support-runbook.md
    └── sample-support-case.md
```

## Scope and limitations
This is an educational diagnostic simulator. It does **not** use the Steamworks SDK, authenticate with Steam, inspect a real Steam client, validate an actual license, or call Valve services. Inputs represent checks an engineer or support specialist might verify during an investigation. It is not an official Valve tool and is not affiliated with Valve.

For actual integration work, consult the official [Steamworks Documentation](https://partner.steamgames.com/doc/home) and the SDK documentation available to Steamworks partners.

## Build
Requirements: a C++17-compatible compiler and CMake 3.16 or newer.
```bash
cmake -S . -B build
cmake --build build
```

## Run
```bash
./build/steam_support_diagnostics --client-running yes --appid 480 --user-context same --license yes --app-available yes
```

To simulate a missing client:
```bash
./build/steam_support_diagnostics --client-running no --appid 480 --user-context same --license yes --app-available yes
```

The App ID and checks are illustrative inputs only. This prototype does not query the status of App ID 480 or any other application.

## Diagnostic dimensions
| Check | What it represents |
|---|---|
| Client running | Whether the user has started the Steam client |
| App ID supplied | Whether the report identifies the intended application |
| User context | Whether the game and client run in the expected user context |
| License present | Whether the user is entitled to access the application |
| App available | Whether the application is available to the account/region |

## Suggested extensions
1. Add structured JSON output for ticketing-system ingestion.
2. Add unit tests for argument parsing and diagnostic outcomes.
3. Add a redacted log-collection interface.
4. Integrate genuine Steamworks SDK checks only in an authorized development environment.
5. Add platform-specific troubleshooting notes.

## Author
Alamin Safiyanu · [GitHub @fibokumo-cmd](https://github.com/fibokumo-cmd) · [X @kumo_eth](https://x.com/kumo_eth)
