<!-- SPDX-License-Identifier: GPL-3.0-only -->
<!-- Copyright (C) 2026 bonszaimusic -->
# Caravel 2.2.0

Released 2026-12-12. [Downloads](https://github.com/bonszaimusic/caravel/releases/tag/v2.2.0). Caravel 2.2.0 brings NOISE back as the seventh engine, lets ELASTIC's springs swing back on the beat and adds a second LOOP page that makes and changes a melody. **Read “Project format” below before you save with 2.2.0:** a project that uses NOISE or ELASTIC SYNC does not open on 2.1. The checks are listed at the end, including what has not been run.

> **📖 The [Caravel manual](https://bonszaimusic.github.io/caravel/manual/)** explains every page and every knob of 2.2.0, one chapter per button, with search, an A to Z index and a PLAY ALL / PLAY LEAN / BUILD filter. NOISE has its own chapter.

## What is new

### NOISE, the seventh engine

- Felucca's NOISE engine is back: noise, DUST crackle and the LFSR and META shift-register sources through a resonant filter that can follow the keys, with drift. Choose it in EDIT SET with key E4, after ENSEMBLE; INIT and CLEAN move to F4 and G4.
- Caravel makes it rougher to play. `DIRT` (instead of Felucca's `CRSH`) drives the sound into a wavefolder and then into sample-and-hold and fewer bits; the last steps of `RES` ring almost on their own. PLAY's knobs are `FREQ` `RES` `DIRT` `COLR`.
- Twelve sounds for drones and textures: OPEN WIND, NOISE CHORD, SLOW SWEEP, BROWN TIDE, CRUSHED AIR, RAIN ROOF, EMBERS, LOW BUZZ, CHIP HUM, SCREAM, FOLD STORM and GRIT DRONE, with long fades; SLOW SWEEP and BROWN TIDE move the filter with a slow LFO.
- Like the other six engines NOISE has its own colour (ash lilac), its own picture on the sound panel (wind: slanted streaks and dust) and its own symbol in the PLAY and BUILD header.
- The web editor knows NOISE as the device has it: `DIRT` and the twelve sounds.
- [Manual: NOISE](https://bonszaimusic.github.io/caravel/manual/noise/)

### ELASTIC SYNC: springs back on the beat

- SPRINGS K4 `SYNC` (`FREE`, `1/8`, `1/4`, `1/2`, `1` = a bar), in PLAY and BUILD, for each track.
- The knob still answers at once: the value goes where you turned it and waits there, then swings back on the next such note of the running transport, internal or external clock. While the transport stands still `SYNC` works as `FREE`.
- While the transport runs, BOUNCE follows its position, also with `SYNC` on `FREE`, so the swing stays on the beat when the tempo changes.
- [Manual 7.4: ELASTIC and SPRINGS](https://bonszaimusic.github.io/caravel/manual/lfo/)

### LOOP page 2, VARY: make and change a melody

- In PLAY tap SEQ and turn SELECT one detent: `VARY 2/2`.
- K1 `EUCLID` spreads `1/16` … `16/16` hits over a bar and gives them the loop's notes in their order; with no loop and the clock running it makes a two-bar loop from the track's scale. K2 `VARY` moves `0 %` … `100 %` of the notes by a scale step, an octave or to another hit's note; back to 0 gives them back. K3 `SHIFT` moves the notes against the rhythm. K4 `FORM` plays the loop `ORIG`, `REV`, `INV` or `R+I`.
- Every detent changes the playing loop; all four knobs at their start give the loop as it was, and SEQ held + E or SAVE held puts it back. The result is saved as the loop; the knobs are not.
- [Manual 11: SEQ](https://bonszaimusic.github.io/caravel/manual/seq/)

## What is fixed

- **ELASTIC: FREE sets a sprung parameter free.** In PLAY the E pad of ELASTIC reads `FREE` (before `KICK`, from the retired EXCITE) and stays lit while it is on. With FREE on, the springs run on and turns are plain; a turn of a parameter that has a spring now frees it: the value you set stays and the other springs run on. Before, on the extra pages of SOUND, FX and the MIXER the spring kept swinging around the new value. Freeing the last spring of a track switches ELASTIC off for it.
- **GLO and ARP: a turn with LFO held goes back again (MOMENTARY)**, as on FX and ENV. With LFO held, K1 to K4 on LEVEL, TEMPO and the ARP pages change the value only until LFO is let go (`BACK`); on LEVEL that can be all four tracks at once. D E F G keep playing notes there.
- **Web tools and seven engines.** The web editor, the web backup and the update page refused a device that reports NOISE (`Unsupported FORMAT 2 device profile`). They now accept the six engines, or the six plus NOISE.

## The Academy stays with 1.x

The interactive lessons ("Academy") were written for the 1.x controls. They stay frozen in the [1.x archive](https://bonszaimusic.github.io/caravel/v1/emulator/), which now says so in a banner at the top; the 2.x emulator does not offer them, and their videos show 1.x too. For 2.2.0 the [manual](https://bonszaimusic.github.io/caravel/manual/) and the on-screen help are right. A 2.x Academy follows.

## Project format: read this before saving

- **2.1.1 and older cannot open a project that uses NOISE or `SYNC` other than `FREE`.** 2.1.x treats it as invalid data and does not load it, from a slot, from RESTORE LAST or from a backup. Nothing is deleted: install 2.2.0 again and the project opens as saved.
- To take a project back to 2.1, set its NOISE tracks to another engine and every `SYNC` to `FREE`, then save it with 2.2.0.
- Everything else stays as it was. A project without NOISE and with `SYNC` on `FREE` is saved exactly as by 2.1.1 and opens on both; a loop made with VARY is an ordinary loop. Projects, presets and backups of 2.1 and 1.x open in 2.2.0.
- The backup format stays **FORMAT 2**. NOISE is stored as engine 6, so the other six engines keep their numbers in projects, user presets and the editor.
- **Back up before updating**, and keep that backup with the firmware it was made with.

Coming from 2.0 or older? Read the [notes of 2.1.0](https://github.com/bonszaimusic/caravel/blob/v2.2.0/docs/release-210.md#project-format-read-this-before-saving) too.

## Checks

- **Run locally:** `tools/ci.sh pr` (host tests with sanitizers, target build and budgets, emulator, fuzzing). Native tests cover NOISE (including the filter at the top of `RES` and `DIRT`), saving and loading NOISE, `SYNC` and a VARY loop in one project, FREE and the LFO-held turns on GLO and ARP.
- **On an FM-1:** the owner played a test build with NOISE, ELASTIC SYNC and VARY on a device. The two fixes after it (FREE, LFO held on GLO and ARP) and this release package were **not run on a device**; nor was SYNC with an external MIDI clock.
- **Not available:** hosted CI.
