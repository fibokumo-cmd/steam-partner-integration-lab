# Deployment and persistent storage

## Local container deployment

Requirements: Docker Engine and Docker Compose plugin.

Set secrets in your shell (do not put real credentials in source control):

```bash
export POSTGRES_PASSWORD='use-a-long-random-url-safe-database-secret'
export SUPPORT_ADMIN_EMAIL='admin@example.test'
export SUPPORT_ADMIN_PASSWORD='use-a-different-long-random-secret'
# Keep POSTGRES_PASSWORD URL-safe because Compose embeds it in DATABASE_URL.
docker compose up --build
```

The API is bound to `127.0.0.1:8787`; it is not published to the public network by this Compose file. Check health:

```bash
curl http://127.0.0.1:8787/health
```

Expected storage field: `postgresql`. The first successful start creates the `support_cases` table automatically. PostgreSQL data is stored in the named Docker volume `support_pg_data`.

Stop services with `docker compose down`. This preserves the named volume. To remove all local demo data intentionally, use `docker compose down --volumes`.

## Connecting a separately hosted dashboard

The browser dashboard needs an API URL reachable from the browser. Do not set it to the container-only hostname. Configure the exact dashboard origin in `ALLOWED_ORIGIN`, serve both components over HTTPS, and configure the dashboard API URL to the public API origin. Do not expose the API directly without a TLS-terminating reverse proxy, rate limiting, monitoring and a security review.

## Persistence implementation

When `DATABASE_URL` is configured, PostgreSQL is the source of truth for case reads, creates, updates and deletes. Each request reads current case data from PostgreSQL; mutations target only the affected row, rather than rewriting a process-local snapshot. This avoids stale in-memory case collections overwriting changes made by another API instance. Otherwise, the API uses the local JSON file for the original single-process demo. Database schema migrations run before the API starts serving requests.

## Security and operational caveats

This is still a portfolio prototype, not production-ready. With PostgreSQL configured, audit events, sessions and login-attempt counters are stored in the database; case mutations and their audit events are committed in the same transaction. The local JSON fallback keeps audit history, sessions and throttling in process memory and is intended only for a single-process demo. Password hashes are derived at process startup from environment-provided passwords; there is no persistent user directory, MFA, identity federation, password rotation workflow or account recovery. Configured users are loaded from environment variables at startup, and the database connection string must be managed as a secret. Before production use, add restricted append-only audit permissions/retention, tenant-scoped authorization, a managed identity lifecycle and operational controls. Case updates use optimistic concurrency checks: clients must send the case's current `updatedAt` value in the `If-Match` header. Stale versions receive HTTP 409, and requests without a version precondition receive HTTP 428.

Before any real deployment: use a managed identity provider, TLS, least-privilege database credentials, durable append-only audit events, tenant-scoped authorization, migrations, backups, restore drills, structured monitoring, dependency scanning, security headers/CSP, and independent penetration testing. Do not use actual partner data or secrets in this project.


## Authentication state

With PostgreSQL configured, opaque bearer-session token hashes are stored in `support_sessions`; raw tokens are never persisted. Session expiry is refreshed on authenticated requests and logout revokes the database record. This allows a session issued by one API instance to be used by another instance and to survive an API process restart.

Login-attempt counters are stored in `login_rate_limits` and updated atomically in PostgreSQL, so instances share the same per-remote-address limit. Without PostgreSQL, sessions and throttling remain process-local and are suitable only for a single-process demonstration.

Configured user identities and password hashes are still loaded from environment variables at startup. This is not a full identity lifecycle: there is no user invitation, password reset, MFA, account suspension workflow or immediate role-change propagation. Do not use shared or real partner accounts.

When deployed behind a reverse proxy, verify how client IP addresses are supplied before relying on IP-based throttling. The API intentionally does not trust arbitrary forwarded-IP headers. A deployment-specific trusted-proxy policy must be designed and tested before production exposure.


## Audit integrity and sensitive-data controls

PostgreSQL-backed case creation, updates and deletion now write the corresponding audit event in the same database transaction. If either the case mutation or audit insert fails, the transaction rolls back, preventing an unaudited case change from being committed. The local JSON demonstration mode still uses best-effort in-memory audit history and is not suitable for multi-instance or production use.

