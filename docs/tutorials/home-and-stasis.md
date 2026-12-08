<!-- SPDX-License-Identifier: GPL-3.0-only -->
<!-- Copyright (C) 2026 bonszaimusic -->

# STASIS: hold a sound and play its grains in Caravel 2.1

Caravel **2.1** · BUILD / PLAY controls.

> **In 60 seconds** Tap FX, set FX MODE to **STASIS**, send a track with WET and MIX, play something, then hold FX on SENDS and press **D** to freeze it.

STASIS records the last few seconds of what you send it and plays them back as small overlapping pieces (grains). It holds **audio**; [CAPTURE](capture.md) holds **notes**.

## 1. Switch it on

Tap **FX** in PLAY and go to **FX MODE**. K1 **MODE** chooses **STASIS** or **DELAY**: they share the same memory, so one of them runs. K2 **FEED** is how much of the grains goes on into the reverb.

## 2. Send a track into it

On **SENDS**, K3 **WET** turns the track from its direct sound towards the effect, and K4 **MIX** divides the effect between STASIS (**STS**) and the reverb (**REV**). The bar shows the three parts. A track keeps the plain parallel mix until you turn one of the two.

![SENDS with the STASIS keys](img/one-sends.png)

## 3. Freeze, new source, release

On **SENDS**, hold **FX**:

| Key | Does |
|---|---|
| **D** FRZ | freeze: the recording stays as it is; again: live |
| **E** NEW | hold for about a second: a fresh recording |
| **F** REL | release: the grains ring out |

After a release, freeze or new source starts it again. On other pages FX held opens the effect map, where the same actions are on B4, C5 and D5.

## 4. REGION: which part is played

**POS** slides the window along the recording, **LEN** sets its width, **RVRS** plays the grains backwards.

![REGION](img/one-region.png)

## 5. TEXTURE: how it sounds

**GRN** is the grain length (23, 46, 93 or 186 ms). **STR** is how loud STASIS is; at 0 you hear nothing of it, not even through FEED. **MOTN** scatters the grains across the window; at 0 they start at a fixed place. **TONE** shapes the brightness.

![TEXTURE](img/one-texture.png)

## 6. SETUP

**HISTORY** chooses how much is recorded: 1.5, 3.0 or 5.9 seconds (longer means a lower capture rate and a darker sound). A change starts a new recording, so release a held one first. **CAPT** shows LIVE or HOLD, as the freeze key does.

## Where to go from here

Start with a pad at a low level, freeze it, then play over it with a second track that is not sent to STASIS. The recorded audio is not saved with a project.

[Performance](home-performance.md) · [CAPTURE](capture.md) · [Basics](basics.md)
