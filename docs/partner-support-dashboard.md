# Partner Support Desk — API-connected dashboard

## Overview

The `dashboard/` directory contains a dependency-free browser interface connected to the reference API in `support-api/`. The page supports authentication, case queue refresh, role-aware case actions, status filtering, detail review, and JSON export.

## Run locally

Use two terminals from the repository root.

Terminal 1 — start the API:

```bash
cd support-api
export SUPPORT_ADMIN_EMAIL="admin@example.test"
export SUPPORT_ADMIN_PASSWORD="replace-with-a-long-random-secret"
export ALLOWED_ORIGIN="http://localhost:8000"
node server.mjs
```

Set a password of at least 14 characters. Optional agent and viewer accounts are configured with the corresponding environment variables documented in [the API guide](../support-api/README.md).

Terminal 2 — serve the dashboard:

```bash
python -m http.server 8000
```

Open `http://localhost:8000/dashboard/`. Sign in with the admin credentials configured in the first terminal. For a different dashboard origin, set `ALLOWED_ORIGIN` to that exact origin and restart the API. Do not use wildcard origins.

## Role-aware behavior

- **Admin:** read, create, update, resolve/reopen and delete cases.
- **Agent:** read, create, update and resolve/reopen cases.
- **Viewer:** read-only access.

The dashboard keeps the bearer token in JavaScript memory only. Reloading the page clears the token and requires another sign-in. The API remains authoritative for authorization; hiding a button is not a security boundary.

## Dashboard features

- Login against `POST /api/login`.
- Load user identity and cases from `/api/me` and `/api/cases`.
- Create and update cases through the API.
- Role-aware controls for edit, resolve/reopen and delete.
- Refresh, search, filter and JSON export.
- A fictional sample case for demonstration.

## Security and scope

This is a local educational prototype. The API uses a local JSON file and in-memory sessions/audit events. It has no production identity provider, MFA, tenant isolation, durable audit storage, TLS termination, or formal security review. Do not expose it publicly or enter real partner information, personal data, credentials, access tokens, or unredacted logs.

The dashboard does not integrate with Steamworks, Valve APIs, Steam authentication, or real partner accounts.
