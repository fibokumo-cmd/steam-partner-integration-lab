# Deployment and persistent storage

## Deployment architecture

The controlled staging target is:

- **Dashboard:** Vercel static deployment from the `dashboard/` directory.
- **API:** Render Docker web service, built from `support-api/Dockerfile`.
- **Database:** Render-managed PostgreSQL, private to the Render service network.
- **Source and CI:** GitHub; Render is configured to deploy after checks pass.

The repository includes [`render.yaml`](../render.yaml) as an optional Render Blueprint and [`dashboard/vercel.json`](../dashboard/vercel.json) for static-site response headers. These files prepare the configuration; they do not create services or deploy the project.

Before applying a Blueprint, review the current resource plans and estimated charges in Render. The database and web service may incur charges depending on the plans selected. Do not approve paid resources without reviewing the cost first. The Blueprint selects Frankfurt for the API and database; Render documents that a service's region cannot be changed after creation.

## Render staging setup

1. Connect the GitHub repository to Render and select the repository-root `render.yaml` Blueprint.
2. Review the proposed PostgreSQL and web-service plans and pricing before applying it.
3. When prompted, set `SUPPORT_ADMIN_EMAIL` and a unique, long random `SUPPORT_ADMIN_PASSWORD`.
4. Apply the Blueprint. The database is configured with an empty external IP allow-list, so it is intended for private service-to-database connectivity.
5. After Render assigns the API hostname, copy its HTTPS origin for the dashboard's API URL.
6. Do not add real accounts, partner information, personal data, credentials, or confidential material.

The API binds to `0.0.0.0`. The Blueprint sets `PORT=8787` to match the container's configured port. Render checks `GET /health`; confirm the response reports `storage: postgresql` before proceeding.

## Vercel dashboard setup

1. Import the same GitHub repository into Vercel.
2. Set the project Root Directory to `dashboard`.
3. Use the **Other** framework preset. No build command or install command is required; the dashboard is static HTML, CSS and JavaScript.
4. Deploy the project and copy its HTTPS origin (for example, the assigned Vercel domain).
5. In Render, set `ALLOWED_ORIGIN` to that exact origin, with no trailing slash, then redeploy the API.
6. Open the dashboard and enter the Render API HTTPS origin in the **API base URL** field on the sign-in screen.

The browser sends authenticated API requests from the Vercel origin. The API's exact-origin CORS setting allows that browser origin; CORS is not authentication and does not prevent non-browser clients from reaching the public API. Keep authentication enabled and use synthetic demo data only.

## Local container deployment

Requirements: Docker Engine and Docker Compose plugin.

Set secrets in your shell (do not put real credentials in source control):

```bash
export POSTGRES_PASSWORD='use-a-long-random-url-safe-database-secret'
export SUPPORT_ADMIN_EMAIL='admin@example.test'
export SUPPORT_ADMIN_PASSWORD='use-a-different-long-random-secret'
docker compose up --build
```

The API is bound to `127.0.0.1:8787`; it is not published to the public network by this Compose file. Check health:

```bash
curl http://127.0.0.1:8787/health
```

Expected storage field: `postgresql`. PostgreSQL data is stored in the named Docker volume `support_pg_data`.

Stop services with `docker compose down`. This preserves the named volume. To remove all local demo data intentionally, use `docker compose down --volumes`.

## Persistence implementation

When `DATABASE_URL` is configured, PostgreSQL is the source of truth for case reads, creates, updates and deletes. Each request reads current case data from PostgreSQL; mutations target only the affected row, rather than rewriting a process-local snapshot. This avoids stale in-memory case collections overwriting changes made by another API instance. Otherwise, the API uses the local JSON file for the original single-process demo. Database schema migrations run before the API starts serving requests.

## Security and operational caveats

