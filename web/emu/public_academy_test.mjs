// SPDX-License-Identifier: GPL-3.0-only
// Node-only release asset contract. Real WASM/audio/PROJECT persistence is a SEPARATE QA gate.
import assert from "node:assert/strict";
import fs from "node:fs";
import os from "node:os";
import path from "node:path";
import { pathToFileURL } from "node:url";
import { execFileSync } from "node:child_process";
import { TOUR_AMBIENT_STAGES, TOUR_LESSONS } from "./tutorial_data.mjs";

const target = process.argv[2], expected = Number(process.argv[3]);
const root = new URL("../../", import.meta.url);
const html = fs.readFileSync(new URL("./index.html", import.meta.url), "utf8");
const source = fs.readFileSync(new URL("./felucca_web.c", import.meta.url), "utf8");
const worklet = fs.readFileSync(new URL("./worklet.js", import.meta.url), "utf8");
if (!Number.isInteger(expected) || expected < 0 || expected > 10)
  throw new Error("expected stage count 0..10 required");
assert.equal(TOUR_AMBIENT_STAGES.length, 10);
assert.equal(TOUR_LESSONS.length, 12);
assert.match(html, /const TOUR_TOTAL_STAGES = 10/);
assert.match(html, /item\.disabled = !published/);
assert.match(html, /Stage " \+ \(stageIndex \+ 1\) \+ " · Coming soon/);
assert.match(html, /saved\.length === TOUR_TOTAL_STAGES/);
assert.match(html, /tourStarterInspect/);
assert.match(html, /tourStarterInspection/);
assert.match(worklet, /web_tour_starter_missing/);
assert.match(source, /EXPORT uint32_t web_tour_starter_missing/);
assert.match(source, /trk\[0\]\.p\[P_E2\] == 127/);
assert.match(source, /trk\[0\]\.p\[P_FILT\] == 0/);
assert.match(source, /trk\[0\]\.p\[P_ATK\] == 85/);
assert.match(source, /if \(missing & \(1u \| 2u\)\)/);
assert.match(source, /if \(missing & \(1u \| 4u\)\)/);
assert.match(source, /if \(missing & \(1u \| 8u\)\)/);
const dir = fs.mkdtempSync(path.join(os.tmpdir(), "caravel-public-academy-"));
try {
  for (const count of [0, 1, 10]) {
    const out = path.join(dir, "tutorial_data_" + count + ".mjs");
    const publicHtml = path.join(dir, "index_" + count + ".html");
    fs.copyFileSync(new URL("./index.html", import.meta.url), publicHtml);
    execFileSync(process.execPath, [new URL("./build_academy_bundle.mjs", import.meta.url).pathname, String(count), out, publicHtml], {
      cwd: root.pathname, stdio: "pipe"
    });
    // Overlay runs on build.sh output (already stripped). A second filtering
    // pass must be deterministic, rather than fail when the heading is gone.
    execFileSync(process.execPath, [new URL("./build_academy_bundle.mjs", import.meta.url).pathname, String(count), out, publicHtml], {
      cwd: root.pathname, stdio: "pipe"
    });
    const scrubbedHtml = fs.readFileSync(publicHtml, "utf8");
    assert.equal(scrubbedHtml.includes("INDIVIDUAL LESSONS · REFERENCE"), false);
    assert.equal(scrubbedHtml.includes('data-tour="'), false);
    assert.equal(scrubbedHtml.includes("Your first ambient track"), true);
    const text = fs.readFileSync(out, "utf8");
    assert.doesNotMatch(text, /from\s+["']\.\/tutorial_data\.mjs["']/);
    const mod = await import(pathToFileURL(out).href);
    assert.equal(mod.TOUR_AMBIENT_STAGES.length, count);
    assert.equal(mod.TOUR_LESSONS.length, 0);
    for (let i = 0; i < count; i++) {
      assert.equal(mod.TOUR_AMBIENT_STAGES[i].id, TOUR_AMBIENT_STAGES[i].id);
      assert.deepEqual(mod.TOUR_AMBIENT_STAGES[i].steps.map(s => s.id),
        TOUR_AMBIENT_STAGES[i].steps.map(s => s.id));
    }
    function strings(value, key = "", out = new Set()) {
      if (Array.isArray(value)) value.forEach(item => strings(item, key, out));
      else if (value && typeof value === "object")
        Object.entries(value).forEach(([k, v]) => strings(v, k, out));
      else if (typeof value === "string" && value.trim().length >= 8 &&
        /^(title|hook|result|instruction|caption|description|check|label|text|body|summary)$/i.test(key))
        out.add(value.trim());
      return out;
    }
    const approved = strings(TOUR_AMBIENT_STAGES.slice(0, count));
    for (const future of TOUR_AMBIENT_STAGES.slice(count)) {
      for (const marker of strings(future)) {
        if (approved.has(marker)) continue;
        assert.equal(text.includes(JSON.stringify(marker)) ||
          scrubbedHtml.includes(marker), false,
          "unreleased curriculum leaked: " + marker.slice(0, 90));
      }
    }
    assert.deepEqual(mod.TOUR_PRESETS.map(p => p.track),
      (count === 0 ? [] : count < 2 ? [0] : count < 8 ? [0,1] : [0,1,2]));
    if (target && count === expected)
      assert.equal(text, fs.readFileSync(target, "utf8"), "candidate differs from deterministic Stage " + count + " bundle");
  }
  console.log("Academy public bundle QA: stages 0/1/10 sanitized, no future-stage titles/captions/phase text, 10-slot progress and inspected non-destructive starter source PASS");
  console.log("NOT RUN: native emcc/WASM, browser, captured PROJECT save/reload or mobile audio");
} finally {
  fs.rmSync(dir, { recursive: true, force: true });
}
