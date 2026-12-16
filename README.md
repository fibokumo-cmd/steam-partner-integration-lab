# Steam Partner Integration Lab

![C++ diagnostics build and tests](https://github.com/fibokumo-cmd/steam-partner-integration-lab/actions/workflows/cpp-ci.yml/badge.svg)
![Godot C++ GDExtension build](https://github.com/fibokumo-cmd/steam-partner-integration-lab/actions/workflows/godot-cpp-extension.yml/badge.svg)

A technical portfolio project demonstrating C++ diagnostics, support workflows, platform-adapter architecture, and Godot game-engine prototyping.

## Portfolio components

### 1. C++ support diagnostics

- Parse and validate a configuration file.
- Detect missing, duplicate, unknown, and malformed values.
- Separate diagnostic logic from the command-line interface.
- Produce severity-labelled support output.
- Test valid and invalid inputs with CTest.

Build:

```bash
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

### 2. C++ platform adapter prototype

The `cpp-engine-demo/` project demonstrates an SDK-agnostic platform-service interface, explicit initialization/callback/shutdown lifecycle, typed operation results, user availability checks, and a local mock implementation for achievements and leaderboard submissions.

- [Source and build instructions](cpp-engine-demo/README.md)
- [Architecture walkthrough](docs/cpp-platform-adapter-walkthrough.md)
- [Steamworks integration specification](docs/steamworks-integration-spec.md)
- [Optional Steamworks adapter implementation and setup](cpp-engine-demo/STEAMWORKS_INTEGRATION.md)
- [Asynchronous integration test harness](cpp-engine-demo/docs/async-integration-test-harness.md)
- [Selectable platform backend architecture](cpp-engine-demo/docs/backend-selection.md)
- [Native adapter header](cpp-engine-demo/include/steamworks_platform_service.hpp)
- [Native adapter implementation](cpp-engine-demo/src/steamworks_platform_service.cpp)
- [SDK smoke executable](cpp-engine-demo/src/steamworks_smoke.cpp)

### 3. Godot 4 game-engine demo

The `godot-demo/` project contains a small playable GDScript prototype demonstrating engine-side UI events and a replaceable mock platform adapter.

- [Godot project guide](godot-demo/README.md)
- [Godot platform demo walkthrough](docs/godot-platform-demo.md)

### 4. Native C++ Godot GDExtension

The `godot-cpp-extension/` project registers a native C++ `PlatformSession` node with Godot, exposes methods to GDScript, and emits an achievement signal from native code.

- [Extension source and build instructions](godot-cpp-extension/README.md)
- [Technical walkthrough](docs/godot-cpp-gdextension-walkthrough.md)
- [Playable Signal Sprint game guide](godot-cpp-extension/docs/playable-game-demo.md)
- [Playable game scene](godot-cpp-extension/project/game.tscn)
- [Automated Linux build workflow](.github/workflows/godot-cpp-extension.yml)

The extension uses the official `godot-cpp` v10.0.0 stable bindings and targets the Godot 4.3 API baseline. GitHub Actions compiles the native library, imports the project in Godot 4.3 headless, verifies native class registration and behavior, and uploads the compiled library. The complete Linux runtime smoke test passed in [workflow run #18](https://github.com/fibokumo-cmd/steam-partner-integration-lab/actions/runs/49137131112).

## Partner-support workflow prototype

A separate C++ case-triage module models evidence collection and escalation readiness. It tracks impact, reproduction details, timestamps, recent changes, and log-redaction attestation without claiming to verify live platform state.

- [Workflow architecture and build guide](docs/support-case-workflow.md)
- [Fictional example case](examples/support-case.example.md)
- [Support runbook](docs/support-runbook.md)
- [Sample support case](docs/sample-support-case.md)

## Partner Support Desk dashboard

An API-connected browser dashboard provides login, role-aware case actions, queue refresh, search, status filtering and JSON export.

- [Open dashboard source](dashboard/index.html)
- [Dashboard documentation](docs/partner-support-dashboard.md)

The dashboard calls the reference Node.js API. Its bearer token stays in browser memory and is cleared on sign-out or page reload. The API can use PostgreSQL or a local JSON fallback for a single-process demo. The browser does not call the C++ library.

## Partner Support API

The `support-api/` directory contains a Node.js reference backend with environment-configured admin/agent/viewer accounts, password hashing, bearer sessions, server-side case validation, role checks, audit events, login throttling, and optimistic concurrency checks.

- [API source](support-api/server.mjs)
- [Setup, endpoints, role matrix and security limitations](support-api/README.md)
- [Environment template](support-api/.env.example)

The API powers the browser dashboard as an educational reference. It is not connected to Steam or Valve services and is not production-ready.

## Persistent support API and container deployment

When `DATABASE_URL` is configured, PostgreSQL is the source of truth for case data, audit events, sessions, and login-attempt counters. Numbered SQL migrations create the schema. Case mutations and corresponding audit events are committed transactionally. A non-root Node.js container and a root-level Docker Compose stack are included.

- [Container deployment and staging acceptance guide](support-api/DEPLOYMENT.md)
- [Render staging Blueprint](render.yaml)
- [Vercel static-site headers](dashboard/vercel.json)
- [Canonical Docker Compose stack](compose.yaml)
- [API package manifest and committed lockfile](support-api/package.json)

The Compose API port binds to host loopback only, and PostgreSQL has no published host port. This is a local/staging foundation, not a public production deployment. The API still lacks tenant isolation, a managed identity lifecycle, automated backup/restore operations, and independent security review. Do not use real partner data or expose it publicly.

## Continuous integration and dependency security

GitHub Actions builds and tests the C++ projects on Ubuntu and Windows, validates the dashboard and support API, runs PostgreSQL persistence integration tests, validates the Compose configuration, and builds the API container. A separate dependency workflow runs a production dependency audit and publishes a CycloneDX SBOM artifact.

## Scope and limitations

These are educational prototypes, not official Valve tools and not affiliated with Valve. None of the projects use Steamworks, authenticate Steam users, inspect real Steam client state, validate ownership, unlock live achievements, submit live leaderboard scores, or contact Valve services.

A genuine Steamworks integration would require appropriate partner access, the official SDK, platform-specific implementation, and testing in an authorized environment.

## Author

Alamin Safiyanu · [GitHub @fibokumo-cmd](https://github.com/fibokumo-cmd) · [X @kumo_eth](https://x.com/kumo_eth)
