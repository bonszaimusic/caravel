<!-- SPDX-License-Identifier: GPL-3.0-only -->
<!-- Copyright (C) 2026 bonszaimusic -->
# 21 System

<!-- manual:toc -->
**Contents**

- [21.1 The menu: open, move, close](#211-the-menu-open-move-close)
- [21.2 DISPLAY: colours, LEDs and the screen](#212-display-colours-leds-and-the-screen)
- [21.3 CONTROL: how buttons and knobs react](#213-control-how-buttons-and-knobs-react)
- [21.4 AUDIO: speaker, USB, click and tuning](#214-audio-speaker-usb-click-and-tuning)
- [21.5 SYSTEM: start, help and the device](#215-system-start-help-and-the-device)
- [21.6 VOICES: how many notes each track plays](#216-voices-how-many-notes-each-track-plays)
- [21.7 HOME: the rows a new track gets](#217-home-the-rows-a-new-track-gets)
- [21.8 Installing, updating and backing up](#218-installing-updating-and-backing-up)
<!-- /manual:toc -->

<!-- manual:summary -->
The device menu with its seven tabs, and installing, updating and backing up.
<!-- /manual:summary -->

<!-- manual:part build -->

## 21.1 The menu: open, move, close

<!-- manual:task "menu" "settings" "preferences" "setup" "system menu" -->

**For:** the settings of the device. In BUILD, tap [GLO] twice quickly: the header says `SYSTEM`.

The two rows under the header name all seven tabs in order; the tab shown is highlighted. Under them, one page of the tab: at most four rows, each with its own knob, `K1` to `K4`, at its left, as the knobs under every other page. A tab with more rows has a second page (`PAGE 1/2`, `PAGE 2/2`).

| Control | On the screen | What it does |
| --- | --- | --- |
| SELECT | `SELECT` `PAGE` | The next page; after a tab's last page the next tab: `DISPLAY`, `CONTROL`, `AUDIO`, `MIDI`, `SYSTEM`, `VOICES`, `HOME`, then `DISPLAY` again. |
| ALGO | | The next tab, at its first page. |
| K1 to K4 | `K1` to `K4` beside the rows, `K1-4` `SET` | The row beside the knob: turning it changes that row's value. On a row that opens or does something, turning it right opens or does it, as [OCT+] (`CALIBRATION`: only [OCT+]). |
| [OCT-] / [OCT+] | `OCT+` `OPEN` | The value of the row picked last (highlighted) down or up; on a row that opens something, [OCT+] opens it. |
| PRESETS | | The next row of the tab, also across its pages. |
| [HOME] | | Closes the menu: back to the HOME page. |

A row with a switch shows a switch instead of a word; its knob to the right or [OCT+] turns it on, to the left or [OCT-] off. Changes take effect at once and are kept when the power goes off.

<!-- maintainer: checked: the header SYSTEM, the footer, the K pills, PAGE 1/2, the seven tabs named in this order
     (tools/manual.py menu_tabs also writes them into the page map), the wrap after HOME's page (13 pages), HOME closes. From the source, not checked on the emulator:
     switches as icons and OCT+ / OCT- for them (ui_menu.c rows comment; the probe sees no text for a switch), "kept"
     (settings_save in ui_menu.c, MI_PROJECT rows are saved with the project instead). -->

<!-- manual:example
in BUILD, tap GLO, tap GLO -> "SYSTEM" and "DISPLAY" and "COLOR" and "K1" and "K4" and "PAGE 1/2" and "PAGE" and "SET"
in BUILD, tap GLO, tap GLO -> "CONTROL" and "AUDIO" and "MIDI" and "VOICES"
in BUILD, tap GLO, tap GLO, turn SELECT +1 -> "LEDS" and "PAGE 2/2"
in BUILD, tap GLO, tap GLO, turn SELECT +13, wait 1500 -> "DISPLAY" and "COLOR"
in BUILD, tap GLO, tap GLO, turn ALGO +3, wait 1500 -> "MIDI IN" and "T1 CHANNEL"
in BUILD, tap GLO, tap GLO, tap HOME -> "T1" and "T4" and "VINTAGE STRINGS"
-->

## 21.2 DISPLAY: colours, LEDs and the screen

<!-- manual:task "colour" "color" "theme" "brightness" "LED brightness" "screen saver" "large text" "animation" -->
<!-- manual:page GLO MENU DISPLAY -->
<!-- manual:where-out: written by tools/manual.py update; never edit by hand -->
**Where:** PLAY·ALL ○ · PLAY·LEAN ○ · BUILD ● — in BUILD: tap [GLO] twice quickly (the menu)
<!-- /manual:where-out -->

**For:** how the screen and the key lights look. Page 1: `COLOR`, `STYLE`, `LARGE`, `ANIM` on K1 to K4; page 2 (SELECT): `LEDS`, `SCREEN OFF`, `SCOPE`, `HOME`.

| Row | Values | What it does |
| --- | --- | --- |
| `COLOR` | `AMBER`, `ICE`, `VIOLET`, `ROSE`, `PAPER`, `HI-CON`, `GREEN` | The screen's colour. |
| `STYLE` | `FLAT`, `LINE` | `FLAT`: filled cards. `LINE`: black areas with thin lines. |
| `LARGE` | switch | On: large knob names and values. |
| `ANIM` | `ON`, `IDLE`, `OFF` | `ON`: values glide and roll. `OFF`: values jump. `IDLE`: an animation while nothing is touched. |
| `LEDS` | `OFF`, `DIM LO`, `DIM HI`, `INV`, `INV LO`, `INV HI` | How bright the key lights are; `INV`: the lights inverted. |
| `SCREEN OFF` | `NEVER`, `5 MIN`, `15 MIN`, `30 MIN`, `60 MIN` | The screen goes dark after this long untouched. |
| `SCOPE` | `OUT`, `MIX` | Where the scope listens: `OUT` the sound that leaves, `MIX` the mix before the master. |
| `HOME` | `PERF ROWS` | What the HOME page shows; fixed in this firmware. |

<!-- maintainer: checked: all values and steps below. From the source, not checked on the emulator: what STYLE,
     LARGE, ANIM IDLE, LEDS INV and SCOPE mean (menu_items.c, ui.c PREF_* comments, fx.c scope_mix), the colour itself
     (the probe reads texts only). -->

<!-- manual:example
in BUILD, tap GLO, tap GLO -> "AMBER" and "FLAT" and "ON"
in BUILD, tap GLO, tap GLO, tap OCT+ -> "ICE"
in BUILD, tap GLO, tap GLO, turn K1 +5 -> "HI-CON"
in BUILD, tap GLO, tap GLO, tap OCT- -> "GREEN"
in BUILD, tap GLO, tap GLO, turn K2 +1 -> "LINE"
in BUILD, tap GLO, tap GLO, turn PRESETS +1, tap OCT+ -> "LINE"
in BUILD, tap GLO, tap GLO, turn K4 +1 -> "IDLE"
in BUILD, tap GLO, tap GLO, turn K4 -1 -> "OFF"
in BUILD, tap GLO, tap GLO, turn SELECT +1 -> "DIM HI" and "NEVER" and "OUT" and "PERF ROWS"
in BUILD, tap GLO, tap GLO, turn SELECT +1, turn K1 +1 -> "INV"
in BUILD, tap GLO, tap GLO, turn SELECT +1, turn K1 -1 -> "DIM LO"
in BUILD, tap GLO, tap GLO, turn SELECT +1, turn K2 +1 -> "5 MIN"
in BUILD, tap GLO, tap GLO, turn SELECT +1, turn K3 +1 -> "MIX"
-->

## 21.3 CONTROL: how buttons and knobs react

<!-- manual:task "hold time" "long press" "knob acceleration" "fx latch" "step preview" "chord entry" "scale on the keys" -->
<!-- manual:page GLO MENU CONTROL -->
<!-- manual:where-out: written by tools/manual.py update; never edit by hand -->
**Where:** PLAY·ALL ○ · PLAY·LEAN ○ · BUILD ● — in BUILD: tap [GLO] twice quickly (the menu), turn ALGO +1
<!-- /manual:where-out -->

**For:** how long a hold takes and what the keys and knobs do besides. Page 1: `HOLD`, `KNOB ACCEL`, `FX LATCH`, `TEMPO` on K1 to K4; page 2: `SCALE LEDS`, `STEP PREVIEW`, `CHORD ENTRY`, `SELECT`.

| Row | Values | What it does |
| --- | --- | --- |
| `HOLD` | `0.3 s` to `0.6 s` | How long a button must be held to count as held. |
| `KNOB ACCEL` | switch | On: a knob turned fast takes bigger steps. |
| `FX LATCH` | switch | On: a key pressed with [FX] held switches its effect on and stays; press it again to stop. |
| `TEMPO` | `GLO+SEL` | The tempo is set with SELECT while [GLO] is held; fixed in this firmware. |
| `SCALE LEDS` | switch | On: the keys light up the notes of the scale. |
| `STEP PREVIEW` | switch | On: the step under the cursor sounds when you move to it. |
| `CHORD ENTRY` | `HOLD`, `ADD` | `HOLD`: the keys held together become the step's chord. `ADD`: each key adds a note to the step. |
| `SELECT` | `NAV` | SELECT moves between pages (in this menu too); fixed in this firmware. |

<!-- maintainer: checked: HOLD, CHORD ENTRY and the fixed rows' texts. From the source, not checked on the emulator:
     the switches (KNOB ACCEL ui_input.c accel, FX LATCH perform.c #40, SCALE LEDS, STEP PREVIEW), HOLD's meaning
     (settings_hold), CHORD ENTRY (#155), TEMPO / SELECT fixed (menu_items.c FELUCCA_HOME_PERF: one value). -->

<!-- manual:example
in BUILD, tap GLO, tap GLO, turn SELECT +2, wait 1500 -> "CONTROL" and "HOLD" and "0.4" and "GLO+SEL"
in BUILD, tap GLO, tap GLO, turn SELECT +2, tap OCT+ -> "0.5"
in BUILD, tap GLO, tap GLO, turn SELECT +2, turn K1 -1 -> "0.3"
in BUILD, tap GLO, tap GLO, turn SELECT +3, wait 1500 -> "CHORD ENTRY" and "NAV" and "PAGE 2/2"
in BUILD, tap GLO, tap GLO, turn SELECT +3, turn K3 +1 -> "ADD"
-->

## 21.4 AUDIO: speaker, USB, click and tuning

<!-- manual:task "metronome" "click" "count-in" "tuning" "tune" "speaker" "usb audio level" "load while playing" -->
<!-- manual:page GLO MENU AUDIO -->
<!-- manual:where-out: written by tools/manual.py update; never edit by hand -->
**Where:** PLAY·ALL ○ · PLAY·LEAN ○ · BUILD ● — in BUILD: tap [GLO] twice quickly (the menu), turn ALGO +2
<!-- /manual:where-out -->

**For:** the built-in speaker, the USB sound, the click and the tuning. Page 1: `SPEAKER EQ`, `USB LEVEL`, `CLICK`, `CLICK LEVEL` on K1 to K4; page 2: `COUNT-IN`, `TUNE`, `FX TRACK`, `LIVE LOAD`.

| Row | Values | What it does |
| --- | --- | --- |
| `SPEAKER EQ` | `FLAT`, `LOWCUT`, `BASS+`, `BRIGHT` | A tone for the small speaker: `LOWCUT` takes out the deep bass, `BASS+` makes bass audible on it, `BRIGHT` lifts the highs. |
| `USB LEVEL` | `MASTER`, `FIXED` | The USB sound follows the master level, or stays at full level. |
| `CLICK` | `OFF`, `IN REC`, `ON` | The metronome: off, only while a track records, or always. |
| `CLICK LEVEL` | `LOW`, `MID`, `HIGH` | How loud the click is. |
| `COUNT-IN` | `OFF`, `1 BAR`, `2 BARS` | Bars of click before a recording starts. |
| `TUNE` | `-50 ct` to `+50 ct` | Tunes all tracks. Saved with the project. |
| `FX TRACK` | `T1` to `T4` | The track whose sequence records the FX keys. Saved with the project. |
| `LIVE LOAD` | `PATTERN`, `FULL` | Loading a project while the music plays waits for its turn (`QUEUED A`): `PATTERN` takes only the notes (the engines must be the same), `FULL` everything. |

<!-- maintainer: checked: all values and steps below. From the source, not checked on the emulator: SPEAKER EQ
     (fx.c fx_lowcut), USB LEVEL (fx_usb_fixed), CLICK IN REC (menu_items.c CLICK_N), COUNT-IN's meaning, TUNE and
     FX TRACK saved with the project (MI_PROJECT), FX TRACK = motion.c motion_fx_track (FX capture), LIVE LOAD
     (project.c project_pattern_queue, ui_input.c G_LOAD: QUEUED / ENGINE MISMATCH). Sound: NOT RUN (owner). -->

<!-- manual:example
in BUILD, tap GLO, tap GLO, turn SELECT +4, wait 1500 -> "AUDIO" and "SPEAKER EQ" and "FLAT" and "MASTER"
in BUILD, tap GLO, tap GLO, turn SELECT +4, tap OCT+ -> "LOWCUT"
in BUILD, tap GLO, tap GLO, turn SELECT +4, turn K2 +1 -> "FIXED"
in BUILD, tap GLO, tap GLO, turn SELECT +4, turn K3 +1 -> "IN REC"
in BUILD, tap GLO, tap GLO, turn SELECT +4, turn K4 +1 -> "HIGH"
in BUILD, tap GLO, tap GLO, turn SELECT +5, wait 1500 -> "COUNT-IN" and "PATTERN" and "PAGE 2/2"
in BUILD, tap GLO, tap GLO, turn SELECT +5, turn K1 +1 -> "1 BAR"
in BUILD, tap GLO, tap GLO, turn SELECT +5, turn K2 -1 -> "-1"
in BUILD, tap GLO, tap GLO, turn SELECT +5, turn K3 +1 -> "T2"
in BUILD, tap GLO, tap GLO, turn SELECT +5, turn K4 +1 -> "FULL"
-->

## 21.5 SYSTEM: start, help and the device

<!-- manual:task "firmware version" "cpu load" "help hints" "autosave" "calibration" "about" "ext start" -->
<!-- manual:page GLO MENU SYSTEM -->
<!-- manual:where-out: written by tools/manual.py update; never edit by hand -->
**Where:** PLAY·ALL ○ · PLAY·LEAN ○ · BUILD ● — in BUILD: tap [GLO] twice quickly (the menu), turn ALGO +4
<!-- /manual:where-out -->

**For:** how the device starts, the help hints, and information about the device. Page 1: `USB SERIAL`, `RESTORE LAST`, `HELP`, `EXT START` on K1 to K4; page 2: `CALIBRATION`, `INFO`, `ABOUT`.

| Row | Values | What it does |
| --- | --- | --- |
| `USB SERIAL` | switch | The serial console for developers; off leaves only USB MIDI and audio. |
| `RESTORE LAST` | switch | On: the device starts where you left it. Off: it starts as new. |
| `HELP` | switch | On: a short hint for each page and quick layer. |
| `EXT START` | `PULSE`, `BAR` | With an external clock, [PLAY] starts on the next clock pulse or on the next bar ([20.4](20-connectivity.md#204-external-clock-playing-in-time-with-other-gear)). |
| `CALIBRATION` | K1 picks it, then [OCT+] | Asks for each button and knob in turn, for a panel that reacts to the wrong button. |
| `INFO` | K2 right, or [OCT+] | The firmware, USB, and the processor load (`CPU`, `PEAK`). [OCT-] goes back. |
| `ABOUT` | K3 right, or [OCT+] | The name, version and licence; PRESETS scrolls, [OCT-] goes back. |

<!-- maintainer: checked: EXT START values, INFO (FIRMWARE, CPU, PEAK, OCT- BACK), ABOUT (CARAVEL, GPL-3.0-only),
     OCT- back to the tab. From the source, not checked on the emulator: USB SERIAL (#67 usb_serial_apply),
     RESTORE LAST (#130 project.c), HELP (ui_help.c), CALIBRATION (ui_menu.c panel_setup, panel.c HARDWARE
     CALIBRATION: it runs its own loop and stops the emulator probe, so it is never opened here). -->

<!-- manual:example
in BUILD, tap GLO, tap GLO, turn SELECT +8, wait 1500 -> "SYSTEM" and "USB SERIAL" and "RESTORE LAST" and "HELP" and "PULSE"
in BUILD, tap GLO, tap GLO, turn SELECT +8, turn K4 +1 -> "BAR"
in BUILD, tap GLO, tap GLO, turn SELECT +9, wait 1500 -> "CALIBRATION" and "INFO" and "ABOUT" and "OPEN" and "PAGE 2/2"
in BUILD, tap GLO, tap GLO, turn SELECT +9, turn K2 +1, tap OCT+ -> "INFO" and "FIRMWARE" and "CPU" and "PEAK"
in BUILD, tap GLO, tap GLO, turn SELECT +9, turn K2 +1 -> "INFO" and "FIRMWARE"
in BUILD, tap GLO, tap GLO, turn SELECT +9, turn K2 -1 -> "CALIBRATION" and "INFO" and "OPEN"
in BUILD, tap GLO, tap GLO, turn SELECT +9, turn K3 +1, tap OCT+ -> "ABOUT" and "CARAVEL" and "GPL-3.0-only"
in BUILD, tap GLO, tap GLO, turn SELECT +9, turn K3 +1, tap OCT+, tap OCT- -> "SYSTEM" and "ABOUT" and "OPEN"
-->

## 21.6 VOICES: how many notes each track plays

<!-- manual:task "polyphony" "voices" "voice allocation" "keep sends on preset load" -->
<!-- manual:page GLO MENU VOICES -->
<!-- manual:where-out: written by tools/manual.py update; never edit by hand -->
**Where:** PLAY·ALL ○ · PLAY·LEAN ○ · BUILD ● — in BUILD: tap [GLO] twice quickly (the menu), turn ALGO +5
<!-- /manual:where-out -->

**For:** sharing the eight voices among the four tracks.

| Control | On the screen | What it does |
| --- | --- | --- |
| K1 to K4 (page 1) | `T1 VOICES` to `T4 VOICES` | The voices of track 1 to 4, `1` to `5`; all four together at most eight (`8 VOICES MAX`). |
| K1 (page 2) | `MODE` `AUTO` / `FIXED` | `AUTO`: the tracks share the voices as they need them. `FIXED`: each track has the number set on page 1. |
| K2 (page 2) | `FX HOLD`, a switch | On: loading a factory sound keeps the track's effect sends. |

<!-- maintainer: checked: the two pages, AUTO -> FIXED (K1 and OCT+ on page 2), K1 -1 -> 1, K1 +1 -> 8 VOICES MAX.
     From the source, not checked on the emulator: AUTO / FIXED meaning (voice_policy), 1 to 5 (menu_n MI_VCAP),
     FX HOLD (ui.c PREF_FX_HOLD, load_kept). -->

<!-- manual:example
in BUILD, tap GLO, tap GLO, turn ALGO +5, wait 1500 -> "VOICES" and "T1 VOICES" and "T4 VOICES" and "PAGE 1/2"
in BUILD, tap GLO, tap GLO, turn ALGO +5, turn K1 +1 -> "8 VOICES MAX"
in BUILD, tap GLO, tap GLO, turn ALGO +5, turn K1 -1 -> "1"
in BUILD, tap GLO, tap GLO, turn SELECT +11, wait 1500 -> "MODE" and "AUTO" and "FX HOLD" and "PAGE 2/2"
in BUILD, tap GLO, tap GLO, turn SELECT +11, tap OCT+ -> "FIXED"
in BUILD, tap GLO, tap GLO, turn SELECT +11, turn K1 +1 -> "FIXED"
-->

## 21.7 HOME: the rows a new track gets

<!-- manual:task "home rows" "home template" "reset home page" -->
<!-- manual:page GLO MENU HOME -->
<!-- manual:where-out: written by tools/manual.py update; never edit by hand -->
**Where:** PLAY·ALL ○ · PLAY·LEAN ○ · BUILD ● — in BUILD: tap [GLO] twice quickly (the menu), turn ALGO +6
<!-- /manual:where-out -->

**For:** what the HOME page ([2.3](02-workflow.md#23-build-and-the-home-page)) shows for a track.

| Row | Values | What it does |
| --- | --- | --- |
| `DEFAULT SET` | `ENGINE`, `PERFORM`, `EMPTY` | The rows a track starts with: `ENGINE` four engine knobs, `PERFORM` the engine plus level and effects, `EMPTY` one empty row. |
| `APPLY TO TRACK` | K2 right twice, or [OCT+] twice | Replaces the selected track's rows with the `DEFAULT SET` (`OCT+ AGAIN: REPLACE`, then `HOME SET APPLIED`). |
| `EDIT CELLS` | K3 right, or [OCT+] | Opens the editor for the selected track's HOME cells. |

<!-- maintainer: checked: the three DEFAULT SET texts, APPLY's two steps. From the source, not checked on the
     emulator: DEFAULT SET is applied to tracks of a project without its own HOME rows (project.c hp_apply after
     load), EDIT CELLS opens GR_HOMEEDIT (experiments/home-perf/home_ui.c hp_open_editor; the probe shows the page
     under it). -->

<!-- manual:example
in BUILD, tap GLO, tap GLO, turn SELECT +12, wait 1500 -> "DEFAULT SET" and "ENGINE" and "ENGINE: FOUR ENGINE KNOBS" and "APPLY TO TRACK" and "EDIT CELLS"
in BUILD, tap GLO, tap GLO, turn SELECT +12, tap OCT+ -> "PERFORM: ENGINE + LEVEL/FX"
in BUILD, tap GLO, tap GLO, turn SELECT +12, turn K1 -1 -> "EMPTY: ONE EMPTY ROW"
in BUILD, tap GLO, tap GLO, turn SELECT +12, turn K2 -1, tap OCT+ -> "OCT+ AGAIN: REPLACE"
in BUILD, tap GLO, tap GLO, turn SELECT +12, turn K2 -1, tap OCT+, tap OCT+ -> "HOME SET APPLIED"
in BUILD, tap GLO, tap GLO, turn SELECT +12, turn K2 +1 -> "OCT+ AGAIN: REPLACE"
in BUILD, tap GLO, tap GLO, turn SELECT +12, turn K2 +1, turn K2 +1 -> "HOME SET APPLIED"
-->

## 21.8 Installing, updating and backing up

<!-- manual:task "install" "update firmware" "backup" "go back to the stock firmware" "web installer" "recovery" -->

**For:** putting Caravel on the device, updating it and keeping your projects safe.

| Task | Where | What to know |
| --- | --- | --- |
| Install or update | The [web installer](https://bonszaimusic.github.io/caravel/webapp/installer/), in Chrome or Edge | It checks the package before it writes anything. |
| Back up first | The installer | It saves a complete backup before an update; keep one of your own too. |
| Go back to the stock firmware | The installer, **Return to official V15** | Caravel projects do not open in the stock firmware. |
| Command line, recovery, troubleshooting | The [installing guide](https://github.com/bonszaimusic/caravel/blob/main/docs/installing.md) and the [FAQ](https://github.com/bonszaimusic/caravel/blob/main/docs/faq.md) | For when the browser does not find the device. |

<!-- maintainer: from docs/installing.md and docs/faq.md, not checked on the emulator (no installer there). Device
     installs: NOT RUN (owner). -->

<!-- manual:screens -->
<!--
For the maintainers, not the reader: the screens of this chapter (screen reference docs/manual/screens/).
none
-->
<!-- /manual:screens -->
