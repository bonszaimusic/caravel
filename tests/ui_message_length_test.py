#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""A message of ui_message / ui_say is kept in ui.msg (24 bytes): longer words are cut on the screen ("SAVED: SOUND + HOME + P").
Every literal given to ui_message() in the firmware sources has at most 23 characters; ui_say(a, b) with two literals at most 23 together.
A text that needs more is worded shorter, never cut."""
import glob, re, sys
LIMIT = 23
files = sorted(glob.glob('firmware/src/*.c') + glob.glob('firmware/src/*.h') + glob.glob('experiments/**/*.c', recursive=True) + glob.glob('experiments/**/*.h', recursive=True))
lit = r'"((?:[^"\\]|\\.)*)"'
one = re.compile(r'ui_message\(\s*' + lit + r'\s*\)')
two = re.compile(r'ui_say\(\s*' + lit + r'\s*,\s*' + lit + r'\s*\)')
bad, seen = [], 0
for f in files:
    for no, line in enumerate(open(f, errors='surrogateescape'), 1):
        if line.lstrip().startswith(('/*', '//', '*')):
            continue
        for m in one.finditer(line):
            seen += 1
            s = m.group(1).encode('latin-1', 'backslashreplace').decode('unicode_escape') if '\\' in m.group(1) else m.group(1)
            if len(s) > LIMIT: bad.append((f, no, len(s), s))
        for m in two.finditer(line):
            seen += 1
            s = m.group(1) + m.group(2)
            if len(s) > LIMIT: bad.append((f, no, len(s), s))
if seen < 200:
    print('ui_message_length: only %d messages found, the scan is broken' % seen); sys.exit(2)
for f, no, n, s in bad:
    print('%s:%d: "%s" is %d characters (at most %d)' % (f, no, s, n, LIMIT))
print('ui_message_length: %d message literals, %d over %d characters' % (seen, len(bad), LIMIT))
sys.exit(1 if bad else 0)
