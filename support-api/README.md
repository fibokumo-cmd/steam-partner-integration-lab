# Partner Support API

A dependency-free Node.js reference backend for the Partner Support Desk prototype.

## Requirements

- Node.js 22 or later.
- Environment variables for at least one administrator account.

## Configure and run

Copy \`.env.example\` values into your shell or hosting environment. Never commit real credentials.

Example (PowerShell):

\`\`\`powershell
$env:SUPPORT_ADMIN_EMAIL="admin@example.test"
$env:SUPPORT_ADMIN_PASSWORD="replace-with-a-long-random-secret"
node server.mjs
\`\`\`

Example (bash):

\`\`\`bash
export SUPPORT_ADMIN_EMAIL="admin@example.test"
export SUPPORT_ADMIN_PASSWORD="replace-with-a-long-random-secret"
node server.mjs
\`\`\`

Optional agent and viewer accounts use \`SUPPORT_AGENT_EMAIL\` / \`SUPPORT_AGENT_PASSWORD\` and \`SUPPORT_VIEWER_EMAIL\` / \`SUPPORT_VIEWER_PASSWORD\`. Passwords must be at least 14 characters. No public registration endpoint exists.

The server binds to loopback by default. Set \`HOST\`, \`PORT\`, and \`DATA_DIR\` only when you understand the deployment implications.

## Role matrix

| Action | Viewer | Agent | Admin |
|---|---:|---:|---:|
| Read cases | Yes | Yes | Yes |
| Create cases | No | Yes | Yes |
| Update cases | No | Yes | Yes |
| Delete cases | No | No | Yes |
| Read in-memory audit events | No | No | Yes |

## API

- \`GET /health\` — health check.
- \`POST /api/login\` — JSON \`{ "email": "...", "password": "..." }\`; returns a short-lived bearer token.
- \`POST /api/logout\` — revoke current in-memory session.
- \`GET /api/me\` — current account and role.
- \`GET /api/cases\` — list cases and derived triage state.
- \`POST /api/cases\` — create case (agent/admin).
- \`PUT /api/cases/:uuid\` — update case (agent/admin).
- \`DELETE /api/cases/:uuid\` — delete case (admin).
- \`GET /api/audit\` — in-memory audit events (admin).

Send the returned token as \`Authorization: Bearer <token>\`. Tokens are held only in server memory as SHA-256 hashes and expire after 30 minutes of inactivity. Restarting the process revokes all sessions.

## Security design in this prototype

- Passwords are processed with Node's scrypt KDF and per-process random salts.
- Authentication tokens are high-entropy random values; only their hashes are kept in the session map.
- Login attempts are rate-limited per source IP in process memory.
- API request bodies are size-limited; case fields are allow-listed and validated server-side.
- Authorization is enforced at each write and audit route.
- JSON responses set no-store and basic security headers.
- Data files are created with owner-only permissions where supported.

## Important limitations — not production-ready

This is an educational reference implementation, not a hardened production service.

- Case data is stored in a local JSON file, not a transactional database. When PostgreSQL is configured, audit events are written to `audit_events` and survive process restarts. Login throttling and sessions remain in memory and reset on restart.
- There is no TLS termination, persistent identity provider, MFA, account recovery, organization/tenant isolation, secret manager, backup/restore, retention policy, or formal security review.
- The dashboard now calls this API for login, case listing, creation, updates, resolution, deletion and JSON export. The API URL is configurable in the sign-in form. For a separately hosted dashboard, set `ALLOWED_ORIGIN` to its exact origin and configure HTTPS at the deployment edge.
- The browser keeps the bearer token in memory only; reloading the page signs the user out. The API stores case data in a local JSON file, so this is still a single-process demonstration.
- Do not expose this service to the public internet or enter real partner information, personal data, credentials, access tokens, or unredacted logs.
- The PostgreSQL audit table is append-only through the application API, but database owners can still modify it. Case writes are upserted by ID; this prototype does not yet implement tenant isolation, concurrent multi-instance coordination, migration rollback, automated backups, restore drills, or external tamper-evident audit export. Before production, add these controls, a managed identity provider, HTTPS, secure secret management, monitoring, and independent security testing.

No Steamworks SDK, Valve API, Steam authentication, or real partner account integration is included.
