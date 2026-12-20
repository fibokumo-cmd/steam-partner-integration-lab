import test from "node:test";
import assert from "node:assert/strict";
import { spawn } from "node:child_process";
import { createServer } from "node:net";
import { mkdtemp, rm } from "node:fs/promises";
import os from "node:os";
import path from "node:path";
import { fileURLToPath } from "node:url";
import pg from "pg";

const here = path.dirname(fileURLToPath(import.meta.url));
const apiDir = path.resolve(here, "..");
const adminEmail = "admin@example.test";
const adminPassword = "test-admin-password-long-123";
const viewerEmail = "viewer@example.test";
const viewerPassword = "test-viewer-password-long-456";
let child;
let child2;
let base;
let base2;
let dataDir;
let adminToken;
let viewerToken;

async function freePort() {
  const server = createServer();
  await new Promise(resolve => server.listen(0, "127.0.0.1", resolve));
  const port = server.address().port;
  await new Promise((resolve, reject) => server.close(error => error ? reject(error) : resolve()));
  return port;
}
async function api(pathname, { token, ...options } = {}) {
  const headers = { "content-type": "application/json", ...(options.headers || {}) };
  if (token) headers.authorization = "Bearer " + token;
  const response = await fetch(base + pathname, { ...options, headers });
  return { status: response.status, body: await response.json() };
}
async function waitForInstance(process, url) {
  const deadline = Date.now() + 10000;
  while (Date.now() < deadline) {
    if (process.exitCode !== null) throw new Error("API process exited with code " + process.exitCode);
    try {
      const response = await fetch(url + "/health");
      if (response.ok) return;
    } catch {}
    await new Promise(resolve => setTimeout(resolve, 100));
  }
  throw new Error("API did not become ready within 10 seconds.");
}
async function waitForServer() {
  return waitForInstance(child, base);
}

