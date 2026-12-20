/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Leo Kuroshita (@kurogedelic), Hügelton Instruments */
/* PHYS: physical models. The DSP is ported to fixed point from DaisySP (Electrosmith, Emilie Gillet;
 * MIT: phys_dsp.c) and Rings' sympathetic strings (Emilie Gillet; MIT: phys_symp.c); this file is the
 * Felucca engine around them.
 *
 * MODEL picks one of six (the values are stored: new ones are appended):
 *   MODAL   a bank of 12 band-pass modes (bells, bars, plates): STRC stretches the partials
 *           (below 0.25 compressed, 0.25..0.3 harmonic, above more and more inharmonic), BRIT
 *           keeps the high modes ringing and opens the strike, DAMP the decay (127 rings on),
 *           POS the strike position (the mode amplitudes follow cos(2 pi pos i), 0..1/4).
 *           Struck by an impulse into a low-pass; with BOW > 0 sustained by random hits (bowed /
 *           blown) at that level instead
 *   STRNG   an extended Karplus-Strong string, plucked by a noise burst one period long: STRC
 *           below ~0.25 a curved bridge (buzzy, sitar-like), above it dispersion (stiff, piano-
 *           like), BRIT the burst's tone and the loop filter, DAMP the decay, POS the pluck
 *           position (a comb on the burst, 0 = none); BOW > 0 again sustains it by random hits
 *   MEMB    a struck drum head: the modal bank with the modes of a circular membrane. HARM blends an
 *           ideal head (inharmonic: toms, timpani) into a loaded one (harmonic overtones: a tabla-like
 *           hand drum), POS goes from the centre (round, only the circular modes) to the rim, BEND
 *           drops the pitch after the strike (up to 12 semitones); BRIT, DAMP as MODAL
 *   SYMP    the plucked string with three sympathetic strings that ring along (a sitar's, a
 *           harp's): CHRD tunes them (OCT 5TH 4TH MAJ MIN SUS 7TH above the note, ROOT: the track's
 *           scale root, its fifth and octave around C3), SYMP how much they take from the string, BUZZ
 *           the curved bridge; BRIT, DAMP as STRNG
 *   BBD     a tuned bucket-brigade delay with feedback, driven by an oscillator and noise (phys_bbd.c, since 2.5.0)
 *   B.LOOP  the same, its ADSR repeating while the key is held
 * ACC is the accent at full velocity (brighter, longer, louder strike; velocity scales it), EXC
 * mixes the exciter itself into the output (the mallet / pick). The track's ENV / LFO -> FLT move BRIT.
 *
 * MODEL 4 was DRUM before 1.0: the kit is its own engine now (eng_drum.c); projects and user presets
 * that saved it loaded as that engine up to 2.3 (core.h drum_from_phys); since 2.5.0 the value is BBD's.
 *
 * DUST (resonant particles, value 2 before 1.0) was dropped: MODEL 2 is MEMB now. Projects and
 * user presets saved before say so (project.c, upreset.c) and load DUST as MODAL bowed, its nearest
 * kin (random hits into resonators): phys_legacy.
 *
 * Polyphony 3 per part (engine_t.poly): each part's voices 0..2 own a state slot in the part's engine
 * memory (engines.c eng_mem; phys_slot_of: SYMP's, the largest: the string's 512 + 128 sample lines, Q20, and three
 * 256-sample sympathetic lines, 16-bit), 12 slots in all. Voice amplitude: the track's ADSR as for every
 * engine; the presets hold SUS at 127 so the model's own decay is heard and REL damps it after the key.
 * Cost (host, 8 notes asked = 3 voices): see the README and cpu_baseline.txt. */
#include "phys_dsp.c"
#include "phys_symp.c"
#if CARAVEL_PHYS_BBD                                  /* MODEL 4, BBD, and 5, B.LOOP (core.h) */
#include "phys_bbd.c"
#endif

