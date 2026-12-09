<!-- SPDX-License-Identifier: GPL-3.0-only -->
<!-- Copyright (C) 2026 bonszaimusic -->
# 20 System

<!-- manual:toc -->
**Contents**

- [20.1 The menu: open, move, close](#201-the-menu-open-move-close)
- [20.2 DISPLAY: colours, LEDs and the screen](#202-display-colours-leds-and-the-screen)
- [20.3 CONTROL: how buttons and knobs react](#203-control-how-buttons-and-knobs-react)
- [20.4 AUDIO: speaker, USB, click and tuning](#204-audio-speaker-usb-click-and-tuning)
- [20.5 SYSTEM: start, help and the device](#205-system-start-help-and-the-device)
- [20.6 VOICES: how many notes each track plays](#206-voices-how-many-notes-each-track-plays)
- [20.7 HOME: the rows a new track gets](#207-home-the-rows-a-new-track-gets)
- [20.8 Installing, updating and backing up](#208-installing-updating-and-backing-up)
<!-- /manual:toc -->

<!-- manual:summary -->
The device menu with its seven tabs, and installing, updating and backing up.
<!-- /manual:summary -->

<!-- manual:part build -->

## 20.1 The menu: open, move, close

<!-- manual:task "menu" "settings" "preferences" "setup" "system menu" -->

**For:** the settings of the device. In BUILD, tap [GLO] twice quickly: the header says `SYSTEM`.

| Control | On the screen | What it does |
| --- | --- | --- |
| ALGO | `ALGO` `TAB` | The next tab: `DISPLAY`, `CONTROL`, `AUDIO`, `MIDI`, `SYSTEM`, `VOICES`, `HOME`, then `DISPLAY` again. |
| PRESETS | `PRESETS` `ROW` | The next row of the tab. |
| [OCT-] / [OCT+] or K1 | `OCT-/+` `VALUE` | The row's value down or up; on a row that opens something, [OCT+] opens it. |
| [HOME] | | Closes the menu: back to the HOME page. |

A row with a switch shows a switch instead of a word; [OCT+] turns it on, [OCT-] off. Changes take effect at once and are kept when the power goes off.

<!-- maintainer: checked: the header SYSTEM, the footer, the seven tabs in this order (tools/manual.py menu_tabs also
     writes them into the page map), the wrap after HOME, HOME closes. From the source, not checked on the emulator:
     switches as icons and OCT+ / OCT- for them (ui_menu.c rows comment; the probe sees no text for a switch), "kept"
     (settings_save in ui_menu.c, MI_PROJECT rows are saved with the project instead). -->

<!-- manual:example
in BUILD, tap GLO, tap GLO -> "SYSTEM" and "DISPLAY" and "COLOR" and "TAB" and "ROW" and "VALUE"
in BUILD, tap GLO, tap GLO, turn ALGO +7, wait 1500 -> "DISPLAY" and "COLOR"
in BUILD, tap GLO, tap GLO, tap HOME -> "T1" and "T4" and "VINTAGE STRINGS"
-->

## 20.2 DISPLAY: colours, LEDs and the screen

<!-- manual:task "colour" "color" "theme" "brightness" "LED brightness" "screen saver" "large text" "animation" -->
<!-- manual:page GLO MENU DISPLAY -->
<!-- manual:where-out: written by tools/manual.py update; never edit by hand -->
**Where:** PLAY·ALL ○ · PLAY·LEAN ○ · BUILD ● — in BUILD: tap [GLO] twice quickly (the menu)
<!-- /manual:where-out -->

**For:** how the screen and the key lights look.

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
in BUILD, tap GLO, tap GLO -> "AMBER" and "FLAT" and "DIM HI" and "NEVER" and "OUT" and "PERF ROWS"
in BUILD, tap GLO, tap GLO, tap OCT+ -> "ICE"
in BUILD, tap GLO, tap GLO, turn K1 +5 -> "HI-CON"
in BUILD, tap GLO, tap GLO, tap OCT- -> "GREEN"
in BUILD, tap GLO, tap GLO, turn PRESETS +1, tap OCT+ -> "LINE"
in BUILD, tap GLO, tap GLO, turn PRESETS +3, tap OCT+ -> "IDLE"
in BUILD, tap GLO, tap GLO, turn PRESETS +3, tap OCT- -> "OFF"
in BUILD, tap GLO, tap GLO, turn PRESETS +4, tap OCT+ -> "INV"
in BUILD, tap GLO, tap GLO, turn PRESETS +4, tap OCT- -> "DIM LO"
in BUILD, tap GLO, tap GLO, turn PRESETS +5, tap OCT+ -> "5 MIN"
in BUILD, tap GLO, tap GLO, turn PRESETS +6, tap OCT+ -> "MIX"
-->

## 20.3 CONTROL: how buttons and knobs react

<!-- manual:task "hold time" "long press" "knob acceleration" "fx latch" "step preview" "chord entry" "scale on the keys" -->
<!-- manual:page GLO MENU CONTROL -->
<!-- manual:where-out: written by tools/manual.py update; never edit by hand -->
**Where:** PLAY·ALL ○ · PLAY·LEAN ○ · BUILD ● — in BUILD: tap [GLO] twice quickly (the menu), turn ALGO +1
<!-- /manual:where-out -->

**For:** how long a hold takes and what the keys and knobs do besides.

| Row | Values | What it does |
| --- | --- | --- |
| `HOLD` | `0.3 s` to `0.6 s` | How long a button must be held to count as held. |
| `KNOB ACCEL` | switch | On: a knob turned fast takes bigger steps. |
| `FX LATCH` | switch | On: a key pressed with [FX] held switches its effect on and stays; press it again to stop. |
| `TEMPO` | `GLO+SEL` | The tempo is set with SELECT while [GLO] is held; fixed in this firmware. |
| `SCALE LEDS` | switch | On: the keys light up the notes of the scale. |
| `STEP PREVIEW` | switch | On: the step under the cursor sounds when you move to it. |
| `CHORD ENTRY` | `HOLD`, `ADD` | `HOLD`: the keys held together become the step's chord. `ADD`: each key adds a note to the step. |
| `SELECT` | `NAV` | SELECT moves between pages; fixed in this firmware. |

<!-- maintainer: checked: HOLD, CHORD ENTRY and the fixed rows' texts. From the source, not checked on the emulator:
     the switches (KNOB ACCEL ui_input.c accel, FX LATCH perform.c #40, SCALE LEDS, STEP PREVIEW), HOLD's meaning
     (settings_hold), CHORD ENTRY (#155), TEMPO / SELECT fixed (menu_items.c FELUCCA_HOME_PERF: one value). -->

<!-- manual:example
in BUILD, tap GLO, tap GLO, turn ALGO +1, wait 1500 -> "CONTROL" and "HOLD" and "0.4" and "GLO+SEL" and "NAV"
in BUILD, tap GLO, tap GLO, turn ALGO +1, tap OCT+ -> "0.5"
in BUILD, tap GLO, tap GLO, turn ALGO +1, tap OCT- -> "0.3"
in BUILD, tap GLO, tap GLO, turn ALGO +1, turn PRESETS +6, tap OCT+ -> "ADD"
-->

## 20.4 AUDIO: speaker, USB, click and tuning

<!-- manual:task "metronome" "click" "count-in" "tuning" "tune" "speaker" "usb audio level" "load while playing" -->
<!-- manual:page GLO MENU AUDIO -->
<!-- manual:where-out: written by tools/manual.py update; never edit by hand -->
**Where:** PLAY·ALL ○ · PLAY·LEAN ○ · BUILD ● — in BUILD: tap [GLO] twice quickly (the menu), turn ALGO +2
<!-- /manual:where-out -->

**For:** the built-in speaker, the USB sound, the click and the tuning.

| Row | Values | What it does |
| --- | --- | --- |
| `SPEAKER EQ` | `FLAT`, `LOWCUT`, `BASS+`, `BRIGHT` | A tone for the small speaker: `LOWCUT` takes out the deep bass, `BASS+` makes bass audible on it, `BRIGHT` lifts the highs. |
| `USB LEVEL` | `MASTER`, `FIXED` | The USB sound follows the master level, or stays at full level. |
| `CLICK` | `OFF`, `REC`, `ON` | The metronome: off, only while a track records, or always. |
| `CLICK LEVEL` | `LOW`, `MID`, `HIGH` | How loud the click is. |
| `COUNT-IN` | `OFF`, `1 BAR`, `2 BARS` | Bars of click before a recording starts. |
| `TUNE` | `-50 ct` to `+50 ct` | Tunes all tracks. Saved with the project. |
| `FX TRACK` | `T1` to `T4` | The track whose sequence records the FX keys. Saved with the project. |
| `LIVE LOAD` | `PATTERN`, `FULL` | Loading a project while the music plays waits for its turn (`QUEUED A`): `PATTERN` takes only the notes (the engines must be the same), `FULL` everything. |

<!-- maintainer: checked: all values and steps below. From the source, not checked on the emulator: SPEAKER EQ
     (fx.c fx_lowcut), USB LEVEL (fx_usb_fixed), CLICK REC (menu_items.c CLICK_N), COUNT-IN's meaning, TUNE and
     FX TRACK saved with the project (MI_PROJECT), FX TRACK = motion.c motion_fx_track (FX capture), LIVE LOAD
     (project.c project_pattern_queue, ui_input.c G_LOAD: QUEUED / ENGINE MISMATCH). Sound: NOT RUN (owner). -->

<!-- manual:example
in BUILD, tap GLO, tap GLO, turn ALGO +2, wait 1500 -> "AUDIO" and "SPEAKER EQ" and "FLAT" and "MASTER" and "PATTERN"
in BUILD, tap GLO, tap GLO, turn ALGO +2, tap OCT+ -> "LOWCUT"
in BUILD, tap GLO, tap GLO, turn ALGO +2, turn PRESETS +1, tap OCT+ -> "FIXED"
in BUILD, tap GLO, tap GLO, turn ALGO +2, turn PRESETS +2, tap OCT+ -> "REC"
in BUILD, tap GLO, tap GLO, turn ALGO +2, turn PRESETS +3, tap OCT+ -> "HIGH"
in BUILD, tap GLO, tap GLO, turn ALGO +2, turn PRESETS +4, tap OCT+ -> "1 BAR"
in BUILD, tap GLO, tap GLO, turn ALGO +2, turn PRESETS +5, tap OCT- -> "-1"
in BUILD, tap GLO, tap GLO, turn ALGO +2, turn PRESETS +6, tap OCT+ -> "T2"
in BUILD, tap GLO, tap GLO, turn ALGO +2, turn PRESETS +7, tap OCT+ -> "FULL"
-->

## 20.5 SYSTEM: start, help and the device

<!-- manual:task "firmware version" "cpu load" "help hints" "autosave" "calibration" "about" "ext start" -->
<!-- manual:page GLO MENU SYSTEM -->
<!-- manual:where-out: written by tools/manual.py update; never edit by hand -->
**Where:** PLAY·ALL ○ · PLAY·LEAN ○ · BUILD ● — in BUILD: tap [GLO] twice quickly (the menu), turn ALGO +4
<!-- /manual:where-out -->

**For:** how the device starts, the help hints, and information about the device.

| Row | Values | What it does |
| --- | --- | --- |
| `USB SERIAL` | switch | The serial console for developers; off leaves only USB MIDI and audio. |
| `RESTORE LAST` | switch | On: the device starts where you left it. Off: it starts as new. |
| `HELP` | switch | On: a short hint for each page and quick layer. |
| `EXT START` | `PULSE`, `BAR` | With an external clock, [PLAY] starts on the next clock pulse or on the next bar ([19.4](19-connectivity.md#194-external-clock-playing-in-time-with-other-gear)). |
| `CALIBRATION` | [OCT+] | Asks for each button and knob in turn, for a panel that reacts to the wrong button. |
| `INFO` | [OCT+] | The firmware, USB, and the processor load (`CPU`, `PEAK`). [OCT-] goes back. |
| `ABOUT` | [OCT+] | The name, version and licence; PRESETS scrolls, [OCT-] goes back. |

<!-- maintainer: checked: EXT START values, INFO (FIRMWARE, CPU, PEAK, OCT- BACK), ABOUT (CARAVEL, GPL-3.0-only),
     OCT- back to the tab. From the source, not checked on the emulator: USB SERIAL (#67 usb_serial_apply),
     RESTORE LAST (#130 project.c), HELP (ui_help.c), CALIBRATION (ui_menu.c panel_setup, panel.c HARDWARE
     CALIBRATION: it runs its own loop and stops the emulator probe, so it is never opened here). -->

<!-- manual:example
in BUILD, tap GLO, tap GLO, turn ALGO +4, wait 1500 -> "SYSTEM" and "USB SERIAL" and "RESTORE LAST" and "HELP" and "PULSE" and "CALIBRATION" and "INFO" and "ABOUT"
in BUILD, tap GLO, tap GLO, turn ALGO +4, turn PRESETS +3, tap OCT+ -> "BAR"
in BUILD, tap GLO, tap GLO, turn ALGO +4, turn PRESETS +5, tap OCT+ -> "INFO" and "FIRMWARE" and "CPU" and "PEAK"
in BUILD, tap GLO, tap GLO, turn ALGO +4, turn PRESETS +6, tap OCT+ -> "ABOUT" and "CARAVEL" and "GPL-3.0-only"
in BUILD, tap GLO, tap GLO, turn ALGO +4, turn PRESETS +6, tap OCT+, tap OCT- -> "SYSTEM" and "ABOUT" and "OPEN"
-->

## 20.6 VOICES: how many notes each track plays

<!-- manual:task "polyphony" "voices" "voice allocation" "keep sends on preset load" -->
<!-- manual:page GLO MENU VOICES -->
<!-- manual:where-out: written by tools/manual.py update; never edit by hand -->
**Where:** PLAY·ALL ○ · PLAY·LEAN ○ · BUILD ● — in BUILD: tap [GLO] twice quickly (the menu), turn ALGO +5
<!-- /manual:where-out -->

**For:** sharing the eight voices among the four tracks.

| Control | On the screen | What it does |
| --- | --- | --- |
| [OCT-] / [OCT+] | `MODE` `AUTO` / `FIXED` | `AUTO`: the tracks share the voices as they need them. `FIXED`: each track has the number below. |
| K1 to K4 | `T1 VOICES` to `T4 VOICES` | The voices of track 1 to 4, `1` to `5`; all four together at most eight (`8 VOICES MAX`). |
| `FX HOLD` (PRESETS to the row) | switch | On: loading a factory sound keeps the track's effect sends. |

<!-- maintainer: checked: the footer K1-4 TRACKS / OCT-/+ MODE, AUTO -> FIXED, K1 -1 -> 1, K1 +1 -> 8 VOICES MAX.
     From the source, not checked on the emulator: AUTO / FIXED meaning (voice_policy), 1 to 5 (menu_n MI_VCAP),
     FX HOLD (ui.c PREF_FX_HOLD, load_kept). -->

<!-- manual:example
in BUILD, tap GLO, tap GLO, turn ALGO +5, wait 1500 -> "VOICES" and "MODE" and "AUTO" and "T1 VOICES" and "FX HOLD" and "TRACKS"
in BUILD, tap GLO, tap GLO, turn ALGO +5, tap OCT+ -> "FIXED"
in BUILD, tap GLO, tap GLO, turn ALGO +5, turn K1 +1 -> "8 VOICES MAX"
in BUILD, tap GLO, tap GLO, turn ALGO +5, turn K1 -1 -> "1"
-->

## 20.7 HOME: the rows a new track gets

<!-- manual:task "home rows" "home template" "reset home page" -->
<!-- manual:page GLO MENU HOME -->
<!-- manual:where-out: written by tools/manual.py update; never edit by hand -->
**Where:** PLAY·ALL ○ · PLAY·LEAN ○ · BUILD ● — in BUILD: tap [GLO] twice quickly (the menu), turn ALGO +6
<!-- /manual:where-out -->

**For:** what the HOME page ([2.3](02-workflow.md#23-build-and-the-home-page)) shows for a track.

| Row | Values | What it does |
| --- | --- | --- |
| `DEFAULT SET` | `ENGINE`, `PERFORM`, `EMPTY` | The rows a track starts with: `ENGINE` four engine knobs, `PERFORM` the engine plus level and effects, `EMPTY` one empty row. |
| `APPLY TO TRACK` | [OCT+] twice | Replaces the selected track's rows with the `DEFAULT SET` (`OCT+ AGAIN: REPLACE`, then `HOME SET APPLIED`). |
| `EDIT CELLS` | [OCT+] | Opens the editor for the selected track's HOME cells. |

<!-- maintainer: checked: the three DEFAULT SET texts, APPLY's two steps. From the source, not checked on the
     emulator: DEFAULT SET is applied to tracks of a project without its own HOME rows (project.c hp_apply after
     load), EDIT CELLS opens GR_HOMEEDIT (experiments/home-perf/home_ui.c hp_open_editor; the probe shows the page
     under it). -->

<!-- manual:example
in BUILD, tap GLO, tap GLO, turn ALGO +6, wait 1500 -> "DEFAULT SET" and "ENGINE" and "ENGINE: FOUR ENGINE KNOBS" and "APPLY TO TRACK" and "EDIT CELLS"
in BUILD, tap GLO, tap GLO, turn ALGO +6, tap OCT+ -> "PERFORM: ENGINE + LEVEL/FX"
in BUILD, tap GLO, tap GLO, turn ALGO +6, tap OCT- -> "EMPTY: ONE EMPTY ROW"
in BUILD, tap GLO, tap GLO, turn ALGO +6, turn PRESETS +1, tap OCT+ -> "OCT+ AGAIN: REPLACE"
in BUILD, tap GLO, tap GLO, turn ALGO +6, turn PRESETS +1, tap OCT+, tap OCT+ -> "HOME SET APPLIED"
-->

## 20.8 Installing, updating and backing up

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
