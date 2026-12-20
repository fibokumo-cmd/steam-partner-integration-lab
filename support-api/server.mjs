import http from "node:http";
import { randomBytes, randomUUID, scrypt as scryptCallback, timingSafeEqual, createHash } from "node:crypto";
import { promisify } from "node:util";
import { mkdir, readFile, writeFile, readdir } from "node:fs/promises";
import path from "node:path";
import pg from "pg";
const { Pool } = pg;

const scrypt = promisify(scryptCallback);
const PORT = Number(process.env.PORT || 8787);
const HOST = process.env.HOST || "127.0.0.1";
const DATA_DIR = path.resolve(process.env.DATA_DIR || "./data");
const DATA_FILE = path.join(DATA_DIR, "cases.json");
const MIGRATIONS_DIR = path.join(path.dirname(new URL(import.meta.url).pathname), "migrations");
const pool = process.env.DATABASE_URL ? new Pool({ connectionString: process.env.DATABASE_URL, ssl: process.env.PGSSL === "true" ? { rejectUnauthorized: true } : undefined, max: 5, connectionTimeoutMillis: 5000 }) : null;
const SESSION_TTL_MS = 30 * 60 * 1000;
const MAX_BODY = 32 * 1024;
const sessions = new Map();
const loginAttempts = new Map();
const disabledEmails = new Set((process.env.SUPPORT_DISABLED_EMAILS || "").split(",").map(value => value.trim().toLowerCase()).filter(Boolean));

const users = [
  ["SUPPORT_ADMIN_EMAIL", "SUPPORT_ADMIN_PASSWORD", "admin"],
  ["SUPPORT_AGENT_EMAIL", "SUPPORT_AGENT_PASSWORD", "agent"],
  ["SUPPORT_VIEWER_EMAIL", "SUPPORT_VIEWER_PASSWORD", "viewer"]
].flatMap(([emailKey, passwordKey, role]) => {
  const email = process.env[emailKey]?.trim().toLowerCase();
  const password = process.env[passwordKey];
  return email && password && !disabledEmails.has(email) ? [{ email, password, role }] : [];
});

if (new Set(users.map(user => user.email)).size !== users.length) {
  throw new Error("Each configured support role must use a unique email address.");
}
if (!users.some(user => user.role === "admin")) {
  throw new Error("Configure SUPPORT_ADMIN_EMAIL and SUPPORT_ADMIN_PASSWORD before starting.");
}
if (users.some(user => user.password.length < 14)) {
  throw new Error("Configured demo passwords must be at least 14 characters.");
}

const passwordHashes = new Map();
for (const user of users) {
  const salt = randomBytes(16);
  const hash = await scrypt(user.password, salt, 64);
  passwordHashes.set(user.email, { role: user.role, salt, hash });
  delete user.password;
}

async function runMigrations() {
  if (!pool) return;
  // A session-level advisory lock serializes migration discovery and application
  // across API replicas. Keep the same client for the lock's full lifetime.
  const client = await pool.connect();
  try {
    await client.query("SELECT pg_advisory_lock(73120419)");
    await client.query("CREATE TABLE IF NOT EXISTS schema_migrations (name TEXT PRIMARY KEY, applied_at TIMESTAMPTZ NOT NULL DEFAULT NOW())");
    const files = (await readdir(MIGRATIONS_DIR)).filter(name => /^\d+_[a-z0-9_]+\.sql$/.test(name)).sort();
    for (const name of files) {
      const already = await client.query("SELECT 1 FROM schema_migrations WHERE name = $1", [name]);
      if (already.rowCount) continue;
      const sql = await readFile(path.join(MIGRATIONS_DIR, name), "utf8");
      try {
        await client.query("BEGIN");
        await client.query(sql);
        await client.query("INSERT INTO schema_migrations (name) VALUES ($1)", [name]);
        await client.query("COMMIT");
      } catch (error) {
        await client.query("ROLLBACK");
        throw error;
      }
    }
  } finally {
    try { await client.query("SELECT pg_advisory_unlock(73120419)"); }
    finally { client.release(); }
  }
}
async function loadCases() {
  if (pool) {
    await runMigrations();
    const result = await pool.query("SELECT payload FROM support_cases ORDER BY created_at DESC");
    return result.rows.map(row => row.payload);
  }
  await mkdir(DATA_DIR, { recursive: true });
  try {
    const parsed = JSON.parse(await readFile(DATA_FILE, "utf8"));
    return Array.isArray(parsed) ? parsed : [];
  } catch (error) {
    if (error.code === "ENOENT") return [];
    throw error;
  }
}
if (pool) await runMigrations();
let cases = pool ? [] : await loadCases();
let writeQueue = Promise.resolve();

