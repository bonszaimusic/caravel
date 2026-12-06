/* SPDX-License-Identifier: GPL-3.0-only */
/* Host CPU bench of the HADES render (not part of the gate; a tool for the CPU work). Instructions per sample and
 * voice of the frozen reference (tests/hades_render_ref.inc) against the engine's hades_render, for every preset,
 * and a bit-for-bit comparison of both in the same run.
 *   cc -std=gnu11 -O2 -w -ffp-contract=off -Ibuild/gen -Ifirmware/src -Itests tests/hades_cpu_bench.c -o build/hades_bench
 *   build/hades_bench
 * Scenarios per preset (one voice, 32-sample blocks, 4000 blocks after a 400-block warm-up):
 *   HELD   a held note: amplitude, cutoff and shape constant (sustain)
 *   MOD    amplitude ramps, cutoff and shape move every block (envelope / LFO on the filter and PW)
 * Counts are kernel instructions of the host (-O2, arm64 / x86), NOT FM-1 cycles: the target's spills and the
 * removed divides show in the static listing (build/felucca.dis), see docs/HADES_CPU_2026-12-06.md. */
#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#ifdef __APPLE__
#include <libproc.h>
#include <sys/resource.h>
#define __attribute__(x)
#endif
#include "felucca_tables.h"
#include "../firmware/src/core.h"
#ifdef __APPLE__
#undef __attribute__
#endif
#include "../firmware/engines/src/dsp.c"
#include "../firmware/src/va_blocks.c"
#include "../firmware/src/eng_hades.c"
#include "hades_render_ref.inc"

static uint64_t instr_now(void)
{
#ifdef __APPLE__
    struct rusage_info_v4 ri;
    if (!proc_pid_rusage(getpid(), RUSAGE_INFO_V4, (rusage_info_t *)&ri))
        return ri.ri_instructions;
#endif
    return 0;
}

enum { WARM = 400, BLOCKS = 4000 };
static int32_t sink;

static uint64_t run(int ref, int mod, int preset, int note, int32_t *hash)
{
    static track_t t;
    voice_t v;
    uint32_t b, i, h = 2166136261u;
    uint64_t i0 = 0;
    memset(&t, 0, sizeof t);
    for (i = 0; i < 8; i++) t.p[P_E0 + i] = HADES_PRESETS[preset].e[i];
    memset(&v, 0, sizeof v);
    hades_note_on(&t, &v);
    for (b = 0; b < WARM + BLOCKS; b++) {
        int32_t out[CTL] = {0};
        vmod_t m = {.inc = pitch_inc(note * 16), .pitch16 = note * 16, .amp0 = 24000, .amp1 = 24000,
                    .shape = 64 * 256, .cutoff = 0};
        if (mod) {
            m.amp0 = 20000 + (int32_t)(b % 7u) * 500;
            m.amp1 = m.amp0 + 400;
            m.shape = (64 + (int32_t)(b % 11u) - 5) * 256;
            m.cutoff = ((int32_t)(b % 13u) - 6) * 700;
        }
        if (b == WARM) i0 = instr_now();
        if (ref) hades_ref_render(&t, &v, out, CTL, &m);
        else hades_render(&t, &v, out, CTL, &m);
        for (i = 0; i < CTL; i++) { h = (h ^ (uint32_t)out[i]) * 16777619u; sink += out[i]; }
    }
    for (i = 0; i < 8; i++) h = (h ^ (uint32_t)v.s[i]) * 16777619u;
    h = (h ^ v.ph[0]) * 16777619u;
    *hash = (int32_t)h;
    return i0 ? instr_now() - i0 : 0;
}

int main(void)
{
    static const int notes[3] = {36, 60, 84};
    uint64_t sum_ref = 0, sum_new = 0;
    int bad = 0;
    printf("%-10s %-4s %-5s %9s %9s %7s  %s\n", "preset", "mode", "note", "ref", "new", "new/ref", "same");
    for (int p = 0; p < (int)NELEM(HADES_PRESETS); p++)
        for (int mod = 0; mod < 2; mod++)
            for (int k = 0; k < 3; k++) {
                int32_t hr, hn;
                uint64_t cr = run(1, mod, p, notes[k], &hr), cn = run(0, mod, p, notes[k], &hn);
                double s = (double)BLOCKS * CTL;
                printf("%-10s %-4s %-5d %9.1f %9.1f %7.3f  %s\n", HADES_PRESETS[p].name, mod ? "MOD" : "HELD", notes[k],
                       cr / s, cn / s, cr ? (double)cn / cr : 0.0, hr == hn ? "bit-equal" : "DIFFERENT");
                bad += hr != hn;
                if (!mod) { sum_ref += cr; sum_new += cn; }
            }
    printf("HELD total: ref %.1f -> new %.1f instr/sample/voice (%.1f %%)%s\n", sum_ref / (double)(BLOCKS * CTL * 24),
           sum_new / (double)(BLOCKS * CTL * 24), sum_ref ? 100.0 * sum_new / sum_ref : 0.0, bad ? "  MISMATCH" : "");
    return bad || sink == 0x7FFFFFFF;
}
