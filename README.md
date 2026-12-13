# Steam Partner Integration Lab

![C++ build and tests](https://github.com/fibokumo-cmd/steam-partner-integration-lab/actions/workflows/cpp-ci.yml/badge.svg)

A C++17 command-line diagnostic prototype and support documentation demonstrating a structured approach to investigating common game-launch and partner-integration support reports.

## What this demonstrates
- Parsing and validating a configuration file.
- Detecting missing, duplicate, unknown, and malformed configuration values.
- Separating diagnostic logic from the command-line interface.
- Producing severity-labelled support output.
- Testing valid input, invalid input, duplicate keys, and diagnostic outcomes.
- Documenting a reproducible support workflow.

## Project structure
```
.
├── CMakeLists.txt
├── README.md
├── examples/app-config.example.ini
├── src/diagnostics.cpp
├── src/diagnostics.hpp
├── src/main.cpp
├── tests/diagnostics_test.cpp
└── docs/
    ├── support-runbook.md
    └── sample-support-case.md
```

## Scope and limitations
This is an educational diagnostic simulator. It does **not** use the Steamworks SDK, authenticate with Steam, inspect a real Steam client, validate an actual license, or call Valve services. Configuration values are manually supplied examples, not live platform state. It is not an official Valve tool and is not affiliated with Valve.

For genuine integration work, consult the official [Steamworks Documentation](https://partner.steamgames.com/doc/home) and the SDK documentation available to Steamworks partners.

## Build
Requirements: a C++17-compatible compiler and CMake 3.16 or newer.
```bash
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

## Continuous integration

GitHub Actions builds the C++17 project and runs the CTest suite on Ubuntu and Windows for pushes and pull requests targeting `main`. The workflow is defined in [`.github/workflows/cpp-ci.yml`](.github/workflows/cpp-ci.yml). A green badge indicates that the latest workflow run passed; it does not validate the separate Godot project.

## Run
```bash
./build/steam_support_diagnostics --config examples/app-config.example.ini
```
Copy the example file and set `client_running=false` to simulate a reported missing-client condition. These are illustrative inputs; the program does not query any application.

## Configuration format
One `key=value` pair per line. Blank lines and lines beginning with `#` or `;` are ignored.

| Key | Accepted values |
|---|---|
| `client_running` | `true/false`, `yes/no`, `1/0` |
| `app_id` | Digits only |
| `user_context` | `same` or `different` |
| `license_present` | `true/false`, `yes/no`, `1/0` |
| `app_available` | `true/false`, `yes/no`, `1/0` |

All five keys are required. Unknown and duplicate keys are rejected.

## Support workflow
The simulator complements—not replaces—the investigation process in [the support runbook](docs/support-runbook.md). Collect reproducible steps and appropriately redacted evidence before drawing conclusions.

## Author
Alamin Safiyanu · [GitHub @fibokumo-cmd](https://github.com/fibokumo-cmd) · [X @kumo_eth](https://x.com/kumo_eth)

## Game-engine project: Godot 4

The repository also includes a small playable Godot 4 prototype demonstrating engine-side UI events and a replaceable platform-service adapter.

- Project: [godot-demo/README.md](godot-demo/README.md)
- Technical walkthrough: [docs/godot-platform-demo.md](docs/godot-platform-demo.md)

The Godot demo uses a local mock adapter for profile, stat, achievement, and score events. It does not connect to Steamworks or any live platform service. Open `godot-demo/project.godot` with Godot 4.x to run it.


## C++ platform adapter prototype

A second C++17 sample demonstrates an engine-agnostic platform-service boundary using an interface, dependency injection, and a local mock adapter.

- Source and build instructions: [cpp-engine-demo/README.md](cpp-engine-demo/README.md)
- Architecture walkthrough: [docs/cpp-platform-adapter-walkthrough.md](docs/cpp-platform-adapter-walkthrough.md)

The sample exercises a game-session score, a threshold-based achievement event, and leaderboard score submission through the interface. It is a local mock—not a Godot GDExtension, Steamworks SDK integration, or connection to any live platform service.


## Native Godot C++ GDExtension

The repository now includes a native C++ extension project that registers a `PlatformSession` node with Godot, exposes callable methods to GDScript, and emits a signal from native code.

- [GDExtension source and build instructions](godot-cpp-extension/README.md)
- [Technical walkthrough](docs/godot-cpp-extension-walkthrough.md)
- [GDExtension build workflow](.github/workflows/godot-cpp-extension.yml)

This is a real native Godot extension prototype with a local mock platform status. It does not connect to Steamworks or any live platform service. The automated workflow checks compilation and shared-library output; it does not yet perform an in-engine runtime test.


## Native Godot C++ GDExtension

The repository now includes a native C++ extension that registers a `PlatformBridge` class with Godot and exposes it to a small GDScript scene.

- Project and build instructions: [godot-cpp-extension/README.md](godot-cpp-extension/README.md)
- Architecture walkthrough: [docs/godot-cpp-extension-walkthrough.md](docs/godot-cpp-extension-walkthrough.md)

The extension uses the official `godot-cpp` v10.x bindings and targets the Godot 4.3 API baseline. Its platform behavior remains a local mock; it is not a Steamworks integration. The native build runs as a separate GitHub Actions job.


## Native Godot C++ GDExtension prototype

A separate native extension scaffold demonstrates a C++ `Node` registered with Godot's ClassDB, GDScript-to-C++ calls, and native signals back into the engine.

- Source and build instructions: [godot-cpp-extension/README.md](godot-cpp-extension/README.md)
- Architecture walkthrough: [docs/godot-cpp-gdextension-walkthrough.md](docs/godot-cpp-gdextension-walkthrough.md)

This prototype uses local mock events only. It is not a Steamworks integration. The extension requires Godot 4.3 and the matching `godot-cpp` bindings.