#if CARAVEL_PHYS_BBD
enum { PM_MODAL, PM_STRING, PM_MEMB, PM_SYMP, PM_BBD, PM_BLOOP, PM_COUNT = PM_BLOOP + BBD_LOOP };
#else
enum { PM_MODAL, PM_STRING, PM_MEMB, PM_SYMP, PM_COUNT };
#endif
#define PHYS_POLY 3
/* output: model 1.0 -> this (VOICE_FS scale), then a soft knee; per model (a strike of all the modes in
 * phase peaks high but is short) */
static const int32_t PHYS_GAIN[PM_COUNT] = {28000, 12000, 90000, 12000,
#if CARAVEL_PHYS_BBD
    22000,
#if BBD_LOOP
    22000,
#endif
#endif
};

#ifdef PHYS_NO_CACHE
#define PHYS_CACHE_OFF 1                                 /* (tests/phys_cache_equal.c: the reference) */
#else
#define PHYS_CACHE_OFF 0
#endif
typedef struct {
    uint8_t model;               /* PM_* the state belongs to */
    union {
        px_modal_t m;            /* MODAL, MEMB */
        px_string_t s;
        px_symp_t y;
#if CARAVEL_PHYS_BBD
        px_bbd_t b;
#endif
    } u;
} phys_slot_t;

ENG_MEM_FITS("PHYS", sizeof(phys_slot_t) * PHYS_POLY);   /* (it sets ENG_MEM_PART) */

static const char *const N_PHYS_MODEL[] = {"MODAL", "STRNG", "MEMB", "SYMP",
#if CARAVEL_PHYS_BBD
    "BBD",
#if BBD_LOOP
    "B.LOOP",
#endif
#endif
};
static const char *const N_PHYS_CHORD[] = {"OCT", "5TH", "4TH", "MAJ", "MIN", "SUS", "7TH", "ROOT", 0};
/* per model: STRC .. EXC under their own names (phys_desc; range and default as edit[], 0 = edit[]) */
static const param_desc_t PHYS_D_HARM = {"HARM", F_PCT, 0, 127, 64, 0, 0};
static const param_desc_t PHYS_D_BEND = {"BEND", F_PCT, 0, 127, 0, 0, 0};
static const param_desc_t PHYS_D_CHRD = {"CHRD", F_INT, 0, 127, 64, N_PHYS_CHORD, 0};
static const param_desc_t PHYS_D_SYMP = {"SYMP", F_PCT, 0, 127, 20, 0, 0};
static const param_desc_t PHYS_D_BUZZ = {"BUZZ", F_PCT, 0, 127, 0, 0, 0};
#if CARAVEL_PHYS_BBD
static const param_desc_t PHYS_D_WAVE = {"WAVE", F_PCT, 0, 127, 64, 0, 0};
static const param_desc_t PHYS_D_NOISE = {"NOISE", F_PCT, 0, 127, 80, 0, 0};
static const param_desc_t PHYS_D_TONE = {"TONE", F_PCT, 0, 127, 80, 0, 0};
static const param_desc_t PHYS_D_FDBK = {"FDBK", F_PCT, 0, 127, 20, 0, 0};
static const param_desc_t PHYS_D_BDMP = {"DAMP", F_PCT, 0, 127, 90, 0, 0};
#if BBD_LINE
static const char *const N_BBD_LINE[] = {"-19", "-12", "-7", "-5", "0", "+5", "+7", "+12", "+19", 0};   /* (BBD_RATIO) */
static const param_desc_t PHYS_D_BMIX = {"LINE", F_INT, 0, 127, 0, N_BBD_LINE, 0};
#else
static const param_desc_t PHYS_D_BMIX = {"MIX", F_PCT, 0, 127, 0, 0, 0};
#endif
static const param_desc_t PHYS_D_GRIT = {"GRIT", F_PCT, 0, 127, 0, 0, 0};
#endif
static const param_desc_t *const PHYS_DESC[PM_COUNT][8] = {
    [PM_MEMB] = {0, &PHYS_D_HARM, 0, 0, 0, 0, &PHYS_D_BEND, 0},
    [PM_SYMP] = {0, &PHYS_D_CHRD, 0, 0, &PHYS_D_SYMP, 0, &PHYS_D_BUZZ, 0},
#if CARAVEL_PHYS_BBD
    [PM_BBD] = {0, &PHYS_D_WAVE, &PHYS_D_NOISE, &PHYS_D_TONE, &PHYS_D_FDBK, &PHYS_D_BDMP, &PHYS_D_BMIX, &PHYS_D_GRIT},
#if BBD_LOOP
    [PM_BLOOP] = {0, &PHYS_D_WAVE, &PHYS_D_NOISE, &PHYS_D_TONE, &PHYS_D_FDBK, &PHYS_D_BDMP, &PHYS_D_BMIX, &PHYS_D_GRIT},
#endif
#endif
};

