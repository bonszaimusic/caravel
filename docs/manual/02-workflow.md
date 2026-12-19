<!-- SPDX-License-Identifier: GPL-3.0-only -->
<!-- Copyright (C) 2026 bonszaimusic -->
# 2 Workflow

<!-- manual:toc -->
**Contents**

- [2.1 Two levels](#21-two-levels)
- [2.2 PLAY](#22-play)
- [2.3 BUILD and the HOME page](#23-build-and-the-home-page)
- [2.4 Quick layers: hold a button](#24-quick-layers-hold-a-button)
- [2.5 One button, two ways in](#25-one-button-two-ways-in)
- [2.6 Page sets: what PLAY shows](#26-page-sets-what-play-shows)
- [2.7 What a setting applies to](#27-what-a-setting-applies-to)
- [2.8 Where each page is](#28-where-each-page-is)
<!-- /manual:toc -->

<!-- manual:summary -->
The two levels of Caravel: PLAY to perform, BUILD to make sounds, sequences and projects.
<!-- /manual:summary -->

Caravel has two levels of work. This chapter explains both, how they reach the same pages, the page sets of PLAY, what a
setting applies to, and where each page is.

## 2.1 Two levels

<!-- manual:task "switch between PLAY and BUILD" -->
Caravel has two levels, and you are always in one of them. The header says which.

- **PLAY** is for performing. The TWO LEVELS screen describes it as `PERFORM: ARCS, LOOPS, EFFECTS`: you turn the four
  knobs, record loops and play with the effects.
- **BUILD** is for making things. The same screen says `MAKE AND SAVE` and `SOUNDS, PAGES, PROJECTS`: here you choose
  and edit sounds, write sequences and save your work.

**To switch between them, hold [HOME] for one second.** The footer reminds you in BUILD: `HOME` `HOLD 1 SECOND: PLAY`.
Caravel starts in PLAY.

<!-- manual:example
in PLAY, long press HOME -> header "BUILD" and header "TRACKS"
in BUILD, long press HOME -> header "PLAY"
-->

## 2.2 PLAY

In PLAY each button opens one **area**. At the bottom, an area shows what KNOB 1 to 4 change (`K1` to `K4`). Turn a
knob to change its value while you play. Tap the same button again to get the area's next group. For example, the
first tap on FX opens `SENDS` (PLAY starts there, so it stays), and the next taps show `MODE` and `REGION`: the same
taps as in BUILD. GLO first shows the tempo (`CLOCK`: `BPM`, `SWG`, `CLK`), and a
second tap the four track levels (`LEVEL`).

<!-- manual:figure play-screen
in PLAY
PLAY | The level: PLAY.
ACID | The preset of the selected track; the symbols left of it are the four tracks' engines.
120 | The tempo.
FX | The area that is open: FX.
DIST | What KNOB 1 changes here ...
K1 | ... and the knob's name. K2 to K4 are the other three knobs.
SENDS | The group shown now. Tap FX again for the next one.
MODE | The next groups of this area.
-->

<!-- manual:figure-out play-screen: written by tools/manual.py update; never edit by hand -->
![The screen, with numbered marks](img/fig-play-screen.svg)

| | On the screen | What it is |
| --- | --- | --- |
| **1** | `PLAY` | The level: PLAY. |
| **2** | `ACID` | The preset of the selected track; the symbols left of it are the four tracks' engines. |
| **3** | `120` | The tempo. |
| **4** | `FX` | The area that is open: FX. |
| **5** | `DIST` | What KNOB 1 changes here ... |
| **6** | `K1` | ... and the knob's name. K2 to K4 are the other three knobs. |
| **7** | `SENDS` | The group shown now. Tap FX again for the next one. |
| **8** | `MODE` | The next groups of this area. |
<!-- /manual:figure-out -->

The nine areas, each as it looks when you open it:

<!-- manual:gallery play-areas
FX | in PLAY | The effect sends (`SENDS`). PLAY starts here.
SEL | in PLAY, tap SEL | `HARM`: the chord and key settings.
ENV | in PLAY, tap ENV | The envelope: `ATK`, `DEC`, `SUS`, `REL`.
LFO | in PLAY, tap LFO | The LFO: `RATE`, and how much it moves pitch, filter and volume.
EDIT | in PLAY, tap EDIT | `SOUND`: four main controls of the track's engine.
GLO | in PLAY, tap GLO | `MIX`: the tempo (`CLOCK`). Tap again for the four track levels.
ARP | in PLAY, tap ARP | `ARP`: the arpeggiator.
SEQ | in PLAY, tap SEQ | `LOOP`: recording loops (chapter [11 SEQ and REC](11-seq.md)).
SAVE | in PLAY, tap SAVE | `PROJECT`: the four project slots, A to D.
-->

<!-- manual:gallery-out play-areas: written by tools/manual.py update; never edit by hand -->
| | | |
| --- | --- | --- |
| ![FX](img/gal-play-areas-fx.png)<br>**FX**: The effect sends (`SENDS`). PLAY starts here. | ![SEL](img/gal-play-areas-sel.png)<br>**SEL**: `HARM`: the chord and key settings. | ![ENV](img/gal-play-areas-env.png)<br>**ENV**: The envelope: `ATK`, `DEC`, `SUS`, `REL`. |
| ![LFO](img/gal-play-areas-lfo.png)<br>**LFO**: The LFO: `RATE`, and how much it moves pitch, filter and volume. | ![EDIT](img/gal-play-areas-edit.png)<br>**EDIT**: `SOUND`: four main controls of the track's engine. | ![GLO](img/gal-play-areas-glo.png)<br>**GLO**: `MIX`: the tempo (`CLOCK`). Tap again for the four track levels. |
| ![ARP](img/gal-play-areas-arp.png)<br>**ARP**: `ARP`: the arpeggiator. | ![SEQ](img/gal-play-areas-seq.png)<br>**SEQ**: `LOOP`: recording loops (chapter [11 SEQ and REC](11-seq.md)). | ![SAVE](img/gal-play-areas-save.png)<br>**SAVE**: `PROJECT`: the four project slots, A to D. |
<!-- /manual:gallery-out -->

A tap on [HOME] in PLAY shows the TWO LEVELS screen again.

<!-- manual:example
in PLAY -> header "PLAY" and "SENDS"
in PLAY, tap SEL -> "HARM"
in PLAY, tap ENV -> "ATK" and "DEC" and "SUS" and "REL"
in PLAY, tap LFO -> "RATE" and "PIT" and "FLT" and "AMP"
in PLAY, tap EDIT -> "SOUND"
in PLAY, tap GLO -> "MIX" and "BPM" and "SWG"
in PLAY, tap GLO, tap GLO -> "LEVEL" and "T1"
in PLAY, tap ARP -> "ARP"
in PLAY, tap SEQ -> "LOOP"
in PLAY, tap SAVE -> "PROJECT" and "A" and "D"
-->

## 2.3 BUILD and the HOME page

<!-- manual:covers home 4d76bc9e13af -->

BUILD starts on the **HOME** page. Its header says `TRACKS`. It lists the four tracks, each with its engine and its preset,
and the header shows the selected track (`T1` at first) with the `ALGO` keycap beside it: the knob that selects the track.

- Turn **ALGO** to select another track: the header changes from `T1` to `T2`.
- Turn **PRESETS** to give the selected track another sound: track 1's `ACID` becomes `SINE KEY` one step on. The header then says `HOLD [SAVE] UNDO`: hold [SAVE] for the sound before. PLAY
  says the same at the foot of its page, and holding [SAVE] there does the same.
  While you turn, the lower half of the screen shows where you are in the list: on top the engines as symbols, the one in use
  on a light ground with a mark for the place among its sounds; then `PREV`, the sound before; the sound now loaded on the
  cyan bar (engine, kind, place such as `6/12`, name, a star for a favourite); and `NEXT`, the one that comes when you turn on.
  Where the next step changes the engine, its name stands at the right. The strip goes after 2.5 s, or when you press a button
  or turn another knob; the keys still play. PLAY shows it on every page too. With another `LIST` on the PRESETS page
  ([12.3](12-save.md#123-presets-the-factory-sounds)) the place is the one in that list, with its name before it.

From HOME, a tap on a button opens that button's BUILD page. For example, ENV opens the envelope page with `ATK`, `DEC`,
`SUS` and `REL`, and SAVE opens the save pages (`PROJECT`, `USER`, `PRESET`, `PHRASE`, `TOOLS`).

<!-- manual:example
in BUILD -> header "TRACKS" and header "T1"
in BUILD -> header "ALGO"
in BUILD, turn ALGO +1 -> header "T2"
in BUILD, turn PRESETS +1 -> "SINE KEY" and "6/12" and "PREV" and "ACID" and "NEXT" and "RAVE"
in PLAY, turn PRESETS +3 -> "SUB BASS" and "8/12" and "PLUCK"
in PLAY, turn PRESETS +8 -> "BELL TREE" and "1/9" and "STRINGS" and "ANALOG"
in BUILD, turn PRESETS +1 -> "HOLD [SAVE] UNDO"
in PLAY, turn PRESETS +1 -> "HOLD [SAVE] UNDO"
in PLAY, tap EDIT, turn PRESETS +1 -> "HOLD [SAVE] UNDO"
in PLAY, turn PRESETS +1, long press SAVE -> "ACID"
in BUILD, tap ENV -> "ATK" and "DEC" and "SUS" and "REL"
in BUILD, tap SAVE -> "PROJECT" and "USER" and "PRESET" and "PHRASE" and "TOOLS"
-->

## 2.4 Quick layers: hold a button

Six buttons do something extra when you **hold** them in BUILD: they open a **quick layer**. It works like a shift key:

1. Hold the button. The screen shows the layer: what each key and knob does now.
2. While you hold it, press keys or turn knobs. They do the layer's job, not their usual one (the keys play no notes).
3. Let go of the button. You are back on the page you came from.

A tap on such a button opens its pages as usual; the header reminds you of the layer, for example `HOLD [FX] QUICK`.

| Hold | The screen says | The keys | The knobs | Explained in |
| --- | --- | --- | --- | --- |
| [FX] | `FX HOLD` | Effects on the whole mix while a key is held: repeat, reverse, filter sweeps, tape stop, freeze. The black keys mute tracks. | Filter, crush, throw, depth | [4.9](04-fx.md#49-fx-hold-effects-on-the-keys) |
| [GLO] | `GLO SET` | Mute and solo tracks, fill, tap tempo, MIDI learn. | The levels of tracks 1 to 4 | [9.4](09-glo.md#94-glo-set-mute-solo-fill-and-tempo) |
| [SEQ] | `SEQ TOOLS` | Tools for the whole sequence: clear, reverse, shift, Euclid, clear a step. | Length, division, swing, gate | [11.8](11-seq.md#118-seq-tools) |
| [SEL] | `SEL SET` | The root note. | The scale and the chords | chapter [5](05-sel.md) (not written yet) |
| [EDIT] | `EDIT SET` | The engine of the selected track. | | chapter [8](08-edit.md) (not written yet) |
| [REC] | `REC SET` | The recording settings: click, count-in, level. | | chapter [11](11-seq.md) (not written yet) |

The header of each layer shows the track it works on (`T1`) with the `ALGO` keycap, the knob that selects the track; the
footer names what the keys do, for example `KEYS` `EFFECTS`. In most layers [OCT-] undoes the last change
(`UNDO`).

Two more things:

- **FX HOLD without holding:** tap [FX] twice quickly, and FX HOLD stays open until you tap [FX] again.
- **In PLAY** holding these buttons opens no layer. A few PLAY pages give some keys a job while their button is held:
  [SEQ] on LOOP (pause, undo, clear; chapter [11](11-seq.md)) and [FX] on SENDS (the STASIS keys; chapter [4](04-fx.md)).

What the six layers look like:

<!-- manual:gallery quick-layers
FX | in BUILD, hold FX | Hold [FX].
GLO | in BUILD, hold GLO | Hold [GLO].
SEL | in BUILD, hold SEL | Hold [SEL].
EDIT | in BUILD, hold EDIT | Hold [EDIT].
SEQ | in BUILD, hold SEQ | Hold [SEQ].
REC | in BUILD, hold REC | Hold [REC].
-->

<!-- manual:gallery-out quick-layers: written by tools/manual.py update; never edit by hand -->
| | | |
| --- | --- | --- |
| ![FX](img/gal-quick-layers-fx.png)<br>**FX**: Hold [FX]. | ![GLO](img/gal-quick-layers-glo.png)<br>**GLO**: Hold [GLO]. | ![SEL](img/gal-quick-layers-sel.png)<br>**SEL**: Hold [SEL]. |
| ![EDIT](img/gal-quick-layers-edit.png)<br>**EDIT**: Hold [EDIT]. | ![SEQ](img/gal-quick-layers-seq.png)<br>**SEQ**: Hold [SEQ]. | ![REC](img/gal-quick-layers-rec.png)<br>**REC**: Hold [REC]. |
<!-- /manual:gallery-out -->

<!-- manual:example
in BUILD, tap SEQ -> "HOLD [SEQ] QUICK"
in BUILD, tap FX -> "HOLD [FX] QUICK"
in BUILD, tap EDIT -> "HOLD [EDIT] QUICK"
in BUILD, hold FX -> header "FX HOLD"
in BUILD, hold GLO -> header "GLO SET" and "MUTE" and "SOLO" and "TAP"
in BUILD, hold SEL -> header "SEL SET"
in BUILD, hold EDIT -> header "EDIT SET"
in BUILD, hold SEQ -> header "SEQ TOOLS"
in BUILD, hold REC -> header "REC SET" and "CLICK" and "COUNT"
in BUILD, hold FX -> "EFFECTS" and "RPT8" and "REV" and "MUTE"
in BUILD, hold SEQ -> "CLEAR" and "REV" and "EUCLID" and "DEL" and "SWG" and "GATE"
in BUILD, hold SEL -> "ROOT" and "MAJ" and "UNDO"
in BUILD, hold EDIT -> "ENGINE" and "ANALOG" and "PHYS" and "UNDO"
in BUILD, hold REC -> "RECORDING" and "LEVEL" and "UNDO"
in PLAY, hold GLO -> header "PLAY"
-->

## 2.5 One button, two ways in

Each button has a few pages. Both levels reach the same pages, in different ways:

| | In PLAY | In BUILD |
| --- | --- | --- |
| Tap a button | Opens its area on the first page. Tap again for the next page. | Opens its first page. Turn SELECT for the others. |
| Hold a button | [SEQ]: the keys pause, undo and clear the loop (11.2). | Opens the button's quick layer (2.4). |
| Which pages | Those of the active page set. | All of them. |

For example [FX]: in PLAY its first page is `SENDS`, the effect sends of the track. In BUILD a tap on [FX] opens the same
page, and SELECT turned one step shows `FX MODE`. Held in BUILD, [FX] opens FX HOLD.

**A page in both levels is the same page.** It shows and changes the same values: what you turn in PLAY is changed in
BUILD too. Hold [HOME] on a page, and the other level opens on that page. A few pages have another name in PLAY: the
`LFO` page of BUILD is `LFO SOURCE` in PLAY. The map at the end of this chapter lists every page with both names.

<!-- manual:example
in PLAY -> "SENDS"
in BUILD, tap FX, wait 3000 -> "SENDS" and header "IN PLAY"
in BUILD, tap FX, turn SELECT +1 -> "FX MODE" and "DELAY"
in BUILD, hold FX -> header "FX HOLD"
in BUILD, tap LFO, turn SELECT +1, long press HOME -> header "PLAY" and "LFO SOURCE"
in BUILD, tap LFO, turn SELECT +1, long press HOME, long press HOME -> header "BUILD" and "DEST" and "SYNC"
in PLAY, hold SEQ -> "PAUS" and "UNDO" and "CLR"
-->

## 2.6 Page sets: what PLAY shows

<!-- manual:task "hide a page" "page set" "choose pages for PLAY" -->
PLAY shows the pages of one **page set**. BUILD always shows all pages. There are four sets:

| Set | What PLAY shows |
| --- | --- |
| ALL | Every page. A new Caravel starts with it. |
| LEAN | Fewer pages: the most important ones of each button. |
| MY 1, MY 2 | Your own choice. They start with every page. |

The first page of each button is in every set. PLAY shows the active set at the bottom left of the screen, for example `ALL`.

**Choose a set:** in PLAY, tap [HOME]. The TWO LEVELS screen opens; its card `PAGES IN PLAY` names the four sets over
their knobs. Turn KNOB 1 for ALL, KNOB 2 for LEAN, KNOB 3 for MY 1 or KNOB 4 for MY 2, then tap [HOME] again.

**Is a page in PLAY?** In BUILD, the header says `IN PLAY` when the page you see is in the active set.

**Make your own set:** choose MY 1 or MY 2, go to BUILD and open a page. Tap [OCT+]: the page is taken out of the set
(`REMOVED`) or put into it (`ADDED`). For a page that is not in the set, the header says `OCT+ ADD`. A set you changed
shows a star on the TWO LEVELS card (`MY 1*`) and a notch in the top right corner of the set's chip. ALL and LEAN cannot be changed. The sets and the set you chose belong to the
device, not to the project: loading a project keeps them.

<!-- maintainer: device setting from the source (settings_persist.c PER9 play_sets: the active set and the four masks);
     the emulator example below checks the active set across a project load, not the MY masks themselves. -->

<!-- manual:example
in PLAY -> "ALL"
in PLAY, tap HOME -> header "TWO LEVELS" and "YOU ARE HERE"
in PLAY, tap HOME -> "ALL" and "LEAN" and "MY 1" and "MY 2"
in PLAY LEAN -> "LEAN"
in PLAY, tap HOME, turn K3 +1, tap HOME -> "MY 1"
in PLAY LEAN, long press HOME, tap LFO -> header "IN PLAY"
in PLAY, tap HOME, turn K3 +1, long press HOME, tap LFO, turn SELECT +2, tap OCT+ -> "REMOVED" and header "OCT+ ADD" and "MY 1"
in BUILD, tap SAVE, turn K4 +1, tap OCT+, tap OCT+, wait 3000, long press HOME, tap HOME, turn K2 +1, tap HOME, long press HOME, tap SAVE, turn SELECT -1, turn K3 +1, tap OCT+, wait 3000, long press HOME, tap GLO -> "LEAN"
-->

## 2.7 What a setting applies to

<!-- manual:task "track or global" "signal path" "sound path" -->
Some settings belong to one track, others to all tracks at once. The screen tells them apart by colour: values for all
tracks are orange, values of the selected track white or cyan. The picture shows the path of the sound and where each
part belongs:

![The sound path: each track's own parts in cyan, the shared ones in orange](img/diagram-signal.svg)

- **Each track** has its own sound, envelope, LFO, level, sends and sequence. In BUILD, ALGO on the HOME page selects the
  track; PLAY works on the selected track.
- **All tracks share** the effects, the master volume, FX HOLD and the tempo.

The line under a page's heading in this manual says which it is: `applies to: this track` or `applies to: all tracks`.
SAVE stores the four tracks and the shared settings as a project (chapter [12 SAVE and HOME](12-save.md)).

## 2.8 Where each page is

<!-- manual:task "find a page" "page map" -->
This map lists every page of every button. A page in both columns is the same page.

<!-- manual:pagemap -->
The pages of each button with the factory project: track 1 plays ANALOG, and other engines have other SOUND pages. ● yes, ○ no.

**[FX]**, in PLAY the area SPACE

| In PLAY (set ALL) | Also in LEAN | In BUILD | Explained in |
| --- | :---: | --- | --- |
| 1 `SENDS` | ● | `FX` | [4.1 SENDS: where the track's sound goes](04-fx.md#41-sends-where-the-tracks-sound-goes) |
| 2 `FX MODE` | ○ | `FX MODE`, SELECT +1 | [4.2 FX MODE and DELAY: the creative effect](04-fx.md#42-fx-mode-and-delay-the-creative-effect) |
| 3 `REGION` | ○ | `REGION`, SELECT +2 | [REGION: which part of the history plays](04-fx.md#region-which-part-of-the-history-plays) |
| 4 `TEXTURE` | ○ | `TEXTURE`, SELECT +3 | [TEXTURE: how the grains sound](04-fx.md#texture-how-the-grains-sound) |
| 5 `REVERB` | ○ | `HALL`, SELECT +4 | [4.4 REVERB](04-fx.md#44-reverb) |
| 6 `CHORUS` | ○ | `CHORUS`, SELECT +5 | [4.5 CHORUS](04-fx.md#45-chorus) |
| 7 `FILTER` | ● | — | [4.6 FILTER: the FX HOLD knobs, without holding](04-fx.md#46-filter-the-fx-hold-knobs-without-holding) |
| 8 `SETUP` | ○ | `SETUP`, SELECT +6 | [SETUP: the history](04-fx.md#setup-the-history) |
| 9 `INSERT` | ○ | `INSERT`, SELECT +7 | [4.7 INSERT and INSERT 2: an effect on one track](04-fx.md#47-insert-and-insert-2-an-effect-on-one-track) |
| 10 `INSERT 2` | ○ | `INSERT 2`, SELECT +8 | [4.7 INSERT and INSERT 2: an effect on one track](04-fx.md#47-insert-and-insert-2-an-effect-on-one-track) |
| 11 `SLICER` | ○ | `SLICER`, SELECT +9 | [4.8 SLICER: chop the track in time](04-fx.md#48-slicer-chop-the-track-in-time) |
| — | | hold [FX]: `FX HOLD` | [4.9 FX HOLD: effects on the keys](04-fx.md#49-fx-hold-effects-on-the-keys) |

**[SEL]**, in PLAY the area HARM

| In PLAY (set ALL) | Also in LEAN | In BUILD | Explained in |
| --- | :---: | --- | --- |
| 1 `CHORDS` | ● | `HARM` | [5.1 CHORDS: chords on the keys](05-sel.md#51-chords-chords-on-the-keys) |
| 2 `HARM` | ● | `HARM` | [5.2 HARM: what the track does with harmony](05-sel.md#52-harm-what-the-track-does-with-harmony) |
| 3 `GLOBAL HARMONY` | ● | `HARMONY`, SELECT +2 | [5.3 GLOBAL HARMONY and PROGRESSION: one key for all tracks](05-sel.md#53-global-harmony-and-progression-one-key-for-all-tracks) |
| 4 `PROGRESSION` | ● | `HARMONY`, SELECT +2 | [5.3 GLOBAL HARMONY and PROGRESSION: one key for all tracks](05-sel.md#53-global-harmony-and-progression-one-key-for-all-tracks) |
| — | | hold [SEL]: `SEL SET` | [5.4 SEL SET: root, scale and chord at a glance](05-sel.md#54-sel-set-root-scale-and-chord-at-a-glance) |

**[ENV]**, in PLAY the area SHAPE

| In PLAY (set ALL) | Also in LEAN | In BUILD | Explained in |
| --- | :---: | --- | --- |
| 1 `ENV` | ● | `ENV` | [6.1 ENV: the envelope](06-env.md#61-env-the-envelope) |
| 2 `MACRO 1-4` | ● | `MACRO 1-4`, SELECT +1 | [6.2 MACRO 1-4: four knobs for many parameters](06-env.md#62-macro-1-4-four-knobs-for-many-parameters) |
| 3 `ENV DEST` | ○ | `ENV DEST`, SELECT +2 | [6.3 ENV DEST: what the envelope moves](06-env.md#63-env-dest-what-the-envelope-moves) |
| 4 `MACRO MAP` | ○ | `MACRO MAP`, SELECT +3 | [6.4 MACRO MAP: what a macro moves](06-env.md#64-macro-map-what-a-macro-moves) |

**[LFO]**, in PLAY the area MOVE

| In PLAY (set ALL) | Also in LEAN | In BUILD | Explained in |
| --- | :---: | --- | --- |
| 1 `LFO LIVE` | ● | — | [7.1 LFO LIVE: the LFO while you play](07-lfo.md#71-lfo-live-the-lfo-while-you-play) |
| 2 `RANDOM` | ● | — | [7.2 RANDOM: a random change, and back](07-lfo.md#72-random-a-random-change-and-back) |
| 3 `JOURNEY` | ○ | — | [7.3 JOURNEY: from snapshot to snapshot](07-lfo.md#73-journey-from-snapshot-to-snapshot) |
| 4 `ELASTIC` | ● | — | [7.4 ELASTIC and SPRINGS: knobs that spring back](07-lfo.md#74-elastic-and-springs-knobs-that-spring-back) |
| 5 `SPRINGS` | ● | `SPRINGS`, SELECT +8 | [7.4 ELASTIC and SPRINGS: knobs that spring back](07-lfo.md#74-elastic-and-springs-knobs-that-spring-back) |
| 6 `PAIR` | ○ | — | [7.5 PAIR: two tracks, one sound between them](07-lfo.md#75-pair-two-tracks-one-sound-between-them) |
| 7 `LFO DEST` | ● | `LFO DEST` | [7.6 LFO DEST, LFO SOURCE and LFO SYNC: the LFO in detail](07-lfo.md#76-lfo-dest-lfo-source-and-lfo-sync-the-lfo-in-detail) |
| 8 `LFO SOURCE` | ● | `LFO`, SELECT +1 | [7.6 LFO DEST, LFO SOURCE and LFO SYNC: the LFO in detail](07-lfo.md#76-lfo-dest-lfo-source-and-lfo-sync-the-lfo-in-detail) |
| 9 `LFO SYNC` | ● | `LFO SYNC`, SELECT +2 | [7.6 LFO DEST, LFO SOURCE and LFO SYNC: the LFO in detail](07-lfo.md#76-lfo-dest-lfo-source-and-lfo-sync-the-lfo-in-detail) |
| 10 `LFO2` | ○ | `LFO2`, SELECT +3 | [7.7 LFO2 and LFO2 SYNC: a second LFO for the MOD matrix](07-lfo.md#77-lfo2-and-lfo2-sync-a-second-lfo-for-the-mod-matrix) |
| 11 `LFO2 SYNC` | ○ | `LFO2 SYNC`, SELECT +4 | [7.7 LFO2 and LFO2 SYNC: a second LFO for the MOD matrix](07-lfo.md#77-lfo2-and-lfo2-sync-a-second-lfo-for-the-mod-matrix) |
| 12 `MOD` | ○ | `MOD`, SELECT +5 | [7.8 MOD: the modulation matrix](07-lfo.md#78-mod-the-modulation-matrix) |
| — | | `RANDOM SETUP`, SELECT +6 | [7.2 RANDOM: a random change, and back](07-lfo.md#72-random-a-random-change-and-back) |
| — | | `JOURNEY SETUP`, SELECT +7 | [7.3 JOURNEY: from snapshot to snapshot](07-lfo.md#73-journey-from-snapshot-to-snapshot) |
| — | | `SPRING SETUP`, SELECT +9 | [7.4 ELASTIC and SPRINGS: knobs that spring back](07-lfo.md#74-elastic-and-springs-knobs-that-spring-back) |
| — | | `PAIR SETUP`, SELECT +10 | [7.5 PAIR: two tracks, one sound between them](07-lfo.md#75-pair-two-tracks-one-sound-between-them) |

**[EDIT]**, in PLAY the area SOUND

| In PLAY (set ALL) | Also in LEAN | In BUILD | Explained in |
| --- | :---: | --- | --- |
| 1 `KNOBS` | ● | — | [8.1 KNOBS: the four main controls](08-edit.md#81-knobs-the-four-main-controls) |
| 2 `EDIT` | ● | — | [8.2 EDIT 1 and EDIT 2: the engine's own pages](08-edit.md#82-edit-1-and-edit-2-the-engines-own-pages) |
| 3 `EDIT 2` | ● | — | — |
| 4 `ENGINE 2` | ● | `EDIT 2`, SELECT +1 | [8.2 EDIT 1 and EDIT 2: the engine's own pages](08-edit.md#82-edit-1-and-edit-2-the-engines-own-pages) |
| 5 `VOICE` | ● | `VOICE`, SELECT +2 | [8.3 VOICE and VOICE 2: how notes share the voices](08-edit.md#83-voice-and-voice-2-how-notes-share-the-voices) |
| 6 `VOICE 2` | ● | `VOICE 2`, SELECT +3 | [8.3 VOICE and VOICE 2: how notes share the voices](08-edit.md#83-voice-and-voice-2-how-notes-share-the-voices) |
| 7 `FILTER` | ● | `FILTER`, SELECT +4 | [8.4 FILTER, SEM MODE and MORE: what only some engines have](08-edit.md#84-filter-sem-mode-and-more-what-only-some-engines-have) |
| 8 `MORE` | ● | `MORE`, SELECT +5 | [8.4 FILTER, SEM MODE and MORE: what only some engines have](08-edit.md#84-filter-sem-mode-and-more-what-only-some-engines-have) |
| — | | `EDIT 1` | — |
| — | | hold [EDIT]: `EDIT SET` | — |

**[GLO]**, in PLAY the area MIX

| In PLAY (set ALL) | Also in LEAN | In BUILD | Explained in |
| --- | :---: | --- | --- |
| 1 `CLOCK` | ● | `CLOCK` | [9.1 CLOCK: tempo, swing and the clock source](09-glo.md#91-clock-tempo-swing-and-the-clock-source) |
| 2 `LEVEL` | ● | — | [9.2 LEVEL: the mix in PLAY](09-glo.md#92-level-the-mix-in-play) |
| 3 `MIXER` | ○ | `MIXER`, SELECT +1 | [9.3 MIXER: level, pan and reverb per track](09-glo.md#93-mixer-level-pan-and-reverb-per-track) |
| — | | hold [GLO]: `GLO SET` | [9.4 GLO SET: mute, solo, fill and tempo](09-glo.md#94-glo-set-mute-solo-fill-and-tempo) |
| — | | tap [GLO] twice: menu tab `DISPLAY` | [21.2 DISPLAY: colours, LEDs and the screen](21-system.md#212-display-colours-leds-and-the-screen) |
| — | | tap [GLO] twice: menu tab `CONTROL`, ALGO +1 | [21.3 CONTROL: how buttons and knobs react](21-system.md#213-control-how-buttons-and-knobs-react) |
| — | | tap [GLO] twice: menu tab `AUDIO`, ALGO +2 | [21.4 AUDIO: speaker, USB, click and tuning](21-system.md#214-audio-speaker-usb-click-and-tuning) |
| — | | tap [GLO] twice: menu tab `MIDI`, ALGO +3 | [20.2 The MIDI tab: which channel plays which track](20-connectivity.md#202-the-midi-tab-which-channel-plays-which-track) |
| — | | tap [GLO] twice: menu tab `SYSTEM`, ALGO +4 | [21.5 SYSTEM: start, help and the device](21-system.md#215-system-start-help-and-the-device) |
| — | | tap [GLO] twice: menu tab `VOICES`, ALGO +5 | [21.6 VOICES: how many notes each track plays](21-system.md#216-voices-how-many-notes-each-track-plays) |
| — | | tap [GLO] twice: menu tab `HOME`, ALGO +6 | [21.7 HOME: the rows a new track gets](21-system.md#217-home-the-rows-a-new-track-gets) |

**[ARP]**, in PLAY the area ARP

| In PLAY (set ALL) | Also in LEAN | In BUILD | Explained in |
| --- | :---: | --- | --- |
| 1 `ARP` | ● | `ARP` | [10.1 ARP: turn the arpeggiator on](10-arp.md#101-arp-turn-the-arpeggiator-on) |
| 2 `MORE` | ● | — | [10.2 MORE and ARP 2: swing, chance, hold and order](10-arp.md#102-more-and-arp-2-swing-chance-hold-and-order) |
| 3 `ARP 2` | ○ | `ARP 2`, SELECT +1 | [10.2 MORE and ARP 2: swing, chance, hold and order](10-arp.md#102-more-and-arp-2-swing-chance-hold-and-order) |

**[SEQ]**, in PLAY the area SEQ

| In PLAY (set ALL) | Also in LEAN | In BUILD | Explained in |
| --- | :---: | --- | --- |
| 1 `LOOP` | ● | — | [11.2 LOOP: capture what you play](11-seq.md#112-loop-capture-what-you-play) |
| — | | `STEP` | [11.3 The STEP page](11-seq.md#113-the-step-page) |
| — | | `DETAIL`, SELECT +1 | [DETAIL: chance, ratchets, nudge and velocity](11-seq.md#detail-chance-ratchets-nudge-and-velocity) |
| — | | `AUTOMATION`, SELECT +2 | [AUTOMATION: locks on steps](11-seq.md#automation-locks-on-steps) |
| — | | hold [SEQ]: `SEQ TOOLS` | [11.8 SEQ TOOLS](11-seq.md#118-seq-tools) |
| — | | hold [REC]: `REC SET` | [11.9 REC SET: click, count-in and clearing](11-seq.md#119-rec-set-click-count-in-and-clearing) |

**[SAVE]**, in PLAY the area SAVE

| In PLAY (set ALL) | Also in LEAN | In BUILD | Explained in |
| --- | :---: | --- | --- |
| 1 `PROJECT` | ● | `PROJECT` | [12.1 The save pages](12-save.md#121-the-save-pages) |
| 2 `USER` | ○ | `USER`, SELECT +1 | [12.2 USER: your own sounds](12-save.md#122-user-your-own-sounds) |
| 3 `PRESETS` | ○ | `PRESETS`, SELECT +2 | [12.3 PRESETS: the factory sounds](12-save.md#123-presets-the-factory-sounds) |
| 4 `PHRASES` | ○ | `PHRASES`, SELECT +3 | [12.4 PHRASES: ready-made sequences](12-save.md#124-phrases-ready-made-sequences) |
| 5 `TOOLS` | ○ | `TOOLS`, SELECT +4 | [12.5 TOOLS: clear and start over](12-save.md#125-tools-clear-and-start-over) |
<!-- /manual:pagemap -->

<!-- manual:screens -->
<!--
For the maintainers, not the reader: the screens of this chapter (screen reference docs/manual/screens/).
- HOME (screens/home.md): BUILD: the HOME page (the tracks).
-->
<!-- /manual:screens -->
