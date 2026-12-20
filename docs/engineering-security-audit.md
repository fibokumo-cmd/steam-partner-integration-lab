# Engineering and Security Review

**Review date:** 2026-12-20  
**Reviewed baseline:** `main` at `530900745e9c0b13cff681ca5f736a5b5a6ee06f`  
**Remediation branch:** `audit/security-correctness-fixes`  
**Status:** Static review; not a penetration test or production certification.

## Executive assessment

The repository is a coherent portfolio prototype with a modular C++ platform adapter, a support API, a browser dashboard, PostgreSQL persistence, container configuration and CI. The current design is suitable for a controlled, single-organization demonstration using synthetic data. It is **not production-ready for confidential partner data or a multi-organization service**.

No direct-to-`main` changes were made during this review. Confirmed correctness fixes are proposed in the remediation pull request.

## Confirmed defects addressed in the remediation PR

| Finding | Severity | Evidence | Remediation |
| --- | --- | --- | --- |
| Editing a resolved case silently reopened it | Medium | Dashboard `formData()` always set `resolved = false` | Ordinary edits now preserve the current case state; the explicit status action remains responsible for changing it. |
| Non-object JSON bodies could produce an internal error | Low | `body()` returned parsed JSON without checking its root type; `safeCase(null)` then throws a TypeError | The parser now rejects null, arrays and scalar JSON values with HTTP 400. |

Regression checks were added for both behaviors. CI results are pending in the pull request at the time of this report.

## Security and production-readiness findings

### 1. No tenant boundary — release blocker for multi-organization use

**Severity:** High, conditional on multi-tenant deployment

Cases have no organization/tenant identifier, and authenticated users share the same case-list endpoint. Role checks distinguish admin, agent and viewer, but do not isolate organizations. If accounts belonging to different companies are configured against one API/database, users can read one another's cases.

**Required design:** Introduce an organization identity on users, cases and audit events; scope every read, update and delete query by the authenticated tenant; enforce tenant membership in authorization; add database constraints and cross-tenant negative tests. Do not treat a dashboard filter as an access-control boundary.

For a single-organization demo, document the single-tenant assumption and do not provision accounts for unrelated organizations.

### 2. Environment-configured identities are not a complete identity system

**Severity:** High before real partner use

The API loads a small fixed set of accounts from environment variables at process startup. It has password hashing, opaque bearer sessions, session expiry, logout revocation and a login throttle, but no user invitation/lifecycle, password recovery, MFA, identity federation or immediate centralized role-change propagation.

**Required design:** Use a managed identity provider with MFA and account lifecycle controls. Keep the current environment-based identities limited to synthetic staging demonstrations.

### 3. Reverse-proxy client IP handling needs deployment verification

**Severity:** Medium

Login throttling keys on `req.socket.remoteAddress`. The code intentionally does not trust forwarded-IP headers, which avoids accepting spoofed client-supplied values. Behind a reverse proxy, however, the socket address may identify the proxy rather than the original client; the current limit could therefore be shared across users.

**Required design:** Confirm the actual ingress behavior for the deployed service. If client-IP throttling is required, configure a narrowly scoped trusted-proxy policy for the known proxy topology and test spoofed forwarding headers. Do not blindly trust arbitrary `X-Forwarded-For` values.

### 4. Audit events have application-level append-only guardrails, but no independent retention

**Severity:** Medium

Migration `003_audit_events_append_only.sql` installs PostgreSQL triggers that reject ordinary `UPDATE`, `DELETE` and `TRUNCATE` statements against `audit_events`. Integration tests verify those operations are rejected and an existing event remains. Case mutations and audit inserts remain transactionally coupled. These triggers are not tamper-proof: a database owner or sufficiently privileged administrator can alter the schema, disable/drop triggers or restore a different database. There is still no independently controlled log destination or verified retention policy.

**Required design:** Use a restricted application database role that cannot own or alter the audit table where feasible, define retention/export policy, and forward events to an independently controlled log destination. Preserve transaction coupling between case mutations and audit inserts.

