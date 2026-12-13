import { readFileSync } from "node:fs";
import { Script } from "node:vm";

const html = readFileSync(new URL("./index.html", import.meta.url), "utf8");
const required = ["loginPanel", "loginForm", "apiUrl", "createPanel", "caseForm", "caseList", "caseDetail", "exportBtn", "sampleBtn", "logoutBtn"];
if (!html.toLowerCase().includes("<!doctype html>")) throw new Error("Missing HTML5 doctype.");
for (const id of required) if (!html.includes('id="' + id + '"')) throw new Error("Missing dashboard element: " + id);
if (!html.includes('<script src="./app.js" defer></script>')) throw new Error("Dashboard must load the external app.js module.");
const js = readFileSync(new URL("./app.js", import.meta.url), "utf8");
new Script(js, { filename: "dashboard/app.js" });
console.log("Dashboard HTML structure and application JavaScript syntax validated.");
