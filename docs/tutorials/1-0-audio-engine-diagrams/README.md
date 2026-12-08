<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Engine diagrams

Teaching drawings of how the six engines make their sound, as PNG and editable SVG. They are simplifications, not measurements; the effect path after the engine is described in [Screens, page strip and sets](../../screens-and-sets.md) and the [filter and FX lesson](../filter-fx.md).

## Images

| Topic | Editable vector | PNG preview | Source to recheck |
| --- | --- | --- | --- |
| SEM | [SVG](02_sem.svg) | [PNG](02_sem.png) | `firmware/src/eng_sem.c` |
| HADES | [SVG](03_hades.svg) | [PNG](03_hades.png) | `firmware/src/eng_hades.c` |
| DRONE (legacy networks & CELL modes) | [SVG](04_drone.svg) | [PNG](04_drone.png) | `firmware/src/eng_drone.c` |
| ENSEMBLE | [SVG](05_ensemble.svg) | [PNG](05_ensemble.png) | `firmware/src/eng_ensemble.c`, `fx.c` |
| ANALOG | [SVG](06_analog.svg) | [PNG](06_analog.png) | `firmware/src/eng_analog.c` |
| PHYS (MODAL, STRNG, MEMB, SYMP) | [SVG](07_phys.svg) | [PNG](07_phys.png) | `firmware/src/eng_phys.c`, `phys_dsp.c`, `phys_symp.c` |

## Reading them

- ENSEMBLE's built-in multi-tap processing is within the engine/track before DIST and INSERT. Its three mono taps or six stereo taps are distinct from the shared chorus bus.
- HADES: oscillator/sub sum → 3-pole LP filter → BODY bass shelf → drive. SEM: two oscillators → selectable state-variable filter; its morphing STATE filter is not the only filter type.
- DRONE uses one tracked host voice with four internally coupled generators; the topology determines the phase-modulation routes, and its CELL family has distinct gesture/ownership behavior.
- PHYS selects **one of four algorithms**; the illustrated algorithms are **not four simultaneous voices**.
- References to Oberheim SEM, Dreadbox Hades RE, SOMA LYRA-8 and classic Solina/string machines describe **conceptual inspiration only**. They are not manufacturer-endorsed, circuit-identical, or demonstrated sonic matches.

Related: [engine overview](../../engines/overview.md).
