<!-- SPDX-License-Identifier: GPL-3.0-only -->
<!-- Copyright (C) 2026 bonszaimusic -->
# 16 HADES

<!-- manual:toc -->
**Contents**

- [16.1 SOUND in PLAY: where HADES's knobs are](#161-sound-in-play-where-hadess-knobs-are)
- [16.2 EDIT 1: the oscillator and the subs](#162-edit-1-the-oscillator-and-the-subs)
- [16.3 EDIT 2: filter, drive and BODY](#163-edit-2-filter-drive-and-body)
- [16.4 The sounds](#164-the-sounds)
<!-- /manual:toc -->

<!-- manual:summary -->
The HADES engine: a bass voice with a saw or pulse, two sub oscillators, a low-pass filter, drive and BODY, and its
eight sounds.
<!-- /manual:summary -->

How to choose HADES: [8.5 EDIT SET](08-edit.md#85-edit-set-engine-and-sound). Its sounds start with `LEG` on VOICE
(one note, legato), as a bass line wants.

<!-- manual:part play -->

## 16.1 SOUND in PLAY: where HADES's knobs are

<!-- manual:task "hades knobs" "hades in play" "bass" -->

**For:** finding a HADES control while you play. Tap [EDIT] until the page is shown.

| PLAY page | K1 | K2 | K3 | K4 |
| --- | --- | --- | --- | --- |
| `KNOBS` | `CUT` | `RES` | `DRV` | `BODY` |
| `EDIT` | `WAVE` | `PW` | `SUB1` | `SUB2` |

<!-- manual:example
in BUILD, tap SAVE, turn SELECT +2, turn K2 +3, wait 2000, long press HOME, tap EDIT -> "CUT" and "RES" and "DRV" and "BODY" and "KNOBS"
in BUILD, tap SAVE, turn SELECT +2, turn K2 +3, wait 2000, long press HOME, tap EDIT, tap EDIT -> "WAVE" and "PW" and "SUB1" and "SUB2"
in BUILD, tap SAVE, turn SELECT +2, turn K2 +3, wait 2000, long press HOME, tap EDIT, tap EDIT, tap EDIT -> "VCE" and "LEG"
-->

<!-- manual:part build -->

## 16.2 EDIT 1: the oscillator and the subs

<!-- manual:task "sub oscillator" "pulse width" "saw bass" -->

**For:** the main wave and how much of the two sub octaves sits under it.

| Knob | On the screen | What it does |
| --- | --- | --- |
| K1 | `WAVE` | `OFF`, `SAW` or `PULSE`. `OFF` leaves only the subs. |
| K2 | `PW` | The pulse width. With `SAW` it shows `NO FX`. |
| K3 | `SUB1` | The level of a sub one octave below the note. |
| K4 | `SUB2` | The level of a sub two octaves below. |

In BUILD the EDIT pages open on EDIT 1; EDIT 2 is one page before it (turn SELECT left).

<!-- manual:example
in BUILD, tap SAVE, turn SELECT +2, turn K2 +3, wait 2000, tap EDIT, wait 1500 -> "WAVE" and "PW" and "SUB1" and "SUB2" and "SAW"
in BUILD, tap SAVE, turn SELECT +2, turn K2 +3, wait 2000, tap EDIT, wait 1500, turn K1 +1 -> "PULSE"
in BUILD, tap SAVE, turn SELECT +2, turn K2 +3, wait 2000, tap EDIT, wait 1500, turn K1 -200 -> "OFF"
in BUILD, tap SAVE, turn SELECT +2, turn K2 +3, wait 2000, tap EDIT, wait 1500, turn K2 +1 -> "51 %" and "NO FX"
in BUILD, tap SAVE, turn SELECT +2, turn K2 +3, wait 2000, tap EDIT, wait 1500, turn K3 -200 -> "0 %"
in BUILD, tap SAVE, turn SELECT +2, turn K2 +3, wait 2000, tap EDIT, wait 1500, turn K4 +200 -> "100 %"
-->

## 16.3 EDIT 2: filter, drive and BODY

<!-- manual:task "hades filter" "drive" "body" "bass boost" -->

**For:** closing the bass down, roughing it up and giving it weight.

| Knob | On the screen | What it does |
| --- | --- | --- |
| K1 | `CUT` | The low-pass cutoff, `30 Hz` to `16.0 kHz`. |
| K2 | `RES` | Resonance; it stops short of self-oscillation. |
| K3 | `DRV` | Soft drive after the filter. |
| K4 | `BODY` | Raises or lowers the low end (a bass shelf). |

<!-- maintainer: RES without self-oscillation, DRV after the filter and BODY as a low shelf are from
     docs/engines/hades-engine.md and eng_hades.c, not checked on the emulator (sound). -->

<!-- manual:example
in BUILD, tap SAVE, turn SELECT +2, turn K2 +3, wait 2000, tap EDIT, turn SELECT -1, wait 1500 -> "CUT" and "RES" and "DRV" and "BODY"
in BUILD, tap SAVE, turn SELECT +2, turn K2 +3, wait 2000, tap EDIT, turn SELECT -1, wait 1500, turn K1 +200 -> "16.0 kHz"
in BUILD, tap SAVE, turn SELECT +2, turn K2 +3, wait 2000, tap EDIT, turn SELECT -1, wait 1500, turn K3 +5 -> "10 %"
in BUILD, tap SAVE, turn SELECT +2, turn K2 +3, wait 2000, tap EDIT, turn SELECT -1, wait 1500, turn K4 +5 -> "67 %"
-->

## 16.4 The sounds

<!-- manual:task "hades presets" "hades sounds" -->

**For:** a starting point. In EDIT SET (hold [EDIT] in BUILD) with `ENG` `HADES`, K2 `No.` goes through eight sounds:
`DEEP SUB`, `DARK SAW`, `PULSE BAS`, `SUB ONLY`, `DRIVEN`, `RESO BASS`, `DARK PLK`, `RAW LEAD`. They have no effects.

<!-- maintainer: "no effects" (the factory presets are dry) is from docs/engines/hades-engine.md, not checked on the emulator. -->

<!-- manual:example
in BUILD, hold EDIT, B3 -> "1" and "/8" and "DEEP SUB"
in BUILD, hold EDIT, B3, turn K2 +3 -> "4" and "/8" and "SUB ONLY"
in BUILD, hold EDIT, B3, turn K2 +7 -> "8" and "/8" and "RAW LEAD"
-->

<!-- manual:screens -->
<!--
For the maintainers, not the reader: the screens of this chapter (screen reference docs/manual/screens/).
none
-->
<!-- /manual:screens -->
