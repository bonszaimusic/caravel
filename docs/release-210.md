<!-- SPDX-License-Identifier: GPL-3.0-only -->
<!-- Copyright (C) 2026 bonszaimusic -->
# Caravel 2.1.0

Released 2026-12-08. [Downloads](https://github.com/bonszaimusic/caravel/releases/tag/v2.1.0). The checks are listed at the end, including what has not been run.

## What is new

### The LOOP page (PLAY, tap SEQ)

- The captured loop large, with the notes the next REC would add outlined. Before, a tap on SEQ paused the loop and holding SEQ cleared it, which was easy to do by mistake. With SEQ held: **D** pause / run, **E** undo, **G** clear.
- **PLAY** plays all of the loop or a part of it (16 bars down to a quarter bar), **FROM** sets where the part starts, **ROTATE** shifts the loop against the bar in eighth notes, **QUANT** as before. Nothing is removed from the take.
- A cleared loop comes back with E, or with SAVE held. SAVE held undoes the last sound load in PLAY too.
- QUANT no longer refuses a whole loop for one note that collides with itself.

### Saved with the project

- The **loops** of all four tracks, with PLAY, FROM, ROTATE, QUANT and pause.
- **ELASTIC's springs**: which controls have one and how each is set.
- Both come back with LOAD, RESTORE LAST and the USB backup, also on LOAD while playing. **INIT** now clears the loops.

### Harmony

- **A progression of 1 to 8 chords**, each with its own ROOT, SCALE and BARS, on one **PROGRESSION** page. An own scale per chord lets a progression move between keys.
- **Play a chord in:** hold SEL on that page and grip it on the keys or over MIDI.
- **RETRIG** where it was missing (a chord from HARMONY, a key from another track), offered only where it does something.
- Clearer pages and several fixed control and display faults. LEAN shows the harmony pages in PLAY.

### ARP

- The ARP stays on the sequencer's grid. Before, it fell behind within each bar and was pulled back at the bar line.
- ARP swing delays the off-beats like the sequencer's, and GLO's swing reaches the ARP.

### Step entry

- A track set to a chord from HARMONY could get random notes written into its steps while there was no chord (HARMONY off); a track with several voices lost the step. The keys now write nothing there. 2.0.0 and older have this fault.

### Screens

- The four action keys (D E F G) look the same everywhere, in one violet row with their letters.
- On PLAY SENDS with STASIS, FX held means D freeze, E new source, F release.
- FILTER is drawn in the track colour; the effects that act on the whole mix are orange.
- Less flicker and cleaner redraws; each MIXER row carries the picture of its engine.

### Performance

- ENSEMBLE and DRONE need less work per sample for the same output; STASIS grains rest when there is nothing to hear.

The full list is in the [changelog](../CHANGELOG.md).

## Project format: read this before saving

- Projects of 2.0 and 1.x load.
- A progression with an **own scale** or with another number of chords than before does **not load** on 2.0.0 and older.
- Older firmware ignores the saved loops and springs, and saving the project there drops them.
- A project that uses **swing with the ARP** sounds different.
- Keep a backup before saving with 2.1 if you may go back.

## Checks

- **Run locally:** `tools/ci.sh pr` (host tests with sanitizers, target build and budgets, emulator, fuzzing); the CHORD EXT fuzzer also with all of its 141 seeds.
- **Run by the owner on an FM-1:** test builds during development, up to 2.0.0-loop-test23: loops and springs saved and loaded, ARP timing, ROTATE reported as working. Not every item above was checked one by one, and the step entry fix came after test23.
- **NOT RUN:** the release package on an FM-1 and its update path; restoring a USB backup with loops over real USB; a CPU reading.
- **Not available:** hosted CI.
