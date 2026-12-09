<!-- SPDX-License-Identifier: GPL-3.0-only -->
<!-- Copyright (C) 2026 bonszaimusic -->
# Troubleshooting & FAQ

> **📖 How does a page or a knob work? See the [Caravel manual](https://bonszaimusic.github.io/caravel/manual/)**: every page and every knob, with search and an A to Z index.


> **Before updating:** back up with the firmware and tool that read your FM-1 now, and keep both. Backups from before 1.0 are not imported. UC25HQ80 is recognized but not tested on a real unit by this project; m-bootloader is an external tool, not part of the firmware.

> **Switching to another firmware (for example through the Firmware Hub) needs Caravel 1.1.1 or later.** Caravel 1.0.0 and 1.1.0 ignore the Hub's update command. [What to do](#switching-to-another-firmware-firmware-hub).

USB connections, firmware changes and recovery for the M-VAVE FM-1.
Last reviewed: **30 October 2026**. Reported recoveries are individual observations;
they do not establish a universal fix or the cause of a fault.

[Web installer](https://bonszaimusic.github.io/caravel/webapp/installer/) ·
[Installation guide](installing.md) ·
[Report a problem](https://github.com/bonszaimusic/caravel/issues/new/choose)

**Before installing or restoring firmware:** save your projects, presets and settings
while communication still works. Keep the backup outside the FM-1. Do not unplug
USB or switch off during writing. Recovery can change or erase stored data.

## Find your symptom

| What you see | Start here |
| --- | --- |
| Windows reports an unknown USB device or a failed device-descriptor request | [USB device not recognized](#usb-device-not-recognized) |
| The computer sees MIDI, but the browser says FM-1 not found | [FM-1 not found](#fm-1-not-found) |
| Caravel's installer works, but another installer does not find the unit | [Changing firmware](#changing-firmware) |
| The Firmware Hub says "the device stopped after 0 requests" or "the loader stopped after 0 requests", or the FM-1 screen is black after an install from the Hub | [Switching to another firmware (Firmware Hub)](#switching-to-another-firmware-firmware-hub) |
| Return to official firmware stops with Update Failed -5 | [Stock return error -5](#stock-return-error--5) |
| You need to understand OCT-/OCT+, M-Flasher or m-bootloader | [Recovery tools](#recovery-tools) |

## USB device not recognized

**Symptom:** Windows Device Manager shows an unknown USB device, possibly with
“Device descriptor request failed”. Charging and sound can still work.

1. Use a known working **data cable** directly into the computer. Try another
   port without a hub. Charging alone does not confirm a working data path.
2. With no update in progress, compare starting the FM-1 with USB already
   connected and connecting it after Caravel has started.
3. If available, check another computer or an Android phone with USB host/OTG
   support and a suitable data connection. Record whether the operating system
   sees any USB device; a browser's “not found” message is less specific.
4. If Caravel runs but USB remains unavailable, see [UBOOT](#uboot-and-the-normal-update-loader).
   Record what the computer detects in that mode.

**Reported recovery — [issue #22](https://github.com/bonszaimusic/caravel/issues/22#issuecomment-6522017444):**
With Caravel 0.3.3, a user reported unsuccessful Windows and Android attempts.
After repeating OCT-/OCT+ and changing to a front PC port with a **USB-C-to-C**
connection, M-Flasher detected the FM-1 and restored stock firmware. A subsequent
black screen cleared after reconnecting the same C-to-C path and switching on again.
The issue was closed after recovery. Port, cable path and retry count changed
together: this does **not** prove that C-to-C is required, or that repeated attempts
will fix every unit. The original cause remains unconfirmed.

## FM-1 not found

If the operating system recognizes the MIDI device, try the
[Caravel installer](https://bonszaimusic.github.io/caravel/webapp/installer/) in
Chrome or Edge, allow MIDI/SysEx access, and close other browser tabs and apps
that use MIDI. Private browsing is not a required recovery step.

If the operating system cannot recognize the device at all, first follow
[USB device not recognized](#usb-device-not-recognized).
If the unit is in UBOOT, the normal Web MIDI installer is not the matching tool.

**macOS audio-only problem:** if MIDI works but USB audio is missing, try
**MENU → SYSTEM → USB SERIAL → OFF**, exit the menu and reconnect.
This removes the optional developer serial interface while retaining USB-MIDI.
It is not an established fix for every descriptor or detection failure.

## Changing firmware

**Symptom:** Caravel's installer can communicate with the FM-1, but another
firmware installer cannot find it. This differs from an operating-system USB failure.
Different installers may recognize different device names or firmware identities;
check the destination project's supported installation path.

In a [community report](https://www.facebook.com/groups/1672219544562534/posts/1766323391818815/),
one user selected a previously saved official **V15 FM-1.fwsc** in Caravel's
**Return to official V15** flow, restored V15, then successfully installed Carnac.
This is a reported workaround, not proof that every firmware change requires V15.
The thread's separate error -5 report did not confirm the same successful recovery.

Use the exact official package requested by the installer; do not rename a newer
package to make it appear to be V15. Back up first: official firmware does not
open Caravel projects. If the return fails with -5, follow the next entry.

## Switching to another firmware (Firmware Hub)

**Needs Caravel 1.1.1 or later**. Back up first: other firmware does not open Caravel projects, and projects saved by Caravel 1.x do not open in older Caravel.

**Symptom.** On Caravel 1.0.0 or 1.1.0 the **Install** button of the Firmware Hub, or of another installer that uses the Classic update command, stops with *the device stopped after 0 requests: nothing was written* and the hint *The firmware on your FM-1 takes no updates*. Nothing was written and the FM-1 keeps running. If you install Caravel itself through the Hub, the Hub can instead stop later with *the loader stopped after 0 requests*: the FM-1 is then in its update loader with a black screen. It is not bricked; finish the update with Caravel's web installer or `tools/fm1_install.py` (with `--recovery-backup` and a backup you saved), as in [UBOOT and the normal update loader](#uboot-and-the-normal-update-loader).

**Cause.** Caravel 1.0.0 and 1.1.0 ignore the Classic update command on purpose: a Classic client could otherwise put an older firmware on a 1.x unit unasked, and 1.x projects do not open in older versions. Their update loader ignores it too, and the loader comes with the package that is being installed, so the Hub cannot finish installing the 1.0.0 or 1.1.0 package either.

**What changed in 1.1.1.** The running firmware accepts the command again but only *asks*: the screen shows **UPDATE VIA USB?** and *OLDER FW: NO 1.X DATA* (OCT- = NO, OCT+ = YES), in BUILD and in PLAY. Nothing is staged, erased or written without OCT+. The 1.1.1 update loader accepts the command as well, so the Hub can install the 1.1.1 package.

**What to do.**

1. **On Caravel 1.1.1 or later:** press Install in the Hub, then press **OCT+** on the FM-1 within about 8 seconds. If you press later, the FM-1 shows *PRESS INSTALL AGAIN*: press Install in the Hub again within one minute. **OCT-**, or no answer for one minute, cancels and writes nothing. The question does not appear in MENU, in the NAME screen or over another dialog: leave it and press Install again.
2. **On Caravel 1.0.0 or 1.1.0:** update once to 1.1.1 with Caravel's own installer (the web installer or `tools/fm1_install.py`), then use the Hub. As a reported alternative, use **Return to official V15** in Caravel's installer first and install the other firmware from there (see [Changing firmware](#changing-firmware)).

**What was tested.** On one FM-1, with a local build of 1.1.1 and a script that sends only the Classic command, as the Hub does: the question, the check of the package and the write all completed. The Hub itself in a browser has not been tried with 1.1.1: it installs the published package and its loader, so it can only work with 1.1.1 once the Hub offers it (the Hub looks for new releases every night).

## Stock return error -5

**Fixed in 0.7.2 as a candidate — [issue #4](https://github.com/bonszaimusic/caravel/issues/4).**
The reported sequence is verification reaching request 4, followed by
**Update Failed -5**; Caravel itself continues working.

**Cause.** Up to 0.7.1 the running firmware compared the official package's
first 16 KiB with the device's own flash head, before staging or flash writing.
Units whose head differs from the package's were refused, although the package
was the genuine one. A matching package hash does not establish a matching head.

**What to do.**
1. Update to **0.7.2** or later with the web installer (Caravel to Caravel works as before).
2. **Back up first.** Official firmware does not open Caravel projects, and the return can erase them.
3. Try **Return to official V15** again with the unmodified official `FM-1.fwsc`.

0.7.2 checks that the package's boot area is valid instead of requiring it to equal
yours, and still refuses a damaged package before erasing anything. This is a
**candidate fix**: it is tested on the host and on one FM-1 whose head equals V15's,
not yet on a unit that showed -5. If you still get -5, note the exact number, your
installed version and the package hash and write to the issue.

**Workaround before 0.7.2:** a reporter returned to V15 by installing Felucca 1.7.0 first
and then using that installer's return. M-Flasher uses a different recovery path, but it
is not a confirmed solution for -5 and depends on USB download-mode detection.

## UBOOT and the normal update loader

They are different connection modes:

| Mode | How it is used |
| --- | --- |
| Normal Caravel / its USB-MIDI update loader | The web installer starts the update handshake. An interrupted loader write can be resumed with the same installer. |
| Chip USB download mode (UBOOT) | Recovery tools such as M-Flasher communicate outside Caravel's normal MIDI implementation. The normal web installer may not find it. |

With **Caravel already running and playback stopped**, hold **OCT- and OCT+ together for about
5 seconds**. A countdown appears, then Caravel requests UBOOT; this transition
alone does not erase projects. Inspect the new USB entry on the computer.
The new USB entry is the chip's ROM download-mode device. Measured on a real FM-1 running Caravel 1.1.0 (macOS): **`WL80UBOOT1.00`**, USB ID `4c4a:8057`. The upstream M-Flasher guide names **`WL82 UBOOT1.00`**, so other chip revisions can report that name instead; both are the same download mode. Look for either name (or the USB ID) rather than for one exact string.

**Caravel 1.x also has a Web-Installer shortcut:** under **Recovery**, select
**Enter UBOOT for M-Flasher**. In Chrome/Edge, approve MIDI/SysEx access and
confirm the request. The installer verifies a **running Caravel 1.x / protocol 18**
device and sends only its UBOOT mode-switch command. It does **not** install,
erase or restore firmware, and cannot verify from Web MIDI whether the chip
successfully entered UBOOT. Check the device in M-Flasher afterward. A missing
MIDI device when already in UBOOT is normal: M-Flasher uses the chip's USB
download-mode interface, not the running firmware's MIDI port.

**Why the shortcut matters:** older M-Flasher versions can ignore the *running*
Caravel device because their MIDI device-name filter does not include
`Caravel`, and they send a legacy soft key that Caravel 1.x intentionally
ignores. The installer shortcut (or the two octave buttons) bypasses both
problems by entering ROM UBOOT directly. M-Flasher must still recognize the
resulting download-mode device. Keep a backup before using its flashing or
restore actions; those actions can alter the device even though this mode switch
does not. If UBOOT does not appear, do not repeatedly force firmware writes.

Holding both octave buttons **during power-on** opens Caravel's hardware
calibration instead. The running-firmware shortcut cannot help if Caravel never
reaches its main loop. A blank screen alone does not confirm UBOOT or a permanent failure.

## Recovery tools

| Tool | What it is |
| --- | --- |
| [M-Flasher](https://github.com/jvitkauskas/m-flasher) | An independent Windows/macOS/Linux application for whole-flash backups, restoration and firmware installation through the chip's USB download mode. |
| [m-bootloader](https://github.com/jvitkauskas/m-bootloader) | An optional replacement bootloader installed on the FM-1. Its power-on REC shortcut enters download mode; PLAY opens its recovery menu. These keys require m-bootloader to have been installed. |

M-Flasher saves a backup before writing and verifies writes. It still needs the
device to be reachable in download mode; it cannot communicate through an
undetected USB connection. Installing m-bootloader changes the boot area and is
a separate operation, not a prerequisite for every M-Flasher recovery.

Follow the upstream [M-Flasher usage guide](https://github.com/jvitkauskas/m-flasher/blob/main/docs/usage.md)
and check the proposed write and settings-erasure options before confirming.
Keep its full-flash backup. Both tools are community projects, not M-VAVE products;
Caravel does not install them automatically or guarantee recovery.

## What to include in a bug report

- Caravel version/build; computer OS or Android model/version; browser.
- Cable/adapter type, direct port or hub, and checks already attempted.
- Exact OS device name/error and hardware IDs, in normal mode and UBOOT if reached.
- Whether the octave-button countdown and UBOOT appeared; full installer log
  and the stage where it stopped.
- Package version and SHA-256 for a failed restore. Redact personal paths or identifiers;
  do not attach raw flash dumps, boot/key data or private projects publicly.

Add results to the matching existing issue, or [open a new issue](https://github.com/bonszaimusic/caravel/issues/new/choose).
