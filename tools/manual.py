#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 bonszaimusic
"""The user manual (docs/manual): chapters to read, a screen reference coupled to the firmware by the emulator.

  tools/manual.py build            the emulator with the manual's probe (-DWEB_DOC=1) into build/emu-doc
                                   (emcc if there is one, else the native validation image; needs build/gen)
  tools/manual.py update           rewrite what is generated: chapter and section numbers, contents lists, each chapter's
                                   list of screens, the screen reference (docs/manual/screens: facts, images), the README index;
                                   creates a missing chapter file as a stub
  tools/manual.py check            the gate (ui_storage shard): everything below; exit 1 with the reasons
  tools/manual.py check --static   only what needs no emulator
  tools/manual.py hash SCREEN      the covers line a chapter needs after its text was brought up to date for that screen
  Options: --wasm PATH (a WEB_DOC build to use instead of building one)

Chapters (CHAPTERS below) are docs/manual/NN-slug.md: narrative text for first-time users, numbered by `update` (# N, ## N.M),
with a one-sentence summary (<!-- manual:summary -->) for the README, examples and walkthroughs that run on the emulator,
and at the end the list of the chapter's screens.

Screens are the firmware's own tables, read from the emulator (felucca_web.c web_doc_sections): the quick layers (LAYERS[]),
the PLAY areas (UXL_AREA[]), the BUILD pages (PAGES[], by title) and HOME. Each has a generated page docs/manual/screens/<id>.md
and belongs to one chapter (SCREEN_CHAPTER, or the page's family: FAMILY_CHAPTER). A screen with a recipe (RECIPES) gets its
facts there: the screen as the emulator draws it, images, every key, knob and button tried, the messages.
Coupling: the chapter that explains a screen carries <!-- manual:covers SCREEN HASH -->, HASH = hash of the screen's facts.
A change that alters what the screen shows changes the facts, and the check fails until that chapter's text is updated in the
same commit (then `tools/manual.py hash SCREEN` gives the new line). Screens not explained yet are listed in
docs/manual/STUBS; the list may only shrink (compared with the merge base with origin/main when that has one).

EXAMPLES (<!-- manual:example ... -->, hidden from readers: checks for the gate; each line from power-on): `STEPS -> EXPECT`.
WALKTHROUGHS (<!-- manual:walkthrough ... -->, hidden; the numbered steps beside it are the reader's; the lines one after the other on one device): `WHAT TO DO | STEPS -> EXPECT`; the
first line starts with `in BUILD` or `in PLAY`.
  STEPS, separated by commas: `in BUILD` / `in PLAY` (from power-on, the intro closed by a key; BUILD: HOME held one
  second), `in PLAY LEAN` (PLAY with the page set 2 LEAN), `hold SEQ` (a button, held until `let go`), `let go`, `tap OCT-`, `long press HOME` (one second), a key by its
  note (`F3`, `C#4`: pressed and let go), keys together (`F3+A3+C4`: a chord), `turn K1 +2`, `wait 500` (ms). Buttons: FX SEL (or SCL) ENV LFO EDIT GLO HOME SAVE
  ARP SEQ PLAY REC OCT- OCT+; knobs: K1..K4 SELECT ALGO PRESETS; keys F3 .. G5.
  EXPECT: one or more "TEXT" joined by `and`: each is the header's message or a text on the screen, exactly;
  header "TEXT": the message or a text in the header (the top 28 rows); `no message`: no message is shown.
MARKED FIGURES (a screen image with numbered marks and a legend), written in a chapter as a comment:
  <!-- manual:figure NAME
  STEPS                         (the example language, from power-on)
  TARGET | what it is           (one line per mark: a text on the screen exactly, `TEXT@2` for its second place,
  ...                            or [header], [body], [footer])
  -->
  `update` writes the image (img/fig-NAME.svg) and the legend after it; `check` fails when a marked text is gone or the
  image or legend is no longer what the emulator shows.
DEVICE FIGURES (the front of the device with numbered controls, the screen from the emulator):
  <!-- manual:device NAME
  STEPS                         (what the display shows)
  CONTROL | LABEL | what it is  (CONTROL as tools/tutorial_device.py names it: KNOB 1-4, PRESETS, PAGES, KEYS, OCT ...)
  -->
  `update` writes img/dev-NAME.svg and the legend after it.
GALLERIES (several screens side by side, each with a caption):
  <!-- manual:gallery NAME
  LABEL | STEPS | caption       (one screen per line)
  -->
  `update` writes img/gal-NAME-LABEL.png and the table of pictures after it.
"""
import argparse, hashlib, json, os, re, shutil, struct, subprocess, sys, tempfile, zlib
from collections import Counter
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
DOCS = ROOT / 'docs/manual'
SCREENS = DOCS / 'screens'
IMG = DOCS / 'img'
STUBS = DOCS / 'STUBS'
WASM = ROOT / 'build/emu-doc/felucca.wasm'
sys.path.insert(0, str(ROOT / 'tools'))
PROBE = ROOT / 'web/emu/manual_probe.mjs'
NOTES = ['F', 'F#', 'G', 'G#', 'A', 'A#', 'B', 'C', 'C#', 'D', 'D#', 'E']
KEYS = [NOTES[i % 12] + str(3 + (i + 5) // 12) for i in range(27)]   # 0 = F3 .. 26 = G5
BUTTONS = {'FX': 'FX', 'SEL': 'SEL', 'SCL': 'SEL', 'ENV': 'ENV', 'LFO': 'LFO', 'EDIT': 'EDIT', 'GLO': 'GLO', 'HOME': 'HOME',
           'SAVE': 'SAVE', 'ARP': 'ARP', 'SEQ': 'SEQ', 'PLAY': 'PLAY', 'REC': 'REC', 'OCT-': 'OCTDN', 'OCT+': 'OCTUP'}
KNOBS = ['K1', 'K2', 'K3', 'K4', 'SELECT', 'ALGO', 'PRESETS']

# The chapters (laid out like the OXI One MKII manual: Getting started, one chapter per sound engine where OXI has one per
# sequencer mode, Going further ending with System and its quick reference): number, file slug, group, title, the summary
# a new (stub) chapter starts with.
CHAPTERS = [
    (1, 'overview', 'Getting started', 'Overview', 'What Caravel is, the hardware, the words this manual uses and how to read the screen.'),
    (2, 'workflow', 'Getting started', 'Workflow', 'The two levels, PLAY and BUILD, the page sets of PLAY and the quick layers.'),
    (3, 'first-steps', 'Getting started', 'First steps', 'Three walkthroughs to follow on the device: record a loop, build a sequence, save a project.'),
    (4, 'fx', 'By button', 'FX: SPACE and effects', 'The SPACE area of PLAY, the FX pages of BUILD and FX HOLD, the effects you play on the keys.'),
    (5, 'sel', 'By button', 'SEL: harmony and scales', 'The HARMONY area of PLAY, keys, scales and chords, and SEL SET.'),
    (6, 'env', 'By button', 'ENV: envelopes and macros', 'The SHAPE area of PLAY, the envelope and its destinations, the macros.'),
    (7, 'lfo', 'By button', 'LFO: modulation', 'The MOVE area of PLAY, the LFOs, RANDOM, JOURNEY and ELASTIC.'),
    (8, 'edit', 'By button', 'EDIT: sounds and engines', 'The SOUND area of PLAY, choosing an engine and a preset, the engine pages and EDIT SET.'),
    (9, 'glo', 'By button', 'GLO: mix and tempo', 'The MIX area of PLAY, the mix and tempo pages of BUILD and GLO SET: mute, solo, fill and tap tempo.'),
    (10, 'arp', 'By button', 'ARP: arpeggiator', 'The ARP area of PLAY and the arpeggiator pages.'),
    (11, 'seq', 'By button', 'SEQ and REC: loops and sequences', 'Loops in PLAY; in BUILD the step sequencer: the STEP page, removing notes, flags and the SEQ TOOLS.'),
    (12, 'save', 'By button', 'SAVE and HOME: projects and tracks', 'Saving projects, user presets and phrases; the HOME page with the four tracks.'),
    (13, 'analog', 'Reference', 'ANALOG', 'The ANALOG engine.'),
    (14, 'phys', 'Reference', 'PHYS', 'The PHYS engine.'),
    (15, 'sem', 'Reference', 'SEM', 'The SEM engine.'),
    (16, 'hades', 'Reference', 'HADES', 'The HADES engine.'),
    (17, 'drone', 'Reference', 'DRONE', 'The DRONE engine.'),
    (18, 'ensemble', 'Reference', 'ENSEMBLE', 'The ENSEMBLE engine.'),
    (19, 'noise', 'Reference', 'NOISE', 'The NOISE engine.'),
    (20, 'connectivity', 'Reference', 'Connectivity', 'MIDI in and out, MIDI learn and external clock.'),
    (21, 'system', 'Reference', 'System', 'The menu, installing and updating, user presets and backups.'),
    (22, 'quick-reference', 'Reference', 'Quick reference', 'All shortcuts on one page to print.'),
    (23, 'index', 'Reference', 'Index', 'Every page, quick layer, section and task from A to Z, with where to find it.'),
]
GROUPS = ['Getting started', 'By button', 'Reference']
SCREEN_CHAPTER = {'fx-hold': 'fx', 'glo-set': 'glo', 'sel-set': 'sel', 'edit-set': 'edit', 'seq-tools': 'seq', 'rec-set': 'seq',
                  'play-space': 'fx', 'play-harm': 'sel', 'play-shape': 'env', 'play-move': 'lfo', 'play-sound': 'edit',
                  'play-mix': 'glo', 'play-arp': 'arp', 'play-seq': 'seq', 'play-save': 'save', 'home': 'workflow'}
FAMILY_CHAPTER = {'ENV': 'env', 'LFO': 'lfo', 'FX': 'fx', 'SCL': 'sel', 'EDIT': 'edit', 'GLO': 'glo', 'SAVE': 'save',
                  'ARP': 'arp', 'SEQ': 'seq', 'TRK': 'save', 'HOME': 'save'}

# How a screen with facts is reached and what is tried there. 'open': example language (STEPS). 'shots': name -> STEPS,
# each an image. 'keys': key indices tried one by one from 'open'; 'knobs' turned +1; 'buttons' tapped.
RECIPES = {
    'page-step': {'open': 'in BUILD, tap SEQ', 'shots': {'step': 'in BUILD, tap SEQ'},
                  'knobs': ['K1', 'K2', 'K3', 'K4']},
    'seq-tools': {'open': 'in BUILD, hold SEQ',
                  'shots': {'open': 'in BUILD, hold SEQ', 'euclid': 'in BUILD, hold SEQ, F4'},
                  'keys': list(range(27)), 'knobs': ['K1', 'K2', 'K3', 'K4'], 'buttons': ['OCT-', 'OCT+']},
    'home': {'open': 'in BUILD', 'shots': {'tracks': 'in BUILD'}, 'knobs': ['PRESETS', 'ALGO']},
    'play-seq': {'open': 'in PLAY, tap SEQ', 'shots': {'loop': 'in PLAY, tap SEQ', 'vary': 'in PLAY, tap SEQ, turn SELECT +1'},
                 'keys': list(range(27)), 'knobs': ['K1', 'K2', 'K3', 'K4'], 'buttons': ['PLAY', 'REC', 'OCT-', 'OCT+']},
    'fx-hold': {'open': 'in BUILD, hold FX', 'shots': {'open': 'in BUILD, hold FX'},
                'keys': list(range(27)), 'knobs': ['K1', 'K2', 'K3', 'K4'], 'buttons': ['OCT-', 'OCT+']},
    'glo-set': {'open': 'in BUILD, hold GLO', 'shots': {'open': 'in BUILD, hold GLO'},
                'keys': list(range(27)), 'knobs': ['K1', 'K2', 'K3', 'K4'], 'buttons': ['PLAY', 'OCT-', 'OCT+']},
    'play-save': {'open': 'in PLAY, tap SAVE', 'shots': {'project': 'in PLAY, tap SAVE'}},
    'page-dly': {'open': 'in BUILD, tap FX, turn SELECT +1, turn K1 -1, turn SELECT +1',
                 'shots': {'dly': 'in BUILD, tap FX, turn SELECT +1, turn K1 -1, turn SELECT +1'}, 'knobs': ['K1', 'K2', 'K3', 'K4']},
    'play-space': {'open': 'in PLAY', 'shots': {'sends': 'in PLAY'}, 'knobs': ['K1', 'K2', 'K3', 'K4'],
                   'keys': list(range(27)), 'buttons': ['OCT-', 'OCT+']},
    'page-fx': {'open': 'in BUILD, tap FX', 'shots': {'fx': 'in BUILD, tap FX'}, 'knobs': ['K1', 'K2', 'K3', 'K4']},
    'page-fx-mode': {'open': 'in BUILD, tap FX, turn SELECT +1', 'shots': {'fx-mode': 'in BUILD, tap FX, turn SELECT +1'}, 'knobs': ['K1', 'K2', 'K3', 'K4']},
    'page-region': {'open': 'in BUILD, tap FX, turn SELECT +2', 'shots': {'region': 'in BUILD, tap FX, turn SELECT +2'}, 'knobs': ['K1', 'K2', 'K3', 'K4'], 'keys': list(range(27))},
    'page-texture': {'open': 'in BUILD, tap FX, turn SELECT +3', 'shots': {'texture': 'in BUILD, tap FX, turn SELECT +3'}, 'knobs': ['K1', 'K2', 'K3', 'K4'], 'keys': list(range(27))},
    'page-hall': {'open': 'in BUILD, tap FX, turn SELECT +4', 'shots': {'hall': 'in BUILD, tap FX, turn SELECT +4'}, 'knobs': ['K1', 'K2', 'K3', 'K4']},
    'page-chorus': {'open': 'in BUILD, tap FX, turn SELECT +5', 'shots': {'chorus': 'in BUILD, tap FX, turn SELECT +5'}, 'knobs': ['K1', 'K2', 'K3', 'K4']},
    'page-setup': {'open': 'in BUILD, tap FX, turn SELECT +6', 'shots': {'setup': 'in BUILD, tap FX, turn SELECT +6'}, 'knobs': ['K1', 'K2', 'K3', 'K4'], 'keys': list(range(27))},
    'page-insert': {'open': 'in BUILD, tap FX, turn SELECT +7', 'shots': {'insert': 'in BUILD, tap FX, turn SELECT +7'}, 'knobs': ['K1', 'K2', 'K3', 'K4']},
    'page-insert-2': {'open': 'in BUILD, tap FX, turn SELECT +8', 'shots': {'insert-2': 'in BUILD, tap FX, turn SELECT +8'}, 'knobs': ['K1', 'K2', 'K3', 'K4']},
    'page-detail': {'open': 'in BUILD, tap SEQ, turn K2 +1, turn SELECT +1, wait 2000',
                    'shots': {'detail': 'in BUILD, tap SEQ, turn K2 +1, turn SELECT +1, wait 2000'}, 'knobs': ['K1', 'K2', 'K3', 'K4']},
    'page-automation': {'open': 'in BUILD, tap SEQ, turn SELECT +2, wait 2000',
                        'shots': {'automation': 'in BUILD, tap SEQ, turn SELECT +2, wait 2000'}, 'knobs': ['K1', 'K2', 'K3', 'K4'],
                        'buttons': ['OCT+']},
    'rec-set': {'open': 'in BUILD, hold REC', 'shots': {'open': 'in BUILD, hold REC'},
                'keys': list(range(27)), 'knobs': ['K1', 'K2', 'K3', 'K4'], 'buttons': ['OCT-']},
    'play-mix': {'open': 'in PLAY, tap GLO', 'shots': {'level': 'in PLAY, tap GLO', 'tempo': 'in PLAY, tap GLO, tap GLO'},
                 'knobs': ['K1', 'K2', 'K3', 'K4']},
    'page-mixer': {'open': 'in BUILD, tap GLO, wait 2000', 'shots': {'mixer': 'in BUILD, tap GLO, wait 2000'}, 'knobs': ['K1', 'K2', 'K3', 'K4', 'ALGO']},
    'page-clock': {'open': 'in BUILD, tap GLO, turn SELECT +1, wait 2000', 'shots': {'clock': 'in BUILD, tap GLO, turn SELECT +1, wait 2000'},
                   'knobs': ['K1', 'K2', 'K3', 'K4']},
    'play-arp': {'open': 'in PLAY, tap ARP', 'shots': {'arp': 'in PLAY, tap ARP'}, 'knobs': ['K1', 'K2', 'K3', 'K4']},
    'page-arp': {'open': 'in BUILD, tap ARP, wait 2000', 'shots': {'arp': 'in BUILD, tap ARP, wait 2000'}, 'knobs': ['K1', 'K2', 'K3', 'K4']},
    'page-arp-2': {'open': 'in BUILD, tap ARP, turn SELECT +1, wait 2000', 'shots': {'arp-2': 'in BUILD, tap ARP, turn SELECT +1, wait 2000'},
                   'knobs': ['K1', 'K2', 'K3', 'K4']},
    'page-project': {'open': 'in BUILD, tap SAVE, wait 2000', 'shots': {'project': 'in BUILD, tap SAVE, wait 2000'}, 'knobs': ['K1', 'K2', 'K3', 'K4']},
    'page-user': {'open': 'in BUILD, tap SAVE, turn SELECT +1, wait 2000', 'shots': {'user': 'in BUILD, tap SAVE, turn SELECT +1, wait 2000'}, 'knobs': ['K1', 'K2', 'K3', 'K4']},
    'page-presets': {'open': 'in BUILD, tap SAVE, turn SELECT +2, wait 2000', 'shots': {'presets': 'in BUILD, tap SAVE, turn SELECT +2, wait 2000'}, 'knobs': ['K1', 'K2', 'K3', 'K4']},
    'page-phrases': {'open': 'in BUILD, tap SAVE, turn SELECT +3, wait 2000', 'shots': {'phrases': 'in BUILD, tap SAVE, turn SELECT +3, wait 2000'}, 'knobs': ['K1', 'K2', 'K3', 'K4']},
    'page-tools': {'open': 'in BUILD, tap SAVE, turn SELECT +4, wait 2000', 'shots': {'tools': 'in BUILD, tap SAVE, turn SELECT +4, wait 2000'}, 'knobs': ['K1', 'K2', 'K3', 'K4']},
    'play-harm': {'open': 'in PLAY, tap SEL', 'shots': {'chords': 'in PLAY, tap SEL'}, 'knobs': ['K1', 'K2', 'K3', 'K4']},
    'page-harm': {'open': 'in BUILD, tap SEL, turn SELECT +1, turn K1 +1, wait 2000', 'shots': {'harm': 'in BUILD, tap SEL, turn SELECT +1, turn K1 +1, wait 2000'}, 'knobs': ['K1', 'K2', 'K3', 'K4']},
    'page-key': {'open': 'in BUILD, tap SEL, turn SELECT +1, turn K1 +1, turn SELECT +1, wait 2000', 'shots': {'key': 'in BUILD, tap SEL, turn SELECT +1, turn K1 +1, turn SELECT +1, wait 2000'}, 'knobs': ['K1', 'K2', 'K3', 'K4']},
    'page-chord': {'open': 'in BUILD, tap SEL, turn SELECT +1, turn K1 +1, turn SELECT +2, wait 2000', 'shots': {'chord': 'in BUILD, tap SEL, turn SELECT +1, turn K1 +1, turn SELECT +2, wait 2000'}, 'knobs': ['K1', 'K2', 'K3', 'K4']},
    'page-harmony': {'open': 'in BUILD, tap SEL, turn SELECT +2, wait 2000', 'shots': {'harmony': 'in BUILD, tap SEL, turn SELECT +2, wait 2000'}, 'knobs': ['K1', 'K2', 'K3', 'K4']},
    'sel-set': {'open': 'in BUILD, hold SEL', 'shots': {'open': 'in BUILD, hold SEL'}, 'keys': list(range(27)), 'knobs': ['K1', 'K2', 'K3', 'K4'], 'buttons': ['OCT-']},
    'page-slicer': {'open': 'in BUILD, tap FX, turn SELECT +9', 'shots': {'slicer': 'in BUILD, tap FX, turn SELECT +9'}, 'knobs': ['K1', 'K2', 'K3', 'K4']},
    'play-shape': {'open': 'in PLAY, tap ENV', 'shots': {'env': 'in PLAY, tap ENV'}, 'knobs': ['K1', 'K2', 'K3', 'K4']},
    'page-env': {'open': 'in BUILD, tap ENV, wait 2000', 'shots': {'env': 'in BUILD, tap ENV, wait 2000'}, 'knobs': ['K1', 'K2', 'K3', 'K4']},
    'page-macro-1-4': {'open': 'in BUILD, tap ENV, turn SELECT +1, wait 2000', 'shots': {'macro-1-4': 'in BUILD, tap ENV, turn SELECT +1, wait 2000'}, 'knobs': ['K1', 'K2', 'K3', 'K4']},
    'page-env-dest': {'open': 'in BUILD, tap ENV, turn SELECT +2, wait 2000', 'shots': {'env-dest': 'in BUILD, tap ENV, turn SELECT +2, wait 2000'}, 'knobs': ['K1', 'K2', 'K3', 'K4']},
    'page-macro-map': {'open': 'in BUILD, tap ENV, turn SELECT +3, wait 2000', 'shots': {'macro-map': 'in BUILD, tap ENV, turn SELECT +3, wait 2000'}, 'knobs': ['K1', 'K2', 'K3', 'K4']},
    'play-move': {'open': 'in PLAY, tap LFO', 'shots': {'lfo-live': 'in PLAY, tap LFO'}, 'knobs': ['K1', 'K2', 'K3', 'K4']},
    'page-random': {'open': 'in BUILD, tap LFO, turn SELECT +7, wait 2000', 'shots': {'random': 'in BUILD, tap LFO, turn SELECT +7, wait 2000'}, 'knobs': ['K1', 'K2', 'K3', 'K4']},
    'page-journey': {'open': 'in BUILD, tap LFO, turn SELECT +8, wait 2000', 'shots': {'journey': 'in BUILD, tap LFO, turn SELECT +8, wait 2000'}, 'knobs': ['K1', 'K2', 'K3', 'K4']},
    'page-spring': {'open': 'in BUILD, tap LFO, turn SELECT +9, wait 2000', 'shots': {'spring': 'in BUILD, tap LFO, turn SELECT +9, wait 2000'}, 'knobs': ['K1', 'K2', 'K3', 'K4']},
    'page-pair': {'open': 'in BUILD, tap LFO, turn SELECT +10, wait 2000', 'shots': {'pair': 'in BUILD, tap LFO, turn SELECT +10, wait 2000'}, 'knobs': ['K1', 'K2', 'K3', 'K4']},
    'page-lfo-dest': {'open': 'in BUILD, tap LFO, wait 2000', 'shots': {'lfo-dest': 'in BUILD, tap LFO, wait 2000'}, 'knobs': ['K1', 'K2', 'K3', 'K4']},
    'page-lfo': {'open': 'in BUILD, tap LFO, wait 2000', 'shots': {'lfo': 'in BUILD, tap LFO, wait 2000'}, 'knobs': ['K1', 'K2', 'K3', 'K4']},
    'page-lfo-sync': {'open': 'in BUILD, tap LFO, turn SELECT +1, wait 2000', 'shots': {'lfo-sync': 'in BUILD, tap LFO, turn SELECT +1, wait 2000'}, 'knobs': ['K1', 'K2', 'K3', 'K4']},
    'page-lfo2': {'open': 'in BUILD, tap LFO, turn SELECT +2, wait 2000', 'shots': {'lfo2': 'in BUILD, tap LFO, turn SELECT +2, wait 2000'}, 'knobs': ['K1', 'K2', 'K3', 'K4']},
    'page-lfo2-sync': {'open': 'in BUILD, tap LFO, turn SELECT +3, wait 2000', 'shots': {'lfo2-sync': 'in BUILD, tap LFO, turn SELECT +3, wait 2000'}, 'knobs': ['K1', 'K2', 'K3', 'K4']},
    'page-mod': {'open': 'in BUILD, tap LFO, turn SELECT +4, wait 2000', 'shots': {'mod': 'in BUILD, tap LFO, turn SELECT +4, wait 2000'}, 'knobs': ['K1', 'K2', 'K3', 'K4']},
    'page-springs': {'open': 'in BUILD, tap LFO, turn SELECT +6, wait 2000', 'shots': {'springs': 'in BUILD, tap LFO, turn SELECT +6, wait 2000'}, 'knobs': ['K1', 'K2', 'K3', 'K4']},
    'play-sound': {'open': 'in PLAY, tap EDIT', 'shots': {'knobs': 'in PLAY, tap EDIT'}, 'knobs': ['K1', 'K2', 'K3', 'K4']},
    'page-edit-1': {'open': 'in BUILD, tap EDIT, wait 2000', 'shots': {'edit-1': 'in BUILD, tap EDIT, wait 2000'}, 'knobs': ['K1', 'K2', 'K3', 'K4']},
    'page-edit-2': {'open': 'in BUILD, tap EDIT, turn SELECT +1, wait 2000', 'shots': {'edit-2': 'in BUILD, tap EDIT, turn SELECT +1, wait 2000'}, 'knobs': ['K1', 'K2', 'K3', 'K4']},
    'page-voice': {'open': 'in BUILD, tap EDIT, turn SELECT +2, wait 2000', 'shots': {'voice': 'in BUILD, tap EDIT, turn SELECT +2, wait 2000'}, 'knobs': ['K1', 'K2', 'K3', 'K4']},
    'page-voice-2': {'open': 'in BUILD, tap EDIT, turn SELECT +3, wait 2000', 'shots': {'voice-2': 'in BUILD, tap EDIT, turn SELECT +3, wait 2000'}, 'knobs': ['K1', 'K2', 'K3', 'K4']},
    'page-filter': {'open': 'in BUILD, tap EDIT, turn SELECT +4, wait 2000', 'shots': {'filter': 'in BUILD, tap EDIT, turn SELECT +4, wait 2000'}, 'knobs': ['K1', 'K2', 'K3', 'K4']},
    'page-more': {'open': 'in BUILD, tap EDIT, turn SELECT +5, wait 2000', 'shots': {'more': 'in BUILD, tap EDIT, turn SELECT +5, wait 2000'}, 'knobs': ['K1', 'K2', 'K3', 'K4']},
    'page-sem-mode': {'open': 'in BUILD, tap SAVE, turn SELECT +2, turn K2 +2, wait 2000, tap EDIT, turn SELECT +1, wait 2000', 'shots': {'sem-mode': 'in BUILD, tap SAVE, turn SELECT +2, turn K2 +2, wait 2000, tap EDIT, turn SELECT +1, wait 2000'}, 'knobs': ['K1', 'K2', 'K3', 'K4']},
    'edit-set': {'open': 'in BUILD, hold EDIT', 'shots': {'open': 'in BUILD, hold EDIT'}, 'keys': list(range(27)), 'knobs': ['K1', 'K2', 'K3', 'K4'], 'buttons': ['OCT-']},
}

# Screens in the firmware's tables that the production build never shows (the reason, and what keeps that true): neither
# explained nor in STUBS. The chapter named in the reason carries an example that fails once the screen can be reached.
SHIMMER_OFF = ('SHIMMER is off in the production build (tools/build.py CARAVEL_SHIMMER_OFF=1): FX MODE offers only DELAY '
               'and STASIS (checked by an example in chapter 4).')
ENGINE_OFF = ('A page of an engine this firmware does not offer (FM6, DRUM, SLICE: engines.c eng_ok allows only ANALOG, PHYS, '
              'SEM, HADES, DRONE and ENSEMBLE; checked by an example in chapter 8, EDIT SET).')
NOT_SHOWN = {'page-shimmer': SHIMMER_OFF, 'page-shimmer-route': SHIMMER_OFF,
             **{s: ENGINE_OFF for s in ('page-x-kit', 'page-x-mod', 'page-x-sound', 'page-x-sound-2', 'page-x-mode', 'page-x-layer',
                                        'page-lanes', 'page-lanes-2', 'page-slices', 'page-operator', 'page-op-env', 'page-operator-2',
                                        'page-op1-env', 'page-op2-env', 'page-op3-env', 'page-op4-env', 'page-op-level')}}


class Fail(Exception):
    pass


# ------------------------------------------------------------------ sections ---
def slug(s):
    return re.sub(r'[^a-z0-9]+', '-', s.lower()).strip('-')


def families():
    text = (ROOT / 'firmware/src/params.c').read_text()
    m = re.search(r'enum \{ (FAM_HOME,[^}]*)\}', text)
    return [n.strip()[4:] for n in m.group(1).replace('\n', ' ').split(',') if n.strip().startswith('FAM_') and n.strip() != 'FAM_COUNT']


def sections(raw):
    """[(id, title, kind, what)] in the manual's order, from web_doc_sections(); kind: layer, play, home, page:FAMILY"""
    fam = families()
    out, seen = [], set()
    def add(i, title, kind, what):
        if i not in seen:
            seen.add(i); out.append((i, title, kind, what))
    rows = [l.split('\t') for l in raw.splitlines() if l]
    for r in rows:
        if r[0] == 'layer':
            m = re.fullmatch(r'\[(\w+)\] (.+)', r[1])
            add(slug(m.group(1) + ' ' + m.group(2)), r[1].replace('[', '').replace(']', ''), 'layer',
                'Quick layer: hold %s.' % ('SEL' if m.group(1) in ('SCL', 'SEL') else m.group(1)))
    for r in rows:
        if r[0] == 'play':
            add('play-' + slug(r[1]), r[1], 'play', 'PLAY area %s.' % r[1])
    add('home', 'HOME', 'home', 'BUILD: the HOME page (the tracks).')
    for r in rows:
        if r[0] == 'page' and r[1].strip():
            f = fam[int(r[2])] if int(r[2]) < len(fam) else r[2]
            add('page-' + slug(r[1]), r[1], 'page:' + f, 'BUILD page in the %s family.' % f)
    return out



# ------------------------------------------------------------------ page map ---
# Where each page is: PLAY (set ALL, set LEAN) and BUILD, from the firmware (felucca_web.c web_doc_pagemap: the views PLAY
# shows per set; web_doc_where: the BUILD page after each SELECT turn). A chapter marks a page with
#   <!-- manual:page BUTTON NAME -->      (NAME: the PLAY page's name, a page only BUILD has, LOOP, or the quick layer)
# and update writes the line under it; chapter 2 gets the whole map (<!-- manual:pagemap -->).
PAGE = re.compile(r'<!-- manual:page (\w+) ([^>]+?) -->\n')
WHEREOUT = r'<!-- manual:where-out: written by tools/manual.py update; never edit by hand -->\n.*?<!-- /manual:where-out -->\n'
PAGEMAP = re.compile(r'<!-- manual:pagemap -->\n.*?<!-- /manual:pagemap -->', re.S)
AREA_BUTTON = {'SPACE': 'FX', 'HARM': 'SEL', 'SHAPE': 'ENV', 'MOVE': 'LFO', 'SOUND': 'EDIT', 'MIX': 'GLO', 'ARP': 'ARP',
               'SEQ': 'SEQ', 'SAVE': 'SAVE'}
BUTTON_ORDER = ['FX', 'SEL', 'ENV', 'LFO', 'EDIT', 'GLO', 'ARP', 'SEQ', 'SAVE']
SCOPE_NAME = {0: 'TRACK', 1: 'GLOBAL', 2: 'TRACK', 3: 'TRACK'}
LAYER_HEADER = {}     # a quick layer's table name -> the name its header shows, where they differ
# The device menu (ui_menu.c): in BUILD, [GLO] tapped twice quickly; ALGO steps through its tabs. Its tabs join [GLO]'s rows
# of the map as 'MENU <TAB>' (kind menu), read from the emulator: the tab bar names every tab in ALGO order (two rows,
# round 1 of the 2026-12-18 guess test), the tab k is the k-th name.
MENU_OPEN, MENU_BUTTON, MENU_HEADER = 'in BUILD, tap GLO, tap GLO', 'GLO', 'SYSTEM'
MENU_BAR_Y = 61                             # ui_menu.c: the tab rows end above it (MP_Y - 3)


def menu_tabs(wasm):
    """[tab name] of the device menu, in ALGO order"""
    row = probe(wasm, [{'id': '0', 'steps': steps(MENU_OPEN) + [['capture', '0']]}])['results']['0'][0]
    h, b, f = regions(row)
    if MENU_HEADER not in [clean(x['text']) for x in h]:
        raise Fail('page map: %s does not show the menu (header %s; tools/manual.py MENU_OPEN)' % (MENU_OPEN, MENU_HEADER))
    out = [clean(x['text']) for ln in lines(b) for x in ln if not isinstance(x, str) and x['y1'] < MENU_BAR_Y]
    if len(out) < 2 or len(set(out)) != len(out):
        raise Fail('page map: the menu tab bar shows %s, not the tabs\' names once each' % out)
    return out


LFO_SETUPS = ('RANDOM', 'JOURNEY', 'SPRING', 'PAIR')                # BUILD only: the setup of a verb PLAY has


def page_map(wasm, secs):
    """{button: [row]}; row: kind (play / build / layer), name, n (PLAY page n of total), lean, page (BUILD title), sel
    (SELECT turns from the button's first BUILD page), scope"""
    raw = probe(wasm, [], want_pagemap=True)['pagemap']
    views, pages = {0: {}, 1: {}}, {}
    for r in [l.split('\t') for l in raw.splitlines() if l]:
        if r[0] == 'view':
            views[int(r[1])].setdefault(r[2], []).append((r[4], int(r[5])))
        elif r[0] == 'page':
            pages[int(r[1])] = {'title': r[3], 'visible': r[4] == '1', 'scope': int(r[5])}
    sc = []
    for b in BUTTON_ORDER:
        for d in (1, -1):
            st = steps('in BUILD, tap ' + b) + [['capture', '0']]
            for i in range(16):
                st += [['turn', 'SELECT', d], ['capture', str(i + 1)]]
            sc.append({'id': '%s%+d' % (b, d), 'steps': st})
    res = probe(wasm, sc)['results']
    route = {b: {} for b in BUTTON_ORDER}                          # button -> {page index: SELECT turns}
    for b in BUTTON_ORDER:
        for d in (1, -1):
            last, same = None, 0
            for i, row in enumerate(res['%s%+d' % (b, d)]):
                w = row['where']
                same = same + 1 if w == last else 0
                if same == 2:                                      # the end (one repeat: two views of one page, as
                    break                                          # [SEL]'s CHORDS and HARM, GLOBAL and PROGRESSION)
                last = w
                if w.isdigit() and int(w) not in route[b]:
                    route[b][int(w)] = d * i
    layers, held = {}, {}
    for sid, title, kind, what in secs:
        m = re.fullmatch(r'Quick layer: hold (\w+)\.', what) if kind == 'layer' else None
        if m:
            layers[m.group(1)] = title
    shot = probe(wasm, [{'id': b, 'steps': steps('in BUILD, hold ' + b) + [['capture', '0']]} for b in layers])['results']
    for b, title in layers.items():                                  # the name the layer's header shows
        name = LAYER_HEADER.get(title, title)
        if name not in [t['text'] for t in shot[b][0]['texts']]:
            raise Fail('page map: holding [%s] does not show %s (tools/manual.py LAYER_HEADER)' % (b, name))
        held[b] = name
    out = {}
    for area, b in AREA_BUTTON.items():
        rows, allv, leanv = [], views[0].get(area, []), views[1].get(area, [])
        for k, (name, pg) in enumerate(allv):
            rows.append({'kind': 'play', 'name': name, 'n': k + 1, 'of': len(allv), 'lean': (name, pg) in leanv,
                         'page': pages[pg]['title'] if pg in route[b] else None, 'sel': route[b].get(pg),
                         'scope': SCOPE_NAME.get(pages[pg]['scope']) if pg >= 0 else None})
        used = {pg for _, pg in allv}
        for pg, n in sorted(route[b].items(), key=lambda x: x[1]):
            if pg not in used:
                title = pages[pg]['title']
                if b == 'LFO' and title in LFO_SETUPS:             # (the header of these says SETUP: ui_uxl.c uxl_build_mark)
                    title += ' SETUP'
                rows.append({'kind': 'build', 'name': title, 'page': title, 'sel': n,
                             'scope': SCOPE_NAME.get(pages[pg]['scope'])})
        for lb in ([b, 'REC'] if b == 'SEQ' else [b]):              # (REC's layer belongs with SEQ: 11 SEQ and REC)
            if lb in layers:
                rows.append({'kind': 'layer', 'name': held[lb], 'screen': layers[lb], 'btn': lb})
        names = [r['name'] for r in rows]
        dup = {x for x in names if names.count(x) > 1}
        if dup:
            raise Fail('page map: [%s] has two pages named %s' % (b, ', '.join(sorted(dup))))
        if b == MENU_BUTTON:
            rows += [{'kind': 'menu', 'name': 'MENU ' + n, 'tab': n, 'algo': i} for i, n in enumerate(menu_tabs(wasm))]
        out[b] = rows
    return out


def where_line(b, r):
    on = lambda x: '●' if x else '○'
    play = r['kind'] == 'play'
    build = r['kind'] != 'play' or r['page'] is not None
    how = []
    if play:
        how.append('in PLAY: tap [%s]%s' % (b, ', page %d of %d' % (r['n'], r['of']) if r['of'] > 1 else ''))
    if r['kind'] == 'layer':
        how.append('in BUILD: hold [%s]' % r['btn'])
    elif r['kind'] == 'menu':
        how.append('in BUILD: tap [%s] twice quickly (the menu)%s' % (b, ', turn ALGO %+d' % r['algo'] if r['algo'] else ''))
    elif build:
        how.append('in BUILD: tap [%s]%s%s' % (b, ', turn SELECT %+d' % r['sel'] if r['sel'] else '',
                                              ' (page `%s`)' % r['page'] if r['page'] != r['name'] else ''))
    line = '**Where:** PLAY·ALL %s · PLAY·LEAN %s · BUILD %s — %s' % (
        on(play), on(play and r['lean']), on(build), '; '.join(how))
    if r.get('scope'):
        line += ' · applies to: %s' % ('this track' if r['scope'] == 'TRACK' else 'all tracks')
    return line


def page_row(pm, b, name):
    for r in pm.get(b, []):
        if r['name'] == name:
            return r
    raise Fail('<!-- manual:page %s %s -->: no such page; [%s] has: %s' % (
        b, name, b, ', '.join(r['name'] for r in pm.get(b, [])) or 'nothing'))


def page_marks(text):
    """[(button, name, heading title, anchor)] of a numbered chapter"""
    hs, out = headings(text), []
    for m in PAGE.finditer(text):
        h = [x for x in hs if x[0] < m.start()]
        out.append((m.group(1), m.group(2).strip(), h[-1][2] if h else '', h[-1][3] if h else ''))
    return out


def with_pages(text, pm):
    if pm is None:
        return text
    pmap, idx, index = pm
    text = INDEXBLOCK.sub(lambda _: index, text)
    out, pos = [], 0
    for m in PAGE.finditer(text):
        r = page_row(pmap, m.group(1), m.group(2).strip())
        out.append(text[pos:m.end()])
        rest = re.match(WHEREOUT, text[m.end():], re.S)
        out.append('<!-- manual:where-out: written by tools/manual.py update; never edit by hand -->\n%s\n'
                   '<!-- /manual:where-out -->\n' % where_line(m.group(1), r))
        pos = m.end() + (rest.end() if rest else 0)
    out.append(text[pos:])
    text = ''.join(out)
    return PAGEMAP.sub(lambda _: pagemap_md(pmap, idx), text)


def pagemap_md(pmap, idx):
    on = lambda x: '●' if x else '○'
    t = ['<!-- manual:pagemap -->',
         'The pages of each button with the factory project: track 1 plays ANALOG, and other engines have other SOUND pages. '
         '\u25cf yes, \u25cb no.', '']
    for b in BUTTON_ORDER:
        rows = pmap.get(b, [])
        area = next(a for a, x in AREA_BUTTON.items() if x == b)
        t += ['**[%s]**, in PLAY the area %s' % (b, area), '',
              '| In PLAY (set ALL) | Also in LEAN | In BUILD | Explained in |', '| --- | :---: | --- | --- |']
        for r in rows:
            where = idx.get((b, r['name']))
            link = '[%s](%s#%s)' % (where[2], where[0], where[3]) if where else '—'
            if r['kind'] == 'play':
                bcell = '—' if r['page'] is None else '`%s`%s' % (r['page'], ', SELECT %+d' % r['sel'] if r['sel'] else '')
                t.append('| %d `%s` | %s | %s | %s |' % (r['n'], r['name'], on(r['lean']), bcell, link))
            elif r['kind'] == 'build':
                t.append('| — | | `%s`%s | %s |' % (r['name'], ', SELECT %+d' % r['sel'] if r['sel'] else '', link))
            elif r['kind'] == 'menu':
                t.append('| — | | tap [%s] twice: menu tab `%s`%s | %s |' % (b, r['tab'], ', ALGO %+d' % r['algo'] if r['algo'] else '', link))
            else:
                t.append('| — | | hold [%s]: `%s` | %s |' % (r['btn'], r['name'], link))
        t.append('')
    return '\n'.join(t) + '<!-- /manual:pagemap -->'


def page_index(texts):
    """{(button, name): (file, chapter title, heading title, anchor)} of every <!-- manual:page --> in the chapters"""
    idx = {}
    for c, text in texts.items():
        for b, n, h, a in page_marks(numbered(text, c[0])):
            idx.setdefault((b, n), (chapter_file(c).name, c[3], h, a))      # (a page marked twice: its first place)
    return idx


# ------------------------------------------------------------------- index ---
# Chapter 22 is written by update: the pages and quick layers of the map, the sections of the written chapters, and the
# tasks a chapter names under a heading with <!-- manual:task "remove a note" "delete a step" --> (words a reader may look
# for that the heading does not use).
TASK = re.compile(r'<!-- manual:task ((?:"[^"]+" ?)+)-->')
INDEXBLOCK = re.compile(r'<!-- manual:index -->\n.*?<!-- /manual:index -->', re.S)
BUTTON_CHAPTER = {'FX': 'fx', 'SEL': 'sel', 'ENV': 'env', 'LFO': 'lfo', 'EDIT': 'edit', 'GLO': 'glo', 'ARP': 'arp',
                  'SEQ': 'seq', 'SAVE': 'save'}


VIEWS = ('play-all', 'play-lean', 'build')        # the website's view switch: PLAY with set ALL, with set LEAN, BUILD


def row_views(r):
    """the views a page of the map is in"""
    v = set()
    if r['kind'] == 'play':
        v.add('play-all')
        if r.get('lean'):
            v.add('play-lean')
    if r['kind'] != 'play' or r.get('page') is not None:
        v.add('build')
    return v


def anchor_views(texts, pmap):
    """{(file, anchor): views} of every ## and ### heading, from its <!-- manual:page --> marks (a ## with ### under it: theirs
    too); a heading without marks gets its chapter's views. {chapter: views}: a button's chapter, the views of the button's
    pages in the map (written or not); every other chapter, all views."""
    out, chap = {}, {}
    for c, text in texts.items():
        num = numbered(text, c[0])
        hs = headings(num)
        marks = [(m.start(), row_views(page_row(pmap, m.group(1), m.group(2).strip()))) for m in PAGE.finditer(num)]
        btn = next((k for k, x in BUTTON_CHAPTER.items() if x == c[1]), None)   # a button's chapter: the views of its pages
        chap[c] = set().union(*[row_views(r) for r in pmap.get(btn, [])]) if btn else set(VIEWS)
        parent = set()
        for k, (pos, lvl, title, anc) in enumerate(hs):
            end = next((h[0] for h in hs[k + 1:] if h[1] <= lvl), len(num))
            own = set().union(*[v for p, v in marks if pos < p < end]) if marks else set()
            if lvl == 2:
                parent = own
            out[(chapter_file(c).name, anc)] = own or (parent if lvl > 2 else set()) or chap[c]   # a ### without: its ##'s
    return out, chap


def views_tag(v):
    return '<!-- views: %s -->' % ' '.join(x for x in VIEWS if x in v)


def index_md(pmap, idx, texts, secs):
    by_key = {c[1]: c for c in CHAPTERS}
    av, chap = anchor_views(texts, pmap)
    ent = []                                                            # (name, what, [links], views)
    for c, text in sorted(texts.items()):
        if c[1] == 'index':
            continue
        num = numbered(text, c[0])
        hs = headings(num)
        f = chapter_file(c).name
        for pos, lvl, title, anc in hs:
            if lvl == 2:
                name = re.sub(r'^\d+\.\d+ ', '', title)
                ent.append((name, 'section', ['[%s](%s#%s)' % (title.split(' ')[0], f, anc)], av[(f, anc)]))
        for m in TASK.finditer(num):
            h = [x for x in hs if x[0] < m.start()]
            if not h:
                raise Fail('%s: <!-- manual:task --> before the first heading' % f)
            for t in re.findall(r'"([^"]+)"', m.group(1)):
                ent.append((t, 'task', ['[%s %s](%s#%s)' % (h[-1][2].split(' ')[0], re.sub(r'^\d+\.\d+ ', '', h[-1][2]), f, h[-1][3])],
                            av[(f, h[-1][3])]))
    for b, rows in pmap.items():
        bc = by_key[BUTTON_CHAPTER[b]]
        for r in rows:
            w = idx.get((b, r['name']))
            links = ['[%s](%s#%s)' % (w[2].split(' ')[0], w[0], w[3])] if w else ['[%d](%s)' % (bc[0], chapter_file(bc).name)]
            title = r.get('page') if r['kind'] != 'layer' else r['screen']
            v = row_views(r)
            if r['kind'] == 'menu':
                ent.append((r['name'], 'menu tab: in BUILD tap [%s] twice' % b, links, v))
            elif r['kind'] == 'layer':
                ent.append((r['name'], 'quick layer: hold [%s]' % r['btn'], links, v))
            elif r['kind'] == 'build':
                ent.append((r['name'], 'BUILD page of [%s]' % b, links, v))
            elif title is None:
                ent.append((r['name'], 'PLAY page of [%s]' % b, links, v))
            elif title == r['name']:
                ent.append((r['name'], 'page of [%s]' % b, links, v))
            else:
                ent.append((r['name'], 'page of [%s], in BUILD `%s`' % (b, title), links, v - {'build'}))   # each name in its views
                ent.append((title, 'BUILD page of [%s], in PLAY `%s`' % (b, r['name']), links, v & {'build'}))
    seen, out, letter = set(), ['<!-- manual:index -->'], None
    for name, what, links, v in sorted(ent, key=lambda e: (e[0].lower(), e[1], e[2])):
        if (name.lower(), what, tuple(links)) in seen:
            continue
        seen.add((name.lower(), what, tuple(links)))
        l0 = name[0].upper() if name[0].isalpha() else '#'
        if l0 != letter:
            letter = l0
            out += ['', '**%s**' % letter, '']
        out.append('- %s \u2014 %s: %s %s' % ('`%s`' % name if what != 'task' and what != 'section' else name, what,
                                              ' \u00b7 '.join(links), views_tag(v)))
    return '\n'.join(out) + '\n<!-- /manual:index -->'


def page_data(wasm, secs, texts):
    pmap = page_map(wasm, secs)
    idx = page_index(texts)
    return (pmap, idx, index_md(pmap, idx, texts, secs))

# ------------------------------------------------------------------- emulator ---
def build(force=False):
    if WASM.is_file() and not force:
        return WASM
    if not (ROOT / 'build/gen/felucca_tables.h').is_file():
        raise Fail('build/gen is missing: run ./build.sh (or build.generate()) once')
    env = {**os.environ, 'EMU_OUT': 'build/emu-doc', 'EMU_PREVIEW': '0', 'EMU_CFLAGS': '-DWEB_DOC=1'}
    if shutil.which('emcc'):
        quiet(['sh', 'web/emu/build.sh'], cwd=ROOT, env=env)
        return WASM
    docker = shutil.which('docker') or '/Applications/Docker.app/Contents/Resources/bin/docker'
    tag = 'caravel-validate-native:' + hashlib.sha1((ROOT / 'tools/docker_validate/Dockerfile.native').read_bytes()).hexdigest()[:12]
    if subprocess.run([docker, 'image', 'inspect', tag], stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL).returncode:
        raise Fail('no emcc and no image %s: run tools/docker_validate.sh image' % tag)
    (ROOT / 'build').mkdir(exist_ok=True)
    script = ('set -e; mkdir -p /w/build; rsync -a --exclude .git --exclude build /src/ /w/; cp -R /src/build/gen /w/build/; cd /w; '
              '. /opt/emsdk/emsdk_env.sh >/dev/null 2>&1; EMU_OUT=/out/emu-doc EMU_PREVIEW=0 EMU_CFLAGS=-DWEB_DOC=1 sh web/emu/build.sh')
    quiet([docker, 'run', '--rm', '-v', '%s:/src:ro' % ROOT, '-v', '%s:/out' % (ROOT / 'build'), tag, 'bash', '-c', script])
    return WASM


def quiet(cmd, **kw):
    p = subprocess.run(cmd, capture_output=True, text=True, **kw)
    if p.returncode:
        raise Fail('the emulator build failed:\n' + (p.stdout + p.stderr)[-3000:])


def probe(wasm, scenarios, want_sections=False, imgdir=None, want_pagemap=False):
    with tempfile.TemporaryDirectory() as tmp:
        req, out = Path(tmp) / 'req.json', Path(tmp) / 'out.json'
        req.write_text(json.dumps({'sections': want_sections, 'pagemap': want_pagemap, 'imgdir': str(imgdir or tmp), 'scenarios': scenarios}))
        p = subprocess.run(['node', str(PROBE), str(wasm), str(req), str(out)], cwd=ROOT, capture_output=True, text=True)
        if p.returncode:
            raise Fail('manual_probe.mjs failed:\n' + p.stderr[-3000:])
        return json.loads(out.read_text())


# ------------------------------------------------------------ the example language ---
def steps(text):
    out = []
    for part in [p.strip() for p in text.split(',') if p.strip()]:
        w = part.split()
        if part in ('in BUILD', 'in PLAY', 'in PLAY LEAN'):
            out += [['press', [0]], ['wait', 300]]                      # the intro: any key closes it
            if part == 'in BUILD':
                out += [['hold', 'HOME', 1300], ['release', 300]]
            if part == 'in PLAY LEAN':                                 # set 2 LEAN: HOME tapped, KNOB 2, HOME again
                out += [['tap', 'HOME'], ['turn', 'K2', 1], ['tap', 'HOME']]
        elif w[0] == 'hold' and len(w) == 2 and w[1] in BUTTONS:
            out.append(['hold', BUTTONS[w[1]], 900])
        elif w[0] == 'long' and len(w) == 3 and w[1] == 'press' and w[2] in BUTTONS:
            out += [['hold', BUTTONS[w[2]], 1300], ['release', 300]]
        elif part == 'let go':
            out.append(['release', 300])
        elif w[0] == 'tap' and len(w) == 2 and w[1] in BUTTONS:
            out.append(['tap', BUTTONS[w[1]]])
        elif w[0] == 'turn' and len(w) == 3 and w[1] in KNOBS and re.fullmatch(r'[+-]\d+', w[2]):
            out.append(['turn', w[1], int(w[2])])
        elif w[0] == 'wait' and len(w) == 2 and w[1].isdigit():
            out.append(['wait', int(w[1])])
        elif len(w) == 1 and w[0] in KEYS:
            out.append(['press', [KEYS.index(w[0])]])
        elif len(w) == 1 and '+' in w[0] and all(k in KEYS for k in w[0].split('+')):
            out.append(['press', [KEYS.index(k) for k in w[0].split('+')]])   # a chord: the keys together
        else:
            raise Fail('example step not understood: %r' % part)
    return out


def expectations(text):
    text = text.strip()
    if text == 'no message':
        return [None]
    items = [re.fullmatch(r'(header )?"([^"]+)"', i.strip()) for i in text.split(' and ')]
    if not items or not all(items):
        raise Fail('example expectation not understood: %r' % text)
    return [(m.group(2), bool(m.group(1))) for m in items]


def visible(row):
    return [t for t in row['texts'] if not t['flags'] & 2]


def judge(row, want):
    shown = {clean(t['text']) for t in visible(row)}
    head = {clean(t['text']) for t in regions(row)[0]}
    msg = clean(row['msg'])
    bad = []
    for w in want:
        if w is None:
            if msg:
                bad.append('no message expected, got %r' % msg)
        elif w[0] != msg and w[0] not in (head if w[1] else shown):
            bad.append('%r not shown%s (message %r)' % (w[0], ' in the header' if w[1] else '', row['msg']))
    return bad


# ------------------------------------------------------------- generated facts ---
def clean(s):
    return s.replace('\x85', '…').replace('\x01', '').strip()


def regions(row):
    head = [t for t in visible(row) if t['y1'] <= 28]
    foot = [t for t in visible(row) if t['y0'] >= 205]
    body = [t for t in visible(row) if t['y1'] > 28 and t['y0'] < 205]
    return head, body, foot


def lines(texts):
    """texts grouped into rows (top to bottom, left to right)"""
    rows = []
    for t in sorted(texts, key=lambda t: (t['y0'], t['x0'])):
        if rows and abs(rows[-1][0]['y0'] - t['y0']) <= 4:
            rows[-1].append(t)
        else:
            rows.append([t])
    return [sorted(r, key=lambda t: t['x0']) for r in rows]


def footer(foot):
    """the footer's hints: a keycap (flags 4) and the word right of it"""
    out = []
    for row in lines(foot):
        i = 0
        while i < len(row):
            t = row[i]
            if t['flags'] & 4 and i + 1 < len(row) and not row[i + 1]['flags'] & 4:
                out.append('`%s` %s' % (clean(t['text']), clean(row[i + 1]['text']))); i += 2
            else:
                out.append(clean(t['text'])); i += 1
    return out


def diff(base, row):
    top = 0 if not row['msg'] and not base['msg'] else 28        # (a message covers the header: compare it only without one)
    a = [clean(t['text']) for t in visible(base) if t['y1'] > top]
    b = [clean(t['text']) for t in visible(row) if t['y1'] > top]
    ca, cb = Counter(a), Counter(b)                           # (as many times as drawn: T1 in the header and in a list)
    return list((ca - cb).elements()), list((cb - ca).elements())


def label_of(base, text):
    """the label above a value (a corner's name over its value)"""
    vals = [t for t in visible(base) if clean(t['text']) == text]
    if not vals:
        return '?'
    v = vals[0]
    cands = [t for t in visible(base) if t['y1'] <= v['y0'] + 2 and v['y0'] - t['y1'] < 14 and t is not v
             and (abs(t['x0'] - v['x0']) <= 4 or abs(t['x1'] - v['x1']) <= 4)]
    return clean(min(cands, key=lambda t: v['y0'] - t['y1'])['text']) if cands else '?'


def md_cell(s):
    return s.replace('|', '\\|') if s else ''


def generate(sid, wasm):
    """the generated block's text and its images ({name: png path}) for a section with a recipe"""
    rc = RECIPES[sid]
    base_steps = steps(rc['open'])
    sc = [{'id': 'base', 'steps': base_steps + [['capture', 'base']]}]
    for name, st in rc.get('shots', {}).items():
        sc.append({'id': 'shot-' + name, 'steps': steps(st) + [['capture', '%s-%s' % (sid, name), True]]})
    for k in rc.get('keys', []):
        sc.append({'id': 'key-%d' % k, 'steps': base_steps + [['press', [k]], ['capture', 'k']]})
    for n in rc.get('knobs', []):
        sc.append({'id': 'knob-' + n, 'steps': base_steps + [['turn', n, 1], ['capture', 'k']]})
    for b in rc.get('buttons', []):
        sc.append({'id': 'btn-' + b, 'steps': base_steps + [['tap', BUTTONS[b]], ['capture', 'k']]})
    tmp = Path(tempfile.mkdtemp())
    res = probe(wasm, sc, imgdir=tmp)['results']
    base = res['base'][0]
    head, body, foot = regions(base)
    g = ['<!-- manual:generated: written by tools/manual.py update from the emulator; never edit by hand -->', '']
    g += ['### Screen', '', 'Reached with: `%s` (from power-on).' % rc['open'], '']
    images = {}
    for name in rc.get('shots', {}):
        row = res['shot-' + name][0]
        images[name] = Path(row['png'])
        g.append('![%s, %s](../img/%s-%s.png)' % (sid, name, sid, name))
        g.append('')
        g.append('Image *%s*: `%s`' % (name, rc['shots'][name]))
        g.append('')
    g.append('| Part | Texts as drawn (left to right, top to bottom) |')
    g.append('| --- | --- |')
    g.append('| Header | %s |' % md_cell(' · '.join(clean(t['text']) for r in lines(head) for t in r)))
    for r in lines(body):
        g.append('| Body | %s |' % md_cell(' · '.join(clean(t['text']) for t in r)))
    g.append('| Footer | %s |' % md_cell(' · '.join(footer(foot))))
    g.append('')
    messages = []
    if rc.get('knobs'):
        g += ['### Knobs', '', '| Knob | Name | Turned one step right |', '| --- | --- | --- |']
        for n in rc['knobs']:
            row = res['knob-' + n][0]
            gone, new = diff(base, row)
            name = label_of(base, gone[0]) if gone and n.startswith('K') else ''   # (K1..K4: the corner's name over its value)
            change = '%s → %s' % (', '.join(gone), ', '.join(new)) if gone or new else 'nothing'
            g.append('| %s | %s | %s |' % (n, md_cell(name), md_cell(change)))
            if row['msg']: messages.append(clean(row['msg']))
        g.append('')
    if rc.get('keys'):
        g += ['### Keys', '', 'Each key pressed once from the screen above (the factory project, track 1):', '',
              '| Key | Message | Screen change |', '| --- | --- | --- |']
        idle = []
        for k in rc['keys']:
            row = res['key-%d' % k][0]
            gone, new = diff(base, row)
            if not row['msg'] and not gone and not new:
                idle.append(KEYS[k]); continue
            change = ''
            if gone or new:
                change = ('%s → %s' % (', '.join(gone), ', '.join(new))) if len(gone) + len(new) <= 6 else 'another screen (%d texts)' % len(visible(row))
            g.append('| %s | %s | %s |' % (KEYS[k], md_cell(clean(row['msg'])), md_cell(change)))
            if row['msg']: messages.append(clean(row['msg']))
        g.append('')
        if idle:
            g += ['No message and no change: %s.' % ', '.join(idle), '']
    if rc.get('buttons'):
        g += ['### Buttons', '', '| Button | Message | Screen change |', '| --- | --- | --- |']
        for b in rc['buttons']:
            row = res['btn-' + b][0]
            gone, new = diff(base, row)
            change = ('%s → %s' % (', '.join(gone), ', '.join(new))) if gone or new else ''
            g.append('| %s | %s | %s |' % (b, md_cell(clean(row['msg'])) or 'none', md_cell(change)))
            if row['msg']: messages.append(clean(row['msg']))
        g.append('')
    if messages:
        g += ['### Messages seen', '', ', '.join('`%s`' % m for m in dict.fromkeys(messages)), '']
    return '\n'.join(g).rstrip() + '\n', images




# ---------------------------------------------------------------- the files ---
GEN = re.compile(r'<!-- manual:generated:.*?<!-- /manual:generated -->', re.S)
TOC = re.compile(r'<!-- manual:toc -->\n.*?<!-- /manual:toc -->', re.S)
SUMMARY = re.compile(r'<!-- manual:summary -->\n?(.*?)\n?<!-- /manual:summary -->', re.S)
COVERS = re.compile(r'<!-- manual:covers ([a-z0-9-]+) ([0-9a-f]{12}) -->')
EXAMPLE = re.compile(r'<!-- manual:example\n(.*?)-->', re.S)
WALK = re.compile(r'<!-- manual:walkthrough\n(.*?)-->', re.S)
INDEX = re.compile(r'<!-- manual:index -->\n.*?<!-- /manual:index -->', re.S)
SCREENLIST = re.compile(r'<!-- manual:screens -->\n.*?<!-- /manual:screens -->', re.S)
HEAD = '<!-- SPDX-License-Identifier: GPL-3.0-only -->\n<!-- Copyright (C) 2026 bonszaimusic -->\n'
GEN_HEAD = '<!-- manual:generated: written by tools/manual.py update from the emulator; never edit by hand -->\n'
GEN_END = '<!-- /manual:generated -->'


def chapter_file(c):
    return DOCS / ('%02d-%s.md' % (c[0], c[1]))


def chapter(slug_):
    return next(c for c in CHAPTERS if c[1] == slug_)


def chapter_of(sec):
    sid, title, kind, what = sec
    if sid in SCREEN_CHAPTER:
        return chapter(SCREEN_CHAPTER[sid])
    if kind.startswith('page:') and kind[5:] in FAMILY_CHAPTER:
        return chapter(FAMILY_CHAPTER[kind[5:]])
    raise Fail('screen %s belongs to no chapter (tools/manual.py SCREEN_CHAPTER, FAMILY_CHAPTER)' % sid)


def facts_hash(block):
    return hashlib.sha256(block.encode()).hexdigest()[:12]


def anchor(h, used):
    a = re.sub(r'[^\w\- ]', '', h.lower()).replace(' ', '-')
    n = used.get(a, 0); used[a] = n + 1
    return a if not n else '%s-%d' % (a, n)


def headings(text):
    """[(offset, level, title, anchor)] of the ## and ### headings, outside code and the contents list"""
    out, used, fence, pos = [], {}, False, 0
    toc = TOC.search(text)
    for line in text.splitlines(keepends=True):
        if line.startswith('```'):
            fence = not fence
        m = None if fence or (toc and toc.start() <= pos < toc.end()) else re.match(r'(#{2,3}) (.+)', line.rstrip('\n'))
        if m:
            out.append((pos, len(m.group(1)), m.group(2), anchor(m.group(2), used)))
        pos += len(line)
    return out


def numbered(text, n):
    """# N Title, ## N.M Title (outside code)"""
    out, fence, m2 = [], False, 0
    for line in text.splitlines(keepends=True):
        if line.startswith('```'):
            fence = not fence
        if not fence and line.startswith('# '):
            line = '# %d %s\n' % (n, re.sub(r'^\d+ ', '', line[2:].strip()))
        elif not fence and line.startswith('## '):
            m2 += 1
            line = '## %d.%d %s\n' % (n, m2, re.sub(r'^\d+\.\d+ ', '', line[3:].strip()))
        out.append(line)
    return ''.join(out)


def toc_of(text):
    items = ['%s- [%s](#%s)' % ('  ' * (lv - 2), t, a) for _, lv, t, a in headings(text)]
    return '<!-- manual:toc -->\n**Contents**\n\n' + '\n'.join(items) + '\n<!-- /manual:toc -->'


def stub_list():
    return [l.strip() for l in STUBS.read_text().splitlines() if l.strip() and not l.startswith('#')] if STUBS.is_file() else []


def chapter_stub(c):
    return (HEAD + '# %d %s\n\n<!-- manual:toc -->\n<!-- /manual:toc -->\n\n<!-- manual:summary -->\n%s\n<!-- /manual:summary -->\n\n'
            '<!-- manual:stub -->\nThis chapter is not written yet.\n\n<!-- manual:screens -->\n<!-- /manual:screens -->\n'
            % (c[0], c[3], c[4]))


def covers(text):
    """{screen: (hash, heading title, anchor)} of a chapter"""
    hs, out = headings(text), {}
    for m in COVERS.finditer(text):
        h = [x for x in hs if x[0] < m.start()]
        out[m.group(1)] = (m.group(2), h[-1][2] if h else '', h[-1][3] if h else '')
    return out


def screen_list(c, secs):
    rows = ['<!-- manual:screens -->', '<!--', 'For the maintainers, not the reader: the screens of this chapter (screen reference '
            'docs/manual/screens/).']
    mine = [sec for sec in secs if chapter_of(sec) == c]
    for sec in mine:
        rows.append('- %s (screens/%s.md): %s' % (sec[1], sec[0], sec[3].replace('--', '- -')))
    if not mine:
        rows.append('none')
    return '\n'.join(rows) + '\n-->\n<!-- /manual:screens -->'


def screen_page(sec, block, cover):
    sid, title, kind, what = sec
    c = chapter_of(sec)
    t = HEAD + '# %s\n\n<!-- manual:screen: written by tools/manual.py update; never edit by hand -->\n%s Chapter [%d %s](../%s).\n\n' % (
        title, what, c[0], c[3], chapter_file(c).name)
    if sid in NOT_SHOWN:
        t += 'Not shown in this firmware: %s\n' % NOT_SHOWN[sid]
    elif cover:
        t += 'Explained in [%d %s, %s](../%s#%s).\n' % (cover[0][0], cover[0][3], cover[2], chapter_file(cover[0]).name, cover[3])
    else:
        t += 'Not explained in the chapter yet.\n'
    if block:
        t += '\n## Screen facts\n\n' + block + '\n'
    return t


def screens_index(secs, cov):
    kinds = [('layer', 'Quick layers (hold a button)'), ('play', 'PLAY areas'), ('home', 'HOME'), ('page', 'BUILD pages')]
    t = HEAD + ('# Screen reference\n\n<!-- manual:screen: written by tools/manual.py update; never edit by hand -->\n'
                'Every screen of the firmware, from its own tables. Where a screen has facts, they were written by the emulator; '
                'the chapter named beside it explains the screen.\n')
    for kind, head in kinds:
        t += '\n## %s\n\n| Screen | Chapter | Explained |\n| --- | --- | --- |\n' % head
        for sec in secs:
            if sec[2].split(':')[0] != kind:
                continue
            c = chapter_of(sec)
            t += '| [%s](%s.md) | [%d %s](../%s) | %s |\n' % (sec[1], sec[0], c[0], c[3], chapter_file(c).name, 'yes' if sec[0] in cov else 'not yet')
    return t


def readme_index():
    out = ['<!-- manual:index -->', '<!-- written by tools/manual.py update; never edit by hand -->', '']
    for g in GROUPS:
        out += ['### ' + g, '']
        for c in CHAPTERS:
            if c[2] != g:
                continue
            f = chapter_file(c)
            text = f.read_text() if f.is_file() else chapter_stub(c)
            m = SUMMARY.search(text)
            summary = ' '.join(m.group(1).split()) if m else c[4]
            stub = ' *(not written yet)*' if '<!-- manual:stub -->' in text else ''
            out.append('- **[%d %s](%s)**: %s%s' % (c[0], c[3], f.name, summary, stub))
            for _, lv, t, a in headings(text):
                if lv == 2 and not stub:
                    out.append('  - [%s](%s#%s)' % (t, f.name, a))
        out.append('')
    out += [
            '', '<!-- /manual:index -->']
    return '\n'.join(out)


def png_pixels(path):
    return png_bytes_pixels(Path(path).read_bytes())


def png_bytes_pixels(data):
    path = '(PNG)'
    if data[:8] != b'\x89PNG\r\n\x1a\n':
        raise Fail('%s is not a PNG' % path)
    i, idat = 8, b''
    while i < len(data):
        n, kind = struct.unpack('>I4s', data[i:i + 8])
        if kind == b'IDAT':
            idat += data[i + 8:i + 8 + n]
        i += 12 + n
    return zlib.decompress(idat)


def stored_block(sid):
    f = SCREENS / (sid + '.md')
    m = GEN.search(f.read_text()) if f.is_file() else None
    return m.group(0)[len(GEN_HEAD):-len(GEN_END)] if m else None


def full_block(body):
    return GEN_HEAD + body + GEN_END if body is not None else None


def all_covers():
    cov = {}
    for c in CHAPTERS:
        f = chapter_file(c)
        if f.is_file():
            for sid, v in covers(f.read_text()).items():
                cov.setdefault(sid, []).append((c,) + v)
    return cov


def chapter_text(c, text, secs, pm=None):
    text = with_pages(with_devices(with_galleries(with_figures(numbered(text, c[0])))), pm)
    if secs is not None:
        text = SCREENLIST.sub(lambda m: screen_list(c, secs), text)
    return TOC.sub(lambda m: toc_of(text), text)


# --------------------------------------------------------------- marked figures ---
FIGSPEC = re.compile(r'<!-- manual:figure ([a-z0-9-]+)\n(.*?)-->', re.S)
FIGOUT = r'<!-- manual:figure-out %s: written by tools/manual.py update; never edit by hand -->\n.*?<!-- /manual:figure-out -->\n'
REGIONS = {'[header]': (0, 0, 240, 28, 'Header'), '[body]': (0, 28, 240, 205, 'Body'), '[footer]': (0, 205, 240, 240, 'Footer')}


def figure_specs(text):
    """[(name, steps text, [(target, what)])]"""
    out = []
    for m in FIGSPEC.finditer(text):
        ls = [l.strip() for l in m.group(2).splitlines() if l.strip()]
        if not ls or '|' in ls[0]:
            raise Fail('figure %s: the first line is the steps' % m.group(1))
        marks = []
        for l in ls[1:]:
            if '|' not in l:
                raise Fail('figure %s: a mark needs "TARGET | what it is": %r' % (m.group(1), l))
            t, w = l.split('|', 1)
            marks.append((t.strip(), w.strip()))
        out.append((m.group(1), ls[0], marks))
    return out


def figure_boxes(row, marks, name):
    """the box of each mark; a target of several words may also be texts side by side in one row (`OCT- CANCEL`)"""
    vis = visible(row)
    boxes = []
    for t, _ in marks:
        if t in REGIONS:
            boxes.append(REGIONS[t][:4]); continue
        txt, _, n = t.partition('@')
        hits = [(x['x0'], x['y0'], x['x1'], x['y1']) for x in vis if clean(x['text']) == txt]
        for r in lines(vis):
            for a in range(len(r)):
                for b in range(a + 1, len(r)):
                    if ' '.join(clean(x['text']) for x in r[a:b + 1]) == txt:
                        g = r[a:b + 1]
                        hits.append((g[0]['x0'], min(x['y0'] for x in g), g[-1]['x1'], max(x['y1'] for x in g)))
        k = int(n or 1)
        if len(hits) < k:
            raise Fail('figure %s: %r is not on the screen (%d found)' % (name, t, len(hits)))
        boxes.append(hits[k - 1])
    return boxes, [(x['x0'], x['y0'], x['x1'], x['y1']) for x in vis]


def figure_svg(png, boxes, others=()):
    """the screen at 2x, a frame round each mark and a numbered callout in the margin. The line runs in the margin, then
    to the mark: straight, or along the gap above or below its row, whichever crosses the fewest texts (marked ones count
    most)."""
    S, L, T, W, H = 2, 70, 14, 480 + 140, 480 + 28

    def svgbox(b):
        return (max(L + b[0] * S - 3, L - 2), max(T + b[1] * S - 3, T - 2), min(L + b[2] * S + 3, L + 482), min(T + b[3] * S + 3, T + 482))
    marked = [svgbox(b) for b in boxes]
    rest = [svgbox(o) for o in others]

    def hits(y, xa, xb, me):
        lo, hi = min(xa, xb), max(xa, xb)
        n = 0
        for o in marked:
            if o != me and o[1] < y < o[3] and o[2] > lo and o[0] < hi:
                n += 10
        for o in rest:
            if o[1] + 2 < y < o[3] - 2 and o[2] > lo and o[0] < hi and not (me[0] <= o[0] and o[2] <= me[2] and me[1] <= o[1] and o[3] <= me[3]):
                n += 1
        return n
    side = {'l': [], 'r': []}
    for i, me in enumerate(marked):
        bx0, by0, bx1, by1 = me
        cx_ = (bx0 + bx1) / 2
        best = None
        for k, sd in enumerate(('l', 'r') if cx_ < L + 240 else ('r', 'l')):
            mx = L - 10 if sd == 'l' else L + 490
            ex = bx0 if sd == 'l' else bx1
            for r, (y, tx, ty) in enumerate([((by0 + by1) / 2, ex, None), (by0 - 4, cx_, by0), (by1 + 4, cx_, by1)]):
                if not (T - 8 < y < T + 488):
                    continue
                score = hits(y, mx, tx, me) * 4 + k + r
                if best is None or score < best[0]:
                    best = (score, sd, y, tx, ty)
        _, sd, y, tx, ty = best
        side[sd].append([i, y, (tx, ty)])
    for lst in side.values():                       # callouts at least 30 px apart, inside the picture
        lst.sort(key=lambda a: (a[1], a[0]))
        for j, a in enumerate(lst):
            a.append(max(a[1], lst[j - 1][3] + 30) if j else max(a[1], 22))
        for j in range(len(lst) - 1, -1, -1):
            lst[j][3] = min(lst[j][3], (lst[j + 1][3] - 30) if j + 1 < len(lst) else H - 22)
    out = ['<svg xmlns="http://www.w3.org/2000/svg" width="%d" height="%d" viewBox="0 0 %d %d">' % (W, H, W, H),
           '<rect width="%d" height="%d" rx="14" fill="#100c08"/>' % (W, H),
           '<image x="%d" y="%d" width="480" height="480" image-rendering="pixelated" style="image-rendering:pixelated" '
           'href="data:image/png;base64,%s"/>' % (L, T, __import__('base64').b64encode(png).decode())]
    lines_, marks = [], []
    for i, (bx0, by0, bx1, by1) in enumerate(marked):
        for col, w in (('#000', 6), ('#63d7e6', 2.5)):
            marks.append('<rect x="%g" y="%g" width="%g" height="%g" rx="3" fill="none" stroke="%s" stroke-width="%g"/>' % (bx0, by0, bx1 - bx0, by1 - by0, col, w))
    for sd, lst in side.items():
        for i, y, (tx, ty), cy in lst:
            cx = 28 if sd == 'l' else W - 28
            mx = L - 10 if sd == 'l' else L + 490
            pts = [(cx, cy), (mx, cy), (mx, y), (tx, y)] + ([(tx, ty)] if ty is not None else [])
            pts = ' '.join('%g,%g' % p for p in pts)
            for col, w in (('#000', 5), ('#63d7e6', 2)):
                lines_.append('<polyline points="%s" fill="none" stroke="%s" stroke-width="%d" stroke-linejoin="round"/>' % (pts, col, w))
            marks.append('<circle cx="%g" cy="%g" r="13" fill="#63d7e6" stroke="#000" stroke-width="2"/>' % (cx, cy))
            marks.append('<text x="%g" y="%g" text-anchor="middle" font-family="Menlo,Consolas,monospace" font-weight="700" font-size="15" fill="#000">%d</text>' % (cx, cy + 5, i + 1))
    out += lines_ + marks
    out.append('</svg>\n')
    return '\n'.join(out)


def figure_out(name, marks):
    rows = ['| | On the screen | What it is |', '| --- | --- | --- |']
    for i, (t, w) in enumerate(marks):
        shown = REGIONS[t][4] if t in REGIONS else '`%s`' % t.partition('@')[0]
        rows.append('| **%d** | %s | %s |' % (i + 1, shown, w))
    return ('<!-- manual:figure-out %s: written by tools/manual.py update; never edit by hand -->\n'
            '![The screen, with numbered marks](img/fig-%s.svg)\n\n%s\n<!-- /manual:figure-out -->\n' % (name, name, '\n'.join(rows)))


def with_figures(text):
    """the chapter with each figure's legend right after its spec (structure only; the image is written by update)"""
    for name, _, marks in figure_specs(text):
        spec = re.search(r'<!-- manual:figure %s\n.*?-->\n' % re.escape(name), text, re.S)
        rest = text[spec.end():]
        old = re.match(r'\n?' + FIGOUT % re.escape(name), rest, re.S)
        rest = rest[old.end():] if old else rest
        text = text[:spec.end()] + '\n' + figure_out(name, marks) + ('\n' if not rest.startswith('\n') else '') + rest
    return text


def figure_images(texts, wasm):
    """{name: svg text} for all figures of the given chapter texts"""
    specs = [sp for t in texts for sp in figure_specs(t)]
    names = [sp[0] for sp in specs]
    if len(set(names)) != len(names):
        raise Fail('a figure name is used twice')
    if not specs:
        return {}
    tmp = Path(tempfile.mkdtemp())
    res = probe(wasm, [{'id': n, 'steps': steps(st) + [['capture', 'fig-' + n, True]]} for n, st, _ in specs], imgdir=tmp)['results']
    out = {}
    for n, st, marks in specs:
        out[n] = figure_svg((tmp / ('fig-%s.png' % n)).read_bytes(), *figure_boxes(res[n][0], marks, n))
    return out


def svg_same(a, b):
    """same SVG apart from how the embedded PNG is compressed"""
    pat = re.compile(r'base64,([A-Za-z0-9+/=]+)')
    ma, mb = pat.search(a), pat.search(b)
    if not ma or not mb or pat.sub('', a) != pat.sub('', b):
        return False
    import base64
    return png_bytes_pixels(base64.b64decode(ma.group(1))) == png_bytes_pixels(base64.b64decode(mb.group(1)))


GALSPEC = re.compile(r'<!-- manual:gallery ([a-z0-9-]+)\n(.*?)-->', re.S)
GALOUT = r'<!-- manual:gallery-out %s: written by tools/manual.py update; never edit by hand -->\n.*?<!-- /manual:gallery-out -->\n'


def gallery_specs(text):
    """[(name, [(label, steps, caption)])]"""
    out = []
    for m in GALSPEC.finditer(text):
        items = []
        for l in [l.strip() for l in m.group(2).splitlines() if l.strip()]:
            parts = [x.strip() for x in l.split('|')]
            if len(parts) != 3:
                raise Fail('gallery %s: a line needs "LABEL | STEPS | caption": %r' % (m.group(1), l))
            items.append(tuple(parts))
        out.append((m.group(1), items))
    return out


def gallery_file(name, label):
    return 'gal-%s-%s.png' % (name, slug(label))


def gallery_out(name, items, cols=3):
    cells = ['![%s](img/%s)<br>**%s**: %s' % (lb, gallery_file(name, lb), lb, cap) for lb, _, cap in items]
    rows = ['|' + ' |' * cols, '|' + ' --- |' * cols]
    for i in range(0, len(cells), cols):
        row = cells[i:i + cols] + [''] * (cols - len(cells[i:i + cols]))
        rows.append('| ' + ' | '.join(row) + ' |')
    return ('<!-- manual:gallery-out %s: written by tools/manual.py update; never edit by hand -->\n%s\n'
            '<!-- /manual:gallery-out -->\n' % (name, '\n'.join(rows)))


def with_galleries(text):
    for name, items in gallery_specs(text):
        spec = re.search(r'<!-- manual:gallery %s\n.*?-->\n' % re.escape(name), text, re.S)
        rest = text[spec.end():]
        old = re.match(r'\n?' + GALOUT % re.escape(name), rest, re.S)
        rest = rest[old.end():] if old else rest
        text = text[:spec.end()] + '\n' + gallery_out(name, items) + ('\n' if not rest.startswith('\n') else '') + rest
    return text


def gallery_images(texts, wasm):
    """{file name: png path} for all galleries of the given chapter texts"""
    specs = [(n, lb, st) for t in texts for n, items in gallery_specs(t) for lb, st, _ in items]
    if not specs:
        return {}
    tmp = Path(tempfile.mkdtemp())
    sc = [{'id': gallery_file(n, lb), 'steps': steps(st) + [['capture', gallery_file(n, lb)[:-4], True]]} for n, lb, st in specs]
    if len({x['id'] for x in sc}) != len(sc):
        raise Fail('a gallery picture is named twice')
    probe(wasm, sc, imgdir=tmp)
    return {x['id']: tmp / x['id'] for x in sc}


DEVSPEC = re.compile(r'<!-- manual:device ([a-z0-9-]+)\n(.*?)-->', re.S)
DEVOUT = r'<!-- manual:device-out %s: written by tools/manual.py update; never edit by hand -->\n.*?<!-- /manual:device-out -->\n'


def device_specs(text):
    out = []
    for m in DEVSPEC.finditer(text):
        ls = [l.strip() for l in m.group(2).splitlines() if l.strip()]
        marks = []
        for l in ls[1:]:
            parts = [x.strip() for x in l.split('|')]
            if len(parts) != 3:
                raise Fail('device figure %s: a line needs "CONTROL | LABEL | what it is": %r' % (m.group(1), l))
            marks.append(tuple(parts))
        out.append((m.group(1), ls[0], marks))
    return out


def device_out(name, marks):
    rows = ['| | Control | What it is |', '| --- | --- | --- |']
    for i, (_, label, what) in enumerate(marks):
        rows.append('| **%d** | %s | %s |' % (i + 1, label, what))
    return ('<!-- manual:device-out %s: written by tools/manual.py update; never edit by hand -->\n'
            '![The front of the device, with numbered controls](img/dev-%s.svg)\n\n%s\n<!-- /manual:device-out -->\n' % (name, name, '\n'.join(rows)))


def with_devices(text):
    for name, _, marks in device_specs(text):
        spec = re.search(r'<!-- manual:device %s\n.*?-->\n' % re.escape(name), text, re.S)
        rest = text[spec.end():]
        old = re.match(r'\n?' + DEVOUT % re.escape(name), rest, re.S)
        rest = rest[old.end():] if old else rest
        text = text[:spec.end()] + '\n' + device_out(name, marks) + ('\n' if not rest.startswith('\n') else '') + rest
    return text


def device_images(texts, wasm):
    specs = [sp for t in texts for sp in device_specs(t)]
    if not specs:
        return {}
    import tutorial_device as TD
    cols = [TD.CYAN, TD.AMBER, TD.GREEN, TD.VIOLET, TD.SALMON]
    tmp = Path(tempfile.mkdtemp())
    probe(wasm, [{'id': n, 'steps': steps(st) + [['capture', 'dev-' + n, True]]} for n, st, _ in specs], imgdir=tmp)
    out = {}
    for n, st, marks in specs:
        try:
            for c, _, _ in marks:
                TD.box(c)
        except KeyError as e:
            raise Fail('device figure %s: no control %s' % (n, e))
        hl = [(c, cols[i % len(cols)], lb) for i, (c, lb, _) in enumerate(marks)]
        out[n] = TD.device_svg(highlight=hl, screen=tmp / ('dev-%s.png' % n), title='The front of the device',
                               desc=', '.join(lb for _, lb, _ in marks)) + '\n'
    return out


# ------------------------------------------------------------------ commands ---
def section_list(wasm):
    return sections(probe(wasm, [], want_sections=True)['sections'])


def generated(secs, wasm):
    """{screen: (block body, {image name: png})} for the screens with a recipe"""
    out = {}
    for sid in RECIPES:
        block, images = generate(sid, wasm)
        out[sid] = (block[block.index('\n') + 1:], images)
    return out


def update(wasm):
    secs = section_list(wasm)
    for c in CHAPTERS:
        f = chapter_file(c)
        if not f.is_file():
            f.write_text(chapter_stub(c))
    pm = page_data(wasm, secs, {c: chapter_file(c).read_text() for c in CHAPTERS})
    for c in CHAPTERS:
        f = chapter_file(c)
        f.write_text(chapter_text(c, f.read_text(), secs, pm))
    gen = generated(secs, wasm)
    SCREENS.mkdir(exist_ok=True); IMG.mkdir(exist_ok=True)
    figs = figure_images([chapter_file(c).read_text() for c in CHAPTERS], wasm)
    for p in IMG.glob('fig-*.svg'):
        if p.stem[4:] not in figs:
            p.unlink()
    for n, svg in figs.items():
        (IMG / ('fig-%s.svg' % n)).write_text(svg)
    devs = device_images([chapter_file(c).read_text() for c in CHAPTERS], wasm)
    for p in IMG.glob('dev-*.svg'):
        if p.stem[4:] not in devs:
            p.unlink()
    for n, svg in devs.items():
        (IMG / ('dev-%s.svg' % n)).write_text(svg)
    gals = gallery_images([chapter_file(c).read_text() for c in CHAPTERS], wasm)
    for p in IMG.glob('gal-*.png'):
        if p.name not in gals:
            p.unlink()
    for n, png in gals.items():
        shutil.copy(png, IMG / n)
    cov = {k: v[0] for k, v in all_covers().items()}
    ids = {s[0] for s in secs}
    for p in SCREENS.glob('*.md'):
        if p.stem not in ids and p.name != 'README.md':
            p.unlink()
    for sec in secs:
        body = gen.get(sec[0], (None, {}))[0]
        (SCREENS / (sec[0] + '.md')).write_text(screen_page(sec, full_block(body), cov.get(sec[0])))
        for name, png in gen.get(sec[0], (None, {}))[1].items():
            shutil.copy(png, IMG / ('%s-%s.png' % (sec[0], name)))
    (SCREENS / 'README.md').write_text(screens_index(secs, cov))
    r = DOCS / 'README.md'
    r.write_text(INDEX.sub(lambda m: readme_index(), r.read_text()))
    print('manual: %d chapters, %d screens, %d explained' % (len(CHAPTERS), len(secs), len(cov)))


def base_stubs():
    for ref in ('origin/main', 'main'):
        b = subprocess.run(['git', 'merge-base', 'HEAD', ref], cwd=ROOT, capture_output=True, text=True)
        if b.returncode:
            continue
        s = subprocess.run(['git', 'show', b.stdout.strip() + ':docs/manual/STUBS'], cwd=ROOT, capture_output=True, text=True)
        if s.returncode == 0:
            return [l.strip() for l in s.stdout.splitlines() if l.strip() and not l.startswith('#')], ref
        return None, ref
    return None, None


def runs(text):
    """the examples and walkthroughs of a chapter: [(label, steps, [(line, expectations, capture index)])]"""
    out = []
    for m in EXAMPLE.finditer(text):
        for line in m.group(1).splitlines():
            if line.strip() and not line.startswith('#'):
                if '->' not in line:
                    raise Fail('example without "->": %r' % line)
                st, ex = line.split('->', 1)
                out.append((line, steps(st) + [['capture', '0']], [(line, expectations(ex), '0')]))
    for m in WALK.finditer(text):
        st_all, checks = [], []
        for i, line in enumerate(l for l in m.group(1).splitlines() if l.strip()):
            if '|' not in line or '->' not in line:
                raise Fail('walkthrough line needs "WHAT | STEPS -> EXPECT": %r' % line)
            st, ex = line.split('|', 1)[1].split('->', 1)
            if i == 0 and not st.strip().startswith(('in BUILD', 'in PLAY')):   # (in PLAY LEAN too)
                raise Fail('a walkthrough starts with "in BUILD" or "in PLAY": %r' % line)
            st_all += steps(st) + [['capture', str(i)]]
            checks.append((line, expectations(ex), str(i)))
        out.append(('walkthrough', st_all, checks))
    return out


def check(wasm, static):
    bad = []
    stubs = stub_list()
    prev, ref = base_stubs()
    if prev is not None and set(stubs) - set(prev):
        bad.append('STUBS grew against %s (it may only shrink): %s' % (ref, ', '.join(sorted(set(stubs) - set(prev)))))
    if len(set(stubs)) != len(stubs):
        bad.append('STUBS lists a screen twice')
    files = {p.name for p in DOCS.glob('*.md')} - {'README.md'}
    want = {chapter_file(c).name for c in CHAPTERS}
    for f in sorted(files - want):
        bad.append('docs/manual/%s: not a chapter of tools/manual.py CHAPTERS' % f)
    cov = all_covers()
    secs = None if static else section_list(wasm)
    pm = None
    if not static:
        try:
            pm = page_data(wasm, secs, {c: chapter_file(c).read_text() for c in CHAPTERS if chapter_file(c).is_file()})
        except Fail as e:
            bad.append(str(e))
    texts = {}
    for c in CHAPTERS:
        f = chapter_file(c)
        if not f.is_file():
            bad.append('chapter %d %s: no %s' % (c[0], c[3], f.name)); continue
        text = texts[c] = f.read_text()
        try:
            fresh = chapter_text(c, text, secs, pm)
        except Fail as e:
            bad.append('%s: %s' % (f.name, e)); continue
        if fresh != text:
            pg = lambda t: (PAGEMAP.findall(t), re.findall(WHEREOUT, t, re.S))
            if pg(fresh) != pg(text):
                bad.append('%s: where the pages are changed (the firmware\'s pages or page sets): check the text, then '
                           'tools/manual.py update' % f.name)
            else:
                bad.append('%s: numbers, contents list or screen list out of date (tools/manual.py update)' % f.name)
        sm = SUMMARY.search(text)
        if not sm or not sm.group(1).strip() or len(sm.group(1)) > 400:
            bad.append('%s: needs a summary of one or two sentences (<!-- manual:summary -->)' % f.name)
        if '<!-- manual:stub -->' in text:
            if COVERS.search(text) or EXAMPLE.search(text) or WALK.search(text):
                bad.append('%s: a stub chapter with covers lines or examples: take out <!-- manual:stub -->' % f.name)
        elif not (EXAMPLE.search(text) or WALK.search(text) or INDEXBLOCK.search(text)):
            bad.append('%s: needs at least one <!-- manual:example --> or <!-- manual:walkthrough --> block' % f.name)
    anchors = {chapter_file(c).name: {h[3] for h in headings(t)} for c, t in texts.items()}
    for c, text in texts.items():                                  # links between chapters: the file and its heading exist
        body = re.sub(r'```.*?```', '', text, flags=re.S)
        for f, a in re.findall(r'\]\((\d\d-[a-z-]+\.md)?#([a-z0-9-]+)\)', body):
            f = f or chapter_file(c).name
            if f not in anchors or a not in anchors[f]:
                bad.append('%s: the link to %s#%s leads nowhere (a heading renamed or renumbered?)' % (chapter_file(c).name, f, a))
    for sid, lst in sorted(cov.items()):
        if len(lst) > 1:
            bad.append('screen %s is covered by more than one chapter' % sid)
        c, h, _, _ = lst[0]
        if sid in stubs:
            bad.append('screen %s is explained in %s but still listed in STUBS: take it off' % (sid, chapter_file(c).name))
        if sid not in RECIPES:
            bad.append('screen %s is explained but has no recipe (tools/manual.py RECIPES) for its facts' % sid); continue
        block = stored_block(sid)
        if block is None or h != facts_hash(full_block(block)):
            bad.append('%s: the facts of screen %s changed (%s, the text names %s): update the text in this commit, then the covers line '
                       '(tools/manual.py hash %s)' % (chapter_file(c).name, sid, facts_hash(full_block(block)) if block else '-', h, sid))
    for s in stubs:
        if not (SCREENS / (s + '.md')).is_file():
            bad.append('STUBS names %s, which has no screen page' % s)
    r = DOCS / 'README.md'
    if not r.is_file() or not INDEX.search(r.read_text()) or INDEX.search(r.read_text()).group(0) != readme_index():
        bad.append('README.md: index out of date (tools/manual.py update)')
    names = []
    for c, text in texts.items():
        try:
            names += [sp[0] for sp in figure_specs(text)]
        except Fail as e:
            bad.append('%s: %s' % (chapter_file(c).name, e))
    for n in names:
        if not (IMG / ('fig-%s.svg' % n)).is_file():
            bad.append('img/fig-%s.svg missing (tools/manual.py update)' % n)
    for p in IMG.glob('fig-*.svg'):
        if p.stem[4:] not in names:
            bad.append('img/%s: no figure of that name in a chapter' % p.name)
    dnames = []
    for c, text in texts.items():
        try:
            dnames += [sp[0] for sp in device_specs(text)]
        except Fail as e:
            bad.append('%s: %s' % (chapter_file(c).name, e))
    for n in dnames:
        if not (IMG / ('dev-%s.svg' % n)).is_file():
            bad.append('img/dev-%s.svg missing (tools/manual.py update)' % n)
    for p in IMG.glob('dev-*.svg'):
        if p.stem[4:] not in dnames:
            bad.append('img/%s: no device figure of that name in a chapter' % p.name)
    gnames = set()
    for c, text in texts.items():
        try:
            gnames |= {gallery_file(n, lb) for n, items in gallery_specs(text) for lb, _, _ in items}
        except Fail as e:
            bad.append('%s: %s' % (chapter_file(c).name, e))
    for n in sorted(gnames):
        if not (IMG / n).is_file():
            bad.append('img/%s missing (tools/manual.py update)' % n)
    for p in IMG.glob('gal-*.png'):
        if p.name not in gnames:
            bad.append('img/%s: no gallery picture of that name in a chapter' % p.name)
    if static:
        return bad
    ids = {s[0] for s in secs}
    mapped = {}
    for sec in secs:
        try:
            chapter_of(sec)
        except Fail as e:
            bad.append(str(e))
        if sec[0] in NOT_SHOWN and (sec[0] in cov or sec[0] in stubs):
            bad.append('screen %s is in NOT_SHOWN (tools/manual.py) and also explained or in STUBS' % sec[0])
        if sec[0] not in cov and sec[0] not in stubs and sec[0] not in NOT_SHOWN:
            bad.append('screen %s (from the firmware tables) is not explained in a chapter and not in STUBS' % sec[0])
    if bad:
        return bad
    for p in SCREENS.glob('*.md'):
        if p.stem not in ids and p.name != 'README.md':
            bad.append('screens/%s: no such screen in the firmware tables any more' % p.name)
    gen = generated(secs, wasm)
    covered = {k: v[0] for k, v in cov.items()}
    for sec in secs:
        body, images = gen.get(sec[0], (None, {}))
        f = SCREENS / (sec[0] + '.md')
        if not f.is_file() or f.read_text() != screen_page(sec, full_block(body), covered.get(sec[0])):
            bad.append('screens/%s.md: not what the emulator shows now (tools/manual.py update)' % sec[0])
        for name, png in images.items():
            i = IMG / ('%s-%s.png' % (sec[0], name))
            if not i.is_file() or png_pixels(i) != png_pixels(png):
                bad.append('img/%s: not the emulator\'s image now (tools/manual.py update)' % i.name)
    try:
        for n, svg in figure_images(list(texts.values()), wasm).items():
            f = IMG / ('fig-%s.svg' % n)
            if f.is_file() and not svg_same(f.read_text(), svg):
                bad.append('img/fig-%s.svg: not what the emulator shows now (tools/manual.py update)' % n)
    except Fail as e:
        bad.append(str(e))
    try:
        for n, svg in device_images(list(texts.values()), wasm).items():
            f = IMG / ('dev-%s.svg' % n)
            if f.is_file() and not svg_same(f.read_text(), svg):
                bad.append('img/dev-%s.svg: not what the emulator shows now (tools/manual.py update)' % n)
    except Fail as e:
        bad.append(str(e))
    try:
        for n, png in gallery_images(list(texts.values()), wasm).items():
            if (IMG / n).is_file() and png_pixels(IMG / n) != png_pixels(png):
                bad.append('img/%s: not the emulator\'s image now (tools/manual.py update)' % n)
    except Fail as e:
        bad.append(str(e))
    if (SCREENS / 'README.md').is_file() is False or (SCREENS / 'README.md').read_text() != screens_index(secs, covered):
        bad.append('screens/README.md: out of date (tools/manual.py update)')
    for c, text in texts.items():
        try:
            rs = runs(text)
        except Fail as e:
            bad.append('%s: %s' % (chapter_file(c).name, e)); continue
        if not rs:
            continue
        res = probe(wasm, [{'id': str(i), 'steps': st} for i, (_, st, _) in enumerate(rs)])['results']
        for i, (_, _, checks) in enumerate(rs):
            rows = {r['name']: r for r in res[str(i)]}
            for line, w, cap in checks:
                for b in judge(rows[cap], w):
                    bad.append('%s: %r: %s' % (chapter_file(c).name, line.strip(), b))
    return bad


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('command', choices=['build', 'update', 'check', 'hash'])
    ap.add_argument('screen', nargs='?')
    ap.add_argument('--static', action='store_true')
    ap.add_argument('--wasm')
    a = ap.parse_args()
    try:
        if a.command == 'hash':
            block = stored_block(a.screen)
            if block is None:
                raise Fail('screens/%s.md has no facts (a recipe in RECIPES, then tools/manual.py update)' % a.screen)
            print('<!-- manual:covers %s %s -->' % (a.screen, facts_hash(full_block(block)))); return 0
        wasm = None
        if a.command == 'build' or not a.static:
            wasm = Path(a.wasm) if a.wasm else build(force=a.command in ('build', 'check'))
        if a.command == 'build':
            print('manual: %s' % wasm.relative_to(ROOT)); return 0
        if a.command == 'update':
            update(wasm); return 0
        bad = check(wasm, a.static)
        if bad:
            print('MANUAL CHECK FAILED (%d):' % len(bad))
            for b in bad:
                print('  - ' + b)
            return 1
        print('manual: %s check OK (%d chapters, %d screens explained, %d not yet)' % (
            'static' if a.static else 'full', len(CHAPTERS), len(all_covers()), len(stub_list())))
        return 0
    except Fail as e:
        print('manual: ' + str(e), file=sys.stderr)
        return 2


if __name__ == '__main__':
    sys.exit(main())