### 5. Migration startup is serialized across replicas

**Status:** Remediated in the Phase 2 change merged to `main`.

A PostgreSQL session-level advisory lock is held by one checked-out connection for the full migration sequence. CI starts two API instances concurrently against the same fresh database to exercise the startup race. The migration remains transactional.

### 6. Backup and restore readiness is operational, not demonstrated

**Severity:** High before real data

The repository now includes `docs/backup-restore-runbook.md`, which defines pre-flight checks, a logical-backup fallback, isolated restore steps and an evidence record. It does not configure provider backups, prove that backups are enabled or establish that a restore has succeeded. A backup policy without a successful restore drill is insufficient.

**Required design:** Verify the selected provider plan's backup capability and retention, define recovery-point and recovery-time objectives, and complete documented isolated restore drills before storing any real operational data.

### 7. Dashboard Content Security Policy is configured

**Status:** Remediated in the Phase 2 change merged to `main`.

The Vercel response-header configuration now includes a CSP restricting scripts to same-origin files, disabling plug-in objects and preventing framing. Inline styles remain allowed to support the current dashboard, and HTTPS API connections are allowed for the operator-configured API origin. Automated validation checks key directives. Review the policy whenever dashboard resources change.

### 8. Local JSON mode is single-process only

**Severity:** Medium, deployment constraint

The JSON fallback stores sessions and login counters in process memory and writes case state to a local file. It is not suitable for multiple API instances or ephemeral container storage.

**Required design:** Keep PostgreSQL mandatory in hosted staging/production and verify `/health` reports `postgresql`. Treat local JSON mode as a developer-only option.

### 9. Steamworks adapter has not been verified against the official SDK/runtime

**Severity:** Verification gap

The optional adapter is separated from the mock implementation, which is a good design choice. The repository's normal CI does not establish compatibility with a licensed Steamworks SDK, a real Steam client, a configured App ID or a published partner-side achievement/leaderboard setup.

The adapter calls `SteamAPI_Init` directly. Steam's documentation describes `SteamAPI_RestartAppIfNecessary` as optional but highly recommended when an executable may be launched outside Steam. Whether this belongs in this adapter or its host executable depends on the intended launch contract.

**Required validation:** Build against the current official SDK, test initialization and shutdown, verify callback pumping, exercise achievement storage and leaderboard upload with a test App ID, and document the launch contract. Do not claim live Steamworks integration until these checks pass.

## Positive controls observed

- Passwords are hashed with scrypt and per-user salts.
- Session tokens are opaque random values; PostgreSQL stores token hashes rather than raw tokens.
- Authenticated sessions expire and can be revoked.
- Login attempts are throttled.
- Case updates use optimistic concurrency via `If-Match`.
- PostgreSQL case mutations and their audit inserts are transactionally coupled.
- Case text validation rejects several common credential patterns.
- Dashboard case content is escaped before HTML insertion.
- CORS allows only the configured exact origin; CORS is not treated as authentication.
- The repository includes cross-platform C++ CI, API tests, PostgreSQL integration checks, dependency auditing and an SBOM workflow.

## Scope and limitations

This was a source/configuration review of the repository tree and selected implementation paths. It did not include a live deployment assessment, authenticated penetration test, database privilege inspection, secrets scanning of external deployment settings, restore drill, licensed Steamworks SDK build or Steam-client runtime test. Passing GitHub Actions does not replace those checks.

## Recommended remediation order

1. Keep the support desk explicitly single-tenant; if that changes, design and test tenant isolation before exposing it to multiple organizations.
2. Move real-user authentication to a managed identity provider before handling partner information.
3. Verify proxy-aware throttling against the actual ingress topology.
4. Configure and verify managed backups, then complete and record isolated restore drills.
5. Forward audit events to an independently controlled destination with defined retention; the database triggers are not tamper-proof.
6. Validate the Steamworks adapter with the official SDK and test App ID.