static const param_desc_t *phys_desc(const track_t *t, uint32_t k)
{
    return k < 8u ? PHYS_DESC[(uint32_t)t->p[P_E0] % PM_COUNT][k] : 0;
}

/* SYMP: the sympathetic strings above the note, cents (CHRD's names) */
static const int16_t PHYS_CHORDS[7][PX_NSYMP] = {
    {-1200, 1200, 2400}, {700, 1200, 1900}, {500, 1200, 1700}, {400, 700, 1200},
    {300, 700, 1200}, {200, 700, 1400}, {400, 700, 1000},
};
static const int8_t PHYS_DETUNE[PX_NSYMP] = {1, -1, 0};   /* 1/16 semitone (6 cents): the strings beat a little */

/* a project or user preset saved before 1.0 (MODEL 2 was DUST): its E values as today's */
static void phys_legacy(int16_t *e)
{
    if (e[0] == 2) {                                     /* DUST -> MODAL bowed (random hits into resonators) */
        e[0] = PM_MODAL;
        e[6] = 64;
    }
}

static phys_slot_t *phys_slot_of(track_t *t, voice_t *v)
{
    uint32_t i;
    if (t < &trk[0] || t >= &trk[NPART])
        return 0;
    i = (uint32_t)(v - t->v);
    return i < PHYS_POLY ? (phys_slot_t *)ENG_MEM(t - trk) + i : 0;
}

/* a clean state for model md */
#if FELUCCA_CPU2
_Static_assert(NTRK == 4, "phys_nz: a seed per part");
static int32_t phys_nz[NTRK] = {0x6A09E667, 0x6A09E667, 0x6A09E667, 0x6A09E667};   /* phys_render's reset seeds */
#define PHYS_RSEED(t) noise32(&phys_nz[(uint32_t)((t) - trk) % NTRK])   /* the part's own (not rng(), shared) */
#else
#define PHYS_RSEED(t) rng()                             /* (one core: as up to 1.6) */
#endif
static void phys_reset(phys_slot_t *S, uint32_t md, uint32_t seed)
{
    uint32_t i, *w = (uint32_t *)&S->u;
    for (i = 0; i < sizeof S->u / 4u; i++)
        w[i] = 0;
    S->model = (uint8_t)md;
    seed |= 1u;
    switch (md) {
    case PM_STRING:
    case PM_SYMP:                                        /* (the main string is the union's px_string_t) */
        S->u.s.rng = seed;
        S->u.s.src = 1u << 30;
        break;
#if CARAVEL_PHYS_BBD
    case PM_BBD:
    case PM_BLOOP:
        S->u.b.rng = (int32_t)seed;
        break;
#endif
    default:
        S->u.m.rng = seed;
        break;
    }
}

