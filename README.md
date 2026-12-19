# Caravel

> ## 📖 [Caravel manual](https://bonszaimusic.github.io/caravel/manual/)
> **Every page, every knob: 23 chapters, one per button, with search, an A to Z index and a PLAY ALL / PLAY LEAN / BUILD filter.**
> **[Open the manual](https://bonszaimusic.github.io/caravel/manual/)** · [whole manual on one page (print or PDF)](https://bonszaimusic.github.io/caravel/manual/print.html) · [source](docs/manual/README.md)

Multi-engine synthesizer firmware for the M-VAVE FM-1. **Caravel 2.3.1** — [release and downloads](https://github.com/bonszaimusic/caravel/releases/tag/v2.3.1). [Classic 0.13.0](https://bonszaimusic.github.io/caravel/classic/) remains available as a frozen generation.

> **Caravel 1.x Academy (old controls); a 2.x Academy follows.** Interactive lessons with the real firmware in your browser, written for the 1.x screens: they stay frozen in the 1.x archive of the website, and the 2.x emulator does not offer them. The videos show 1.x too. **[Stage 1 · Strings before anything else](https://bonszaimusic.github.io/caravel/v1/emulator/#stage-1)** ([video](https://youtube.com/shorts/4a8ya1iPiTQ)) and **[Stage 2 · Lay CELL AIR underneath](https://bonszaimusic.github.io/caravel/v1/emulator/#stage-2)** ([video](https://www.youtube.com/shorts/QukahShkb2M)) are open, and so are **[Stage 3 · Give the sound a slow envelope](https://bonszaimusic.github.io/caravel/v1/emulator/#stage-3)** and **[Stage 4 · Add a little slow motion](https://bonszaimusic.github.io/caravel/v1/emulator/#stage-4)** ([one video for both](https://youtube.com/shorts/H4Z5J3FivAs)), and **[Stage 5 · Build a sparse motif](https://bonszaimusic.github.io/caravel/v1/emulator/#stage-5)** ([video](https://youtube.com/shorts/ysNY5vNIwR0)) — more stages follow together with the YouTube series.

**[Manual](https://bonszaimusic.github.io/caravel/manual/)** · [Browser emulator](https://bonszaimusic.github.io/caravel/emulator/) · [1.x Academy (old controls)](https://bonszaimusic.github.io/caravel/v1/emulator/#stage-1) · [Web installer](https://bonszaimusic.github.io/caravel/webapp/installer/) · [Web editor](https://bonszaimusic.github.io/caravel/webapp/editor/) · [FAQ](docs/faq.md)

The website shows the current release; the 1.x archive (1.2.2, with the Academy lessons) is under [/v1/](https://bonszaimusic.github.io/caravel/v1/) and Classic 0.13.0 under [/classic/](https://bonszaimusic.github.io/caravel/classic/). These instructions describe 2.3.1 (2.3.0 with cut-off texts put right): a screen that is easier to read, PLAY and BUILD alike in more places and a strip that shows the sounds while PRESETS turns, on top of 2.2's NOISE engine, ELASTIC springs on the beat (SYNC) and LOOP VARY; see the [release notes](docs/release-2.3.1.md) and the [changelog](CHANGELOG.md). **A project that uses NOISE or SYNC does not open on 2.1**; the release notes say what to do. The tutorials under docs/tutorials and their screenshots follow these screens; the emulator lessons ("Academy") and their videos show 1.x, so where a lesson differs, the manual and the on-screen help are right; a 2.x Academy follows.

> **Switching to another firmware, for example through the Firmware Hub, needs Caravel 1.1.1 or later.** Caravel 1.0.0 and 1.1.0 ignore the Hub's update command: its Install button stops with "the device stopped after 0 requests" and nothing is written. From 1.1.1 on the FM-1 asks "UPDATE VIA USB?" on its screen: OCT+ installs, OCT- cancels. Installing Caravel itself through the Hub also needs the 1.1.1 package. On 1.0.0 or 1.1.0 update once with Caravel's own installer, or use its **Return to official V15** flow, then install the other firmware. **Back up first:** other firmware does not open Caravel projects. [Details in the FAQ](docs/faq.md#switching-to-another-firmware-firmware-hub).

![Caravel BUILD overview](docs/tutorials/img/one-build.png)

## Start with PLAY, shape in BUILD

Hold HOME for one second to switch views. PLAY exposes SOUND, SHAPE, MOVE, HARM, SPACE, MIX and ARP with four arcs. BUILD exposes the full sound and performance pages. Tap HOME for the LEVELS explanation in PLAY or the track overview in BUILD; EDIT selects SOUND. SAVE opens PROJECT; double-tap GLO in BUILD opens the menu. STEP, DETAIL and AUTOMATION retain their grid layout.

[First steps](https://bonszaimusic.github.io/caravel/manual/first-steps/) · [Controls](https://bonszaimusic.github.io/caravel/manual/workflow/) · [Release notes](docs/release-2.3.1.md) · [What is new in 2.3](docs/release-2.3.0.md) · [in 2.1](docs/release-210.md)

## Seven engines

| Engine | Sound and starting point |
| --- | --- |
| ANALOG | Band-limited oscillators and multimode filtering; leads, basses and pads |
| PHYS | Modal, string and membrane physical models; mallets, plucks and resonances |
| SEM | Two oscillators and a continuously blended state-variable filter; warm pads and brass |
| HADES | Saw/pulse, two suboscillators, resonant bass filter, drive and BODY |
| DRONE | Coupled generators, drift and cell modes; slowly changing textures |
| ENSEMBLE | Strings, choir and dark pads with a built-in stereo ensemble |
| NOISE | Noise, crackle and shift-register buzz through a key-tracked resonant filter; drones and textures |

[Engine overview](docs/engines/overview.md) · [Practical tips](docs/engines/tips.md)

Four tracks share the note/voice budget and provide envelopes, filters, ARP, modulation and effects. HARMONY supplies a progression; CHORD EXT takes extensions from that bus or real live input on T1–T4. RANDOM, JOURNEY, ELASTIC, PAIR and STASIS support performance and changing textures.

**CAPTURE records notes, not audio:** live panel keys and USB/TRS MIDI IN, including velocity and physical note lengths. With transport running, REC takes a retrospective 1/2/4/8/16/32-bar loop with LENGTH selected independently per track; another take overdubs. Each of the four tracks has its own loop (up to 128 events, including note-offs), saved with the project. ARP/SEQ output and loop playback do not record themselves. [CAPTURE guide](docs/tutorials/capture.md)

**AFTERBURNER** (1.0 to 1.2.x: BUILD FX, SELECT to AFTER) is not part of Caravel since 2.0; projects of 1.x load without its values and are saved with it OFF.

## A new data generation

**Back up before updating.** Keep old backups with their matching firmware and tools. 1.0 uses FORMAT 2 projects, presets and backups; it does not import pre-1.0 data. Old data is identified rather than silently migrated. The backup handshake distinguishes LIST 1 from LIST 2. SAMPLE, GRAIN, LOFI, FM6, PHASE, VOICE, TRIO, WHEEL and DRUM are absent (NOISE came back in 2.2.0), as are Song/Chain and Scope.

The existing compressed performance-data limit is 3,328 bytes. A too-large project is refused with PROJECT TOO LARGE / NOT SAVED; the previous saved copy remains. BAD DATA / NOT SAVED indicates invalid project data rather than a size limit. Finish any pending RAM save before powering off.

## Install, build and verify

Use the [installation guide](docs/installing.md). Build instructions and the pinned toolchain are in [BUILDING.md](BUILDING.md); package construction verifies SDK hashes and provides SHA-256 manifests. Firmware and matching source have SHA-256 manifests.

The [release notes](docs/release-2.3.1.md) list what was checked and what was not. Host, emulator and static budget checks do not establish device interrupt deadlines, MIDI jitter, audio quality or power-cycle behavior. For maintainers, the [release validation map](docs/RELEASE_CHECKS.md) identifies targeted checks without repeating all evidence.

The UC25HQ80 flash chip (JEDEC `0xB36014`) and Puya P25Q80 (`0x856014`) are recognized. **This project has not tested a real UC25HQ80 unit.** m-bootloader is documented as an external recovery option and is not incorporated into the firmware.

## Project and licences

Caravel is bonszaimusic's GPL-3.0-only fork of Felucca 1.6.1 by Leo Kuroshita / Hügelton Instruments. It is independent of M-VAVE and Hügelton Instruments. Preserve the notices and component licences: [LICENSE](LICENSE), [NOTICE](NOTICE), [CREDITS](CREDITS.md), [LICENSING](LICENSING.md). Historical release behavior is recorded in [CHANGELOG](CHANGELOG.md).
