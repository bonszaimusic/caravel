// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 bonszaimusic
// The user manual's probe (tools/manual.py): runs scenarios on the browser build made with -DWEB_DOC=1 and reports what the
// screen shows, as the firmware drew it (the texts through gfx.c's hook, the header message, the 240 x 240 frame).
//   node web/emu/manual_probe.mjs FELUCCA.wasm REQUEST.json OUT.json
// REQUEST: {"sections": true, "imgdir": "DIR", "scenarios": [{"id": "x", "steps": [STEP, ...]}, ...]}
// Each scenario starts from a fresh power-on (erased flash, the factory project, the page the device boots to).
// STEP: ["tap", BUTTON|[BUTTONS]]  ["hold", BUTTON|[BUTTONS], ms]  ["release", ms]  ["keys", [KEY...], ms]  ["keysoff", ms]
//       ["press", [KEY...]] (down 150 ms, up 150 ms; buttons held stay held)  ["turn", KNOB, n]  ["wait", ms]
//       ["capture", NAME] (texts and message; with "png": true in the step's 3rd place, also IMGDIR/NAME.png)
// BUTTON: FX SCL ENV LFO EDIT GLO HOME SAVE ARP SEQ PLAY REC OCTDN OCTUP; KNOB: SELECT ALGO PRESETS K1..K4;
// KEY: 0 = F3 .. 26 = G5 (chromatic).
import fs from "fs";
import zlib from "zlib";
const [wasmPath, reqPath, outPath] = process.argv.slice(2);
const B = { FX: 0, SCL: 1, SEL: 1, ENV: 2, LFO: 3, EDIT: 4, GLO: 5, HOME: 6, SAVE: 7, ARP: 8, SEQ: 9, PLAY: 10, REC: 11, OCTDN: 12, OCTUP: 13 };
const EN = { SELECT: 0, ALGO: 1, PRESETS: 2, K1: 3, K2: 4, K3: 5, K4: 6 };
const req = JSON.parse(fs.readFileSync(reqPath, "utf8"));
const module = await WebAssembly.compile(fs.readFileSync(wasmPath));

function png(fb) {
  const W = 240, H = 240, raw = Buffer.alloc((W * 3 + 1) * H);
  for (let y = 0; y < H; y++) { raw[y * (W * 3 + 1)] = 0; for (let x = 0; x < W; x++) { const q = fb[y * W + x], p = ((q & 255) << 8) | (q >> 8), o = y * (W * 3 + 1) + 1 + x * 3;
    raw[o] = ((p >> 11) & 31) * 255 / 31 | 0; raw[o + 1] = ((p >> 5) & 63) * 255 / 63 | 0; raw[o + 2] = (p & 31) * 255 / 31 | 0; } }
  const crcT = new Int32Array(256).map((_, n) => { let c = n; for (let k = 0; k < 8; k++) c = c & 1 ? 0xEDB88320 ^ (c >>> 1) : c >>> 1; return c; });
  const crc = (b) => { let c = -1; for (const x of b) c = crcT[(c ^ x) & 255] ^ (c >>> 8); return (c ^ -1) >>> 0; };
  const chunk = (t, d) => { const l = Buffer.alloc(4); l.writeUInt32BE(d.length); const td = Buffer.concat([Buffer.from(t), d]); const c = Buffer.alloc(4); c.writeUInt32BE(crc(td)); return Buffer.concat([l, td, c]); };
  const ihdr = Buffer.alloc(13); ihdr.writeUInt32BE(W, 0); ihdr.writeUInt32BE(H, 4); ihdr[8] = 8; ihdr[9] = 2;
  // fixed compression level: the same frame always gives the same bytes (the manual's images are compared byte for byte)
  return Buffer.concat([Buffer.from([137, 80, 78, 71, 13, 10, 26, 10]), chunk("IHDR", ihdr), chunk("IDAT", zlib.deflateSync(raw, { level: 9 })), chunk("IEND", Buffer.alloc(0))]);
}