function persistLocal() {
  writeQueue = writeQueue.then(() =>
    writeFile(DATA_FILE, JSON.stringify(cases, null, 2), { mode: 0o600 })
  );
  return writeQueue;
}

async function listCases() {
  if (!pool) return cases;
  const result = await pool.query(
    "SELECT payload FROM support_cases ORDER BY created_at DESC"
  );
  return result.rows.map(row => row.payload);
}

async function findCase(id) {
  if (!pool) return cases.find(item => item.id === id) || null;
  const result = await pool.query(
    "SELECT payload FROM support_cases WHERE id = $1",
    [id]
  );
  return result.rows[0]?.payload || null;
}

async function insertCase(item) {
  if (!pool) {
    cases.unshift(item);
    await persistLocal();
    return item;
  }
  await pool.query(
    "INSERT INTO support_cases (id, payload, created_at, updated_at) VALUES ($1, $2::jsonb, $3, $4)",
    [item.id, JSON.stringify(item), item.createdAt, item.updatedAt]
  );
  return item;
}

async function updateCase(item) {
  if (!pool) {
    const index = cases.findIndex(existing => existing.id === item.id);
    if (index < 0) return null;
    cases[index] = item;
    await persistLocal();
    return item;
  }
  const result = await pool.query(
    "UPDATE support_cases SET payload = $2::jsonb, updated_at = $3 WHERE id = $1 RETURNING payload",
    [item.id, JSON.stringify(item), item.updatedAt]
  );
  return result.rows[0]?.payload || null;
}

async function deleteCase(id) {
  if (!pool) {
    const index = cases.findIndex(item => item.id === id);
    if (index < 0) return null;
    const [removed] = cases.splice(index, 1);
    await persistLocal();
    return removed;
  }
  const result = await pool.query(
    "DELETE FROM support_cases WHERE id = $1 RETURNING payload",
    [id]
  );
  return result.rows[0]?.payload || null;
}

async function insertCaseAndAudit(item, actor) {
  if (!pool) {
    await insertCase(item);
    await recordAudit(actor, "case.created", item.id);
    return item;
  }
  const client = await pool.connect();
  try {
    await client.query("BEGIN");
    await client.query("INSERT INTO support_cases (id, payload, created_at, updated_at) VALUES ($1, $2::jsonb, $3, $4)", [item.id, JSON.stringify(item), item.createdAt, item.updatedAt]);
    await client.query("INSERT INTO audit_events (actor, action, case_id, occurred_at) VALUES ($1, $2, $3, NOW())", [actor, "case.created", item.id]);
    await client.query("COMMIT");
    return item;
  } catch (error) {
    await client.query("ROLLBACK");
    throw error;
  } finally { client.release(); }
}
async function updateCaseAndAudit(item, actor, expectedUpdatedAt) {
  if (!pool) {
    const current = cases.find(existing => existing.id === item.id);
    if (!current) return null;
    if (current.updatedAt !== expectedUpdatedAt) return { conflict: true };
    const saved = await updateCase(item);
    if (saved) await recordAudit(actor, "case.updated", saved.id);
    return saved;
  }
  const client = await pool.connect();
  try {
    await client.query("BEGIN");
    const result = await client.query(
      "UPDATE support_cases SET payload = $2::jsonb, updated_at = $3 WHERE id = $1 AND payload->>'updatedAt' = $4 RETURNING payload",
      [item.id, JSON.stringify(item), item.updatedAt, expectedUpdatedAt]
    );
    if (!result.rowCount) {
      const exists = await client.query("SELECT 1 FROM support_cases WHERE id = $1", [item.id]);
      await client.query("ROLLBACK");
      return exists.rowCount ? { conflict: true } : null;
    }
    await client.query("INSERT INTO audit_events (actor, action, case_id, occurred_at) VALUES ($1, $2, $3, NOW())", [actor, "case.updated", item.id]);
    await client.query("COMMIT");
    return result.rows[0].payload;
  } catch (error) {
    await client.query("ROLLBACK");
    throw error;
  } finally { client.release(); }
}
async function deleteCaseAndAudit(id, actor) {
  if (!pool) {
    const removed = await deleteCase(id);
    if (removed) await recordAudit(actor, "case.deleted", removed.id);
    return removed;
  }
  const client = await pool.connect();
  try {
    await client.query("BEGIN");
    const result = await client.query("DELETE FROM support_cases WHERE id = $1 RETURNING payload", [id]);
    if (!result.rowCount) { await client.query("ROLLBACK"); return null; }
    await client.query("INSERT INTO audit_events (actor, action, case_id, occurred_at) VALUES ($1, $2, $3, NOW())", [actor, "case.deleted", id]);
    await client.query("COMMIT");
    return result.rows[0].payload;
  } catch (error) {
    await client.query("ROLLBACK");
    throw error;
  } finally { client.release(); }
}
const audit = [];
async function recordAudit(actor, action, caseId) {
  const entry = { at: new Date().toISOString(), actor, action, caseId };
  if (pool) {
    await pool.query(
      "INSERT INTO audit_events (actor, action, case_id, occurred_at) VALUES ($1, $2, $3, $4)",
      [actor, action, caseId, entry.at]
    );
  } else {
    audit.push(entry);
    if (audit.length > 500) audit.shift();
  }
}
function send(res, status, payload) {
  res.writeHead(status, {
    "content-type": "application/json; charset=utf-8",
    "cache-control": "no-store",
    "x-content-type-options": "nosniff",
    "referrer-policy": "no-referrer"
  });
  res.end(JSON.stringify(payload));
}
async function body(req) {
  let raw = "";
  for await (const chunk of req) {
    raw += chunk;
    if (Buffer.byteLength(raw) > MAX_BODY) throw Object.assign(new Error("Request body too large"), { status: 413 });
  }
  let parsed;
  try { parsed = raw ? JSON.parse(raw) : {}; }
  catch { throw Object.assign(new Error("Invalid JSON body"), { status: 400 }); }
  if (!parsed || typeof parsed !== "object" || Array.isArray(parsed)) {
    throw Object.assign(new Error("JSON request body must be an object."), { status: 400 });
  }
  return parsed;
}
function tokenHash(token) {
  return createHash("sha256").update(token).digest("hex");
}
async function createSession(token, email, role) {
  const key = tokenHash(token);
  const expiresAt = new Date(Date.now() + SESSION_TTL_MS);
  if (pool) {
    await pool.query(
      "INSERT INTO support_sessions (token_hash, email, role, expires_at) VALUES ($1, $2, $3, $4)",
      [key, email, role, expiresAt]
    );
  } else {
    sessions.set(key, { email, role, expiresAt: expiresAt.getTime() });
  }
}

