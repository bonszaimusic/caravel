<!-- SPDX-License-Identifier: GPL-3.0-only -->
<!-- Copyright (C) 2026 bonszaimusic -->
# 17 DRONE

<!-- manual:toc -->
**Contents**

- [17.1 SOUND in PLAY: where DRONE's knobs are](#171-sound-in-play-where-drones-knobs-are)
- [17.2 EDIT 1: the network](#172-edit-1-the-network)
- [17.3 EDIT 2: character, drift and tone](#173-edit-2-character-drift-and-tone)
- [17.4 The sounds](#174-the-sounds)
<!-- /manual:toc -->

<!-- manual:summary -->
The DRONE engine: four generators that modulate each other, slowly drifting, in six topologies, and its sixteen
sounds.
<!-- /manual:summary -->

DRONE is one instrument per track: a held note plays all four generators. With the `PAIRS`, `CHAIN` and `RING`
topologies a new note moves the whole drone; with the three `CELL` topologies a note added over a held one retunes
one generator (a cell), and the held note stays. Hold notes (or use LATCH) and give changes a few seconds.
How to choose DRONE: [8.5 EDIT SET](08-edit.md#85-edit-set-engine-and-sound).

<!-- maintainer: one voice a part (eng_drone.c .poly = 1) and the note behaviour of the two topology groups are from
     docs/drone-engine.md and docs/engines/drone-cells.md, not checked on the emulator (sound). -->

<!-- manual:part play -->

## 17.1 SOUND in PLAY: where DRONE's knobs are

<!-- manual:task "drone knobs" "drone in play" -->

**For:** finding a DRONE control while you play. Tap [EDIT] until the page is shown.

| PLAY page | K1 | K2 | K3 | K4 |
| --- | --- | --- | --- | --- |
| `KNOBS` | `COUPL` | `CHAR` | `DRIFT` | `TONE` |
| `EDIT` | `WIDTH` | `DTUNE` | `TOPO` | `RATE` |
| `EDIT 1` | `WIDTH` | `DTUNE` | `COUPL` | `TOPO` |
| `ENGINE 2` | `CHAR` | `DRIFT` | `RATE` | `TONE` |

<!-- manual:example
in BUILD, tap SAVE, turn SELECT +2, turn K2 +4, wait 2000, long press HOME, tap EDIT -> "COUPL" and "CHAR" and "DRIFT" and "TONE" and "KNOBS"
in BUILD, tap SAVE, turn SELECT +2, turn K2 +4, wait 2000, long press HOME, tap EDIT, tap EDIT -> "WIDTH" and "DTUNE" and "TOPO" and "RATE"
in BUILD, tap SAVE, turn SELECT +2, turn K2 +4, wait 2000, long press HOME, tap EDIT, tap EDIT, tap EDIT -> "EDIT 1" and "COUPL"
in BUILD, tap SAVE, turn SELECT +2, turn K2 +4, wait 2000, long press HOME, tap EDIT, tap EDIT, tap EDIT, tap EDIT -> "ENGINE 2" and "CHAR"
-->

<!-- manual:part build -->

## 17.2 EDIT 1: the network

<!-- manual:task "topology" "coupling" "drone spread" "beating" "cell mode" -->

**For:** how the four generators are tuned and how they modulate each other.

| Knob | On the screen | What it does |
| --- | --- | --- |
| K1 | `WIDTH` | Opens the generators from unison (`0 %`) to a chord of fifths and octave (`100 %`). |
| K2 | `DTUNE` | Detunes them against each other: slow beating. |
| K3 | `COUPL` | How strongly the generators modulate each other: from pure to rough and metallic. |
| K4 | `TOPO` | Who modulates whom: `PAIRS`, `CHAIN`, `RING` (the whole drone moves with the note), `CELLPAIR`, `CELLCHN`, `CELLRING` (single cells take new notes). |

<!-- maintainer: WIDTH (SPREAD until 2026-12-18) ratios 1 : 5/4 : 3/2 : 2 at 127, DETUNE about +-20 ct, COUPLE = phase modulation: from
     docs/drone-engine.md, not checked on the emulator (sound). -->

<!-- manual:example
in BUILD, tap SAVE, turn SELECT +2, turn K2 +4, wait 2000, tap EDIT, wait 1500 -> "WIDTH" and "DTUNE" and "COUPL" and "TOPO" and "PAIRS"
in BUILD, tap SAVE, turn SELECT +2, turn K2 +4, wait 2000, tap EDIT, wait 1500, turn K4 +1 -> "CHAIN"
in BUILD, tap SAVE, turn SELECT +2, turn K2 +4, wait 2000, tap EDIT, wait 1500, turn K4 +2 -> "RING"
in BUILD, tap SAVE, turn SELECT +2, turn K2 +4, wait 2000, tap EDIT, wait 1500, turn K4 +3 -> "CELLPAIR"
in BUILD, tap SAVE, turn SELECT +2, turn K2 +4, wait 2000, tap EDIT, wait 1500, turn K4 +4 -> "CELLCHN"
in BUILD, tap SAVE, turn SELECT +2, turn K2 +4, wait 2000, tap EDIT, wait 1500, turn K4 +5 -> "CELLRING"
in BUILD, tap SAVE, turn SELECT +2, turn K2 +4, wait 2000, tap EDIT, wait 1500, turn K1 +200 -> "100 %"
in BUILD, tap SAVE, turn SELECT +2, turn K2 +4, wait 2000, tap EDIT, wait 1500, turn K3 -200 -> "0 %"
-->

## 17.3 EDIT 2: character, drift and tone

<!-- manual:task "drone drift" "drone tone" "character" -->

**For:** the colour of the generators and how they wander.

| Knob | On the screen | What it does |
| --- | --- | --- |
| K1 | `CHAR` | From pure sines to a softly saturated tone; in the `CELL` topologies also the wave, sine to triangle to a rounded square. |
| K2 | `DRIFT` | How far each generator's pitch wanders (a few cents). |
| K3 | `RATE` | How fast it wanders: very slow. |
| K4 | `TONE` | Dark to open. |

<!-- maintainer: meanings from docs/drone-engine.md (CHAR soft cubic, DRIFT about +-7 ct, RATE about 0.015 to 0.2 Hz,
     TONE a non-resonant low-pass), not checked on the emulator (sound). -->

<!-- manual:example
in BUILD, tap SAVE, turn SELECT +2, turn K2 +4, wait 2000, tap EDIT, turn SELECT +1, wait 1500 -> "CHAR" and "DRIFT" and "RATE" and "TONE"
in BUILD, tap SAVE, turn SELECT +2, turn K2 +4, wait 2000, tap EDIT, turn SELECT +1, wait 1500, turn K1 +5 -> "18 %"
in BUILD, tap SAVE, turn SELECT +2, turn K2 +4, wait 2000, tap EDIT, turn SELECT +1, wait 1500, turn K3 +200 -> "100 %"
in BUILD, tap SAVE, turn SELECT +2, turn K2 +4, wait 2000, tap EDIT, turn SELECT +1, wait 1500, turn K4 -200 -> "0 %"
-->

## 17.4 The sounds

<!-- manual:task "drone presets" "drone sounds" -->

**For:** a starting point. In EDIT SET (hold [EDIT] in BUILD) with `ENG` `DRONE`, K2 `No.` goes through sixteen sounds:
`STILL AIR`, `OPEN FIFTH`, `SLOW CHAIN`, `DARK RING`, `BEAT FIELD` use the whole-drone topologies;
`CELL AIR`, `CELL CHN`, `CELL RNG`, `GLASS CHOIR`, `TIDE`, `IRON BELLS`, `SUB FOG`, `SWARM`, `STATIC`, `RUST`,
`MOON PULSE` the cell ones. They have no effects; start at a low level.

<!-- maintainer: the split of the sixteen sounds by topology group and "dry" are from docs/engines/drone-cells.md
     (presets 5..15 are cell modes); STILL AIR PAIRS and CELL AIR CELLPAIR are checked below. -->

<!-- manual:example
in BUILD, hold EDIT, C4 -> "1" and "/16" and "STILL AIR"
in BUILD, hold EDIT, C4, turn K2 +5 -> "6" and "/16" and "CELL AIR"
in BUILD, hold EDIT, C4, turn K2 +15 -> "16" and "/16" and "MOON PULSE"
in BUILD, hold EDIT, C4, turn K2 +5, let go, wait 1500, tap EDIT, wait 1500 -> "CELLPAIR" and header "CELL AIR"
in BUILD, hold EDIT, C4, turn K2 +1, let go, wait 1500, tap EDIT, wait 1500 -> "PAIRS" and header "OPEN"
-->

<!-- manual:screens -->
<!--
For the maintainers, not the reader: the screens of this chapter (screen reference docs/manual/screens/).
none
-->
<!-- /manual:screens -->