test("support API authentication, roles, case lifecycle and audit", async t => {
  dataDir = await mkdtemp(path.join(os.tmpdir(), "partner-support-api-"));
  const port = await freePort();
  base = "http://127.0.0.1:" + port;
  child = spawn(process.execPath, ["server.mjs"], {
    cwd: apiDir,
    env: {
      ...process.env,
      HOST: "127.0.0.1",
      PORT: String(port),
      DATA_DIR: dataDir,
      SUPPORT_ADMIN_EMAIL: adminEmail,
      SUPPORT_ADMIN_PASSWORD: adminPassword,
      SUPPORT_VIEWER_EMAIL: viewerEmail,
      SUPPORT_VIEWER_PASSWORD: viewerPassword
    },
    stdio: "ignore"
  });
  t.after(async () => {
    for (const process of [child, child2]) {
      if (process && process.exitCode === null) {
        process.kill();
        await new Promise(resolve => process.once("exit", resolve));
      }
    }
    if (dataDir) await rm(dataDir, { recursive: true, force: true });
  });

  // On PostgreSQL CI, start two replicas together against a fresh schema.
  // Both execute runMigrations(); startup must serialize instead of racing DDL.
  if (process.env.DATABASE_URL) {
    const secondPort = await freePort();
    base2 = "http://127.0.0.1:" + secondPort;
    child2 = spawn(process.execPath, ["server.mjs"], {
      cwd: apiDir,
      env: {
        ...process.env,
        HOST: "127.0.0.1",
        PORT: String(secondPort),
        DATA_DIR: dataDir,
        SUPPORT_ADMIN_EMAIL: adminEmail,
        SUPPORT_ADMIN_PASSWORD: adminPassword,
        SUPPORT_VIEWER_EMAIL: viewerEmail,
        SUPPORT_VIEWER_PASSWORD: viewerPassword
      },
      stdio: "ignore"
    });
  }

  await waitForServer();
  if (child2) await waitForInstance(child2, base2);
  const adminLogin = await api("/api/login", { method: "POST", body: JSON.stringify({ email: adminEmail, password: adminPassword }) });
  assert.equal(adminLogin.status, 200);
  adminToken = adminLogin.body.token;
  const viewerLogin = await api("/api/login", { method: "POST", body: JSON.stringify({ email: viewerEmail, password: viewerPassword }) });
  assert.equal(viewerLogin.status, 200);
  viewerToken = viewerLogin.body.token;

  const invalidJsonShape = await api("/api/cases", {
    token: adminToken, method: "POST", body: "null"
  });
  assert.equal(invalidJsonShape.status, 400, "non-object JSON bodies are rejected as client errors");

  const payload = {
    summary: "Test launch failure", appId: "480", impact: "Multiple users",
    repro: "Start app; observe failure.", expected: "Main menu opens.",
    actual: "App exits.", observed: "2026-12-13T09:30", changes: "yes",
    notes: "Synthetic test case.", reproRecorded: true, expectedRecorded: true,
    timestampRecorded: true, logsRedacted: true, resolved: false
  };
  const created = await api("/api/cases", { token: adminToken, method: "POST", body: JSON.stringify(payload) });
  assert.equal(created.status, 201);
  assert.equal(created.body.case.status, "Ready to escalate");
  const caseId = created.body.case.id;
  let currentUpdatedAt = created.body.case.updatedAt;

  const secretSubmission = await api("/api/cases", {
    token: adminToken,
    method: "POST",
    body: JSON.stringify({ ...payload, notes: "password=example-super-secret-value" })
  });
  assert.equal(secretSubmission.status, 400, "case text containing a likely credential is rejected");

  if (process.env.DATABASE_URL) {
    const auditDb = new pg.Pool({ connectionString: process.env.DATABASE_URL });
    t.after(() => auditDb.end());
    const secondUpdate = await fetch(base2 + "/api/cases/" + caseId, {
      method: "PUT",
      headers: { "content-type": "application/json", authorization: "Bearer " + adminToken, "if-match": '"' + currentUpdatedAt + '"' },
      body: JSON.stringify({ summary: "Updated by second API instance" })
    });
    assert.equal(secondUpdate.status, 200);
    const secondUpdateBody = await secondUpdate.json();
    currentUpdatedAt = secondUpdateBody.case.updatedAt;
    const firstInstanceRead = await api("/api/cases", { token: viewerToken });
    assert.equal(firstInstanceRead.body.cases.find(item => item.id === caseId).summary, "Updated by second API instance",
      "one API instance observes writes made by another instance");
  }

  const list = await api("/api/cases", { token: viewerToken });
  assert.equal(list.status, 200);
  assert.equal(list.body.cases.length, 1);
  assert.equal(list.body.cases[0].id, caseId);

  const denied = await api("/api/cases", { token: viewerToken, method: "POST", body: JSON.stringify(payload) });
  assert.equal(denied.status, 403);

  const updated = await api("/api/cases/" + caseId, {
    token: adminToken, method: "PUT",
    headers: { "if-match": '"' + currentUpdatedAt + '"' },
    body: JSON.stringify({ ...payload, resolved: true })
  });
  assert.equal(updated.status, 200);
  assert.equal(updated.body.case.status, "Resolved");

  const staleUpdate = await api("/api/cases/" + caseId, {
    token: adminToken, method: "PUT",
    headers: { "if-match": '"' + created.body.case.updatedAt + '"' },
    body: JSON.stringify({ ...payload, summary: "Stale overwrite attempt" })
  });
  assert.equal(staleUpdate.status, 409, "stale case version is rejected");
  const missingVersion = await api("/api/cases/" + caseId, {
    token: adminToken, method: "PUT", body: JSON.stringify(payload)
  });
  assert.equal(missingVersion.status, 428, "updates require a version precondition");

  const audit = await api("/api/audit", { token: adminToken });
  assert.equal(audit.status, 200);
  assert.ok(audit.body.entries.some(entry => entry.action === "case.created" && entry.caseId === caseId));
  if (process.env.DATABASE_URL) {
    const auditDb = new pg.Pool({ connectionString: process.env.DATABASE_URL });
    t.after(() => auditDb.end());
    const createdAudit = await auditDb.query(
      "SELECT id FROM audit_events WHERE action = $1 AND case_id = $2 ORDER BY id LIMIT 1",
      ["case.created", caseId]
    );
    assert.equal(createdAudit.rowCount, 1);
    const auditId = createdAudit.rows[0].id;
    await assert.rejects(
      auditDb.query("UPDATE audit_events SET action = $1 WHERE id = $2", ["tampered", auditId]),
      /audit_events is append-only/
    );
    await assert.rejects(
      auditDb.query("DELETE FROM audit_events WHERE id = $1", [auditId]),
      /audit_events is append-only/
    );
    await assert.rejects(
      auditDb.query("TRUNCATE audit_events"),
      /audit_events is append-only/
    );
    const preserved = await auditDb.query("SELECT action FROM audit_events WHERE id = $1", [auditId]);
    assert.equal(preserved.rows[0]?.action, "case.created", "audit event survives rejected mutations");
  }

  if (process.env.DATABASE_URL) {
    child.kill();
    await new Promise(resolve => child.once("exit", resolve));
    child = spawn(process.execPath, ["server.mjs"], {
      cwd: apiDir,
      env: {
        ...process.env,
        HOST: "127.0.0.1",
        PORT: String(port),
        DATA_DIR: dataDir,
        SUPPORT_ADMIN_EMAIL: adminEmail,
        SUPPORT_ADMIN_PASSWORD: adminPassword,
        SUPPORT_VIEWER_EMAIL: viewerEmail,
        SUPPORT_VIEWER_PASSWORD: viewerPassword
      },
      stdio: "ignore"
    });
    await waitForServer();
    const restoredSession = await api("/api/me", { token: adminToken });
    assert.equal(restoredSession.status, 200, "database-backed session survives API restart");
    const persistedCases = await api("/api/cases", { token: adminToken });
    assert.ok(persistedCases.body.cases.some(item => item.id === caseId), "case data survives API restart");
    const persistedAudit = await api("/api/audit", { token: adminToken });
    assert.ok(persistedAudit.body.entries.some(entry => entry.action === "case.created" && entry.caseId === caseId), "audit history survives API restart");
    const restartedViewerLogin = await api("/api/login", { method: "POST", body: JSON.stringify({ email: viewerEmail, password: viewerPassword }) });
    assert.equal(restartedViewerLogin.status, 200);
    viewerToken = restartedViewerLogin.body.token;
  }

  const deleted = await api("/api/cases/" + caseId, { token: adminToken, method: "DELETE" });
  assert.equal(deleted.status, 200);
  const logout = await api("/api/logout", { token: viewerToken, method: "POST" });
  assert.equal(logout.status, 200);
  const revoked = await api("/api/me", { token: viewerToken });
  assert.equal(revoked.status, 401);
});


