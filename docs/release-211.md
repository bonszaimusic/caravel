<!-- SPDX-License-Identifier: GPL-3.0-only -->
<!-- Copyright (C) 2026 bonszaimusic -->
# Caravel 2.1.1

Released 2026-12-09. [Downloads](https://github.com/bonszaimusic/caravel/releases/tag/v2.1.1). Caravel 2.1.1 is 2.1.0 with one fix; what is new in 2.1 is in the [release notes of 2.1.0](https://github.com/bonszaimusic/caravel/blob/v2.1.1/docs/release-210.md). The checks are listed at the end, including what has not been run.

> **📖 New: the [Caravel manual](https://bonszaimusic.github.io/caravel/manual/)** explains every page and every knob of 2.1.1, one chapter per button, with search, an A to Z index and a PLAY ALL / PLAY LEAN / BUILD filter.

## What is fixed

### The BUILD header shows messages whole

- Confirmations and layer titles in the BUILD header were cut off: after SEQ held and F3, SEQUENCE CLEARED read "SEQUEN...", and STEP CLEARED, RANDOM NOTES or the SEQ TOOLS title were cut the same way. A viewer reported it, thank you.
- A message now uses the free part of the header and is shown whole. Next to the IN PLAY chip a longer message is written in two rows, like the sound's engine and preset. Only a single word wider than the whole space is still shortened.
- Screens without a message look exactly as in 2.1.0.

## Project format

Unchanged from 2.1.0: projects, presets and backups are the same, and you can go back to 2.1.0 without losing anything. Read the [notes of 2.1.0](https://github.com/bonszaimusic/caravel/blob/v2.1.1/docs/release-210.md#project-format-read-this-before-saving) if you update from 2.0 or older.

## Checks

- **Run locally:** `tools/ci.sh pr` (host tests with sanitizers, target build and budgets, emulator, fuzzing). In the browser emulator the header was compared before and after the fix; screens without a message are pixel-identical.
- **NOT RUN:** this release package on an FM-1 and its update path. The fix was not run on a device.
- **Not available:** hosted CI.
