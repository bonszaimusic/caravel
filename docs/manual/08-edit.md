<!-- SPDX-License-Identifier: GPL-3.0-only -->
<!-- Copyright (C) 2026 bonszaimusic -->
# 8 EDIT: sounds and engines

<!-- manual:toc -->
**Contents**

- [8.1 KNOBS: the four main controls](#81-knobs-the-four-main-controls)
- [8.2 EDIT 1 and EDIT 2: the engine's own pages](#82-edit-1-and-edit-2-the-engines-own-pages)
- [8.3 VOICE and VOICE 2: how notes share the voices](#83-voice-and-voice-2-how-notes-share-the-voices)
- [8.4 FILTER, SEM MODE and MORE: what only some engines have](#84-filter-sem-mode-and-more-what-only-some-engines-have)
- [8.5 EDIT SET: engine and sound](#85-edit-set-engine-and-sound)
<!-- /manual:toc -->

<!-- manual:summary -->
The SOUND area of PLAY, choosing an engine and a preset, the engine pages and EDIT SET.
<!-- /manual:summary -->

Each track plays one of seven sound engines: ANALOG, PHYS, SEM, HADES, DRONE, ENSEMBLE (`ENSEMB`) and NOISE. Each engine has
its own knobs on EDIT 1 and EDIT 2; chapters 13 to 19 describe them engine by engine.

<!-- manual:part play -->

## 8.1 KNOBS: the four main controls

<!-- manual:task "sound" "cutoff" "resonance" "tweak the sound" "filter" -->
<!-- manual:page EDIT KNOBS -->
<!-- manual:where-out: written by tools/manual.py update; never edit by hand -->
**Where:** PLAY·ALL ● · PLAY·LEAN ● · BUILD ○ — in PLAY: tap [EDIT], page 1 of 8
<!-- /manual:where-out -->

<!-- manual:covers play-sound 447cfb9b08d9 -->

**For:** the four controls of the track's sound you reach for most while you play.

| Knob | On the screen | What it does |
| --- | --- | --- |
| K1 | `CUT` | With ANALOG: the filter's cutoff, in `Hz`. |
| K2 | `RES` | With ANALOG: the filter's resonance. |
| K3 | `ATK` | The envelope's attack (as on ENV, 6.1). |
| K4 | `REL` | The envelope's release. |

The four knobs depend on the engine: they are its four most used controls.

<!-- manual:example
in PLAY, tap EDIT -> "SOUND" and "CUT" and "RES" and "ATK" and "REL" and "KNOBS"
in PLAY, tap EDIT, turn K1 +1 -> "373 Hz"
in PLAY, tap EDIT, turn K2 +1 -> "80 %"
in PLAY, tap EDIT, turn K4 +1 -> "9.5 ms"
-->

## 8.2 EDIT 1 and EDIT 2: the engine's own pages

<!-- manual:task "engine parameters" "oscillator" "waveform" -->
<!-- manual:page EDIT EDIT -->
<!-- manual:where-out: written by tools/manual.py update; never edit by hand -->
**Where:** PLAY·ALL ● · PLAY·LEAN ● · BUILD ○ — in PLAY: tap [EDIT], page 2 of 8
<!-- /manual:where-out -->
<!-- manual:page EDIT ENGINE 2 -->
<!-- manual:where-out: written by tools/manual.py update; never edit by hand -->
**Where:** PLAY·ALL ● · PLAY·LEAN ● · BUILD ● — in PLAY: tap [EDIT], page 4 of 8; in BUILD: tap [EDIT], turn SELECT +1 (page `EDIT 2`) · applies to: this track
<!-- /manual:where-out -->

<!-- manual:covers page-edit-1 defe207b5d45 -->
<!-- manual:covers page-edit-2 bb5f506ce42d -->

**For:** everything the engine offers, four knobs a page. In BUILD, EDIT 1 of an engine with a FILTER page (ANALOG)
names the way to the filter's cutoff: `CUT: SELECT +4 K2` (SELECT four steps on to the FILTER page, then KNOB 2;
8.4). The names are the engine's:

| Engine | EDIT 1 (`EDIT` in PLAY) | EDIT 2 (`ENGINE 2` in PLAY) | Chapter |
| --- | --- | --- | --- |
| ANALOG | `WAVE` `DTN` `MIX` `NOIS` | `CUT` `RES` `DRV` `KTR` | 13 |
| PHYS | `MODEL` `STRC` `BRIT` `DAMP` | `POS` `ACC` `BOW` `EXC` | 14 |
| SEM | `OSC1` `OSC2` `DTN` `MIX` | `CUT` `RES` `STATE` `VINT` | 15 |
| DRONE | `WIDTH` `DTUNE` `COUPL` `TOPO` | `CHAR` `DRIFT` `RATE` `TONE` | 17 |
| ENSEMBLE | `REG` `MORPH` `TONE` `DRIFT` | `ENS` `RATE` `TEXT` `MIX` | 18 |
| NOISE | `MODE` `COLR` `FREQ` `RES` | `TRK` `DENS` `DRFT` `DIRT` | 19 |

HADES is in chapter 16.

In PLAY, `EDIT` (and `EDIT 2` when there are more) hold the engine's controls that are not on `KNOBS`; the chapter of each
engine lists its PLAY pages.

<!-- maintainer: by design (ui_uxl.c UXL_AREA SOUND, E50): PLAY's EDIT / EDIT 2 take the engine slots KNOBS does not show,
     a page equal to an earlier one is left out; with ANALOG, EDIT 2 shows DRV KTR only. SEM's and HADES's EDIT 2 sits
     before EDIT 1 in BUILD (SELECT -1): reported as a finding in the metadata note. -->

<!-- manual:example
in BUILD, tap EDIT, wait 2000 -> "WAVE" and "DTN" and "MIX" and "NOIS" and "SAW"
in BUILD, tap EDIT, wait 2000, turn K1 +1 -> "SQR"
in BUILD, tap EDIT, wait 2000, turn K2 +1 -> "1 ct"
in BUILD, tap EDIT, turn SELECT +1, wait 2000 -> "CUT" and "RES" and "DRV" and "KTR"
in BUILD, tap EDIT, turn SELECT +1, wait 2000, turn K3 +1 -> "20 %"
in PLAY, tap EDIT, tap EDIT -> "WAVE" and "DTN" and "MIX" and "NOIS"
in PLAY, tap EDIT, tap EDIT, tap EDIT, tap EDIT -> "CUT" and "RES" and "DRV" and "KTR" and "ENGINE 2"
in BUILD, tap SAVE, turn SELECT +2, turn K2 +1, wait 2000, tap EDIT, wait 1500 -> "MODEL" and "STRC" and "BRIT" and "DAMP"
in BUILD, tap SAVE, turn SELECT +2, turn K2 +1, wait 2000, tap EDIT, turn SELECT +1, wait 1500 -> "POS" and "ACC" and "BOW" and "EXC"
in BUILD, tap SAVE, turn SELECT +2, turn K2 +2, wait 2000, tap EDIT, wait 1500 -> "OSC1" and "OSC2" and "DTN" and "MIX"
in BUILD, tap SAVE, turn SELECT +2, turn K2 +2, wait 2000, tap EDIT, turn SELECT -1, wait 2000 -> "CUT" and "RES" and "STATE" and "VINT"
in BUILD, tap SAVE, turn SELECT +2, turn K2 +4, wait 2000, tap EDIT, wait 1500 -> "WIDTH" and "DTUNE" and "COUPL" and "TOPO"
in BUILD, tap SAVE, turn SELECT +2, turn K2 +4, wait 2000, tap EDIT, turn SELECT +1, wait 1500 -> "CHAR" and "DRIFT" and "RATE" and "TONE"
in BUILD, tap SAVE, turn SELECT +2, turn K2 +5, wait 2000, tap EDIT, wait 1500 -> "REG" and "MORPH" and "TONE" and "DRIFT"
in BUILD, tap SAVE, turn SELECT +2, turn K2 +5, wait 2000, tap EDIT, turn SELECT +1, wait 1500 -> "ENS" and "RATE" and "TEXT" and "MIX"
-->

## 8.3 VOICE and VOICE 2: how notes share the voices

<!-- manual:task "mono" "legato" "unison" "glide" "portamento" "note priority" "pan" "detune" -->
<!-- manual:page EDIT VOICE -->
<!-- manual:where-out: written by tools/manual.py update; never edit by hand -->
**Where:** PLAY·ALL ● · PLAY·LEAN ● · BUILD ● — in PLAY: tap [EDIT], page 5 of 8; in BUILD: tap [EDIT], turn SELECT +2 · applies to: this track
<!-- /manual:where-out -->
<!-- manual:page EDIT VOICE 2 -->
<!-- manual:where-out: written by tools/manual.py update; never edit by hand -->
**Where:** PLAY·ALL ● · PLAY·LEAN ● · BUILD ● — in PLAY: tap [EDIT], page 6 of 8; in BUILD: tap [EDIT], turn SELECT +3 · applies to: this track
<!-- /manual:where-out -->

<!-- manual:covers page-voice 565c4ae9b5ac -->
<!-- manual:covers page-voice-2 bb8a3528f5d8 -->

**For:** one voice or many, gliding between notes, and the track's pan.

| Knob | On the screen | What it does |
| --- | --- | --- |
| K1 | `VCE` | `POLY`: chords. `MONO`: one note. `LEG`: one note, legato. `UNI`: unison. |
| K2 | `GLD` | Glide time from note to note (`ms`). |
| K3 | `GLMOD` | `RATE` or `TIME`: how the glide is measured. |
| K4 | `PRIO` | With one voice, which held note wins: `LAST`, `LOW`, `HIGH`. |

**VOICE 2**:

| Knob | On the screen | What it does |
| --- | --- | --- |
| K1 | `ALLOC` | Which voice takes a new note: `ROT` (the next) or `REUSE`. |
| K2 | `DTUNE` | Detune between the voices. |
| K3 | `PAN` | Pan of the track, left `-` or right `+`. |
| K4 | `MUTE` | `ON` mutes the track. |

<!-- manual:example
in BUILD, tap EDIT, turn SELECT +2, wait 2000 -> "VCE" and "GLD" and "GLMOD" and "PRIO" and "LEG" and "LAST"
in BUILD, tap EDIT, turn SELECT +2, wait 2000, turn K1 +1 -> "UNI"
in BUILD, tap EDIT, turn SELECT +2, wait 2000, turn K2 +1 -> "1.1 ms"
in BUILD, tap EDIT, turn SELECT +2, wait 2000, turn K3 +1 -> "TIME"
in BUILD, tap EDIT, turn SELECT +2, wait 2000, turn K4 +2 -> "HIGH"
in BUILD, tap SAVE, turn SELECT +2, turn K2 +2, wait 2000, tap EDIT, turn SELECT +2, wait 2000, turn K1 +1 -> "MONO"
in BUILD, tap SAVE, turn SELECT +2, turn K2 +2, wait 2000, tap EDIT, turn SELECT +2, wait 2000 -> "POLY"
in BUILD, tap EDIT, turn SELECT +3, wait 2000 -> "ALLOC" and "DTUNE" and "PAN" and "MUTE" and "ROT"
in BUILD, tap EDIT, turn SELECT +3, wait 2000, turn K1 +1 -> "REUSE"
in BUILD, tap EDIT, turn SELECT +3, wait 2000, turn K3 +5 -> "+7 %"
in BUILD, tap EDIT, turn SELECT +3, wait 2000, turn K4 +1 -> "ON"
-->

## 8.4 FILTER, SEM MODE and MORE: what only some engines have

<!-- manual:task "filter type" "low pass" "high pass" "band pass" "key tracking" "spread" -->
<!-- manual:page EDIT FILTER -->
<!-- manual:where-out: written by tools/manual.py update; never edit by hand -->
**Where:** PLAY·ALL ● · PLAY·LEAN ● · BUILD ● — in PLAY: tap [EDIT], page 7 of 8; in BUILD: tap [EDIT], turn SELECT +4 · applies to: this track
<!-- /manual:where-out -->
<!-- manual:page EDIT MORE -->
<!-- manual:where-out: written by tools/manual.py update; never edit by hand -->
**Where:** PLAY·ALL ● · PLAY·LEAN ● · BUILD ● — in PLAY: tap [EDIT], page 8 of 8; in BUILD: tap [EDIT], turn SELECT +5 · applies to: this track
<!-- /manual:where-out -->

<!-- manual:covers page-filter 9bef5cbddc5f -->
<!-- manual:covers page-sem-mode 67a7f8232e7b -->
<!-- manual:covers page-more 37b1fc051289 -->

**For:** the filter type of ANALOG and SEM, and the spread of the voices.

**FILTER** (ANALOG): K1 `TYPE` `LP`, `BP` or `HP`; K2 `CUT`, K3 `RES`, K4 `KTR` (how far the cutoff follows the keys).

**SEM MODE** (SEM, in BUILD after EDIT 1): K1 `TYPE` `STATE`, `BP` or `HP`; K2 `SHP`; K3 `SPRD`.

**MORE**: K1 `SPRD` spreads the voices, K2 `MORPH` (with ANALOG) in `%`.

<!-- manual:example
in BUILD, tap EDIT, turn SELECT +4, wait 2000 -> "TYPE" and "CUT" and "RES" and "KTR" and "LP"
in BUILD, tap EDIT, turn SELECT +4, wait 2000, turn K1 +1 -> "BP"
in BUILD, tap EDIT, turn SELECT +4, wait 2000, turn K1 +2 -> "HP"
in BUILD, tap SAVE, turn SELECT +2, turn K2 +2, wait 2000, tap EDIT, turn SELECT +1, wait 2000 -> "TYPE" and "SHP" and "SPRD" and "STATE"
in BUILD, tap SAVE, turn SELECT +2, turn K2 +2, wait 2000, tap EDIT, turn SELECT +1, wait 2000, turn K1 +1 -> "BP"
in BUILD, tap EDIT, turn SELECT +5, wait 2000 -> "SPRD" and "MORPH"
in BUILD, tap EDIT, turn SELECT +5, wait 2000, turn K1 +5 -> "4 %"
-->

<!-- manual:part build -->

## 8.5 EDIT SET: engine and sound

<!-- manual:task "choose engine" "change engine" "load preset" "favourite" "init sound" "reset sound" -->

<!-- manual:covers edit-set 9103cfc3e18b -->

**For:** picking the track's engine and sound, marking favourites, or starting from a blank sound. Hold [EDIT] in BUILD. The header shows the track (`T1`); EDIT SET has no `ALGO` keycap beside it (ALGO selects the track, 2.4, not the engine).

| Knob | On the screen | What it does |
| --- | --- | --- |
| K1 | `ENG` | The engine (`ENGINE PHYS`). |
| K2 | `No.` | The sound of that engine: `5 /12` is the fifth of twelve. |
| K3 | `FAV` | `ON` marks the sound as a favourite. |

**Keys:** every cell names its key over the engine, as GLO SET: F3 `ANLG` (ANALOG), G3 PHYS, A3 SEM, B3 HADES, C4 DRONE, D4
`ENSEM` (ENSEMBLE), E4 NOISE; F4 `INIT` asks `INITIALIZE SOUND?`, G4 `CLEAN` asks
`CLEAN INIT SOUND?` (no FX, no modulation): OCT+ yes, OCT- no. **OCT-** undoes (`UNDO/REDO T1`), [EDIT] closes. After a new engine or sound the header says `HOLD [SAVE] UNDO`.

Only ANALOG, PHYS, SEM, HADES, DRONE, ENSEMBLE and NOISE can be chosen; the engine knob comes back to ANALOG after NOISE.

<!-- maintainer: the X-*, LANES, SLICES, OPERATOR, OP* pages belong to engines this firmware does not offer
     (engines.c eng_ok): tools/manual.py NOT_SHOWN; the last example below fails once an eighth engine can be chosen. -->

<!-- manual:example
in BUILD, hold EDIT -> header "EDIT SET" and "ENG" and "No." and "FAV" and "ANALOG" and "5" and "/12" and "ACID"
in BUILD, hold EDIT -> "F3" and "G3" and "PHYS" and "E4" and "NOISE"
in BUILD, hold EDIT, G3 -> "PHYS"
in BUILD, tap EDIT -> "CUT: SELECT +4 K2"
in BUILD, tap EDIT, turn SELECT +4 -> "CUT"
in BUILD, hold EDIT, turn K1 +1 -> "ENGINE PHYS" and "BELL TREE"
in BUILD, hold EDIT, turn K1 +5 -> "ENGINE ENSEMB"
in BUILD, hold EDIT, turn K2 +1 -> "6" and "/12" and "SINE KEY"
in BUILD, hold EDIT, turn K3 +1 -> "ON"
in BUILD, hold EDIT, G3 -> "ENGINE PHYS"
in BUILD, hold EDIT, C4 -> "ENGINE DRONE"
in BUILD, hold EDIT, E4 -> "ENGINE NOISE"
in BUILD, hold EDIT, turn K1 +6 -> "ENGINE NOISE"
in BUILD, hold EDIT, F4 -> "INITIALIZE SOUND?"
in BUILD, hold EDIT, G4 -> "CLEAN INIT SOUND?" and "NO FX, NO MOD"
in BUILD, hold EDIT, turn K2 +1, tap OCT- -> "UNDO/REDO T1"
in BUILD, tap SAVE, turn SELECT +2, turn K2 +7, wait 2000, tap EDIT, wait 1500 -> "WAVE" and "DTN"
-->

<!-- manual:screens -->
<!--
For the maintainers, not the reader: the screens of this chapter (screen reference docs/manual/screens/).
- EDIT SET (screens/edit-set.md): Quick layer: hold EDIT.
- SOUND (screens/play-sound.md): PLAY area SOUND.
- EDIT 1 (screens/page-edit-1.md): BUILD page in the EDIT family.
- EDIT 2 (screens/page-edit-2.md): BUILD page in the EDIT family.
- SEM MODE (screens/page-sem-mode.md): BUILD page in the EDIT family.
- X KIT (screens/page-x-kit.md): BUILD page in the EDIT family.
- X-MOD (screens/page-x-mod.md): BUILD page in the EDIT family.
- X SOUND (screens/page-x-sound.md): BUILD page in the EDIT family.
- X SOUND 2 (screens/page-x-sound-2.md): BUILD page in the EDIT family.
- X MODE (screens/page-x-mode.md): BUILD page in the EDIT family.
- X LAYER (screens/page-x-layer.md): BUILD page in the EDIT family.
- LANES (screens/page-lanes.md): BUILD page in the EDIT family.
- LANES 2 (screens/page-lanes-2.md): BUILD page in the EDIT family.
- SLICES (screens/page-slices.md): BUILD page in the EDIT family.
- OPERATOR (screens/page-operator.md): BUILD page in the EDIT family.
- OP ENV (screens/page-op-env.md): BUILD page in the EDIT family.
- OPERATOR 2 (screens/page-operator-2.md): BUILD page in the EDIT family.
- OP1 ENV (screens/page-op1-env.md): BUILD page in the EDIT family.
- OP2 ENV (screens/page-op2-env.md): BUILD page in the EDIT family.
- OP3 ENV (screens/page-op3-env.md): BUILD page in the EDIT family.
- OP4 ENV (screens/page-op4-env.md): BUILD page in the EDIT family.
- OP LEVEL (screens/page-op-level.md): BUILD page in the EDIT family.
- VOICE (screens/page-voice.md): BUILD page in the EDIT family.
- VOICE 2 (screens/page-voice-2.md): BUILD page in the EDIT family.
- FILTER (screens/page-filter.md): BUILD page in the EDIT family.
- MORE (screens/page-more.md): BUILD page in the EDIT family.
-->
<!-- /manual:screens -->
