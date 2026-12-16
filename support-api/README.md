# Partner Support API

A Node.js reference backend for the Partner Support Desk portfolio prototype. It uses PostgreSQL when `DATABASE_URL` is configured and retains a local JSON fallback for single-process development.

## Requirements

- Node.js 22 or later.
- PostgreSQL for multi-instance persistence and shared authentication state.
- Environment variables for at least one enabled administrator account.

## Configure and run locally

Copy the values from `.env.example` into your shell or hosting environment. Never commit real credentials.

Example (bash):

```bash
export SUPPORT_ADMIN_EMAIL="admin@example.test"
export SUPPORT_ADMIN_PASSWORD="replace-with-a-long-random-secret"
node server.mjs
```

Optional agent and viewer accounts use `SUPPORT_AGENT_EMAIL` / `SUPPORT_AGENT_PASSWORD` and `SUPPORT_VIEWER_EMAIL` / `SUPPORT_VIEWER_PASSWORD`. Passwords must meet the API's minimum length requirement. There is no public registration endpoint.

The server binds to loopback by default. Set `HOST`, `PORT`, `DATA_DIR`, and `DATABASE_URL` only with an understanding of the deployment implications. For PostgreSQL-backed operation, apply the numbered migrations before serving requests; the API performs its configured startup migration step.

Install the exact dependency tree with:

```bash
npm ci
npm test
npm start
```

## Role matrix

| Action | Viewer | Agent | Admin |
|---|---:|---:|---:|
| Read cases | Yes | Yes | Yes |
| Create cases | No | Yes | Yes |
| Update cases | No | Yes | Yes |
| Delete cases | No | No | Yes |
| Read audit events | No | No | Yes |

Roles are assigned through dedicated environment-variable slots. Duplicate configured email addresses cause startup failure. Accounts can be disabled with the comma-separated `SUPPORT_DISABLED_EMAILS` setting.

## API

- `GET /health` — health and storage-mode check.
- `POST /api/login` — accepts JSON `{ "email": "...", "password": "..." }` and returns a bearer token.
- `POST /api/logout` — revoke the current session.
- `GET /api/me` — current account and role.
- `GET /api/cases` — list cases and derived triage state.
- `POST /api/cases` — create a case (agent/admin).
- `PUT /api/cases/:uuid` — update a case (agent/admin); requires the current version in `If-Match`.
- `DELETE /api/cases/:uuid` — delete a case (admin).
- `GET /api/audit` — read audit events (admin).

Send the returned token as `Authorization: Bearer <token>`. The browser dashboard keeps the token in memory only. Reloading the page clears the browser session.

Case updates use optimistic concurrency: a stale `If-Match` version receives HTTP `409 Conflict`; a missing precondition receives HTTP `428 Precondition Required`.

## Persistence and authentication

With PostgreSQL configured:

- PostgreSQL is the source of truth for case reads and writes.
- Case mutations and their audit events are committed in the same transaction.
- Opaque session-token hashes are stored in `support_sessions`; raw tokens are not persisted.
- Session expiry is refreshed on authenticated requests, and logout revokes the stored session.
- Login-attempt counters are updated atomically in `login_rate_limits` and shared across API instances.

Without PostgreSQL, the local JSON fallback and in-memory authentication/audit/rate-limit state are for a single-process demonstration only. They are not suitable for multiple instances or durable session state.

## Security controls and limitations

The prototype includes password hashing, role checks, request validation, request-size limits, basic security headers, login throttling, disabled-account checks, transactional PostgreSQL audit writes, heuristic credential-pattern rejection in case text, and optimistic concurrency protection.

These controls do not make the service production-ready. Important gaps include:

- No managed identity provider, MFA, account recovery, or full user lifecycle.
- No tenant-scoped authorization or organization isolation.
- No independent security review or penetration test.
- No automated backup/restore process or verified restore drill.
- No formal audit retention policy or externally tamper-evident audit export.
- Credential screening is heuristic and can miss unfamiliar formats or flag benign text.
- Proxy IP trust must be configured and tested before relying on IP-based throttling behind an ingress.
- The API does not include Steamworks SDK integration, Valve API access, Steam authentication, or real partner-account connectivity.

For container and staging guidance, including Compose boundaries and acceptance checks, see [DEPLOYMENT.md](DEPLOYMENT.md). Never submit real partner data, personal information, credentials, access tokens, confidential Valve material, or unredacted logs.