static void phys_note_on(track_t *t, voice_t *v)
{
    phys_slot_t *S = phys_slot_of(t, v);
    uint32_t md = (uint32_t)t->p[P_E0] % PM_COUNT;
    if (!S)
        return;
    if ((!v->env && !v->env_out) || S->model != md)     /* a fresh voice (not a retrigger): from rest */
        phys_reset(S, md, rng());
    switch (md) {
    case PM_MODAL:
    case PM_MEMB:
        S->u.m.trig = 1;                                 /* a retrigger strikes the ringing body again */
        break;
#if CARAVEL_PHYS_BBD
    case PM_BBD:                                         /* the ADSR strikes it */
    case PM_BLOOP:
        S->u.b.quiet = 0;
        break;
#endif
    default:                                             /* STRNG, SYMP */
        S->u.s.trig = 1;
        break;
    }
}

/* SYMP: the sympathetic strings' pitches (cycles Q32) by CHRD: a chord above the note, or ROOT */
static __attribute__((noinline)) void phys_symp_pitches(const track_t *t, const vmod_t *m, uint32_t *f)
{
    uint32_t c = (uint32_t)t->p[P_E1] >> 4, k;          /* 0..7 */
    for (k = 0; k < PX_NSYMP; k++) {
        int32_t p16 = PHYS_DETUNE[k];
        p16 += c < 7u ? m->pitch16 + ((PHYS_CHORDS[c][k] * 41) >> 8)   /* cents -> 1/16 semitones (0.16) */
                      : (48 + t->p[P_ROOT] + (k == 1u ? 7 : k == 2u ? 12 : 0)) * 16;
        f[k] = pitch_inc(clamp(p16, 0, 2047));
    }
}

#if CARAVEL_PHYS_BBD
/* voice.c, once a block: 1 = the part plays BBD */
static int phys_is_bbd(const track_t *t) { return t->engine == ENGI_PHYS && (uint32_t)t->p[P_E0] % PM_COUNT >= PM_BBD; }
/* after env_tick (st0: the stage before it): the ADSR goes to the exciter, with the velocity; a voice whose release
 * has ended rings on until its line is silent. Returns the voice's amplitude (Q15) */
static int32_t phys_bbd_env(track_t *t, voice_t *v, int32_t env, uint32_t st0)
{
    phys_slot_t *S = phys_slot_of(t, v);
    if (!S || st0 == 4u)                                 /* given up: this block fades it */
        return 0;
    if (S->model < PM_BBD)
        return 32767;                                    /* (phys_render resets it) */
    S->u.b.ex1 = mulq15(env, v->vel * 258);
#if BBD_LOOP
    if (S->model == PM_BLOOP && v->stage == 2u) {        /* held: DEC is 1 % from SUS (ENV SYNC's DEC is that time): again */
        int32_t sus = (int32_t)t->p[P_SUS] << 17;
        if (v->env - sus <= ((1 << 24) - sus) / 100)
            v->stage = 1;
    }
#endif
    if (!v->active && st0 == 3u && S->u.b.quiet < PX_BEND) {
        v->active = 1;
        v->stage = 3;
        v->env = (1 << 12) - 1;
    }
    return 32767;
}
#endif

#if CARAVEL_PHYS_BBD
/* the end of phys_render for BBD, without calls per sample: no exciter (E7 is GRIT), the voice's gain as one ramp */
static __attribute__((noinline)) void phys_bbd_out(const int32_t *y, int32_t *out, const vmod_t *m, uint32_t n)
{
    int32_t am = m->amp0 * (VOICE_FS * 2), dam = (m->amp1 - m->amp0) * (VOICE_FS * 2 / CTL);
    const int32_t g = PHYS_GAIN[PM_BBD];
    uint32_t i;
    for (i = 0; i < n; i++, am += dam) {
        int32_t s = px_mi(y[i], g, 20);
        if (s > 24000 || s < -24000)
            s = soft_knee(s, 24000);
        out[i] += px_mi(s, am, 30);
    }
}
#endif

