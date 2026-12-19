<!-- SPDX-License-Identifier: GPL-3.0-only -->
<!-- Copyright (C) 2026 bonszaimusic -->
# 10 ARP: arpeggiator

<!-- manual:toc -->
**Contents**

- [10.1 ARP: turn the arpeggiator on](#101-arp-turn-the-arpeggiator-on)
- [10.2 MORE and ARP 2: swing, chance, hold and order](#102-more-and-arp-2-swing-chance-hold-and-order)
<!-- /manual:toc -->

<!-- manual:summary -->
The ARP area of PLAY and the arpeggiator pages.
<!-- /manual:summary -->

<!-- manual:part play -->

## 10.1 ARP: turn the arpeggiator on

<!-- manual:task "arpeggio" "arpeggiator" "broken chord" "rate" "octave range" -->
<!-- manual:page ARP ARP -->
<!-- manual:where-out: written by tools/manual.py update; never edit by hand -->
**Where:** PLAY·ALL ● · PLAY·LEAN ● · BUILD ● — in PLAY: tap [ARP], page 1 of 3; in BUILD: tap [ARP] · applies to: this track
<!-- /manual:where-out -->

<!-- manual:covers play-arp 8024e3c7919f -->
<!-- manual:covers page-arp 9267124cd36e -->

**For:** playing the held notes one after the other, in time.

| Knob | On the screen | What it does |
| --- | --- | --- |
| K1 | `MODE` | `OFF`, or the order: `UP`, `DN`, `UPDN`, `RND`, `ORD`, `REPEA`, `DNUP`, `UP+8`, `CONV`, `DIVG`, `PINKY`, `THUMB`. |
| K2 | `RATE` | How fast, in note values: `1/2` to `1/32`, triplets as `8T`, `16T`. |
| K3 | `OCT` | Over how many octaves: `1` to `4`. |
| K4 | `GATE` | How long each note sounds, in `%` of its step. |

Recording with the ARP on (LIVE REC, [11.10](11-seq.md#1110-record-into-the-sequence)) writes the notes the ARP plays,
each into a step of its own, one step long. A note with another right after it cannot get longer on the STEP page: KNOB 3
then names the step in the way (`STEP 6 HAS A NOTE`). Clear that step first ([11.5](11-seq.md#115-remove-a-note-from-a-step)).

As on GLO, a turn with [LFO] held lasts only until you let go of [LFO]: the value goes back (`BACK`), on every ARP page of
PLAY. D5 to G5 go on playing notes while [LFO] is held.

<!-- maintainer: REPEA is drawn cut short (the probe reports "REPEA"); what each order sounds like is NOT RUN (owner). -->

<!-- manual:example
in PLAY, tap ARP -> "ARP" and "MODE" and "RATE" and "OCT" and "GATE" and "OFF" and "1/16"
in PLAY, tap ARP, turn K1 +1 -> "UP"
in PLAY, tap ARP, turn K1 +3 -> "UPDN"
in PLAY, tap ARP, turn K1 +12 -> "THUMB"
in PLAY, tap ARP, turn K2 -1 -> "8T"
in PLAY, tap ARP, turn K2 -4 -> "1/2"
in PLAY, tap ARP, turn K2 +2 -> "1/32"
in PLAY, tap ARP, turn K3 +3 -> "4"
in PLAY, tap ARP, turn K4 +1 -> "51 %"
in PLAY, tap ARP, hold LFO, turn K2 +1, let go -> "BACK" and "1/16"
in BUILD, tap ARP, wait 2000 -> "MODE" and "RATE" and "OCT" and "GATE"
-->

## 10.2 MORE and ARP 2: swing, chance, hold and order

<!-- manual:task "latch" "hold notes" "arp swing" "probability" -->
<!-- manual:page ARP MORE -->
<!-- manual:where-out: written by tools/manual.py update; never edit by hand -->
**Where:** PLAY·ALL ● · PLAY·LEAN ● · BUILD ○ — in PLAY: tap [ARP], page 2 of 3
<!-- /manual:where-out -->
<!-- manual:page ARP ARP 2 -->
<!-- manual:where-out: written by tools/manual.py update; never edit by hand -->
**Where:** PLAY·ALL ● · PLAY·LEAN ○ · BUILD ● — in PLAY: tap [ARP], page 3 of 3; in BUILD: tap [ARP], turn SELECT +1 · applies to: this track
<!-- /manual:where-out -->

<!-- manual:covers page-arp-2 25ae2397b520 -->

**For:** making the arpeggio swing, skip notes, keep playing after you let go, or follow the order you played.

| Knob | On the screen | What it does |
| --- | --- | --- |
| K1 | `SWG` | Swing of the arpeggio, in `%`. |
| K2 | `PROB` | Chance that each note plays, in `%`. |
| K3 | `HOLD` | `ON`: the arpeggio keeps playing after you let go of the keys. |
| K4 | `ORD` | `NOTE`: by pitch. `PLAY`: in the order you pressed the keys. Only on ARP 2. |

<!-- manual:example
in PLAY, tap ARP, tap ARP -> "SWG" and "PROB" and "HOLD"
in PLAY, tap ARP, tap ARP, turn K1 +5 -> "5 %"
in PLAY, tap ARP, tap ARP, turn K2 -1 -> "99 %"
in PLAY, tap ARP, tap ARP, turn K3 +1 -> "ON"
in PLAY, tap ARP, tap ARP, tap ARP -> "SWG" and "ORD" and "NOTE"
in BUILD, tap ARP, turn SELECT +1, wait 2000 -> "SWG" and "PROB" and "HOLD" and "ORD"
in BUILD, tap ARP, turn SELECT +1, turn K4 +1 -> "PLAY"
-->

<!-- manual:screens -->
<!--
For the maintainers, not the reader: the screens of this chapter (screen reference docs/manual/screens/).
- ARP (screens/play-arp.md): PLAY area ARP.
- ARP (screens/page-arp.md): BUILD page in the ARP family.
- ARP 2 (screens/page-arp-2.md): BUILD page in the ARP family.
-->
<!-- /manual:screens -->
