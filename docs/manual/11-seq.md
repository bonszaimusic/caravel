<!-- SPDX-License-Identifier: GPL-3.0-only -->
<!-- Copyright (C) 2026 bonszaimusic -->
# 11 SEQ and REC: loops and sequences

<!-- manual:toc -->
**Contents**

- [11.1 How SEQ and REC fit in](#111-how-seq-and-rec-fit-in)
- [11.2 LOOP: capture what you play](#112-loop-capture-what-you-play)
  - [The LOOP knobs](#the-loop-knobs)
  - [Add to a loop](#add-to-a-loop)
  - [Pause, undo and clear](#pause-undo-and-clear)
  - [Page 2: VARY, new melodies from the loop](#page-2-vary-new-melodies-from-the-loop)
- [11.3 The STEP page](#113-the-step-page)
- [11.4 Enter a note](#114-enter-a-note)
- [11.5 Remove a note from a step](#115-remove-a-note-from-a-step)
- [11.6 Step flags](#116-step-flags)
- [11.7 More step pages](#117-more-step-pages)
  - [DETAIL: chance, ratchets, nudge and velocity](#detail-chance-ratchets-nudge-and-velocity)
  - [AUTOMATION: locks on steps](#automation-locks-on-steps)
- [11.8 SEQ TOOLS](#118-seq-tools)
  - [Opening and closing](#opening-and-closing)
  - [The screen](#the-screen)
  - [EUCLID](#euclid)
  - [Undo](#undo)
  - [On the screen](#on-the-screen)
- [11.9 REC SET: click, count-in and clearing](#119-rec-set-click-count-in-and-clearing)
- [11.10 Record into the sequence](#1110-record-into-the-sequence)
<!-- /manual:toc -->

<!-- manual:summary -->
Loops in PLAY; in BUILD the step sequencer: the STEP page, removing notes, flags, DETAIL, AUTOMATION, the SEQ TOOLS and REC SET.
<!-- /manual:summary -->

This chapter is about recording and sequencing. In PLAY, [SEQ] captures loops. In BUILD, [SEQ] is the step sequencer: one
step at a time on the STEP page, or the whole sequence at once with the SEQ TOOLS.

## 11.1 How SEQ and REC fit in

[SEQ] and [REC] work on both levels, in different ways:

| | In PLAY | In BUILD |
| --- | --- | --- |
| tap [SEQ] | Opens the LOOP area: capture what you play. | Opens the STEP page: write the sequence step by step. |
| hold [SEQ] | Shows the LOOP actions: pause, undo, clear. | Opens the SEQ TOOLS for the whole sequence. |
| tap [REC] | Captures what you just played as a loop. | Arms the selected track: what you play goes into its sequence ([11.10](#1110-record-into-the-sequence)). |
| hold [REC] | Shows the LOOP area. | Opens REC SET, the recording settings. |

A loop and a sequence are two different things. A **loop** is a recording of what you played, kept in PLAY. A
**sequence** is the row of steps a track plays, written in BUILD.

A **step sequencer** plays a row of steps in time, one after the other, and starts again at the end. Each step holds a
note or is a **rest** (no note). Each of the four tracks has its own sequence, 16 steps long at first.

You write and change sequences in **BUILD**. In PLAY the [SEQ] button opens the LOOP area instead, where you capture
loops (see LOOP below).

<!-- manual:part play -->

## 11.2 LOOP: capture what you play

<!-- manual:task "record a loop" "looper" "overdub" -->
<!-- manual:page SEQ LOOP -->
<!-- manual:where-out: written by tools/manual.py update; never edit by hand -->
**Where:** PLAY·ALL ● · PLAY·LEAN ● · BUILD ○ — in PLAY: tap [SEQ]
<!-- /manual:where-out -->

<!-- manual:covers play-seq 25f18f3b0006 -->

A **loop** is a short phrase that Caravel records while you play and then repeats. Caravel listens all the
time: tap [REC] and it keeps what you just played. Chapter [3 First steps](03-first-steps.md) walks through it step by
step. In PLAY, tap [SEQ] to open the LOOP area; tap [PLAY] to start the clock, play, then tap [REC]. Stopped, the empty
area says so: `PLAY, THEN REC`.

This is the LOOP area after a capture:

<!-- manual:figure loop-captured
in PLAY, tap SEQ, tap PLAY, C4, E4, G4, wait 1000, tap REC, wait 4000
LOOP | The area: LOOP.
2 BARS | The length of the loop.
SEQ | The pads above the keys: HOLD [SEQ], then the key named on a pad (D5 to G5).
PLAY@2 | The four knobs: KNOB 1 is PLAY ...
QUANT | ... KNOB 2 is QUANT ...
FROM | ... KNOB 3 is FROM ...
ROTATE | ... and KNOB 4 is ROTATE.
-->

<!-- manual:figure-out loop-captured: written by tools/manual.py update; never edit by hand -->
![The screen, with numbered marks](img/fig-loop-captured.svg)

| | On the screen | What it is |
| --- | --- | --- |
| **1** | `LOOP` | The area: LOOP. |
| **2** | `2 BARS` | The length of the loop. |
| **3** | `SEQ` | The pads above the keys: HOLD [SEQ], then the key named on a pad (D5 to G5). |
| **4** | `PLAY` | The four knobs: KNOB 1 is PLAY ... |
| **5** | `QUANT` | ... KNOB 2 is QUANT ... |
| **6** | `FROM` | ... KNOB 3 is FROM ... |
| **7** | `ROTATE` | ... and KNOB 4 is ROTATE. |
<!-- /manual:figure-out -->


### The LOOP knobs

Before you capture, KNOB 1 is `LENGTH`: how long the next loop will be. One step to the right makes it `4 BARS`.
Once there is a loop, the four knobs change how it plays:

| Knob | Name | What it does |
| --- | --- | --- |
| KNOB 1 | PLAY | How much of the loop plays. |
| KNOB 2 | QUANT | Moves the notes onto a grid, for example `1/16`. The header says `QUANT: NEXT LOOP`: it takes effect when the loop starts again. |
| KNOB 3 | FROM | Where the part that plays starts. Shorten PLAY first: otherwise the header says `SHORTEN PLAY FIRST`. |
| KNOB 4 | ROTATE | Shifts the loop in time, in eighth notes (`+1/8`). |

### Add to a loop

Play more notes while the loop runs, then tap [REC] again. The header says `OVERDUB`: the new notes are added to the
loop. With nothing new played, it says `NOTHING TO ADD`.

### Pause, undo and clear

Hold [SEQ] in the LOOP area. The pads above the keys show three actions; left of them the row says `HOLD` over the
`SEQ` chip, and each pad names its key (`D5`, `E5`, `G5`):

| Shortcut | Pad | What it does |
| --- | --- | --- |
| hold [SEQ] + D5 | `PAUS` | Pauses the loop: `LOOP PAUSED`. The pad now says `RUN`; again: `LOOP RUNS`. |
| hold [SEQ] + E5 | `UNDO` | Takes back the last change of the loop. |
| hold [SEQ] + G5 | `CLR` | Clears the loop. The header says `SAVE HOLD: UNDO`: hold [SAVE] to get it back (`LOOP RESTORED`). |

Tap [PLAY] to stop the clock: the loop shows `PAUSED` until you start again.

### Page 2: VARY, new melodies from the loop

<!-- manual:task "vary a loop" "euclid" "euclidean rhythm" "generate a melody" "mutate" "reverse the notes" -->

On the LOOP area, turn SELECT one step to the right: the header says `VARY` and `2/2`. Every step of a knob changes the
selected track's loop at once, while it plays. Turn SELECT back for page `1/2`.

<!-- manual:figure loop-vary
in PLAY, tap SEQ, tap PLAY, C4, E4, G4, wait 1000, tap REC, wait 4000, turn SELECT +1, turn K1 +5, wait 500
VARY | The page: VARY ...
2/2 | ... page 2 of the LOOP area.
EUCLID | KNOB 1: the rhythm, here 5 hits in each bar.
VARY@2 | KNOB 2: how many notes move.
SHIFT | KNOB 3: the notes slide along the rhythm.
FORM | KNOB 4: the row of notes turned round or upside down.
-->

<!-- manual:figure-out loop-vary: written by tools/manual.py update; never edit by hand -->
![The screen, with numbered marks](img/fig-loop-vary.svg)

| | On the screen | What it is |
| --- | --- | --- |
| **1** | `VARY` | The page: VARY ... |
| **2** | `2/2` | ... page 2 of the LOOP area. |
| **3** | `EUCLID` | KNOB 1: the rhythm, here 5 hits in each bar. |
| **4** | `VARY` | KNOB 2: how many notes move. |
| **5** | `SHIFT` | KNOB 3: the notes slide along the rhythm. |
| **6** | `FORM` | KNOB 4: the row of notes turned round or upside down. |
<!-- /manual:figure-out -->

| Knob | Name | What one step does |
| --- | --- | --- |
| KNOB 1 | EUCLID | A new rhythm: `OFF` is the loop's own, `1/16` to `16/16` spread that many hits evenly over the sixteenths of every bar. The loop's notes take the hits in their order, round and round. |
| KNOB 2 | VARY | `0 %` to `100 %` of the notes move: a step or two of the track's scale, an octave, or another note of the loop. Turning back takes them back; up again from `0 %` is a new draw. |
| KNOB 3 | SHIFT | The notes slide against the rhythm: at `+1` every hit plays the note of the next one. |
| KNOB 4 | FORM | `ORIG`, `REV` (the notes backwards), `INV` (upside down, inside the scale), `R+I` (both). |

All four back where they started give you the loop as it was. A chord stays a chord: notes struck together move together.

**No loop yet?** Start the clock with [PLAY] and turn KNOB 1: VARY makes a loop from the track's scale and root, as long
as `LENGTH` on page 1. The strip says `K1 = NEW LOOP`; the other knobs say `EMPTY: K1 MAKES ONE` until it is there.

**Undo:** hold [SEQ] and press E5 (`UNDO`), or hold [SAVE]. The header says `LOOP PUT BACK`: the loop is as it was before
the first turn, and the knobs start again. A loop VARY made is cleared instead (`SAVE HOLD: UNDO`; hold [SAVE] to get it
back).

What is saved with the project is the loop as you hear it. The knobs themselves are not saved: they start again with every
new take, overdub, clear or project.

<!-- manual:example
in PLAY, tap SEQ, turn SELECT +1 -> "VARY" and "2/2" and "EUCLID" and "SHIFT" and "FORM" and "OFF" and "ORIG"
in PLAY, tap SEQ, turn SELECT +1, turn SELECT -1 -> "LOOP" and "1/2"
in PLAY, tap SEQ, turn SELECT +1, turn K1 +1 -> "NO CLOCK: PRESS PLAY"
in PLAY, tap SEQ, tap PLAY, turn SELECT +1 -> "K1 = NEW LOOP"
in PLAY, tap SEQ, tap PLAY, turn SELECT +1, turn K2 +1 -> "EMPTY: K1 MAKES ONE"
in PLAY, tap SEQ, tap PLAY, turn SELECT +1, turn K1 +7, wait 500 -> "7/16" and "2 BARS"
in PLAY, tap SEQ, tap PLAY, turn SELECT +1, turn K1 +4, wait 500, hold SEQ, E5 -> "SAVE HOLD: UNDO" and "EMPTY"
in PLAY, tap SEQ, tap PLAY, C4, E4, G4, wait 1000, tap REC, wait 4000, turn SELECT +1, turn K1 +5 -> "5/16"
in PLAY, tap SEQ, tap PLAY, C4, E4, G4, wait 1000, tap REC, wait 4000, turn SELECT +1, turn K2 +3 -> "30 %"
in PLAY, tap SEQ, tap PLAY, C4, E4, G4, wait 1000, tap REC, wait 4000, turn SELECT +1, turn K3 +1 -> "+1"
in PLAY, tap SEQ, tap PLAY, C4, E4, G4, wait 1000, tap REC, wait 4000, turn SELECT +1, turn K4 +2 -> "INV"
in PLAY, tap SEQ, tap PLAY, C4, E4, G4, wait 1000, tap REC, wait 4000, turn SELECT +1, turn K4 +1, hold SEQ, E5 -> "LOOP PUT BACK" and "ORIG"
in PLAY, tap SEQ, tap PLAY, C4, E4, G4, wait 1000, tap REC, wait 4000, turn SELECT +1, turn K2 +2, wait 300, hold SAVE -> "LOOP PUT BACK" and "0 %"
-->

<!-- manual:example
in PLAY, tap SEQ, turn K1 +1 -> "4 BARS" and "LENGTH"
in PLAY, tap SEQ, tap REC -> "NO CLOCK: PRESS PLAY"
in PLAY, tap SEQ, tap PLAY, C4, E4, G4, wait 1000, tap REC, wait 4000, turn K2 +1 -> "QUANT: NEXT LOOP" and "1/16"
in PLAY, tap SEQ, tap PLAY, C4, E4, G4, wait 1000, tap REC, wait 4000, turn K3 +1 -> "SHORTEN PLAY FIRST"
in PLAY, tap SEQ, tap PLAY, C4, E4, G4, wait 1000, tap REC, wait 4000, turn K4 +1 -> "+1/8"
in PLAY, tap SEQ, tap PLAY, C4, E4, G4, wait 1000, tap REC, wait 4000, A4, B4, wait 500, tap REC -> "OVERDUB"
in PLAY, tap SEQ, tap PLAY, C4, E4, G4, wait 1000, tap REC, wait 4000, tap REC -> "NOTHING TO ADD"
in PLAY, tap SEQ, tap PLAY, C4, E4, G4, wait 1000, tap REC, wait 4000, hold SEQ, D5 -> "LOOP PAUSED" and "RUN"
in PLAY, tap SEQ, tap PLAY, C4, E4, G4, wait 1000, tap REC, wait 4000, hold SEQ, D5, D5 -> "LOOP RUNS"
in PLAY, tap SEQ, tap PLAY, C4, E4, G4, wait 1000, tap REC, wait 4000, hold SEQ, G5 -> "SAVE HOLD: UNDO" and "EMPTY"
in PLAY, tap SEQ, tap PLAY, C4, E4, G4, wait 1000, tap REC, wait 4000, hold SEQ, G5, let go, hold SAVE -> "LOOP RESTORED"
in PLAY, tap SEQ, tap PLAY, C4, E4, G4, wait 1000, tap REC, wait 4000, tap PLAY -> "PAUSED"
-->

<!-- manual:part build -->

## 11.3 The STEP page

<!-- manual:page SEQ STEP -->
<!-- manual:where-out: written by tools/manual.py update; never edit by hand -->
**Where:** PLAY·ALL ○ · PLAY·LEAN ○ · BUILD ● — in BUILD: tap [SEQ] · applies to: this track
<!-- /manual:where-out -->

<!-- manual:covers page-step <!-- manual:covers page-step d950a4c0739b --> -->

In BUILD, tap [SEQ]. The **STEP** page opens and shows one step of the selected track's sequence. The header reminds you
that holding [SEQ] opens the SEQ TOOLS (see SEQ TOOLS below). The locks (a knob setting that changes on chosen steps)
are two pages on: the AUTOMATION page. A note is taken away with the SEQ TOOLS key `DEL` (11.5).

<!-- manual:figure step-page
in BUILD, tap SEQ
STEP | KNOB 1: the step you edit, here step 1.
NOTE | KNOB 2: the note of the step. `--` means: no note.
REST | KNOB 3: the length of the note. An empty step shows `REST`.
FLAG | KNOB 4: the step's flag.
1/3 | The page: STEP is page 1 of 3. Turn SELECT for the next page.
T1 ANLG | The track and its engine.
-->

<!-- manual:figure-out step-page: written by tools/manual.py update; never edit by hand -->
![The screen, with numbered marks](img/fig-step-page.svg)

| | On the screen | What it is |
| --- | --- | --- |
| **1** | `STEP` | KNOB 1: the step you edit, here step 1. |
| **2** | `NOTE` | KNOB 2: the note of the step. `--` means: no note. |
| **3** | `REST` | KNOB 3: the length of the note. An empty step shows `REST`. |
| **4** | `FLAG` | KNOB 4: the step's flag. |
| **5** | `1/3` | The page: STEP is page 1 of 3. Turn SELECT for the next page. |
| **6** | `T1 ANLG` | The track and its engine. |
<!-- /manual:figure-out -->

| Knob | Name | What it does |
| --- | --- | --- |
| KNOB 1 | STEP | Selects the step, 1 to 16. After step 16 it goes round to step 1. |
| KNOB 2 | NOTE | Sets the note. On an empty step, the first turn writes a note. |
| KNOB 3 | TIME / LEN | Shows `REST` for an empty step, and the note's length (`LEN`) for a step with a note. A note grows only into empty steps: the next note stops it, and the header names that step (`STEP 2 HAS A NOTE`). |
| KNOB 4 | FLAG | `-` (none), `ACC` (accent), `SLD` (slide) or `A+S` (both). |

## 11.4 Enter a note

<!-- manual:task "program a step" "write a note" -->
<!-- manual:page SEQ STEP -->
<!-- manual:where-out: written by tools/manual.py update; never edit by hand -->
**Where:** PLAY·ALL ○ · PLAY·LEAN ○ · BUILD ● — in BUILD: tap [SEQ] · applies to: this track
<!-- /manual:where-out -->

1. In BUILD, tap [SEQ]. The STEP page opens.
2. Turn **KNOB 1** to the step you want, for example step 1.
3. Turn **KNOB 2**. The empty step gets a note: one step to the right writes `F3`. Keep turning to choose the note.
   KNOB 3 now reads `LEN`: the note's length.

<!-- manual:example
in BUILD, tap SEQ, turn K1 +1, turn K2 +1, turn K1 -1, turn K2 +1, turn K3 +1 -> "STEP 2 HAS A NOTE"
-->

## 11.5 Remove a note from a step

<!-- manual:task "remove a note" "delete a step" "clear a step" "remove step" -->
<!-- manual:page SEQ STEP -->
<!-- manual:where-out: written by tools/manual.py update; never edit by hand -->
**Where:** PLAY·ALL ○ · PLAY·LEAN ○ · BUILD ● — in BUILD: tap [SEQ] · applies to: this track
<!-- /manual:where-out -->

To clear a step, so that it plays nothing (a rest):

1. In BUILD, tap [SEQ]. The STEP page opens.
2. Turn **KNOB 1** to the step you want to clear.
3. Hold [SEQ] and press **F5** (the tool `DEL`). The header says
   `STEP CLEARED`.
4. Let go of [SEQ]. The step now shows `--` and `REST`, and the STEP page has moved on to the next step.

If the step has no note, F5 says `STEP IS EMPTY`. Turning KNOB 2 down does not remove a note: it only chooses a lower
note. To clear the **whole** sequence, hold [SEQ] and press **F3** (`SEQUENCE CLEARED`).

Changed your mind? Hold [SAVE]: the header says `UNDO/REDO T1`, and the last change of track 1 is undone. After every change that [SAVE] held can take back (a new preset or engine, a pattern, a tool, a lock), the header says `HOLD [SAVE] UNDO` (in PLAY: the line under the keys) once the change's own message is over.

## 11.6 Step flags

<!-- manual:page SEQ STEP -->
<!-- manual:where-out: written by tools/manual.py update; never edit by hand -->
**Where:** PLAY·ALL ○ · PLAY·LEAN ○ · BUILD ● — in BUILD: tap [SEQ] · applies to: this track
<!-- /manual:where-out -->

KNOB 4 sets a step's **flag**. Each step one to the right: `ACC` (accent), `SLD` (slide), `A+S` (accent and slide).
Turned back to the left, the flag is `-` again.

## 11.7 More step pages

<!-- manual:task "probability" "chance" "ratchet" "nudge" "velocity" "parameter lock" "automation" "motion recording" -->

### DETAIL: chance, ratchets, nudge and velocity

<!-- manual:page SEQ DETAIL -->
<!-- manual:where-out: written by tools/manual.py update; never edit by hand -->
**Where:** PLAY·ALL ○ · PLAY·LEAN ○ · BUILD ● — in BUILD: tap [SEQ], turn SELECT +1 · applies to: this track
<!-- /manual:where-out -->

<!-- manual:covers page-detail 2c7a9ae0fc6c -->

**For:** making one step play sometimes, repeat, sit early or late, or play softer. When a change here can be taken back, the header says `HOLD [SAVE] UNDO`.

| Knob | On the screen | What it does |
| --- | --- | --- |
| K1 | `PROB` | The chance that the step plays, in `%` (the automation list calls it CHANCE). Turned right past 100 % it becomes `COND`: a pattern such as `1:2` (the first of every two plays). |
| K2 | `RATCH` | The step repeats inside its time: `x1` to `x4`. |
| K3 | `NUDGE` | Moves the step early or late, in 1/16 parts (`+1` `/16`). |
| K4 | `VEL` | How hard the step plays (velocity). |

The step is the one selected on the STEP page; on an empty step the header says `NO NOTE`.

<!-- manual:example
in BUILD, tap SEQ, turn K2 +1, turn SELECT +1, wait 2000 -> "DETAIL" and "PROB" and "RATCH" and "NUDGE" and "VEL"
in BUILD, tap SEQ, turn SELECT +1, turn K2 +1 -> "NO NOTE"
in BUILD, tap SEQ, turn K2 +1, turn SELECT +1, turn K1 +1 -> "COND" and "1:2"
in BUILD, tap SEQ, turn K2 +1, turn SELECT +1, turn K1 -1 -> "99"
in BUILD, tap SEQ, turn K2 +1, turn SELECT +1, turn K2 +5 -> "x4"
in BUILD, tap SEQ, turn K2 +1, turn SELECT +1, turn K3 +1 -> "+1" and "/16"
in BUILD, tap SEQ, turn K2 +1, turn SELECT +1, turn K4 +1 -> "97"
-->

### AUTOMATION: locks on steps

<!-- manual:page SEQ AUTOMATION -->
<!-- manual:where-out: written by tools/manual.py update; never edit by hand -->
**Where:** PLAY·ALL ○ · PLAY·LEAN ○ · BUILD ● — in BUILD: tap [SEQ], turn SELECT +2 · applies to: this track
<!-- /manual:where-out -->

<!-- manual:covers page-automation 4b459d5aa19a -->

**For:** giving single steps their own value of a sound setting (a lock), for example a brighter filter on step 1.

| Knob | On the screen | What it does |
| --- | --- | --- |
| K1 | `ROW` | The row: `ALL` (every lock of the track), `QUANTIZE` (`NUDGED`: how many steps are nudged), the locks themselves, then `ADD` for a new lock. |
| K2 | `STEP` | The step of the lock (on `ADD`: of the new one). |
| K3 | `PARAM` | The setting, for example `CUT` (filter cutoff) or `RES`. |
| K4 | `PLAY` / `QNTZ` / `LOCK` | On `ALL`: whether the locks play (`ON`, `OFF`). On `QUANTIZE`: `QNTZ` `ON` plays every step on its start, `OFF` plays the nudges. On a lock: its value. |

| Button | Footer | What it does |
| --- | --- | --- |
| [OCT+] | `CLEAR` / `ADD` / `AUTO` | On `ALL`: clears the locks (`NOTHING TO CLEAR` when there are none). On `ADD`: adds the lock at the sound's own value (`LOCK ADDED`, the row `LOCK` `01`) and goes to it. On a lock: makes it automation (`NOW AUTOMATION`): it holds its value until the next one, where a lock sounds on its step only. |
| [EDIT] | `DEL` | Deletes the lock the row shows (`DELETED`). |
| [OCT-] | `BACK` | Back to the HOME page. |

A new lock starts at the sound's own value: turn K4 on its row to change it.

<!-- maintainer: K4 on the ADD row changes nothing by design (ui_events.c: OCT+ adds the lock at the sound's own value,
     KNOB 4 is the value of a record); LOCK <-> AUTO meaning from ui_events.c, the messages from the emulator. -->

<!-- manual:example
in BUILD, tap SEQ, turn SELECT +2, wait 2000 -> "AUTO" and "ROW" and "EVENT" and "LOCK" and "ALL" and "+ ADD LOCK"
in BUILD, tap SEQ, turn SELECT +2, wait 2000, turn K1 +1 -> "NUDGED" and "QNTZ"
in BUILD, tap SEQ, turn SELECT +2, wait 2000, turn K1 +2 -> "ADD" and "STEP" and "PARAM" and "CUT"
in BUILD, tap SEQ, turn SELECT +2, wait 2000, turn K1 +2, turn K2 +1 -> "2"
in BUILD, tap SEQ, turn SELECT +2, wait 2000, turn K1 +2, turn K3 +1 -> "RES"
in BUILD, tap SEQ, turn SELECT +2, wait 2000, turn K1 +2, tap OCT+ -> "LOCK ADDED" and "01"
in BUILD, tap SEQ, turn SELECT +2, wait 2000, tap OCT+ -> "NOTHING TO CLEAR"
in BUILD, tap SEQ, turn SELECT +2, wait 2000, turn K4 +1 -> "ON"
in BUILD, tap SEQ, turn SELECT +2, wait 2000, tap OCT- -> "TRACKS"
in BUILD, tap SEQ, turn SELECT +2, wait 2000, turn K1 +1, turn K4 -1 -> "OFF" and "NUDGED" and "QNTZ"
in BUILD, tap SEQ, turn SELECT +2, wait 2000, turn K1 +2, tap OCT+, turn K4 +5 -> "455"
in BUILD, tap SEQ, turn SELECT +2, wait 2000, turn K1 +2, tap OCT+, turn K2 +1 -> "02"
in BUILD, tap SEQ, turn SELECT +2, wait 2000, turn K1 +2, tap OCT+, tap OCT+ -> "NOW AUTOMATION" and "AUTO"
in BUILD, tap SEQ, turn SELECT +2, wait 2000, turn K1 +2, tap OCT+, tap EDIT -> "DELETED"
in BUILD, tap SEQ, turn SELECT +2, wait 2000, turn K1 +2, tap OCT+, turn K1 +1, tap EDIT -> "NOTHING TO DELETE"
-->

<!-- manual:example
in BUILD, tap SEQ -> "STEP" and "NOTE" and "TIME" and "FLAG" and "REST" and "1/3"
in BUILD, tap SEQ, turn K2 +1 -> "F3" and "LEN"
in BUILD, tap SEQ, turn K2 +1, turn K2 -1 -> "E3"
in BUILD, tap SEQ, turn K2 +1, hold SEQ, F5 -> "STEP CLEARED"
in BUILD, tap SEQ, turn K2 +1, hold SEQ, F5, let go, turn K1 -1 -> "--" and "REST"
in BUILD, tap SEQ, hold SEQ, F5 -> "STEP IS EMPTY"
in BUILD, tap SEQ, turn K2 +1, hold SEQ, F5, let go, wait 3000, hold SAVE -> "UNDO/REDO T1"
in BUILD, tap SEQ, turn K4 +1 -> "ACC"
in BUILD, tap SEQ, turn K4 +2 -> "SLD"
in BUILD, tap SEQ, turn K4 +3 -> "A+S"
in BUILD, tap SEQ, turn SELECT +1 -> "PROB" and "RATCH" and "NUDGE" and "VEL" and "2/3"
in BUILD, tap SEQ, turn SELECT +2 -> "LOCK" and "+ ADD LOCK" and "3/3"
-->

## 11.8 SEQ TOOLS

<!-- manual:page SEQ SEQ TOOLS -->
<!-- manual:where-out: written by tools/manual.py update; never edit by hand -->
**Where:** PLAY·ALL ○ · PLAY·LEAN ○ · BUILD ● — in BUILD: hold [SEQ]
<!-- /manual:where-out -->

<!-- manual:covers seq-tools b68a6acb33e3 -->

Hold [SEQ] in BUILD, and the white keys become tools for the selected track's sequence: clear, reverse, shift,
random notes, EUCLID, double, halve and generate. KNOB 1 to 4 set the length, the step division, the swing and the
gate. In BUILD the header shows the track (`T1`) with the `ALGO` keycap, the knob that selects the track (2.4).

### Opening and closing

SEQ TOOLS is a quick layer of **BUILD** (see [2 Workflow](02-workflow.md)). Hold [SEQ]: after a short moment the screen changes to the tools, and it stays
there as long as SEQ is held. Let go of [SEQ] and you are back on the page you came from.

- **Keep it open without holding:** tap [SEQ] twice quickly. The tools stay on the screen until you tap [SEQ] once more.
- **A single tap** of SEQ in BUILD opens the STEP page instead; the header then reminds you with `HOLD [SEQ] QUICK`.
- **In PLAY** holding [SEQ] does not open the tools: it shows the LOOP page, which says `STEP SEQ: HOLD HOME`. Hold [HOME]
  for one second to switch to BUILD first.

### The screen

The header shows `SEQ`, `BUILD` and the track the tools work on (`T1`: the selected track). Under it four cards are
KNOB 1-4 of the layer: **LEN** (the sequence length in steps), **DIV** (the step division, `1/16`),
**SWG** (swing) and **GATE**. Turning them changes the selected track's sequence at once.

<!-- manual:figure seq-tools
in BUILD, hold SEQ
SEQ TOOLS | The layer: SEQ TOOLS, while SEQ is held.
T1 | The track the tools work on.
LEN | KNOB 1: the length in steps.
DIV | KNOB 2: the step division.
SWG | KNOB 3: swing.
GATE | KNOB 4: gate.
CLEAR | The tool cells: each names its key (F3) over its tool.
G5 GEN | The footer: G5 runs GEN ...
OCT- UNDO | ... and OCT- puts the sequence back.
-->

<!-- manual:figure-out seq-tools: written by tools/manual.py update; never edit by hand -->
![The screen, with numbered marks](img/fig-seq-tools.svg)

| | On the screen | What it is |
| --- | --- | --- |
| **1** | `SEQ TOOLS` | The layer: SEQ TOOLS, while SEQ is held. |
| **2** | `T1` | The track the tools work on. |
| **3** | `LEN` | KNOB 1: the length in steps. |
| **4** | `DIV` | KNOB 2: the step division. |
| **5** | `SWG` | KNOB 3: swing. |
| **6** | `GATE` | KNOB 4: gate. |
| **7** | `CLEAR` | The tool cells: each names its key (F3) over its tool. |
| **8** | `G5 GEN` | The footer: G5 runs GEN ... |
| **9** | `OCT- UNDO` | ... and OCT- puts the sequence back. |
<!-- /manual:figure-out -->

Below them are the tool cells, in the keyboard's order. **Every cell names its key** over its tool (`F3` over `CLEAR`)
and lights while you hold that key. The first row is F3 to B3, the second C4 to F4 (E4 has no cell), the third D5 to
G5:

| Key | Cell | What the header says |
| --- | --- | --- |
| F3 | CLEAR | `SEQUENCE CLEARED` |
| G3 | REV | `REVERSED` |
| A3 | <SHIFT | `SHIFTED LEFT` |
| B3 | SHIFT> | `SHIFTED RIGHT` |
| C4 | RAND | `RANDOM NOTES` |
| D4 | COOK | `COOKED 1`, `COOKED 2`, ... or `NOTHING TO COOK` |
| F4 | EUCLID | opens the EUCLID editor (below) |
| D5 | x2 | `DOUBLED: 32 STEPS` (from 16 steps) |
| E5 | /2 | `HALVED: 8 STEPS` (from 16 steps) |
| F5 | DEL | `STEP CLEARED`, or `STEP IS EMPTY` when there is nothing to clear |
| G5 | GEN | `GENERATED` |

The cells are paired with the keys by the message each key shows. The other white keys (E4, G4, A4, B4, C5) and the
black keys did nothing on the factory project's first track (an ANALOG sound); what the black keys do on a DRUM track
is not covered by this manual yet.

A few things seen on the emulator that are worth knowing:

- **COOK** needs notes to work on. On the factory sequence it says `NOTHING TO COOK`; after RANDOM (C4) it says
  `COOKED 1`, and `COOKED 2` when pressed again. What it changes in the notes is not described here yet.
- **DEL** clears (deletes) one step: after RANDOM it says `STEP CLEARED`, pressed again `STEP IS EMPTY`. Which step it
  clears is not shown on this screen and is not described here yet.
- **x2 and /2** change the length: LEN reads `32 STEP` or `8 STEP` afterwards.

### EUCLID

F4 opens the EUCLID editor in place of the tools. The header shows the pattern, for example `EUCLID 4/16` (4 hits in
16 steps). KNOB 1 sets **HITS**, KNOB 2 **STEPS** and KNOB 3 **ROT** (rotation; the header then reads `EUCLID 4/16 +1`).
The footer says what the octave buttons do:

<!-- manual:figure euclid
in BUILD, hold SEQ, F4
EUCLID 4/16 | The pattern: 4 hits in 16 steps.
HITS | KNOB 1: hits.
STEPS | KNOB 2: steps.
ROT | KNOB 3: rotation.
OCT+ APPLY | OCT+ applies the pattern.
OCT- CANCEL | OCT- cancels.
-->

<!-- manual:figure-out euclid: written by tools/manual.py update; never edit by hand -->
![The screen, with numbered marks](img/fig-euclid.svg)

| | On the screen | What it is |
| --- | --- | --- |
| **1** | `EUCLID 4/16` | The pattern: 4 hits in 16 steps. |
| **2** | `HITS` | KNOB 1: hits. |
| **3** | `STEPS` | KNOB 2: steps. |
| **4** | `ROT` | KNOB 3: rotation. |
| **5** | `OCT+ APPLY` | OCT+ applies the pattern. |
| **6** | `OCT- CANCEL` | OCT- cancels. |
<!-- /manual:figure-out -->


- **OCT+ applies** it to the sequence: `EUCLID APPLIED`.
- **OCT- cancels**: `EUCLID CANCELLED`, and the tools come back.

### Undo

- **While the tools are open, OCT- puts everything back** as it was when you opened them: the header says
  `SEQUENCE PUT BACK`. This covers the knobs too: LEN turned from 16 down to 8 reads 16 again.
- **After you let go of [SEQ]** the header says `HOLD [SAVE] UNDO`. Holding [SAVE] then shows `UNDO/REDO T1`.

### On the screen

Since firmware 2.1.1 the header shows a message whole, for example `SEQUENCE CLEARED`, and the layer's name reads
`SEQ TOOLS`. The cells' names are short enough for the large letters: `REV` for REVERSE, `RAND` for RANDOM, `DEL` for
DELETE STEP.

<!-- manual:example
in BUILD, hold SEQ -> "LEN" and "DIV" and "SWG" and "GATE"
in BUILD, hold SEQ, F3 -> "SEQUENCE CLEARED"
in BUILD, hold SEQ, G3 -> "REVERSED"
in BUILD, hold SEQ, A3 -> "SHIFTED LEFT"
in BUILD, hold SEQ, B3 -> "SHIFTED RIGHT"
in BUILD, hold SEQ, C4 -> "RANDOM NOTES"
in BUILD, hold SEQ, D4 -> "NOTHING TO COOK"
in BUILD, hold SEQ, C4, D4 -> "COOKED 1"
in BUILD, hold SEQ, D5 -> "DOUBLED: 32 STEPS" and "32"
in BUILD, hold SEQ, E5 -> "HALVED: 8 STEPS" and "8"
in BUILD, hold SEQ, C4, F5 -> "STEP CLEARED"
in BUILD, hold SEQ, C4, F5, F5 -> "STEP IS EMPTY"
in BUILD, hold SEQ, G5 -> "GENERATED"
in BUILD, hold SEQ, C#4 -> no message
in BUILD, hold SEQ, turn K1 -8 -> "8" and "STEP"
in BUILD, hold SEQ, turn K1 -8, tap OCT- -> "SEQUENCE PUT BACK" and "16"
in BUILD, hold SEQ, F4 -> "EUCLID 4/16" and "HITS" and "STEPS" and "ROT"
in BUILD, hold SEQ, F4, turn K1 +2 -> "EUCLID 6/16"
in BUILD, hold SEQ, F4, turn K3 +1 -> "EUCLID 4/16 +1"
in BUILD, hold SEQ, F4, turn K1 +2, tap OCT+ -> "EUCLID APPLIED"
in BUILD, hold SEQ, F4, tap OCT- -> "EUCLID CANCELLED"
in BUILD, hold SEQ, C4, let go -> "HOLD [SAVE] UNDO"
in BUILD, hold SEQ, C4, let go, hold SAVE -> "UNDO/REDO T1"
in BUILD, tap SEQ -> "HOLD [SEQ] QUICK"
in BUILD, tap SEQ, tap SEQ, F3 -> "SEQUENCE CLEARED" and "DEL"
in BUILD, hold SEQ -> "F3" and "RAND" and "D5" and "G5"
in PLAY, hold SEQ -> "STEP SEQ: HOLD HOME"
-->

## 11.9 REC SET: click, count-in and clearing

<!-- manual:task "metronome" "click" "count-in" "clear the sequence" -->
<!-- manual:page SEQ REC SET -->
<!-- manual:where-out: written by tools/manual.py update; never edit by hand -->
**Where:** PLAY·ALL ○ · PLAY·LEAN ○ · BUILD ● — in BUILD: hold [REC]
<!-- /manual:where-out -->

<!-- manual:covers rec-set 36e623fc3a93 -->

**For:** the click and count-in for recording, and clearing the track's sequence.

Each row starts with its key's cell, the key over the row's name (`F3` over `CLEAR`, `G3` `CLICK`, `A3` `COUNT`, `B3`
`LEVEL`), lit while the key is held; the values follow, the one now set filled. KNOB 1-3 sit on the cards above. In BUILD the header shows the track (`T1`) with the `ALGO` keycap, the knob that selects the track (2.4).

| Knob or key | On the screen | What it does |
| --- | --- | --- |
| K1, G3 | `CLICK` | The click: `OFF`, `IN REC` (only while recording) or `ON`. |
| K2, A3 | `COUNT` | Count-in before recording: `OFF`, `1 BAR` or `2 BARS`. |
| K3, B3 | `LEVEL` | How loud the click is: `LOW`, `MID`, `HIGH`. |
| F3 | `CLEAR` | Clears the sequence of the track (`SEQUENCE CLEARED`); the pad says what is there (`T1 SEQUENCE`, `T1 EMPTY`). |
| [OCT-] | `UNDO` | Puts back what you changed since you held [REC]: `REC PUT BACK`. |

<!-- maintainer: CLICK IN REC = "click only while recording" is from the source (click.c CLICK_REC), not checked on the
     emulator (no sound in the probe). -->

<!-- manual:example
in BUILD, hold REC -> header "REC SET" and "CLICK" and "COUNT" and "LEVEL" and "CLEAR" and "T1 EMPTY"
in BUILD, hold REC -> "F3" and "G3" and "A3" and "B3"
in BUILD, hold REC, turn K1 +1 -> "IN REC"
in BUILD, hold REC, G3 -> "CLICK IN REC"
in BUILD, hold REC, turn K2 +5 -> "2 BARS"
in BUILD, hold REC, A3 -> "COUNT-IN 1 BAR"
in BUILD, hold REC, B3 -> "CLICK LEVEL HIGH"
in BUILD, hold REC, turn K3 -1 -> "LOW"
in BUILD, hold REC, F3 -> "NOTHING TO CLEAR"
in BUILD, tap SEQ, turn K2 +1, hold REC, F3 -> "SEQUENCE CLEARED"
in BUILD, hold REC, turn K1 +1, tap OCT- -> "REC PUT BACK"
-->

## 11.10 Record into the sequence

<!-- manual:task "record in BUILD" "live recording" "step recording" "record notes into the sequence" "arm a track" -->

**For:** playing notes into the selected track's sequence instead of turning knobs. [REC] arms the selected track; tap
it again to stop. The REC light is on while a track is armed.

| Where you tap [REC] | On the screen | What happens |
| --- | --- | --- |
| Any page, music stopped | footer `LIVE REC` | The music starts and what you play is recorded at the play position. |
| STEP page, music stopped | `KEYS WRITE STEPS` | Step recording: each key writes the step under the cursor and moves on; the music stays stopped. With `CHORD ENTRY` `ADD` ([21.3](21-system.md#213-control-how-buttons-and-knobs-react)): `KEYS ADD TO STEP`. |
| STEP page, music playing | `KEYS RECORD LIVE` | The keys record at the play head. |
| [SEQ] held + [REC] on the STEP page | `STEP REC` | Step recording on or off without starting the music. |

While a track is armed and the music plays, the knobs you turn for that track are recorded too, into its automation
(the AUTOMATION page, [11.7](#117-more-step-pages)): the header says `AUTOMATION RECORDED`. The arming stays when you go to PLAY (the REC mark in
the header, the track's symbol on red), where [REC] is the capture: to stop recording into the sequence, tap [REC] in BUILD.

Click and count-in for recording: REC SET ([11.9](#119-rec-set-click-count-in-and-clearing)).

<!-- maintainer: owner question "how do you record in BUILD" (2026-12-09). Checked: the messages, LIVE REC in the
     footer after REC on HOME, REC again takes it away, step recording moves the cursor (C4 E4 -> step 3). From the
     source, not checked on the emulator: "the music starts" (ui_input.c rec_tap transport_req = 1), the REC light
     (ui_input.c led_put), recording at the play position (the probe does not read the recorded notes back). -->

<!-- manual:example
in BUILD, tap REC, wait 500, tap SEQ -> "LIVE REC"
in BUILD, tap REC, wait 500, tap REC, tap SEQ -> "1/3"
in BUILD, tap SEQ, tap REC -> "KEYS WRITE STEPS"
in BUILD, tap SEQ, tap REC, C4, E4 -> "3"
in BUILD, tap SEQ, tap PLAY, tap REC -> "KEYS RECORD LIVE"
in BUILD, tap SEQ, hold SEQ, tap REC -> "STEP REC"
-->

<!-- manual:screens -->
<!--
For the maintainers, not the reader: the screens of this chapter (screen reference docs/manual/screens/).
- SEQ TOOLS (screens/seq-tools.md): Quick layer: hold SEQ.
- REC SET (screens/rec-set.md): Quick layer: hold REC.
- SEQ (screens/play-seq.md): PLAY area SEQ.
- STEP (screens/page-step.md): BUILD page in the SEQ family.
- DETAIL (screens/page-detail.md): BUILD page in the SEQ family.
- AUTOMATION (screens/page-automation.md): BUILD page in the SEQ family.
-->
<!-- /manual:screens -->
