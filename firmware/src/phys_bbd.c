/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 bonszaimusic */
/* PHYS model BBD (CARAVEL_PHYS_BBD, since 2.5.0): a tuned bucket-brigade delay with feedback, driven by an oscillator
 * and noise. Own code from comb filter theory; no emulation of a particular instrument.
 *
 *   exciter (WAVE sine..triangle..saw..square, NOISE) x ADSR x velocity -> TONE (12 dB low-pass)
 *     -> + -> soft limit (drive by GRIT) -> clock sample and hold -> line -> out
 *        ^---------------- FDBK (+ / -) <- DAMP (6 dB low-pass) <-----'
 *   MIX: exciter after TONE .. line output
 *
 * The ADSR shapes the exciter only: the line rings on after the key, and the voice ends when it is silent (voice.c).
 * FDBK < 64 is inverted: the line is half a period long, so the note keeps its pitch and has odd harmonics only.
 * The virtual clock of N stages runs at N / (2 T): 1024 stages at GRIT 0 (audible only on low notes), fewer with GRIT. It is a
 * fixed multiple of the note, so its images stay harmonic.
 * The ->SHP destinations (LFO, ENV, matrix) move the line alone against the oscillator (+-12 semitones); with BBD_SHPFB
 * they move FDBK instead (+-64 steps, voice by voice). BBD_LINE: a knob for the line's interval (in place of MIX).
 *
 * Formats: line Q15 in 16 bits, loop arithmetic Q23, coefficients Q30. Coefficients only when their arguments change; delay, feedback, mix
 * and exciter level run linearly over the block. */
#define PX_BLINE 2048                                    /* 21.6 Hz and up */
#define PX_BMASK (PX_BLINE - 1)
#define PX_BQUIET 6                                      /* Q15: below this for PX_BEND blocks the line has rung out */
#define PX_BEND 64

typedef struct {                                         /* a block's coefficients; kept while their arguments stay */
    uint32_t d;
    int32_t dd;                                          /* the delay's step per sample */
    uint32_t ckinc;                                      /* Q30, 1.0 = no hold */
    int32_t G;                                           /* DAMP, Q30 */
    int32_t fb, mix;
    int32_t gosc, gnz;                                   /* input gains, Q15 */
    int32_t drive, idrive, og;                           /* Q16, Q30, Q16 */
    px_svf_t tone;
    uint32_t T;                                          /* the delay to reach, samples Q16 */
    uint32_t key[4], tkey;                               /* pitch, ->SHP, FDBK DAMP GRIT, MIX; TONE + ->FLT */
} px_bbd_blk_t;

typedef struct {
    px_bbd_blk_t b;
    int16_t line[PX_BLINE];
    uint32_t wp;
    uint32_t d;                                          /* delay now, samples Q16 (0 = fresh) */
    uint32_t ck;                                         /* virtual clock phase, Q30 */
    int32_t held;                                        /* the bucket's value, Q15 */
    int32_t lp;                                          /* DAMP, Q28 (finer: at low cut-offs the rounding would hold a rest) */
    int32_t s1, s2;                                      /* TONE, Q23 */
    int32_t dc;                                          /* the input's mean, Q23: a comb with + feedback rings at 0 Hz too */
    int32_t fb, mix;                                     /* now, Q30 / Q15 */
    int32_t ex, ex1;                                     /* exciter level now and at the block's end, Q15 */
    int32_t rng;
    uint8_t quiet;                                       /* blocks below PX_BQUIET */
    uint8_t kind, slew;                                  /* FDBK's sign and LINE's ratio; 1: the line is on its way to their new length */
} px_bbd_t;

