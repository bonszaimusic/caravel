// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 bonszaimusic
// Run: node web/emu/tutorial_test.mjs
// Offline browser-controller/DOM contract checks. Not a real WASM/audio/browser test.
import assert from "node:assert/strict";
import fs from "node:fs";
import vm from "node:vm";
import { TOUR_HARMONY, TOUR_AMBIENT_STAGES, TOUR_LESSONS, TOUR_PRESETS } from "./tutorial_data.mjs";

const html = fs.readFileSync(new URL("./index.html", import.meta.url), "utf8");
const wrapperSource = fs.readFileSync(new URL("./felucca_web.c", import.meta.url), "utf8");
const seqSource = fs.readFileSync(new URL("../../firmware/src/seq.c", import.meta.url), "utf8");
const fxSource = fs.readFileSync(new URL("../../firmware/src/fx.c", import.meta.url), "utf8");
const ensembleSource = fs.readFileSync(new URL("../../firmware/src/eng_ensemble.c", import.meta.url), "utf8");
const paramsSource = fs.readFileSync(new URL("../../firmware/src/params.c", import.meta.url), "utf8");
const tablesSource = fs.readFileSync(new URL("../../tools/gen_tables.py", import.meta.url), "utf8");
const starterImplementation = wrapperSource.slice(wrapperSource.indexOf("EXPORT void web_tour_starter("),
  wrapperSource.indexOf("EXPORT const char *web_tour_page_title("));
assert.doesNotMatch(starterImplementation, /song\\.sel\\s*=/,
  "source starter preserves whichever track is currently selected");
assert.match(wrapperSource, /EXPORT uint32_t web_tour_starter_missing/,
  "source starter checks real engine/preset/raw param state before changes");
assert.match(wrapperSource, /host_preset\(&trk\[1\], ENGI_DRONE, 5u\)/,
  "actual T2 starter loads DRONE preset 6");
// G-centered music contract: background recording is video-only, never a web-emulator audio bed.
assert.equal(TOUR_HARMONY.tonalCenter, "G");
assert.equal(TOUR_HARMONY.scale, "MIN");
assert.equal(TOUR_HARMONY.rootPc, 7);
assert.equal(TOUR_HARMONY.rootClockBpm, 70);
assert.deepEqual(TOUR_HARMONY.backgroundDrone, ["G","D"]);
assert.deepEqual(TOUR_HARMONY.chordRoots, ["G","Eb","C","Bb"]);
assert.deepEqual(TOUR_HARMONY.chordBars, [4,4,4,4]);
assert.deepEqual(TOUR_HARMONY.chordRootLcdLabels,["G","D#","C","A#"],
  "Eb/Bb root spellings match sharp-only 1.1 LCD");
assert.match(paramsSource,/N_NOTE\[\]\s*=\s*\{"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"\}/,
  "source N_NOTE displays Eb as D# and Bb as A#");

