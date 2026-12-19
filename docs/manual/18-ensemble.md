<!-- SPDX-License-Identifier: GPL-3.0-only -->
<!-- Copyright (C) 2026 bonszaimusic -->
# 18 ENSEMBLE

<!-- manual:toc -->
**Contents**

- [18.1 SOUND in PLAY: where ENSEMBLE's knobs are](#181-sound-in-play-where-ensembles-knobs-are)
- [18.2 EDIT 1: the timbre](#182-edit-1-the-timbre)
- [18.3 EDIT 2: the ensemble](#183-edit-2-the-ensemble)
- [18.4 The sounds](#184-the-sounds)
<!-- /manual:toc -->

<!-- manual:summary -->
The ENSEMBLE engine (`ENSEMB` on the screen): string, choir and dark registers through a built-in ensemble, and its
fourteen sounds.
<!-- /manual:summary -->

ENSEMBLE plays up to six notes at once on a track. How to choose it: [8.5 EDIT SET](08-edit.md#85-edit-set-engine-and-sound).

<!-- maintainer: six voices (eng_ensemble.c .poly = 6), from the source, not checked on the emulator. -->

<!-- manual:part play -->

## 18.1 SOUND in PLAY: where ENSEMBLE's knobs are

<!-- manual:task "ensemble knobs" "ensemble in play" "string machine" -->

**For:** finding an ENSEMBLE control while you play. Tap [EDIT] until the page is shown.

| PLAY page | K1 | K2 | K3 | K4 |
| --- | --- | --- | --- | --- |
| `KNOBS` | `MORPH` | `ENS` | `TONE` | `MIX` |
| `EDIT` | `REG` | `DRIFT` | `RATE` | `TEXT` |
| `EDIT 1` | `REG` | `MORPH` | `TONE` | `DRIFT` |
| `ENGINE 2` | `ENS` | `RATE` | `TEXT` | `MIX` |

<!-- manual:example
in BUILD, tap SAVE, turn SELECT +2, turn K2 +5, wait 2000, long press HOME, tap EDIT -> "MORPH" and "ENS" and "TONE" and "MIX" and "KNOBS"
in BUILD, tap SAVE, turn SELECT +2, turn K2 +5, wait 2000, long press HOME, tap EDIT, tap EDIT -> "REG" and "DRIFT" and "RATE" and "TEXT"
in BUILD, tap SAVE, turn SELECT +2, turn K2 +5, wait 2000, long press HOME, tap EDIT, tap EDIT, tap EDIT -> "EDIT 1" and "MORPH"
in BUILD, tap SAVE, turn SELECT +2, turn K2 +5, wait 2000, long press HOME, tap EDIT, tap EDIT, tap EDIT, tap EDIT -> "ENGINE 2" and "ENS"
-->

<!-- manual:part build -->

## 18.2 EDIT 1: the timbre

<!-- manual:task "strings" "choir" "register" "footage" "vowel" -->

**For:** which registers sound and whether it is strings, choir or something darker.

| Knob | On the screen | What it does |
| --- | --- | --- |
| K1 | `REG` | The registers: `0 %` the middle register alone; toward `50 %` the one an octave higher joins, toward `100 %` the one an octave lower as well. |
| K2 | `MORPH` | `0 %` strings, half way choir, `100 %` dark; it blends in between. |
| K3 | `TONE` | Brightness; with the choir the vowel. |
| K4 | `DRIFT` | Slow pitch drift and a small detune per voice. |

<!-- maintainer: meanings from docs/engines/ensemble-engine.md (REG 8' / 4' / 16', MORPH 0 / 64 / 127, DRIFT up to
     about +-7 ct), not checked on the emulator (sound). -->

<!-- manual:example
in BUILD, tap SAVE, turn SELECT +2, turn K2 +5, wait 2000, tap EDIT, wait 1500 -> "REG" and "MORPH" and "TONE" and "DRIFT"
in BUILD, tap SAVE, turn SELECT +2, turn K2 +5, wait 2000, tap EDIT, wait 1500, turn K1 -200 -> "0 %"
in BUILD, tap SAVE, turn SELECT +2, turn K2 +5, wait 2000, tap EDIT, wait 1500, turn K2 +200 -> "100 %"
in BUILD, tap SAVE, turn SELECT +2, turn K2 +5, wait 2000, tap EDIT, wait 1500, turn K3 +5 -> "67 %"
in BUILD, tap SAVE, turn SELECT +2, turn K2 +5, wait 2000, tap EDIT, wait 1500, turn K4 +5 -> "35 %"
-->

## 18.3 EDIT 2: the ensemble

<!-- manual:task "ensemble" "chorus" "width" "texture" -->

**For:** the moving, widening ensemble on top of the voices.

| Knob | On the screen | What it does |
| --- | --- | --- |
| K1 | `ENS` | How deep the ensemble moves; `0 %` is still. |
| K2 | `RATE` | How fast it moves. |
| K3 | `TEXT` | Roughness: a harder edge, ring modulation at the dark end, breath in the choir. |
| K4 | `MIX` | The ensemble against the dry voices; `0 %` is dry only. |

<!-- maintainer: meanings from docs/engines/ensemble-engine.md, not checked on the emulator (sound). -->

<!-- manual:example
in BUILD, tap SAVE, turn SELECT +2, turn K2 +5, wait 2000, tap EDIT, turn SELECT +1, wait 1500 -> "ENS" and "RATE" and "TEXT" and "MIX"
in BUILD, tap SAVE, turn SELECT +2, turn K2 +5, wait 2000, tap EDIT, turn SELECT +1, wait 1500, turn K1 -200 -> "0 %"
in BUILD, tap SAVE, turn SELECT +2, turn K2 +5, wait 2000, tap EDIT, turn SELECT +1, wait 1500, turn K2 +5 -> "43 %"
in BUILD, tap SAVE, turn SELECT +2, turn K2 +5, wait 2000, tap EDIT, turn SELECT +1, wait 1500, turn K4 +200 -> "100 %"
-->

## 18.4 The sounds

<!-- manual:task "ensemble presets" "ensemble sounds" -->

**For:** a starting point. In EDIT SET (hold [EDIT] in BUILD) with `ENG` `ENSEMB`, K2 `No.` goes through fourteen sounds:
VINTAGE STRINGS, `GLASS CHOIR`, DUSK ORCHESTRA, `ABYSS PAD`, `PROFILE A`, STRING MACHINE, `BREATH CHOIR`,
`DEEP DRONE`, GLASS SHIMMER, `SLOW SWELL`, `ROUGH PULSE`, `SOLO DRIFT`, HUGE ENSEMBLE, `RUNNING PAD`.
Long names are cut on the screen (`VINTAGE STRI…`).

<!-- manual:example
in BUILD, hold EDIT, D4 -> "1" and "/14" and "ENGINE ENSEMB"
in BUILD, hold EDIT, D4, turn K2 +6 -> "7" and "/14" and "BREATH CHOIR"
in BUILD, hold EDIT, D4, turn K2 +13 -> "14" and "/14" and "RUNNING PAD"
in BUILD, hold EDIT, D4, turn K2 +11 -> "12" and "/14" and "SOLO DRIFT"
-->

<!-- manual:screens -->
<!--
For the maintainers, not the reader: the screens of this chapter (screen reference docs/manual/screens/).
none
-->
<!-- /manual:screens -->