async function boot() {
  const { exports: ex } = await WebAssembly.instantiate(module, {});
  if (!ex.web_doc_screen) throw Error("this wasm was not built with -DWEB_DOC=1");
  ex._initialize(); ex.web_nor_erase(); ex.web_boot();
  const str = (p) => { const m = new Uint8Array(ex.memory.buffer); let e = p; while (m[e]) e++; return Buffer.from(m.subarray(p, e)).toString("latin1"); };
  const render = (ms) => { const n = Math.round(ms * 44.1); for (let k = 0; k < n; k += 128) ex.web_render(Math.min(128, n - k)); };
  render(2500);
  return { ex, str, render };
}
const mask = (names) => [].concat(names).reduce((m, n) => { if (!(n in B)) throw Error("unknown button " + n); return m | (1 << B[n]); }, 0);
const keymask = (ks) => ks.reduce((m, k) => { if (!(k >= 0 && k <= 26)) throw Error("unknown key " + k); return m | (1 << k); }, 0);

// the drawing log (felucca_web.c WEB_DOC) put together as the screen shows it: a canvas's texts at the place it was sent to,
// minus the rows it did not send; a later canvas hides the texts it covers (as tests/ui_render.c hk_blit)
function screenTexts(log) {
  let pend = [], scr = [];
  for (const line of log.split("\n")) {
    const f = line.split("\t");
    if (f[0] === "F") throw Error("the drawing log did not fit (felucca_web.c web_doc_buf)");
    if (f[0] === "B") pend = [];
    else if (f[0] === "T") pend.push({ x0: +f[1], y0: +f[2], x1: +f[3], y1: +f[4], flags: +f[5], text: f.slice(6).join("\t") });
    else if (f[0] === "U") pend.push({ x0: +f[1], y0: +f[2], x1: +f[3], y1: +f[4], flags: +f[5], face: +f[6], fg: +f[7], bg: +f[8], text: f.slice(9).join("\t") });
    else if (f[0] === "S") {
      const [x, y, r0, w, h] = f.slice(1).map(Number);
      const top = y + r0, bot = y + h;
      scr = scr.filter((t) => { const cx = (t.x0 + t.x1) / 2, cy = (t.y0 + t.y1) / 2; return !(cx >= x && cx < x + w && cy >= top && cy < bot); });
      for (const t of pend) {
        if (t.y1 <= r0 || t.y0 >= h) continue;
        scr.push({ ...t, x0: t.x0 + x, x1: t.x1 + x, y0: t.y0 + y, y1: t.y1 + y, flags: t.flags | (t.y0 < r0 || t.y1 > h ? 2 : 0) });
      }
    }
  }
  return scr.sort((a, b) => a.y0 - b.y0 || a.x0 - b.x0);
}

const out = { results: {} };
if (req.sections) { const { ex, str } = await boot(); out.sections = str(ex.web_doc_sections()); }
if (req.pagemap) { const { ex, str, render } = await boot(); render(400); out.pagemap = str(ex.web_doc_pagemap()); }
for (const sc of req.scenarios || []) {
  const { ex, str, render } = await boot();
  let held = 0;
  const rows = [];
  const capture = (name, withPng) => {
    const msg = str(ex.web_doc_msg());
    const texts = screenTexts(str(ex.web_doc_screen()));
    const row = { name, msg, texts, where: ex.web_doc_where ? str(ex.web_doc_where()) : "" };
    if (withPng) {
      render(120);
      const file = `${req.imgdir}/${name}.png`;
      fs.mkdirSync(req.imgdir, { recursive: true });
      fs.writeFileSync(file, png(new Uint16Array(ex.memory.buffer, ex.web_screen(), 240 * 240)));
      row.png = file;
    }
    rows.push(row);
  };
  for (const st of sc.steps) {
    const [op, a, b] = st;
    if (op === "tap") { ex.web_buttons(held | mask(a)); render(70); ex.web_buttons(held); render(160); }
    else if (op === "hold") { held |= mask(a); ex.web_buttons(held); render(b || 800); }
    else if (op === "release") { held = 0; ex.web_buttons(0); render(a || 200); }
    else if (op === "keys") { ex.web_keys(keymask(a)); render(b || 200); }
    else if (op === "keysoff") { ex.web_keys(0); render(a || 100); }
    else if (op === "press") { ex.web_keys(keymask(a)); render(150); ex.web_keys(0); render(150); }
    else if (op === "turn") { if (!(a in EN)) throw Error("unknown knob " + a); for (let i = 0; i < Math.abs(b); i++) { ex.web_enc(EN[a], Math.sign(b)); render(40); } render(60); }
    else if (op === "wait") render(a);
    else if (op === "capture") capture(a, b === true);
    else throw Error("unknown step " + op);
  }
  out.results[sc.id] = rows;
}
fs.writeFileSync(outPath, JSON.stringify(out));
