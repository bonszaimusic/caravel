<!-- SPDX-License-Identifier: GPL-3.0-only -->
<!-- Copyright (C) 2026 bonszaimusic -->
# 13 ANALOG

<!-- manual:toc -->
**Contents**

- [13.1 SOUND in PLAY: where ANALOG's knobs are](#131-sound-in-play-where-analogs-knobs-are)
- [13.2 EDIT 1: the oscillators](#132-edit-1-the-oscillators)
- [13.3 EDIT 2, FILTER and MORE: filter, drive and morph](#133-edit-2-filter-and-more-filter-drive-and-morph)
- [13.4 The sounds](#134-the-sounds)
<!-- /manual:toc -->

<!-- manual:summary -->
The ANALOG engine: two oscillators with seven wave pairs, noise, a filter with drive, and its twelve sounds.
<!-- /manual:summary -->

ANALOG is the engine a new track starts with. How to choose an engine and a sound: [8.5 EDIT SET](08-edit.md#85-edit-set-engine-and-sound).

<!-- manual:part play -->

## 13.1 SOUND in PLAY: where ANALOG's knobs are

<!-- manual:task "analog knobs" "analog in play" -->

**For:** finding an ANALOG control while you play. Tap [EDIT] until the page is shown.

| PLAY page | K1 | K2 | K3 | K4 |
| --- | --- | --- | --- | --- |
| `KNOBS` | `CUT` | `RES` | `ATK` | `REL` |
| `EDIT` | `WAVE` | `DTN` | `MIX` | `NOIS` |
| `EDIT 2` | `DRV` | `KTR` | | |
| `ENGINE 2` | `CUT` | `RES` | `DRV` | `KTR` |

`EDIT` and `EDIT 2` hold the engine's controls that are not on `KNOBS`; `ENGINE 2` is the whole second engine page.

<!-- maintainer: by design (ui_uxl.c UXL_AREA SOUND, E50: "B, C: its other EDIT slots"): PLAY's EDIT / EDIT 2 take the
     engine slots KNOBS does not show, and a page equal to an earlier one is left out (no EDIT 1 page for ANALOG). -->

<!-- manual:example
in PLAY, tap EDIT -> "CUT" and "RES" and "ATK" and "REL" and "KNOBS"
in PLAY, tap EDIT, tap EDIT -> "WAVE" and "DTN" and "MIX" and "NOIS"
in PLAY, tap EDIT, tap EDIT, tap EDIT -> "DRV" and "KTR" and "EDIT 2"
in PLAY, tap EDIT, tap EDIT, tap EDIT, tap EDIT -> "CUT" and "RES" and "DRV" and "KTR" and "ENGINE 2"
-->

<!-- manual:part build -->

## 13.2 EDIT 1: the oscillators

<!-- manual:task "waveform" "saw" "square" "pwm" "hard sync" "sub oscillator" "noise" "detune" -->

**For:** the raw tone: which waves, how far apart, how much noise.

| Knob | On the screen | What it does |
| --- | --- | --- |
| K1 | `WAVE` | The wave pair: `SAW`, `SQR`, `TRI`, `SIN`, `PWM`, `SYNC`, `SUB`. |
| K2 | `DTN` | The second oscillator against the first, `0 ct` to `127 ct`. With `SYNC` it reads `SYNC`: how far the synced oscillator sits above. |
| K3 | `MIX` | The balance of the two oscillators, `0 %` to `100 %`. With `SUB` it reads `SUB`: the sub oscillator's level. |
| K4 | `NOIS` | Noise added to the oscillators. |

`SYNC` is a saw hard-synced to the first; `SUB` is a saw with a square an octave below.

<!-- maintainer: the meaning of SYNC (OSC 2 restarts with OSC 1, DTN 3/16 semitone a step) and SUB (square one octave
     below, MIX its level) is from the source eng_analog.c, not checked on the emulator (sound). -->

<!-- manual:example
in BUILD, tap EDIT, wait 2000, turn K1 +2 -> "TRI"
in BUILD, tap EDIT, wait 2000, turn K1 +3 -> "SIN"
in BUILD, tap EDIT, wait 2000, turn K1 +4 -> "PWM"
in BUILD, tap EDIT, wait 2000, turn K1 +5, turn K2 +200 -> "SYNC" and "127"
in BUILD, tap EDIT, wait 2000, turn K1 +6, turn K3 +1 -> "SUB" and "1 %"
in BUILD, tap EDIT, wait 2000, turn K2 +200 -> "127 ct"
in BUILD, tap EDIT, wait 2000, turn K3 +200 -> "100 %"
in BUILD, tap EDIT, wait 2000, turn K4 +5 -> "4 %"
-->

## 13.3 EDIT 2, FILTER and MORE: filter, drive and morph

<!-- manual:task "analog filter" "drive" "key tracking" "morph" "wave morph" -->

**For:** shaping the tone after the oscillators.

| Knob | On the screen | What it does |
| --- | --- | --- |
| K1 | `CUT` | The filter's cutoff, `30 Hz` to `16.0 kHz`. |
| K2 | `RES` | Resonance, `0 %` to `100 %`. |
| K3 | `DRV` | Drive into the filter. |
| K4 | `KTR` | How far the cutoff follows the played note. |

**FILTER** adds K1 `TYPE` (`LP`, `BP`, `HP`) to the same three controls; **MORE** has K1 `SPRD` and K2 `MORPH`, which
blends `WAVE` on into the next wave (from `SAW` toward `SQR`, `TRI`, `SIN`). See [8.4](08-edit.md#84-filter-sem-mode-and-more-what-only-some-engines-have).

<!-- maintainer: MORPH acts only for WAVE SAW..SIN (eng_analog.c: p[P_E0] < 4); from the source, not checked on the
     emulator (sound). The emulator still shows MORPH with PWM, without a NO FX mark. -->

<!-- manual:example
in BUILD, tap EDIT, turn SELECT +1, wait 2000, turn K1 -200 -> "30 Hz"
in BUILD, tap EDIT, turn SELECT +1, wait 2000, turn K1 +200 -> "16.0 kHz"
in BUILD, tap EDIT, turn SELECT +1, wait 2000, turn K2 -200 -> "0 %"
in BUILD, tap EDIT, turn SELECT +1, wait 2000, turn K4 +5 -> "54 %"
in BUILD, tap EDIT, turn SELECT +5, wait 2000, turn K2 +200 -> "100 %"
-->

## 13.4 The sounds

<!-- manual:task "analog presets" "analog sounds" -->

**For:** a starting point. In EDIT SET (hold [EDIT] in BUILD) with `ENG` `ANALOG`, K2 `No.` goes through twelve sounds:
`SAW LEAD`, `SOFT PAD`, `SQR BASS`, `PWM STR`, `ACID`, `SINE KEY`, `RAVE`, `SUB BASS`, `PLUCK`, `BRASS`, `WIND`, `STRINGS`.

<!-- manual:example
in BUILD, hold EDIT -> "5" and "/12" and "ACID"
in BUILD, hold EDIT, turn K2 +3 -> "8" and "/12" and "SUB BASS"
in BUILD, hold EDIT, turn K2 +7 -> "12" and "/12" and "STRINGS"
in BUILD, hold EDIT, turn K2 +8 -> "1" and "/12" and "SAW LEAD"
in BUILD, hold EDIT, turn K2 +11 -> "4" and "/12" and "PWM STR"
-->

<!-- manual:screens -->
<!--
For the maintainers, not the reader: the screens of this chapter (screen reference docs/manual/screens/).
none
-->
<!-- /manual:screens -->
