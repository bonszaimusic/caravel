<!-- SPDX-License-Identifier: GPL-3.0-only -->
<!-- Copyright (C) 2026 bonszaimusic -->
# 15 SEM

<!-- manual:toc -->
**Contents**

- [15.1 SOUND in PLAY: where SEM's knobs are](#151-sound-in-play-where-sems-knobs-are)
- [15.2 EDIT 1: the oscillators](#152-edit-1-the-oscillators)
- [15.3 EDIT 2: the filter and VINT](#153-edit-2-the-filter-and-vint)
- [15.4 SEM MODE: filter type and pulse width](#154-sem-mode-filter-type-and-pulse-width)
- [15.5 The sounds](#155-the-sounds)
<!-- /manual:toc -->

<!-- manual:summary -->
The SEM engine: two oscillators into a filter that blends low-pass, notch and high-pass, a vintage control, and its
eight sounds.
<!-- /manual:summary -->

How to choose SEM: [8.5 EDIT SET](08-edit.md#85-edit-set-engine-and-sound).

<!-- manual:part play -->

## 15.1 SOUND in PLAY: where SEM's knobs are

<!-- manual:task "sem knobs" "sem in play" -->

**For:** finding a SEM control while you play. Tap [EDIT] until the page is shown.

| PLAY page | K1 | K2 | K3 | K4 |
| --- | --- | --- | --- | --- |
| `KNOBS` | `CUT` | `RES` | `STATE` | `VINT` |
| `EDIT` | `OSC1` | `OSC2` | `DTN` | `MIX` |
| `SEM MODE` | `TYPE` | `SHP` | `SPRD` | |

SEM has no `MORE` page.

<!-- manual:example
in BUILD, tap SAVE, turn SELECT +2, turn K2 +2, wait 2000, long press HOME, tap EDIT -> "CUT" and "RES" and "STATE" and "VINT" and "KNOBS"
in BUILD, tap SAVE, turn SELECT +2, turn K2 +2, wait 2000, long press HOME, tap EDIT, tap EDIT -> "OSC1" and "OSC2" and "DTN" and "MIX"
in BUILD, tap SAVE, turn SELECT +2, turn K2 +2, wait 2000, long press HOME, tap EDIT, tap EDIT, tap EDIT -> "TYPE" and "SHP" and "SPRD" and "SEM MODE"
-->

<!-- manual:part build -->

## 15.2 EDIT 1: the oscillators

<!-- manual:task "sem oscillator" "pulse" "detune" "pwm" -->

**For:** the two waves and how they sit together.

| Knob | On the screen | What it does |
| --- | --- | --- |
| K1 | `OSC1` | The first wave: `SAW`, `PULSE`, `TRI`, `PWM`. |
| K2 | `OSC2` | The second wave, the same four. |
| K3 | `DTN` | The second oscillator detuned, `0 ct` to `50 ct`. |
| K4 | `MIX` | The balance of the two, `0 %` to `100 %`. |

In BUILD the EDIT pages open on EDIT 1; EDIT 2 is one page before it (turn SELECT left).

<!-- manual:example
in BUILD, tap SAVE, turn SELECT +2, turn K2 +2, wait 2000, tap EDIT, wait 1500 -> "OSC1" and "OSC2" and "DTN" and "MIX" and "SAW"
in BUILD, tap SAVE, turn SELECT +2, turn K2 +2, wait 2000, tap EDIT, wait 1500, turn K1 +1 -> "PULSE"
in BUILD, tap SAVE, turn SELECT +2, turn K2 +2, wait 2000, tap EDIT, wait 1500, turn K1 +2 -> "TRI"
in BUILD, tap SAVE, turn SELECT +2, turn K2 +2, wait 2000, tap EDIT, wait 1500, turn K2 +3 -> "PWM"
in BUILD, tap SAVE, turn SELECT +2, turn K2 +2, wait 2000, tap EDIT, wait 1500, turn K3 +200 -> "50 ct"
in BUILD, tap SAVE, turn SELECT +2, turn K2 +2, wait 2000, tap EDIT, wait 1500, turn K4 +200 -> "100 %"
-->

## 15.3 EDIT 2: the filter and VINT

<!-- manual:task "sem filter" "notch" "state variable" "vintage" "drift" -->

**For:** the filter sweep and the blend from low-pass through notch to high-pass.

| Knob | On the screen | What it does |
| --- | --- | --- |
| K1 | `CUT` | The cutoff, `30 Hz` to `16.0 kHz`. |
| K2 | `RES` | Resonance. |
| K3 | `STATE` | `0 %` low-pass, `50 %` notch, `100 %` high-pass; the picture says `LP`, `NOTCH` or `HP`. |
| K4 | `VINT` | Small differences in tuning and filter from voice to voice, and a slow drift; `0 %` is none. |

<!-- maintainer: VINT's meaning is from docs/engines/SEM_ENGINE.md and the source, not checked on the emulator (sound). -->

<!-- manual:example
in BUILD, tap SAVE, turn SELECT +2, turn K2 +2, wait 2000, tap EDIT, turn SELECT -1, wait 1500 -> "CUT" and "RES" and "STATE" and "VINT" and "LP"
in BUILD, tap SAVE, turn SELECT +2, turn K2 +2, wait 2000, tap EDIT, turn SELECT -1, wait 1500, turn K3 +64 -> "50 %" and "NOTCH"
in BUILD, tap SAVE, turn SELECT +2, turn K2 +2, wait 2000, tap EDIT, turn SELECT -1, wait 1500, turn K3 +200 -> "100 %" and "HP"
in BUILD, tap SAVE, turn SELECT +2, turn K2 +2, wait 2000, tap EDIT, turn SELECT -1, wait 1500, turn K1 -200 -> "30 Hz"
in BUILD, tap SAVE, turn SELECT +2, turn K2 +2, wait 2000, tap EDIT, turn SELECT -1, wait 1500, turn K4 -200 -> "0 %"
-->

## 15.4 SEM MODE: filter type and pulse width

<!-- manual:task "band pass" "high pass" "pulse width" "lfo shape" -->

**For:** a fixed band-pass or high-pass instead of the blend, and how far modulation moves the pulse width.

| Knob | On the screen | What it does |
| --- | --- | --- |
| K1 | `TYPE` | `STATE`: the blend of EDIT 2. `BP` band-pass, `HP` high-pass: `STATE` does nothing then. |
| K2 | `SHP` | How far the shape modulation moves the pulse width, `-100 %` to `+100 %`. With no `PWM` wave it shows `NO FX`. |
| K3 | `SPRD` | Spreads the voices. |

<!-- manual:example
in BUILD, tap SAVE, turn SELECT +2, turn K2 +2, wait 2000, tap EDIT, turn SELECT +1, wait 1500, turn K1 +1 -> "BP"
in BUILD, tap SAVE, turn SELECT +2, turn K2 +2, wait 2000, tap EDIT, turn SELECT +1, wait 1500, turn K1 +2 -> "HP"
in BUILD, tap SAVE, turn SELECT +2, turn K2 +2, wait 2000, tap EDIT, turn SELECT +1, wait 1500, turn K2 +5 -> "+7 %" and "NO FX"
in BUILD, tap SAVE, turn SELECT +2, turn K2 +2, wait 2000, tap EDIT, wait 1500, turn K1 +3, turn SELECT +1, wait 1500, turn K2 -200 -> "-100 %"
-->

## 15.5 The sounds

<!-- manual:task "sem presets" "sem sounds" -->

**For:** a starting point. In EDIT SET (hold [EDIT] in BUILD) with `ENG` `SEM`, K2 `No.` goes through eight sounds:
`SEM BRASS`, `WARM PAD`, `OB STRING`, `ROUND BAS`, `NOTCH PAD`, `SEM LEAD`, `HIGH AIR`, `SOFT KEY`.

<!-- manual:example
in BUILD, hold EDIT, A3 -> "1" and "/8" and "SEM BRASS"
in BUILD, hold EDIT, A3, turn K2 +4 -> "5" and "/8" and "NOTCH PAD"
in BUILD, hold EDIT, A3, turn K2 +7 -> "8" and "/8" and "SOFT KEY"
-->

<!-- manual:screens -->
<!--
For the maintainers, not the reader: the screens of this chapter (screen reference docs/manual/screens/).
none
-->
<!-- /manual:screens -->
