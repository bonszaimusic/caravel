// SPDX-License-Identifier: GPL-3.0-only
// Offline checkpoint controller checks. Run: node web/emu/academy_checkpoint_test.mjs
// Simulates browser storage and UI; NOT a genuine WASM/PROJECT round-trip.
import assert from "node:assert/strict";
import fs from "node:fs";
import vm from "node:vm";
const html = fs.readFileSync(new URL("./index.html", import.meta.url), "utf8");
const worklet = fs.readFileSync(new URL("./worklet.js", import.meta.url), "utf8");
assert.match(worklet, /tourProjectInspect/);
assert.match(worklet, /web_test_project_used\(i\)/);
assert.match(html, /tourProjectInspection/);
const begin = "// ------------------------------------------------------------------ explicit Academy PROJECT checkpoint";
const end = "// ------------------------------------------------------------------ optional guided tour";
const section = html.slice(html.indexOf(begin), html.indexOf(end));
assert.ok(section.length > 4000);
new vm.Script(section);
function create(allowed = true, state = new Map()) {
  const controls = new Map();
  const messages = [], notices = [];
  for (const id of ["tour-checkpoint-status","tour-checkpoint-save","tour-checkpoint-restore","tour-checkpoint-undo"]) {
    controls.set(id, { textContent:"", callback:null, addEventListener(_, fn){this.callback=fn;}, click(){this.callback();} });
  }
  let permission = false;
  const ctx = vm.createContext({
    document:{getElementById(id){assert.ok(controls.has(id));return controls.get(id);}},
    localStorage:{
      getItem(k){if(!allowed)throw Error("storage unavailable");return state.get(k)??null;},
      setItem(k,v){if(!allowed)throw Error("storage unavailable");state.set(k,v);},
      removeItem(k){if(!allowed)throw Error("storage unavailable");state.delete(k);}
    },
    window:{confirm:()=>permission,alert(message){notices.push(message);}},
    atob, btoa, Date, JSON, Math,
    send(m){messages.push(m);}
  });
  vm.runInContext('const STORE="caravel-v1-emu-flash"; const TOUR_RELEASED_STAGES=1; let node=null; let tourSteps=[{stage:0}]; let tourIndex=0;',ctx);
  vm.runInContext(section,ctx);
  return {ctx,controls,messages,notices,state,permit(v){permission=v;},
    click(id){controls.get(id).click();},
    evaluate(code){return vm.runInContext(code,ctx);}};
}
const flashA=JSON.stringify({"618496": btoa(String.fromCharCode(...Array(4096).fill(17)))});
const flashB=JSON.stringify({"618496": btoa(String.fromCharCode(...Array(4096).fill(23)))});
const savedKey="caravel-v1-emu-academy-checkpoint-v1", flashKey="caravel-v1-emu-flash";
const x=create();x.state.set(flashKey,flashA);
assert.equal(x.evaluate("tourValidFlash("+JSON.stringify(flashA)+")"),true);
assert.equal(x.evaluate("tourValidFlash('{}')"),false);
assert.equal(x.evaluate("tourValidFlash('{\"99\":\"AA==\"}')"),false);
x.click("tour-checkpoint-save");
assert.equal(x.messages.length,0,"cannot save while emulator is off");
x.evaluate("node={};");
x.click("tour-checkpoint-save");
assert.equal(x.messages.at(-1).type,"tourProjectInspect");
x.evaluate("tourCaptureAfterInspection({used:0,stage:0})");
assert.equal(x.state.has(savedKey),false,"missing saved project slot blocks capture");
x.evaluate("tourCaptureAfterInspection({used:1,stage:0})");
assert.equal(x.state.has(savedKey),false,"consent denied");
x.permit(true);
x.evaluate("tourCaptureAfterInspection({used:1,stage:0})");
const checkpoint=JSON.parse(x.state.get(savedKey));
assert.equal(checkpoint.stage,1);
assert.equal(checkpoint.flash,flashA);
x.state.set(flashKey,flashB);
x.click("tour-checkpoint-restore");
assert.equal(x.state.get(flashKey),flashB,"no live replacement while emulator on");
x.evaluate("node=null;");
x.permit(false);x.click("tour-checkpoint-restore");
assert.equal(x.state.get(flashKey),flashB,"restore denied");
x.permit(true);x.click("tour-checkpoint-restore");
assert.equal(x.state.get(flashKey),flashA,"consented preboot restore");
assert.equal(x.state.get("caravel-v1-emu-academy-before-restore-v1"),flashB,"old flash backed up");
x.permit(false);x.click("tour-checkpoint-undo");
assert.equal(x.state.get(flashKey),flashA,"undo requires confirmation");
x.permit(true);x.click("tour-checkpoint-undo");
assert.equal(x.state.get(flashKey),flashB,"consented undo returns old flash");
const corrupt=create(true,new Map([[savedKey,JSON.stringify({...checkpoint,hash:"deadbeef"})],[flashKey,flashB]]));
corrupt.permit(true);corrupt.click("tour-checkpoint-restore");
assert.equal(corrupt.state.get(flashKey),flashB,"corrupt checkpoint cannot overwrite flash");
const blocked=create(false);blocked.evaluate("node={};");
blocked.click("tour-checkpoint-save");
blocked.evaluate("tourCaptureAfterInspection({used:1,stage:0})");
blocked.click("tour-checkpoint-restore");
assert.equal(blocked.messages.at(-1).type,"tourProjectInspect");
console.log("Academy checkpoint controller: syntax, consent, saved slot, invalid flash, active session, restore backup/undo, tamper and storage denial PASS");
console.log("NOT RUN: actual 1.1 emcc/WASM project save/reload, SEQ/HARMONY, browser quota or cross-session audio.");
