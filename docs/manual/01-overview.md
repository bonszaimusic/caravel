<!-- SPDX-License-Identifier: GPL-3.0-only -->
<!-- Copyright (C) 2026 bonszaimusic -->
# 1 Overview

<!-- manual:toc -->
**Contents**

- [1.1 Introduction](#11-introduction)
- [1.2 How to use this manual](#12-how-to-use-this-manual)
- [1.3 Hardware overview](#13-hardware-overview)
- [1.4 Glossary of terms](#14-glossary-of-terms)
- [1.5 Architecture](#15-architecture)
- [1.6 Starting with projects](#16-starting-with-projects)
- [1.7 Display and control conventions](#17-display-and-control-conventions)
- [1.8 Key conventions](#18-key-conventions)
<!-- /manual:toc -->

<!-- manual:summary -->
What Caravel is, the hardware, the words this manual uses, projects and how to read the screen.
<!-- /manual:summary -->

This chapter introduces Caravel and the device it runs on. It explains the words and the notation the rest of the manual
uses. Read it first; the other chapters build on it.

## 1.1 Introduction

Caravel is firmware for the M-VAVE FM-1. It turns the small keyboard into an instrument with **four tracks**. Each track
has its own sound and its own sequence, and all four play at the same time.

A **sound** is made by an **engine**: a way of making sound, such as an analog-style synthesizer or a drone. Every engine
comes with ready-made sounds, its **presets**. When you switch Caravel on for the first time, the four tracks already have
an engine and a preset each:

| Track | Engine | Preset |
| --- | --- | --- |
| T1 | ANALOG | ACID |
| T2 | SEM | SEM BRASS |
| T3 | DRONE | STILL AIR |
| T4 | ENSEMB | VINTAGE STRINGS |

Caravel starts in **PLAY**. On a new device a screen called **TWO LEVELS** explains PLAY and BUILD. Press any key to
close it. You can open it again in PLAY with a tap on [HOME].

## 1.2 How to use this manual

The chapters come in three groups. **Getting started** (chapters 1 to 3) explains the instrument and walks you through
it: read it in order. **By button** (chapters 4 to 12) has one chapter for each button. Each of these chapters first
describes what the button does in PLAY, page by page, and then what BUILD adds that PLAY does not have. So whatever you
look for, start at the button you would press. **Reference** (chapters 13 to 21) has one chapter per engine, the
connections, the system and, at the end, a **quick reference** of all shortcuts.

The manual writes controls like this:

| Written | Means |
| --- | --- |
| [SEQ] | a button, by the name printed on it. The screen writes buttons the same way, for example `HOLD [SEQ] QUICK`. |
| tap [SEQ] | press the button and let go at once. |
| hold [SEQ] | press the button and keep it down. Let go when you are done. |
| long press [HOME] | hold the button for about one second, then let go. |
| KNOB 1, K1 | one of the four knobs right of the screen. The screen writes them K1 to K4. |
| F3, C#4 | a key, by its note. The keys run from F3 on the left to G5 on the right. |
| `SEQUENCE CLEARED` | a text on the screen, exactly as the screen shows it. |

What this manual says is checked against the firmware named at the end of each chapter.

## 1.3 Hardware overview

<!-- manual:device front
in BUILD
MASTER | MASTER | The overall volume.
SELECT | SELECT | Steps through the pages of a group, for example from STEP to the next page of the sequencer.
PRESETS | PRESETS | Chooses the preset (the sound) of the selected track.
ALGORITHM | TRACK | Chooses the track in BUILD.
OCT | OCT- / OCT+ | Confirm and cancel on many pages: the footer says what they do there.
SCREEN | SCREEN | Shows the page you are on (see 1.7).
KNOB 1-4 | KNOB 1-4 | Change the four values the page shows.
PAGES | PAGE BUTTONS | Tap to open a page, hold for a quick layer.
TRANSPORT | PLAY · REC | Start and stop, and record.
KEYS | KEYS | Play notes. In a quick layer they run that layer's tools.
-->

<!-- manual:device-out front: written by tools/manual.py update; never edit by hand -->
![The front of the device, with numbered controls](img/dev-front.svg)

| | Control | What it is |
| --- | --- | --- |
| **1** | MASTER | The overall volume. |
| **2** | SELECT | Steps through the pages of a group, for example from STEP to the next page of the sequencer. |
| **3** | PRESETS | Chooses the preset (the sound) of the selected track. |
| **4** | TRACK | Chooses the track in BUILD. |
| **5** | OCT- / OCT+ | Confirm and cancel on many pages: the footer says what they do there. |
| **6** | SCREEN | Shows the page you are on (see 1.7). |
| **7** | KNOB 1-4 | Change the four values the page shows. |
| **8** | PAGE BUTTONS | Tap to open a page, hold for a quick layer. |
| **9** | PLAY · REC | Start and stop, and record. |
| **10** | KEYS | Play notes. In a quick layer they run that layer's tools. |
<!-- /manual:device-out -->

The printed names on the device are the ones this manual uses. Two differ from what the screen writes: the knob
**ALGORITHM** is written `ALGO`, and the button **SCL** is called [SEL] in this manual (the screen writes both `[SEL]` and
`[SCL]`).

## 1.4 Glossary of terms

| Term | Meaning |
| --- | --- |
| Area | In PLAY, what a button opens: four values to play with KNOB 1 to 4. |
| BUILD | The level for making things: sounds, sequences and projects. See chapter 2. |
| Capture | Keeping what you just played as a loop, with [REC]. See chapter 11. |
| Engine | The way a track makes sound, for example ANALOG or DRONE. See chapter 8. |
| Fill | A variation the sequence plays while you hold E4 in GLO SET. See chapter 9. |
| Flag | A mark on a step that changes how it plays: `ACC`, `SLD` or `A+S`. See chapter 11. |
| Footer | The bottom line of the screen: hints such as `OCT+ SAVE`. |
| FX HOLD | Effects you play on the keys while you hold [FX] in BUILD. See chapter 4. |
| Header | The top line of the screen: level, track, page name and messages. |
| Level | PLAY or BUILD. Hold [HOME] for one second to switch. |
| Loop | A short phrase Caravel repeats, made from what you played. |
| Message | A short text in the header after you did something, for example `STEP CLEARED`. |
| Mute, solo | Silence a track, or let only one track play. Hold [GLO] in BUILD. See chapter 9. |
| Overdub | Adding notes to a loop that is already there: tap [REC] again. See chapter 11. |
| Page | One screen of settings in BUILD, for example STEP or ENV. |
| Preset | A ready-made sound of an engine, for example ACID. |
| Project | Everything at once: the four tracks, their sounds and sequences. There are four project slots, A to D. |
| Quick layer | What a button does while you hold it in BUILD: its keys and knobs become shortcuts. |
| Rest | A step without a note. To clear, delete or remove a note from a step, see chapter 11. |
| Sequence | The row of steps a track plays, 16 at first. |
| Step | One place in a sequence. It holds a note or is a rest. |
| Track | One of the four parts of Caravel, T1 to T4. Each has its own sound and sequence. |
| Undo | Hold [SAVE] after a change: `UNDO/REDO T1`, in PLAY and BUILD. After such a change BUILD's header says `HOLD [SAVE] UNDO`; PLAY shows the same words at the foot of the page. |

## 1.5 Architecture

Caravel has **four tracks**. Each track has:

- an **engine** and one of its **presets**, which make the sound (chapter 8 and chapters 13 to 19);
- a **sequence** of steps (chapter 11);
- its own envelope and modulation (chapters 6 and 7).

The four tracks share the effects, the harmony and the tempo (chapters 4, 5 and 9). A **project** keeps all of this
together.

You work on two **levels**. **PLAY** is for performing: turn knobs, capture loops, play effects. **BUILD** is for making
things: choose and edit sounds, write sequences, save projects. Chapter 2 explains both.

## 1.6 Starting with projects

Everything you make lives in a **project**: the four tracks, their sounds and their sequences. There are four project
slots, A to D. Tap [SAVE] to save the project you are working on. Chapter [3 First steps](03-first-steps.md) walks
through it, and chapter [12 SAVE and HOME](12-save.md) explains the save pages.

## 1.7 Display and control conventions

The screen has three parts:

<!-- manual:figure screen-parts
in BUILD
BUILD | The level you are in: BUILD or PLAY.
T1 | The selected track.
TRACKS | The name of the page.
ANALOG | The middle: the page itself. Here, HOME lists the four tracks with their engines and presets.
HOME HOLD 1 SECOND: PLAY | The footer: a box with a button's name, and what that button does.
-->

<!-- manual:figure-out screen-parts: written by tools/manual.py update; never edit by hand -->
![The screen, with numbered marks](img/fig-screen-parts.svg)

| | On the screen | What it is |
| --- | --- | --- |
| **1** | `BUILD` | The level you are in: BUILD or PLAY. |
| **2** | `T1` | The selected track. |
| **3** | `TRACKS` | The name of the page. |
| **4** | `ANALOG` | The middle: the page itself. Here, HOME lists the four tracks with their engines and presets. |
| **5** | `HOME HOLD 1 SECOND: PLAY` | The footer: a box with a button's name, and what that button does. |
<!-- /manual:figure-out -->

- **The header** at the top: the level you are in (PLAY or BUILD), the selected track (T1 to T4), the page's name, and
  short messages after you did something, such as `SEQUENCE CLEARED`.
- **The middle**: the page itself. At the bottom it shows what KNOB 1 to 4 change (`K1` to `K4`).
- **The footer** at the bottom: hints. A small box with a button or key name is followed by what it does. For example
  `HOME` `HOLD 1 SECOND: PLAY` means: hold [HOME] for one second to go to PLAY.

Buttons do two things. A **tap** opens a page. A **hold** opens a quick layer in BUILD: while you hold the button, the keys
and knobs do its shortcuts, and the screen shows a map of them. If you only tap a button that has a quick layer, the
header reminds you, for example `HOLD [SEQ] QUICK`.

## 1.8 Key conventions

The 27 keys run from **F3** on the left to **G5** on the right: 16 white keys and 11 black keys. This manual names a key by
its note. Normally the keys play notes. In a quick layer they run tools instead, and the screen shows each tool's name.
In SEQ TOOLS, for example, F3 clears the sequence.

<!-- manual:example
in BUILD -> header "TRACKS" and "ACID" and "SEM BRASS" and "STILL AIR" and "VINTAGE STRINGS"
in BUILD -> header "T1"
in BUILD, turn ALGO +1 -> header "T2"
in BUILD, turn PRESETS +1 -> "SINE KEY"
in PLAY -> header "PLAY"
in PLAY, tap HOME -> "TWO LEVELS" and "HOLD 1 SECOND" and "SWITCHES BUILD AND PLAY"
in BUILD -> "HOME" and "HOLD 1 SECOND: PLAY"
in BUILD, tap SEQ -> "HOLD [SEQ] QUICK"
in BUILD, hold SEQ, F3 -> "SEQUENCE CLEARED"
in BUILD, tap SEQ, turn SELECT +1 -> "PROB" and "2/3"
-->

<!-- manual:screens -->
<!--
For the maintainers, not the reader: the screens of this chapter (screen reference docs/manual/screens/).
none
-->
<!-- /manual:screens -->
