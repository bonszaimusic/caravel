<!-- SPDX-License-Identifier: GPL-3.0-only -->
<!-- Copyright (C) 2026 bonszaimusic -->
# 14 PHYS

<!-- manual:toc -->
**Contents**

- [14.1 SOUND in PLAY: where PHYS's knobs are](#141-sound-in-play-where-physs-knobs-are)
- [14.2 EDIT 1: the model and its body](#142-edit-1-the-model-and-its-body)
- [14.3 EDIT 2: how it is played](#143-edit-2-how-it-is-played)
- [14.4 The sounds](#144-the-sounds)
<!-- /manual:toc -->

<!-- manual:summary -->
The PHYS engine: four physical models (struck bars, a plucked string, a drum head, a string with sympathetic strings)
and its nine sounds.
<!-- /manual:summary -->

PHYS plays up to three notes at once on a track. How to choose it: [8.5 EDIT SET](08-edit.md#85-edit-set-engine-and-sound).

<!-- maintainer: three voices a part: eng_phys.c (PHYS_POLY), from the source, not checked on the emulator. -->

<!-- manual:part play -->

## 14.1 SOUND in PLAY: where PHYS's knobs are

<!-- manual:task "phys knobs" "phys in play" -->

**For:** finding a PHYS control while you play. Tap [EDIT] until the page is shown.

| PLAY page | K1 | K2 | K3 | K4 |
| --- | --- | --- | --- | --- |
| `KNOBS` | `STRC` | `BRIT` | `DAMP` | `POS` |
| `EDIT` | `MODEL` | `ACC` | `BOW` | `EXC` |
| `EDIT 1` | `MODEL` | `STRC` | `BRIT` | `DAMP` |
| `ENGINE 2` | `POS` | `ACC` | `BOW` | `EXC` |

<!-- manual:example
in BUILD, tap SAVE, turn SELECT +2, turn K2 +1, wait 2000, long press HOME, tap EDIT -> "STRC" and "BRIT" and "DAMP" and "POS"
in BUILD, tap SAVE, turn SELECT +2, turn K2 +1, wait 2000, long press HOME, tap EDIT, tap EDIT -> "MODEL" and "ACC" and "BOW" and "EXC"
in BUILD, tap SAVE, turn SELECT +2, turn K2 +1, wait 2000, long press HOME, tap EDIT, tap EDIT, tap EDIT -> "EDIT 1" and "STRC"
in BUILD, tap SAVE, turn SELECT +2, turn K2 +1, wait 2000, long press HOME, tap EDIT, tap EDIT, tap EDIT, tap EDIT -> "ENGINE 2" and "POS"
-->

<!-- manual:part build -->

## 14.2 EDIT 1: the model and its body

<!-- manual:task "physical model" "modal" "string" "membrane" "drum head" "sympathetic strings" "bell" "mallet" -->

**For:** what is struck or plucked, and how it rings.

| Knob | On the screen | What it does |
| --- | --- | --- |
| K1 | `MODEL` | `MODAL` (bells, bars, plates), `STRNG` (a plucked string), `MEMB` (a drum head), `SYMP` (a string with three sympathetic strings). |
| K2 | `STRC` | The structure: how the overtones are spread (harmonic to bell-like; with `STRNG` buzzy to stiff). With `MEMB` it reads `HARM`: an ideal head (toms) to a loaded one (hand drum). With `SYMP` it reads `CHRD`: the sympathetic strings' tuning `OCT`, `5TH`, `4TH`, `MAJ`, `MIN`, `SUS`, `7TH`, `ROOT`. |
| K3 | `BRIT` | Brightness of the strike and the high overtones. |
| K4 | `DAMP` | How long it rings: higher rings longer. |

<!-- maintainer: the meanings (STRC/HARM/CHRD, BRIT, DAMP; ROOT = the track's scale root, fifth and octave) are from the
     source eng_phys.c header, not checked on the emulator (sound); labels and values are. -->

<!-- manual:example
in BUILD, tap SAVE, turn SELECT +2, turn K2 +1, wait 2000, tap EDIT, wait 1500 -> "MODEL" and "STRC" and "BRIT" and "DAMP" and "MODAL"
in BUILD, tap SAVE, turn SELECT +2, turn K2 +1, wait 2000, tap EDIT, wait 1500, turn K1 +1 -> "STRNG"
in BUILD, tap SAVE, turn SELECT +2, turn K2 +1, wait 2000, tap EDIT, wait 1500, turn K1 +2 -> "MEMB" and "HARM"
in BUILD, tap SAVE, turn SELECT +2, turn K2 +1, wait 2000, tap EDIT, wait 1500, turn K1 +3 -> "SYMP" and "CHRD"
in BUILD, tap SAVE, turn SELECT +2, turn K2 +1, wait 2000, tap EDIT, wait 1500, turn K1 +3, turn K2 -200 -> "OCT"
in BUILD, tap SAVE, turn SELECT +2, turn K2 +1, wait 2000, tap EDIT, wait 1500, turn K1 +3, turn K2 +200 -> "ROOT"
in BUILD, tap SAVE, turn SELECT +2, turn K2 +1, wait 2000, tap EDIT, wait 1500, turn K4 +200 -> "100 %"
-->

## 14.3 EDIT 2: how it is played

<!-- manual:task "strike position" "accent" "bow" "bowed" "pitch bend drum" "buzz" "exciter" -->

**For:** where and how hard it is struck, bowing it, and hearing the mallet itself.

| Knob | On the screen | What it does |
| --- | --- | --- |
| K1 | `POS` | Where it is struck or plucked. With `SYMP` it reads `SYMP`: how much the sympathetic strings ring along. |
| K2 | `ACC` | The accent at full velocity: a brighter, longer, louder strike. |
| K3 | `BOW` | Above `0 %` the sound is kept going, as if bowed or blown. With `MEMB` it reads `BEND`: the pitch drops after the strike. With `SYMP` it reads `BUZZ`: a buzzing bridge. |
| K4 | `EXC` | Mixes the strike itself (the mallet, the pick) into the sound. |

<!-- maintainer: meanings from the source eng_phys.c, not checked on the emulator (sound); labels and values are. -->

<!-- manual:example
in BUILD, tap SAVE, turn SELECT +2, turn K2 +1, wait 2000, tap EDIT, turn SELECT +1, wait 1500 -> "POS" and "ACC" and "BOW" and "EXC"
in BUILD, tap SAVE, turn SELECT +2, turn K2 +1, wait 2000, tap EDIT, wait 1500, turn K1 +2, turn SELECT +1, wait 1500 -> "BEND"
in BUILD, tap SAVE, turn SELECT +2, turn K2 +1, wait 2000, tap EDIT, wait 1500, turn K1 +3, turn SELECT +1, wait 1500 -> "SYMP" and "BUZZ"
in BUILD, tap SAVE, turn SELECT +2, turn K2 +1, wait 2000, tap EDIT, turn SELECT +1, wait 1500, turn K3 +5 -> "4 %"
in BUILD, tap SAVE, turn SELECT +2, turn K2 +1, wait 2000, tap EDIT, turn SELECT +1, wait 1500, turn K4 +200 -> "100 %"
-->

## 14.4 The sounds

<!-- manual:task "phys presets" "phys sounds" -->

**For:** a starting point. In EDIT SET (hold [EDIT] in BUILD) with `ENG` `PHYS`, K2 `No.` goes through nine sounds:
`BELL TREE`, `MARIMBA`, `PLUCK`, `BOWED METAL`, `KALIMBA`, `HAND DRUM`, `TOMS`, `DRONE STRING`, `HARP`.

<!-- manual:example
in BUILD, hold EDIT, G3 -> "1" and "/9" and "BELL TREE"
in BUILD, hold EDIT, G3, turn K2 +3 -> "4" and "/9" and "BOWED METAL"
in BUILD, hold EDIT, G3, turn K2 +8 -> "9" and "/9" and "HARP"
-->

<!-- manual:screens -->
<!--
For the maintainers, not the reader: the screens of this chapter (screen reference docs/manual/screens/).
none
-->
<!-- /manual:screens -->
