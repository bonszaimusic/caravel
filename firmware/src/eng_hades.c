/* SPDX-License-Identifier: GPL-3.0-only */
/* Hades RE-inspired architecture, original DSP; not an endorsed or measured
 * circuit emulation. Controls and limits: docs/engines/hades-engine.md.
 * All runtime state fits voice_t; no additional audio buffers or global RNG.
 * s[0,1,4] filter, s[5] bass shelf; packed controls in s[2,3,6,7]. */
static const char *const N_HADES_WAVE[] = {"OFF", "SAW", "PULSE"};
static void hades_note_on(track_t *t, voice_t *v)
{
    /* voice_start clears env_out for a fresh voice. A sounding retrigger must
     * also retain smoothing in slots 2/3, which the host keep mask omits. */
    if (v->env_out) return;
    v->s[0] = v->s[1] = v->s[4] = v->s[5] = 0;
    v->s[2] = va_pair(t->p[P_E2] * 258, t->p[P_E3] * 258);
    v->s[3] = va_pair(t->p[P_E6] * 258, t->p[P_E5] * 258);
    v->s[6] = va_pair(clamp(t->p[P_E1] * 256, 8 * 256, 120 * 256), t->p[P_E7] * 258);
    v->s[7] = va_pair(t->p[P_E4] * 256, t->p[P_E0] * 16384);
}
/* CPU notes (outputs and state are bit-identical to the first version, tests/hades_render_ref.inc):
 * - A ramp a -> b over the block is a + ((c * (i + 1)) >> 16), c = (b - a) * (65536 / n): |b - a| <= 768 (va_slew),
 *   so c * (i + 1) <= 768 * 65536. One running sum per ramp instead of two multiplies per sample.
 * - polyBLEP is zero unless a phase is within one increment of a wrap. A block whose phases (and the phase + 2^31 of
 *   the divider squares) stay out of that window is "clean": there a divider square is the constant +-32768 for the
 *   whole block (its level times a sign) and the saw / pulse is a plain shift. Other blocks take the exact loop.
 * - The oscillator goes to tmp[] (n <= CTL, 128 B of stack), then the filter loop runs alone: fewer live values. */
/* x / 4 with C's truncation toward zero, as shifts: the -Os target build emits a hardware divide for `/ 4` */
static inline int32_t hades_div4(int32_t x) { return (x + ((x >> 31) & 3)) >> 2; }
/* dsp.c's blep() with one divide: the falling edge's polynomial is the rising one's mirror (x -> -x), so
 * both windows share x = (ph or ~ph) / d, the sign decides (same value as blep() for every ph, inc) */
static inline int32_t hades_blep(uint32_t ph, uint32_t inc)
{
    uint32_t d = inc >> 15, lo = ph < inc, hi = ph > 0xFFFFFFFFu - inc;
    if (!d || !(lo | hi)) return 0;
    int32_t x = (int32_t)((lo ? ph : ~ph) / d), r = x + x - ((x * x) >> 15) - 32768;
    return lo ? r : -r;
}
static inline int32_t hades_saw(uint32_t ph, uint32_t inc) { return ((int32_t)(ph >> 16) - 32768) - hades_blep(ph, inc); }
static inline int32_t hades_pulse(uint32_t ph, uint32_t inc, uint32_t pw)
{
    return (hades_saw(ph, inc) - hades_saw(ph + pw, inc)) >> 1;
}
/* no phase p + i * step (+ a drift of at most d per sample, step > d), i < n, within step of a wrap: blep() is 0 for
 * every sample. p already includes the drift of sample 0. Conservative, never wrong. */
