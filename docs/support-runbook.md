# Support Runbook: Steam Launch and Integration Reports

## 1. Establish the symptom
Ask the partner or player to describe expected behavior, actual behavior, exact error text, and whether the issue is reproducible. Confirm the affected application and whether the issue affects one user, a group, or all users.

## 2. Capture a minimal reproduction
Record:
- Application name and App ID.
- Operating system and relevant version.
- Steam client version, where available.
- Date, time, and timezone of the failure.
- Steps that consistently reproduce the issue.
- Whether the issue began after a release, configuration change, or promotion.

Do not request passwords, authentication codes, session tokens, or other credentials.

## 3. Check basic preconditions
Use the diagnostic prototype as a checklist, not as a source of live Steam account or platform state:
1. Confirm the Steam client is running.
2. Confirm the report identifies the intended App ID.
3. Check whether the game and client run in the expected user context.
4. Ask the user to verify account access to the application.
5. Check application availability for the account and relevant region.

Use official Steamworks partner tools and documentation for authoritative checks.

## 4. Isolate the fault domain
Classify the report as local environment/client configuration, application packaging/launch configuration, Steamworks integration, account/entitlement/regional availability, backend/network dependency, or release/deployment regression. Change one variable at a time and document each test.

## 5. Escalation package
Provide a concise ticket containing:
- Summary and impact.
- Affected App ID and environment.
- Reproduction steps and expected/actual result.
- First observed time and timezone.
- Relevant redacted logs.
- Tests completed and their outcomes.
- Recent changes and release identifiers.

Remove personal data and secrets before sharing logs. Escalate through the partner's authorized Steamworks support channel when platform-side investigation is required.

## 6. Closure
Confirm the resolution with the reporter, document the root cause where known, and record prevention or documentation updates. If the cause is not confirmed, state that clearly rather than presenting a hypothesis as fact.
