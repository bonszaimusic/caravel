<!-- SPDX-License-Identifier: GPL-3.0-only -->
<!-- Copyright (C) 2026 bonszaimusic -->
# 9 GLO: mix and tempo

<!-- manual:toc -->
**Contents**

- [9.1 LEVEL and TEMPO: the mix in PLAY](#91-level-and-tempo-the-mix-in-play)
- [9.2 MIXER: level, pan and reverb per track](#92-mixer-level-pan-and-reverb-per-track)
- [9.3 CLOCK: tempo, swing and the clock source](#93-clock-tempo-swing-and-the-clock-source)
- [9.4 GLOBAL SET: mute, solo, fill and tempo](#94-global-set-mute-solo-fill-and-tempo)
<!-- /manual:toc -->

<!-- manual:summary -->
The MIX area of PLAY, the mix and tempo pages of BUILD and GLOBAL SET: mute, solo, fill and tap tempo.
<!-- /manual:summary -->

<!-- manual:part play -->

## 9.1 LEVEL and TEMPO: the mix in PLAY

<!-- manual:task "volume" "track level" "loudness" -->
<!-- manual:page GLO LEVEL -->
<!-- manual:where-out: written by tools/manual.py update; never edit by hand -->
**Where:** PLAY·ALL ● · PLAY·LEAN ● · BUILD ○ — in PLAY: tap [GLO], page 1 of 4
<!-- /manual:where-out -->

<!-- manual:covers play-mix ef2035768fe5 -->

**For:** the loudness of the four tracks while you play.

| Knob | On the screen | What it does |
| --- | --- | --- |
| K1 to K4 | `T1` to `T4` | The level of track 1 to 4, in dB (`-3.5 dB`). |

Hold [LFO] while you turn and the change lasts only as long as [LFO] is held: when you let go, every knob turned meanwhile
goes back (`BACK`). That way you can drop one or more tracks out for a moment, or push one. The same holds on the TEMPO
page. [LFO] held shows no pads on GLO: D5 to G5 go on playing notes, and letting go of [LFO] opens no other page.

<!-- manual:example
in PLAY, tap GLO -> "MIX" and "T1" and "T4" and "LEVEL" and "TEMPO"
in PLAY, tap GLO, turn K1 +1 -> "-3.5 dB"
in PLAY, tap GLO, turn K4 -1 -> "-4.5 dB"
in PLAY, tap GLO, hold LFO, turn K1 -1 -> "-4.5 dB"
in PLAY, tap GLO, hold LFO, turn K1 -1, turn K2 -1, let go -> "BACK" and "MIX"
-->

<!-- manual:task "tempo" "BPM" "swing" "shuffle" -->
<!-- manual:page GLO TEMPO -->
<!-- manual:where-out: written by tools/manual.py update; never edit by hand -->
**Where:** PLAY·ALL ● · PLAY·LEAN ● · BUILD ○ — in PLAY: tap [GLO], page 2 of 4
<!-- /manual:where-out -->

**For:** the tempo and the swing of all tracks.

| Knob | On the screen | What it does |
| --- | --- | --- |
| K1 | `BPM` | The tempo (`121 BPM`). |
| K2 | `SWG` | Swing: every second sixteenth later, in `%`. |

<!-- manual:example
in PLAY, tap GLO, tap GLO -> "BPM" and "SWG" and "120"
in PLAY, tap GLO, tap GLO, turn K1 +1 -> "121 BPM"
in PLAY, tap GLO, tap GLO, turn K2 +5 -> "5 %"
-->

<!-- manual:part build -->

## 9.2 MIXER: level, pan and reverb per track

<!-- manual:task "pan" "panorama" "reverb amount" "mute a track" -->
<!-- manual:page GLO MIXER -->
<!-- manual:where-out: written by tools/manual.py update; never edit by hand -->
**Where:** PLAY·ALL ● · PLAY·LEAN ○ · BUILD ● — in PLAY: tap [GLO], page 3 of 4; in BUILD: tap [GLO]
<!-- /manual:where-out -->

<!-- manual:covers page-mixer 946781427b5a -->

**For:** setting one track's place in the mix; the list shows all four tracks.

| Knob | On the screen | What it does |
| --- | --- | --- |
| K1 | `LEVEL` | Loudness of the selected track, in dB. |
| K2 | `PAN` | Left (`-`) or right (`+`). |
| K3 | `REV` | How much of the track goes into the reverb. |
| K4 | `OFF` / `ON` | Mutes the track: the list says `MUTED`. |

Turn ALGO to select another track (T1 to T4).

<!-- manual:example
in BUILD, tap GLO, wait 2000 -> "MIXER" and "LEVEL" and "PAN" and "REV"
in BUILD, tap GLO, turn K1 +1 -> "-3.5"
in BUILD, tap GLO, turn K2 -1 -> "-1"
in BUILD, tap GLO, turn K3 +1 -> "13"
in BUILD, tap GLO, turn K4 +1 -> "MUTED" and "ON"
in BUILD, tap GLO, turn ALGO +1, wait 2000, turn K1 +1 -> "T2" and "-3.5"
in PLAY, tap GLO, tap GLO, tap GLO -> "LEVEL" and "PAN" and "REV"
-->

## 9.3 CLOCK: tempo, swing and the clock source

<!-- manual:task "external clock" "sync" "MIDI clock" "USB clock" -->
<!-- manual:page GLO CLOCK -->
<!-- manual:where-out: written by tools/manual.py update; never edit by hand -->
**Where:** PLAY·ALL ● · PLAY·LEAN ○ · BUILD ● — in PLAY: tap [GLO], page 4 of 4; in BUILD: tap [GLO], turn SELECT +1 · applies to: all tracks
<!-- /manual:where-out -->

<!-- manual:covers page-clock 58819d4ee35f -->

**For:** the tempo and where the clock comes from.

| Knob | On the screen | What it does |
| --- | --- | --- |
| K1 | `BPM` | The tempo. |
| K2 | `SWG` | Swing, in `%`. |
| K3 | `CLK` | The clock: `INT` (Caravel's own), `USB` or `TRS` (from outside). |

<!-- manual:example
in BUILD, tap GLO, turn SELECT +1, wait 2000 -> "BPM" and "SWG" and "CLK" and "INT"
in BUILD, tap GLO, turn SELECT +1, turn K1 +5 -> "125 BPM"
in BUILD, tap GLO, turn SELECT +1, turn K3 +1 -> "USB"
in BUILD, tap GLO, turn SELECT +1, turn K3 +2 -> "TRS"
in PLAY, tap GLO, tap GLO, tap GLO, tap GLO -> "BPM" and "CLK" and "INT"
-->

## 9.4 GLOBAL SET: mute, solo, fill and tempo

<!-- manual:task "mute a track" "solo a track" "tap tempo" "tempo" "fill" "MIDI learn" -->
<!-- manual:page GLO GLOBAL SET -->
<!-- manual:where-out: written by tools/manual.py update; never edit by hand -->
**Where:** PLAY·ALL ○ · PLAY·LEAN ○ · BUILD ● — in BUILD: hold [GLO]
<!-- /manual:where-out -->

<!-- manual:covers glo-set b10c9a13cdef -->

Hold [GLO] in BUILD. The keys mute and solo the tracks, KNOB 1 to 4 set the four tracks' levels, and the middle shows
the tempo and whether the music plays.

<!-- manual:figure glo-set
in BUILD, hold GLO
T1@2 | KNOB 1 to 4: the level of track 1 to 4.
120 | The tempo, in BPM.
STOPPED | Whether the music plays.
SOLO 1 | F3 to B3: solo track 1 to 4 while held.
ALL | C4: unmute all tracks.
LEARN | D4: MIDI LEARN on or off.
FILL | E4: FILL while held.
TAP | F4: tap the tempo.
MUTE 1 | F#3, G#3, A#3, C#4: mute or unmute track 1 to 4.
RESTART | The footer: [PLAY] restarts, [OCT+] resets to the bar.
-->

<!-- manual:figure-out glo-set: written by tools/manual.py update; never edit by hand -->
![The screen, with numbered marks](img/fig-glo-set.svg)

| | On the screen | What it is |
| --- | --- | --- |
| **1** | `T1` | KNOB 1 to 4: the level of track 1 to 4. |
| **2** | `120` | The tempo, in BPM. |
| **3** | `STOPPED` | Whether the music plays. |
| **4** | `SOLO 1` | F3 to B3: solo track 1 to 4 while held. |
| **5** | `ALL` | C4: unmute all tracks. |
| **6** | `LEARN` | D4: MIDI LEARN on or off. |
| **7** | `FILL` | E4: FILL while held. |
| **8** | `TAP` | F4: tap the tempo. |
| **9** | `MUTE 1` | F#3, G#3, A#3, C#4: mute or unmute track 1 to 4. |
| **10** | `RESTART` | The footer: [PLAY] restarts, [OCT+] resets to the bar. |
<!-- /manual:figure-out -->

| Key or button | Pad | What it does |
| --- | --- | --- |
| F#3 G#3 A#3 C#4 | `MUTE 1` to `MUTE 4` | Mutes the track; press again to unmute. The pad lights, and the track's name is struck through. |
| F3 G3 A3 B3 | `SOLO 1` to `SOLO 4` | Only that track plays, while you hold the key. |
| C4 | `ALL` | Unmutes all tracks. |
| D4 | `LEARN` | MIDI LEARN on and off (`MIDI LEARN ON`). See chapter [20 Connectivity](20-connectivity.md). |
| E4 | `FILL` | While held, steps set to play only in a fill play (and steps set to skip in a fill do not). |
| F4 | `TAP` | Tap it in time, four times or more: the tempo follows. With an external clock the pad says `SYNC`. |
| KNOB 1 to 4 | `T1` to `T4` | The level of each track. |
| [PLAY] | `RESTART` | Starts from the beginning. |
| [OCT+] | `RESET` | Every track to its first step at the next bar: `BAR RESET`. |
| [OCT-] | | Puts back what you changed since you opened GLOBAL SET: `MIX PUT BACK`. |

<!-- manual:gallery glo-states
mute | in BUILD, hold GLO, F#3 | F#3 pressed: `MUTE 1` lit, T1 struck through.
tempo | in BUILD, hold GLO, F4, F4, F4, F4 | F4 tapped four times: the tempo follows.
-->

<!-- manual:gallery-out glo-states: written by tools/manual.py update; never edit by hand -->
| | | |
| --- | --- | --- |
| ![mute](img/gal-glo-states-mute.png)<br>**mute**: F#3 pressed: `MUTE 1` lit, T1 struck through. | ![tempo](img/gal-glo-states-tempo.png)<br>**tempo**: F4 tapped four times: the tempo follows. |  |
<!-- /manual:gallery-out -->

In PLAY, hold [GLO] instead shows the MIX area (9.1).

<!-- manual:example
in BUILD, hold GLO -> header "GLOBAL SET" and "SOLO 1" and "MUTE 4" and "TAP" and "STOPPED"
in BUILD, hold GLO, turn K1 +4 -> "-2.0 dB"
in BUILD, hold GLO, tap PLAY -> "PLAYING"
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
