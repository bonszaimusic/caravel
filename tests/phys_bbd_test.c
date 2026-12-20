/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 bonszaimusic */
/* PHYS models BBD and B.LOOP (phys_bbd.c). In the gate: tune, more, safety.
 *   cc -std=gnu11 -O2 -w -ffp-contract=off -Ibuild/gen -Ifirmware/src -Itests tests/bbd_proto_test.c -lm
 *   ./a.out tune | more | cost | safety PART PARTS | demos DIR
 * 1. tune: the ringing line's fundamental against the key, both polarities, DAMP and GRIT
 * 2. safety: corners of the seven knobs: largest voice, the voices end
 * 3. cost: host instructions per sample and voice beside PHYS's other models
 * 4. demos */
#define main hostsim_main
#include "hostsim.c"
#undef main
#ifdef __APPLE__
#include <libproc.h>
#include <sys/resource.h>
#endif
static int bad;
static void check(const char *what, int ok) { printf("bbd: %-76s %s\n", what, ok ? "ok" : "FAIL"); bad += !ok; }
enum { WAVE_ = P_E1, NOISE_, TONE_, FDBK_, DAMP_, MIX_, GRIT_ };
#define PRE0 9u                                          /* the first BBD preset */

static int line_raw;
static void fresh(void)
{
    uint32_t t;
    memset(trk, 0, sizeof trk);
    memset(&fx, 0, sizeof fx);
    host_tracks_init();
    for (t = 0; t < NTRK; t++) trk[t].p[P_CHOR] = trk[t].p[P_DLY] = trk[t].p[P_REV] = 0;
}
static void snd(track_t *t, const int16_t *e, int a, int d, int s, int r)
{
    uint32_t i;
    host_preset(t, ENGI_PHYS, PRE0);
    t->p[P_E0] = PM_BBD;
    for (i = 0; i < 7u; i++) t->p[P_E1 + i] = e[i];
    if (BBD_LINE && !line_raw) t->p[MIX_] = 64;          /* LINE 0 */
    t->p[P_ATK] = a; t->p[P_DEC] = d; t->p[P_SUS] = s; t->p[P_REL] = r;
    t->p[P_CHOR] = t->p[P_DLY] = t->p[P_REV] = 0;
}

/* --------------------------------------------------------------- tune --- */
/* the period by autocorrelation around a lag of m periods (>= 2048 samples), 0.25 s after the key, over 1 s or the ring */
#define TWIN 40000
static double cents(uint32_t note, const int16_t *e)
{
    static double x[TWIN + 8192], r[82];
    int32_t b[CTL];
    double T = FS / (440.0 * pow(2, ((int)note - 69) / 12.0)), d, pw = 0;
    uint32_t i, k, m = (uint32_t)ceil(2048 / T), w = (uint32_t)(T / 2 < 40 ? T / 2 : 40), best = 1, L0 = (uint32_t)(T * m) - w;
    fresh();
    snd(&trk[0], e, 0, 14, 0, 10);
    trk_note_on(&trk[0], note, 110);
    for (i = 0; i < FS / 4u / CTL; i++) track_render(&trk[0], b, CTL);
    for (i = 0; i < TWIN + 8192; i += CTL) {
        track_render(&trk[0], b, CTL);
        for (k = 0; k < CTL; k++) x[i + k] = b[k];
    }
    for (i = 0; i < 4096; i++) pw += x[i] * x[i];
    if (pw / 4096 < 100) return NAN;                     /* below ~-67 dB of VOICE_FS */
    for (k = 0; k <= 2 * w; k++) {
        for (r[k] = 0, i = 0; i < TWIN; i++) r[k] += x[i] * x[i + L0 + k];
        if (k && k < 2 * w && r[k] > r[best]) best = k;
    }
    d = (r[best - 1] - r[best + 1]) / (2 * (r[best - 1] - 2 * r[best] + r[best + 1]));
    return -1200 * log2((L0 + best + d) / (T * m));
}
static void tune(void)
{
    static const struct { const char *n; int16_t e[7]; } T[] = {
        {"FDBK +, DAMP open", {85, 127, 110, 122, 110, 127, 0}}, {"FDBK +, DAMP 60", {85, 127, 110, 122, 60, 127, 0}},
        {"FDBK -, DAMP open", {85, 127, 110, 6, 110, 127, 0}},   {"FDBK -, DAMP 60", {85, 127, 110, 6, 60, 127, 0}},
        {"FDBK +, GRIT 60", {85, 127, 110, 122, 90, 127, 60}},   {"FDBK +, GRIT 127", {85, 127, 110, 122, 90, 127, 127}}};
    uint32_t k, n;
    printf("bbd: tune, cents against the key:      ");
    for (n = 24; n <= 96; n += 12) printf("  C%-5d", (int)n / 12 - 1);
    printf("\n");
    for (k = 0; k < NELEM(T); k++) {
        double w = 0;
        printf("bbd:   %-32s", T[k].n);
        for (n = 24; n <= 96; n += 12) {
            double c = cents(n, T[k].e);
            printf(" %+6.1f ", c);
            if (c == c && fabs(c) > w) w = fabs(c);
        }
        printf("  worst %.1f\n", w);
        if (k < 5u) check("tune: within 5 cents C1..C7 (nan: too quiet to measure)", w < 5);
    }
}

