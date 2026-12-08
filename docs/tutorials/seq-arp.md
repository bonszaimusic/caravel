<!-- SPDX-License-Identifier: GPL-3.0-only -->
<!-- Copyright (C) 2026 bonszaimusic -->

# Notes, sequencer, ARP and CAPTURE

Caravel **2.1** · BUILD / PLAY controls.

> **In 60 seconds** BUILD holds the step sequencer. In PLAY, run transport, play keys or MIDI, then REC captures the recent notes.

## 1. Sequence in BUILD

Tap SEQ to reach the step pages. STEP, DETAIL and AUTOMATION use the familiar grid. Select a step and play keys to enter notes; use DETAIL for gate, chance, conditions and ratchets. SEQ + REC selects step recording. PLAY controls transport. Caravel has no Song or Chain mode.

![STEP](img/one-step.png)

## 2. Use ARP

Tap ARP and choose a mode, rate, octave span and gate. Hold some keys or send MIDI notes to provide anchors. ARP generates notes from those anchors. LATCH can keep the input after release; panic clears stuck performance state.

While the transport runs, the ARP plays on the sequencer's grid: a new chord sounds at once and then falls into step, the note order runs on across bars, and a new RATE settles at the next bar. ARP **SWG** and GLO **SWG** delay the off-beats, as in the sequencer.

## 3. Capture what you played

In PLAY, start transport and play notes on the keys or through **USB MIDI IN or TRS MIDI IN**. REC takes the last 1, 2, 4, 8, 16 or 32 bars (the LENGTH you chose) into the selected track's loop. Another REC overdubs new live input. The four tracks have independent loops; selecting another track does not erase them. For PAIR, the owner track holds the loop.

![The LOOP page](img/one-capture.png)

CAPTURE stores raw note, velocity, timing and physical key/note-off, before HARMONY and CHRD. It does not store audio, MIDI pedal/CC automation, ARP output or its own playback. The loop passes through the current ARP, LATCH and harmony settings when played. Changing harmony can therefore change the same captured gesture.

## 4. Pause, clear and capacity

Tap SEQ in PLAY for the LOOP page; hold SEQ for its actions (D pause / run, E undo, G clear). Stop transport to pause clock-driven playback. There are at most 128 events per loop, including note-offs. A take that cannot fit is refused as FULL, keeping the previous loop. A project SAVE keeps the loops, and the USB backup carries them.

[Detailed CAPTURE walkthrough](capture.md) · [MIDI routing](midi-sync.md) · [HARMONY and CHORD EXT](harmony-live.md)
