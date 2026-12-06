# SPDX-License-Identifier: GPL-3.0-only
from array import array
from math import log10, sqrt
from pathlib import Path
import wave

AUDIO = Path('audio')
SCENES = ('ECLIPSE', 'CONSTELLATION', 'HADAL', 'HADAL Dual Dark')
MODES = ('HALL', 'Single', 'Dual')
RATE = 44100
SECONDS = 16

def read(path, duration=None):
    with wave.open(str(path),'rb') as file:
        assert (file.getnchannels(), file.getsampwidth(), file.getframerate()) == (2, 2, RATE)
        return array('h', file.readframes(int(duration*RATE) if duration else file.getnframes()))

def rms(samples):
    return sqrt(sum(x*x for x in samples)/len(samples))

def difference(a, b):
    assert len(a) == len(b)
    return array('i',(x-y for x,y in zip(a,b)))

def db(a):
    return round(20*log10(max(a/32768,1e-10)),2)

def write(path, clips):
    with wave.open(str(path),'wb') as file:
        file.setparams((2,2,RATE,0,'NONE','not compressed'))
        for i,clip in enumerate(clips):
            if i:
                file.writeframes(bytes(RATE))
            file.writeframes(clip.tobytes())

raw, matched = [], []
for scene, name in enumerate(SCENES):
    dry = read(AUDIO/f'{scene}-dry.wav',SECONDS)
    wet = [read(AUDIO/f'{scene}-{mode}-wet.wav',SECONDS) for mode in range(5)]
    mix = [read(AUDIO/f'{scene}-{mode}-mix.wav',SECONDS) for mode in range(3)]
    # Keep the independently captured dry signal sample for sample. Use
    # residual wet from the raw mixes so the native takes reconstruct exactly.
    wet_from_mix = [difference(m,dry) for m in mix]
    wet_rms = list(map(rms,wet_from_mix))
    gains = [min(wet_rms)/value for value in wet_rms]
    a,b = difference(wet[3],wet[0]),difference(wet[4],wet[0])
    dual = difference(wet[2],wet[0])
    combined_error = rms(array('i',(q-x-y for q,x,y in zip(dual,a,b))))
    shape = db(rms(difference(wet[2],wet[1])))
    print(f'{name}: Hall/Single/Dual wet {[db(x) for x in wet_rms]} dBFS, A/B-only SHM {[db(rms(q)) for q in (a,b)]} dBFS; actual-vs-linear sum error {db(combined_error):.2f} dBFS; Single-Dual difference {shape:.2f} dBFS; wet factors {[round(g,4) for g in gains]}')
    raw.extend(mix)
    for w, gain in zip(wet_from_mix,gains):
        pcm = array('h',(round(x+gain*y) for x,y in zip(dry,w)))
        matched.append(pcm)
write(AUDIO/'DUAL-vs-Single-vs-Hall.wav',raw)
write(AUDIO/'DUAL-vs-Single-vs-Hall-Wet-Pegelabgleich.wav',matched)