/* -------------------------------------------------------------- safety --- */
static void safety(uint32_t part, uint32_t parts)
{
    line_raw = 1;
    uint32_t c, n, i, k, ended = 1;
    int32_t b[CTL], vmax = 0, dcmax = 0;
    double longest = 0;
    for (c = part; c < 384u; c += parts) {
        int16_t e[7];
        for (k = 0; k < 7u; k++) e[k] = c >> k & 1u ? 127 : 0;
        if (c >= 256u) e[3] = c & 1u ? 40 : 90;
        for (n = 12; n <= 108; n += 48) {
            int64_t dc = 0; uint32_t on = 1;
            fresh();
            snd(&trk[0], e, 0, 40, c >= 128u && c < 256u ? 127 : 0, 10);
            trk_note_on(&trk[0], n, 127);
            for (i = 0; i < FS / 2u; i += CTL) {
                track_render(&trk[0], b, CTL);
                for (k = 0; k < CTL; k++) { if (abs(b[k]) > vmax) vmax = abs(b[k]); dc += b[k]; }
            }
            dc /= (int64_t)i; if (llabs(dc) > dcmax) dcmax = (int32_t)llabs(dc);
            trk_note_off(&trk[0], n);
            for (i = 0; on && i < FS * 120u; i += CTL) { track_render(&trk[0], b, CTL); on = trk[0].v[0].active; }
            if (on) ended = 0;
            if ((double)i / FS > longest) longest = (double)i / FS;
        }
    }
    printf("bbd: safety: largest voice %d (VOICE_FS %d), largest mean %d, longest ring after the key %.1f s\n", vmax, VOICE_FS, dcmax, longest);
    check("safety: every voice ends within 120 s", ended);
    check("safety: no voice beyond 2 x VOICE_FS", vmax <= 2 * VOICE_FS);
}