Case text fields are checked for common credential patterns (private-key headers, common API/access-token labels, bearer tokens and selected provider token prefixes). Matching submissions are rejected with a validation error instead of being stored. This is a heuristic guardrail, not a complete secret scanner: it can miss unfamiliar formats and may flag benign text. Users must still redact diagnostic material before submission, and production deployments should add a dedicated secret-scanning/redaction layer before persistence and before any export.

The `logsRedacted` field remains a user-declared workflow flag; it does not prove that attached or pasted logs have been inspected. The current API does not accept file attachments. Do not submit real credentials, private partner data, personal information or confidential Valve material to this demonstration.


## Concurrent update protection

Case editing and status changes send the version they originally read using `If-Match`. The API applies an update only when the stored `updatedAt` still matches that version. A concurrent change causes HTTP `409 Conflict`, allowing the client to refresh rather than silently overwrite newer work. An update without `If-Match` is rejected with HTTP `428 Precondition Required`. This protects the database-backed API across multiple instances; the local JSON mode remains a single-process demonstration only.


## Configured account disable and role consistency

Set `SUPPORT_DISABLED_EMAILS` to a comma-separated list of configured email addresses to disable those accounts at API startup. Disabled accounts are excluded from password authentication; with PostgreSQL-backed sessions, an existing session for a disabled account is rejected and revoked on its next authenticated request. Remove an address from the list and restart the API to re-enable it. At least one enabled admin account must remain configured. Each configured role must use a unique email address; the API fails startup rather than silently allowing a later role entry to overwrite an earlier one.

Roles remain fixed by the dedicated environment-variable slots (`SUPPORT_ADMIN_*`, `SUPPORT_AGENT_*`, `SUPPORT_VIEWER_*`); request payloads cannot assign roles. This is a lightweight operational disable switch, not a full user directory or immediate central identity-provider revocation. Environment changes require a restart and should be managed through the deployment secret/configuration system.


## Dependency audit and software bill of materials

The GitHub Actions workflow `.github/workflows/dependency-security.yml` audits the support API's production dependency tree for high- and critical-severity advisories on relevant pushes and pull requests, and on a weekly schedule. It generates a CycloneDX JSON software bill of materials (SBOM) and retains it as a workflow artifact for 30 days. The workflow resolves the declared semver ranges into a temporary lockfile for each run; it does not currently commit a lockfile, so exact dependency resolution can change between runs. For a release-grade build, commit and review a lockfile and install with `npm ci` from that reviewed lockfile.


## Compose deployment boundaries

The repository-root `compose.yaml` starts PostgreSQL and the API, waits for PostgreSQL health before starting the API, and defines health checks for both services. The API port is bound to host loopback only (`127.0.0.1:8787`); PostgreSQL has no published host port. This is a local/staging foundation, not a public production ingress. For remote staging, place the API behind a TLS-terminating proxy or managed platform ingress, restrict network access, set the exact `ALLOWED_ORIGIN`, and use platform-managed secrets. Do not change the Compose port binding to `0.0.0.0` for convenience.

The Compose database password is interpolated into a PostgreSQL connection URL. Use a URL-safe random value for this local Compose setup; if using a password containing reserved URL characters, percent-encode it in the connection URL or supply a separately constructed secret URL. Keep all secrets out of committed files.

## Release reproducibility status

A committed `package-lock.json` is not yet present. The current Docker build installs the declared production dependency range at image-build time, and the dependency workflow generates a temporary lockfile for each run. These checks detect known advisories but do not yet provide bit-for-bit reproducible dependency resolution. Before tagging a release or deploying a public staging instance, generate and review a lockfile using Node.js 22/npm in a network-enabled development environment, commit it, then change the Docker build to use `npm ci --omit=dev`. Do not claim a reproducible image until that lockfile is committed and CI builds from it.

## Staging acceptance checks

1. Confirm both containers report healthy and `GET /health` returns `storage: postgresql`.
2. Verify the API is reachable only through the intended private ingress; PostgreSQL must remain private.
3. Verify admin, agent and viewer permissions with synthetic accounts, including disabled-account rejection.
4. Create, update, resolve and delete a synthetic case; confirm stale updates return `409` and missing `If-Match` returns `428`.
5. Restart the API and confirm synthetic case data and PostgreSQL-backed sessions behave as expected.
6. Verify backups are enabled and complete a restore drill before using any important data.
7. Keep real partner information, personal data and credentials out of this portfolio environment.