async function authenticate(req) {
  const header = req.headers.authorization || "";
  if (!header.startsWith("Bearer ")) return null;
  const key = tokenHash(header.slice(7));
  if (pool) {
    const result = await pool.query(
      "UPDATE support_sessions SET expires_at = $2 WHERE token_hash = $1 AND expires_at > NOW() RETURNING email, role",
      [key, new Date(Date.now() + SESSION_TTL_MS)]
    );
    if (!result.rowCount) return null;
    const account = passwordHashes.get(result.rows[0].email);
    if (!account || account.role !== result.rows[0].role) {
      await pool.query("DELETE FROM support_sessions WHERE token_hash = $1", [key]);
      return null;
    }
    return { email: result.rows[0].email, role: result.rows[0].role };
  }
  const session = sessions.get(key);
  if (!session) return null;
  const account = passwordHashes.get(session.email);
  if (!account || account.role !== session.role) { sessions.delete(key); return null; }
  if (session.expiresAt <= Date.now()) { sessions.delete(key); return null; }
  session.expiresAt = Date.now() + SESSION_TTL_MS;
  return session;
}

async function revokeSession(token) {
  const key = tokenHash(token);
  if (pool) await pool.query("DELETE FROM support_sessions WHERE token_hash = $1", [key]);
  else sessions.delete(key);
}

async function checkLoginLimit(ip) {
  const now = Date.now();
  const windowMs = 10 * 60 * 1000;
  if (!pool) {
    const attempt = loginAttempts.get(ip) || { count: 0, resetAt: now + windowMs };
    if (attempt.resetAt <= now) {
      attempt.count = 0;
      attempt.resetAt = now + windowMs;
    }
    if (attempt.count >= 8) return false;
    attempt.count++;
    loginAttempts.set(ip, attempt);
    return true;
  }
  const result = await pool.query(
    `INSERT INTO login_rate_limits (ip_address, attempt_count, reset_at)
     VALUES ($1, 1, NOW() + INTERVAL '10 minutes')
     ON CONFLICT (ip_address) DO UPDATE SET
       attempt_count = CASE WHEN login_rate_limits.reset_at <= NOW() THEN 1 ELSE login_rate_limits.attempt_count + 1 END,
       reset_at = CASE WHEN login_rate_limits.reset_at <= NOW() THEN NOW() + INTERVAL '10 minutes' ELSE login_rate_limits.reset_at END,
       updated_at = NOW()
     RETURNING attempt_count`,
    [ip]
  );
  return result.rows[0].attempt_count <= 8;
}

