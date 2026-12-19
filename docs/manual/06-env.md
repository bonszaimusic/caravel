<!-- SPDX-License-Identifier: GPL-3.0-only -->
<!-- Copyright (C) 2026 bonszaimusic -->
# 6 ENV: envelopes and macros

<!-- manual:toc -->
**Contents**

- [6.1 ENV: the envelope](#61-env-the-envelope)
- [6.2 MACRO 1-4: four knobs for many parameters](#62-macro-1-4-four-knobs-for-many-parameters)
- [6.3 ENV DEST: what the envelope moves](#63-env-dest-what-the-envelope-moves)
- [6.4 MACRO MAP: what a macro moves](#64-macro-map-what-a-macro-moves)
<!-- /manual:toc -->

<!-- manual:summary -->
The SHAPE area of PLAY, the envelope and its destinations, the macros.
<!-- /manual:summary -->

<!-- manual:part play -->

## 6.1 ENV: the envelope

<!-- manual:task "attack" "decay" "sustain" "release" "envelope" "ADSR" "note length" -->
<!-- manual:page ENV ENV -->
<!-- manual:where-out: written by tools/manual.py update; never edit by hand -->
**Where:** PLAY·ALL ● · PLAY·LEAN ● · BUILD ● — in PLAY: tap [ENV], page 1 of 4; in BUILD: tap [ENV] · applies to: this track
<!-- /manual:where-out -->

<!-- manual:covers play-shape 6f2716c2e82c -->
<!-- manual:covers page-env 3f5cf488f6ca -->

**For:** how each note starts, holds and fades.

| Knob | On the screen | What it does |
| --- | --- | --- |
| K1 | `ATK` | Attack: how long the note takes to reach full level (`ms`). |
| K2 | `DEC` | Decay: how long it then falls to the sustain level. |
| K3 | `SUS` | Sustain: the level while the key is held, in `%`. |
| K4 | `REL` | Release: how long the note fades after you let go. |

<!-- manual:example
in PLAY, tap ENV -> "ATK" and "DEC" and "SUS" and "REL" and "ENV" and "MAC 1-4"
in PLAY, tap ENV, turn K1 +1 -> "1.1 ms"
in PLAY, tap ENV, turn K2 +1 -> "58 ms"
in PLAY, tap ENV, turn K3 +1 -> "17 %"
in PLAY, tap ENV, turn K4 +1 -> "9.5 ms"
in BUILD, tap ENV, wait 2000 -> "ATK" and "DEC" and "SUS" and "REL"
-->

## 6.2 MACRO 1-4: four knobs for many parameters

<!-- manual:task "macro" "one knob for several parameters" "performance knob" -->
<!-- manual:page ENV MACRO 1-4 -->
<!-- manual:where-out: written by tools/manual.py update; never edit by hand -->
**Where:** PLAY·ALL ● · PLAY·LEAN ● · BUILD ● — in PLAY: tap [ENV], page 2 of 4; in BUILD: tap [ENV], turn SELECT +1 · applies to: this track
<!-- /manual:where-out -->

<!-- manual:covers page-macro-1-4 2ed122a433a6 -->

**For:** moving several parameters of the track with one knob while you play. The page tab says `MACRO 1-4`; which
parameters each macro moves is set on MACRO MAP (6.4), whose header says `MAC MAP`.

| Knob | On the screen | What it does |
| --- | --- | --- |
| K1 | `MAC 1` | Macro 1, from `0 %` to `100 %`: moves every parameter mapped to it (6.4). |
| K2 | `MAC 2` | Macro 2. |
| K3 | `MAC 3` | Macro 3. |
| K4 | `MAC 4` | Macro 4. |

A new project has no parameter mapped: the macros do nothing until you map them on MACRO MAP.

<!-- maintainer: in BUILD the probe reports no value text when a MAC knob is turned (drawn as a bar); the values
     are checked in PLAY. -->

<!-- manual:example
in PLAY, tap ENV, tap ENV -> "MAC 1" and "MAC 2" and "MAC 3" and "MAC 4" and "SHAPE" and "MACRO 1-4"
in PLAY, tap ENV, tap ENV, turn K1 +5 -> "4 %"
in BUILD, tap ENV, turn SELECT +1, wait 2000 -> "MAC 1" and "MAC 4"
-->

## 6.3 ENV DEST: what the envelope moves

<!-- manual:task "filter envelope" "pitch envelope" "envelope amount" "tempo-synced envelope" -->
<!-- manual:page ENV ENV DEST -->
<!-- manual:where-out: written by tools/manual.py update; never edit by hand -->
**Where:** PLAY·ALL ● · PLAY·LEAN ○ · BUILD ● — in PLAY: tap [ENV], page 3 of 4; in BUILD: tap [ENV], turn SELECT +2 · applies to: this track
<!-- /manual:where-out -->

<!-- manual:covers page-env-dest 5c288513f650 -->

**For:** letting the envelope also sweep the filter, the pitch or the engine's shape.

| Knob | On the screen | What it does |
| --- | --- | --- |
| K1 | `FLT` | How far the envelope opens (`+`) or closes (`-`) the filter, in `%`. |
| K2 | `PIT` | How far it bends the pitch, up or down. |
| K3 | `SHP` | How far it moves the engine's shape. |
| K4 | `ESYNC` | `ON`: ATK, DEC and REL follow the tempo. `OFF`: they are times in `ms`. |

<!-- maintainer: ESYNC ON = times in tempo steps is from the source (params.c P_ESYNC, voice.c esync), not checked on
     the emulator (the probe shows no ATK value after ESYNC ON). -->

<!-- manual:example
in PLAY, tap ENV, tap ENV, tap ENV -> "FLT" and "PIT" and "SHP" and "ESYNC" and "OFF"
in PLAY, tap ENV, tap ENV, tap ENV, turn K1 +1 -> "+77 %"
in PLAY, tap ENV, tap ENV, tap ENV, turn K2 -5 -> "-7 %"
in PLAY, tap ENV, tap ENV, tap ENV, turn K4 +1 -> "ON"
in BUILD, tap ENV, turn SELECT +2, wait 2000 -> "FLT" and "ESYNC"
-->

## 6.4 MACRO MAP: what a macro moves

<!-- manual:task "map a macro" "assign macro" "macro amount" -->
<!-- manual:page ENV MACRO MAP -->
<!-- manual:where-out: written by tools/manual.py update; never edit by hand -->
**Where:** PLAY·ALL ● · PLAY·LEAN ○ · BUILD ● — in PLAY: tap [ENV], page 4 of 4; in BUILD: tap [ENV], turn SELECT +3 · applies to: this track
<!-- /manual:where-out -->

<!-- manual:covers page-macro-map b04920c2ef4a -->

**For:** choosing up to four parameters for each macro, and how far each one moves.

| Knob | On the screen | What it does |
| --- | --- | --- |
| K1 | `MACRO` | Which macro you map: `MACRO 1 ON T1` to `MACRO 4`. |
| K2 | `SLOT` | Which of its four rows (`1` to `4`) you set. |
| K3 | `NONE` | The parameter of the track for this row: `LVL`, `ATK`, `DEC` … `REV`, `GLD` and the engine's own. `EMPTY`: none. |
| K4 | `AMOUNT` | How far the macro moves it: `+` up, `-` down. |

<!-- manual:example
in PLAY, tap ENV, tap ENV, tap ENV, tap ENV -> "MACRO 1 ON T1" and "SLOT" and "AMOUNT" and "EMPTY"
in PLAY, tap ENV, tap ENV, tap ENV, tap ENV, turn K1 +1 -> "MACRO 2 ON T1"
in PLAY, tap ENV, tap ENV, tap ENV, tap ENV, turn K2 +1 -> "2"
in PLAY, tap ENV, tap ENV, tap ENV, tap ENV, turn K3 +1 -> "LVL"
in PLAY, tap ENV, tap ENV, tap ENV, tap ENV, turn K3 +19 -> "REV"
in PLAY, tap ENV, tap ENV, tap ENV, tap ENV, turn K4 -5 -> "-5"
in BUILD, tap ENV, turn SELECT +3, wait 2000 -> "MACRO 1 ON T1" and "AMOUNT"
in BUILD, tap ENV, turn SELECT +3, wait 2000 -> header "MAC MAP"
-->

<!-- manual:screens -->
<!--
For the maintainers, not the reader: the screens of this chapter (screen reference docs/manual/screens/).
- SHAPE (screens/play-shape.md): PLAY area SHAPE.
- ENV (screens/page-env.md): BUILD page in the ENV family.
- ENV DEST (screens/page-env-dest.md): BUILD page in the ENV family.
- MACRO 1-4 (screens/page-macro-1-4.md): BUILD page in the ENV family.
- MACRO MAP (screens/page-macro-map.md): BUILD page in the ENV family.
-->
<!-- /manual:screens -->