/* ---------------------------------------------------------------- more --- */
/* block peaks of a held note: how often the exciter strikes, and the length of a cycle in blocks */
static void loop_test(void)
{
#if BBD_LOOP
    static const int16_t e[7] = {85, 127, 100, 90, 60, 127, 0};
    static const int D[] = {20, 40, 58, 80};
    uint32_t k, i, n, first, last, st, was;
    int32_t b[CTL];
    for (k = 0; k < 4u; k++) {
        fresh();
        snd(&trk[0], e, 0, D[k], 0, 20);
        trk[0].p[P_E0] = PM_BLOOP;
        trk_note_on(&trk[0], 45, 110);
        for (n = first = last = was = i = 0; i < 8u * FS / CTL; i++) {
            track_render(&trk[0], b, CTL);
            st = trk[0].v[0].stage;
            if (st == 1u && was != 1u) { last = i; if (!n++) first = i; }
            was = st;
        }
        printf("bbd: loop: DEC %3d: %3u strikes in 8 s, a cycle %.1f ms\n", D[k], n, n > 1 ? (last - first) * 1000.0 * CTL / FS / (n - 1) : 0);
        check("loop: it repeats while the key is held", n > 1);
        trk_note_off(&trk[0], 45);
        for (i = 0; i < 20u * FS / CTL && trk[0].v[0].active; i++) track_render(&trk[0], b, CTL);
        check("loop: it ends after the key", !trk[0].v[0].active);
    }
    /* ENV SYNC: DEC as a note value, 120 BPM: 1/8 = 250 ms */
    fresh(); song.g[G_BPM] = 120;
    snd(&trk[0], e, 0, 0, 0, 20);
    trk[0].p[P_E0] = PM_BLOOP; trk[0].p[P_ESYNC] = 1;
    for (k = 0; k < 128u; k++) if (ESYNC_UNITS[esync_idx(k)] == 48u) { trk[0].p[P_DEC] = k; break; }
    trk_note_on(&trk[0], 45, 110);
    for (n = first = last = was = i = 0; i < 8u * FS / CTL; i++) {
        int32_t o[2 * CTL]; mix_block(o, CTL);
        st = trk[0].v[0].stage;
        if (st == 1u && was != 1u) { last = i; if (!n++) first = i; }
        was = st;
    }
    printf("bbd: loop: ENV SYNC, DEC 1/8 at 120 BPM: a cycle %.2f ms\n", n > 1 ? (last - first) * 1000.0 * CTL / FS / (n - 1) : 0);
#endif
}
/* the line's interval: power of the osc's harmonics; and FDBK by ->SHP: the biggest step between samples while it crosses the centre */
static void move_test(void)
{
    int32_t b[CTL], prev = 0;
    uint32_t i, k, v;
#if BBD_LINE
    for (v = 0; v < 9u; v++) {
        int16_t e[7] = {85, 0, 127, 118, 110, 0, 0}; double h[9], rms = 0;
        e[5] = (int16_t)(v * 128 / 9 + 7); line_raw = 1;
        fresh(); snd(&trk[0], e, 0, 127, 127, 20); trk_note_on(&trk[0], 45, 110);
        for (i = 0; i < FS / CTL; i++) track_render(&trk[0], b, CTL);
        for (k = 0; k < 9u; k++) h[k] = 0;
        { static double c[9], s[9]; memset(c, 0, sizeof c); memset(s, 0, sizeof s);
          for (i = 0; i < FS / CTL; i++) { track_render(&trk[0], b, CTL);
            for (uint32_t j = 0; j < CTL; j++) { double t = (double)(i * CTL + j) / FS; rms += (double)b[j] * b[j];
              for (k = 0; k < 8u; k++) { double a = 2 * M_PI * 110 * (k + 1) * t; c[k] += b[j] * cos(a); s[k] += b[j] * sin(a); } } }
          for (k = 0; k < 8u; k++) h[k] = 20 * log10(2 * hypot(c[k], s[k]) / FS / VOICE_FS + 1e-9); }
        printf("bbd: LINE %-4s rms %5.1f dB  harmonics 1..8:", N_BBD_LINE[v], 10 * log10(rms / FS) - 20 * log10(VOICE_FS));
        for (k = 0; k < 8u; k++) printf(" %4.0f", h[k]);
        printf("\n");
    }
    line_raw = 0;
#endif
#if BBD_SHPFB
    for (v = 0; v < 2u; v++) {
        static const int16_t e[7] = {0, 0, 127, 64, 127, 127, 0}; int32_t big = 0, pk = 0, fmin = 9999, fmax = -9999;
        fresh(); snd(&trk[0], e, 0, 127, 127, 20);
        trk[0].p[P_LRATE] = 60; trk[0].p[P_LD_SHP] = v ? 63 : 0;
        trk_note_on(&trk[0], 45, 110);
        for (i = 0; i < 6u * FS / CTL; i++) { int32_t o[2 * CTL]; mix_block(o, CTL);
            if (i > FS / CTL) { int32_t f = trk[0].v[0].active ? phys_slot_of(&trk[0], &trk[0].v[0])->u.b.fb >> 20 : 0; if (f < fmin) fmin = f; if (f > fmax) fmax = f; }
            for (k = 0; k < CTL; k++) { if (i > FS / CTL) { if (abs(o[2 * k] - prev) > big) big = abs(o[2 * k] - prev); if (abs(o[2 * k]) > pk) pk = abs(o[2 * k]); } prev = o[2 * k]; } }
        printf("bbd: sine A2, FDBK centre, LFO ->SHP %s: largest step between samples %d, peak %d, feedback %.2f .. %.2f\n", v ? "full" : "off ", big, pk, fmin / 1024.0, fmax / 1024.0);
    }
#endif
}

