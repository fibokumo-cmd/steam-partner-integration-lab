# Partner Support Desk — Dashboard

## Overview

The `dashboard/index.html` file is a self-contained, dependency-free browser prototype for the support-case workflow. Open it directly in a modern browser or serve the repository directory with a static web server.

## Features

- Create, edit, resolve, reopen, search, and filter support cases.
- Dashboard counts by workflow status.
- Browser-local persistence using `localStorage`.
- Export all records as JSON.
- Load a clearly marked fictional sample case.
- Responsive layout for desktop and mobile.
- Form validation for numeric App IDs and required impact scope.
- Text is escaped before rendering case data into the details and queue views.

## Workflow states

- **Needs information:** required case metadata or reproduction evidence is missing.
- **Investigating:** core case information is present, but logs have not been marked reviewed and redacted.
- **Ready to escalate:** required evidence is recorded and log-redaction is attested.
- **Resolved:** an operator marks the case resolved.

This interface is a presentation-layer prototype. Its status calculation mirrors the C++ case-triage rules at a high level but is implemented separately in JavaScript; it does not call the C++ library.

## Run locally

Open `dashboard/index.html` in a browser. No package installation or build step is required.

For example, from the repository root:

```bash
python -m http.server 8000
```

Then visit `http://localhost:8000/dashboard/`.

## Data and security boundaries

- Records stay in the current browser profile's local storage unless the user exports them.
- There is no server, authentication, synchronization, encryption layer, or access control.
- Do not enter credentials, tokens, personal data, private partner information, or unredacted logs.
- The redaction checkbox is a human attestation, not an automatic scanner.
- Clearing browser site data may remove locally stored cases. Export records for backup.
- The sample case is fictional and its App ID is illustrative.

## Next production steps

A production implementation would need a secure backend, authenticated partner roles, authorization checks, encrypted transport and storage, audit trails, retention controls, server-side validation, attachment scanning/redaction, and integration tests. Any Steamworks integration would require authorized SDK access and official partner documentation.