static void phys_render(track_t *t, voice_t *v, int32_t *out, uint32_t n, const vmod_t *m)
{
    const int16_t *p = t->p;
    phys_slot_t *S = phys_slot_of(t, v);
    uint32_t md = (uint32_t)p[P_E0] % PM_COUNT, i, f0 = m->inc;
    int32_t y[CTL], ax[CTL];
    int32_t strc = p[P_E1] * 516, brit = clamp(p[P_E2] * 516 + m->cutoff * 2, 0, 65536);   /* Q16 0..1 */
    int32_t damp = p[P_E3] * 516, pos = p[P_E4], exc = p[P_E7] * 258;   /* exc Q15 */
    int32_t bow = p[P_E6] * 206;                         /* BOW: Dust at up to 0.4 (DaisySP's sustain: 1) */
    int32_t acc = clamp(p[P_E5] * v->vel * 4, 0, 65536);   /* ACC at full velocity, Q16 */
    int32_t g = PHYS_GAIN[md];
    if (!S)
        return;
    if (n > CTL)
        n = CTL;
    if (S->model != md)                                  /* MODEL changed under a sounding note */
        phys_reset(S, md, PHYS_RSEED(t));
    switch (md) {
    case PM_MODAL: {
        px_modal_blk_t B;
        const px_modal_blk_t *Bp = &B;
        const uint32_t key[PX_CK] = {PM_MODAL, f0, (uint32_t)strc, (uint32_t)brit, (uint32_t)damp, (uint32_t)acc,
                                     (uint32_t)(pos * 129), (uint32_t)bow};
        if (!PHYS_CACHE_OFF && S->u.m.cok && !S->u.m.trig && px_ck_same(key, S->u.m.ck)) {   /* same arguments: same coefficients */
            px_modal_keep(&S->u.m.cb, &S->u.m);
            Bp = &S->u.m.cb;
        } else {
            px_modal_block(&B, &S->u.m, f0, strc, brit, damp, acc, pos * 129, bow);   /* pos 0..1/4 */
            S->u.m.cb = B;
            S->u.m.cb.strike = 0;                        /* (a strike belongs to the block that had the trigger) */
            px_ck_set(S->u.m.ck, key);
            S->u.m.cok = 1;
        }
        px_modal_run(Bp, &S->u.m, y, ax, n);
        break;
    }
    case PM_MEMB: {
        px_modal_blk_t B;
        const px_modal_blk_t *Bp = &B;
        const uint32_t key[PX_CK] = {PM_MEMB, f0, (uint32_t)strc, (uint32_t)brit, (uint32_t)damp, (uint32_t)acc,
                                     (uint32_t)(pos * 516), (uint32_t)(p[P_E6] * 6192)};
        const int settled = !S->u.m.benv;                /* a bend still falling changes the pitch every block */
        if (!PHYS_CACHE_OFF && settled && S->u.m.cok && !S->u.m.trig && px_ck_same(key, S->u.m.ck)) {
            px_modal_keep(&S->u.m.cb, &S->u.m);
            Bp = &S->u.m.cb;
        } else {
            px_memb_block(&B, &S->u.m, f0, strc, brit, damp, acc, pos * 516, p[P_E6] * 6192);   /* BEND 0..12 st */
            S->u.m.cb = B;
            S->u.m.cb.strike = 0;
            px_ck_set(S->u.m.ck, key);
            S->u.m.cok = (uint8_t)(settled && !S->u.m.benv);
        }
        px_modal_run(Bp, &S->u.m, y, ax, n);
        break;
    }
    case PM_STRING: {
        px_string_blk_t B;
        px_string_block(&B, &S->u.s, f0, strc, brit, damp, acc, bow, pos * 516);   /* 0..1/2 period */
        px_string_excite(&B, &S->u.s, ax, n);
        px_string_run(&B, &S->u.s, ax, y, n);
        break;
    }
#if CARAVEL_PHYS_BBD
    case PM_BBD:
    case PM_BLOOP: {
        px_bbd_block(&S->u.b, f0, p[P_E3], m->cutoff, m->shape - (64 << 8), p[P_E4], p[P_E5], p[P_E6], p[P_E7], n);
        px_bbd_run(&S->u.b, &v->ph[0], f0, p[P_E1], p[P_E2], y, n);
        phys_bbd_out(y, out, m, n);
        return;
    }
#endif
    default: {                                           /* SYMP */
        px_string_blk_t B;
        uint32_t f[PX_NSYMP];
        phys_symp_pitches(t, m, f);
        px_string_block(&B, &S->u.y.s, f0, 16384 - p[P_E6] * 129, brit, damp, acc, 0, 0);   /* BUZZ: STRC 0.25 .. 0 */
        px_string_excite(&B, &S->u.y.s, ax, n);
        px_string_run(&B, &S->u.y.s, ax, y, n);
        px_symp_block(&S->u.y, f, brit, damp, pos * 516);
        px_symp_run(&S->u.y, y, y, n);
        break;
    }
    }
    for (i = 0; i < n; i++) {
        int32_t s = px_mi(y[i] + (exc ? px_mi(ax[i], exc, 15) : 0), g, 20), a = s < 0 ? -s : s;   /* (EXC 0: no exciter) */
        if (a > 24000) {                                 /* soft knee: only peaks saturate */
            a = 24000 + (softclip(clamp(a - 24000, 0, 1 << 20) * 2) >> 1);
            s = s < 0 ? -a : a;
        }
        out[i] += voice_amp(s, m, i) * 2;
    }
}

