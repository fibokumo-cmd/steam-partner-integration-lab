# Support Case Workflow Prototype

## Objective

This C++ module models a disciplined partner-support workflow: gather enough evidence, isolate the issue, sanitize diagnostic material, and escalate only when the case package is complete.

It is a local educational simulation. It does not connect to Steam, inspect accounts, verify entitlements, collect telemetry, or open support tickets.

## Case lifecycle

1. **Needs information** — one or more required facts are missing.
2. **Investigating** — core reproduction and impact details are present; diagnostic material still needs review and redaction.
3. **Ready to escalate** — the case contains the minimum evidence package and logs are marked as redacted.
4. **Resolved** — the reporter has confirmed the outcome.

The state machine does not infer a root cause. A complete case can be escalated while its root cause remains unknown.

## Required evidence

- Concise symptom summary.
- Numeric application identifier.
- Impact scope: one user, multiple users, all users, or unknown.
- Reproduction steps.
- Expected and actual behavior.
- First observed timestamp and timezone.
- Review of recent releases and configuration changes.
- Confirmation that logs are redacted before sharing.

Never collect passwords, authentication codes, session cookies, API keys, or access tokens. The `logs_redacted` flag is an operator attestation, not an automatic secret scanner.

## Build and test

```bash
cmake -S . -B build -DBUILD_TESTING=ON
cmake --build build --config Release
ctest --test-dir build --output-on-failure
```

## Design notes

- The workflow is deterministic and independent of a user interface.
- Triage rules are unit tested for missing information, investigation, escalation readiness, and resolution.
- The module keeps operational decisions explicit rather than presenting assumptions as platform facts.
- A production service would add durable case storage, access controls, audit history, role-based escalation, and integration with authorized support systems.
