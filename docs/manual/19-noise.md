<!-- SPDX-License-Identifier: GPL-3.0-only -->
<!-- Copyright (C) 2026 bonszaimusic -->
# 19 NOISE

<!-- manual:toc -->
**Contents**

- [19.1 SOUND in PLAY: where NOISE's knobs are](#191-sound-in-play-where-noises-knobs-are)
- [19.2 EDIT 1: source and filter](#192-edit-1-source-and-filter)
- [19.3 EDIT 2: movement](#193-edit-2-movement)
- [19.4 The sounds](#194-the-sounds)
<!-- /manual:toc -->

<!-- manual:summary -->
The NOISE engine: noise, crackle and shift-register buzz through a resonant filter that can follow the keys, made rough
with DIRT (drive, fold, crush), for drones and textures, and its twelve sounds.
<!-- /manual:summary -->

NOISE plays up to eight notes at once on a track. With a high `RES` and `TRK` at `100 %` the filter follows the keys:
a held chord tunes the noise to its notes; at the very top of `RES` the band almost rings on its own. `DIRT` makes it
rough: first a fold, then fewer samples and bits. How to choose it: [8.5 EDIT SET](08-edit.md#85-edit-set-engine-and-sound).

<!-- maintainer: Felucca's NOISE engine (firmware/engines/src/eng_noise.c, unchanged) with Caravel's presets
     (firmware/src/eng_noise_cv.c). Meanings from the source's header comment, not checked on the emulator (sound). -->

<!-- manual:part play -->

## 19.1 SOUND in PLAY: where NOISE's knobs are

<!-- manual:task "noise knobs" "noise in play" -->

**For:** finding a NOISE control while you play. Tap [EDIT] until the page is shown.

| PLAY page | K1 | K2 | K3 | K4 |
| --- | --- | --- | --- | --- |
| `KNOBS` | `FREQ` | `RES` | `DIRT` | `COLR` |
| `EDIT` | `MODE` | `TRK` | `DENS` | `DRFT` |
| `ENGINE 2` | `MODE` | `COLR` | `FREQ` | `RES` |

<!-- manual:example
in BUILD, tap SAVE, turn SELECT +2, turn K2 +6, wait 2000, long press HOME, tap EDIT -> "FREQ" and "RES" and "DIRT" and "COLR" and "KNOBS"
in BUILD, tap SAVE, turn SELECT +2, turn K2 +6, wait 2000, long press HOME, tap EDIT, tap EDIT -> "MODE" and "TRK" and "DENS" and "DRFT"
in BUILD, tap SAVE, turn SELECT +2, turn K2 +6, wait 2000, long press HOME, tap EDIT, tap EDIT, tap EDIT -> "ENGINE 2" and "MODE" and "COLR"
-->

<!-- manual:part build -->

## 19.2 EDIT 1: source and filter

<!-- manual:task "noise colour" "noise mode" "resonant noise" "tuned noise" -->

**For:** what makes the noise and the band it sounds in.

| Knob | On the screen | What it does |
| --- | --- | --- |
| K1 | `MODE` | The source: `ANLG` noise, `DUST` crackle, `LFSR` shift-register buzz, `META` metallic tones. |
| K2 | `COLR` | The colour: `0 %` white, half way pink, `100 %` brown (darker). |
| K3 | `FREQ` | The filter's frequency, in `Hz`. |
| K4 | `RES` | `0 %` a low-pass; toward `100 %` a narrow band that rings at `FREQ`; the last steps ring almost on their own (a whistle at `FREQ`). |

<!-- manual:example
in BUILD, tap SAVE, turn SELECT +2, turn K2 +6, wait 2000, tap EDIT, wait 1500 -> "MODE" and "COLR" and "FREQ" and "RES"
in BUILD, tap SAVE, turn SELECT +2, turn K2 +6, wait 2000, tap EDIT, wait 1500, turn K1 +1 -> "DUST"
in BUILD, tap SAVE, turn SELECT +2, turn K2 +6, wait 2000, tap EDIT, wait 1500, turn K1 +3 -> "META"
in BUILD, tap SAVE, turn SELECT +2, turn K2 +6, wait 2000, tap EDIT, wait 1500, turn K4 +200 -> "100 %"
-->

## 19.3 EDIT 2: movement

<!-- manual:task "key tracking" "drift" "crackle" "bit crush" "noise distortion" "wavefolder" -->

**For:** how the filter follows the keys and wanders, and how rough the sound gets.

| Knob | On the screen | What it does |
| --- | --- | --- |
| K1 | `TRK` | How far `FREQ` follows the key: `100 %` a semitone per semitone, around C4. |
| K2 | `DENS` | `ANLG`, `DUST`: how many crackles a second, `0 %` none. `LFSR`, `META` show `LEN`: the register's length, its pattern. |
| K3 | `DRFT` | A slow random wander of `FREQ`, the level following it. |
| K4 | `DIRT` | `ANLG`, `DUST`: `0 %` clean; to half way the noise is driven into a fold (rougher, brighter); above, fewer samples and bits as well. `LFSR`, `META` show `CLK`: how many semitones above the key the register runs. |

<!-- manual:example
in BUILD, tap SAVE, turn SELECT +2, turn K2 +6, wait 2000, tap EDIT, turn SELECT +1, wait 1500 -> "TRK" and "DENS" and "DRFT" and "DIRT"
in BUILD, tap SAVE, turn SELECT +2, turn K2 +6, wait 2000, tap EDIT, turn SELECT +1, wait 1500, turn K1 +200 -> "100 %"
in BUILD, tap SAVE, turn SELECT +2, turn K2 +6, wait 2000, tap EDIT, turn SELECT +1, wait 1500, turn K3 -200 -> "0 %"
-->

## 19.4 The sounds

<!-- manual:task "noise presets" "noise sounds" "drone texture" -->

**For:** a starting point. In EDIT SET (hold [EDIT] in BUILD) with `ENG` `NOISE`, K2 `No.` goes through twelve sounds:
`OPEN WIND`, `NOISE CHORD`, `SLOW SWEEP`, `BROWN TIDE`, `CRUSHED AIR`, `RAIN ROOF`, `EMBERS`, `LOW BUZZ`, `CHIP HUM`, and the
rough ones `SCREAM`, `FOLD STORM`, `GRIT DRONE`. Each fades in and out slowly; hold a chord. `SLOW SWEEP` and `BROWN TIDE`
move the filter with the LFO.

<!-- maintainer: the LFO on the filter of SLOW SWEEP / BROWN TIDE: ui.c noise_motion_values (matrix slot 1, LFO -> CUT). -->

<!-- manual:example
in BUILD, hold EDIT, E4 -> "1" and "/12" and "ENGINE NOISE" and "OPEN WIND"
in BUILD, hold EDIT, E4, turn K2 +1 -> "2" and "/12" and "NOISE CHORD"
in BUILD, hold EDIT, E4, turn K2 +9 -> "10" and "/12" and "SCREAM"
-->

<!-- manual:screens -->
<!--
For the maintainers, not the reader: the screens of this chapter (screen reference docs/manual/screens/).
none
-->
<!-- /manual:screens -->
