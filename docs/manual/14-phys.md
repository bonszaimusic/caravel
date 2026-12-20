<!-- SPDX-License-Identifier: GPL-3.0-only -->
<!-- Copyright (C) 2026 bonszaimusic -->
# 14 PHYS

<!-- manual:toc -->
**Contents**

- [14.1 SOUND in PLAY: where PHYS's knobs are](#141-sound-in-play-where-physs-knobs-are)
- [14.2 EDIT 1: the model and its body](#142-edit-1-the-model-and-its-body)
- [14.3 EDIT 2: how it is played](#143-edit-2-how-it-is-played)
- [14.4 BBD and B.LOOP: a tuned delay line](#144-bbd-and-bloop-a-tuned-delay-line)
- [14.5 The sounds](#145-the-sounds)
<!-- /manual:toc -->

<!-- manual:summary -->
The PHYS engine: six models (struck bars, a plucked string, a drum head, a string with sympathetic strings, and two tuned
delay lines) and its 21 sounds.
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
| `KNOBS` with `BBD`, `B.LOOP` | `WAVE` | `NOISE` | `TONE` | `FDBK` |
| `EDIT` with `BBD`, `B.LOOP` | `MODEL` | `DAMP` | `LINE` | `GRIT` |

<!-- manual:example
in BUILD, tap SAVE, turn SELECT +2, turn K2 +1, wait 2000, long press HOME, tap EDIT -> "STRC" and "BRIT" and "DAMP" and "POS"
in BUILD, tap SAVE, turn SELECT +2, turn K2 +1, wait 2000, long press HOME, tap EDIT, tap EDIT -> "MODEL" and "ACC" and "BOW" and "EXC"
in BUILD, tap SAVE, turn SELECT +2, turn K2 +1, wait 2000, turn K1 +11, wait 800, long press HOME, tap EDIT -> "WAVE" and "NOISE" and "TONE" and "FDBK"
in BUILD, tap SAVE, turn SELECT +2, turn K2 +1, wait 2000, turn K1 +11, wait 800, long press HOME, tap EDIT, tap EDIT -> "MODEL" and "DAMP" and "LINE" and "GRIT"
in BUILD, tap SAVE, turn SELECT +2, turn K2 +1, wait 2000, long press HOME, tap EDIT, tap EDIT, tap EDIT -> "VOICE" and "VCE"
-->

<!-- manual:part build -->

## 14.2 EDIT 1: the model and its body

<!-- manual:task "physical model" "modal" "string" "membrane" "drum head" "sympathetic strings" "bell" "mallet" -->

**For:** what is struck or plucked, and how it rings.

| Knob | On the screen | What it does |
| --- | --- | --- |
| K1 | `MODEL` | `MODAL` (bells, bars, plates), `STRNG` (a plucked string), `MEMB` (a drum head), `SYMP` (a string with three sympathetic strings), `BBD` and `B.LOOP` (a tuned delay line, [14.4](#144-bbd-and-bloop-a-tuned-delay-line)). |
| K2 | `STRC` | The structure: how the overtones are spread (harmonic to bell-like; with `STRNG` buzzy to stiff). With `MEMB` it reads `HARM`: an ideal head (toms) to a loaded one (hand drum). With `SYMP` it reads `CHRD`: the sympathetic strings' tuning `OCT`, `5TH`, `4TH`, `MAJ`, `MIN`, `SUS`, `7TH`, `ROOT`. |
| K3 | `BRIT` | Brightness of the strike and the high overtones. |
| K4 | `DAMP` | How long it rings: higher rings longer. |

The picture behind the knobs tells you the model: its colour runs from PHYS's green into the model's own, its lines move as the
model sounds. The MIXER, the PRESETS list and the strip that shows while PRESETS turns have the same pictures, and the list and the strip name
the model (the palettes MONO and GREY stay plain).

<!-- manual:gallery phys-models
MODAL | in BUILD, tap SAVE, turn SELECT +2, turn K2 +1, wait 2000, turn K1 +1, wait 800, tap EDIT, wait 1600 | Green, overtones
STRNG | in BUILD, tap SAVE, turn SELECT +2, turn K2 +1, wait 2000, turn K1 +2, wait 800, tap EDIT, wait 1600 | Straw, strings
MEMB | in BUILD, tap SAVE, turn SELECT +2, turn K2 +1, wait 2000, turn K1 +5, wait 800, tap EDIT, wait 1600 | Clay, a skin
SYMP | in BUILD, tap SAVE, turn SELECT +2, turn K2 +1, wait 2000, turn K1 +8, wait 800, tap EDIT, wait 1600 | Sea blue, strings against each other
BBD | in BUILD, tap SAVE, turn SELECT +2, turn K2 +1, wait 2000, turn K1 +11, wait 800, tap EDIT, wait 1600 | Violet, steps
B.LOOP | in BUILD, tap SAVE, turn SELECT +2, turn K2 +1, wait 2000, turn K1 +16, wait 800, tap EDIT, wait 1600 | Berry, closer steps
-->

<!-- manual:gallery-out phys-models: written by tools/manual.py update; never edit by hand -->
| | | |
| --- | --- | --- |
| ![MODAL](img/gal-phys-models-modal.png)<br>**MODAL**: Green, overtones | ![STRNG](img/gal-phys-models-strng.png)<br>**STRNG**: Straw, strings | ![MEMB](img/gal-phys-models-memb.png)<br>**MEMB**: Clay, a skin |
| ![SYMP](img/gal-phys-models-symp.png)<br>**SYMP**: Sea blue, strings against each other | ![BBD](img/gal-phys-models-bbd.png)<br>**BBD**: Violet, steps | ![B.LOOP](img/gal-phys-models-b-loop.png)<br>**B.LOOP**: Berry, closer steps |
<!-- /manual:gallery-out -->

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

## 14.4 BBD and B.LOOP: a tuned delay line

<!-- manual:task "bbd" "bucket brigade" "b.loop" "comb filter" "feedback" "delay line" -->

**For:** tones between an oscillator and a string: hollow pipes, bowed sounds, basses and slow pads. An oscillator and noise feed a
short delay line tuned to the note; its feedback makes it ring. `MODEL` `BBD` or `B.LOOP`.

| Page | Knob | On the screen | What it does |
| --- | --- | --- | --- |
| `EDIT 1` | K2 | `WAVE` | The oscillator: sine, triangle, saw, square, blended on the way. |
| `EDIT 1` | K3 | `NOISE` | From the oscillator alone (`0 %`) to noise alone (`100 %`). |
| `EDIT 1` | K4 | `TONE` | How bright the feed is. |
| `EDIT 2` | K1 | `FDBK` | The feedback. In the middle none; to the right it rings longer; to the left it rings hollow (odd overtones only). |
| `EDIT 2` | K2 | `DAMP` | How bright the ringing stays: higher stays bright for longer. |
| `EDIT 2` | K3 | `LINE` | The line's pitch against the oscillator, in semitones: `-19` to `+19`, `0` in the middle. |
| `EDIT 2` | K4 | `GRIT` | Fewer, coarser steps in the line and more drive. |

The envelope (ENV) shapes what goes into the line; the line rings on after the key. With `B.LOOP` attack and decay repeat while you
hold the key: `DEC` sets the speed. `SHP` of ENV, LFO and MOD moves `FDBK` here; the other PHYS models have no shape to move.

<!-- maintainer: meanings from phys_bbd.c and tests/phys_bbd_test.c (host), not heard on the emulator; labels and values are. -->

<!-- manual:example
in BUILD, tap SAVE, turn SELECT +2, turn K2 +1, wait 2000, turn K1 +11, wait 800, tap EDIT, wait 1600 -> "BBD" and "WAVE" and "NOISE" and "TONE"
in BUILD, tap SAVE, turn SELECT +2, turn K2 +1, wait 2000, turn K1 +16, wait 800, tap EDIT, wait 1600 -> "B.LOOP" and "WAVE" and "NOISE" and "TONE"
in BUILD, tap SAVE, turn SELECT +2, turn K2 +1, wait 2000, turn K1 +11, wait 800, tap EDIT, wait 1600, turn SELECT +1, wait 1600 -> "FDBK" and "DAMP" and "LINE" and "GRIT"
in BUILD, tap SAVE, turn SELECT +2, turn K2 +1, wait 2000, turn K1 +11, wait 800, tap EDIT, wait 1600, turn SELECT +1, wait 1600, turn K3 -200 -> "-19"
in BUILD, tap SAVE, turn SELECT +2, turn K2 +1, wait 2000, turn K1 +11, wait 800, tap EDIT, wait 1600, turn SELECT +1, wait 1600, turn K3 +200 -> "+19"
-->

## 14.5 The sounds

<!-- manual:task "phys presets" "phys sounds" -->

**For:** a starting point. In EDIT SET (hold [EDIT] in BUILD) with `ENG` `PHYS`, K2 `No.` goes through 21 sounds:
`BELL TREE`, `MARIMBA`, `PLUCK`, `BOWED METAL`, `KALIMBA`, `HAND DRUM`, `TOMS`, `DRONE STRING`, `HARP`; with `BBD`
`BUCKET STRING`, `HOLLOW PIPE`, `BOWED SAW`, `BUCKET BASS`, `BROKEN TINE`, `CLOCK PAD`, `FIFTH REED`, `ROUND BASS`, `BRASS SWELL`, `SOFT MELODY`,
`SLOW HORIZON`; with `B.LOOP` `BUCKET LOOP`.

<!-- manual:example
in BUILD, hold EDIT, G3 -> "1" and "/21" and "BELL TREE"
in BUILD, hold EDIT, G3, turn K2 +3 -> "4" and "/21" and "BOWED METAL"
in BUILD, hold EDIT, G3, turn K2 +8 -> "9" and "/21" and "HARP"
in BUILD, hold EDIT, G3, turn K2 +16 -> "17" and "/21" and "BUCKET LOOP"
in BUILD, hold EDIT, G3, turn K2 +20 -> "21" and "/21" and "SLOW HORIZON"
-->

<!-- manual:screens -->
<!--
For the maintainers, not the reader: the screens of this chapter (screen reference docs/manual/screens/).
none
-->
<!-- /manual:screens -->