assert.equal(TOUR_HARMONY.loopInInteractiveTutorial, false);
assert.match(seqSource,/static uint32_t harmony_root_step\(/,
  "chord-root encoder uses scale-degree steps");
assert.match(seqSource,/static uint16_t harmony_mask_pitch\(/,
  "triads are derived from the active scale");
assert.match(seqSource,/1u << hdur_get\(i\)/,
  "durations are powers of two bars, including four");
assert.match(fxSource,/-64 .. 63: negative a low-pass/,
  "track FILT negative values are a source-backed low-pass");
assert.match(ensembleSource,/\{"STRING MACHINE", \{64, 0, 127, 25/,
  "STRING MACHINE initially has fully open TONE 127");
assert.match(wrapperSource,/trk\[0\]\.p\[P_E2\] = 84/,
  "opt-in T1 warm starter lowers ENSEMBLE TONE");
assert.match(wrapperSource,/trk\[0\]\.p\[P_FILT\] = -32/,
  "opt-in T1 starter uses LP 50 percent");
assert.match(wrapperSource,/trk\[0\]\.p\[P_ATK\] = 109/,
  "consented source starter has 2.71-second slow strings attack");
assert.match(ensembleSource,/\{"STRING MACHINE", \{64, 0, 127, 25, 100, 22, 0, 127\}, \{85, 90, 115, 95\}/,
  "source factory STRING MACHINE has ATK 85, REL 95");
assert.match(paramsSource,/\{"ENV", FAM_ENV, SC_TRACK, GR_ADSR/,
  "BUILD uses page ENV with K1 ATK; SHAPE is the PLAY area");
assert.ok(tablesSource.includes("10000 ** (v / 127)"),
  "actual generated time table is exponential");
assert.ok(Math.abs(Math.pow(10000,109/127)-2710.6)<2 &&
  Math.abs(Math.pow(10000,85/127)-475.5)<2,
  "raw ATTACK 85 and 109 match real LCD 476 ms and 2.71 s");
assert.deepEqual(TOUR_HARMONY.stage1Swell.targetAttack.raw,109);
assert.equal(TOUR_HARMONY.stage1Swell.highOctaveCutoffMeasured,false,
  "G4-D5 cutoff sound remains a QA condition");
assert.equal(TOUR_HARMONY.loopInInteractiveTutorial,false,
  "the video G-drone must not play in the interactive academy");
assert.equal(TOUR_HARMONY.videoPlan.maximumDurationSeconds,150,
  "phase video planning respects the owner's 2:30 maximum");

// Match the four chord shapes to the G MIN scale and seq.c's third/fifth search.
const pitchClass = {C:0,"C#":1,D:2,Eb:3,E:4,F:5,"F#":6,G:7,"G#":8,A:9,Bb:10,B:11};
const minorPcs = new Set([0,2,3,5,7,9,10]); // G natural minor
const shape = (root) => {
  const r = pitchClass[root], notes = [r];
  for (const delta of [3,4,2,5]) if (minorPcs.has((r+delta)%12)) {
    notes.push((r+delta)%12); break;
  }
  for (const delta of [7,6,8]) if (!notes.includes((r+delta)%12) &&
    minorPcs.has((r+delta)%12)) {
    notes.push((r+delta)%12); break;
  }
  return notes.map(n=>Object.keys(pitchClass).find(k=>pitchClass[k]===n)).join("-");
};
assert.deepEqual(TOUR_HARMONY.chordRoots.map(shape),TOUR_HARMONY.chordShapes,
  "G, Eb, C and Bb triads match the real algorithm over G MIN");
for (const [i,root] of TOUR_HARMONY.chordRoots.entries()) {
  const card = TOUR_AMBIENT_STAGES[5].steps.find(s=>
    s.title === "Set chord " + (i+1) + " root " + root);
  assert.ok(card && card.expected.lcdText === TOUR_HARMONY.chordRootLcdLabels[i],
    "chord " + (i+1) + " uses actual displayed LCD root spelling");
}


// All musical notes in instructions and actions must fit the G drone.
// Button verbs (FX+B4, LFO+E5 etc.) are NOT notes being played; distinguish them.
const allowedPitchKeys = new Set([...TOUR_HARMONY.musicalKeyLabels,"G2"]);
const verbs = new Set(TOUR_HARMONY.allowedCommandKeys);
for (const step of [...TOUR_AMBIENT_STAGES.flatMap(s=>s.steps),...TOUR_LESSONS.flatMap(l=>l.steps)]) {
  const fields = [step.instruction,step.caption,step.title,step.check,
    ...(step.actions||[]).map(a=>a.control)].filter(Boolean).join(" ");
  const pitchTokens = [...fields.matchAll(/\b([A-G](?:#|♯|b|♭)?[0-8])\b/g)].map(m=>m[1]);
  for (const pitch of pitchTokens) {
    const anActionKey = verbs.has(pitch) &&
      /STASIS|ELASTIC|RANDOM|JOURNEY|MOVE|hold FX|hold LFO|action|gesture/i.test(fields);
    assert.ok(allowedPitchKeys.has(pitch) || anActionKey,
      "unapproved tutorial pitch " + pitch + " in " + step.id);
  }
  assert.doesNotMatch(fields,/\bF3\b|\bF3\s*[+–-]\s*C4\b/,
    "previous F–C root/fifth must not leak into the G-centered program");
}
assert.ok(!html.includes("CaravelTutorial-Background-Loop"),
  "video-only background recording never embedded in interactive tutorial");

const begin = "// ------------------------------------------------------------------ optional guided tour\n";
const end = "// ------------------------------------------------------------------ switching on\n";
assert.equal(html.split(begin).length, 2, "tour controller marker unique");
assert.equal(html.split(end).length, 2, "emulator boot marker unique");
const tourSource = html.split(begin)[1].split(end)[0];
const moduleSource = html.split('<script type="module">')[1].split("</script>")[0];
assert.ok(moduleSource, "inline emulator script");
new vm.Script(moduleSource.replace(/^import .*;$/gm, ""));
assert.ok(html.includes("★ TUTORIALS"), "prominent launcher");
assert.ok(html.includes('aria-modal="true"'), "library is modal");
assert.ok(html.includes('id="tour-mark-stage"'), "route has checkpoint confirmation button");
assert.ok(html.includes("tourReceiveState(m.tourState)"), "worklet state reaches controller");
assert.ok(html.includes("tourReceivePageTitle(m.tourPageTitle)"), "page title reaches controller");
assert.ok(html.includes('id="tour-starter"'), "explicit starter needs opt-in");
assert.ok(html.includes('searchParams.get("stage")'), "direct stage URL entry supported");

// Only the separately confirmed, opt-in starter may send a RAM-only request.
assert.equal((tourSource.match(/send\(/g)||[]).length, 2,
  "only source starter inspection and confirmed application may send commands");
assert.match(tourSource, /send\(\{ type:"tourStarterInspect", stage \}\)/,
  "first inspect actual WASM starter prerequisites, not checkmarks");
assert.match(wrapperSource, /EXPORT uint32_t web_tour_starter_missing/,
  "read-only source status is available to the worklet");
assert.match(tourSource, /send\(\{ type:"tourStarter", stage \}\)/,
  "only explicit preset-starter dispatch; lesson steps never auto-execute");

// Validate actual panel labels: derive from ROW1, ROW2, KNOBS, WHITE/BLACK and KEYNAMES
// in the live HTML, not from the tutorial controller or a hand-made mock list.
function panelArray(name) {
  const match = html.match(new RegExp("(?:const\\s+|,\\s*)?" + name + "\\s*=\\s*(\\[[^\\]]+\\])"));
  assert.ok(match, "missing panel definition " + name);
  return JSON.parse(match[1]);
}
const row1 = panelArray("ROW1"), row2 = panelArray("ROW2"), knobs = panelArray("KNOBS");
const white = panelArray("WHITE"), black = panelArray("BLACK"), names = panelArray("KEYNAMES");
assert.match(html, /ROW2\[i\] === "PLAY" \? "STOP" : ""/, "actual PLAY sub-label");
assert.match(html, /sub \? .{0,20}n.{0,15}sub/, "actual button accessible-name composition");
assert.match(html, /keys\[k\] = \{ g, name: keyName\(k\) \}/, "actual piano names");
const keyName = (k) => names[k % 12] + (3 + Math.floor((k + 5) / 12));
const expectedNames = [...row1, ...row2.map((n) => n === "PLAY" ? "PLAY / STOP" : n),
  "OCT-", "OCT+", ...knobs, ...white.map(keyName), ...black.map(keyName)];
assert.equal(new Set(expectedNames).size, expectedNames.length, "unique real target names");
const panelNames = new Set(expectedNames);
const idsFromMarkup = [...html.matchAll(/data-tour="([^"]+)"/g)].map((match) => match[1]);
assert.equal(idsFromMarkup.length, 12, "12 reference lessons");
assert.equal(new Set(idsFromMarkup).size, 12);

let checks = 0;
const verify = (condition, message) => { assert.ok(condition,message); checks++; };

function makeSession(storageAllowed = true, sharedStore = new Map(), deepLink = null) {
  const listeners = {}, ids = {}, choices = {};
  const document = {
    activeElement: null,
    createElement: (tag) => new Element(tag),
    querySelectorAll: (query) => {
      assert.equal(query, "[data-tour]");
      return Object.values(choices);
    },
    getElementById: (id) => {
      assert.ok(ids[id], "missing element " + id);
      return ids[id];
    },
    addEventListener: (type, fn) => { listeners[type] = fn; }
  };
  class Element {
    constructor(id) {
      this.id = id;
      this.hidden = false;
      this.disabled = false;
      this.style = {};
      this.attrs = {};
      this.children = [];
      this._textContent = "";
      this.classSet = new Set();
      this.classList = {
        add: (cls) => this.classSet.add(cls),
        remove: (cls) => this.classSet.delete(cls),
        contains: (cls) => this.classSet.has(cls)
      };
      this.listeners = {};
    }
    get textContent() { return this._textContent; }
    set textContent(value) { this._textContent = value; this.children = []; }
    setAttribute(key,value) { this.attrs[key] = value; }
    getAttribute(key) { return this.attrs[key]; }
    addEventListener(type,fn) { this.listeners[type] = fn; }
    click() { this.listeners.click?.({}); }
    focus() { document.activeElement = this; }
    appendChild(element) { this.children.push(element); return element; }
    querySelectorAll(selector) {
      assert.equal(selector, "button:not([disabled])");
      return [ids["tour-library-close"], ids["tour-ambient-start"], ids["tour-route-reset"], ...Object.values(choices)]
        .filter((element) => !element.disabled);
    }
    getBoundingClientRect() {
      return this.id === "F3" ? {top:700,height:30,left:30,width:40} :
        {top:100,height:30,left:520,width:40};
    }
  }
  for (const id of ["device","start","go","tour-toggle","tour-library","tour-library-close",
    "tour-panel","tour-scrim","tour-progress","tour-mode","tour-title",
    "tour-description","tour-checkpoint","tour-mark-stage","tour-prev",
    "tour-next","tour-close","tour-all","tour-ambient-start","tour-route-reset",
    "tour-route-stages","tour-route-count","tour-state-warning","tour-caption",
    "tour-start-state","tour-hold-tip","tour-stage-link","tour-starter",
    "tour-stage-hook","tour-observed","tour-phase"]) ids[id] = new Element(id);
  ids["tour-panel"].hidden = true;
  ids["tour-library"].hidden = true;
  ids["tour-scrim"].hidden = true;
  ids["tour-checkpoint"].hidden = true;
  ids["tour-mark-stage"].hidden = true;
  ids["tour-toggle"].setAttribute("aria-expanded", "false");
  for (const id of idsFromMarkup) {
    choices[id] = new Element(id);
    choices[id].setAttribute("data-tour", id);
  }
  let hits = [];
  function makeHits() {
    hits = expectedNames.map((name) => {
      const element = new Element(name);
      element.setAttribute("aria-label", name);
      return element;
    });
    ids.device.querySelectorAll = (query) => query === ".hit.tour-target" ?
      hits.filter((element) => element.classList.contains("tour-target")) : hits;
  }
  makeHits();
  let observer;
  class MutationObserver {
    constructor(fn) { observer = fn; }
    observe() {}
  }
  const storage = {
    getItem(key) { if (!storageAllowed) throw Error("storage blocked"); return sharedStore.get(key) ?? null; },
    setItem(key, value) { if (!storageAllowed) throw Error("storage blocked"); sharedStore.set(key, value); }
  };
  const sent = [], browserWindow = { confirm: () => false, alert() {} };
  const context = vm.createContext({
    document, device: ids.device, localStorage: storage, MutationObserver,
    innerWidth: 390, innerHeight: 800, addEventListener() {},
    location: deepLink ? new URL(deepLink) : undefined,
    URL, navigator: { clipboard: { writeText: async () => {} } },
    node: {port: {postMessage() {}}}, window: browserWindow,
    send(message) { sent.push(message); }
  });
  vm.runInContext("const TOUR_AMBIENT_STAGES = "+JSON.stringify(TOUR_AMBIENT_STAGES)+";\n"+
    "const TOUR_LESSONS = "+JSON.stringify(TOUR_LESSONS)+";\n"+
    "const TOUR_PRESETS = "+JSON.stringify(TOUR_PRESETS)+";\n"+tourSource, context);
  return {ids,choices,listeners,context,sharedStore,sent,browserWindow,
    observer: () => observer(),
    rebuild: () => makeHits(),
    marked: () => hits.filter((element) => element.classList.contains("tour-target"))
  };
}
const first = makeSession();
const {ids,choices,marked} = first;
verify(ids["tour-panel"].hidden && ids["tour-library"].hidden, "off by default");
ids["tour-toggle"].click();
verify(!ids["tour-library"].hidden && ids["tour-panel"].hidden, "opens chooser first");
verify(ids["tour-ambient-start"].textContent.includes("Start"), "ambient main route shown");
verify(ids["tour-route-stages"].children.length === 10, "ten progress chips");
verify(first.context.TOUR_AMBIENT_STAGES === undefined, "top-level const stays in VM lexical scope");
// Enumerate steps inside the same VM so test exactly matches committed controller.
const allTargets = vm.runInContext(
  "TOUR_AMBIENT.steps.concat(...TOUR_LESSONS.map((x)=>x.steps)).map((x)=>x.target)", first.context);
const allStages = vm.runInContext("TOUR_AMBIENT_STAGES", first.context);
verify(TOUR_PRESETS.length === 3 && TOUR_PRESETS.map((x)=>x.name).join(",") ===
  "STRING MACHINE,CELL AIR,DEEP SUB", "three source-verified factory presets");
verify(TOUR_PRESETS.map((x)=>x.engineIndex).join(",")==="17,16,15",
  "stable engine IDs are source-verified");
const seenStepIds = new Set();
for (const [i,stage] of TOUR_AMBIENT_STAGES.entries()) {
  verify(stage.id === "stage-"+(i+1), "stable stage identity");
  verify(stage.startState.mode === "manual" && !stage.startState.automaticRestore,
    "direct entry does not fake restoring a complete project");
  verify(stage.hook.length > 0 && stage.result.length > 0, "stage hook and result");
  verify(!Object.hasOwn(stage,"audioAcceptance"),
    "uncalibrated audio threshold placeholders are removed");
  verify(stage.estimatedMinutes.min > 0 &&
    stage.estimatedMinutes.max >= stage.estimatedMinutes.min &&
    stage.estimatedMinutes.verified === false,
    "editorial stage duration is labelled as estimate");
  verify(stage.steps.at(-1).check, "manual audible/visual checkpoint remains");

  for (const [j,step] of stage.steps.entries()) {
    verify(step.id.startsWith("step-"+(i+1)+"-") && !seenStepIds.has(step.id),
      "unique stable step identity including new named ENV steps");
    seenStepIds.add(step.id);
    verify(step.caption.split(/\s+/).length <= 8, "short caption <=8 words");
    verify(step.actions.length > 0 && step.actions.every((a)=>a.do && a.control),
      "declarative control actions");
    verify(step.expected.layer === step.layer, "expected layer matches lesson");
    verify(step.instruction && !step.body, "separate instruction vs caption fields");
    for (const action of step.actions) if (action.verified)
      verify(action.evidence && action.conditionalStart,
        "measured/observed detent requires provenance and starting value");

  }
}

verify(allStages.length === 10 && allStages.every((x)=>x.steps.at(-1).check),
  "ten stages, each ends with audible/visual checkpoint");
// Local KI actual Caravel 1.1 preview review #7062464852: stage 1 uses
// LCD percentages, variable encoder acceleration and exact BUILD pages.
const firstSound = allStages[0].steps;
const stepNamed = (name) => firstSound.find(s => s.title===name);
const tone = stepNamed("Warm the strings with TONE");
const filter = stepNamed("Set a dark low-pass cutoff");
const editPage = stepNamed("Open BUILD EDIT 1");
const fxPage = stepNamed("Find persistent track FILTER");
const fxReturn = stepNamed("Open a reverb send early");
const fxAgain = stepNamed("Return to INSERT 2");
verify(firstSound.length === 16, "stage 1 adds exactly two ENV steps without renumbering old IDs");
verify(TOUR_HARMONY.reviewedStage1.audioMeasured === false,
  "actual WAV/listening measurement never claimed");
verify(editPage.expected.pageTitle==="EDIT 1" &&
  editPage.expected.lcdText.includes("REG MORPH TONE DRIFT") &&
  editPage.actions[0].until.includes("EDIT 1"),
  "EDIT 1 and REG/MORPH/TONE/DRIFT are explicit before K3");
verify(tone.expected.pageTitle==="EDIT 1" && tone.expected.lcdText.includes("66 %") &&
  tone.actions[0].until.includes("66 %") &&
  !tone.instruction.includes("84/127") && !tone.instruction.includes("raw 127"),
  "user-visible TONE goal is LCD percentage not internal raw number");
verify(tone.actions[0].startValue===127 && tone.actions[0].targetValue===84 &&
  tone.actions[0].steps===null && tone.actions[0].verified===false,
  "source raw values stay in data but detent count is deliberately not fixed");
verify(tone.actions[0].observedDetents.min===36 &&
  tone.actions[0].observedDetents.max===43 &&
  tone.actions[0].observedDetents.accelerationDependent &&
  !!tone.actions[0].observedDetents.source,
  "local KI measured 36–43 accelerated TONE detents with provenance");
verify(fxPage.expected.pageTitle==="INSERT 2" &&
  fxPage.actions[0].until.includes("INSERT 2") &&
  fxPage.actions[0].observedNavigation.pagesFromFx===8 &&
  fxPage.actions[0].observedNavigation.pageOrdinal===9,
  "FX page 9 of 10 and eight taps from FX are described");
verify(filter.expected.pageTitle==="INSERT 2" &&
  filter.expected.lcdText==="50 LP" &&
  filter.actions[0].until==="LCD 50 LP" &&
  filter.actions[0].steps===null &&
  filter.actions[0].targetValue===-32,
  "persistent track low-pass value and LCD target are correct");
verify(filter.actions[0].observedDetents.min===27 &&
  filter.actions[0].observedDetents.max===32 &&
  filter.actions[0].observedDetents.accelerationDependent &&
  !!filter.actions[0].observedDetents.source,
  "27–32 FILT detents are documented as variable observations");
verify(fxReturn.actions[0].observedNavigation.pagesFromInsert2===2 &&
  fxReturn.actions[0].until.includes("REV") &&
  fxAgain.actions[0].observedNavigation.pagesFromFx===8,
  "from INSERT 2 return to FX by two taps; reverse by eight");
verify(stepNamed("Open and close the cutoff").actions.some(a => a.until==="LCD FILT 75 LP") &&
  stepNamed("Open and close the cutoff").actions.some(a => a.until==="LCD FILT OFF") &&
  stepNamed("Open and close the cutoff").actions.some(a => a.until==="LCD FILT 50 LP"),
  "expanded cutoff sweep follows real LCD destinations, not detent counts");

// 2026-11-21 owner/real-firmware follow-up #7062922907: slow strings and
// measurable wide low-pass demo. Values are source-backed or reviewer-reported;
// no invented listening acceptance for the new G4+D5 chord.
const envOpen = firstSound.find(s=>s.id==="step-1-env-open");
const envAttack = firstSound.find(s=>s.id==="step-1-env-attack");
const chordBefore = firstSound.find(s=>s.id==="step-1-12");
const cutoffAfter = firstSound.find(s=>s.id==="step-1-14");
verify(!!envOpen && envOpen.expected.pageTitle==="ENV" &&
  envOpen.actions[0].until.includes("K1 ATK"), "real BUILD / ENV page is checked");
verify(!!envAttack && envAttack.expected.pageTitle==="ENV" &&
  envAttack.expected.lcdText==="ATK 2.71 s" &&
  envAttack.actions[0].startValue===85 &&
  envAttack.actions[0].targetValue===109 &&
  envAttack.actions[0].steps===null &&
  envAttack.actions[0].until.includes("2.71 s"),
  "ENV K1 slow swell ends at LCD 2.71 s with no fixed detent requirement");
verify(envAttack.actions[0].observedDetents.approx===24 &&
  envAttack.actions[0].observedDetents.variableWithAcceleration &&
  !!envAttack.actions[0].observedDetents.source,
  "measured uniform 24 detents are recorded as approximate only");
verify(firstSound.indexOf(envOpen)<firstSound.indexOf(chordBefore) &&
  firstSound.indexOf(envAttack)<firstSound.indexOf(chordBefore) &&
  firstSound.indexOf(envAttack)>firstSound.indexOf(envOpen),
  "ENV 2.71 s prepared before first audible G3+D4 chord");
verify(chordBefore.actions.every(a=>a.seconds>=3.5),
  "first G3-D4 note held long enough to hear the 2.71s fade-in");
verify(cutoffAfter.actions.some(a=>a.control==="G4") &&
  cutoffAfter.actions.some(a=>a.control==="D5") &&
  cutoffAfter.actions.some(a=>a.until==="LCD FILT 75 LP") &&
  cutoffAfter.actions.some(a=>a.until==="LCD FILT OFF") &&
  cutoffAfter.actions.at(-1).until==="LCD FILT 50 LP",
  "high G–D fifth tests full 75 LP→OFF and restores warm LP50");
verify(allStages[2].steps.some(s=>s.title==="Explore the slow attack") &&
  allStages[2].startState.description.includes("2.71 s"),
  "stage 3 begins with slow attack already prepared; does not double-adjust");
verify(html.includes("T1 factory ATK 476ms → 2.71s") &&
  html.includes("Load only the missing source starter items") &&
  html.includes("REL remains unchanged"),
  "starter confirmation discloses only missing source edits; REL remains unchanged");
// PR #80 local real-firmware feedback #7078796218: targeted Academy regression.
const slowRel = allStages[2].steps.find(s=>s.id==="step-3-3");
verify(slowRel.actions[0].startValue===95 &&
  slowRel.actions[0].targetValue===127 &&
  slowRel.actions[0].until.includes("10.0 s") &&
  slowRel.instruction.includes("3.13 s") &&
  slowRel.check.includes("more slowly") &&
  slowRel.measurementNote.includes("4–5 dB/s"),
  "stage 3 instructs audible 10s REL rather than ineffective 3.13s");
const lfoRate = allStages[3].steps.find(s=>s.id==="step-4-2");
const lfoPage = allStages[3].steps.find(s=>s.id==="step-4-3");
const lfoFilter = allStages[3].steps.find(s=>s.id==="step-4-4");
verify(lfoRate.actions[0].until.includes("0.2 Hz") &&
  lfoRate.actions[0].targetValue===0.24 &&
  lfoRate.expected.pageTitle==="LFO" &&
  lfoPage.actions[0].steps===4 &&
  lfoPage.expected.pageTitle==="LFO DEST" &&
  lfoFilter.actions[0].until.includes("+40 %") &&
  lfoFilter.actions[0].targetValue===41 &&
  lfoFilter.expected.pageTitle==="LFO DEST",
  "stage 4 supplies measurable RATE, navigation and FLT targets");
verify(!allStages[3].startState.description.includes("gentle reverb") &&
  allStages[3].startState.description.includes("REV and REL remain at factory"),
  "stage 4 starter description does not promise uninitialized REV/REL");
verify(cutoffAfter.instruction.includes("Shift-click G4 and D5") &&
  html.includes("let node = null, btnMask = 0, keyMask = 0, latched = 0, keyLatched = 0") &&
  html.includes("let m = keyLatched;") &&
  html.includes("keyLatched ^= 1 << i; syncKeys(true)") &&
  html.includes("keyLatched &= ~(1 << i); syncKeys(true)") &&
  html.includes("k.g.classList.toggle(\"latched\""),
  "mouse key latching is implemented and documented (source regression; actual pointer/WASM test still pending)");
const phaseDurations = {};
for (const i of [5,7,9]) {
  const stage = allStages[i], parts = stage.phases;
  verify(parts.length===(i===9?3:2), "long stage "+(i+1)+" has self-contained phase units");
  const covered = [];
  for (const [p,part] of parts.entries()) {
    const startIdx=stage.steps.findIndex(s=>s.id===part.startStepId);
    const endIdx=stage.steps.findIndex(s=>s.id===part.endStepId);
    verify(startIdx>=0 && endIdx>=startIdx &&
      part.hook.length>0 && part.result.length>0 && part.check.length>0 &&
      part.startState.mode==="manual" && !part.startState.automaticRestore &&
      part.startState.description.length>50 &&
      part.expectedEnd.checkpoint==="manual" &&
      part.estimatedSeconds.max<=150 && !part.estimatedSeconds.verified,
      "phase "+(i+1)+"."+p+" has hook, result, manual start and end checkpoint");
    for (let j=startIdx;j<=endIdx;j++) {
      covered.push(j);
      verify(stage.steps[j].phase===part.title,
        "each phase step has a stable shared title");
    }
    if(p<parts.length-1) verify(!!stage.steps[endIdx].phaseCheckpoint &&
      stage.steps[endIdx].phaseCheckpoint===part.check,
      "intermediate phase checkpoint shown to browser but not stage completion");
    else verify(!!stage.steps[endIdx].check,
      "final phase coincides with full stage completion");
  }
  verify(JSON.stringify(covered)===JSON.stringify(stage.steps.map((_,j)=>j)),
    "all phase ranges are complete and nonoverlapping");
  phaseDurations[i+1]=parts.length;
}
verify(phaseDurations[6]===2 && phaseDurations[8]===2 && phaseDurations[10]===3,
  "stage 6/8/10 can split into independently meaningful short videos");

const liveSteps = allStages[9].steps;
const liveSelectT2 = liveSteps.findIndex((s)=>s.title==="Select T2 for live latch");
const liveSelectT1 = liveSteps.findIndex((s)=>s.title==="Select T1 for live playing");
verify(liveSteps.length >= 18 && liveSelectT2 > 0 && liveSelectT1 > liveSelectT2,
  "full live performance has explicit T2 -> T1 handoff");
verify(liveSteps[0].actions.some((a)=>a.do==="ensure-layer"),
  "stage 10 PLAY entry cannot blindly toggle HOME");
verify(liveSteps.slice(liveSelectT2,liveSelectT1).every((s)=>
  s.expected.track===1 && s.expected.engine===16),
  "T2 DRONE is required for LATCH setup and background note");
verify(liveSteps.slice(liveSelectT1).every((s)=>
  s.expected.track===0 && s.expected.engine===17),
  "T1 ENSEMBLE is required after the live track switch");
verify(!liveSteps.some((s)=>s.title==="Play the actual live phrase"),
  "old compound performance step was split");
verify(liveSteps.some((s)=>s.phase==="Latch the drone in PLAY") &&
  liveSteps.some((s)=>s.phase==="Animate the live strings") &&
  liveSteps.some((s)=>s.phase==="Resolve the performance in space"),
  "long stage 10 exposes three individually scoped phases");

for (const target of allTargets) {
  verify(panelNames.has(target), "target matches real emulator panel: " + target);
  verify(expectedNames.filter((name) => name === target).length === 1,
    "exactly one live hit exists for " + target);
}
verify(allTargets.filter((name)=>name==="PLAY / STOP").length>=3,
  "PLAY / STOP regression is guarded");

ids["tour-ambient-start"].click();
verify(ids["tour-mode"].textContent === "START", "boot prelude when emulator is off");
verify(ids.go.classList.contains("tour-target"), "switch-on highlighted");
ids.start.hidden = true;
first.observer();
verify(ids["tour-mode"].textContent === "BUILD · PREPARE", "boot prelude advances");
verify(marked().length === 1 && marked()[0].id === "HOME",
  "first route target is BUILD layer hold");

let completedStages = 0;
let lastSeenStage = -1;
for (let stepIndex = 0; stepIndex < allStages.flatMap((x)=>x.steps).length; stepIndex++) {
  const info = vm.runInContext("tourSteps[tourIndex]", first.context);
  verify(info.stage >= lastSeenStage, "route stage order monotonic");
  lastSeenStage = info.stage;
  verify(marked().length === 1 && marked()[0].id === info.target,
    "one live highlight at every route step");
  verify(ids["tour-mode"].textContent ===
    (info.layer === "BUILD" ? "BUILD · PREPARE" : "PLAY · PERFORM"),
    "correct layer badge at route step");
  if (stepIndex === 3) {
    first.rebuild(); first.observer();
    verify(marked().length === 1 && marked()[0].id === info.target, "highlight after panel rebuild");
  }
  const enteredPhase = allStages[info.stage].phases?.find(p=>p.startStepId===info.id);
  if (enteredPhase && allStages[info.stage].phases[0]!==enteredPhase) {
    verify(!ids["tour-start-state"].hidden &&
      ids["tour-start-state"].textContent.includes("PHASE START CHECK") &&
      ids["tour-start-state"].textContent.includes(enteredPhase.startState.description),
      "later independent video phase shows exact prerequisite state");
    verify(!ids["tour-stage-hook"].hidden &&
      ids["tour-stage-hook"].textContent.includes(enteredPhase.hook),
      "later phase shows its standalone video hook");
    verify(ids["tour-starter"].hidden,
      "later phase cannot silently overwrite earlier project setup");
  }
  if (info.check) {
    verify(!ids["tour-checkpoint"].hidden, "checkpoint visible");
    verify(!ids["tour-mark-stage"].hidden, "stage confirmation available");
    ids["tour-mark-stage"].click();
    completedStages++;
    verify(ids["tour-mark-stage"].disabled, "cannot double confirm");
    verify(ids["tour-route-count"].textContent.startsWith(completedStages + " of 10"),
      "visible per-stage progress");
    verify(first.sharedStore.size === 1, "only tutorial completion persisted");
  } else if (info.phaseCheckpoint) {
    verify(!ids["tour-checkpoint"].hidden &&
      ids["tour-checkpoint"].textContent.includes("PHASE CHECKPOINT"),
      "phase checkpoint visible before new phase");
    verify(ids["tour-mark-stage"].hidden,
      "intermediate phase never marks entire stage as completed");
  } else verify(ids["tour-checkpoint"].hidden, "no checkpoint before phase or stage end");
  if (stepIndex + 1 < allStages.flatMap((x)=>x.steps).length) ids["tour-next"].click();
}
verify(completedStages===10, "all ten verified by user");
verify(ids["tour-title"].textContent.includes("performing your own ambient track") &&
  ids["tour-checkpoint"].textContent.includes("G3–D4") &&
  ids["tour-checkpoint"].textContent.includes("performing your own ambient track live"),
  "route ends with audible musical goal");
ids["tour-next"].click();
verify(!ids["tour-library"].hidden, "finishing main route returns to chooser");
verify(ids["tour-route-stages"].children.every((e)=>e.className==="done"),
  "all ten checkmarks visible");
ids["tour-library-close"].click();
ids["tour-toggle"].click();
ids["tour-ambient-start"].click();
verify(ids["tour-progress"].textContent.includes("STAGE 1/10"), "completed route replays");
ids["tour-all"].click();
ids["tour-route-reset"].click();
verify(ids["tour-route-count"].textContent.startsWith("0 of 10"), "reset checkmarks only");
ids["tour-library-close"].click();

for (const id of idsFromMarkup) {
  ids["tour-toggle"].click();
  choices[id].click();
  verify(!ids["tour-panel"].hidden, "standalone lesson starts: " + id);
  const lesson = vm.runInContext("TOUR_LESSONS.find((l)=>l.id===" + JSON.stringify(id) + ")", first.context);
  for (let i=0;i<lesson.steps.length;i++) {
    verify(marked().length === 1 && marked()[0].id === lesson.steps[i].target,
      "actual highlighted control: " + id + " step " + (i+1));
    if (i + 1 < lesson.steps.length) ids["tour-next"].click();
  }
  verify(ids["tour-next"].textContent === "Finish", "finite standalone lesson: " + id);
  ids["tour-next"].click();
  verify(!ids["tour-library"].hidden && marked().length === 0,
    "finish clears markup and returns to library: " + id);
  ids["tour-library-close"].click();
}
// Mismatch: a reopened BUILD stage while the firmware is really in PLAY must
// highlight HOME and block Next, then recover on real telemetry.
const mismatch = makeSession();
mismatch.ids.start.hidden = true;
mismatch.ids["tour-toggle"].click();
mismatch.ids["tour-route-stages"].children[2].click(); // direct stage 3
verify(mismatch.ids["tour-progress"].textContent.includes("STAGE 3/10"), "deep stage selection");
vm.runInContext("tourReceiveState(1)", mismatch.context); // PLAY
verify(!mismatch.ids["tour-state-warning"].hidden, "wrong layer warning");
verify(mismatch.ids["tour-next"].disabled, "wrong layer blocks Next");
verify(mismatch.marked().length===1 && mismatch.marked()[0].id==="HOME",
  "wrong layer highlights HOME");
vm.runInContext("tourReceiveState(0)", mismatch.context); // BUILD but ANALOG
verify(!mismatch.ids["tour-state-warning"].hidden, "wrong engine remains blocked");
verify(mismatch.ids["tour-next"].disabled, "wrong engine blocks Next");
vm.runInContext("tourReceiveState(17<<9)", mismatch.context); // BUILD + ENSEMB
verify(mismatch.ids["tour-state-warning"].hidden, "correct layer and engine clear warning");
verify(mismatch.ids["tour-observed"].textContent.includes("ENSEMB"),
  "read-only actual engine shown with human-friendly label");
verify(!mismatch.ids["tour-next"].disabled, "correct layer re-enables Next");
vm.runInContext("tourReceiveState((17<<9)|2)", mismatch.context); // wrong track T2
verify(!mismatch.ids["tour-state-warning"].hidden, "wrong track warns");
verify(mismatch.marked().length===1 && mismatch.marked()[0].id==="ALGORITHM",
  "wrong track highlights ALGORITHM");
vm.runInContext("tourReceiveState(17<<9)", mismatch.context); // correct T1
verify(mismatch.ids["tour-state-warning"].hidden, "correct track recovered");
vm.runInContext('tourReceivePageTitle("FX")', mismatch.context);
verify(!mismatch.ids["tour-state-warning"].hidden, "wrong BUILD page is identified");
verify(mismatch.ids["tour-next"].disabled, "wrong BUILD page blocks Next");
vm.runInContext('tourReceivePageTitle("ENV")', mismatch.context);
verify(mismatch.ids["tour-state-warning"].hidden, "right BUILD page re-enables Next");
verify(!mismatch.ids["tour-next"].disabled, "right BUILD page unblocks Next");

mismatch.ids["tour-all"].click();
mismatch.ids["tour-route-stages"].children[0].click();
verify(mismatch.ids["tour-progress"].textContent.includes("STAGE 1/10"), "direct first stage");
verify(mismatch.ids["tour-title"].textContent === "Select T1",
  "already matching BUILD automatically skips redundant HOME toggle");

// Deep links may begin a later stage even in an otherwise fresh browser session.
const deep = makeSession(true, new Map(), "http://localhost:8765/?stage=6");
verify(!deep.ids["tour-panel"].hidden && deep.ids["tour-mode"].textContent==="START",
  "valid stage query opens route with boot prelude");
deep.ids.start.hidden=true;
deep.observer();
verify(deep.ids["tour-progress"].textContent.includes("STAGE 6/10"),
  "stage query selects correct named stage");
verify(!deep.ids["tour-start-state"].hidden, "deep link explains manual preflight");
verify(!deep.ids["tour-starter"].hidden, "explicit optional starter is visible");
deep.ids["tour-starter"].click();
verify(deep.sent.length===1 && deep.sent[0].type==="tourStarterInspect" && deep.sent[0].stage===5,
  "source starter requests read-only inspection before any RAM changes");
vm.runInContext("tourConfirmStarterInspection({stage:5,missing:0})", deep.context);
verify(deep.sent.length===1,
  "already-prepared sound triggers no modification at all");
deep.browserWindow.confirm=()=>false;
vm.runInContext("tourConfirmStarterInspection({stage:5,missing:17})", deep.context);
verify(deep.sent.length===1,
  "user rejection blocks even a partially missing source starter");
deep.browserWindow.confirm=()=>true;
vm.runInContext("tourConfirmStarterInspection({stage:5,missing:17})", deep.context);
verify(deep.sent.length===2 && deep.sent[1].type==="tourStarter" && deep.sent[1].stage===5,
  "explicitly confirmed starter changes only inspected missing source values");
// Regression from local KI real-WASM review #7061906632: direct stage 10
// must never latch T1 while the instruction says T2 DRONE, and must switch
// back to T1 ENSEMBLE for all subsequent performance gestures.
const live = makeSession(true,new Map(),"http://localhost:8765/?stage=10");
verify(!live.ids["tour-panel"].hidden &&
  live.ids["tour-mode"].textContent==="START",
  "stage-10 deep link starts with boot prelude");
live.ids.start.hidden=true; live.observer();
verify(live.ids["tour-progress"].textContent.includes("STAGE 10/10"),
  "stage 10 deep link selects actual last stage");
vm.runInContext("tourReceiveState((17<<9)|1)", live.context); // PLAY T1 ENSEMB
verify(live.ids["tour-title"].textContent==="Let the motif run",
  "matching PLAY automatically skips redundant HOME hold");
live.ids["tour-next"].click(); // select T2
verify(live.ids["tour-title"].textContent==="Select T2 for live latch",
  "T2 selection comes before HARM LATCH");
verify(live.ids["tour-next"].disabled, "T1 must not pass T2 selection");
verify(live.ids["tour-state-warning"].textContent.includes("WRONG TRACK"),
  "live T2 selection warns when T1 is selected");
verify(live.marked().length===1 && live.marked()[0].id==="ALGORITHM",
  "wrong live track highlights ALGORITHM");
vm.runInContext("tourReceiveState((16<<9)|(1<<1)|1)", live.context); // PLAY T2 DRONE
verify(!live.ids["tour-next"].disabled, "T2 DRONE recovers selection");
verify(live.ids["tour-state-warning"].hidden, "T2 warning cleared");
for (let i=liveSelectT2;i<liveSelectT1;i++) {
  verify(live.ids["tour-progress"].textContent.includes("STAGE 10/10"),
    "live flow remains in stage 10");
  live.ids["tour-next"].click();
}
verify(live.ids["tour-title"].textContent==="Select T1 for live playing",
  "T2 latch sequence ends in explicit T1 selection");
verify(live.ids["tour-next"].disabled,
  "cannot proceed to T1 performance while T2 remains selected");
vm.runInContext("tourReceiveState((17<<9)|1)", live.context); // PLAY T1 ENSEMB
verify(!live.ids["tour-next"].disabled,
  "T1 ENSEMB allows performance gesture sequence");
live.ids["tour-next"].click();
verify(live.ids["tour-phase"].textContent.includes("Animate the live strings"),
  "live performance subsections are shown");
live.ids["tour-all"].click();
verify(live.sent.length===0,"stage 10 walkthrough does not dispatch synth commands");

// All ten deep links must select the intended stage without silently loading
// old sequence/harmony state. The optional RAM-only starter is a separate click.
for (let stageNo=1;stageNo<=10;stageNo++) {
  const session = makeSession(true,new Map(),"http://localhost:8765/?stage="+stageNo);
  verify(!session.ids["tour-panel"].hidden, "stage direct link opens: "+stageNo);
  session.ids.start.hidden=true; session.observer();
  verify(session.ids["tour-progress"].textContent.includes("STAGE "+stageNo+"/10"),
    "direct link chooses stage "+stageNo);
  verify(session.ids["tour-starter"].hidden===false,
    "stage "+stageNo+" has a manual preflight / source starter");
  verify(session.sent.length===0, "no stage automatically executes presets "+stageNo);
  session.ids["tour-starter"].click(); // read-only WASM inspection, no changes
  verify(session.sent.length===1 &&
    session.sent[0].stage===stageNo-1 &&
    session.sent[0].type==="tourStarterInspect",
    "stage "+stageNo+" inspects its sources without applying a preset");
  vm.runInContext("tourConfirmStarterInspection({stage:"+(stageNo-1)+",missing:17})",session.context);
  verify(session.sent.length===1,
    "stage "+stageNo+" refuses any modifications without explicit consent");
  session.browserWindow.confirm=()=>true;
  vm.runInContext("tourConfirmStarterInspection({stage:"+(stageNo-1)+",missing:17})",session.context);
  verify(session.sent.length===2 &&
    session.sent[1].stage===stageNo-1 &&
    session.sent[1].type==="tourStarter",
    "stage "+stageNo+" applies only confirmed missing source changes");
}

const invalidDeep = makeSession(true,new Map(),"http://localhost:8765/?stage=99");
verify(invalidDeep.ids["tour-panel"].hidden, "out-of-range stage link safely ignored");

ids["tour-toggle"].click();
verify(first.context.document.activeElement === ids["tour-ambient-start"],
  "focus moves inside library");
const focusable = ids["tour-library"].querySelectorAll("button:not([disabled])");
focusable[focusable.length-1].focus();
let stopped = false, prevented = false;
first.listeners.keydown({key:"Tab",shiftKey:false,
  preventDefault(){prevented=true;},stopPropagation(){stopped=true;}});
verify(prevented && stopped && first.context.document.activeElement === focusable[0],
  "Tab wraps focus at end of modal");
focusable[0].focus(); prevented=false;
first.listeners.keydown({key:"Tab",shiftKey:true,
  preventDefault(){prevented=true;},stopPropagation(){}});
verify(prevented && first.context.document.activeElement === focusable.at(-1),
  "Shift+Tab wraps focus at start of modal");
first.listeners.keydown({key:"Escape", preventDefault(){}, stopPropagation(){}});
verify(ids["tour-library"].hidden && marked().length===0, "Escape closes and clears highlights");

const noStorage = makeSession(false);
noStorage.ids["tour-toggle"].click();
noStorage.ids["tour-ambient-start"].click();
noStorage.ids.start.hidden=true;
noStorage.observer();
verify(!noStorage.ids["tour-panel"].hidden, "storage denied does not block lessons");
const noStorageSteps = vm.runInContext("TOUR_AMBIENT_STAGES[0].steps.length",noStorage.context);
for (let i=1;i<noStorageSteps;i++) noStorage.ids["tour-next"].click();
verify(!noStorage.ids["tour-mark-stage"].hidden, "checkpoint still works with storage blocked");
noStorage.ids["tour-mark-stage"].click();
verify(noStorage.ids["tour-mark-stage"].disabled, "confirmation is usable without persistence");

console.log("web/emu tutorial academy: " + checks +
  " assertions PASS; 10 ambient stages, 12 independent lessons, real panel target names, focus trap, progress and denied storage");