test("disabled configured accounts cannot authenticate", async t => {
  const disabledPort = await freePort();
  const disabledBase = "http://127.0.0.1:" + disabledPort;
  const disabledProcess = spawn(process.execPath, ["server.mjs"], {
    cwd: apiDir,
    env: {
      ...process.env,
      HOST: "127.0.0.1",
      PORT: String(disabledPort),
      SUPPORT_ADMIN_EMAIL: adminEmail,
      SUPPORT_ADMIN_PASSWORD: adminPassword,
      SUPPORT_VIEWER_EMAIL: viewerEmail,
      SUPPORT_VIEWER_PASSWORD: viewerPassword,
      SUPPORT_DISABLED_EMAILS: viewerEmail
    },
    stdio: "ignore"
  });
  t.after(async () => {
    if (disabledProcess.exitCode === null) {
      disabledProcess.kill();
      await new Promise(resolve => disabledProcess.once("exit", resolve));
    }
  });
  await waitForInstance(disabledProcess, disabledBase);
  const response = await fetch(disabledBase + "/api/login", {
    method: "POST",
    headers: { "content-type": "application/json" },
    body: JSON.stringify({ email: viewerEmail, password: viewerPassword })
  });
  assert.equal(response.status, 401, "disabled account credentials are not accepted");
});
