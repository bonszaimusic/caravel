<!-- SPDX-License-Identifier: GPL-3.0-only -->
<!-- Copyright (C) 2026 bonszaimusic -->
# Caravel 2.3.0

Released 2026-12-19. [Downloads](https://github.com/bonszaimusic/caravel/releases/tag/v2.3.0). Caravel 2.3.0 is about finding your way: the screen is easier to read, PLAY and BUILD work alike in more places, and turning PRESETS shows where you are in the list. The sound is unchanged, and projects of 2.2.0 and 2.3.0 open on both.

> **📖 The [Caravel manual](https://bonszaimusic.github.io/caravel/manual/)** explains every page and every knob of 2.3.0, one chapter per button, with search, an A to Z index and a PLAY ALL / PLAY LEAN / BUILD filter.

## What is new

### PRESETS shows the list while you turn

- Turn PRESETS, in PLAY or BUILD: the lower half of the screen shows the seven engines as symbols, the sound before (`PREV`), the sound now loaded with its engine, kind and place (`ANALOG KEYS 6/12`), and the one that comes next (`NEXT`).
- It follows every detent. It disappears 2.5 seconds after the last one, or at once when you press a button or turn another knob. The keys keep playing, so you can try sounds as you turn.
- With a favourites or category list chosen on the PRESETS page, it shows that list.
- Hold SAVE to go back to the sound you started from, as before.
- [Manual 2.3: BUILD and the HOME page](https://bonszaimusic.github.io/caravel/manual/workflow/)

### Text you can read from where you play

- Labels, key hints, messages and headers now use the larger face at full contrast instead of the small one. Long labels got shorter words: DRONE's `SPREAD` and `DETUNE` read `WIDTH` and `DTUNE`.
- The action keys in PLAY name the key with its octave (`D5`) under what it does, and say `HOLD`.

### The menu: every row on its own knob

- Tap GLO twice in BUILD. All seven tabs are named on the screen. A tab shows at most four rows, each on the knob beside it, K1 to K4.
- SELECT turns the pages, ALGO the tabs. On a row that opens or does something, turn its knob right.
- Changing one of the `T1` to `T4 CHANNEL` rows sets `MIDI IN` to `TRACK`, so the channel takes effect.

### PLAY and BUILD alike

- Holding GLO, FX, SEQ, REC, SEL or EDIT shows the same cells in both: every key with its name, in the keyboard's order, lit while it is held.
- GLO opens CLOCK (tempo) first, in both. A further tap turns to the next page in BUILD too.
- In BUILD, SEL opens CHORDS first and LFO opens LFO DEST, as PLAY opens on the chords and on the LFO's amounts.
- The header of BUILD shows the ALGO keycap beside the track: that knob selects the track.

### LFO: the setup pages are in BUILD only

- In PLAY, LFO has 12 pages instead of 16: the setup pages of RANDOM, JOURNEY, SPRING and PAIR are gone there.
- In BUILD they follow MOD: `RANDOM SETUP`, `JOURNEY SETUP`, `SPRINGS` with `SPRING SETUP` behind it, `PAIR SETUP`.
- Hold HOME for one second on RANDOM, JOURNEY, ELASTIC or PAIR in PLAY to open its setup in BUILD, and again to go back.
- [Manual 7: LFO](https://bonszaimusic.github.io/caravel/manual/lfo/)

## What is clearer

- **Undo says so:** after every change that holding SAVE takes back, the screen says `HOLD [SAVE] UNDO`.
- **STEP: why a note does not get longer.** LEN stops at the next step that has a note; the header now names it (`STEP 3 HAS A NOTE`). Reported by a viewer.
- **Automation recorded without noticing:** an armed track records knob moves in PLAY too. The screen now says `AUTOMATION RECORDED`. Reported by a viewer.
- **New words:** `STS/RV` (before `MIX`) on FX SENDS for the share between the effect and the reverb, `MACRO 1-4` for the page with the four macro knobs, `NEW` for an empty project, `NEXT BAR` for restarting every track at the next bar, `DEL STP` for removing a step, `IN REC` for a click only while recording.

## Project format

- Unchanged. Projects, presets and backups of 2.2.0 open in 2.3.0 and the other way round.
- **Your own page set (MY 1, MY 2):** if you had switched the TEMPO page off in it, the LEVEL page is off after the update and CLOCK is shown, because CLOCK is now the first page of GLO. Switch LEVEL on again in the set if you want it.
- Coming from 2.1.1 or older? Those versions cannot open a project that uses NOISE or ELASTIC `SYNC`: read the [notes of 2.2.0](https://github.com/bonszaimusic/caravel/blob/v2.3.0/docs/release-2.2.0.md#project-format-read-this-before-saving).
- **Back up before updating**, and keep that backup with the firmware it was made with.

## Checks

- **Run locally:** `tools/ci.sh release` (host tests with sanitizers, target build and budgets, emulator, fuzzing), and the manual's examples on the emulator.
- **On an FM-1:** the owner installed and tried a test build with the same firmware source. This release package itself was **not run on a device**.
- **Not measured on the device:** CPU load while the PRESETS strip is shown; external MIDI clock.
- **Not available:** hosted CI.
