<!-- SPDX-License-Identifier: GPL-3.0-only -->
<!-- Copyright (C) 2026 bonszaimusic -->
# 9 GLO: mix and tempo

<!-- manual:toc -->
**Contents**

- [9.1 CLOCK: tempo, swing and the clock source](#91-clock-tempo-swing-and-the-clock-source)
- [9.2 LEVEL: the mix in PLAY](#92-level-the-mix-in-play)
- [9.3 MIXER: level, pan and reverb per track](#93-mixer-level-pan-and-reverb-per-track)
- [9.4 GLO SET: mute, solo, fill and tempo](#94-glo-set-mute-solo-fill-and-tempo)
<!-- /manual:toc -->

<!-- manual:summary -->
The MIX area of PLAY, the mix and tempo pages of BUILD and GLO SET: mute, solo, fill and tap tempo.
<!-- /manual:summary -->

<!-- manual:part play -->

## 9.1 CLOCK: tempo, swing and the clock source

<!-- manual:task "tempo" "BPM" "swing" "shuffle" "external clock" "sync" "MIDI clock" "USB clock" -->
<!-- manual:page GLO CLOCK -->
<!-- manual:where-out: written by tools/manual.py update; never edit by hand -->
**Where:** PLAY·ALL ● · PLAY·LEAN ● · BUILD ● — in PLAY: tap [GLO], page 1 of 3; in BUILD: tap [GLO] · applies to: all tracks
<!-- /manual:where-out -->

<!-- manual:covers page-clock c7e16f96eca7 -->

**For:** the tempo, the swing and where the clock comes from, for all tracks.

[GLO] opens CLOCK first, in PLAY and in BUILD alike. Tap [GLO] again for the next page: in PLAY LEVEL, in BUILD
MIXER (or turn SELECT), as every button turns to its next page. In BUILD the free K4 place of a GLO page says `MENU` and
`GLO x2`: a quick double tap of [GLO] opens the MENU (the display's colours, MIDI channels and the other settings, chapter 21).

| Knob | On the screen | What it does |
| --- | --- | --- |
| K1 | `BPM` | The tempo (`121 BPM`). |
| K2 | `SWG` | Swing: every second sixteenth later, in `%`. |
| K3 | `CLK` | The clock: `INT` (Caravel's own), `USB` or `TRS` (from outside). |

<!-- manual:example
in BUILD, tap GLO -> "MENU" and "GLO x2"
in PLAY, tap GLO -> "MIX" and "BPM" and "SWG" and "CLK" and "INT" and "CLOCK"
in PLAY, tap GLO, turn K1 +1 -> "121 BPM"
in PLAY, tap GLO, turn K2 +5 -> "5 %"
in PLAY, tap GLO, turn K3 +1 -> "USB"
in BUILD, tap GLO, wait 2000 -> "BPM" and "SWG" and "CLK" and "INT"
in BUILD, tap GLO, turn K1 +5 -> "125 BPM"
in BUILD, tap GLO, turn K3 +1 -> "USB"
in BUILD, tap GLO, turn K3 +2 -> "TRS"
-->

## 9.2 LEVEL: the mix in PLAY

<!-- manual:task "volume" "track level" "loudness" -->
<!-- manual:page GLO LEVEL -->
<!-- manual:where-out: written by tools/manual.py update; never edit by hand -->
**Where:** PLAY·ALL ● · PLAY·LEAN ● · BUILD ○ — in PLAY: tap [GLO], page 2 of 3
<!-- /manual:where-out -->

<!-- manual:covers play-mix 4ed106ed7fd3 -->

**For:** the loudness of the four tracks while you play.

| Knob | On the screen | What it does |
| --- | --- | --- |
| K1 to K4 | `T1` to `T4` | The level of track 1 to 4, in dB (`-3.5 dB`). |

Hold [LFO] while you turn and the change lasts only as long as [LFO] is held: when you let go, every knob turned meanwhile
goes back (`BACK`). That way you can drop one or more tracks out for a moment, or push one. [LFO] held shows no pads on
GLO: D5 to G5 go on playing notes, and letting go of [LFO] opens no other page.

<!-- manual:example
in PLAY, tap GLO, tap GLO -> "MIX" and "T1" and "T4" and "LEVEL" and "CLOCK"
in PLAY, tap GLO, tap GLO, turn K1 +1 -> "-3.5 dB"
in PLAY, tap GLO, tap GLO, turn K4 -1 -> "-4.5 dB"
in PLAY, tap GLO, tap GLO, hold LFO, turn K1 -1 -> "-4.5 dB"
in PLAY, tap GLO, tap GLO, hold LFO, turn K1 -1, turn K2 -1, let go -> "BACK" and "MIX"
-->

<!-- manual:part build -->

## 9.3 MIXER: level, pan and reverb per track

<!-- manual:task "pan" "panorama" "reverb amount" "mute a track" -->
<!-- manual:page GLO MIXER -->
<!-- manual:where-out: written by tools/manual.py update; never edit by hand -->
**Where:** PLAY·ALL ● · PLAY·LEAN ○ · BUILD ● — in PLAY: tap [GLO], page 3 of 3; in BUILD: tap [GLO], turn SELECT +1
<!-- /manual:where-out -->

<!-- manual:covers page-mixer 503a952c1daa -->

**For:** setting one track's place in the mix; the list shows all four tracks. Its free K4 place says `MENU` `GLO x2` (9.1).

| Knob | On the screen | What it does |
| --- | --- | --- |
| K1 | `LEVEL` | Loudness of the selected track, in dB. |
| K2 | `PAN` | Left (`-`) or right (`+`). |
| K3 | `REV` | How much of the track goes into the reverb. |
| K4 | `OFF` / `ON` | Mutes the track: the list says `MUTED`. |

Turn ALGO to select another track (T1 to T4).

<!-- manual:example
in BUILD, tap GLO, turn SELECT +1, wait 2000 -> "MIXER" and "LEVEL" and "PAN" and "REV"
in BUILD, tap GLO, turn SELECT +1, turn K1 +1 -> "-3.5"
in BUILD, tap GLO, turn SELECT +1, turn K2 -1 -> "-1"
in BUILD, tap GLO, turn SELECT +1, turn K3 +1 -> "13"
in BUILD, tap GLO, turn SELECT +1, turn K4 +1 -> "MUTED" and "ON"
in BUILD, tap GLO, turn SELECT +1, turn ALGO +1, wait 2000, turn K1 +1 -> "T2" and "-3.5"
in BUILD, tap GLO, wait 800, tap GLO -> "LEVEL" and "PAN" and "REV"
in PLAY, tap GLO, tap GLO, tap GLO -> "LEVEL" and "PAN" and "REV"
-->

## 9.4 GLO SET: mute, solo, fill and tempo

<!-- manual:task "mute a track" "solo a track" "tap tempo" "tempo" "fill" "MIDI learn" -->
<!-- manual:page GLO GLO SET -->
<!-- manual:where-out: written by tools/manual.py update; never edit by hand -->
**Where:** PLAY·ALL ○ · PLAY·LEAN ○ · BUILD ● — in BUILD: hold [GLO]
<!-- /manual:where-out -->

<!-- manual:covers glo-set fac8f69f81b3 -->

Hold [GLO], in PLAY or in BUILD: the same screen. KNOB 1 to 4 set the four tracks' levels; the pads below are the keys,
laid out as the keyboard: the black keys' row on top, the white keys under it from left to right. Every pad names its key
and lights while you hold that key. In BUILD the header shows the track (`T1`) with the `ALGO` keycap, the knob that selects the track (2.4).

<!-- manual:figure glo-set
in BUILD, hold GLO
T1@2 | KNOB 1 to 4: the level of track 1 to 4.
F#3 | The black keys' row: the key's name over what it does.
MUTE | F#3, G#3, A#3, C#4: mute or unmute track 1 to 4 (the column is the track, as the levels above).
SOLO | F3 to B3: solo track 1 to 4 while held.
ALL ON | C4: unmute all tracks.
LEARN | D4: MIDI LEARN on or off.
FILL | E4: FILL while held.
TAP | F4: tap the tempo; the number over it is the tempo in BPM.
RESTART | The footer: [PLAY] restarts, [OCT+] takes every track to step 1 at the next bar.
-->

<!-- manual:figure-out glo-set: written by tools/manual.py update; never edit by hand -->
![The screen, with numbered marks](img/fig-glo-set.svg)

| | On the screen | What it is |
| --- | --- | --- |
| **1** | `T1` | KNOB 1 to 4: the level of track 1 to 4. |
| **2** | `F#3` | The black keys' row: the key's name over what it does. |
| **3** | `MUTE` | F#3, G#3, A#3, C#4: mute or unmute track 1 to 4 (the column is the track, as the levels above). |
| **4** | `SOLO` | F3 to B3: solo track 1 to 4 while held. |
| **5** | `ALL ON` | C4: unmute all tracks. |
| **6** | `LEARN` | D4: MIDI LEARN on or off. |
| **7** | `FILL` | E4: FILL while held. |
| **8** | `TAP` | F4: tap the tempo; the number over it is the tempo in BPM. |
| **9** | `RESTART` | The footer: [PLAY] restarts, [OCT+] takes every track to step 1 at the next bar. |
<!-- /manual:figure-out -->

| Key or button | Pad | What it does |
| --- | --- | --- |
| F#3 G#3 A#3 C#4 | `MUTE`, tracks 1 to 4 from the left | Mutes the track; press again to unmute. The pad stays lit, and the track's name is struck through. |
| F3 G3 A3 B3 | `SOLO`, tracks 1 to 4 from the left | Only that track plays, while you hold the key. |
| C4 | `ALL ON` | Unmutes all tracks: every track sounds again. |
| D4 | `LEARN` | MIDI LEARN on and off (`MIDI LEARN ON`). See chapter [20 Connectivity](20-connectivity.md). |
| E4 | `FILL` | While held, steps set to play only in a fill play (and steps set to skip in a fill do not). |
| F4 | `TAP` | Tap it in time, four times or more: the tempo follows. With an external clock the pad says `SYNC`. |
| KNOB 1 to 4 | `T1` to `T4` | The level of each track. |
| [PLAY] | `RESTART` | Starts from the beginning. |
| [OCT+] | `NEXT BAR` | Every track to its first step at the next bar: `BAR RESET`. |
| [OCT-] | | Puts back what you changed since you opened GLO SET: `MIX PUT BACK`. |

<!-- manual:gallery glo-states
mute | in BUILD, hold GLO, F#3 | F#3 pressed: the first `MUTE` lit, T1 struck through.
tempo | in BUILD, hold GLO, F4, F4, F4, F4 | F4 tapped four times: the tempo follows.
-->

<!-- manual:gallery-out glo-states: written by tools/manual.py update; never edit by hand -->
| | | |
| --- | --- | --- |
| ![mute](img/gal-glo-states-mute.png)<br>**mute**: F#3 pressed: the first `MUTE` lit, T1 struck through. | ![tempo](img/gal-glo-states-tempo.png)<br>**tempo**: F4 tapped four times: the tempo follows. |  |
<!-- /manual:gallery-out -->

In PLAY the footer names the same two buttons (`PLAY RESTART  OCT+ NEXT BAR`) and how to leave (`RELEASE KEY: PLAY`); [OCT+] and [OCT-] do the same as in BUILD.

<!-- manual:example
in BUILD, hold GLO -> header "GLO SET" and "SOLO" and "MUTE" and "TAP" and "F#3" and "C4"
in PLAY, hold GLO -> header "GLO SET" and "SOLO" and "MUTE" and "TAP" and "F#3" and "C4"
in PLAY, hold GLO -> "PLAY RESTART  OCT+ NEXT BAR"
in BUILD, hold GLO -> "NEXT BAR"
in BUILD, hold GLO, turn K1 +4 -> "-2.0"
in PLAY, hold GLO, tap OCT+ -> "BAR RESET"
in BUILD, hold GLO, F4, F4, F4, F4 -> "200"
in BUILD, hold GLO, D4 -> "MIDI LEARN ON"
in BUILD, hold GLO, tap OCT+ -> "BAR RESET"
in BUILD, hold GLO, turn K1 +4, tap OCT- -> "MIX PUT BACK"
in BUILD, tap GLO -> "HOLD [GLO] QUICK"
-->

<!-- manual:screens -->
<!--
For the maintainers, not the reader: the screens of this chapter (screen reference docs/manual/screens/).
- GLO SET (screens/glo-set.md): Quick layer: hold GLO.
- MIX (screens/play-mix.md): PLAY area MIX.
- MIXER (screens/page-mixer.md): BUILD page in the GLO family.
- CLOCK (screens/page-clock.md): BUILD page in the GLO family.
-->
<!-- /manual:screens -->
