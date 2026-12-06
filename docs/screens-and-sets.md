<!-- SPDX-License-Identifier: GPL-3.0-only -->
<!-- Copyright (C) 2026 bonszaimusic -->
# Screens, page strip and sets (Caravel 2.0)

How the 2.0 screens are built and how to choose which pages PLAY shows. The pictures are rendered by the firmware itself (the emulator build of this release). Other pages of the guide still use the older names of controls where the gesture did not change: the menu reference is [menus-and-pages.md](menus-and-pages.md).

![PLAY, SOUND page](tutorials/img/one-sound.png) ![BUILD, LFO page](tutorials/img/one-lfo.png)

## The header

- **PLAY** names the selected sound: the engine on the first row, the preset below it. Four small **engine symbols** show the four tracks; the selected track is marked. The tempo stands at the right. There is no track footer any more.
- A **capture chip** (bars of the loop) appears in the header while a CAPTURE loop exists.
- The **harmony progress bar** (when a HARMONY progression runs) sits under the two name rows.
- **BUILD** carries a violet BUILD tag and names the sound of the selected track too. An orange chip **IN PLAY** or **NOT IN** says whether the page you are looking at is part of the PLAY set that is active.
- The header **trembles** while the master limiter works hard: turn a level down.
- Colours: **orange is global** (everything that belongs to the whole project), **cyan or white is the selected track**.

## The page strip

The strip at the bottom is at the same height on every page. It shows the **set chip** (for example `1 ALL`), the page names of the area you are in (the current one marked, with a position bar under it) and arrows when more pages exist. An area with one page shows that page as its only tab. A page has one name; texts and numbers that a picture already shows are not repeated. Numbers replace a name while you turn the knob.

A chip names its choice in full (for example FOLLOW). A frame with **NO EFFECT** says that a setting makes no sound in the present state, for example SEM STATE under a band-pass or high-pass filter.

## Sets: what PLAY shows

BUILD always has every page. PLAY shows the pages of one of four **sets**:

| Set | Content |
| --- | --- |
| **ALL** | every page of BUILD |
| **LEAN** | two key pages per area, every SOUND page of the engine, MOVE with LFO 1, RANDOM and ELASTIC |
| **MY 1**, **MY 2** | start as ALL; you decide which pages stay |

The first page of every area is always in PLAY. These sets replace ESSENTIAL / AMBIENT / FULL and the PLAY LAYOUT menu of 1.x.

- **Choose the set:** in PLAY, tap HOME for the LEVELS screen. The card **PAGES IN PLAY** shows the four sets; K1 to K4 pick one. Any other input closes the screen.
- **Edit MY 1 or MY 2:** make it the active set, go to BUILD and open a page. OCT+ puts the page in or out of the set; the chip **IN PLAY** / **NOT IN** is the button.
- **Reset an edited set:** on the LEVELS screen press OCT+ while the set is chosen.

ALL, LEAN and the two MY sets are stored with the settings of the unit, not in a project.

## STASIS pages

SETUP shows **CAPT** and **HISTORY** in the corners around the dial. HISTORY (the recorded length) changes with the next capture; the corner shows which tier is recording now. REGION, TEXTURE and the other STASIS pages keep their layout. See [release-120.md](release-120.md) and [release-121.md](release-121.md).

## WET / MIX per track

The BUILD SENDS page (and PLAY SPACE, SENDS) has **WET** on K3 and **MIX** on K4 beside DIST (K1) and CHO (K2). WET crossfades the direct sound against the effect; MIX divides the effect between the creative send (delay, STASIS) and the reverb. A track stays in the old PARALLEL mix, which sounds as in 1.2.x, until you turn WET or MIX on it; the first turn switches it over without a click. The FX MODE page has no DRY card any more. Details: [WET_DRY_2026-12-06.md](WET_DRY_2026-12-06.md).

## What did not change

HOME held for one second switches PLAY and BUILD; the families (EDIT, ENV, LFO, SCL, FX, GLO, ARP) and the K1-K4 knobs work as before, and the project format is FORMAT 2, so projects of 1.x load. See [release-200.md](release-200.md) for everything that is new in 2.0.
