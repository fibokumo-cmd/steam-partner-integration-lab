import http from "node:http";
import { randomBytes, randomUUID, scrypt as scryptCallback, timingSafeEqual, createHash } from "node:crypto";
import { promisify } from "node:util";
import { mkdir, readFile, writeFile } from "node:fs/promises";
import path from "node:path";
import pg from "pg";
const { Pool } = pg;

const scrypt = promisify(scryptCallback);
const PORT = Number(process.env.PORT || 8787);
const HOST = process.env.HOST || "127.0.0.1";
const DATA_DIR = path.resolve(process.env.DATA_DIR || "./data");
const DATA_FILE = path.join(DATA_DIR, "cases.json");
const pool = process.env.DATABASE_URL ? new Pool({ connectionString: process.env.DATABASE_URL, ssl: process.env.PGSSL === "true" ? { rejectUnauthorized: true } : undefined, max: 5, connectionTimeoutMillis: 5000 }) : null;
const SESSION_TTL_MS = 30 * 60 * 1000;
const MAX_BODY = 32 * 1024;
const sessions = new Map();
const loginAttempts = new Map();

const users = [
  ["SUPPORT_ADMIN_EMAIL", "SUPPORT_ADMIN_PASSWORD", "admin"],
  ["SUPPORT_AGENT_EMAIL", "SUPPORT_AGENT_PASSWORD", "agent"],
  ["SUPPORT_VIEWER_EMAIL", "SUPPORT_VIEWER_PASSWORD", "viewer"]
].flatMap(([emailKey, passwordKey, role]) => {
  const email = process.env[emailKey]?.trim().toLowerCase();
  const password = process.env[passwordKey];
  return email && password ? [{ email, password, role }] : [];
});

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

async function loadCases() {
  if (pool) {
    await pool.query(`CREATE TABLE IF NOT EXISTS support_cases (id UUID PRIMARY KEY, payload JSONB NOT NULL, created_at TIMESTAMPTZ NOT NULL DEFAULT NOW())`);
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
let cases = await loadCases();
let writeQueue = Promise.resolve();
function persist() {
  writeQueue = writeQueue.then(async () => {
    if (!pool) {
      await writeFile(DATA_FILE, JSON.stringify(cases, null, 2), { mode: 0o600 });
      return;
    }
    const client = await pool.connect();
    try {
      await client.query("BEGIN");
      await client.query("DELETE FROM support_cases");
      for (const item of cases) {
        await client.query(
          "INSERT INTO support_cases (id, payload, created_at) VALUES ($1, $2::jsonb, $3)",
          [item.id, JSON.stringify(item), item.createdAt]
        );
      }
      await client.query("COMMIT");
    } catch (error) {
      await client.query("ROLLBACK");
      throw error;
    } finally {
      client.release();
    }
  });
  return writeQueue;
}
const audit = [];
function recordAudit(actor, action, caseId) {
  audit.push({ at: new Date().toISOString(), actor, action, caseId });
  if (audit.length > 500) audit.shift();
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
  try { return raw ? JSON.parse(raw) : {}; }
  catch { throw Object.assign(new Error("Invalid JSON body"), { status: 400 }); }
}
function tokenHash(token) {
  return createHash("sha256").update(token).digest("hex");
}
function authenticate(req) {
  const header = req.headers.authorization || "";
  if (!header.startsWith("Bearer ")) return null;
  const token = header.slice(7);
  const key = tokenHash(token);
  const session = sessions.get(key);
  if (!session) return null;
  if (session.expiresAt <= Date.now()) { sessions.delete(key); return null; }
  session.expiresAt = Date.now() + SESSION_TTL_MS;
  return session;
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
  if (req.method === "OPTIONS") { res.writeHead(204, { "access-control-allow-methods": "GET,POST,PUT,DELETE,OPTIONS", "access-control-allow-headers": "authorization,content-type" }); return res.end(); }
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
    const attempt = loginAttempts.get(ip) || { count: 0, resetAt: Date.now() + 10 * 60 * 1000 };
    if (attempt.resetAt < Date.now()) { attempt.count = 0; attempt.resetAt = Date.now() + 10 * 60 * 1000; }
    if (attempt.count >= 8) return send(res, 429, { error: "Too many login attempts. Try again later." });
    const input = await body(req);
    const email = typeof input.email === "string" ? input.email.trim().toLowerCase() : "";
    const password = typeof input.password === "string" ? input.password : "";
    const record = passwordHashes.get(email);
    let valid = false;
    if (record) {
      const candidate = await scrypt(password, record.salt, 64);
      valid = timingSafeEqual(candidate, record.hash);
    }
    if (!valid) {
      attempt.count++; loginAttempts.set(ip, attempt);
      return send(res, 401, { error: "Invalid email or password." });
    }
    loginAttempts.delete(ip);
    const token = randomBytes(32).toString("base64url");
    sessions.set(tokenHash(token), { email, role: record.role, expiresAt: Date.now() + SESSION_TTL_MS });
    recordAudit(email, "login", null);
    return send(res, 200, { token, expiresInSeconds: SESSION_TTL_MS / 1000, user: { email, role: record.role } });
  }
  if (url.pathname === "/api/logout" && req.method === "POST") {
    const auth = authenticate(req);
    if (!auth) return send(res, 401, { error: "Authentication required." });
    const key = tokenHash(req.headers.authorization.slice(7));
    sessions.delete(key); recordAudit(auth.email, "logout", null);
    return send(res, 200, { ok: true });
  }
  const auth = authenticate(req);
  if (!auth) return send(res, 401, { error: "Authentication required." });
  if (url.pathname === "/api/me" && req.method === "GET") return send(res, 200, { email: auth.email, role: auth.role });
  if (url.pathname === "/api/audit" && req.method === "GET") {
    if (auth.role !== "admin") return send(res, 403, { error: "Admin role required." });
    return send(res, 200, { entries: audit });
  }
  if (url.pathname === "/api/cases" && req.method === "GET") {
    return send(res, 200, { cases: cases.map(c => ({ ...c, status: triage(c) })) });
  }
  if (url.pathname === "/api/cases" && req.method === "POST") {
    if (!["admin", "agent"].includes(auth.role)) return send(res, 403, { error: "Agent or admin role required." });
    const input = await body(req);
    const now = new Date().toISOString();
    const c = { ...safeCase(input), id: randomUUID(), createdAt: now, updatedAt: now, createdBy: auth.email };
    cases.unshift(c); await persist(); recordAudit(auth.email, "case.created", c.id);
    return send(res, 201, { case: { ...c, status: triage(c) } });
  }
  const match = url.pathname.match(/^\/api\/cases\/([0-9a-f-]{36})$/i);
  if (match && req.method === "PUT") {
    if (!["admin", "agent"].includes(auth.role)) return send(res, 403, { error: "Agent or admin role required." });
    const index = cases.findIndex(c => c.id === match[1]);
    if (index < 0) return send(res, 404, { error: "Case not found." });
    const updated = { ...cases[index], ...safeCase(await body(req), cases[index]), updatedAt: new Date().toISOString() };
    cases[index] = updated; await persist(); recordAudit(auth.email, "case.updated", updated.id);
    return send(res, 200, { case: { ...updated, status: triage(updated) } });
  }
  if (match && req.method === "DELETE") {
    if (auth.role !== "admin") return send(res, 403, { error: "Admin role required." });
    const index = cases.findIndex(c => c.id === match[1]);
    if (index < 0) return send(res, 404, { error: "Case not found." });
    const [removed] = cases.splice(index, 1); await persist(); recordAudit(auth.email, "case.deleted", removed.id);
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