This is still a portfolio prototype, not production-ready. With PostgreSQL configured, audit events, sessions and login-attempt counters are stored in the database; case mutations and their audit events are committed in the same transaction. The local JSON fallback keeps audit history, sessions and throttling in process memory and is intended only for a single-process demo. Password hashes are derived at process startup from environment-provided passwords; there is no persistent user directory, MFA, identity federation, password rotation workflow or account recovery. Configured users are loaded from environment variables at startup, and the database connection string must be managed as a secret. Before production use, add restricted append-only audit permissions/retention, tenant-scoped authorization, a managed identity lifecycle and operational controls. Case updates use optimistic concurrency checks: clients must send the case's current `updatedAt` value in the `If-Match` header. Stale versions receive HTTP 409, and requests without a version precondition receive HTTP 428.

Before any real deployment: use a managed identity provider, TLS, least-privilege database credentials, independently retained audit events, tenant-scoped authorization, verified managed backups, restore drills, structured monitoring, dependency scanning, security headers/CSP, and independent penetration testing. The repository's backup and restore procedure is documented in [`docs/backup-restore-runbook.md`](../docs/backup-restore-runbook.md); it is a checklist, not evidence that backups are enabled or that a restore has passed. Do not use actual partner data or secrets in this project.

## Authentication state

With PostgreSQL configured, opaque bearer-session token hashes are stored in `support_sessions`; raw tokens are never persisted. Session expiry is refreshed on authenticated requests and logout revokes the database record. This allows a session issued by one API instance to be used by another instance and to survive an API process restart.

Login-attempt counters are stored in `login_rate_limits` and updated atomically in PostgreSQL, so instances share the same per-remote-address limit. Without PostgreSQL, sessions and throttling remain process-local and are suitable only for a single-process demonstration.

Configured user identities and password hashes are still loaded from environment variables at startup. This is not a full identity lifecycle: there is no user invitation, password reset, MFA, account suspension workflow or immediate role-change propagation. Do not use shared or real partner accounts.

When deployed behind a reverse proxy, verify how client IP addresses are supplied before relying on IP-based throttling. The API intentionally does not trust arbitrary forwarded-IP headers. A deployment-specific trusted-proxy policy must be designed and tested before production exposure.

## Audit integrity and sensitive-data controls

PostgreSQL-backed case creation, updates and deletion write the corresponding audit event in the same database transaction. If either the case mutation or audit insert fails, the transaction rolls back, preventing an unaudited case change from being committed. Migration `003_audit_events_append_only.sql` adds database triggers that reject ordinary `UPDATE`, `DELETE` and `TRUNCATE` operations on `audit_events`; the PostgreSQL integration test verifies all three are rejected and the original event remains. This is a guardrail against routine application-level mutation, not tamper-proof logging: a database owner or sufficiently privileged administrator can alter the schema, disable/drop triggers or restore a different database. Use a separately controlled log destination and retention policy for stronger integrity. The local JSON demonstration mode still uses best-effort in-memory audit history and is not suitable for multi-instance or production use.

Case text fields are checked for common credential patterns (private-key headers, common API/access-token labels, bearer tokens and selected provider token prefixes). Matching submissions are rejected with a validation error instead of being stored. This is a heuristic guardrail, not a complete secret scanner: it can miss unfamiliar formats and may flag benign text. Users must still redact diagnostic material before submission, and production deployments should add a dedicated secret-scanning/redaction layer before persistence and before any export.

The `logsRedacted` field remains a user-declared workflow flag; it does not prove that attached or pasted logs have been inspected. The current API does not accept file attachments. Do not submit real credentials, private partner data, personal information or confidential Valve material.

## Migration concurrency

PostgreSQL schema migration startup is serialized with a session-level advisory lock held by one checked-out database connection for the full migration sequence. This prevents multiple API replicas from simultaneously applying the same pending migration. The PostgreSQL integration workflow starts two API instances against the same fresh database to exercise concurrent startup. Migrations remain transactional; if a migration fails, its transaction is rolled back and the lock is released when the connection is returned. Migration `003_audit_events_append_only.sql` adds triggers that reject updates, deletes and truncation of audit events through ordinary SQL statements. These triggers do not protect against a database owner or administrator who can change the schema or restore another database.

## Dashboard Content Security Policy

