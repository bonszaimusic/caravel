/* SPDX-License-Identifier: GPL-3.0-only */
/* WET / DRY: the equal-power balance of a track's direct sound and its FX sends (core.h P_FXM, P_WET, P_WMIX; docs/WET_DRY_2026-12-06.md).
 *
 * WD_SIN[k] = round(32768 sin(k pi / 254)), k = 0 .. 127: a quarter sine over the 128 knob steps, 0 .. 32768 (Q15, 32768 = 1). cos(k) is WD_SIN[127 - k].
 * With w = WET and m = MIX (0 .. 127):  dry = cos(w), wet = sin(w), creative send = wet cos(m), REV send = wet sin(m);
 * dry^2 + creative^2 + REV^2 = 1 at every point, so the mix is never silent and never louder than its parts (WET 0 = the direct sound at full, as DRY 127).
 * No float: the table is the only curve, the products are integer. Run once per block and track (fx.c wd_apply), never per sample. */
#ifndef CARAVEL_WETDRY_H
#define CARAVEL_WETDRY_H
#include <stdint.h>
static const uint16_t WD_SIN[128] = {
    0, 405, 810, 1216, 1620, 2025, 2430, 2833,
    3237, 3640, 4043, 4444, 4846, 5246, 5646, 6045,
    6442, 6839, 7235, 7630, 8023, 8416, 8807, 9196,
    9585, 9972, 10357, 10741, 11123, 11503, 11882, 12258,
    12633, 13006, 13377, 13746, 14113, 14478, 14840, 15200,
    15558, 15914, 16267, 16617, 16965, 17311, 17654, 17994,
    18331, 18666, 18997, 19326, 19652, 19975, 20294, 20611,
    20925, 21235, 21542, 21846, 22146, 22443, 22737, 23027,
    23313, 23596, 23876, 24151, 24424, 24692, 24956, 25217,
    25474, 25727, 25976, 26221, 26462, 26699, 26932, 27161,
    27386, 27606, 27822, 28034, 28242, 28445, 28644, 28839,
    29029, 29215, 29396, 29573, 29745, 29913, 30076, 30235,
    30389, 30538, 30683, 30823, 30958, 31088, 31214, 31335,
    31451, 31562, 31669, 31771, 31867, 31959, 32046, 32128,
    32206, 32278, 32345, 32408, 32465, 32518, 32565, 32608,
    32645, 32678, 32705, 32728, 32745, 32758, 32765, 32768,
};
typedef struct { int32_t dry, cre, rev; } wd_gain_t;   /* Q15 (32768 = 1): the direct sound, the creative send, the REV send */
static inline int32_t wd_k(int32_t v) { return v < 0 ? 0 : v > 127 ? 127 : v; }
/* the gains WET w and MIX m ask for */
static inline wd_gain_t wd_target(int32_t w, int32_t m)
{
    w = wd_k(w); m = wd_k(m);
    uint32_t wet = WD_SIN[w];
    wd_gain_t g = {(int32_t)WD_SIN[127 - w], (int32_t)((wet * WD_SIN[127 - m] + 16384u) >> 15), (int32_t)((wet * WD_SIN[m] + 16384u) >> 15)};
    return g;
}
/* one block's glide of a gain towards its target: a quarter of the way, and the last few steps at once (a knob or an LFO moves the gain smoothly,
 * no click; 32768 to 0 takes about 20 blocks, 15 ms, and ends exactly on the target) */
static inline int32_t wd_slew(int32_t cur, int32_t tgt)
{
    int32_t d = tgt - cur;
    return (d > -4 && d < 4) ? tgt : cur + (d >> 2);
}
/* The WET and MIX that stand for a PARALLEL mix (UI only, never in the audio path). a2, b2: the squares of two levels (0..127 linear, as DRY and the sends are);
 * the result is the knob step k with tan(k pi / 254) nearest to b / a, found on the table by a binary search: no sqrt, no float, 64-bit products */
static inline int32_t wd_angle(int64_t a2, int64_t b2)
{
    int32_t lo = 0, hi = 127;
    while (lo < hi) {                                    /* the smallest k with sin^2 a2 >= cos^2 b2 */
        int32_t k = (lo + hi) >> 1;
        int64_t s = WD_SIN[k], c = WD_SIN[127 - k];
        if (s * s * a2 >= c * c * b2) hi = k; else lo = k + 1;
    }
    if (lo > 0) {                                        /* the step before it may be nearer (compared by the misses, a rank not an angle) */
        int64_t s1 = WD_SIN[lo - 1], c1 = WD_SIN[128 - lo], s0 = WD_SIN[lo], c0 = WD_SIN[127 - lo];
        if (c1 * c1 * b2 - s1 * s1 * a2 < s0 * s0 * a2 - c0 * c0 * b2) lo--;
    }
    return lo;
}
/* WET and MIX for a track whose mix is dry (DRY), creative (DLY or STASIS) and rev (REV), each 0..127: the same proportions (direction in the dry / creative / rev
 * space), the overall level normalised to 1 (equal power). Nothing to mix (all 0): WET 0. */
static inline void wd_derive(int32_t dry, int32_t cre, int32_t rev, int32_t *w, int32_t *m)
{
    dry = wd_k(dry); cre = wd_k(cre); rev = wd_k(rev);
    *w = wd_angle((int64_t)dry * dry, (int64_t)cre * cre + (int64_t)rev * rev);
    *m = wd_angle((int64_t)cre * cre, (int64_t)rev * rev);
}
#endif
