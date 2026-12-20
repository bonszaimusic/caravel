# The engines in Caravel

Select an engine with EDIT held in BUILD. PLAY / SOUND exposes four primary controls; EDIT groups expose the remaining controls. Envelope, track filter, ARP, modulation, harmony and FX are shared track facilities.

| Engine | Character | Start here |
| --- | --- | --- |
| ANALOG | Band-limited oscillators, sync, sub/noise and multimode filter | A simple lead or soft pad; moderate resonance |
| PHYS | Modal, string and membrane physical models, and a tuned delay line (`BBD`, since 2.5.0) | A mallet/pluck; compare decay before adding reverb |
| SEM | Detuned oscillators, blended LP/notch/HP state-variable filter | Warm pad; move CUT and STATE separately |
| HADES | Saw/pulse, two subs, three-pole bass filter, drive and BODY | Mono bass; add sub level gradually |
| DRONE | Coupled generators, drift, topology and cell modes | Quiet held note; change one topology control at a time |
| ENSEMBLE | Three registers and a built-in stereo ensemble | String/choir pad; compare width against mono |
| NOISE | Noise, crackle (DUST) and shift-register (LFSR, META) sources through a resonant, key-tracked filter, drift, DIRT (fold and crush) | NOISE CHORD with a held chord; RES and TRK high tune the noise to the keys |

[ANALOG tutorial](../tutorials/engine-analog.md) · [PHYS tutorial](../tutorials/engine-phys.md) · [Tips](tips.md) · [SEM](SEM_ENGINE.md) · [HADES](hades-engine.md) · [DRONE cells](drone-cells.md) · [ENSEMBLE](ensemble-engine.md)

The 1.0 profile had six engines; NOISE (Felucca's engine, made rougher in Caravel: DIRT, RES top; Caravel's presets) came back as the seventh in 2.2.0 ([manual chapter 19](https://bonszaimusic.github.io/caravel/manual/noise/)). The profile omits SAMPLE, GRAIN, LOFI, FM6, PHASE, VOICE, TRIO, WHEEL and DRUM. Older engine documents describe historical releases and do not add those engines to the current build.

[Engine diagrams](../tutorials/1-0-audio-engine-diagrams/README.md): teaching drawings of the six engines of 1.0 (none of NOISE yet).