The Vercel dashboard response headers include a Content Security Policy that defaults resources to the same origin, restricts scripts to same-origin files, disables plug-in objects and prevents framing. Inline styles remain allowed because the current dashboard includes an inline style block. API connections allow HTTPS endpoints because the dashboard's API origin is configured by the operator, plus loopback HTTP for local development. Review this policy whenever dashboard resource loading changes; do not add broad script allowances to work around a deployment error.

## Concurrent update protection

Case editing and status changes send the version they originally read using `If-Match`. The API applies an update only when the stored `updatedAt` still matches that version. A concurrent change causes HTTP `409 Conflict`, allowing the client to refresh rather than silently overwrite newer work. An update without `If-Match` is rejected with HTTP `428 Precondition Required`. This protects the database-backed API across multiple instances; the local JSON mode remains a single-process demonstration only.

## Configured account disable and role consistency

Set `SUPPORT_DISABLED_EMAILS` to a comma-separated list of configured email addresses to disable those accounts at API startup. Disabled accounts are excluded from password authentication; with PostgreSQL-backed sessions, an existing session for a disabled account is rejected and revoked on its next authenticated request. Remove an address from the list and restart the API to re-enable it. At least one enabled admin account must remain configured. Each configured role must use a unique email address; the API fails startup rather than silently allowing a later role entry to overwrite an earlier one.

Roles remain fixed by the dedicated environment-variable slots (`SUPPORT_ADMIN_*`, `SUPPORT_AGENT_*`, `SUPPORT_VIEWER_*`); request payloads cannot assign roles. This is a lightweight operational disable switch, not a full user directory or immediate central identity-provider revocation. Environment changes require a restart and should be managed through the deployment secret/configuration system.

## Dependency audit and software bill of materials

The GitHub Actions workflow `.github/workflows/dependency-security.yml` audits the support API's production dependency tree for high- and critical-severity advisories on relevant pushes and pull requests, and on a weekly schedule. It generates a CycloneDX JSON software bill of materials (SBOM) and retains it as a workflow artifact for 30 days. The support API commits `package-lock.json`; Docker builds install the exact reviewed dependency tree with `npm ci --omit=dev`.

## Compose deployment boundaries

The repository-root `compose.yaml` starts PostgreSQL and the API, waits for PostgreSQL health before starting the API, and defines health checks for both services. The API port is bound to host loopback only (`127.0.0.1:8787`); PostgreSQL has no published host port. This is a local/staging foundation, not a public production ingress. For remote staging, use platform-managed TLS ingress, restrict database network access, set the exact `ALLOWED_ORIGIN`, and use platform-managed secrets. Do not change the Compose port binding to `0.0.0.0` for convenience.

The Compose database password is interpolated into a PostgreSQL connection URL. Use a URL-safe random value for this local Compose setup; if using a password containing reserved URL characters, percent-encode it in the connection URL or supply a separately constructed secret URL. Keep all secrets out of committed files.

## Release reproducibility status

`support-api/package-lock.json` is committed with lockfile version 3 and was generated and validated in the Node.js 22 GitHub Actions environment. The Dockerfile uses `npm ci --omit=dev --ignore-scripts`, so dependency resolution is pinned to the committed lockfile. CI validates clean installs and container builds whenever the manifest or lockfile changes.

## Staging acceptance checks

1. Confirm the Render service is healthy and `GET /health` returns `storage: postgresql`.
2. Verify PostgreSQL is private and the API is reachable only over its intended HTTPS endpoint.
3. Verify admin permissions using a synthetic account; test disabled-account rejection if configured.
4. Create, update, resolve and delete a synthetic case; confirm stale updates return `409` and missing `If-Match` returns `428`.
5. Restart/redeploy the API and confirm synthetic case data and PostgreSQL-backed sessions behave as expected.
6. Verify database backups are enabled and complete a restore drill before storing anything important.
7. Confirm the dashboard origin exactly matches `ALLOWED_ORIGIN` and browser login/API calls succeed.
8. Keep real partner information, personal data and credentials out of this portfolio environment.
