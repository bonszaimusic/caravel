<!-- SPDX-License-Identifier: GPL-3.0-only -->
<!-- Copyright (C) 2026 bonszaimusic -->

# CAPTURE: record live notes into four loops

Caravel **2.1** · PLAY layer · performance loops, saved with the project.

> **In 60 seconds** Start PLAY/transport, play some notes on the panel or via USB/TRS MIDI IN, then tap **REC**. That track now loops what you played. A second REC adds a new live take. Tap **SEQ** to see the loop large; hold SEQ for its actions: **D** pause / run, **E** undo, **G** clear.

## 1. First loop: play, then capture

Enter PLAY by holding HOME for one second. Start transport with **PLAY** (or a working external MIDI clock/START), select a track, and play a short phrase. **Tap REC** to take the recent notes retrospectively. CAPTURE creates a loop of the chosen length; you do not need to arm a conventional step-recording lane before playing.

![The LOOP page with a two-bar loop](img/one-capture.png)

CAPTURE records *live note input* from panel keys and incoming USB/TRS MIDI notes while the transport runs. It keeps raw pitch, velocity, note-on/off timing and track ownership. It does **not** sample audio, and it does not record ARP output, sequencer playback or its own loop output.

## 2. Choose a length independently for each track

On the LOOP page (tap **SEQ**, or **hold REC**) of a track without a loop, turn **K1** to select **1, 2, 4, 8, 16 or 32 bars** for the *next new loop on the selected track*. Each track remembers its own LENGTH selection (initially two bars); the display identifies the track. Holding REC to look is not a capture.

A loop's length is fixed after it has been taken (you can play a shorter part of it, see below). To record another length, clear **only that track's** loop first and then set the new length. For example, T1=32, T2=8, T3=4 and T4=1 bars can run simultaneously. If no valid clock is running, CAPTURE reports **NO CLOCK: PRESS PLAY**.

## 3. Overdub rather than replacing the loop

With an existing loop playing, play additional notes live and tap **REC** again. CAPTURE adds only the newer live gestures to the same loop, preserving its length. It does not copy previous overdubs or its own playback into the live input ring.

If there is no new input, the screen may show **NOTHING TO CAPTURE** or **NOTHING TO ADD** instead of inserting silence. The live buffer holds up to 32 bars of raw input (limited by its event capacity), so recording is retrospective.

## 4. Four tracks, PAIR and playback

Each of the four tracks can have its own independent CAPTURE loop. Switching the selected track does not erase the other loops. If **PAIR** is active, the pair's **owner track** holds the captured input; recording from the follower still addresses that owner's loop.

The captured notes play back through the *current* track routing. Therefore **ARP, LATCH, CHRD and HARMONY** can change what you hear without changing the raw loop. For example, record a simple three-note gesture, then change the HARMONY chord and listen to the same loop follow the new context. CAPTURE playback itself cannot teach a live CHORD EXT source.

## 5. The LOOP page

**Tap SEQ** in PLAY. The page shows the selected track's loop with its bar numbers and the head. Notes you have played since the last take are **outlined**: that is what the next REC would add. Without a loop it shows what the next take would be, as you play. **HOLD REC** shows the same page for as long as it is held. HOME, or another page button, leaves it; SELECT does nothing there.

| Knob | With a loop | Without a loop |
|---|---|---|
| K1 | **PLAY**: all of the loop, or 16 bars down to 1/4 bar of it | **LENGTH** of the next take |
| K2 | **QUANT** | |
| K3 | **FROM**: where the part starts (bar, or bar.beat under one bar) | |
| K4 | **ROTATE**: the loop shifted against the bar, in eighth notes, round and round (+3/8 later, -1/8 earlier, 0 as recorded) | |

PLAY, FROM and ROTATE remove nothing from the take: the notes outside the part are only silent (grey), turning PLAY back brings all of it back and ROTATE 0 is the loop as you played it. With a part chosen, ROTATE moves the notes through it. FROM stays where you set it when you change PLAY; only a part that would run past the end of the loop starts earlier for as long as it does.

QUANT always applies. Where the same note would sound twice at once, it ends as the next one starts, and two on the same step become one; the take itself is not changed. A change is heard from the next bar line. An overdub made while a part plays lands where you heard it.

## 5a. Pause, clear, undo and external clock

The row of keys on the page shows the actions. **Hold SEQ** and press **D** pause / run, **E** undo (a cleared loop comes back), **G** clear that track's loop and live history. Holding SEQ alone changes nothing. **Hold SAVE** also brings a cleared loop back (in PLAY or BUILD; hold SAVE again to clear it again). The live history does not come back, and the cleared loop is gone for good once you capture a new one on that track. Without a newer cleared loop, held SAVE undoes the last sound load, in PLAY as in BUILD. Stopping transport pauses clock-driven playback and releases the loop's sounding notes. MIDI STOP and clock loss can pause loops as well; restarting transport can resume a waiting loop, but a manually paused loop stays paused until you resume it.

Do not confuse **BUILD / SEQ** (step sequencing) with **PLAY / SEQ** (the CAPTURE loop).

## 6. Understand the capacity limit

Each loop stores up to **128 events per track**, and a complete note normally needs **two events** (note-on and note-off). Consequently, 128 events are *not* 128 independent notes; at most roughly 64 complete notes fit per loop. A dense take can fill the space early. The **FULL / LOOP FULL** warning rejects an overflowing take or overdub and preserves the existing loop; CAPTURE must not create a partial set of stuck or missing note-offs.

Try a sparse motif first. If you need to change its length or simplify an overcrowded loop, clear it and capture a fresh take.

## 7. Loops are saved with the project

A project **SAVE** keeps the loops of all four tracks with their length, PLAY, FROM, ROTATE, QUANT and whether you paused them; **LOAD** brings them back, and RESTORE LAST brings back the loops you had at power-off. A loaded loop waits for the transport and starts with the steps, at its bar 1. A project without loops leaves the loops that are playing as they are; a project with loops replaces all four. **INIT** clears all four loops. **LOAD while playing** is queued as before and the loops change with the steps, at the end of track 1; ELASTIC springs follow at once.

The loops share the project's space. If a project is so full that a loop does not fit, the project is saved anyway and the display says **SAVED / LOOP TOO BIG**; the selected track's loop goes in first. Firmware without this feature ignores the saved loops, and saving the project there drops them. The USB backup takes them along: those saved with projects A–D and those playing now. Restored onto firmware without this feature, everything else comes back and the loops stay in the file. The live history (notes played but not captured) is not saved.

[Sequencer and ARP](seq-arp.md) · [HARMONY and CHORD EXT](harmony-live.md) · [MIDI routing and clock](midi-sync.md) · [PLAY and BUILD](basics.md)
