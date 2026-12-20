(() => {
  const $ = id => document.getElementById(id);
  const API_DEFAULT = "http://127.0.0.1:8787";
  let apiBase = API_DEFAULT;
  let token = null;
  let user = null;
  let cases = [];
  let editing = null;
  let selected = null;

  const fields = ["summary", "appId", "impact", "repro", "expected", "actual", "observed", "changes", "notes"];
  const checks = ["reproRecorded", "expectedRecorded", "timestampRecorded", "logsRedacted"];
  const esc = value => String(value ?? "").replace(/[&<>"']/g, char => ({
    "&": "&amp;", "<": "&lt;", ">": "&gt;", '"': "&quot;", "'": "&#39;"
  })[char]);

  function message(text, isError = false) {
    const node = $("message");
    node.textContent = text;
    node.classList.toggle("error", isError);
    node.classList.toggle("hidden", !text);
  }

  async function request(path, options = {}) {
    const headers = { "content-type": "application/json", ...(options.headers || {}) };
    if (token) headers.authorization = "Bearer " + token;
    let response;
    try {
      response = await fetch(apiBase.replace(/\/+$/, "") + path, { ...options, headers });
    } catch {
      throw new Error("Cannot reach the API. Start support-api/server.mjs and check the API URL and ALLOWED_ORIGIN.");
    }
    const payload = await response.json().catch(() => ({}));
    if (!response.ok) {
      if (response.status === 401 && path !== "/api/login") signOut(false);
      throw new Error(payload.error || "Request failed (" + response.status + ").");
    }
    return payload;
  }

  function showApp() {
    $("loginPanel").classList.add("hidden");
    $("appPanel").classList.remove("hidden");
    $("identity").textContent = user.email + " · " + user.role;
    $("topnote").textContent = "API CONNECTED\n" + user.role.toUpperCase();
    $("createPanel").classList.toggle("hidden", user.role === "viewer");
    $("sampleBtn").classList.toggle("hidden", user.role === "viewer");
    render();
  }

  function signOut(callApi = true) {
    const oldToken = token;
    token = null;
    user = null;
    cases = [];
    selected = null;
    editing = null;
    $("appPanel").classList.add("hidden");
    $("loginPanel").classList.remove("hidden");
    $("topnote").textContent = "AUTHENTICATION REQUIRED";
    $("identity").textContent = "";
    $("caseList").innerHTML = '<div class="empty">Sign in to load support cases.</div>';
    $("caseDetail").classList.add("hidden");
    if (callApi && oldToken) {
      fetch(apiBase.replace(/\/+$/, "") + "/api/logout", {
        method: "POST", headers: { authorization: "Bearer " + oldToken }
      }).catch(() => {});
    }
  }

  async function login(event) {
    event.preventDefault();
    message("");
    apiBase = $("apiUrl").value.trim() || API_DEFAULT;
    try {
      const result = await request("/api/login", {
        method: "POST",
        body: JSON.stringify({ email: $("email").value.trim(), password: $("password").value })
      });
      token = result.token;
      user = result.user;
      $("password").value = "";
      await refresh();
      showApp();
      message("Signed in. Session token is held in memory only.");
    } catch (error) {
      message(error.message, true);
    }
  }

  async function refresh() {
    const [me, result] = await Promise.all([request("/api/me"), request("/api/cases")]);
    user = me;
    cases = result.cases;
    render();
  }

  function statusClass(status) {
    return status === "Needs information" ? "needs" :
      status === "Investigating" ? "investigating" :
      status === "Ready to escalate" ? "ready" : "resolved";
  }

  function render() {
    const counts = { "Needs information": 0, "Investigating": 0, "Ready to escalate": 0, "Resolved": 0 };
    cases.forEach(item => counts[item.status] = (counts[item.status] || 0) + 1);
    $("total").textContent = cases.length;
    $("needs").textContent = counts["Needs information"];
    $("investigating").textContent = counts.Investigating;
    $("closed").textContent = counts["Ready to escalate"] + counts.Resolved;

    const query = $("search").value.toLowerCase();
    const filter = $("filter").value;
    const visible = cases.filter(item =>
      (filter === "all" || item.status === filter) &&
      [item.id, item.summary, item.appId, item.notes].join(" ").toLowerCase().includes(query)
    );
    $("caseList").innerHTML = visible.length ? visible.map(item =>
      '<article class="case" data-id="' + esc(item.id) + '" tabindex="0" role="button">' +
      '<div class="case-head"><div><h4>' + esc(item.summary) + '</h4>' +
      '<div class="meta">' + esc(item.id) + ' · App ' + esc(item.appId) + ' · ' + esc(item.impact) +
      '</div></div><span class="pill ' + statusClass(item.status) + '">' + esc(item.status) +
      '</span></div></article>'
    ).join("") : '<div class="empty">No matching cases.</div>';

    document.querySelectorAll(".case").forEach(element => {
      element.addEventListener("click", () => showDetail(element.dataset.id));
      element.addEventListener("keydown", event => {
        if (event.key === "Enter" || event.key === " ") {
          event.preventDefault();
          showDetail(element.dataset.id);
        }
      });
    });
    if (selected) showDetail(selected);
  }

  function formData() {
    const data = {};
    fields.forEach(key => data[key] = $(key).value.trim());
    checks.forEach(key => data[key] = $(key).checked);
    data.reproRecorded = data.reproRecorded || !!data.repro;
    data.expectedRecorded = data.expectedRecorded || !!(data.expected && data.actual);
    data.timestampRecorded = data.timestampRecorded || !!data.observed;
    data.resolved = editing ? !!cases.find(item => item.id === editing)?.resolved : false;
    return data;
  }

  function fill(item) {
    fields.forEach(key => $(key).value = item[key] ?? "");
    checks.forEach(key => $(key).checked = !!item[key]);
  }

  function clearForm() {
    editing = null;
    $("caseForm").reset();
    $("formTitle").textContent = "Create support case";
    $("saveBtn").textContent = "Save case";
    $("cancelBtn").classList.add("hidden");
  }

  async function saveCase(event) {
    event.preventDefault();
    message("");
    const data = formData();
    if (!/^\d{1,20}$/.test(data.appId)) return message("App ID must contain 1–20 digits.", true);
    if (!data.impact) return message("Select the impact scope.", true);
    try {
      if (editing) {
        const current = cases.find(item => item.id === editing);
        if (!current) throw new Error("Case is no longer available. Refresh and try again.");
        await request("/api/cases/" + editing, {
          method: "PUT",
          headers: { "if-match": '"' + current.updatedAt + '"' },
          body: JSON.stringify(data)
        });
      }
      else await request("/api/cases", { method: "POST", body: JSON.stringify(data) });
      clearForm();
      await refresh();
      message("Case saved to the support API.");
    } catch (error) { message(error.message, true); }
  }

  function showDetail(id) {
    selected = id;
    const item = cases.find(entry => entry.id === id);
    if (!item) return;
    const box = $("caseDetail");
    box.classList.remove("hidden");
    const canEdit = user.role === "admin" || user.role === "agent";
    const canDelete = user.role === "admin";
    box.innerHTML =
      '<div class="case-head"><h4>' + esc(item.id) + ' · Case details</h4><span class="pill ' +
      statusClass(item.status) + '">' + esc(item.status) + '</span></div>' +
      '<p><strong>Summary:</strong> ' + esc(item.summary) +
      '\n<strong>Impact:</strong> ' + esc(item.impact) +
      '\n<strong>First observed:</strong> ' + esc(item.observed || "Not recorded") +
      '\n<strong>Expected:</strong> ' + esc(item.expected || "Not recorded") +
      '\n<strong>Actual:</strong> ' + esc(item.actual || "Not recorded") +
      '\n<strong>Reproduction:</strong> ' + esc(item.repro || "Not recorded") +
      '\n<strong>Notes:</strong> ' + esc(item.notes || "None") +
      '\n<strong>Created by:</strong> ' + esc(item.createdBy || "Unknown") + '</p>' +
      '<ul><li>Recent changes reviewed: ' + (item.changes === "yes" ? "Yes" : "No") +
      '</li><li>Logs redacted: ' + (item.logsRedacted ? "Yes" : "No") +
      '</li><li>Root cause: Not asserted by this prototype</li></ul>' +
      '<div class="actions">' +
      (canEdit ? '<button class="btn secondary" id="editCase">Edit</button><button class="btn secondary" id="resolveCase">' + (item.resolved ? "Reopen" : "Mark resolved") + '</button>' : '') +
      (canDelete ? '<button class="btn danger" id="deleteCase">Delete</button>' : '') +
      '</div>';
    if (canEdit) {
      $("editCase").onclick = () => {
        editing = item.id; fill(item);
        $("formTitle").textContent = "Edit " + item.id;
        $("saveBtn").textContent = "Update case";
        $("cancelBtn").classList.remove("hidden");
        window.scrollTo({ top: 0, behavior: "smooth" });
      };
      $("resolveCase").onclick = async () => {
        try {
          const updated = { ...item, resolved: !item.resolved };
          await request("/api/cases/" + item.id, {
            method: "PUT",
            headers: { "if-match": '"' + item.updatedAt + '"' },
            body: JSON.stringify(updated)
          });
          await refresh();
          message("Case status updated.");
        } catch (error) { message(error.message, true); }
      };
    }
    if (canDelete) $("deleteCase").onclick = async () => {
      if (!confirm("Permanently delete this case?")) return;
      try {
        await request("/api/cases/" + item.id, { method: "DELETE" });
        selected = null;
        $("caseDetail").classList.add("hidden");
        await refresh();
        message("Case deleted.");
      } catch (error) { message(error.message, true); }
    };
  }

  $("loginForm").addEventListener("submit", login);
  $("caseForm").addEventListener("submit", saveCase);
  $("resetBtn").addEventListener("click", clearForm);
  $("cancelBtn").addEventListener("click", clearForm);
  $("search").addEventListener("input", render);
  $("filter").addEventListener("change", render);
  $("logoutBtn").addEventListener("click", () => signOut(true));
  $("refreshBtn").addEventListener("click", async () => {
    try { await refresh(); message("Cases refreshed."); }
    catch (error) { message(error.message, true); }
  });
  $("exportBtn").addEventListener("click", () => {
    const blob = new Blob([JSON.stringify({ exportedAt: new Date().toISOString(), cases }, null, 2)], { type: "application/json" });
    const url = URL.createObjectURL(blob);
    const anchor = document.createElement("a");
    anchor.href = url; anchor.download = "partner-support-cases.json"; anchor.click();
    URL.revokeObjectURL(url);
  });
  $("sampleBtn").addEventListener("click", async () => {
    if (user.role === "viewer") return message("Viewer accounts cannot create cases.", true);
    const sample = {
      summary: "Application launch fails after recent update", appId: "480", impact: "Multiple users",
      repro: "1. Launch the application.\n2. Observe exit before the main menu.",
      expected: "Main menu loads.", actual: "Application exits during startup.",
      observed: "2026-12-13T09:30", changes: "yes",
      notes: "Fictional example. Root cause not confirmed.",
      reproRecorded: true, expectedRecorded: true, timestampRecorded: true, logsRedacted: true, resolved: false
    };
    try {
      await request("/api/cases", { method: "POST", body: JSON.stringify(sample) });
      await refresh(); message("Fictional sample case created on the API.");
    } catch (error) { message(error.message, true); }
  });

  $("apiUrl").value = API_DEFAULT;
  $("topnote").textContent = "AUTHENTICATION REQUIRED";
  $("loginPanel").classList.remove("hidden");
  $("appPanel").classList.add("hidden");
})();