/* MODAL partials by STRC: 34 harmonic, 70 1 : 2.83 : 5.48 : 8.90 (a free bar, a chime: 1 : 2.76 : 5.40 : 8.93),
 * 98 1 : 3.57 : 7.65, 116 1 : 4.0 : 9.0 (a tuned bar: 1 : 4 : 10) */
static const preset_t PHYS_PRESETS[] = {
    /* name, {MODEL, STRC, BRIT, DAMP, POS, ACC, BOW, EXC}, {A D S R}, fenv, mono */
    {"BELL TREE", {PM_MODAL, 70, 100, 106, 12, 100, 0, 6}, {0, 100, 127, 96}, 0, 0, FX(0, 20, 30, 60), PAT(7)},
    {"MARIMBA", {PM_MODAL, 116, 38, 40, 24, 90, 0, 30}, {0, 90, 127, 52}, 0, 0, FX(0, 0, 15, 30), PAT(6)},
    {"PLUCK", {PM_STRING, 56, 72, 84, 40, 96, 0, 0}, {0, 100, 127, 58}, 0, 0, FX(0, 10, 30, 30), PAT(3)},
    {"BOWED METAL", {PM_MODAL, 98, 70, 112, 10, 80, 90, 0}, {60, 90, 127, 90}, 0, 0, FX(0, 40, 20, 70), PAT(5)},
    {"KALIMBA", {PM_MODAL, 34, 16, 56, 100, 90, 0, 48}, {0, 100, 127, 60}, 0, 0, FX(0, 10, 20, 40), PAT(7)},
    /* MEMB: {MODEL, HARM, BRIT, DAMP, POS, ACC, BEND, EXC} */
    {"HAND DRUM", {PM_MEMB, 112, 76, 56, 44, 100, 14, 24}, {0, 100, 127, 64}, 0, 0, FX(0, 0, 10, 30), PAT(6)},
    {"TOMS", {PM_MEMB, 0, 52, 40, 30, 100, 40, 30}, {0, 100, 127, 70}, 0, 0, FX(0, 0, 0, 40), PAT(2)},
    /* SYMP: {MODEL, CHRD, BRIT, DAMP, SYMP, ACC, BUZZ, EXC} */
    {"DRONE STRING", {PM_SYMP, 127, 80, 88, 64, 100, 92, 0}, {0, 100, 127, 90}, 0, 0, FX(0, 10, 20, 50), PAT(3)},
    {"HARP", {PM_SYMP, 8, 62, 74, 60, 90, 0, 0}, {0, 100, 127, 80}, 0, 0, FX(0, 20, 20, 60), PAT(3)},
#if CARAVEL_PHYS_BBD
    /* BBD: {MODEL, WAVE, NOISE, TONE, FDBK (64 = none), DAMP, MIX or LINE (64 = 0), GRIT} */
#define BM(x) (BBD_LINE ? 64 : (x))
    {"BUCKET STRING", {PM_BBD, 85, 127, 100, 122, 84, BM(127), 0}, {0, 18, 0, 20}, 0, 0, FX(0, 0, 20, 40), PAT(3)},
    {"HOLLOW PIPE", {PM_BBD, 127, 70, 74, 10, 60, BM(120), 0}, {62, 80, 100, 50}, 0, 0, FX(0, 0, 10, 50), PAT(3)},
    {"BOWED SAW", {PM_BBD, 85, 56, 84, 119, 70, BM(118), 12}, {66, 90, 110, 60}, 0, 0, FX(0, 0, 10, 50), PAT(3)},
    {"BUCKET BASS", {PM_BBD, 85, 20, 62, 112, 46, BM(110), 60}, {0, 52, 0, 30}, 24, 1, FX(0, 0, 0, 10), PAT(3)},
    {"BROKEN TINE", {PM_BBD, 0, 24, 108, 4, 100, BM(100), 84}, {0, 26, 0, 20}, 0, 0, FX(0, 0, 30, 40), PAT(7)},
    {"CLOCK PAD", {PM_BBD, 80, 30, 70, 112, 66, BM(96), 20}, {84, 90, 100, 80}, 0, 0, FX(0, 0, 10, 60), PAT(5)},
#if BBD_LINE
    {"FIFTH REED", {PM_BBD, 88, 12, 92, 114, 84, 92, 0}, {40, 80, 112, 40}, 0, 0, FX(0, 0, 10, 40), PAT(3)},
#endif
#if BBD_LOOP
    {"BUCKET LOOP", {PM_BLOOP, 85, 100, 96, 118, 80, BM(120), 10}, {0, 58, 0, 40}, 0, 0, FX(0, 0, 30, 40), PAT(3)},
#endif
    {"ROUND BASS", {PM_BBD, 33, 5, 51, 96, 105, BM(120), 60}, {0, 52, 7, 69}, 29, 1, FX(0, 0, 0, 0), PAT(3)},
    {"BRASS SWELL", {PM_BBD, 85, 0, 114, 78, 80, BBD_LINE ? 72 : 120, 55}, {79, 24, 62, 93}, -2, 0, FX(0, 0, 0, 0), PAT(5)},
    {"SOFT MELODY", {PM_BBD, 26, 11, 90, 110, 47, BM(120), 48}, {0, 90, 110, 73}, 0, 0, FX(0, 0, 0, 0), PAT(3)},
    {"SLOW HORIZON", {PM_BBD, 62, 5, 78, 77, 64, BM(120), 12}, {112, 72, 105, 113}, -11, 0, FX(0, 0, 0, 0), PAT(5)},
#endif
};

static const engine_t ENG_PHYS = {
    .name = "PHYS",
    .page_title = {"BODY", "EXCT"},
    .edit = {
        {"MODEL", F_ENUM, 0, PM_COUNT - 1, 0, N_PHYS_MODEL, 0},
        {"STRC", F_PCT, 0, 127, 64, 0, 0},
        {"BRIT", F_PCT, 0, 127, 80, 0, 0},
        {"DAMP", F_PCT, 0, 127, 80, 0, 0},
        {"POS", F_PCT, 0, 127, 20, 0, 0},
        {"ACC", F_PCT, 0, 127, 90, 0, 0},
        {"BOW", F_PCT, 0, 127, 0, 0, 0},
        {"EXC", F_PCT, 0, 127, 0, 0, 0},
    },
    .presets = PHYS_PRESETS,
    .npresets = NELEM(PHYS_PRESETS),
    .note_on = phys_note_on,
    .render = phys_render,
    .knob = {P_E1, P_E2, P_E3, P_E4},
    .poly = PHYS_POLY,
    .desc = phys_desc,
    .mem = sizeof(phys_slot_t) * PHYS_POLY,
};
