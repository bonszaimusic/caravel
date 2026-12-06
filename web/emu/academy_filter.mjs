// SPDX-License-Identifier: GPL-3.0-only
// Public Academy overlay adapter. A missing marker is deliberately NOT a release.
// Usage: node web/emu/academy_filter.mjs <academy-release.json> <build/emu>
import fs from "node:fs";
import path from "node:path";
import { fileURLToPath } from "node:url";
import { execFileSync } from "node:child_process";

const [markerPath, outputDir] = process.argv.slice(2);
if (!markerPath || !outputDir) throw new Error("Usage: academy_filter.mjs <marker.json> <build/emu>");
const marker = JSON.parse(fs.readFileSync(markerPath, "utf8"));
const released = marker.released;
if (!Array.isArray(released) || released.length === 0 ||
    released.some((n) => !Number.isInteger(n) || n < 1 || n > 10) ||
    new Set(released).size !== released.length)
  throw new Error("Marker must contain a nonempty, unique list of stage IDs 1..10");
// The existing UI indexes a released prefix. Refuse sparse or out-of-order
// releases instead of accidentally exposing an unrelated stage.
if (released.some((n, index) => n !== index + 1))
  throw new Error("Academy releases must be a consecutive prefix [1, ..., N]");
const dir = path.resolve(outputDir);
const html = path.join(dir, "index.html");
const data = path.join(dir, "tutorial_data.mjs");
if (!fs.existsSync(html) || !fs.existsSync(data))
  throw new Error("build.sh must produce the emulator HTML and tutorial data first");
const builder = path.join(path.dirname(fileURLToPath(import.meta.url)), "build_academy_bundle.mjs");
execFileSync(process.execPath, [builder, String(released.length), data, html], { stdio: "inherit" });
// This file is a build adapter, not a publish operation. The overlay performs
// separate inlining and checks the final HTML for unpublished strings.
console.log("Academy overlay filter: released stages " + released.join(",") + "; no deployment performed");
