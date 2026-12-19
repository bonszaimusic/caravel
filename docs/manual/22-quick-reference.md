<!-- SPDX-License-Identifier: GPL-3.0-only -->
<!-- Copyright (C) 2026 bonszaimusic -->
# 22 Quick reference

<!-- manual:toc -->
**Contents**

  - [Global](#global)
  - [Sequencer and steps](#sequencer-and-steps)
  - [PLAY and loops](#play-and-loops)
  - [Effects, mutes and tempo](#effects-mutes-and-tempo)
  - [Projects](#projects)
<!-- /manual:toc -->

<!-- manual:summary -->
All shortcuts on one page to print.
<!-- /manual:summary -->

All shortcuts of the chapters written so far. Each row was tried on the emulator; the examples at the end run on
every change.

### Global

| Shortcut | Where | What it does |
| --- | --- | --- |
| long press [HOME] | anywhere | Switch between PLAY and BUILD. |
| tap [HOME] | PLAY | Show the TWO LEVELS screen. |
| turn ALGO | BUILD | Select the track (T1 to T4). |
| turn PRESETS | BUILD | Choose the preset of the selected track. |
| turn SELECT | BUILD | Next page of the group, for example STEP to page 2/3. |
| tap the same button again | BUILD | Next page of the group, as turning SELECT; for example [GLO]: CLOCK, then MIXER. |
| hold [SAVE] | BUILD, after a change | Undo or redo the last change of the track (`UNDO/REDO T1`). |
| hold [FX] [GLO] [SEL] [EDIT] [SEQ] [REC] | BUILD | Open that button's quick layer while held. |
| tap [SEQ] twice quickly | BUILD | Keep SEQ TOOLS open without holding; tap [SEQ] again to close. |

### Sequencer and steps

| Shortcut | Where | What it does |
| --- | --- | --- |
| tap [SEQ] | BUILD | Open the STEP page. |
| turn KNOB 1 | STEP page | Select the step. |
| turn KNOB 2 | STEP page | Set the note; on an empty step, write one. |
| turn KNOB 4 | STEP page | Set the flag: `ACC`, `SLD`, `A+S`. |
| hold [SEQ] + F5 | BUILD | Clear (remove, delete) the note of the step selected on the STEP page. |
| hold [SEQ] + F3 | BUILD | Clear the whole sequence. |
| hold [SEQ] + G3 | BUILD | Reverse the sequence. |
| hold [SEQ] + A3 / B3 | BUILD | Shift the sequence left / right. |
| hold [SEQ] + C4 | BUILD | Random notes. |
| hold [SEQ] + D4 | BUILD | COOK the notes (needs notes). |
| hold [SEQ] + F4 | BUILD | Open EUCLID: K1 hits, K2 steps, K3 rotation; [OCT+] apply, [OCT-] cancel. |
| hold [SEQ] + D5 / E5 | BUILD | Double / halve the length. |
| hold [SEQ] + G5 | BUILD | Generate a sequence. |
| hold [SEQ] + [OCT-] | BUILD | Put the sequence back as it was when you opened the tools. |

### PLAY and loops

| Shortcut | Where | What it does |
| --- | --- | --- |
| tap a button | PLAY | Open its area; tap again for the area's next group. |
| tap [SEQ], tap [PLAY], play, tap [REC] | PLAY | Capture what you just played as a loop. |
| tap [REC] again | LOOP, after playing more | Add the new notes to the loop (`OVERDUB`). |
| hold [SEQ] + D5 | LOOP | Pause the loop; again: run. |
| hold [SEQ] + E5 | LOOP | Undo the last change of the loop. |
| hold [SEQ] + G5 | LOOP | Clear the loop; hold [SAVE] to get it back. |
| turn SELECT +1 | LOOP | Page 2, VARY: K1 EUCLID, K2 VARY, K3 SHIFT, K4 FORM change the loop at every step. |

### Effects, mutes and tempo

| Shortcut | Where | What it does |
| --- | --- | --- |
| hold [FX] + a white key | BUILD | Hold that key's effect (REPEAT, REVERSE, filter, TAPE STOP, FREEZE, octaves, FLANGER, PHASER, THROW). |
| hold [FX] + F#3 G#3 A#3 C#4 | BUILD | Mute track 1 to 4 while held. |
| hold [FX] + a white key, turn PRESETS | BUILD | Give the key another effect; tap [EDIT] for its default. |
| hold [GLO] + F#3 G#3 A#3 C#4 | BUILD | Mute or unmute track 1 to 4. |
| hold [GLO] + F3 G3 A3 B3 | BUILD | Solo track 1 to 4 while held. |
| hold [GLO] + C4 | BUILD | Unmute all tracks. |
| hold [GLO] + E4 | BUILD | FILL while held. |
| hold [GLO] + F4, tapped in time | BUILD | Tap the tempo. |
| hold [GLO] + [PLAY] | BUILD | Restart. |
| hold [GLO] + [OCT+] | BUILD | Every track to its first step at the next bar. |
| hold [GLO], turn KNOB 1 to 4 | BUILD | The level of track 1 to 4. |
| tap [FX] twice quickly | BUILD | Keep FX HOLD open without holding; tap [FX] again to close. |

### Projects

| Shortcut | Where | What it does |
| --- | --- | --- |
| tap [SAVE] | BUILD | Open the save pages (PROJECT, USER, PRESET, PHRASE, TOOLS). |
| turn KNOB 4, tap [OCT+], tap [OCT+] | PROJECT page | Choose SAVE, open the name screen, save. |

<!-- manual:example
in PLAY, long press HOME -> header "BUILD"
in BUILD, hold SEQ, F5 -> "STEP IS EMPTY"
in BUILD, hold SEQ, G3 -> "REVERSED"
in BUILD, hold SEQ, F4, tap OCT- -> "EUCLID CANCELLED"
in BUILD, hold GLO, F4, F4, F4, F4 -> "200"
in BUILD, tap GLO, wait 800, tap GLO -> "PAN"
in BUILD, tap SAVE -> "PROJECT" and "USER" and "PRESET" and "PHRASE" and "TOOLS"
-->

<!-- manual:screens -->
<!--
For the maintainers, not the reader: the screens of this chapter (screen reference docs/manual/screens/).
none
-->
<!-- /manual:screens -->
