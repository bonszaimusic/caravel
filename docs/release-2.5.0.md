<!-- SPDX-License-Identifier: GPL-3.0-only -->
<!-- Copyright (C) 2026 bonszaimusic -->
# Caravel 2.5.0

Released 2026-12-20. [Downloads](https://github.com/bonszaimusic/caravel/releases/tag/v2.5.0). Caravel 2.5.0 gives the PHYS engine two new models, `BBD` and `B.LOOP`, with twelve sounds, and shows each PHYS model in its own colour. There is no 2.4. **Read “Project format” below before you go back to an older version.** The checks are listed at the end, including what has not been run.

> **📖 The [Caravel manual](https://bonszaimusic.github.io/caravel/manual/)** explains every page and every knob of 2.5.0, one chapter per button, with search, an A to Z index and a PLAY ALL / PLAY LEAN / BUILD filter.

## What is new

### PHYS: BBD and B.LOOP, a tuned delay line

- **`MODEL` has six values instead of four.** `BBD` feeds an oscillator and noise into a short delay line (a bucket brigade) that is tuned to the note; its feedback makes it ring. It plays tones between an oscillator and a string: hollow pipes, bowed sounds, basses, slow pads.
- **Seven controls of its own:** `WAVE`, `NOISE` and `TONE` shape what goes in; `FDBK` sets how long the line rings (left of the middle hollow, with odd overtones only), `DAMP` how bright it stays, `LINE` its pitch against the oscillator (`-19` to `+19` semitones), `GRIT` how coarse it is.
- **`B.LOOP`** is the same line with an envelope that repeats: attack and decay start over while you hold the key, `DEC` sets the speed.
- **`SHP` works with both:** ENV, LFO and MOD move `FDBK`, for each voice on its own.
- **Twelve sounds**, after HARP in the PHYS list: BUCKET STRING, HOLLOW PIPE, BOWED SAW, BUCKET BASS, BROKEN TINE, CLOCK PAD, FIFTH REED, BUCKET LOOP, ROUND BASS, BRASS SWELL, SOFT MELODY and SLOW HORIZON. The short, plucked ones are quieter than the held ones, as with the other PHYS models.
- The web editor knows the two models and the twelve sounds.
- [Manual: PHYS](https://bonszaimusic.github.io/caravel/manual/phys/)

### See which PHYS model you play

- **Each model has its own colour and lines** behind the knobs: `MODAL` green, `STRNG` straw, `MEMB` clay, `SYMP` sea blue, `BBD` violet, `B.LOOP` berry. The picture changes as you turn `MODEL`. The MIXER shows it too.
- **The PRESETS list and the strip that shows while PRESETS turns** have the picture of every sound's engine, and name PHYS sounds by their model. The chosen sound has a cyan frame instead of a cyan bar.
- The palettes MONO and GREY stay plain.

## Project format

- Projects, presets and backups of 2.2.0 and 2.3.x open in 2.5.0 and sound as before. A project without `BBD` and `B.LOOP` opens on all of them.
- **A project that uses `BBD` or `B.LOOP` opens on 2.2.0 to 2.3.2, but sounds different there:** these versions do not know the two models and play the track as `MODAL` or `STRNG`. Load it in 2.5.0 again and it is right, as long as the older version did not save over it.
- **Own sounds (USER) made with `BBD` or `B.LOOP` do not survive an older version.** Back up before you go back.
- Coming from 2.1.1 or older, read the [notes of 2.2.0](https://github.com/bonszaimusic/caravel/blob/v2.5.0/docs/release-2.2.0.md#project-format-read-this-before-saving). If you made your own page set (MY 1, MY 2) with 2.2.0 or older, read the [note of 2.3.0](https://github.com/bonszaimusic/caravel/blob/v2.5.0/docs/release-2.3.0.md#project-format).

## Checks

- **Run locally:** `tools/ci.sh release` (host tests with sanitizers, target build and budgets, emulator, fuzzing). For the two models: pitch from C1 to C7, the extremes of all knobs (every voice ends), saving and loading in projects and USER sounds.
- **On an FM-1, with a test build of the same models:** four `BBD` tracks with the sequencer, 63 % load (66 % at most), no voice dropped in four minutes. The colours were looked at with a later test build.
- **NOT RUN:** this release package on an FM-1, and its update path.
- **Not available:** hosted CI.