/* phase delay of y += G (x - y) at f (cycles Q32), samples Q16 */
static uint32_t px_bbd_lpdelay(int32_t G, uint32_t f)
{
    int32_t a = (1 << 30) - G, s = px_m(a, px_sin(f), 30), c = (1 << 30) - px_m(a, px_sin(f + 0x40000000u), 30), at;
    if (s <= 0 || c <= 0)
        return 0;
    if (s <= c)
        at = px_atan((int32_t)(((int64_t)s << 30) / c));
    else
        at = 1686629713 - px_atan((int32_t)(((int64_t)c << 30) / s));   /* pi / 2 - .. */
    /* at / (2 pi f): at Q30, 1 / 2 pi = 170891319 Q30 */
    return (uint32_t)(((uint64_t)(uint32_t)px_m(at, 170891319, 30) << 18) / f);
}

#if BBD_LINE
static const uint8_t BBD_RATIO[9] = {4, 6, 8, 9, 12, 16, 18, 24, 36};   /* the line / the oscillator, x 12: whole-number ratios, so partials meet */
#endif
/* tone, fdbk, damp, mix, grit 0..127; cut: the ->FLT modulation (127 << 8 = all of TONE); shp: ->SHP, +-64 << 8 */
static __attribute__((noinline)) void px_bbd_block(px_bbd_t *S, uint32_t f0, int32_t tone, int32_t cut, int32_t shp,
                                                   int32_t fdbk, int32_t damp, int32_t mix, int32_t grit, uint32_t n)
{
    px_bbd_blk_t *B = &S->b;
    uint32_t f = px_clamp((int32_t)(f0 >> 1), 1 << 20, 1 << 29) << 1, T, lpd, hold = 0, fl, fc;   /* 21 Hz .. fs / 4 */
    uint32_t tk = (uint32_t)px_clamp(tone * 256 + cut, 0, 127 << 8), fresh = B->key[0] ^ f, gk;
    int32_t u, q, neg, oct, st, kind;
    fdbk <<= 8;
#if BBD_SHPFB
    fdbk = px_clamp(fdbk + shp, 0, 127 << 8);
    shp = 0;
#endif
    kind = neg = fdbk < 64 << 8;
    gk = (uint32_t)fdbk | (uint32_t)damp << 15 | (uint32_t)grit << 22;
    /* the line against the oscillator */
#if BBD_LINE
    mix = BBD_RATIO[(uint32_t)mix * 9u >> 7];
    kind += mix * 2;
    if (!(fresh | (B->key[1] ^ (uint32_t)shp) | (B->key[2] ^ gk) | (B->key[3] ^ (uint32_t)mix)))
        goto same;                                       /* (three square roots, five powers and four divisions less) */
    B->key[3] = (uint32_t)mix;
    fl = (uint32_t)px_clamp((int32_t)((uint64_t)f * (uint32_t)mix / 24u), 1 << 20, 1 << 29) << 1;
    mix = mix == 12 ? 120 : 72;                          /* off the key the line picks out a partial: the exciter keeps the note */
#else
    if (!(fresh | (B->key[1] ^ (uint32_t)shp) | (B->key[2] ^ gk) | (B->key[3] ^ (uint32_t)mix)))
        goto same;
    B->key[3] = (uint32_t)mix;
    fl = f;
#endif
    B->key[0] = f;
    B->key[1] = (uint32_t)shp;
    B->key[2] = gk;
    if (shp)
        fl = (uint32_t)px_clamp((int32_t)(((uint64_t)fl * px_exp2(shp * 4)) >> 17), 1 << 20, 1 << 29) << 1;
    T = px_period(fl);
    if (neg)
        T >>= 1;
    /* DAMP: 0.6 .. 9.6 octaves above the note */
    oct = 39322 + damp * 4644;
    {
        uint64_t x = ((uint64_t)fl * px_exp2(oct)) >> 16;
        fc = x > 1717986918u ? 1717986918u : (uint32_t)x;   /* 0.4 fs */
    }
    B->G = damp >= 127 ? (1 << 30) - (1 << 24) : (1 << 30) - (int32_t)(px_exp2(-(int32_t)(((uint64_t)fc * 594074u) >> 32)) << 14);
    lpd = px_bbd_lpdelay(B->G, fl);                      /* e^-2 pi f = 2^-(9.0647 f), Q16 */
    /* the clock: N / (2 T) */
    {
        uint32_t N = px_exp2((10 << 16) - grit * 2400) >> 17 << 17;   /* stages Q16: 1024 .. 40; a whole number of clock
                                                          * steps a period (else the hold rounds the period) */
        uint64_t c = ((uint64_t)N << 29) / T;            /* Q30 */
        B->ckinc = c >= 1u << 30 ? 1u << 30 : (uint32_t)c;
        if (B->ckinc < 1u << 30)                         /* a held value is (1 / c - 1) / 2 late on average */
            hold = (uint32_t)((((uint64_t)1 << 45) / B->ckinc) - 32768u);
    }
    T = T > lpd + hold ? T - lpd - hold : 0;
    B->T = (uint32_t)px_clamp((int32_t)T, 2 << 16, (PX_BLINE - 4) << 16);
    /* FDBK: 1 - (1 - u)^3, at most 0.9985 */
    u = neg ? ((64 << 8) - fdbk) << 2 : (int32_t)((uint32_t)(fdbk - (64 << 8)) * 65536u / (63u << 8));
    q = 65536 - u;
    q = px_m(px_m(q, q, 16), q, 16);                     /* (1 - u)^3, Q16 */
    st = px_m(65536 - q, 1072131236, 16);
    {   /* at most ~16 s to -60 dB (low notes): 1 - fb >= 6.9 T / (16 fs) */
        int32_t lim = (1 << 30) - (int32_t)(((uint64_t)(px_period(fl) >> (neg ? 1 : 0)) * 10500u) >> 16);
        if (st > lim)
            st = lim;
    }
    B->fb = neg ? -st : st;
    /* input: a steady tone on the line's pitch builds up by 1 / (1 - fb), noise by 1 / sqrt(1 - fb^2); the limiter does
     * the rest. sqrt(1 - fb) and its root */
    q = (int32_t)px_isqrt64((uint64_t)(uint32_t)((1 << 30) - st));       /* Q15 */
    B->gosc = px_clamp(2000 + px_m(q, 40000, 15), 0, 28000);
    B->gnz = px_clamp(3000 + px_m((int32_t)px_isqrt64((uint64_t)(uint32_t)q << 15), 60000, 15), 0, 32000);
    B->drive = 65536 + grit * 1290;                      /* 1 .. 3.5 */
    B->idrive = (int32_t)(((uint64_t)1 << 46) / (uint32_t)B->drive);
    B->og = (int32_t)px_isqrt64((uint64_t)(uint32_t)B->drive << 16);
    B->mix = mix * 258;
    /* TONE: 40 Hz .. 18 kHz, half the keyboard */
same:
    if (fresh | (B->tkey ^ tk)) {
        uint64_t r = px_isqrt64((uint64_t)f * 25480000u);    /* sqrt(f x 261.6 Hz), Q32 */
        uint64_t x = (r * px_exp2(-177000 + (int32_t)(((int64_t)tk * 590000) >> 15))) >> 16;
        px_svf_coef(&B->tone, x > 1760936591u ? 1760936591u : x < 65536u ? 65536u : (uint32_t)x, 205);
        B->tkey = tk;
    }
    T = B->T;
    if (!S->d) {
        S->d = T;
        S->kind = (uint8_t)kind;
    }
    B->d = S->d;
    B->dd = T == S->d ? 0 : ((int32_t)T - (int32_t)S->d) / (int32_t)n;
    if (S->kind != kind) {                               /* FDBK through its centre (the length halves or doubles) or another LINE: it */
        S->kind = (uint8_t)kind;                         /* glides at half the sample rate (a few periods): a jump would click */
        S->slew = 1;
    }
    if (S->slew) {
        if (B->dd > 1 << 15 || B->dd < -(1 << 15)) {
            B->dd = B->dd > 0 ? 1 << 15 : -(1 << 15);
            T = S->d + (uint32_t)(B->dd * (int32_t)n);
        } else {
            S->slew = 0;
        }
    }
    S->d = T;
}

