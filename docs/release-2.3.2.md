<!-- SPDX-License-Identifier: GPL-3.0-only -->
<!-- Copyright (C) 2026 bonszaimusic -->
# Caravel 2.3.2

Released 2026-12-19. [Downloads](https://github.com/bonszaimusic/caravel/releases/tag/v2.3.2). Caravel 2.3.2 tidies the sound and ARP pages: a control that stood on two or three pages of the same button is now on one. It also puts right the status line in PLAY. The sound and the project format are unchanged. What is new in 2.3 is in the [release notes of 2.3.0](https://github.com/bonszaimusic/caravel/blob/v2.3.2/docs/release-2.3.0.md).

> **📖 The [Caravel manual](https://bonszaimusic.github.io/caravel/manual/)** explains every page and every knob of 2.3.2, one chapter per button, with search, an A to Z index and a PLAY ALL / PLAY LEAN / BUILD filter.

## What has changed

- **PLAY, EDIT:** the pages that only repeated knobs of `KNOBS` and `EDIT` are gone. PHYS, DRONE, ENSEMBLE and NOISE have 5 pages instead of 7, ANALOG has 6 instead of 8.
- **ANALOG, the filter type:** `TYPE` (`LP`, `BP`, `HP`) is KNOB 3 on the page `MORE`, in PLAY and BUILD. The page `FILTER` is gone; `CUT`, `RES` and `KTR` are where they were, on `EDIT 2` in BUILD and on `KNOBS` and `DRIVE` in PLAY.
- **ANALOG in PLAY:** the page with `DRV` and `KTR` is called `DRIVE` (before: `EDIT 2`).
- **MUTE** is on the MIXER and in GLO SET (hold GLO). It is no longer on `VOICE 2`.
- **PLAY, ARP:** two pages instead of three. The second one is `ARP 2`, as in BUILD, with `ORD` on KNOB 4, in the set LEAN too.

`PAN` stays on `VOICE 2` and on the MIXER, because a step can lock it only from a sound page.

## What is fixed

- **PLAY, the status line** above the page strip (`HARM C HOLD`, `RANDOM READY`, `JOURNEY OFF`) stood directly on the strip and looked cut at the bottom.

## Project format

Unchanged: projects, presets and backups of 2.2.0, 2.3.0, 2.3.1 and 2.3.2 open on all four. Only pages changed; stored step locks and recorded movements are untouched. Coming from 2.1.1 or older, read the [notes of 2.2.0](https://github.com/bonszaimusic/caravel/blob/v2.3.2/docs/release-2.2.0.md#project-format-read-this-before-saving). If you made your own page set (MY 1, MY 2) with 2.2.0 or older, read the [note of 2.3.0](https://github.com/bonszaimusic/caravel/blob/v2.3.2/docs/release-2.3.0.md#project-format).

## Checks

- **Run locally:** `tools/ci.sh release` (host tests with sanitizers, target build and budgets, emulator, fuzzing). All sound pages of the seven engines were counted in the emulator, in PLAY and BUILD: no control twice, none missing.
- **NOT RUN:** this release package and these changes on an FM-1, and its update path.
- **Not available:** hosted CI.
