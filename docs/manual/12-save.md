<!-- SPDX-License-Identifier: GPL-3.0-only -->
<!-- Copyright (C) 2026 bonszaimusic -->
# 12 SAVE and HOME: projects and tracks

<!-- manual:toc -->
**Contents**

- [12.1 The save pages](#121-the-save-pages)
- [12.2 USER: your own sounds](#122-user-your-own-sounds)
- [12.3 PRESETS: the factory sounds](#123-presets-the-factory-sounds)
- [12.4 PHRASES: ready-made sequences](#124-phrases-ready-made-sequences)
- [12.5 TOOLS: clear and start over](#125-tools-clear-and-start-over)
<!-- /manual:toc -->

<!-- manual:summary -->
Saving projects, user presets and phrases; the HOME page with the four tracks.
<!-- /manual:summary -->

This chapter is not complete yet. Written so far: the save pages and saving a project. Not written yet: USER, PRESET,
PHRASE and TOOLS, loading a project.

<!-- manual:part play -->

## 12.1 The save pages

<!-- manual:task "save a project" "load a project" "new project" -->
<!-- manual:page SAVE PROJECT -->
<!-- manual:where-out: written by tools/manual.py update; never edit by hand -->
**Where:** PLAY·ALL ● · PLAY·LEAN ● · BUILD ● — in PLAY: tap [SAVE], page 1 of 5; in BUILD: tap [SAVE] · applies to: all tracks
<!-- /manual:where-out -->

Tap [SAVE] in BUILD or in PLAY: the save pages open on `PROJECT`. A **project** keeps all four tracks, their sounds and
sequences. There are four project slots, A to D. Turn SELECT for the other save pages.

<!-- manual:covers play-save 8fde644e44fe -->
<!-- manual:covers page-project 44c1936b7512 -->

**For:** saving, loading and starting over with the whole project.

<!-- manual:figure save-page
in BUILD, tap SAVE, turn K4 +1
PROJECT | The save pages: PROJECT, USER, PRESET, PHRASE and TOOLS.
A | The four project slots, A to D ...
EMPTY | ... and whether a slot is in use.
SAVE | What KNOB 4 chooses: SAVE.
OCT+ SAVE | The footer: OCT+ saves ...
OCT- CANCEL | ... and OCT- cancels.
-->

<!-- manual:figure-out save-page: written by tools/manual.py update; never edit by hand -->
![The screen, with numbered marks](img/fig-save-page.svg)

| | On the screen | What it is |
| --- | --- | --- |
| **1** | `PROJECT` | The save pages: PROJECT, USER, PRESET, PHRASE and TOOLS. |
| **2** | `A` | The four project slots, A to D ... |
| **3** | `EMPTY` | ... and whether a slot is in use. |
| **4** | `SAVE` | What KNOB 4 chooses: SAVE. |
| **5** | `OCT+ SAVE` | The footer: OCT+ saves ... |
| **6** | `OCT- CANCEL` | ... and OCT- cancels. |
<!-- /manual:figure-out -->

| Knob | On the screen | What it does |
| --- | --- | --- |
| K1 | `SLOT` | The slot: `A` to `D`. |
| K2 | `NEW` / `ERASE` | `NEW`: a fresh, empty project; [OCT+] asks `NEW EMPTY PROJECT?` (the saved slots are kept); [OCT+] again is YES, [OCT-] NO. Further right, `ERASE` empties the slot. |
| K3 | `LOAD` | [OCT+] loads the slot (`LOADED: …`); an empty slot says `EMPTY SLOT`. |
| K4 | `SAVE` | [OCT+] opens the name screen, [OCT+] again saves (`SAVED: …`). |

To save: turn KNOB 4 to `SAVE`, tap [OCT+] for the name screen, tap [OCT+] again. Chapter [3 First steps](03-first-steps.md)
walks through it.

To rename a used slot: tap [EDIT] (the foot's `EDIT NAME`), in PLAY as in BUILD. The name screen opens (`NAME PROJECT A`);
[OCT+] keeps the new name, [OCT-] cancels, and you are back on PROJECT. An empty slot says `EMPTY SLOT`. On USER [EDIT]
renames the user sound the same way.

<!-- manual:example
in BUILD, tap SAVE -> "PROJECT" and "USER" and "PRESET" and "PHRASE" and "TOOLS"
in PLAY, tap SAVE -> "PROJECT" and "EMPTY"
in BUILD, tap SAVE, turn K4 +1 -> "OCT+" and "OCT-"
in BUILD, tap SAVE, turn K4 +1, tap OCT+ -> "SAVE PROJECT A"
in BUILD, tap SAVE, turn K4 +1, tap OCT+, tap OCT+ -> "SAVED: SOUND+HOME+PAIR" and "USED"
in BUILD, tap SAVE, turn K4 +1, tap OCT+, tap OCT+, wait 3000, turn K3 +1, tap OCT+ -> "LOADED: SOUND + HOME +"
in BUILD, tap SAVE, turn K3 +1, tap OCT+ -> "EMPTY SLOT"
in BUILD, tap SAVE, turn K2 +1, tap OCT+ -> "NEW EMPTY PROJECT?" and "SAVED SLOTS KEPT" and "YES"
in PLAY, tap SAVE, turn K2 +1, tap OCT+ -> "NEW EMPTY PROJECT?" and "YES"
in BUILD, tap SAVE -> "NEW" and "LOAD" and "SAVE"
in BUILD, tap SAVE, turn K2 +5 -> "ERASE"
in BUILD, tap SAVE, turn K1 +5 -> "D"
in PLAY, tap SAVE, tap EDIT -> "EMPTY SLOT"
in PLAY, tap SAVE, turn K4 +1, tap OCT+, tap OCT+, wait 1500, tap EDIT -> "NAME PROJECT A" and "RENAME"
in PLAY, tap SAVE, turn K4 +1, tap OCT+, tap OCT+, wait 1500, tap EDIT, tap OCT+, wait 1500 -> "PROJECT" and "USED"
in BUILD, tap SAVE, turn K4 +1, tap OCT+, tap OCT+, wait 1500, tap EDIT -> "NAME PROJECT A" and "RENAME"
-->

## 12.2 USER: your own sounds

<!-- manual:task "save a sound" "user preset" "my sounds" -->
<!-- manual:page SAVE USER -->
<!-- manual:where-out: written by tools/manual.py update; never edit by hand -->
**Where:** PLAY·ALL ● · PLAY·LEAN ○ · BUILD ● — in PLAY: tap [SAVE], page 2 of 5; in BUILD: tap [SAVE], turn SELECT +1 · applies to: all tracks
<!-- /manual:where-out -->

<!-- manual:covers page-user 5f830527dde2 -->

**For:** keeping the sound of the selected track in one of 32 slots, to load it on any track later.

| Knob | On the screen | What it does |
| --- | --- | --- |
| K1 | `SLOT` | The slot: `U01` to `U32` (`2/32`). |
| K2 | `LOAD` | [OCT+] loads the slot onto the track; an empty slot says `EMPTY SLOT`. |
| K3 | `ERASE` | [OCT+] empties the slot. |
| K4 | `SAVE` | The choice at first: [OCT+] opens the name screen, [OCT+] again saves (`SAVED U01`). |

On the name screen, KNOB 1 moves the cursor, KNOB 2 changes the letter, and the keys type (`TAP AGAIN: NEXT LETTER`).

<!-- manual:example
in BUILD, tap SAVE, turn SELECT +1, wait 2000 -> "U01" and "EMPTY" and "SLOT" and "LOAD" and "ERASE" and "SAVE"
in BUILD, tap SAVE, turn SELECT +1, turn K1 +5 -> "U06" and "6/32"
in BUILD, tap SAVE, turn SELECT +1, tap OCT+ -> "SAVE U01" and "TAP AGAIN: NEXT LETTER"
in BUILD, tap SAVE, turn SELECT +1, tap OCT+, tap OCT+ -> "SAVED U01" and "ANALOG 01"
in BUILD, tap SAVE, turn SELECT +1, turn K2 +1, tap OCT+ -> "EMPTY SLOT"
in PLAY, tap SAVE, tap SAVE -> "USER" and "U01"
-->

## 12.3 PRESETS: the factory sounds

<!-- manual:task "choose a sound" "browse presets" "favourite" "favorite" "change the engine" -->
<!-- manual:page SAVE PRESETS -->
<!-- manual:where-out: written by tools/manual.py update; never edit by hand -->
**Where:** PLAY·ALL ● · PLAY·LEAN ○ · BUILD ● — in PLAY: tap [SAVE], page 3 of 5; in BUILD: tap [SAVE], turn SELECT +2 · applies to: all tracks
<!-- /manual:where-out -->

<!-- manual:covers page-presets acef6f0933ae -->

**For:** finding a factory sound for the selected track; it plays at once, while you browse. After a load the header says `HOLD [SAVE] UNDO`: hold [SAVE] for the sound from before the browsing.

Each row has its engine's picture; the chosen one has a cyan frame.

| Knob | On the screen | What it does |
| --- | --- | --- |
| K1 | `No.` | The next or previous preset (`SINE KEY`), loaded onto the track straight away. |
| K2 | `ENGINE` | Jumps to the first preset of another engine: `ANALOG`, `PHYS`, `SEM`, `HADES`, `DRONE`, `ENSEMB` (the list names it, for example `ANLG`; PHYS by its model, [14.2](14-phys.md#142-edit-1-the-model-and-its-body)). |
| K3 | `FAV` | Marks the preset as a favourite: the `FAV` chip is filled while it is one. |
| K4 | `LIST` | Which presets the list shows: all of them, or `LIST FAV` (your favourites; `NO FAVORITES` when there are none), `LIST BASS`, `LIST LEAD`, `LIST PAD` in a filled chip. |

<!-- manual:example
in BUILD, tap SAVE, turn SELECT +2, wait 2000 -> "ANLG" and "ACID" and "No." and "ENGINE" and "FAV" and "LIST"
in PLAY, tap SAVE, turn SELECT +2 -> "No." and "ENGINE" and "FAV" and "LIST"
in BUILD, tap SAVE, turn SELECT +2, turn K1 +1 -> "SINE KEY"
in BUILD, tap SAVE, turn SELECT +2, turn K1 +1, wait 2000, tap HOME -> "TRACKS" and "SINE KEY"
in BUILD, tap SAVE, turn SELECT +2, turn K2 +1 -> "MODAL" and "BELL TREE"
in BUILD, tap SAVE, turn SELECT +2, turn K2 +3 -> "HADES" and "DEEP SUB"
in BUILD, tap SAVE, turn SELECT +2, turn K3 +1 -> "FAV"
in BUILD, tap SAVE, turn SELECT +2, turn K4 +1 -> "LIST FAV" and "NO FAVORITES"
in BUILD, tap SAVE, turn SELECT +2, turn K4 +2 -> "LIST BASS" and "SQR BASS"
in BUILD, tap SAVE, turn SELECT +2, turn K4 +4 -> "LIST PAD" and "GRIT DRONE"
-->

## 12.4 PHRASES: ready-made sequences

<!-- manual:task "load a pattern" "example sequence" "phrase" -->
<!-- manual:page SAVE PHRASES -->
<!-- manual:where-out: written by tools/manual.py update; never edit by hand -->
**Where:** PLAY·ALL ● · PLAY·LEAN ○ · BUILD ● — in PLAY: tap [SAVE], page 4 of 5; in BUILD: tap [SAVE], turn SELECT +3 · applies to: all tracks
<!-- /manual:where-out -->

<!-- manual:covers page-phrases fe16bc8159e6 -->

**For:** loading a ready-made sequence onto the selected track, as a start.

| Knob | On the screen | What it does |
| --- | --- | --- |
| K1 | `PAT` | The phrase: `01 ACID` to `13` (`2/13`). [OCT+] loads it (`LOADED 02 OFFBEAT`). |
| K2 | `LOAD` | The action [OCT+] does, as on USER and PROJECT: picked when the page opens (the chip filled, the foot `OCT+ LOAD`); K2 left drops it (`OCT- BACK`), right picks it again. Turning K2 loads nothing by itself. |

<!-- manual:example
in BUILD, tap SAVE, turn SELECT +3, wait 2000 -> "01" and "ACID" and "OFFBEAT" and "PAT" and "LOAD"
in BUILD, tap SAVE, turn SELECT +3, turn K1 +5 -> "PAD" and "6/13"
in BUILD, tap SAVE, turn SELECT +3, turn K1 +1, tap OCT+ -> "LOADED 02 OFFBEAT"
in BUILD, tap SAVE, turn SELECT +3, tap OCT+, wait 3000, tap SEQ -> "A2" and "ACC"
in BUILD, tap SAVE, turn SELECT +3, turn K2 +1, tap OCT+ -> "LOADED 01 ACID"
in BUILD, tap SAVE, turn SELECT +3, turn K2 -1 -> "OCT-" and "BACK"
in PLAY, tap SAVE, turn SELECT +3, turn K1 +1, tap OCT+ -> "LOADED 02 OFFBEAT"
-->

## 12.5 TOOLS: clear and start over

<!-- manual:task "clear the pattern" "init sound" "reset the sound" "song" "song mode" "chain" "sections" -->
<!-- manual:page SAVE TOOLS -->
<!-- manual:where-out: written by tools/manual.py update; never edit by hand -->
**Where:** PLAY·ALL ● · PLAY·LEAN ○ · BUILD ● — in PLAY: tap [SAVE], page 5 of 5; in BUILD: tap [SAVE], turn SELECT +4 · applies to: all tracks
<!-- /manual:where-out -->

<!-- manual:covers page-tools a334ceb82b64 -->

**For:** emptying the track's sequence, resetting its sound, or clearing the song. Turn a knob, then [OCT+] does it.

| Knob | On the screen | What it does |
| --- | --- | --- |
| K1 | `PAT` `CLEAR` | Clears the track's sequence; asks first (`CLEAR T1 SEQUENCE?`). |
| K2 | `SOUND` `INIT` / `CLEAN` | `INIT`: the sound back to its start (`INITIALIZE SOUND?`, then `SOUND INIT`). `CLEAN`: the same without effects and modulation (`NO FX, NO MOD`). |
| K3 | `SEC` `DELETE` | Has nothing to delete in Caravel: always `NOTHING TO DELETE`. |
| K4 | `SONG` `CLEAR` | Has nothing to clear in Caravel: always `NOTHING TO CLEAR`. |

[OCT-] cancels. Caravel has no songs: `SEC` and `SONG` are left over from the firmware Caravel grew from. To play
one project after another, load it while the music runs (`LIVE LOAD`, [21.4](21-system.md#214-audio-speaker-usb-click-and-tuning)).

<!-- maintainer: owner question "where are songs and sections explained" (2026-12-09): nowhere, because there are none.
     Song/Chain was removed in Caravel 1.0 (README "absent, as are Song/Chain"; params.c has no SONG page since
     27d84e65); ui.c act_ready returns 0 for TOOLS columns 3 and 4, so SEC DELETE and SONG CLEAR can only say NOTHING
     TO DELETE / NOTHING TO CLEAR. Reported as a firmware finding (dead controls), not fixed. -->

<!-- manual:example
in BUILD, tap SAVE, turn SELECT +4, wait 2000 -> "PAT" and "SOUND" and "SEC" and "SONG" and "ERASES AND RESETS - OCT+ DOES IT"
in BUILD, tap SEQ, turn K2 +1, tap SAVE, turn SELECT +4, turn K1 +1, tap OCT+ -> "CLEAR T1 SEQUENCE?"
in BUILD, tap SAVE, turn SELECT +4, turn K1 +1, tap OCT+ -> "NOTHING TO CLEAR"
in BUILD, tap SAVE, turn SELECT +4, turn K2 +1, tap OCT+ -> "INITIALIZE SOUND?"
in BUILD, tap SAVE, turn SELECT +4, turn K2 +1, tap OCT+, tap OCT+ -> "SOUND INIT"
in BUILD, tap SAVE, turn SELECT +4, turn K2 +5, tap OCT+ -> "CLEAN INIT SOUND?" and "NO FX, NO MOD"
in BUILD, tap SAVE, turn SELECT +4, turn K3 +1, tap OCT+ -> "NOTHING TO DELETE"
in BUILD, tap SAVE, turn SELECT +4, turn K4 +1, tap OCT+ -> "NOTHING TO CLEAR"
-->

<!-- manual:screens -->
<!--
For the maintainers, not the reader: the screens of this chapter (screen reference docs/manual/screens/).
- SAVE (screens/play-save.md): PLAY area SAVE.
- PROJECT (screens/page-project.md): BUILD page in the SAVE family.
- USER (screens/page-user.md): BUILD page in the SAVE family.
- PRESETS (screens/page-presets.md): BUILD page in the SAVE family.
- PHRASES (screens/page-phrases.md): BUILD page in the SAVE family.
- TOOLS (screens/page-tools.md): BUILD page in the SAVE family.
-->
<!-- /manual:screens -->
