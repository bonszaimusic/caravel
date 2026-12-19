<!-- SPDX-License-Identifier: GPL-3.0-only -->
<!-- Copyright (C) 2026 bonszaimusic -->
# 20 Connectivity

<!-- manual:toc -->
**Contents**

- [20.1 The connections](#201-the-connections)
- [20.2 The MIDI tab: which channel plays which track](#202-the-midi-tab-which-channel-plays-which-track)
- [20.3 MIDI LEARN: a controller's knob on any parameter](#203-midi-learn-a-controllers-knob-on-any-parameter)
- [20.4 External clock: playing in time with other gear](#204-external-clock-playing-in-time-with-other-gear)
<!-- /manual:toc -->

<!-- manual:summary -->
The connections, MIDI in and out, the MIDI tab of the menu, MIDI LEARN and the external clock.
<!-- /manual:summary -->

Everything in this chapter is set in BUILD. The menu it uses is explained in [21.1 The menu](21-system.md#211-the-menu-open-move-close).

<!-- manual:part build -->

## 20.1 The connections

<!-- manual:task "USB" "TRS" "USB audio" "USB MIDI" "MIDI out" "serial" "connect a computer" -->

**For:** knowing what goes over which cable.

| Connection | What it carries | Where it is set |
| --- | --- | --- |
| USB | MIDI in and out (no driver needed), the sound as USB audio, and a serial console for developers. | MIDI tab ([20.2](#202-the-midi-tab-which-channel-plays-which-track)); `USB LEVEL` in the AUDIO tab, `USB SERIAL` in the SYSTEM tab ([21](21-system.md)). |
| TRS MIDI | MIDI in: notes, controllers and the clock. | The same MIDI tab; the clock on the CLOCK page. |
| Keys out | The keys you play go out over USB MIDI on their track's channel. | `MIDI IN` decides the channels. |

<!-- maintainer: from the source, not checked on the emulator (it has no MIDI ports): usb.c header (class-compliant
     USB-MIDI, MIDI out = the panel keys; FELUCCA_CDC serial), midi_uart.c (TRS jack = MIDI IN, 31250 baud),
     seq.c trk_midi_ch (keys -> MIDI out on the track's channel in ROUT's block; TRACK: its own channel).
     USB audio and the serial console: docs/faq.md "macOS audio-only problem". -->

## 20.2 The MIDI tab: which channel plays which track

<!-- manual:task "MIDI channel" "MIDI in" "receive channel" "MIDI routing" "omni" -->
<!-- manual:page GLO MENU MIDI -->
<!-- manual:where-out: written by tools/manual.py update; never edit by hand -->
**Where:** PLAY·ALL ○ · PLAY·LEAN ○ · BUILD ● — in BUILD: tap [GLO] twice quickly (the menu), turn ALGO +3
<!-- /manual:where-out -->

**For:** choosing which MIDI channels play which track, and what MIDI may do besides.

Page 1 has `MIDI IN` and `T1 CHANNEL` to `T3 CHANNEL` on K1 to K4; SELECT shows page 2 with `T4 CHANNEL`, `AUTO SELECT`, `SCREEN WAKE` and `LEARN CLEAR`.

| Row | Values | What it does |
| --- | --- | --- |
| `MIDI IN` | `CH1-4`, `SEL`, `CH5-8`, `CH9-12`, `CH13-16`, `TRACK` | `CH1-4`: channel 1 plays track 1 up to channel 4 for track 4 (`CH5-8` and the others: the same with those channels). `SEL`: every channel plays the selected track. `TRACK`: each track listens to the channel in its own row below. |
| `T1 CHANNEL` to `T4 CHANNEL` | `1` to `16`, `OMNI`, `OFF` | The channel of track 1 to 4 when `MIDI IN` is `TRACK`. Changing one sets `MIDI IN` to `TRACK` and shows `MIDI IN: TRACK`. |
| `AUTO SELECT` | switch | On: a note on a track's channel selects that track. |
| `SCREEN WAKE` | `+MIDI`, `PANEL` | What wakes a dark screen (`SCREEN OFF` in DISPLAY): `+MIDI` the panel and MIDI, `PANEL` only the panel. |
| `LEARN CLEAR` | K4 right, or OCT+ | Forgets every learned controller (`LEARN CLEARED`; with none, `NOTHING LEARNED`). |

`MIDI IN` and the four channels are saved with the project; the other rows are settings of the device.

<!-- maintainer: from the source, not checked on the emulator: the meaning of MIDI IN (params.c N_ROUTE comment, seq.c
     midi_base), OMNI / OFF (menu_items.c menu_vname), AUTO SELECT (PREF_MIDI_FOLLOW), SCREEN WAKE (PREF_WAKE_PANEL),
     project values (menu_items.c MI_PROJECT). AUTO SELECT shows a switch icon the probe cannot read. Checked: values
     and steps below, NOTHING LEARNED. -->

<!-- manual:example
in BUILD, tap GLO, tap GLO, turn ALGO +3, wait 1500 -> "MIDI" and "MIDI IN" and "CH1-4" and "T1 CHANNEL" and "T3 CHANNEL" and "PAGE 1/2"
in BUILD, tap GLO, tap GLO, turn ALGO +3, tap OCT+ -> "SEL"
in BUILD, tap GLO, tap GLO, turn ALGO +3, turn K1 +5 -> "TRACK"
in BUILD, tap GLO, tap GLO, turn ALGO +3, turn K2 +4 -> "T1 CHANNEL" and "5"
in BUILD, tap GLO, tap GLO, turn ALGO +3, turn K2 +1 -> "MIDI IN: TRACK"
in BUILD, tap GLO, tap GLO, turn SELECT +7, wait 1500 -> "T4 CHANNEL" and "4" and "AUTO SELECT" and "LEARN CLEAR" and "PAGE 2/2"
in BUILD, tap GLO, tap GLO, turn SELECT +7, turn K3 -1 -> "SCREEN WAKE" and "PANEL"
in BUILD, tap GLO, tap GLO, turn SELECT +7, turn K4 +1, tap OCT+ -> "NOTHING LEARNED"
in BUILD, tap GLO, tap GLO, turn SELECT +7, turn K4 +1 -> "NOTHING LEARNED"
-->

## 20.3 MIDI LEARN: a controller's knob on any parameter

<!-- manual:task "MIDI learn" "CC" "controller" "map a knob" "external controller" -->

**For:** turning a parameter from an external controller. Hold [GLO] in BUILD and press `D4` (`LEARN`): `MIDI LEARN ON`.

| Control | On the screen | What it does |
| --- | --- | --- |
| [GLO] held + `D4` | `MIDI LEARN ON` | Starts learning; again: stops. |
| Any knob, on any page | the parameter, then `= CC` and its number | Picks that knob's parameter on the selected track. The next CC that arrives is set to it. Then turn the next knob. |
| [OCT-] | `NO CC TO CLEAR` when none | Forgets the CC of the picked parameter. |
| [OCT+] | `LEARN DONE` | Finishes learning. |

One CC sets one parameter; learning it again moves it. All learned CCs are kept with the settings and cleared by `LEARN CLEAR` ([20.2](#202-the-midi-tab-which-channel-plays-which-track)).

<!-- maintainer: from the source, not checked on the emulator (no CC input): the footer text "LEARN: TURN A KNOB" /
     ": SEND A CC" / "= CC" (midi_learn.c ml_line; the probe does not see the footer row), the pick and learn rule
     and "kept with the settings" (midi_learn.c header). Checked: MIDI LEARN ON, NO CC TO CLEAR, LEARN DONE. -->

<!-- manual:example
in BUILD, hold GLO, D4 -> "MIDI LEARN ON"
in BUILD, hold GLO, D4, let go, tap EDIT, turn K1 +1, tap OCT- -> "NO CC TO CLEAR"
in BUILD, hold GLO, D4, let go, turn K1 +1, tap OCT+ -> "LEARN DONE"
-->

## 20.4 External clock: playing in time with other gear

<!-- manual:task "external clock" "MIDI clock" "sync" "slave" "start with the master" "resync" -->

**For:** following the tempo of a computer or another instrument. Set `CLK` on the CLOCK page to `USB` or `TRS` ([9.1](09-glo.md#91-clock-tempo-swing-and-the-clock-source)).

| Control | On the screen | What it does |
| --- | --- | --- |
| [PLAY] with no clock coming in | `RESYNC: NEED CLOCK` | Nothing starts until the clock arrives. |
| [PLAY] while stopped | `START: NEXT PULSE` or `START: NEXT BAR` | Waits and starts with the clock; which one is `EXT START` in the SYSTEM tab ([21.5](21-system.md#215-system-start-help-and-the-device)). [PLAY] again cancels the wait. |
| [GLO] held + [PLAY] | `RESYNC: NEXT BAR` | Restarts all tracks on the next bar of the master. |
| [GLO] held + `F4` | | Restarts on the next clock pulse. |

A bar needs a MIDI Start from the master first; without it the screen says `WAIT MIDI START`.

<!-- maintainer: checked: RESYNC: NEED CLOCK (CLK USB, PLAY, no clock in the emulator). From the source and
     docs/sequencer/external-clock.md, not checked on the emulator (it sends no clock): START: NEXT PULSE / NEXT BAR
     (ui_input.c 2105, transport_req 4/5), GLO + PLAY resync, GLO + F4 pulse restart, WAIT MIDI START.
     Timing on hardware: NOT RUN (owner). -->

<!-- manual:example
in BUILD, tap GLO, turn K3 +1, tap PLAY -> "RESYNC: NEED CLOCK"
in BUILD, tap GLO, turn K3 +2, tap PLAY -> "RESYNC: NEED CLOCK"
-->

<!-- manual:screens -->
<!--
For the maintainers, not the reader: the screens of this chapter (screen reference docs/manual/screens/).
none
-->
<!-- /manual:screens -->
