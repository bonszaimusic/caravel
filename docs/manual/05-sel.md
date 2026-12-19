<!-- SPDX-License-Identifier: GPL-3.0-only -->
<!-- Copyright (C) 2026 bonszaimusic -->
# 5 SEL: harmony and scales

<!-- manual:toc -->
**Contents**

- [5.1 CHORDS: chords on the keys](#51-chords-chords-on-the-keys)
- [5.2 HARM: what the track does with harmony](#52-harm-what-the-track-does-with-harmony)
  - [KEY and CHORD](#key-and-chord)
- [5.3 GLOBAL HARMONY and PROGRESSION: one key for all tracks](#53-global-harmony-and-progression-one-key-for-all-tracks)
- [5.4 SEL SET: root, scale and chord at a glance](#54-sel-set-root-scale-and-chord-at-a-glance)
<!-- /manual:toc -->

<!-- manual:summary -->
The HARMONY area of PLAY, keys, scales and chords, and SEL SET.
<!-- /manual:summary -->

<!-- manual:part play -->

## 5.1 CHORDS: chords on the keys

<!-- manual:task "play chords" "chord latch" "harmony root" -->
<!-- manual:page SEL CHORDS -->
<!-- manual:where-out: written by tools/manual.py update; never edit by hand -->
**Where:** PLAY·ALL ● · PLAY·LEAN ● · BUILD ● — in PLAY: tap [SEL], page 1 of 4; in BUILD: tap [SEL] (page `HARM`) · applies to: this track
<!-- /manual:where-out -->

<!-- manual:covers play-harm 0a0246a808cd -->

**For:** playing chords from single keys, and holding them. The same page opens first in BUILD too (tap [SEL]; the strip
says `CHORDS`), with the same knobs: `tap SEL, turn K2` picks a chord, `tap SEL, turn K4` latches, in both modes.

| Knob | On the screen | What it does |
| --- | --- | --- |
| K1 | `H ROOT` | The root of the harmony (`C#`). |
| K2 | `CHORD` | With GLOBAL HARMONY on: the chord of the progression (`2 C`). Off: the header says `HARMONY OFF`. |
| K4 | `LATCH` | `OFF`; `NEW`: a chord keeps sounding until the next; `STACK`: chords add up. |

| K3 | `LEFT` | With GLOBAL HARMONY on: how many bars are left on this chord (`INF` while it is held). |

**Keys** (hold [SEL]; the screen's pad row: `HOLD` over the `SEL` chip, then the pads `D5` to `G5`): D5 `PREV` the chord before, E5 `NEXT` the next chord, F5 `HOLD` stays
on this chord (the status line says `HARM C HOLD`; F5 again lets go), G5 `RST` back to the first chord. Without [SEL] held the
keys play notes. These keys are PLAY's: in BUILD, holding [SEL] opens SEL SET (5.4), where the keys set the root, and BUILD's
CHORDS draws no pad row.

<!-- maintainer: keys checked on the emulator (hold SEL, E5: 1 C -> 2 C; F5: header HOLD; G5: back to 1); LEFT's
     meaning (bars left, INF when held) from the source ui_play_pages.h uxl_pcp_harm: the probe does not read its value. -->

<!-- manual:example
in PLAY, tap SEL -> "H ROOT" and "CHORD" and "LATCH" and "CHORDS"
in PLAY, tap SEL, turn K1 +1 -> "C#"
in PLAY, tap SEL, turn K2 +1 -> "HARMONY OFF"
in PLAY, tap SEL, tap SEL, tap SEL, turn K1 +1, tap SEL, tap SEL, turn K2 +1 -> "2 C"
in PLAY, tap SEL, turn K4 +1 -> "NEW"
in PLAY, tap SEL, turn K4 +5 -> "STACK"
in BUILD, tap SEL -> "H ROOT" and "CHORD" and "LEFT" and "LATCH" and "CHORDS"
in BUILD, tap SEL, turn K1 +1 -> "C#"
in BUILD, tap SEL, turn K2 +1 -> "HARMONY OFF"
in BUILD, tap SEL, turn SELECT +2, turn K1 +1, turn SELECT -2, turn K2 +1 -> "2 C"
in BUILD, tap SEL, turn K4 +1 -> "NEW"
in BUILD, tap SEL, hold HOME, wait 1200 -> "CHORDS" and "PREV" and "NEXT"
in PLAY, tap SEL, hold HOME, wait 1200 -> "CHORDS" and "LATCH"
in PLAY, tap SEL, tap SEL, tap SEL, turn K1 +1, tap SEL, tap SEL, hold SEL, E5, let go -> "2 C"
in PLAY, tap SEL, tap SEL, tap SEL, turn K1 +1, tap SEL, tap SEL, hold SEL, E5, D5, let go -> "1 C"
in PLAY, tap SEL, tap SEL, tap SEL, turn K1 +1, tap SEL, tap SEL, hold SEL, F5, let go -> "HARM C HOLD"
in PLAY, tap SEL, tap SEL, tap SEL, turn K1 +1, tap SEL, tap SEL, hold SEL, E5, G5, let go -> "1 C"
in PLAY, tap SEL, tap SEL, tap SEL, turn K1 +1, tap SEL, tap SEL, hold SEL -> "PREV" and "NEXT" and "HOLD" and "RST"
-->

## 5.2 HARM: what the track does with harmony

<!-- manual:task "chord mode" "follow the harmony" "scale per track" "voicing" -->
<!-- manual:page SEL HARM -->
<!-- manual:where-out: written by tools/manual.py update; never edit by hand -->
**Where:** PLAY·ALL ● · PLAY·LEAN ● · BUILD ● — in PLAY: tap [SEL], page 2 of 4; in BUILD: tap [SEL] · applies to: this track
<!-- /manual:where-out -->

<!-- manual:covers page-harm 148edb51ec72 -->

**For:** choosing whether the track plays your notes, chords, or chords from another track. The second [SEL] page in PLAY
and in BUILD: tap [SEL] again, or SELECT +1 from CHORDS. In BUILD, where K3 is free, the page says where the chord is:
`CHORD` `HOLD SEL`, K3 of SEL SET (5.4).

| Knob | On the screen | What it does |
| --- | --- | --- |
| K1 | `MODE` | `OFF`; `NOTES`: notes kept in the key; `CHORD`: each key plays a chord; `EXT`: chords from another track. |
| K2 | `FROM` / `CHORD SRC` | `CHORD`: the key from the track's own KEY page (`KEY`) or from GLOBAL HARMONY (`HARM`). `EXT`: the track the chords come from (`HARM`, `T2` to `T4`). |
| K3 | `CHRD` / `EXT` | The chord: `DIA3`, `DIA7`, `MAJ7` … With `EXT`: `7`, `7+9`, `7+9+13`. |
| K4 | `VOIC` / `OCT` | The voicing: `CLOSE`, `OPEN`, `+OCT`. With `EXT`: the octave (`+1`, `-1`). |

With `MODE` on `NOTES` or `CHORD`, the next page is **KEY**; with `CHORD` there is also a **CHORD** page.

<!-- manual:example
in BUILD, tap SEL, tap SEL, wait 2000 -> "MODE" and "OFF" and "HARM"
in BUILD, tap SEL, turn SELECT +1, turn K1 -1, wait 2000 -> "NOTES" and "KEY"
in BUILD, tap SEL, turn SELECT +1, turn K1 +1, wait 2000 -> "CHORD" and "DIA3" and "CLOSE" and "FROM"
in BUILD, tap SEL, turn SELECT +1, turn K1 +1, turn K2 +1 -> "HARM"
in BUILD, tap SEL, turn SELECT +1, turn K1 +1, turn K3 +1 -> "DIA7"
in BUILD, tap SEL, turn SELECT +1, turn K1 +1, turn K4 +1 -> "OPEN"
in BUILD, tap SEL, turn SELECT +1, turn K1 +2, wait 2000 -> "EXT" and "7+9" and "CHORD SRC"
in BUILD, tap SEL, turn SELECT +1, turn K1 +2, turn K2 +1 -> "T2"
in BUILD, tap SEL, turn SELECT +1, turn K1 +2, turn K4 -1 -> "-1"
in PLAY, tap SEL, tap SEL -> "MODE" and "OFF"
-->

### KEY and CHORD

<!-- manual:covers page-key 83c5c8c632f0 -->
<!-- manual:covers page-chord 90c27f3de41d -->

**For:** the track's own key (KEY page) and its chord keys (CHORD page); in PLAY and BUILD, SELECT after HARM.

| Page | Knob | On the screen | What it does |
| --- | --- | --- | --- |
| KEY | K1 | `FROM` | `OWN`: the track's own key below; `T1` .. `T4`: the key of that track. |
| KEY | K2 | `ROOT` | The root (`C#`). |
| KEY | K3 | `SCL` | The scale: `CHR` (all notes), `MAJ`, … `PEN`. |
| KEY | K4 | `QNT` | Moving notes into the scale: `OFF`, `SNAP`, … `SEQ+T`. |
| CHORD | K1 | `CHRD` | The chord (as on HARM). |
| CHORD | K2 | `VOIC` | The voicing: `CLOSE`, `OPEN`, `+OCT`. |
| CHORD | K3 | `LATCH` | `OFF`, `NEW`, `STACK` (as on CHORDS). |

<!-- maintainer: FROM was KEY FROM until 2026-12-18 (60 cm); the FROM values T1 .. T4 are from the source (ui_lfo2.c), the QNT values between SNAP and SEQ+T were not listed by the probe. -->

<!-- manual:example
in BUILD, tap SEL, turn SELECT +1, turn K1 +1, turn SELECT +1, wait 2000 -> "FROM" and "OWN" and "ROOT" and "SCL" and "QNT"
in BUILD, tap SEL, turn SELECT +1, turn K1 +1, turn SELECT +1, turn K2 +1 -> "C#"
in BUILD, tap SEL, turn SELECT +1, turn K1 +1, turn SELECT +1, turn K3 +1 -> "MAJ"
in BUILD, tap SEL, turn SELECT +1, turn K1 +1, turn SELECT +1, turn K4 +1 -> "SNAP"
in BUILD, tap SEL, turn SELECT +1, turn K1 +1, turn SELECT +1, turn K4 +5 -> "SEQ+T"
in BUILD, tap SEL, turn SELECT +1, turn K1 +1, turn SELECT +2, wait 2000 -> "CHRD" and "VOIC" and "LATCH"
in BUILD, tap SEL, turn SELECT +1, turn K1 +1, turn SELECT +2, turn K3 +5 -> "STACK"
-->

## 5.3 GLOBAL HARMONY and PROGRESSION: one key for all tracks

<!-- manual:task "global key" "global scale" "chord progression" -->
<!-- manual:page SEL GLOBAL HARMONY -->
<!-- manual:where-out: written by tools/manual.py update; never edit by hand -->
**Where:** PLAY·ALL ● · PLAY·LEAN ● · BUILD ● — in PLAY: tap [SEL], page 3 of 4; in BUILD: tap [SEL], turn SELECT +2 (page `HARMONY`) · applies to: all tracks
<!-- /manual:where-out -->
<!-- manual:page SEL PROGRESSION -->
<!-- manual:where-out: written by tools/manual.py update; never edit by hand -->
**Where:** PLAY·ALL ● · PLAY·LEAN ● · BUILD ● — in PLAY: tap [SEL], page 4 of 4; in BUILD: tap [SEL], turn SELECT +2 (page `HARMONY`) · applies to: all tracks
<!-- /manual:where-out -->

<!-- manual:covers page-harmony 94099367f73e -->

**For:** one key and scale for all tracks, and a row of chords they follow.

| Page | Knob | On the screen | What it does |
| --- | --- | --- | --- |
| GLOBAL HARMONY | K1 | `ACTIVE` | `ON`: the harmony is used (`HARMONY ON`). |
| GLOBAL HARMONY | K2 | `ROOT` | The root (`C#`). |
| GLOBAL HARMONY | K3 | `SCALE` | The scale: `CHR`, `MAJ`, … `PEN`. |
| PROGRESSION | K1 | `CHORD` | Which chord of the progression is shown; past the last one is the place for a new chord. |
| PROGRESSION | K2 | `ROOT` | The root of the shown chord: `D` `m`, `B` `dim` (the chords of the scale). |
| PROGRESSION | K3 | `SCALE` | The scale that goes with the shown chord. |
| PROGRESSION | K4 | `BARS` | How long the chord lasts: `1 BAR`, `2 BAR`, `4 BAR`, `8 BAR`. Turned left past `1 BAR`: [OCT+] deletes the chord (`CHORD DELETED`). |

**Playing a chord in:** on PROGRESSION, hold [SEL] (the corner says `LISTEN`) and press the chord's keys together:
three notes or more become the shown chord (`F` for F A C, `D` `m` for D F A). `NOT SET`: the keys were no chord it knows.

<!-- maintainer: chord entry checked on the emulator (hold SEL -> LISTEN; F3+A3+C4 -> F; D4+F4+A4 -> D m). K1 / K3 / K4
     values and NOT SET are from the source (ui_lfo2.c harm_prog_paint, ui_input.c harm_learn_keys): the probe does not
     read those card values. -->

<!-- manual:example
in PLAY, tap SEL, tap SEL, tap SEL -> "GLOBAL HARMONY" and "ACTIVE" and "ROOT" and "SCALE"
in PLAY, tap SEL, tap SEL, tap SEL, turn K1 +1 -> "HARMONY ON"
in PLAY, tap SEL, tap SEL, tap SEL, turn K2 +1 -> "C#"
in PLAY, tap SEL, tap SEL, tap SEL, turn K3 +5 -> "PEN"
in BUILD, tap SEL, turn SELECT +2, wait 2000 -> "ACTIVE" and "SCALE" and "GLOBAL HARMONY"
in BUILD, tap SEL, turn SELECT +2, turn K1 +1, turn K2 +1 -> "HARMONY ON"
in PLAY, tap SEL, tap SEL, tap SEL, tap SEL -> "PROGRESSION" and "CHORD" and "ROOT" and "BARS"
in PLAY, tap SEL, tap SEL, tap SEL, tap SEL, turn K2 +1 -> "D" and "m"
in PLAY, tap SEL, tap SEL, tap SEL, tap SEL, turn K2 -1 -> "dim"
in PLAY, tap SEL, tap SEL, tap SEL, tap SEL, turn K2 +1, turn K4 -1, tap OCT+ -> "CHORD DELETED"
in PLAY, tap SEL, tap SEL, tap SEL, turn K1 +1, tap SEL -> "SEL+KEYS"
in PLAY, tap SEL, tap SEL, tap SEL, turn K1 +1, tap SEL, hold SEL -> "LISTEN"
in PLAY, tap SEL, tap SEL, tap SEL, turn K1 +1, tap SEL, hold SEL, F3+A3+C4, let go -> "F"
in PLAY, tap SEL, tap SEL, tap SEL, turn K1 +1, tap SEL, hold SEL, D4+F4+A4, let go -> "D" and "m"
-->

<!-- manual:part build -->

## 5.4 SEL SET: root, scale and chord at a glance

<!-- manual:task "choose a scale" "root note" "transpose" -->
<!-- manual:page SEL SEL SET -->
<!-- manual:where-out: written by tools/manual.py update; never edit by hand -->
**Where:** PLAY·ALL ○ · PLAY·LEAN ○ · BUILD ● — in BUILD: hold [SEL]
<!-- /manual:where-out -->

<!-- manual:covers sel-set 06737c0c565a -->

**For:** setting the track's root, scale, chord and voicing while you hold [SEL] (`SEL SET`, the same name in PLAY and BUILD). In BUILD the header shows the track (`T1`) with the `ALGO` keycap, the knob that selects the track (2.4).
The sixteen scale cells are K2's values, not keys: the line above them says `K2: SCALE` and what the keys set. A track
without a key of its own (the default: it follows the HARMONY key) shows `H ROOT` / `H SCL` (`KEYS: ROOT`): the keys and
K1 set the one HARMONY key every such track uses, the same root as GLOBAL HARMONY's `ROOT` (5.3). A track with its own key
shows `ROOT` / `SCL`: the keys set that track's root.

| Knob or key | On the screen | What it does |
| --- | --- | --- |
| K1, the keys | `H ROOT` / `ROOT` | The root: turn K1, or press a key (G3: `G`). |
| K2 | `H SCL` | The scale; the list shows them all: `CHR`, `MAJ`, `MIN`, `DOR`, `MIX`, `PEN`, `MPEN`, `HARM`, `PHRY`, `LYD`, `LOC`, `MEL`, `BLUES`, `WHOLE`, `DIMHW`, `DIMWH`. |
| K3 | `CHRD` | The chord (`DIA3`). |
| K4 | `VOIC` | The voicing (`OPEN`). |
| [OCT-] | `UNDO` | Puts back what you changed since you held [SEL]: `SCALE PUT BACK`. |

<!-- manual:example
in BUILD, hold SEL -> header "SEL SET" and "H ROOT" and "H SCL" and "CHRD" and "VOIC" and "DOR"
in BUILD, hold SEL -> "K2: SCALE" and "KEYS: ROOT"
in PLAY, hold SEL -> "K2: SCALE" and "KEYS: ROOT"
in BUILD, tap SEL, tap SEL -> "CHORD" and "HOLD SEL"
in BUILD, hold SEL, G3 -> "G"
in BUILD, hold SEL, turn K1 +1 -> "C#"
in BUILD, hold SEL, turn K2 +1 -> "MAJ"
in BUILD, hold SEL, turn K3 +1 -> "DIA3"
in BUILD, hold SEL, turn K4 +1 -> "OPEN"
in BUILD, hold SEL, turn K1 +1, tap OCT- -> "SCALE PUT BACK"
-->

<!-- manual:screens -->
<!--
For the maintainers, not the reader: the screens of this chapter (screen reference docs/manual/screens/).
- SEL SET (screens/sel-set.md): Quick layer: hold SEL.
- HARM (screens/play-harm.md): PLAY area HARM.
- KEY (screens/page-key.md): BUILD page in the SCL family.
- CHORD (screens/page-chord.md): BUILD page in the SCL family.
- HARM (screens/page-harm.md): BUILD page in the SCL family.
- HARMONY (screens/page-harmony.md): BUILD page in the SCL family.
-->
<!-- /manual:screens -->