async function clearLoginLimit(ip) {
  if (pool) await pool.query("DELETE FROM login_rate_limits WHERE ip_address = $1", [ip]);
  else loginAttempts.delete(ip);
}
function containsSensitiveMaterial(value) {
  const patterns = [
    /-----BEGIN (?:RSA |EC |OPENSSH )?PRIVATE KEY-----/i,
    /\b(?:api[_-]?key|access[_-]?token|refresh[_-]?token|client[_-]?secret|password|passwd|secret)\s*[:=]\s*[^\s,;]{8,}/i,
    /\bBearer\s+[A-Za-z0-9._~+\/-]{20,}/i,
    /\b(?:gh[pousr]_[A-Za-z0-9]{20,}|sk-[A-Za-z0-9_-]{20,})\b/i
  ];
  return patterns.some(pattern => pattern.test(value));
}
function safeCase(input, prior = {}) {
  const allowed = ["summary", "appId", "impact", "repro", "expected", "actual", "observed", "changes", "notes", "reproRecorded", "expectedRecorded", "timestampRecorded", "logsRedacted", "resolved"];
  const value = { ...prior };
  for (const key of allowed) if (Object.hasOwn(input, key)) value[key] = input[key];
  if (typeof value.summary !== "string" || !value.summary.trim() || value.summary.length > 120) throw Object.assign(new Error("Summary is required and must be at most 120 characters."), { status: 400 });
  if (typeof value.appId !== "string" || !/^\d{1,20}$/.test(value.appId)) throw Object.assign(new Error("App ID must contain 1–20 digits."), { status: 400 });
  if (!["Single user", "Multiple users", "All users"].includes(value.impact)) throw Object.assign(new Error("Invalid impact scope."), { status: 400 });
  for (const key of ["repro", "expected", "actual", "notes"]) {
    if (typeof value[key] !== "string" || value[key].length > 1500) throw Object.assign(new Error("Invalid text field: " + key), { status: 400 });
    if (containsSensitiveMaterial(value[key])) throw Object.assign(new Error("Potential credential or secret detected in " + key + ". Remove passwords, access tokens, private keys and session cookies before submitting."), { status: 400 });
  }
  for (const key of ["reproRecorded", "expectedRecorded", "timestampRecorded", "logsRedacted", "resolved"]) {
    if (typeof value[key] !== "boolean") throw Object.assign(new Error("Invalid boolean field: " + key), { status: 400 });
  }
  if (typeof value.observed !== "string" || value.observed.length > 40) throw Object.assign(new Error("Invalid observed timestamp."), { status: 400 });
  if (!["yes", "no"].includes(value.changes)) throw Object.assign(new Error("Invalid recent-changes flag."), { status: 400 });
  return value;
}
function triage(c) {
  if (c.resolved) return "Resolved";
  const complete = c.summary && /^\d+$/.test(c.appId) && c.impact && c.reproRecorded && c.expectedRecorded && c.timestampRecorded && c.changes === "yes";
  if (!complete) return "Needs information";
  return c.logsRedacted ? "Ready to escalate" : "Investigating";
}
async function route(req, res) {
  const url = new URL(req.url, "http://localhost");
  if (req.method === "OPTIONS") { res.writeHead(204, { "access-control-allow-methods": "GET,POST,PUT,DELETE,OPTIONS", "access-control-allow-headers": "authorization,content-type,if-match" }); return res.end(); }
  if (req.method === "GET" && url.pathname === "/health") try {
    if (pool) await pool.query("SELECT 1");
    return send(res, 200, { status: "ok", service: "partner-support-api", storage: pool ? "postgresql" : "local-json" });
  } catch {
    return send(res, 503, { status: "degraded", service: "partner-support-api" });
  }
  return handle(req, res, url).catch(error => send(res, error.status || 500, { error: error.status ? error.message : "Internal server error" }));
}
async function handle(req, res, url) {
  if (url.pathname === "/api/login" && req.method === "POST") {
    const ip = req.socket.remoteAddress || "unknown";
    if (!await checkLoginLimit(ip)) return send(res, 429, { error: "Too many login attempts. Try again later." });
    const input = await body(req);
    const email = typeof input.email === "string" ? input.email.trim().toLowerCase() : "";
    const password = typeof input.password === "string" ? input.password : "";
    const record = passwordHashes.get(email);
    let valid = false;
    if (record) {
      const candidate = await scrypt(password, record.salt, 64);
      valid = timingSafeEqual(candidate, record.hash);
    }
    if (!valid) return send(res, 401, { error: "Invalid email or password." });
    await clearLoginLimit(ip);
    const token = randomBytes(32).toString("base64url");
    await createSession(token, email, record.role);
    await recordAudit(email, "login", null);
    return send(res, 200, { token, expiresInSeconds: SESSION_TTL_MS / 1000, user: { email, role: record.role } });
  }
  if (url.pathname === "/api/logout" && req.method === "POST") {
    const auth = await authenticate(req);
    if (!auth) return send(res, 401, { error: "Authentication required." });
    await revokeSession(req.headers.authorization.slice(7));
    await recordAudit(auth.email, "logout", null);
    return send(res, 200, { ok: true });
  }
  const auth = await authenticate(req);
  if (!auth) return send(res, 401, { error: "Authentication required." });
  if (url.pathname === "/api/me" && req.method === "GET") return send(res, 200, { email: auth.email, role: auth.role });
  if (url.pathname === "/api/audit" && req.method === "GET") {
    if (auth.role !== "admin") return send(res, 403, { error: "Admin role required." });
    const entries = pool ? (await pool.query("SELECT id, occurred_at AS at, actor, action, case_id AS \"caseId\" FROM audit_events ORDER BY id DESC LIMIT 500")).rows : audit;
    return send(res, 200, { entries });
  }
  if (url.pathname === "/api/cases" && req.method === "GET") {
    const currentCases = await listCases();
    return send(res, 200, { cases: currentCases.map(c => ({ ...c, status: triage(c) })) });
  }
  if (url.pathname === "/api/cases" && req.method === "POST") {
    if (!["admin", "agent"].includes(auth.role)) return send(res, 403, { error: "Agent or admin role required." });
    const input = await body(req);
    const now = new Date().toISOString();
    const c = { ...safeCase(input), id: randomUUID(), createdAt: now, updatedAt: now, createdBy: auth.email };
    await insertCaseAndAudit(c, auth.email);
    return send(res, 201, { case: { ...c, status: triage(c) } });
  }
  const match = url.pathname.match(/^\/api\/cases\/([0-9a-f-]{36})$/i);
  if (match && req.method === "PUT") {
    if (!["admin", "agent"].includes(auth.role)) return send(res, 403, { error: "Agent or admin role required." });
    const prior = await findCase(match[1]);
    if (!prior) return send(res, 404, { error: "Case not found." });
    const expectedUpdatedAt = req.headers["if-match"]?.replace(/^W\//, "").replace(/^"|"$/g, "");
    if (!expectedUpdatedAt) return send(res, 428, { error: "If-Match with the case updatedAt value is required." });
    const updated = { ...prior, ...safeCase(await body(req), prior), updatedAt: new Date().toISOString() };
    const saved = await updateCaseAndAudit(updated, auth.email, expectedUpdatedAt);
    if (saved?.conflict) return send(res, 409, { error: "This case was changed by another request. Refresh it and retry your edit." });
    if (!saved) return send(res, 404, { error: "Case not found." });
    return send(res, 200, { case: { ...saved, status: triage(saved) } });
  }
  if (match && req.method === "DELETE") {
    if (auth.role !== "admin") return send(res, 403, { error: "Admin role required." });
    const removed = await deleteCaseAndAudit(match[1], auth.email);
    if (!removed) return send(res, 404, { error: "Case not found." });
    return send(res, 200, { ok: true });
  }
  return send(res, 404, { error: "Route not found." });
}
const server = http.createServer((req, res) => {
  const allowedOrigin = process.env.ALLOWED_ORIGIN;
  if (allowedOrigin && req.headers.origin === allowedOrigin) {
    res.setHeader("access-control-allow-origin", allowedOrigin);
    res.setHeader("vary", "Origin");
  }
  route(req, res);
});
server.listen(PORT, HOST, () => {
  console.log("Partner Support API listening on http://" + HOST + ":" + PORT);
  console.log("Storage: " + (pool ? "PostgreSQL" : "local JSON prototype"));
});
async function shutdown() {
  server.close(async () => {
    if (pool) await pool.end();
    process.exit(0);
  });
}
process.on("SIGTERM", shutdown);
process.on("SIGINT", shutdown);