/* linear to 0.5, then a parabola that is flat at 1.0 (reached at 1.5): |out| <= |in|, so the loop stays passive; Q23 */
PX_INL int32_t px_bbd_sat(int32_t x)
{
    int32_t a = x < 0 ? -x : x;
    if (a > 1 << 22) {
        int32_t o = a - (1 << 22);
        if (o > 1 << 23)
            o = 1 << 23;
        a = (1 << 22) + o - px_mi(o, o, 24);
        return x < 0 ? -a : a;
    }
    return x;
}

/* osc_saw, without the calls away from the wrap */
PX_INL int32_t px_bbd_saw(uint32_t ph, uint32_t inc)
{
    return ph - inc < 0u - 2u * inc ? (int32_t)(ph >> 16) - 32768 : osc_saw(ph, inc);
}

/* the exciter at the rate of the oscillator's phase: 0 sine, 42 triangle, 85 saw, 127 square; Q15 */
PX_INL int32_t px_bbd_osc(uint32_t ph, uint32_t inc, uint32_t seg, int32_t x)
{
    int32_t a, b;
    if (seg == 0u) {
        a = osc_sine(ph);
        if (!x)
            return a;
        b = osc_tri(ph);
    } else {
        b = px_bbd_saw(ph, inc);
        if (seg == 1u)
            a = osc_tri(ph);
        else {
            a = b;
            if (seg > 2u || x)
                b = (a - px_bbd_saw(ph + 0x80000000u, inc)) >> 1;
            if (seg > 2u)
                return b;
        }
        if (!x)
            return a;
    }
    return a + (((b - a) * x) >> 15);
}