/* ---------------------------------------------------------------- cost --- */
static uint64_t instr_now(void)
{
#ifdef __APPLE__
    struct rusage_info_v4 ri;
    if (!proc_pid_rusage(getpid(), RUSAGE_INFO_V4, (rusage_info_t *)&ri)) return ri.ri_instructions;
#endif
    return 0;
}
static double voices(uint32_t pi, uint32_t notes, int sus)
{
    int32_t b[CTL];
    uint32_t i, nb = FS / CTL;
    uint64_t a;
    fresh();
    host_preset(&trk[0], ENGI_PHYS, pi);
    if (sus) { trk[0].p[P_SUS] = 127; }
    trk[0].p[P_VOICE] = V_POLY;
    for (i = 0; i < notes; i++) trk_note_on(&trk[0], 48 + 4 * i, 100);
    for (i = 0; i < 32u; i++) track_render(&trk[0], b, CTL);
    a = instr_now();
    for (i = 0; i < nb; i++) track_render(&trk[0], b, CTL);
    return (double)(instr_now() - a) / (nb * CTL);
}
static void cost(void)
{
    uint32_t pi;
    if (!instr_now()) { printf("bbd: cost: no instruction counter; NOT RUN\n"); return; }
    printf("bbd: cost, host instructions per sample and voice (3 held; BBD also with a steady exciter):\n");
    for (pi = 0; pi < ENG_PHYS.npresets; pi++) {
        double z = voices(pi, 0, 0);
        printf("bbd:   %-14s %5.0f", ENG_PHYS.presets[pi].name, (voices(pi, 3, 0) - z) / 3);
        if (pi >= PRE0) printf("   steady %5.0f", (voices(pi, 3, 1) - z) / 3);
        printf("\n");
    }
}

