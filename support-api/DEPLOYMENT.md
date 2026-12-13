# Deployment and persistent storage

## Local container deployment

Requirements: Docker Engine and Docker Compose plugin.

Set secrets in your shell (do not put real credentials in source control):

```bash
export POSTGRES_PASSWORD='use-a-long-random-database-secret'
export SUPPORT_ADMIN_EMAIL='admin@example.test'
export SUPPORT_ADMIN_PASSWORD='use-a-different-long-random-secret'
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

When `DATABASE_URL` is configured, the API uses PostgreSQL via the `pg` driver. Otherwise it uses the local JSON file for the original local demo. Case writes are serialized and committed inside a database transaction. The schema is initialized at startup.

## Security and operational caveats

This is still a portfolio prototype, not production-ready. The audit log, sessions and login throttling remain in memory. Password hashes are derived at process startup from environment-provided passwords; there is no persistent user directory, MFA, identity federation, password rotation workflow or account recovery. The database connection string must be managed as a secret. The current database writer replaces the case table contents on each mutation and is suitable only for a small single-process demonstration.

Before any real deployment: use a managed identity provider, TLS, least-privilege database credentials, durable append-only audit events, tenant-scoped authorization, migrations, backups, restore drills, structured monitoring, dependency scanning, security headers/CSP, and independent penetration testing. Do not use actual partner data or secrets in this project.
