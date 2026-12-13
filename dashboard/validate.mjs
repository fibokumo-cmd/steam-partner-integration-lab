import { readFileSync } from "node:fs";
import { Script } from "node:vm";

const html = readFileSync(new URL("./index.html", import.meta.url), "utf8");
const required = ["caseForm", "caseList", "caseDetail", "exportBtn", "sampleBtn"];
if (!html.toLowerCase().includes("<!doctype html>")) {
  throw new Error("Dashboard must declare an HTML5 doctype.");
}
for (const id of required) {
  if (!html.includes('id="' + id + '"')) {
    throw new Error("Missing required dashboard element: " + id);
  }
}
const scripts = [...html.matchAll(/<script>([\s\S]*?)<\/script>/gi)];
if (scripts.length !== 1) {
  throw new Error("Expected one inline application script; found " + scripts.length + ".");
}
new Script(scripts[0][1], { filename: "dashboard-inline.js" });
console.log("Dashboard HTML structure and inline JavaScript syntax validated.");