/* --------------------------------------------------------------- demos --- */
typedef struct { float at, len; uint8_t tr, note, vel; } ev_t;       /* beats */
typedef struct { uint8_t tr; int16_t id; float t0, t1; int16_t a, b; } au_t;   /* a knob from a to b, beats */
static void play(const char *dir, const char *name, double bpm, double beats, const ev_t *e, uint32_t ne, const au_t *u, uint32_t nu)
{
    char path[512];
    int32_t o[2 * CTL];
    uint32_t i, k, frames = 0, tot = (uint32_t)(beats * 60 / bpm * FS) / CTL;
    double pb = -1;
    FILE *w;
    snprintf(path, sizeof path, "%s/%s.wav", dir, name);
    if (!(w = fopen(path, "wb"))) return;
    wav_hdr(w, 0);
    for (i = 0; i < tot; i++) {
        double b = (double)i * CTL / FS * bpm / 60;
        for (k = 0; k < ne; k++) if (e[k].at + e[k].len > pb && e[k].at + e[k].len <= b) trk_note_off(&trk[e[k].tr], e[k].note);
        for (k = 0; k < nu; k++) if (b >= u[k].t0 && b <= u[k].t1)
            trk[u[k].tr].p[u[k].id] = (int16_t)lrint(u[k].a + (u[k].b - u[k].a) * (b - u[k].t0) / (u[k].t1 - u[k].t0));
        for (k = 0; k < ne; k++) if (e[k].at > pb && e[k].at <= b) trk_note_on(&trk[e[k].tr], e[k].note, e[k].vel);
        pb = b;
        mix_block(o, CTL);
        for (k = 0; k < CTL; k++) wav_put(w, o[2 * k], o[2 * k + 1]);
        frames += CTL;
    }
    fseek(w, 0, SEEK_SET); wav_hdr(w, frames); fclose(w);
}
#define N(x) x, NELEM(x)
static void pre(uint32_t tr, uint32_t pi, int fxon)
{
    host_preset(&trk[tr], ENGI_PHYS, pi);
    if (!fxon) trk[tr].p[P_CHOR] = trk[tr].p[P_DLY] = trk[tr].p[P_REV] = 0;
}
static void demos(const char *d)
{
    static const ev_t pluck[] = {{0,.5,0,57,110},{.5,.5,0,64,80},{1,.5,0,69,95},{1.5,.5,0,72,100},{2,.5,0,71,80},{2.5,.5,0,64,70},
        {3,1,0,60,100},{4,.5,0,53,110},{4.5,.5,0,60,80},{5,.5,0,65,95},{5.5,.5,0,69,100},{6,.5,0,67,80},{6.5,.5,0,60,70},{7,1,0,55,100},
        {8,.2,0,45,120},{8,.2,0,57,100},{8,.2,0,64,100}};
    static const ev_t line[] = {{0,1.8,0,60,90},{2,.9,0,63,90},{3,.9,0,67,100},{4,2.8,0,65,100},{7,.9,0,62,80},{8,3.5,0,60,95}};
    static const ev_t low[] = {{0,1.9,0,38,90},{2,1.9,0,45,100},{4,1.9,0,41,90},{6,1.9,0,48,100},{8,3.5,0,38,110}};
    static const ev_t bass[] = {{0,.4,0,33,120},{.75,.2,0,33,80},{1.5,.4,0,45,110},{2,.4,0,36,110},{2.75,.2,0,36,80},{3.25,.4,0,43,120},
        {4,.4,0,33,120},{4.75,.2,0,33,80},{5.5,.4,0,45,110},{6,.4,0,31,120},{6.75,.2,0,31,80},{7.25,.4,0,40,110},
        {8,.4,0,33,120},{8.75,.2,0,33,80},{9.5,.4,0,45,127},{10,.4,0,36,110},{10.75,.2,0,36,80},{11.25,.4,0,28,120}};
    static const ev_t tine[] = {{0,.3,0,72,110},{.75,.3,0,79,90},{1.5,.3,0,75,100},{2,.3,0,84,80},{3,.3,0,67,120},{4,.3,0,72,110},
        {4.75,.3,0,80,90},{5.5,.3,0,77,100},{6,.3,0,87,80},{7,.3,0,60,127},{8,.3,0,48,127},{8,.3,0,67,100}};
    static const ev_t pad[] = {{0,5.5,0,50,90},{0,5.5,0,57,90},{0,5.5,0,65,90},{6,5.5,0,46,90},{6,5.5,0,58,90},{6,5.5,0,62,90}};
    static const ev_t held[] = {{0,16,0,45,110}};
    static const au_t fb[] = {{0,FDBK_,0,16,0,127}};
    static const ev_t rep[] = {{0,.5,0,45,110},{1,.5,0,52,110},{2,.5,0,57,110},{3,.5,0,60,110},{4,.5,0,45,110},{5,.5,0,52,110},{6,.5,0,57,110},{7,.5,0,60,110},
        {8,.5,0,45,110},{9,.5,0,52,110},{10,.5,0,57,110},{11,.5,0,60,110},{12,.5,0,45,110},{13,.5,0,52,110},{14,.5,0,57,110},{15,.5,0,60,110}};
    static const au_t gr[] = {{0,GRIT_,0,14,0,127}};
    static const ev_t song_[] = {
        {0,7.5,0,50,80},{0,7.5,0,57,80},{0,7.5,0,65,80},{8,7.5,0,46,80},{8,7.5,0,58,80},{8,7.5,0,62,80},{16,7.5,0,50,80},{16,7.5,0,57,80},{16,7.5,0,65,80},
        {0,.4,1,38,115},{1.5,.3,1,38,90},{3,.4,1,45,100},{4,.4,1,38,115},{5.5,.3,1,41,90},{7,.4,1,36,100},
        {8,.4,1,34,115},{9.5,.3,1,34,90},{11,.4,1,41,100},{12,.4,1,34,115},{13.5,.3,1,36,90},{15,.4,1,33,100},{16,.4,1,38,120},{19,.4,1,38,90},{20,.4,1,38,110},
        {2,.3,2,74,90},{2.75,.3,2,81,70},{3.5,.3,2,77,80},{6,.3,2,76,90},{6.75,.3,2,69,70},{10,.3,2,74,95},{10.75,.3,2,82,70},{11.5,.3,2,77,80},{14,.3,2,72,90},{14.75,.3,2,70,70},
        {16,.3,2,69,100},{18,.3,2,74,90},{18.75,.3,2,81,70},{20,.3,2,86,70}};
    fresh(); pre(0, 9, 0);  play(d, "01_BUCKET_STRING", 96, 18, N(pluck), 0, 0);
    fresh(); pre(0, 2, 0);  play(d, "01b_VERGLEICH_heutiges_PHYS_PLUCK", 96, 18, N(pluck), 0, 0);
    fresh(); pre(0, 10, 0); play(d, "02_HOLLOW_PIPE", 84, 14, N(line), 0, 0);
    fresh(); pre(0, 11, 0); play(d, "03_BOWED_SAW", 84, 24, N(low), 0, 0);
    fresh(); pre(0, 12, 0); play(d, "04_BUCKET_BASS", 104, 18, N(bass), 0, 0);
    fresh(); pre(0, 13, 0); play(d, "05_BROKEN_TINE", 92, 13, N(tine), 0, 0);
    fresh(); pre(0, 14, 0);
    trk[0].p[P_LRATE] = 30; trk[0].p[P_LD_SHP] = 2;                /* the line drifts against the oscillator */
    play(d, "06_CLOCK_PAD", 60, 16, N(pad), 0, 0);
    { static const int16_t e[7] = {85, 64, 90, 0, 80, 127, 10}; fresh(); snd(&trk[0], e, 20, 127, 127, 60); }
    play(d, "07_REGLERFAHRT_FDBK_minus_bis_plus", 60, 24, N(held), N(fb));
    { static const int16_t e[7] = {85, 127, 100, 120, 90, 127, 0}; fresh(); snd(&trk[0], e, 0, 18, 0, 20); }
    play(d, "08_REGLERFAHRT_GRIT_0_bis_100", 120, 24, N(rep), N(gr));
    fresh(); song.g[G_BPM] = 88; pre(0, 14, 1); pre(1, 12, 1); pre(2, 13, 1);
    trk[0].p[P_LRATE] = 30; trk[0].p[P_LD_SHP] = 2; trk[0].p[P_LEVEL] = 84; trk[2].p[P_LEVEL] = 80; trk[2].p[P_PAN] = 25;
    play(d, "09_KLANGBEISPIEL_3_TRACKS_mit_FX", 88, 26, N(song_), 0, 0);
    printf("bbd: demos in %s\n", d);
}
/* LINE, FDBK by ->SHP, the loop (CARAVEL_PHYS_BBD=15) */
static void demos2(const char *d)
{
#if BBD_LINE && BBD_SHPFB && BBD_LOOP
    static const ev_t nine[] = {{0,1.8,0,45,110},{2,1.8,0,45,110},{4,1.8,0,45,110},{6,1.8,0,45,110},{8,1.8,0,45,110},{10,1.8,0,45,110},{12,1.8,0,45,110},{14,1.8,0,45,110},{16,1.8,0,45,110}};
    static const au_t ln[] = {{0,MIX_,0,18,2,125}};
    static const ev_t reed[] = {{0,1.8,0,48,100},{2,.9,0,55,90},{3,.9,0,58,100},{4,2.8,0,53,100},{7,.9,0,50,80},{8,3.5,0,48,110}};
    static const ev_t chord[] = {{0,7.5,0,50,100},{1,6.5,0,57,100},{2,5.5,0,65,100},{8,7.5,0,46,100},{9,6.5,0,58,100},{10,5.5,0,62,100}};
    static const ev_t lp[] = {{0,3.8,0,45,110},{4,3.8,0,52,110},{8,3.8,0,50,110},{12,3.8,0,57,110}};
    static const au_t dc[] = {{0,P_DEC,0,16,74,40}};
    fresh(); line_raw = 1;
    { static const int16_t e[7] = {85, 20, 100, 114, 84, 64, 0}; snd(&trk[0], e, 20, 127, 127, 30); }
    play(d, "10_LINE_neun_Stufen_minus19_bis_plus19", 60, 20, N(nine), N(ln));
    fresh(); pre(0, 15, 0); play(d, "11_LINE_FIFTH_REED", 84, 14, N(reed), 0, 0);
    fresh(); { static const int16_t e[7] = {85, 40, 90, 64, 80, 64, 0}; snd(&trk[0], e, 70, 92, 60, 70); } trk[0].p[P_ED_SHP] = 60;
    play(d, "12_FDBK_per_ENV_jede_Stimme_einzeln", 72, 18, N(chord), 0, 0);
    fresh(); { static const int16_t e[7] = {85, 40, 90, 64, 80, 64, 0}; snd(&trk[0], e, 40, 127, 127, 60); } trk[0].p[P_LRATE] = 42; trk[0].p[P_LD_SHP] = 60;
    play(d, "13_FDBK_per_LFO_durch_die_Mitte", 72, 18, N(chord), 0, 0);
    fresh(); pre(0, 16, 0); play(d, "14_LOOP_BUCKET_LOOP", 100, 17, N(lp), 0, 0);
    fresh(); pre(0, 16, 0); play(d, "15_LOOP_DEC_von_langsam_bis_schnell", 100, 18, N(lp), N(dc));
    line_raw = 0;
#endif
}
int main(int argc, char **argv)
{
    const char *m = argc > 1 ? argv[1] : "tune";
    if (!strcmp(m, "tune")) tune();
    if (!strcmp(m, "cost")) cost();
    if (!strcmp(m, "more")) { loop_test(); move_test(); }
    if (!strcmp(m, "safety")) safety(argc > 2 ? (uint32_t)atoi(argv[2]) : 0u, argc > 3 ? (uint32_t)atoi(argv[3]) : 1u);
    if (!strcmp(m, "demos") && argc > 2) { demos(argv[2]); demos2(argv[2]); }
    printf("bbd: %s: %s\n", m, bad ? "FAIL" : "ok");
    return bad != 0;
}
