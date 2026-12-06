// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 bonszaimusic
// Private source -> explicitly scoped public-stage data. NEVER export private future stages.
// Usage: node web/emu/build_academy_bundle.mjs 1 build/emu/tutorial_data.mjs
import fs from "node:fs";
import path from "node:path";
import { TOUR_AMBIENT_STAGES, TOUR_LESSONS, TOUR_PRESETS } from "./tutorial_data.mjs";

const raw = process.argv[2];
const target = process.argv[3];
const htmlTarget = process.argv[4] || null;
if (!/^([0-9]|10)$/.test(raw || "") || !target)
  throw new Error("Specify explicit count 0..10 and output path (0 is public default)");
const released = Number(raw);
if (TOUR_AMBIENT_STAGES.length !== 10)
  throw new Error("Expected ten source stages before public filtering");
const stages = TOUR_AMBIENT_STAGES.slice(0, released);
const maxTrack = released === 0 ? -1 : released >= 8 ? 2 : released >= 2 ? 1 : 0;
const presets = TOUR_PRESETS.filter((p) => p.track <= maxTrack);
// Reference lessons are independent educational assets, not implicitly approved
// by releasing an ambient-route stage. They must receive a separate release decision.
const lessons = [];
const output = [
  "// SPDX-License-Identifier: GPL-3.0-only",
  "// GENERATED public Academy data; never edit. Source is in the private build.",
  "// Public release stage count: " + released,
  "export const TOUR_AMBIENT_STAGES = " + JSON.stringify(stages, null, 2) + ";",
  "export const TOUR_LESSONS = " + JSON.stringify(lessons) + ";",
  "export const TOUR_PRESETS = " + JSON.stringify(presets, null, 2) + ";",
  "",
].join("\n");
// Compare ONLY private-only curriculum strings. Generic wording shared with an
// approved stage is not a leak. Recursively check phase metadata and every step's
// title, instruction, caption and explanatory text, not just stage headlines.
// Check rendered module contents AFTER serialisation to catch escaping differences.
function curriculumStrings(value, key = "", found = new Set()) {
  if (Array.isArray(value)) {
    for (const item of value) curriculumStrings(item, key, found);
  } else if (value && typeof value === "object") {
    for (const [name, item] of Object.entries(value))
      curriculumStrings(item, name, found);
  } else if (typeof value === "string" &&
      /^(title|hook|result|instruction|caption|description|check|label|text|body|summary)$/i.test(key) &&
      value.trim().length >= 8) {
    found.add(value.trim());
  }
  return found;
}
const approvedText = curriculumStrings(stages);
const publicHtml = htmlTarget ? fs.readFileSync(htmlTarget, "utf8") : "";
for (const future of TOUR_AMBIENT_STAGES.slice(released)) {
  for (const marker of curriculumStrings(future)) {
    if (approvedText.has(marker)) continue;
    if (output.includes(JSON.stringify(marker)) || publicHtml.includes(marker))
      throw new Error("Unreleased curriculum string leaked: " + marker.slice(0, 90));
  }
}
fs.mkdirSync(path.dirname(target), { recursive: true });
fs.writeFileSync(target, output, "utf8");
if (htmlTarget) {
  let html = fs.readFileSync(htmlTarget, "utf8");
  const start = html.indexOf("  <h3>INDIVIDUAL LESSONS · REFERENCE</h3>");
  const end = html.indexOf("</section>", start);
  if (start >= 0 && end > start) {
    // Fresh build: keep the enclosing section, remove unpublished lesson tiles.
    html = html.slice(0, start) + html.slice(end);
  } else if (start >= 0 || html.includes('data-tour="')) {
    // Fail closed on an unexpected/partially scrubbed HTML layout.
    throw new Error("Unable to strip unreleased reference lessons from public page");
  }
  // build.sh already strips reference tiles on public builds. The overlay
  // filter runs AFTER build.sh and must accept that already-sanitized HTML.
  if (html.includes('data-tour="') || html.includes("INDIVIDUAL LESSONS · REFERENCE"))
    throw new Error("Public page retains unpublished reference lessons");
  fs.writeFileSync(htmlTarget, html, "utf8");
}

if (!fs.readFileSync(target, "utf8").includes("export const TOUR_AMBIENT_STAGES"))
  throw new Error("Public module missing");
console.log("Academy public data bundle: " + released +
  " released / " + TOUR_AMBIENT_STAGES.length + " planned; " +
  stages.reduce((n, s) => n + s.steps.length, 0) + " published steps; " +
  Buffer.byteLength(output) + " bytes; no future-stage strings");
