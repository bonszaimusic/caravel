<!-- SPDX-License-Identifier: GPL-3.0-only -->
<!-- Copyright (C) 2026 bonszaimusic -->

# HARMONY and live CHORD EXT

Caravel **2.1** · BUILD / PLAY controls.

> **In 60 seconds** Tap SCL. On HARM, K1 MODE says what the track does with harmony; PROGRESSION holds the chords. Turn HARMONY on to hear them.

## 1. What a track does: the HARM page

In BUILD tap **SCL** (in PLAY it opens HARM). Tapping SCL goes round the harmony pages; SELECT steps through them and stops at the ends. Only the pages that make sense for the track are there. On **HARM**, K1 **MODE** chooses:

| MODE | The track | Further knobs on HARM |
|---|---|---|
| **NOTES** | plays what you play, with its own key | |
| **FOLLOW** | follows the HARMONY chord | K4 RETRIG |
| **CHORD** | turns one key into a chord | K2 FROM: **KEY** (the track's own key) or **HARM** (the progression); with KEY, K3 the chord shape; K4 voicing |
| **EXT** | takes added notes from a chord source | K2 CHORD SRC, K3 EXT, K4 OCT |
| **CUSTOM** | a mix of settings from an older project, kept until you choose a mode | |

The **KEY** page has K1 KEY FROM (OWN or T1–T4), K2 ROOT, K3 SCALE and K4 QUANT. A track that follows the progression has no key of its own: there, ROOT and SCALE set the HARMONY key.

## 2. The progression

Turn HARMONY on under **GLOBAL HARMONY**. The progression runs with the transport; by itself it starts no notes.

![The PROGRESSION page](img/one-progression.png)

### The PROGRESSION page

One chord at a time: its name above one octave (filled keys = chord notes, dot = root, short line = also fits the scale). A progression has 1 to 8 chords; a new project has 2.

| Knob | Does |
|---|---|
| K1 CHORD | picks the chord (the arrows show where K1 can still go) |
| K2 ROOT | its root |
| K3 SCALE | **KEY** = the chord comes from the HARMONY key; any other scale gives this chord its own, with all twelve roots |
| K4 BARS | 1, 2, 4 or 8 bars |

**Add a chord:** turn K1 past the last one, then turn K4 right (NEW). **Delete:** turn K4 below 1 BAR (DEL) and press OCT+; OCT- or turning K4 back cancels. The only chord stays.

**Play a chord in:** hold SEL on this page and grip the chord on the FM-1 keys or an external MIDI keyboard. ROOT and SCALE of the shown chord are set (on the free place: a new chord). You hear exactly what you grip, with the track's sound and octave: its scale, transpose, chord mode and HARMONY follow are left out for as long as SEL is held (LATCH stays and a running take records the notes; with ARP on, the ARP plays as it always does, with the track's scale, transpose and follow); the quick map stays closed; the knobs keep their page functions. Major, minor, dominant seventh and diminished chords work, inversions too. Augmented, sus and fifth chords cannot be stored: **NOT SET**.

Example for changing keys: C with SCALE KEY, D# with MIN, G# with MIN.

A project with an own scale, or with a number of chords older firmware cannot store, does not load on Caravel 2.0.0 and older.

## 3. Give a track extensions

Set the follower's **MODE** to **EXT**. **CHORD SRC** is **HARM** or **T1–T4**, **EXT** is **7 / 7+9 / 7+9+13**, and **OCT** places the result −2 to +2 octaves. The **EXT DETAILS** page shows the same three and, on K4, the resulting notes (read-only).

![EXT on the HARM page](img/one-chordext.png)

HARM uses the progression's chord. T1–T4 use real keys or incoming MIDI played on that source track. Play a complete chord there, then play a note, ARP or sequence on the follower. A source changes the follower's available notes; it never starts a silent follower.

## 4. Read the status

WAIT means no usable live chord yet; WAIT BUS means HARMONY is off. AMBIG / KEPT keeps the previous recognized chord. N/A identifies an ineligible source, including a self-source, another EXT follower or a PAIR follower. A muted source can still conduct.

Live input collects Note-Ons over a gap of about 30 ms, with a roughly 100 ms hard cap. Release and sustain do not clear the remembered chord. Held notes from a previous chord are not added to a new gesture: a legato change with only two new notes may be ambiguous. ARP, SEQ and CAPTURE output do not teach a live source.

## 5. Retrigger or wait

RETRIG says whether notes you are still holding follow a change at once. It is offered only where it does something:

| Track | RETRIG | With it on |
|---|---|---|
| FOLLOW (K4 on HARM), EXT, CHORD from HARM | OFF / **HARM** | held notes are rebuilt when the progression changes chord |
| KEY FROM T1–T4 | OFF / **SCALE** | a new key of the source moves held and latched notes into it and strikes them again |

ARP and sequencer use the new chord at their next note in any case. A change of source and a project load reset the live memory to WAIT. STOP and panic discard an unfinished gesture.

[CAPTURE and ARP](seq-arp.md) · [MIDI](midi-sync.md)
