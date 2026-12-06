/* SPDX-License-Identifier: GPL-3.0-only */
/* Package private demo sessions into a separate copy of the built emulator. */
import fs from 'node:fs';
import assert from 'node:assert/strict';
import {storeSectors} from '../build/emu-shimmer-dual/worklet.js';

const demos = {
  eclipse: {name:'ECLIPSE', slot:0, values:[1,0,70,100,115,110,107,120,112,3,2,0,0,1,1]},
  constellation: {name:'CONSTELLATION', slot:1, values:[1,0,68,112,111,78,78,125,124,3,1,0,0,1,1]},
  hadal: {name:'HADAL', slot:2, values:[1,1,62,77,116,121,122,96,96,3,2,0,0,1,1]}
};
const build = new URL("../build/emu-shimmer-dual/", import.meta.url);
const nor = fs.readFileSync('projects/dual-demo-bank.nor');
const sectors = Object.fromEntries(Object.entries(storeSectors(nor)).map(([offset,data])=>[offset,Buffer.from(data).toString('base64')]));
fs.cpSync(build,'emulator',{recursive:true});
fs.writeFileSync('emulator/dual-shimmer-demos.json',JSON.stringify({demos,sectors}));

const wasm = fs.readFileSync('emulator/felucca.wasm');
const {instance:{exports:ex}}=await WebAssembly.instantiate(wasm, {});
ex._initialize();
ex.web_nor_erase();
new Uint8Array(ex.memory.buffer,ex.web_nor(),nor.length).set(nor);
ex.web_boot();
for(const demo of Object.values(demos)){
    assert.equal(ex.web_home_load(demo.slot),1);
    const len=ex.web_home_export(demo.slot);
    assert.equal(len,6144);
    fs.writeFileSync(`projects/${demo.name}.bin`,Buffer.from(new Uint8Array(ex.memory.buffer,ex.web_home_project_buf(),len)));
    const [on,a,bloom,tone,feed,...rest] = demo.values;
    const semitones = [12,7,-12];
    const recipe = {name:demo.name, on:!!on, shiftA:semitones[a], shiftB:semitones[rest[5]],
        bloom,tone,feed,intensityDb:rest[4], tracks:rest.slice(0,4).map((send,i)=>({send,bus:rest[6+i]?'B':'A'}))};
    fs.writeFileSync(`projects/${demo.name}-SHIMMER.json`,JSON.stringify(recipe,null,2)+'\n');
    console.log(`${demo.name}: native project loaded and exported, ${len} bytes`);
}

const index='emulator/index.html';
let page=fs.readFileSync(index,'utf8');
const store='const STORE = "caravel-v1-shimmer-dual-emu-flash",';
assert.ok(page.includes(store));
page=page.replace(store,`const demoId = new URLSearchParams(location.search).get("demo");
const demoKey = ["eclipse", "constellation", "hadal"].includes(demoId) ? demoId : null;
const STORE = "caravel-v1-shimmer-dual-emu-flash" + (demoKey ? "-demo-" + demoKey : ""),`);
page=page.replace('<h2 id="shimmer-title">SHIMMER · AUDIO PROBE</h2>',
`<h2 id="shimmer-title">SHIMMER · AUDIO PROBE</h2>
  <p><a href="?demo=eclipse">ECLIPSE</a> · <a href="?demo=constellation">CONSTELLATION</a> · <a href="?demo=hadal">HADAL</a></p>
  <p id="shimmer-demo" hidden></p>
  <p id="shimmer-demo-compare" hidden><a data-audition="hall">Hall</a> · <a data-audition="single">Single</a> · <a data-audition="dual">Dual</a></p>`);
page=page.replace('    const [wasm] = await Promise.all([',`    const bank = demoKey ? fetch("./dual-shimmer-demos.json").then(r => {
      if (!r.ok) throw Error("Demo bank: " + r.status);
      return r.json();
    }) : null;
    const [wasm, bundle] = await Promise.all([`);
page=page.replace('      ac.audioWorklet.addModule("worklet.js")]);',
`      bank, ac.audioWorklet.addModule("worklet.js")]);
    const originalDemo = bundle?.demos[demoKey];
    const auditionMode = new URLSearchParams(location.search).get("mode");
    const demo = originalDemo ? {...originalDemo, values:[...originalDemo.values]} : null;
    if (demo && auditionMode === "hall") demo.values[0] = 0;
    if (demo && auditionMode === "single") demo.values.fill(0, 11, 15);
    let sectors = loadFlash();
    if (demo) {
      setMaster(590);
      drawKnob(knobs.find(k => k.role === "master"));
      if (!Object.keys(sectors).length) sectors = Object.fromEntries(Object.entries(bundle.sectors)
        .map(([off, b64]) => [off, Uint8Array.from(atob(b64), c => c.charCodeAt(0))]));
      const label = document.getElementById("shimmer-demo");
      const selectedMode = auditionMode === "hall" ? "Hall" : auditionMode === "single" ? "Single" : "Dual";
      label.textContent = demo.name + " · " + selectedMode + " · Press PLAY to start the sequence.";
      const links = document.getElementById("shimmer-demo-compare");
      links.hidden = false;
      links.querySelectorAll("a").forEach(link => {
        link.href = "?demo=" + demoKey + "&mode=" + link.dataset.audition;
      });
      label.hidden = false;
      shimmerPanel.querySelectorAll("[data-shm]").forEach(el => {
        const field = Number(el.dataset.shm), value = demo.values[field];
        if (value === undefined) return;
        if (el.type === "checkbox") el.checked = Boolean(value);
        else el.value = String(value);
        const out = shimmerPanel.querySelector(\`[data-shm-out="\${field}"]\`);
        if (field === 9) {
          const level = (value ? "+" : "") + value + " dB";
          if (out) out.value = level;
          el.setAttribute("aria-valuetext", level);
        } else if (out) out.value = Math.round(value * 100 / (field === 2 ? 100 : 127)) + "%";
      });
    }`);
page=page.replace('sectors: loadFlash(), master: masterValue','sectors, master: masterValue, demo');
assert.ok(page.includes('const originalDemo = bundle?.demos[demoKey]') && page.includes('sectors, master: masterValue, demo'));
fs.writeFileSync(index,page);
const worklet='emulator/worklet.js';
const js=fs.readFileSync(worklet,'utf8').replace('          ex.web_boot();',
`          ex.web_boot();
          if (m.demo) {
            if (!ex.web_shimmer_set || !ex.web_home_load(m.demo.slot)) throw Error("SHIMMER demo load failed");
            m.demo.values.forEach((value, field) => ex.web_shimmer_set(field, value));
          }`);
assert.ok(js.includes('ex.web_home_load(m.demo.slot)'));
fs.writeFileSync(worklet,js);