static inline int hades_clean(uint32_t p, uint32_t step, uint32_t d, uint32_t n)
{
    if (step <= d || step + d >= 0x80000000u / (CTL + 2u)) return 0;     /* (n + 2) * (step + d) < 2^31, n <= CTL */
    uint32_t q = p + step, last = q + (n - 1u) * (step + d);
    return q >= 2u * step && last >= q;
}
static CARAVEL_AUDIO_HOT void hades_render(track_t *t, voice_t *v, int32_t *out, uint32_t n, const vmod_t *m)
{
    if (!n) return;
    if (n > CTL) n = CTL;                      /* never (felucca_engine.h: n <= CTL); keeps tmp[] in bounds */
    const int16_t *p = t->p;
    int32_t z[3] = {v->s[0], v->s[1], v->s[4]}, bass = v->s[5], tmp[CTL];
    int32_t a[8] = {va_lo(v->s[2]), va_hi(v->s[2]), va_lo(v->s[3]), va_hi(v->s[3]),
                    va_lo(v->s[6]), va_hi(v->s[6]), va_lo(v->s[7]), va_hi(v->s[7])};
    int32_t b[8] = {p[P_E2] * 258, p[P_E3] * 258, p[P_E6] * 258, p[P_E5] * 258,
                    clamp(p[P_E1] * 256 + m->shape - 64 * 256, 8 * 256, 120 * 256),
                    p[P_E7] * 258, clamp(p[P_E4] * 256 + m->cutoff, 0, 127 * 256), p[P_E0] * 16384};
    for (uint32_t j = 0; j < 8u; j++) b[j] = va_slew(a[j], b[j]);
    va_lp3_t f;
    va_lp3_coef(&f, (a[6] + b[6]) / 2, (a[3] + b[3]) / 2);
    uint32_t phase = v->ph[0], inc = m->inc >> 2, reciprocal = 65536u / n;
    /* oscillator -> tmp[i] = sample / 4 */
    int32_t wv = a[7], l1 = a[0], l2 = a[1], cp = (b[4] - a[4]) * (int32_t)reciprocal;
    uint32_t ph0 = phase << 2, st = inc << 2, dpw = ((uint32_t)((cp < 0 ? -cp : cp) >> 16) + 1u) << 17;
    uint32_t pw0 = (uint32_t)(a[4] + (cp >> 16)) << 17;
    int still = a[7] == b[7] && a[0] == b[0] && a[1] == b[1];
    if (still && wv && !hades_clean(ph0, st, 0, n)) still = 0;
    if (still && wv > 16384 && !hades_clean(ph0 + pw0, st, dpw, n)) still = 0;
    if (still && l1 && !(hades_clean(phase << 1, inc << 1, 0, n) && hades_clean((phase << 1) + 0x80000000u, inc << 1, 0, n))) still = 0;
    if (still && l2 && !(hades_clean(phase, inc, 0, n) && hades_clean(phase + 0x80000000u, inc, 0, n))) still = 0;
    if (still) {
        /* a divider square is osc_pulse(...) * 2 = +-32768 and mulq15(+-32768, level) = +-level */
        int32_t sub = ((phase << 1) < 0x80000000u ? -l1 : l1) + (phase < 0x80000000u ? -l2 : l2);
        int32_t rp = 0;
        for (uint32_t i = 0; i < n; i++) {
            int32_t s = 0;
            rp += cp;
            if (wv) {
                uint32_t ph = ph0 + i * st;
                int32_t saw = (int32_t)(ph >> 16) - 32768;
                if (wv <= 16384) s = (saw * wv) >> 14;
                else {
                    int32_t pulse = (((int32_t)(ph >> 16) - (int32_t)((ph + ((uint32_t)(a[4] + (rp >> 16)) << 17)) >> 16)) >> 1) * 2;
                    s = saw + ((pulse - saw) * (wv - 16384) >> 14);
                }
            }
            tmp[i] = hades_div4(s + sub);
        }
        phase += n * inc;
    } else {
        int32_t cw = (b[7] - a[7]) * (int32_t)reciprocal,
                c1 = (b[0] - a[0]) * (int32_t)reciprocal, c2 = (b[1] - a[1]) * (int32_t)reciprocal, rw = 0, rp = 0, r1 = 0, r2 = 0;
        for (uint32_t i = 0; i < n; i++) {
            rw += cw; rp += cp; r1 += c1; r2 += c2;
            int32_t wave = a[7] + (rw >> 16), s = 0;
            uint32_t ph = phase << 2;
            if (wave) {
                int32_t saw = hades_saw(ph, inc << 2);
                if (wave <= 16384) s = (saw * wave) >> 14;
                else {
                    uint32_t pwi = (uint32_t)(a[4] + (rp >> 16)) << 17;
                    int32_t pulse = hades_pulse(ph, inc << 2, pwi) * 2;
                    s = saw + ((pulse - saw) * (wave - 16384) >> 14);
                }
            }
            if (a[0] || b[0]) s += mulq15(hades_pulse(phase << 1, inc << 1, 0x80000000u) * 2, a[0] + (r1 >> 16));
            if (a[1] || b[1]) s += mulq15(hades_pulse(phase, inc, 0x80000000u) * 2, a[1] + (r2 >> 16));
            phase += inc;
            tmp[i] = hades_div4(s);
        }
    }
    /* filter (own loop: few live values, one copy of the three poles) */
    for (uint32_t i = 0; i < n; i++) tmp[i] = va_lp3(&f, tmp[i], z);
    /* body, drive, amplitude: a block with a constant body level, drive and amplitude (a held note) has no ramps to
     * run; the other blocks follow the ramps sample by sample */
    int32_t cb = (b[5] - a[5]) * (int32_t)reciprocal, cd = (b[2] - a[2]) * (int32_t)reciprocal, rb = 0, rd = 0;
    if (!cb && !cd && m->amp0 == m->amp1) {
        int32_t body = hades_div4(a[5] * 3), amt = a[2], amp = m->amp0, gain = 4096 + (amt >> 8) * (amt >> 8) * 2;
        for (uint32_t i = 0; i < n; i++) {
            int32_t s = tmp[i];
            s += mulq15(va_pole(s, 35, &bass), body);
            s += mulq15(softclip(va_q12(clamp(s, -49152, 49152), gain)) - s, amt);
            out[i] += mulq15(mulq15(soft_knee(s, 16000) * 2, amp), VOICE_FS) * 2;
        }
    } else {
        for (uint32_t i = 0; i < n; i++) {
            rb += cb; rd += cd;
            int32_t s = tmp[i];
            /* 120 Hz one-pole shelf, Q12 coefficient at FS=44100. BODY adds up
             * to 75% of its low band. A deliberate approximation to bass boost. */
            int32_t low = va_pole(s, 35, &bass);
            s += mulq15(low, hades_div4((a[5] + (rb >> 16)) * 3));
            s = va_drive(s, a[2] + (rd >> 16));
            out[i] += voice_amp(soft_knee(s, 16000) * 2, m, i) * 2;
        }
    }
    v->ph[0] = phase;
    v->s[0] = z[0]; v->s[1] = z[1]; v->s[4] = z[2]; v->s[5] = bass;
    v->s[2] = va_pair(b[0], b[1]); v->s[3] = va_pair(b[2], b[3]);
    v->s[6] = va_pair(b[4], b[5]); v->s[7] = va_pair(b[6], b[7]);
}
static const preset_t HADES_PRESETS[] = {
    {"DEEP SUB", {1, 64, 88, 64, 44, 12, 8, 80}, {0, 70, 96, 34}, 18, 1, FX(0, 0, 0, 0), PAT(8)},
    {"DARK SAW", {1, 64, 68, 28, 54, 30, 38, 64}, {0, 68, 64, 28}, 36, 1, FX(0, 0, 0, 0), PAT(2)},
    {"PULSE BAS", {2, 48, 76, 34, 48, 42, 28, 48}, {0, 62, 72, 24}, 32, 1, FX(0, 0, 0, 0), PAT(2)},
    {"SUB ONLY", {0, 64, 100, 68, 72, 8, 0, 64}, {0, 74, 112, 38}, 0, 1, FX(0, 0, 0, 0), PAT(8)},
    {"DRIVEN", {1, 64, 90, 44, 70, 46, 100, 40}, {0, 58, 86, 24}, 22, 1, FX(0, 0, 0, 0), PAT(1)},
    {"RESO BASS", {1, 64, 54, 20, 42, 108, 22, 72}, {0, 74, 24, 32}, 52, 1, FX(0, 0, 0, 0), PAT(1)},
    {"DARK PLK", {2, 32, 52, 18, 62, 58, 44, 24}, {0, 58, 0, 30}, 42, 0, FX(0, 0, 0, 0), PAT(3)},
    {"RAW LEAD", {2, 80, 28, 0, 88, 58, 62, 0}, {2, 66, 104, 36}, 16, 1, FX(0, 0, 0, 0), PAT(4)},
};
static const engine_t ENG_HADES = {
    .name = "HADES", .page_title = {"OSC SUB", "FLT DRV"},
    .edit = {
        {"WAVE", F_ENUM, 0, 2, 1, N_HADES_WAVE, 0},
        {"PW", F_PCT, 0, 127, 64, 0, 0},
        {"SUB1", F_PCT, 0, 127, 72, 0, 0},
        {"SUB2", F_PCT, 0, 127, 40, 0, 0},
        {"CUT", F_CUTOFF, 0, 127, 64, 0, 0},
        {"RES", F_PCT, 0, 127, 24, 0, 0},
        {"DRV", F_PCT, 0, 127, 20, 0, 0},
        {"BODY", F_PCT, 0, 127, 48, 0, 0},
    },
    .presets = HADES_PRESETS, .npresets = NELEM(HADES_PRESETS),
    .knob = {P_E4, P_E5, P_E6, P_E7}, .note_on = hades_note_on, .render = hades_render,
    .keep = 0xFF, /* divider phases, filter and smoothing survive a sounding retrigger */
};
