# Backup and restore runbook

## Purpose and boundary

This runbook defines a repeatable recovery exercise for the PostgreSQL-backed portfolio demonstration. It does not configure backups, prove that a provider is retaining them, or certify a recovery objective. Keep the environment on synthetic data only.

Before relying on a hosted database, an operator must verify the selected provider plan's actual backup or point-in-time recovery capability, retention window, restore procedure, access controls and current charges in the provider dashboard/documentation. Record the result in the deployment record. If automated backups are unavailable on the selected plan, do not represent them as enabled; arrange an approved encrypted logical-backup process before storing anything that must be recoverable.

## Recovery objectives

For this portfolio environment, set and record explicit targets before the drill:

- **RPO (recovery point objective):** the maximum acceptable amount of recent synthetic demo data that could be lost.
- **RTO (recovery time objective):** the maximum acceptable time to restore service and verify it.

These are operator decisions, not values guaranteed by the repository. Do not claim an RPO/RTO until a restore drill has measured the process.

## Pre-flight checks

1. Identify the database service, region, plan, database name and the operator responsible for recovery.
2. Verify backup/PITR is enabled (if available), the last successful backup timestamp, retention, and whether backups are encrypted.
3. Confirm who can create, view and restore backups. Restrict access to the smallest practical operator group.
4. Record the current API release/commit and migration set. Confirm the API health endpoint reports `storage: postgresql`.
5. Confirm no real partner information, credentials, personal data or confidential material is stored in this portfolio environment.
6. Never place a database URL, password, backup archive or restored data in Git.

## Logical backup fallback

Use this only where an approved provider backup is not available or an operator explicitly needs an additional export. Run from a trusted environment with PostgreSQL client tools installed. Keep the connection URL in a secret environment variable, not shell history or a committed file.

```bash
umask 077
: "${DATABASE_URL:?Set DATABASE_URL through your secret manager}"
BACKUP_FILE="partner-support-$(date -u +%Y%m%dT%H%M%SZ).dump"
pg_dump --format=custom --no-owner --no-acl "$DATABASE_URL" --file="$BACKUP_FILE"
pg_restore --list "$BACKUP_FILE" >/dev/null
```

The final command checks that the archive can be read; it does not prove that the database can be restored. Store the archive only in an approved encrypted location with restricted access and a defined retention/deletion policy. Do not upload it to this repository.

## Restore drill

1. Choose a provider snapshot/PITR point or a logical backup. Record its identifier and timestamp.
2. Provision a separate, isolated restore database. Do not restore over the active database.
3. Restrict network access and credentials for the restore target. Keep it separate from any public API service.
4. For a logical archive, restore into an empty target database:

   ```bash
   : "${RESTORE_DATABASE_URL:?Set a separate restore-target URL through your secret manager}"
   pg_restore --no-owner --no-acl --dbname="$RESTORE_DATABASE_URL" "$BACKUP_FILE"
   ```

   For a provider-managed backup, follow the provider's supported restore workflow and verify the target is a new/isolated database.
5. Run read-only integrity checks. Confirm expected application tables exist, migration records are present, and representative synthetic case and audit rows can be read. Do not modify the source backup.
6. Start the matching API release against the restored database in an isolated environment. Confirm `GET /health` reports PostgreSQL storage and exercise login, case listing and audit listing using synthetic test accounts.
7. Record the elapsed time from restore initiation to successful application verification. Compare the recovered data timestamp with the chosen recovery point to estimate achieved RPO and RTO.
8. Delete the temporary restore environment and credentials using the provider's supported secure cleanup process. Preserve only non-sensitive drill evidence.

## Evidence record

For each drill, record:

- Date/time (UTC), operator and repository commit/release.
- Provider, database/region/plan and backup/PITR method.
- Backup identifier and timestamp; configured retention observed.
- Restore target identifier (never include credentials).
- Restore start/end timestamps and total elapsed time.
- API health result, migration check, and synthetic case/audit verification.
- Measured recovery point and recovery time, failures, corrective actions and next drill date.

## Operational cautions

- A successful backup job is not proof of restorability; perform periodic isolated restore drills.
- A logical dump may contain all application data, including session and audit records. Treat it as sensitive, encrypt it at rest and in transit, and tightly restrict access.
- Restoring a database can reintroduce revoked sessions or old account state. Consider session invalidation and credential rotation as part of a real incident recovery plan.
- A database backup does not protect against a privileged operator altering both the live database and its backup policy. Independent provider controls and separate retention destinations are required for stronger resilience.
- The audit append-only triggers block ordinary row updates, deletes and truncation. A database owner or sufficiently privileged administrator can still alter schema/disable triggers or restore a different database. This is a guardrail, not tamper-proof or independently retained logging.
