/* SPDX-License-Identifier: GPL-3.0-only */
/* Isolate new DSP for strict signed-overflow UBSan (legacy synth code is not
 * executed here). Also test the explicit additive/aliased render contract. */
#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <assert.h>
#include "felucca_tables.h"
#ifdef __APPLE__
/* The host test has no retained boot state; .noinit is an ELF firmware section, not a Mach-O section. */
#define __attribute__(x)
#endif
#include "../firmware/src/core.h"
#ifdef __APPLE__
#undef __attribute__
#endif
#include "../firmware/engines/src/dsp.c"
#include "../firmware/src/va_blocks.c"
#include "../firmware/src/eng_hades.c"
#include "hades_render_ref.inc"

/* The optimised render against the frozen reference (tests/hades_render_ref.inc): same samples, same voice state, bit
 * for bit. Random pitches (incl. very low and very high: the polyBLEP windows of every block position), controls that
 * jump or hold, amplitude ramps, cutoff / shape modulation, odd block lengths, retriggers. */
static void equivalence(void)
{
    track_t t = {0};
    voice_t va, vb;
    uint32_t seed = 0x2C1B3A55u, blocks = 0, still = 0;
    for (uint32_t test = 0; test < 3000; test++) {
        seed = seed * 1664525u + 1013904223u;
        uint32_t note = seed >> 25, mode = (seed >> 8) & 7u;
        int32_t fine = (int32_t)((seed >> 12) & 0xFFu);
        for (uint32_t k = 0; k < 8; k++) {
            seed = seed * 1664525u + 1013904223u;
            t.p[P_E0 + k] = k ? (int16_t)(seed >> 25) : (int16_t)(seed % 3u);
            if (mode == 0 && k) t.p[P_E0 + k] = HADES_PRESETS[(seed >> 3) & 7u].e[k];
        }
        memset(&va, 0, sizeof va); hades_note_on(&t, &va); vb = va;
        for (uint32_t b = 0; b < 150; b++) {
            seed = seed * 1664525u + 1013904223u;
            uint32_t n = (mode & 1u) ? 1u + (seed >> 20) % CTL : CTL;
            vmod_t m = {.inc = pitch_inc(note * 16) + (uint32_t)fine * 977u, .pitch16 = note * 16, .amp0 = 32767,
                        .amp1 = 32767, .shape = 64 * 256, .cutoff = 0};
            if (mode & 2u) { m.amp0 = (int32_t)((seed >> 4) & 32767u); m.amp1 = (int32_t)((seed >> 9) & 32767u); }
            if (mode & 4u) { m.shape = (int32_t)((seed >> 5) % (127u * 256u)); m.cutoff = (int32_t)((seed >> 11) % (254u * 256u)) - 127 * 256; }
            if (mode == 1u && (b & 1u)) m.amp1 = m.amp0 = 12000;
            if (b % 29u == 28u) { t.p[P_E0 + (seed >> 28) % 8u] = (int16_t)((seed >> 14) % 128u); t.p[P_E0] %= 3; }
            if (b % 61u == 60u) {                          /* retrigger on a sounding voice */
                va.env_out = vb.env_out = 1; hades_note_on(&t, &va); hades_note_on(&t, &vb);
            }
            int32_t oa[CTL], ob[CTL];
            for (uint32_t i = 0; i < CTL; i++) oa[i] = ob[i] = (int32_t)(i * 7u);
            hades_ref_render(&t, &va, oa, n, &m);
            hades_render(&t, &vb, ob, n, &m);
            if (memcmp(oa, ob, sizeof oa) || memcmp(&va, &vb, sizeof va)) {
                printf("HADES equivalence FAILED: test %u block %u n %u note %u mode %u\n", test, b, n, note, mode);
                abort();
            }
            blocks++;
        }
    }
    /* hades_clean is conservative: whenever it says "clean", no sample of a sequence with step and a drift of at most d
     * per sample is inside a blep window (property test, edge values included) */
    for (uint32_t k = 0; k < 6000000; k++) {
        seed = seed * 1664525u + 1013904223u;
        uint32_t n = 1u + (seed >> 27), step = (seed * 2654435761u) >> (4u + (k & 15u)), d = (k & 1u) ? 0u : step >> (1u + (k >> 5 & 7u));
        uint32_t p0 = seed * 1103515245u + 12345u;
        if (k & 2u) p0 = (k & 4u) ? 0u - step * (1u + (k >> 3 & 3u)) : step * (1u + (k >> 3 & 3u)) - (k >> 6 & 1u);
        if (!hades_clean(p0, step, d, n)) continue;
        uint32_t p = p0;
        for (uint32_t i = 0; i < n; i++) {
            assert(blep(p, step) == 0);
            seed = seed * 1664525u + 1013904223u;
            int64_t drift = d ? (int64_t)(seed % (2u * d + 1u)) - (int64_t)d : 0;
            p += step + (uint32_t)(int32_t)drift;
        }
    }
    (void)still;
    for (uint32_t k = 0; k < 4000000; k++) {                /* the one-divide blep against dsp.c's, edges included */
        seed = seed * 1664525u + 1013904223u;
        uint32_t inc = seed >> (k & 15u), ph = (seed * 2654435761u) >> (k % 3u);
        if (k & 16u) ph = (k & 32u) ? inc - (k & 3u) : 0u - inc + (k & 3u);
        if (inc >= 32768u && inc < 131072u) continue;       /* x * x overflows there: unreachable (pitch below ~5 Hz, the lowest note is 8 Hz) */
        assert(hades_blep(ph, inc) == blep(ph, inc));
    }
    printf("HADES equivalence: %u blocks, optimised render == reference (samples and state)\n", blocks);
}
int main(void)
{
    equivalence();
    track_t t = {0}; voice_t *v = &t.v[0];
    uint32_t seed = 0x754D2E11u;
    int32_t peak = 0, click = 0;
    for (uint32_t test = 0; test < 12000; test++) {
        seed = seed * 1664525u + 1013904223u;
        uint32_t note = seed >> 25;
        for (uint32_t k = 0; k < 8; k++) {
            seed = seed * 1664525u + 1013904223u;
            t.p[P_E0 + k] = k ? (int16_t)(seed >> 25) : (int16_t)(seed % 3u);
        }
        memset(v, 0, sizeof *v); hades_note_on(&t, v);
        vmod_t m = {.inc = pitch_inc(note * 16), .pitch16 = note * 16, .amp0 = 32767, .amp1 = 32767,
                    .shape = 64 * 256};
        for (uint32_t b = 0; b < 40; b++) {
            int32_t out[CTL] = {0};
            m.cutoff = (int32_t)(b % 3u) * 127 * 256 - 127 * 256;
            hades_render(&t, v, out, CTL, &m);
            for (uint32_t i = 0; i < CTL; i++) if (abs(out[i]) > peak) peak = abs(out[i]);
        }
    }
    /* Output may alias the voice-state memory (first eight output samples).
     * Restore of state at the end must match an unaliased render exactly. */
    for (uint32_t k = 0; k < 8; k++) t.p[P_E0 + k] = HADES_PRESETS[4].e[k];
    memset(v, 0, sizeof *v); hades_note_on(&t, v);
    vmod_t m = {.inc = pitch_inc(36 * 16), .pitch16 = 36 * 16, .amp0 = 16384, .amp1 = 16384, .shape = 64 * 256};
    for (uint32_t b = 0; b < 100; b++) { int32_t out[CTL] = {0}; hades_render(&t, v, out, CTL, &m); }
    voice_t reference = *v, alias = *v;
    int32_t out[8]; memcpy(out, alias.s, sizeof out);
    hades_render(&t, &reference, out, 8, &m);
    hades_render(&t, &alias, alias.s, 8, &m);
    assert(!memcmp(&alias, &reference, sizeof alias));
    v->env_out = 32767;
    reference = *v;
    hades_note_on(&t, v);
    assert(!memcmp(v->s, reference.s, sizeof v->s));
    v->env_out = 0;
    /* Compare the first changed sample against an unchanged clone: isolate
     * a parameter jump from the oscillator's own BLEP transitions. */
    for (uint32_t control = 0; control < 8; control++) {
        for (uint32_t k = 0; k < 8; k++) t.p[P_E0 + k] = HADES_PRESETS[1].e[k];
        memset(v, 0, sizeof *v); hades_note_on(&t, v);
        for (uint32_t b = 0; b < 500; b++) {
            voice_t normal = *v; int32_t plain[CTL] = {0}, changed[CTL] = {0};
            hades_render(&t, &normal, plain, CTL, &m);
            int16_t old = t.p[P_E0 + control];
            t.p[P_E0 + control] = b & 1 ? 0 : ENG_HADES.edit[control].max;
            hades_render(&t, v, changed, CTL, &m);
            t.p[P_E0 + control] = old;
            if (abs(changed[0] - plain[0]) > click) click = abs(changed[0] - plain[0]);
        }
    }
    printf("HADES strict DSP: 12000 randomized notes/settings; peak %d; largest immediate control deviation %d\n", peak, click);
    assert(peak < 200000 && click < 4000);
    return 0;
}
