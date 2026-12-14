CREATE TABLE IF NOT EXISTS support_sessions (
  token_hash CHAR(64) PRIMARY KEY,
  email TEXT NOT NULL,
  role TEXT NOT NULL CHECK (role IN ('admin', 'agent', 'viewer')),
  expires_at TIMESTAMPTZ NOT NULL,
  created_at TIMESTAMPTZ NOT NULL DEFAULT NOW()
);
CREATE INDEX IF NOT EXISTS support_sessions_expires_at_idx ON support_sessions (expires_at);

CREATE TABLE IF NOT EXISTS login_rate_limits (
  ip_address TEXT PRIMARY KEY,
  attempt_count INTEGER NOT NULL CHECK (attempt_count >= 0),
  reset_at TIMESTAMPTZ NOT NULL,
  updated_at TIMESTAMPTZ NOT NULL DEFAULT NOW()
);
CREATE INDEX IF NOT EXISTS login_rate_limits_reset_at_idx ON login_rate_limits (reset_at);
