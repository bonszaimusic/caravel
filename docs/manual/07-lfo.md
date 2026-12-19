<!-- SPDX-License-Identifier: GPL-3.0-only -->
<!-- Copyright (C) 2026 bonszaimusic -->
# 7 LFO: modulation

<!-- manual:toc -->
**Contents**

- [7.1 LFO LIVE: the LFO while you play](#71-lfo-live-the-lfo-while-you-play)
- [7.2 RANDOM: a random change, and back](#72-random-a-random-change-and-back)
- [7.3 JOURNEY: from snapshot to snapshot](#73-journey-from-snapshot-to-snapshot)
- [7.4 ELASTIC and SPRINGS: knobs that spring back](#74-elastic-and-springs-knobs-that-spring-back)
- [7.5 PAIR: two tracks, one sound between them](#75-pair-two-tracks-one-sound-between-them)
- [7.6 LFO DEST, LFO SOURCE and LFO SYNC: the LFO in detail](#76-lfo-dest-lfo-source-and-lfo-sync-the-lfo-in-detail)
- [7.7 LFO2 and LFO2 SYNC: a second LFO for the MOD matrix](#77-lfo2-and-lfo2-sync-a-second-lfo-for-the-mod-matrix)
- [7.8 MOD: the modulation matrix](#78-mod-the-modulation-matrix)
<!-- /manual:toc -->

<!-- manual:summary -->
The MOVE area of PLAY, the LFOs, RANDOM, JOURNEY and ELASTIC.
<!-- /manual:summary -->

<!-- manual:part play -->

The keys D5, E5, F5 and G5 are the pads of the MOVE pages: hold [LFO] and press them. The page shows what each pad does
(`D`, `E`, `F`, `G` under their names).

## 7.1 LFO LIVE: the LFO while you play

<!-- manual:task "LFO" "vibrato" "tremolo" "wobble" "LFO rate" -->
<!-- manual:page LFO LFO LIVE -->
<!-- manual:where-out: written by tools/manual.py update; never edit by hand -->
**Where:** PLAY·ALL ● · PLAY·LEAN ● · BUILD ○ — in PLAY: tap [LFO], page 1 of 12
<!-- /manual:where-out -->

<!-- manual:covers play-move 1e090f39532f -->

**For:** a regular wobble of pitch, filter or volume, set while you play.

| Knob | On the screen | What it does |
| --- | --- | --- |
| K1 | `RATE` | How fast the LFO moves, in `Hz`. |
| K2 | `PIT` | How much it moves the pitch, up or down. |
| K3 | `FLT` | How much it moves the filter. |
| K4 | `AMP` | How much it moves the volume. |

<!-- manual:example
in PLAY, tap LFO -> "RATE" and "PIT" and "FLT" and "AMP" and "LFO LIVE"
in PLAY, tap LFO, turn K1 +1 -> "1.24Hz"
in PLAY, tap LFO, turn K2 +5 -> "+7%"
in PLAY, tap LFO, turn K4 +5 -> "4%"
-->

## 7.2 RANDOM: a random change, and back

<!-- manual:task "random" "randomize" "morph" "snapshot" "variation" -->
<!-- manual:page LFO RANDOM -->
<!-- manual:where-out: written by tools/manual.py update; never edit by hand -->
**Where:** PLAY·ALL ● · PLAY·LEAN ● · BUILD ○ — in PLAY: tap [LFO], page 2 of 12
<!-- /manual:where-out -->
<!-- manual:page LFO RANDOM SETUP -->
<!-- manual:where-out: written by tools/manual.py update; never edit by hand -->
**Where:** PLAY·ALL ○ · PLAY·LEAN ○ · BUILD ● — in BUILD: tap [LFO], turn SELECT +6 · applies to: this track
<!-- /manual:where-out -->

<!-- manual:covers page-random 5cc912c18fbb -->

**For:** letting the sound drift to a random new setting over some bars, freezing it there or going back.

| Knob | On the screen | What it does |
| --- | --- | --- |
| K1 | `BARS` | How long the change takes: `16 BAR`, `64 BAR` … |
| K2 | `DEPTH` | How far it goes, `50%` to `100%`. |
| K3 | `SCOPE` | `TRACK`: this track. `ALL`: all tracks. |
| K4 | `SHAPE` | `SMOOTH` or `DRIFT`. |

**Pads (hold [LFO]):** D5 `RAND` starts (`RANDOM MORPH START`), E5 `FRZ` stops where it is (`RANDOM MORPH FROZEN`), F5
`BACK` returns (`RANDOM MORPH RETURN`), G5 `SNAP` picks the next of four snapshots (`SNAP S2 EMPTY`).

RANDOM SETUP has the same four knobs and lists the areas a change moves (`EDIT` `ENV` `LFO` `FX` `ARP` `SEL` `GLO`).
The setup pages are in BUILD only, after MOD: `RANDOM SETUP`, `JOURNEY SETUP`, `SPRINGS` with `SPRING SETUP` behind it, `PAIR
SETUP`. The quick way from PLAY: on RANDOM, JOURNEY, ELASTIC or PAIR hold [HOME] for one second, and BUILD opens its setup;
the same press there brings you back to the page in PLAY.

<!-- maintainer: G held stores the snapshot (ui_uxl.c uxl_ev_a4, is_long): from the source, not checked on the emulator
     (the probe cannot hold a key), so not in the reader text. BUILD RANDOM: K1/K2 values are drawn, the probe sees none. -->

<!-- manual:example
in PLAY, tap LFO, tap LFO -> "BARS" and "DEPTH" and "SCOPE" and "SHAPE" and "RANDOM READY"
in PLAY, tap LFO, tap LFO, turn K1 +1 -> "16 BAR"
in PLAY, tap LFO, tap LFO, turn K2 +5 -> "100%"
in PLAY, tap LFO, tap LFO, turn K3 +1 -> "ALL" and "RANDOM: RECAPTURE SCOPE"
in PLAY, tap LFO, tap LFO, turn K4 +1 -> "DRIFT"
in PLAY, tap LFO, tap LFO, hold LFO, D5 -> "RANDOM MORPH START"
in PLAY, tap LFO, tap LFO, hold LFO, D5, wait 500, E5 -> "RANDOM MORPH FROZEN"
in PLAY, tap LFO, tap LFO, hold LFO, D5, wait 3000, F5 -> "RANDOM MORPH RETURN"
in PLAY, tap LFO, tap LFO, hold LFO, G5 -> "SNAP S2 EMPTY"
in BUILD, tap LFO, turn SELECT +6, wait 2000 -> "BARS" and "SCOPE" and "TRACK" and "SMOOTH" and "EDIT" and "GLO"
in BUILD, tap LFO, turn SELECT +6, wait 2000, turn K4 +1 -> "DRIFT"
-->

## 7.3 JOURNEY: from snapshot to snapshot

<!-- manual:task "journey" "walk through snapshots" "evolving sound" -->
<!-- manual:page LFO JOURNEY -->
<!-- manual:where-out: written by tools/manual.py update; never edit by hand -->
**Where:** PLAY·ALL ● · PLAY·LEAN ○ · BUILD ○ — in PLAY: tap [LFO], page 3 of 12
<!-- /manual:where-out -->
<!-- manual:page LFO JOURNEY SETUP -->
<!-- manual:where-out: written by tools/manual.py update; never edit by hand -->
**Where:** PLAY·ALL ○ · PLAY·LEAN ○ · BUILD ● — in BUILD: tap [LFO], turn SELECT +7 · applies to: this track
<!-- /manual:where-out -->

<!-- manual:covers page-journey d411af1dd602 -->

**For:** letting the sound travel through the stored snapshots on its own, with a wait at each.

| Knob | On the screen | What it does |
| --- | --- | --- |
| K1 | `SCOPE` | `THIS` track or `ALL` tracks. |
| K2 | `TRNSP` | How it follows the transport: `FREE`, `CONT` (continue) or `START`. |
| K3 | `WAIT` | How long it stays at each snapshot: `1 BAR` to `16 BAR`. |

**Pads (hold [LFO]):** D5 `PLAY` starts (it needs two snapshots: `NEED 2 SNAPS`), E5 `DIR` turns the direction
(`JOURNEY REVERSE`), F5 `NEXT` goes to the next snapshot, G5 `WAIT` steps the wait (`JOURNEY WAIT 1 BAR`).

JOURNEY SETUP has the same three knobs.

<!-- manual:example
in PLAY, tap LFO, tap LFO, tap LFO -> "SCOPE" and "TRNSP" and "WAIT" and "JOURNEY OFF"
in PLAY, tap LFO, tap LFO, tap LFO, turn K1 +1 -> "JOURNEY: ALL TRACKS"
in PLAY, tap LFO, tap LFO, tap LFO, turn K2 +1 -> "TRANSPORT CONTINUE"
in PLAY, tap LFO, tap LFO, tap LFO, turn K2 +5 -> "TRANSPORT START"
in PLAY, tap LFO, tap LFO, tap LFO, turn K3 +5 -> "JOURNEY WAIT 16 BAR"
in PLAY, tap LFO, tap LFO, tap LFO, hold LFO, D5 -> "NEED 2 SNAPS"
in PLAY, tap LFO, tap LFO, tap LFO, hold LFO, E5 -> "JOURNEY REVERSE"
in PLAY, tap LFO, tap LFO, tap LFO, hold LFO, G5 -> "JOURNEY WAIT 1 BAR"
in BUILD, tap LFO, turn SELECT +7, wait 2000 -> "SCOPE" and "THIS" and "FREE" and "WAIT"
in PLAY, tap LFO, turn SELECT +2, long press HOME, wait 500 -> "JOURNEY SETUP"
-->

## 7.4 ELASTIC and SPRINGS: knobs that spring back

<!-- manual:task "elastic" "spring" "knob springs back" "bounce" -->
<!-- manual:page LFO ELASTIC -->
<!-- manual:where-out: written by tools/manual.py update; never edit by hand -->
**Where:** PLAY·ALL ● · PLAY·LEAN ● · BUILD ○ — in PLAY: tap [LFO], page 4 of 12
<!-- /manual:where-out -->
<!-- manual:page LFO SPRINGS -->
<!-- manual:where-out: written by tools/manual.py update; never edit by hand -->
**Where:** PLAY·ALL ● · PLAY·LEAN ● · BUILD ● — in PLAY: tap [LFO], page 5 of 12; in BUILD: tap [LFO], turn SELECT +8 · applies to: this track
<!-- /manual:where-out -->
<!-- manual:page LFO SPRING SETUP -->
<!-- manual:where-out: written by tools/manual.py update; never edit by hand -->
**Where:** PLAY·ALL ○ · PLAY·LEAN ○ · BUILD ● — in BUILD: tap [LFO], turn SELECT +9 · applies to: this track
<!-- /manual:where-out -->

<!-- manual:covers page-spring c54eef888413 -->
<!-- manual:covers page-springs aa25ad53ebf7 -->

**For:** turning a knob that then swings back to where it was, like a spring.

| Knob | On the screen | What it does |
| --- | --- | --- |
| K1 | `PULL` | How fast the value follows your turn (`ms`). |
| K2 | `RETRN` | How long it takes to come back (`s`). |
| K3 | `RANGE` | How far a spring may go. |
| K4 | `BOUNC` | How it swings: a note value (`1/2`) up to `8 BAR`. While the transport runs it follows the beat, with `SYNC` on `FREE` too. |

While the transport runs, the swing follows its position, as ARP and SEQ do: it starts when the spring swings back
and then stays with the beat through a tempo change, with an external MIDI clock too. This holds with `SYNC` (next page)
on `FREE` as well; `SYNC` only moves when the swing starts. While the transport stands still, the swing runs at the `BPM`.

**Pads (hold [LFO]):** D5 `ARM` arms ELASTIC (`ARMED: TURN ANY KNOB`), E5 `FREE` lets the springs run on in the
background while your turns no longer pull them (`SPRINGS RUN ON`; the pad stays lit while it is on; again:
`SPRINGS ON: TURNS PULL`), F5 `HOLD` holds them, G5 `RST` resets (`ELASTIC RESET`). Without D5 first the others say
`ELASTIC: A1 FIRST`.

With `FREE` on, a turn of a parameter that has a spring sets it as usual and frees it: the value you set stays, its
spring is gone, and the springs of the other parameters run on. The project keeps it so. Freeing the last spring of the
track switches ELASTIC off.

**SPRINGS** (the next page) sets how the springs act together:

| Knob | On the screen | What it does |
| --- | --- | --- |
| K1 | `COUPL` | How much one spring pulls the others, in `%`. |
| K2 | `REFLCT` | How strongly a spring bounces back from its limit, in `%`. |
| K3 | `SEED` | A number for the random part: the same seed, the same movement. |
| K4 | `SYNC` | When a spring swings back: `FREE` at once when the pull is done; `1/8`, `1/4`, `1/2` or `1` (a bar) on the next such note of the running transport. |

With `SYNC` on a note value the knob still answers at once: the value goes where you turned it and waits there, then
swings back from the next `1/8`, `1/4`, `1/2` or bar line, so the swing starts on the beat and stays on it. It follows
the tempo, with an external MIDI clock too. While the transport stands still (or counts in) `SYNC` works as `FREE`. Each track has its own
`SYNC`; the project keeps it.

SPRING SETUP has PULL, RETURN, RANGE and BOUNCE and the four springs of the track (`--` `FREE` while none is set).

<!-- maintainer: the meanings of COUPL, REFLCT and SEED are from the source, not checked on the emulator; F5 HOLD only
     answered "TURN A KNOB FIRST". E5 reads FREE in PLAY since 2026-12-12 (ui_uxl.c uxl_ev_label; the bank's label in
     experiments/action-banks/action_state.h stays EXCITE for HOME/BUILD); freeing a sprung parameter with FREE on:
     tests/uxl_elastic_save_test.c. The full message SPRINGS RUN ON: TURNS ARE PLAIN is cut to
     "SPRINGS RUN ON: TURNS A" on the screen (not changed). -->

<!-- manual:example
in PLAY, tap LFO, tap LFO, tap LFO, tap LFO -> "PULL" and "RETRN" and "RANGE" and "BOUNC" and "ELASTIC OFF: A1 ARMS"
in PLAY, tap LFO, tap LFO, tap LFO, tap LFO, turn K1 +1 -> "256ms"
in PLAY, tap LFO, tap LFO, tap LFO, tap LFO, turn K2 +1 -> "6.4s"
in PLAY, tap LFO, tap LFO, tap LFO, tap LFO, turn K3 +1 -> "19"
in PLAY, tap LFO, tap LFO, tap LFO, tap LFO, turn K4 +5 -> "8 BAR"
in PLAY, tap LFO, tap LFO, tap LFO, tap LFO, hold LFO, D5 -> "ARMED: TURN ANY KNOB"
in PLAY, tap LFO, tap LFO, tap LFO, tap LFO, hold LFO, E5 -> "ELASTIC: A1 FIRST"
in PLAY, tap LFO, tap LFO, tap LFO, tap LFO, hold LFO, D5, F5 -> "TURN A KNOB FIRST"
in PLAY, tap LFO, tap LFO, tap LFO, tap LFO, hold LFO, D5, G5 -> "ELASTIC RESET"
in PLAY, tap LFO, tap LFO, tap LFO, tap LFO, hold LFO, D5, E5 -> "FREE" and "SPRINGS RUN ON: TURNS A"
in PLAY, tap LFO, tap LFO, tap LFO, tap LFO, tap LFO -> "COUPL" and "REFLCT" and "SEED"
in PLAY, tap LFO, tap LFO, tap LFO, tap LFO, tap LFO, turn K1 +5 -> "5%"
in PLAY, tap LFO, tap LFO, tap LFO, tap LFO, tap LFO, turn K2 +1 -> "71%"
in PLAY, tap LFO, tap LFO, tap LFO, tap LFO, tap LFO, turn K3 +1 -> "1"
in PLAY, tap LFO, tap LFO, tap LFO, tap LFO, tap LFO -> "SYNC"
in PLAY, tap LFO, tap LFO, tap LFO, tap LFO, tap LFO, turn K4 +2 -> "1/4"
in BUILD, tap LFO, turn SELECT +8, wait 2000 -> "COUPLE" and "SEED" and "SYNC"
in BUILD, tap LFO, turn SELECT +8, wait 2000, turn K4 +1 -> "1/8"
in BUILD, tap LFO, turn SELECT +8, wait 2000, turn K4 +3 -> "1/2"
in BUILD, tap LFO, turn SELECT +9, wait 2000 -> "PULL" and "RETURN" and "RANGE" and "BOUNCE" and "FREE"
in BUILD, tap LFO, turn SELECT +9, wait 2000, turn K4 +1 -> "1/2"
-->

## 7.5 PAIR: two tracks, one sound between them

<!-- manual:task "pair" "morph two tracks" "blend sounds" -->
<!-- manual:page LFO PAIR -->
<!-- manual:where-out: written by tools/manual.py update; never edit by hand -->
**Where:** PLAY·ALL ● · PLAY·LEAN ○ · BUILD ○ — in PLAY: tap [LFO], page 6 of 12
<!-- /manual:where-out -->
<!-- manual:page LFO PAIR SETUP -->
<!-- manual:where-out: written by tools/manual.py update; never edit by hand -->
**Where:** PLAY·ALL ○ · PLAY·LEAN ○ · BUILD ● — in BUILD: tap [LFO], turn SELECT +10 · applies to: this track
<!-- /manual:where-out -->

<!-- manual:covers page-pair 070b89a15179 -->

**For:** blending the sound of this track with a partner track and moving between the two.

PAIR SETUP switches it on:

| Knob | On the screen | What it does |
| --- | --- | --- |
| K1 | `WITH` | The partner track: `T2`, `T3`, `T4`. |
| K2 | `PAIR` | `ON` pairs the two tracks (`PAIR ON / K3 MORPH`). |
| K3 | `MORPH` | Where the sound is between the two, `0` to `100`: `ANALOG =T3 50%`. |
| K4 | `MOTION` | `ON`: the blend keeps the loudness even and the filter (DRONE: the tone) moves a little in the middle. |

**PAIR** in PLAY plays the pair (`PAIR T1+T3`: this track is A, the partner B):

| Knob or pad | On the screen | What it does |
| --- | --- | --- |
| K1 | `MORPH` | Moves the sound between A and B while you play. |
| D5 (hold [LFO]) | `A` | Jumps to A's sound. |
| E5 (hold [LFO]) | `MID` | Jumps to the middle. |
| F5 (hold [LFO]) | `B` | Jumps to B's sound. |
| G5 (hold [LFO]) | `MOVE` | MOTION on or off, as K4 on PAIR SETUP. |

Here `MORPH` runs from `0%` to `127%` (the middle is `64%`); PAIR SETUP shows the same place as `0` to `100`.
Without a pair the page says `NO PAIR` (`PAIR NOT ACTIVE`).

<!-- maintainer: owner question "PAIR MOTION and the pads" (2026-12-09). Checked with the pair switched on in BUILD and
     PLAY opened after it (long press HOME): PAIR T1+T3, the pad labels D5 A, E5 MID, F5 B, G5 MOVE (positions), D5 then
     K1 +1 = 1%, E5 then +1 = 65%, F5 then -1 = 126%. From the source, not checked on the emulator: G5 toggles MOTION
     (experiments/action-banks/action_control.c action_pair: !ep.motion), what MOTION does
     (experiments/engine-pair-morph/pair_motion.c: equal-power curve, a bell-shaped filter / DRONE TONE offset).
     Firmware finding, not fixed: PLAY's MORPH shows the raw 0..127 with a % sign. Sound: NOT RUN (owner). -->

<!-- manual:example
in PLAY, tap LFO, tap LFO, tap LFO, tap LFO, tap LFO, tap LFO -> "MORPH" and "NO PAIR" and "MID"
in PLAY, tap LFO, tap LFO, tap LFO, tap LFO, tap LFO, tap LFO, turn K1 +1 -> "PAIR NOT ACTIVE"
in PLAY, tap LFO, tap LFO, tap LFO, tap LFO, tap LFO, tap LFO, hold LFO, D5 -> "PAIR NOT ACTIVE"
in BUILD, tap LFO, turn SELECT +10, wait 2000 -> "WITH" and "PAIR" and "MORPH" and "MOTION" and "T3"
in BUILD, tap LFO, turn SELECT +10, wait 2000, turn K1 +1 -> "T4"
in BUILD, tap LFO, turn SELECT +10, wait 2000, turn K2 +1 -> "PAIR ON / K3 MORPH"
in BUILD, tap LFO, turn SELECT +10, turn K2 +1, wait 1500, turn K3 +1 -> "51"
in BUILD, tap LFO, turn SELECT +10, turn K2 +1, wait 1500, turn K4 +1 -> "ON"
in BUILD, tap LFO, turn SELECT +10, turn K2 +1, wait 1500, long press HOME, wait 500, turn K1 +1 -> "PAIR T1+T3" and "MID" and "MOVE"
in BUILD, tap LFO, turn SELECT +10, turn K2 +1, wait 1500, long press HOME, wait 500, hold LFO, D5, let go, turn K1 +1 -> "1%"
in BUILD, tap LFO, turn SELECT +10, turn K2 +1, wait 1500, long press HOME, wait 500, hold LFO, E5, let go, turn K1 +1 -> "65%"
in BUILD, tap LFO, turn SELECT +10, turn K2 +1, wait 1500, long press HOME, wait 500, hold LFO, F5, let go, turn K1 -1 -> "126%"
-->

## 7.6 LFO DEST, LFO SOURCE and LFO SYNC: the LFO in detail

<!-- manual:task "LFO wave" "LFO shape" "LFO sync" "LFO to tempo" "LFO fade in" "unipolar" -->
<!-- manual:page LFO LFO DEST -->
<!-- manual:where-out: written by tools/manual.py update; never edit by hand -->
**Where:** PLAY·ALL ● · PLAY·LEAN ● · BUILD ● — in PLAY: tap [LFO], page 7 of 12; in BUILD: tap [LFO] · applies to: this track
<!-- /manual:where-out -->
<!-- manual:page LFO LFO SOURCE -->
<!-- manual:where-out: written by tools/manual.py update; never edit by hand -->
**Where:** PLAY·ALL ● · PLAY·LEAN ● · BUILD ● — in PLAY: tap [LFO], page 8 of 12; in BUILD: tap [LFO], turn SELECT +1 (page `LFO`) · applies to: this track
<!-- /manual:where-out -->
<!-- manual:page LFO LFO SYNC -->
<!-- manual:where-out: written by tools/manual.py update; never edit by hand -->
**Where:** PLAY·ALL ● · PLAY·LEAN ● · BUILD ● — in PLAY: tap [LFO], page 9 of 12; in BUILD: tap [LFO], turn SELECT +2 · applies to: this track
<!-- /manual:where-out -->

<!-- manual:covers page-lfo-dest 32285547451c -->
<!-- manual:covers page-lfo f25a95bfa186 -->
<!-- manual:covers page-lfo-sync f348683bcb8d -->

**For:** the LFO's wave, its start and its tempo, and how much it moves.

**LFO DEST**: K1 `PIT`, K2 `FLT`, K3 `SHP` (the engine's shape), K4 `AMP`: how much the LFO moves each, in `%`.
In BUILD, [LFO] opens on LFO DEST, as PLAY opens on the LFO's amounts (LFO LIVE); turn SELECT +1 for the source (`LFO`), +2 for LFO SYNC.

**LFO SOURCE** (`LFO` in BUILD):

| Knob | On the screen | What it does |
| --- | --- | --- |
| K1 | `RATE` | Speed in `Hz` (when SYNC is `OFF`). |
| K2 | `WAVE` | `SIN`, `TRI`, `SAW`, `SQR`, `S&H` (random steps). |
| K3 | `PHS` | Where in its wave the LFO starts. |
| K4 | `FADE` | How long the LFO takes to fade in (`FADE IN: NEW PHRASE`). |

**LFO SYNC**:

| Knob | On the screen | What it does |
| --- | --- | --- |
| K1 | `SYNC` | `OFF`: free in Hz. Else to the tempo: `4BAR`, `2BAR`, `1/1` … `1/32`. |
| K2 | `TRIG` | `NOTE`: restarts with each note. `FREE`: runs on. |
| K3 | `POL` | `BI`: up and down. `UNI`: only up. |

<!-- manual:example
in BUILD, tap LFO, wait 2000 -> "PIT" and "FLT" and "SHP" and "AMP"
in BUILD, tap LFO, wait 2000, turn K1 -1 -> "-1%"
in BUILD, tap LFO, turn SELECT +1, wait 2000 -> "RATE" and "WAVE" and "PHS" and "FADE" and "SIN"
in BUILD, tap LFO, turn SELECT +1, wait 2000, turn K2 +2 -> "SAW"
in BUILD, tap LFO, turn SELECT +1, wait 2000, turn K2 +4 -> "S&H"
in BUILD, tap LFO, turn SELECT +1, wait 2000, turn K4 +1 -> "FADE IN: NEW PHRASE"
in PLAY, tap LFO, tap LFO, tap LFO, tap LFO, tap LFO, tap LFO, tap LFO, tap LFO -> "RATE" and "WAVE" and "LFO SOURCE"
in BUILD, tap LFO, turn SELECT +2, wait 2000 -> "SYNC" and "TRIG" and "POL" and "OFF" and "NOTE" and "BI"
in BUILD, tap LFO, turn SELECT +2, wait 2000, turn K1 +1 -> "4BAR"
in BUILD, tap LFO, turn SELECT +2, wait 2000, turn K1 +8 -> "1/16"
in BUILD, tap LFO, turn SELECT +2, wait 2000, turn K2 +1 -> "FREE"
in BUILD, tap LFO, turn SELECT +2, wait 2000, turn K3 +1 -> "UNI"
-->

## 7.7 LFO2 and LFO2 SYNC: a second LFO for the MOD matrix

<!-- manual:task "second LFO" "LFO 2" -->
<!-- manual:page LFO LFO2 -->
<!-- manual:where-out: written by tools/manual.py update; never edit by hand -->
**Where:** PLAY·ALL ● · PLAY·LEAN ○ · BUILD ● — in PLAY: tap [LFO], page 10 of 12; in BUILD: tap [LFO], turn SELECT +3 · applies to: this track
<!-- /manual:where-out -->
<!-- manual:page LFO LFO2 SYNC -->
<!-- manual:where-out: written by tools/manual.py update; never edit by hand -->
**Where:** PLAY·ALL ● · PLAY·LEAN ○ · BUILD ● — in PLAY: tap [LFO], page 11 of 12; in BUILD: tap [LFO], turn SELECT +4 · applies to: this track
<!-- /manual:where-out -->

<!-- manual:covers page-lfo2 bdbb90a477dc -->
<!-- manual:covers page-lfo2-sync 7a66c998d8e6 -->

**For:** a second LFO, slow by default, that moves only what MOD (7.8) sends it to (`MATRIX SOURCE`).

The knobs are those of LFO SOURCE (`RATE` from `.05Hz`, `WAVE`, `PHS`, `FADE`) and LFO SYNC (`SYNC`, `TRIG`, `POL`).

<!-- manual:example
in BUILD, tap LFO, turn SELECT +3, wait 2000 -> "MATRIX SOURCE" and "RATE" and "WAVE" and "SIN"
in BUILD, tap LFO, turn SELECT +3, wait 2000, turn K1 +1 -> ".05Hz"
in BUILD, tap LFO, turn SELECT +4, wait 2000 -> "MATRIX SOURCE" and "SYNC" and "TRIG" and "POL"
in BUILD, tap LFO, turn SELECT +4, wait 2000, turn K1 +5 -> "1/4"
-->

## 7.8 MOD: the modulation matrix

<!-- manual:task "modulation matrix" "mod matrix" "velocity to" "mod wheel" "aftertouch" -->
<!-- manual:page LFO MOD -->
<!-- manual:where-out: written by tools/manual.py update; never edit by hand -->
**Where:** PLAY·ALL ● · PLAY·LEAN ○ · BUILD ● — in PLAY: tap [LFO], page 12 of 12; in BUILD: tap [LFO], turn SELECT +5 · applies to: this track
<!-- /manual:where-out -->

<!-- manual:covers page-mod 4f08be3874be -->

**For:** any source moving any destination, in four slots.

| Knob | On the screen | What it does |
| --- | --- | --- |
| K1 | `SLOT` | Which of the four slots (`1` to `4`) you set. |
| K2 | `SRCE` | The source: `LFO1`, `S&H`, `SLEW`, `LFO2`, `S&H2`, `SLEW2`, `ENV`, `VEL`, `KEY` and more. |
| K3 | `DEST` | What it moves: `PITCH`, `CUT`, `SHP`, `AMP`, `PAN` … |
| K4 | `AMNT` | How much, `+` or `-`, in `%`. |

A slot without a source says `NO SOURCE`; with a source and no destination, `NO DEST`.

<!-- manual:example
in BUILD, tap LFO, turn SELECT +5, wait 2000 -> "SLOT" and "SRCE" and "DEST" and "AMNT" and "NO SOURCE"
in BUILD, tap LFO, turn SELECT +5, wait 2000, turn K2 +1 -> "LFO1" and "NO DEST"
in BUILD, tap LFO, turn SELECT +5, wait 2000, turn K2 +7 -> "ENV"
in BUILD, tap LFO, turn SELECT +5, wait 2000, turn K3 +1 -> "PITCH"
in BUILD, tap LFO, turn SELECT +5, wait 2000, turn K3 +5 -> "PAN"
in BUILD, tap LFO, turn SELECT +5, wait 2000, turn K4 -1 -> "-1%"
in PLAY, tap LFO, tap LFO, tap LFO, tap LFO, tap LFO, tap LFO, tap LFO, tap LFO, tap LFO, tap LFO, tap LFO, tap LFO -> "SLOT" and "SRCE" and "NO SOURCE"
-->

<!-- manual:screens -->
<!--
For the maintainers, not the reader: the screens of this chapter (screen reference docs/manual/screens/).
- MOVE (screens/play-move.md): PLAY area MOVE.
- LFO (screens/page-lfo.md): BUILD page in the LFO family.
- LFO SYNC (screens/page-lfo-sync.md): BUILD page in the LFO family.
- LFO2 (screens/page-lfo2.md): BUILD page in the LFO family.
- LFO2 SYNC (screens/page-lfo2-sync.md): BUILD page in the LFO family.
- LFO DEST (screens/page-lfo-dest.md): BUILD page in the LFO family.
- MOD (screens/page-mod.md): BUILD page in the LFO family.
- RANDOM (screens/page-random.md): BUILD page in the LFO family.
- JOURNEY (screens/page-journey.md): BUILD page in the LFO family.
- SPRING (screens/page-spring.md): BUILD page in the LFO family.
- SPRINGS (screens/page-springs.md): BUILD page in the LFO family.
- PAIR (screens/page-pair.md): BUILD page in the LFO family.
-->
<!-- /manual:screens -->
