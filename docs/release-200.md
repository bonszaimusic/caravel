<!-- SPDX-License-Identifier: GPL-3.0-only -->
<!-- Copyright (C) 2026 bonszaimusic -->
# Caravel 2.0.0

**Status: prepared 2026-12-06, not published.** The list below is what the source contains; the checks are listed at the end, including what has not been run.

## What is new

### Screens and pages
- **The new UI is the standard build** (shared PLAY and BUILD pages, FX architecture V2, track rails). SHIMMER is off in this profile.
- **Page strip.** One strip at the same height on every page, with a set chip and a position bar; an area with one page shows that page as its tab. One page name per view; explanatory texts and numbers that a graphic already shows were removed (the rules are checked by `tests/uxl_ui_lint_test.c`: cut text, overlaps, set pills, phrases, numbers and duplicate names are errors).
- **Header.** PLAY names the selected sound (engine, then preset) and draws the four tracks as engine symbols, the selected one marked; the track footer is gone. A capture chip appears in the header while a capture exists. The harmony progress bar sits under the name rows. The header trembles while the master limiter works hard. BUILD names the sound in its header as well.
- **Engine pictures.** SOUND graph panels have a tint and a background picture per engine (drawn by how the engine works), SEM has its filter picture, and NO EFFECT cues mark settings that make no sound in the current state (for example SEM STATE under a band-pass or high-pass filter).
- **STASIS pages.** SETUP shows CAPT and HISTORY in the corners around the dial. HISTORY changes apply with the next capture; the corner shows the tier that is recording.
- **K knobs and notices.** K knobs no longer lag while turned. The page strip and footer do not flicker on PLAY pages that show a BUILD body. A chip names its choice in full (FOLLOW). MACRO MAP and SAVE pages fit above the PLAY strip.

### Sets
- **PLAY sets are the profiles:** ALL, LEAN, MY 1, MY 2 replace ESSENTIAL / AMBIENT / FULL and the PLAY LAYOUT menu. LEAN: two key pages per area, every SOUND engine page, MOVE with LFO 1, RANDOM and ELASTIC. MY 1 and MY 2 are editable: OCT+ in BUILD puts the page in or out (chip IN PLAY / NOT IN), OCT+ on LEVELS resets an edited set.

### WET / DRY
A second mix model per track. In BALANCE, **WET** crossfades the direct sound against the effect and **MIX** divides the effect between the creative send (delay, STASIS or SHIMMER) and the reverb, with `dry^2 + creative^2 + REV^2 = 1`. K3 WET and K4 MIX of the BUILD SENDS page. PARALLEL (the old independent DRY / sends) is the default and produces the same samples as 1.2.x. WET and MIX are targets of ELASTIC, RANDOM, JOURNEY, INTERACT, the HOME snapshots and the momentary knobs; MIDI CC 94 and 91 and the modulation destinations DLY and REV move WET and MIX while a track is in BALANCE. FX MODE no longer has a DRY card. See [WET_DRY_2026-12-06.md](WET_DRY_2026-12-06.md) for the model, the cost (flash +872 B, RAM +112 B at its introduction) and the tests.

### Sound
- **DIST** keeps its loudness over the whole DST range (average within about 0.01 dB; before, -2.5 to +4 dB). **INSERT** wet at MIX 100 % is as loud as the dry sound (before, up to 5 dB quieter depending on the type). Both are intended changes: the audio hashes of the patches that use DIST were renewed.
- **PHYS** MODAL and MEMB: 10 modes instead of 12 (a little darker), coefficients reused while nothing changes. STRNG and SYMP are unchanged.
- **CPU.** PHYS, DRONE and HADES need fewer instructions per sample and voice at the same samples (HADES bass notes about 40 %); the PHYS mode change is the exception above. Host measurements are instructions per sample on the build machine, not FM-1 cycles.

### Removed
- **AFTERBURNER** (1.0.0 feature, BUILD FX > AFTER). the new FX architecture (a permanent reverb, creative modes exclusive) has no AFTER tail and the AFTER page is gone. Projects of 1.x still load; their AFTERBURNER values are ignored, and saving a project with 2.0 stores AFTERBURNER as OFF, so keep a 1.x backup if you rely on it. The code stays in the tree behind `CARAVEL_AFTERBURNER`, but the FX V2 profile switches it off.

### Fixes
- ARP PROB 0 no longer plays about one step in 128.
- ENV held plus a K knob resets that parameter to its factory-preset value (then zero or default); level bars mark the original value.
- SEL ALL is judged by the opening track too; SEL shared-key undo; HARM ownership matrix covered by a native test.
- SOUND, ARP, MIX, SEQ, CAPTURE, SAVE and SYSTEM pages are covered by native matrix tests (`sound56_native_test`, `seq57_native_test`, `system58_native_test`).
- Installer: a generation 2 release record may carry a 2.x version.

## Project format and compatibility

- FORMAT 2, unchanged. Projects of 1.x load; a track stays PARALLEL until WET or MIX is turned on it.
- Sound is not sample-identical to 1.2.x for patches that use DIST or INSERT, and for PHYS MODAL / MEMB.
- Keep a backup before saving with 2.0 if you may go back to 1.x; the return path was not tested.

## Checks

- **Run locally:** `tools/ci.sh quick` on the release candidate commit; `tools/ci.sh pr` on the earlier candidate 2.0.0-rc1 (10 steps, OK). A `pr` run on the final commit belongs to the release run.
- **Run:** host tests for the WET / DRY model (`fx_wetdry_test`, `wetdry_targets_test`), PHYS cache equality (`tests/phys_cache_equal.c`: cached and uncached renders hash equal over all presets), UI lint over every design C frame.
- **Run by the owner on an FM-1:** test build 2.0.0-rc2-test9 (same firmware sources as this release, flashed with the installer) was accepted: display, pages, SETUP, FX MODE, PHYS, harmony bar. Earlier test builds showed 70 to 77 % CPU with voices shed at the owner's four-track setup; the PHYS cache and the 10 modes lower it, the setup can still run near the limit.
- **NOT RUN (owner):** the release package built from the release commit on an FM-1 and its update path; a CPU / shedding reading of test9 with four busy tracks was not taken.
- **Not available:** hosted CI.
