/* SPDX-License-Identifier: GPL-3.0-only */
/* Frozen reference: HADES hades_render exactly as of origin/main c4b0040 (before the CPU work), renamed
 * hades_ref_render. The oracle of tests/hades_dsp_test.c and tests/hades_cpu_bench.c: the optimised render must
 * give the same samples and the same voice state, bit for bit. Never edit it to follow the engine. */
static CARAVEL_AUDIO_HOT void hades_ref_render(track_t *t, voice_t *v, int32_t *out, uint32_t n, const vmod_t *m)
{
    if (!n) return;
    const int16_t *p = t->p;
    int32_t z[3] = {v->s[0], v->s[1], v->s[4]}, bass = v->s[5];
    int32_t a[8] = {va_lo(v->s[2]), va_hi(v->s[2]), va_lo(v->s[3]), va_hi(v->s[3]),
                    va_lo(v->s[6]), va_hi(v->s[6]), va_lo(v->s[7]), va_hi(v->s[7])};
    int32_t b[8] = {p[P_E2] * 258, p[P_E3] * 258, p[P_E6] * 258, p[P_E5] * 258,
                    clamp(p[P_E1] * 256 + m->shape - 64 * 256, 8 * 256, 120 * 256),
                    p[P_E7] * 258, clamp(p[P_E4] * 256 + m->cutoff, 0, 127 * 256), p[P_E0] * 16384};
    for (uint32_t j = 0; j < 8u; j++) b[j] = va_slew(a[j], b[j]);
    va_lp3_t f;
    va_lp3_coef(&f, (a[6] + b[6]) / 2, (a[3] + b[3]) / 2);
    uint32_t phase = v->ph[0], inc = m->inc >> 2, reciprocal = 65536u / n;
    for (uint32_t i = 0; i < n; i++) {
        int32_t wave = va_ramp(a[7], b[7], i, reciprocal), s = 0;
        uint32_t ph = phase << 2;
        if (wave) {
            int32_t saw = osc_saw(ph, inc << 2);
            if (wave <= 16384) s = (saw * wave) >> 14;
            else {
                uint32_t pw = (uint32_t)va_ramp(a[4], b[4], i, reciprocal) << 17;
                int32_t pulse = osc_pulse(ph, inc << 2, pw) * 2;
                s = saw + ((pulse - saw) * (wave - 16384) >> 14);
            }
        }
        if (a[0] || b[0]) s += mulq15(va_divider(phase, inc, 1), va_ramp(a[0], b[0], i, reciprocal));
        if (a[1] || b[1]) s += mulq15(va_divider(phase, inc, 0), va_ramp(a[1], b[1], i, reciprocal));
        phase += inc;
        s = va_lp3(&f, s / 4, z);
        /* 120 Hz one-pole shelf, Q12 coefficient at FS=44100. BODY adds up
         * to 75% of its low band. A deliberate approximation to bass boost. */
        int32_t low = va_pole(s, 35, &bass);
        s += mulq15(low, va_ramp(a[5], b[5], i, reciprocal) * 3 / 4);
        s = va_drive(s, va_ramp(a[2], b[2], i, reciprocal));
        out[i] += voice_amp(soft_knee(s, 16000) * 2, m, i) * 2;
    }
    v->ph[0] = phase;
    v->s[0] = z[0]; v->s[1] = z[1]; v->s[4] = z[2]; v->s[5] = bass;
    v->s[2] = va_pair(b[0], b[1]); v->s[3] = va_pair(b[2], b[3]);
    v->s[6] = va_pair(b[4], b[5]); v->s[7] = va_pair(b[6], b[7]);
}
