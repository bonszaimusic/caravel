<!-- SPDX-License-Identifier: GPL-3.0-only -->
<!-- Copyright (C) 2026 bonszaimusic -->
# Caravel 2.3.1

Released 2026-12-19. [Downloads](https://github.com/bonszaimusic/caravel/releases/tag/v2.3.1). Caravel 2.3.1 is 2.3.0 with texts that were cut off on the screen put right; nothing else changes. What is new in 2.3 (a screen that is easier to read, PLAY and BUILD alike, the PRESETS strip) is in the [release notes of 2.3.0](https://github.com/bonszaimusic/caravel/blob/v2.3.1/docs/release-2.3.0.md).

> **📖 The [Caravel manual](https://bonszaimusic.github.io/caravel/manual/)** explains every page and every knob of 2.3.1, one chapter per button, with search, an A to Z index and a PLAY ALL / PLAY LEAN / BUILD filter.

## What is fixed

- **PLAY, the action keys:** the word `HOLD` beside them was cut at the bottom, on the start page too.
- **LOOP and VARY:** `K1` to `K4` touched the lower edge of their frames.
- **BUILD, the message above the page strip:** `HOLD [SAVE] UNDO` and the other messages there were cut at the bottom.
- **SAVE, PROJECT and USER:** `OCT-` covered the end of `EDIT NAME`. Beside a longer action such as `LOAD` the `NAME` hint is left out; EDIT still opens the name screen.
- **FX REGION and TEXTURE:** the ring around the knob you turn covered the bottom of its value.

## Project format

Unchanged: projects, presets and backups of 2.2.0, 2.3.0 and 2.3.1 open on all three. Coming from 2.1.1 or older, read the [notes of 2.2.0](https://github.com/bonszaimusic/caravel/blob/v2.3.1/docs/release-2.2.0.md#project-format-read-this-before-saving). If you made your own page set (MY 1, MY 2) with 2.2.0 or older, read the [note in 2.3.0](https://github.com/bonszaimusic/caravel/blob/v2.3.1/docs/release-2.3.0.md#project-format) about the LEVEL page.

## Checks

- **Run locally:** `tools/ci.sh release` (host tests with sanitizers, target build and budgets, emulator, fuzzing). The screens and examples of the manual were scanned in the emulator for cut texts, before and after the fix.
- **NOT RUN:** this release package and these fixes on an FM-1, and its update path.
- **Not available:** hosted CI.
