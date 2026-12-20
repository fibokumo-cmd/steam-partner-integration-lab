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

### 4. Audit events are not tamper-evident

**Severity:** Medium

The API exposes audit events to admins but does not provide database-level append-only enforcement, independent retention controls or tamper-evident export. The application database role can write to the audit table.

**Required design:** Separate audit-writing permissions from routine application permissions where feasible, restrict update/delete rights, define retention and export policy, and forward events to an independently controlled log destination. Preserve the existing transaction coupling between case mutations and audit inserts.

### 5. Migration startup is not serialized across replicas

**Severity:** Medium

Migration discovery and the check-then-apply sequence are not protected by a PostgreSQL advisory lock. Two API instances starting together on a database with a pending migration can both observe it as unapplied; one may then fail on the migration insert or DDL race.

**Required design:** Serialize migration execution with a PostgreSQL advisory lock (or run migrations as a separate deployment step) and test concurrent startup against a fresh database.

### 6. Backup and restore readiness is operational, not demonstrated

**Severity:** High before real data

Repository configuration does not prove that managed database backups are enabled, retained appropriately or restorable. A backup policy without a successful restore drill is insufficient.

**Required design:** Configure managed backups, define recovery-point and recovery-time objectives, and perform documented restore drills before storing any real operational data.

### 7. Dashboard Content Security Policy is absent

**Severity:** Medium

The Vercel response-header configuration sets several useful headers but does not define a Content Security Policy. The dashboard escapes dynamic case content before inserting it into HTML, which is positive, but CSP remains a useful defense-in-depth control.

**Required design:** Add and test a CSP compatible with the dashboard's inline style block and configurable API origin. Prefer moving inline styles to a stylesheet if that enables a stricter policy. Do not add a policy that accidentally blocks the configured API or weakens script restrictions without documenting why.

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

1. Keep the current correctness fixes isolated in the open pull request and confirm CI.
2. Decide whether the support desk is permanently single-tenant; if not, design and test tenant isolation before exposing it to multiple organizations.
3. Move real-user authentication to a managed identity provider before handling partner information.
4. Fix proxy-aware throttling and serialize database migrations.
5. Establish audit protection, backups and restore drills.
6. Add a tested CSP and complete deployment security review.
7. Validate the Steamworks adapter with the official SDK and test App ID.