/* adds nothing: out[] Q20 as the other models (1.0 = 2^20) */
static __attribute__((noinline)) void px_bbd_run(px_bbd_t *S, uint32_t *phase, uint32_t inc, int32_t wave,
                                                 int32_t noise, int32_t *out, uint32_t n)
{
    const px_bbd_blk_t *B = &S->b;
    uint32_t i, wp = S->wp, d = B->d, ck = S->ck, ph = *phase;
    uint32_t w = (uint32_t)wave * 774u, seg = (w + 260u) >> 15;   /* 0 .. 3 x 32768; 0, 42, 85, 127: one pure wave */
    int32_t wx = ((w + 260u) & 32767u) < 520u ? 0 : (int32_t)(w & 32767u), held = S->held, lp = S->lp, s1 = S->s1, s2 = S->s2, rng = S->rng, dc = S->dc, pk = 0;
    int32_t ex = S->ex << 8, dex = ((S->ex1 - S->ex) * 256) / (int32_t)n;
    int32_t fb = S->fb, dfb = (B->fb - S->fb) / (int32_t)n;
    int32_t go = px_m(B->gosc, 127 - noise, 0) / 127, gn = px_m(B->gnz, noise, 0) / 127;
    int32_t dg = (19000 << 12) / (go + gn);              /* MIX 0: the exciter without its input gain, Q12 */
    int32_t gy = px_m(B->og, S->mix, 2), dgy = (px_m(B->og, B->mix, 2) - gy) / (int32_t)n;   /* MIX: line and exciter, Q29 / Q27 */
    int32_t gx = dg * (32767 - S->mix), dgx = (dg * (32767 - B->mix) - gx) / (int32_t)n;
    int on = S->ex || S->ex1;
    /* two passes (the exciter into out[], then the line): each fits the registers, one loop of both spilled half of them */
    if (on || s1 || s2 || dc) {
        const px_svf_t tn = B->tone;
        for (i = 0; i < n; i++) {
            int32_t x = 0, v, l, a;
            if (on) {
                if (go)
                    x = (px_bbd_osc(ph, inc, seg, wx) * go) >> 15;
                if (gn)
                    x += ((int32_t)(noise32(&rng) >> 16) - 32768) * gn >> 15;
                ex += dex;
                x = px_mi(x, ex, 15);                    /* Q15 x Q23 -> Q23 */
                ph += inc;
            }
            a = px_mi(tn.gh, x - px_mi(tn.rpg, s1, 28) - s2, 30);   /* TONE */
            v = s1 + a;
            s1 = v + a;
            a = px_mi(tn.g, v, 28);
            x = s2 + a;
            s2 = x + a;
            l = x - dc;                                  /* 14 Hz; the last unit makes it end at 0 (the comb holds any rest) */
            dc += ((l + (l >> 31 & 511)) >> 9) + (l > 0) - (l < 0);   /* (shifts: a division is a hardware divide) */
            out[i] = x - dc;
        }
        if (!on) {
            ph += inc * n;
            if (s1 < 64 && s1 > -64 && s2 < 64 && s2 > -64)
                s1 = s2 = 0;
        }
    } else {
        ph += inc * n;
        for (i = 0; i < n; i++)
            out[i] = 0;
    }
    {
        int16_t *const line = S->line;
        const uint32_t dd = (uint32_t)B->dd, ckinc = B->ckinc;
        const int32_t G = B->G, drive = B->drive, idrive = B->idrive;
        for (i = 0; i < n; i++) {
            uint32_t t;
            int32_t x = out[i], y, v, l;
            /* the line, 4-point Hermite */
            d += dd;
            t = wp + (d >> 16);
            {
                int32_t xm1 = line[(t - 1u) & PX_BMASK], x0 = line[t & PX_BMASK], x1 = line[(t + 1u) & PX_BMASK],
                        x2 = line[(t + 2u) & PX_BMASK], f = (int32_t)(d & 0xFFFFu);
                int32_t c = (x1 - xm1) * 128, dv = (x0 - x1) * 256, ww = c + dv, a = ww + dv + (x2 - x0) * 128, b = ww + a;
                y = px_mi(px_mi(px_mi(a, f, 16) - b, f, 16) + c, f, 16) + x0 * 256;   /* Q23 */
                if (ckinc < 1u << 30) {                  /* held steps: the cubic overshoots them (+25 %) and the loop would */
                    int32_t m = x0 < 0 ? -x0 : x0, k1 = x1 < 0 ? -x1 : x1, k2 = x2 < 0 ? -x2 : x2;   /* feed on it: no */
                    int32_t k0 = xm1 < 0 ? -xm1 : xm1;   /* further than its points */
                    if (k1 > m) m = k1;
                    if (k2 > m) m = k2;
                    if (k0 > m) m = k0;
                    m *= 256;
                    y = y > m ? m : y < -m ? -m : y;
                }
            }
            y = px_mi(y, idrive, 30);
            lp += px_mi(G, y * 32 - lp, 30);
            fb += dfb;
            v = px_bbd_sat(px_mi(x + px_mi(lp >> 5, fb, 30), drive, 16));
            ck += ckinc;
            if (ck >= 1u << 30) {                        /* a bucket is filled; towards 0 and 24 / 256 LSB less (more than the */
                ck -= 1u << 30;
                held = v > 24 ? (v - 24) >> 8 : v < -24 ? -((-v - 24) >> 8) : 0;   /* loop's rounding adds), so it falls silent */
            }
            line[wp] = (int16_t)held;
            wp = (wp - 1u) & PX_BMASK;
            l = held < 0 ? -held : held;
            if (l > pk)
                pk = l;
            gy += dgy;
            y = px_mi(y, gy, 32);
            gx += dgx;
            out[i] = y + px_mi(x, gx, 30);
        }
    }
    S->wp = wp;
    S->ck = ck;
    S->held = held;
    S->lp = lp;
    S->s1 = s1;
    S->s2 = s2;
    S->dc = dc;
    S->rng = rng;
    S->fb = B->fb;
    S->mix = B->mix;
    S->ex = S->ex1;
    *phase = ph;
    S->quiet = pk >= PX_BQUIET || on ? 0 : S->quiet < 255u ? (uint8_t)(S->quiet + 1u) : 255u;
}
