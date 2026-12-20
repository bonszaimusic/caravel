/* SPDX-License-Identifier: GPL-3.0-only */
/* PLAY ring pages as calm columns (package 4 of the 2026-12 PLAY / BUILD redesign plan): MIX, ARP, MACRO and
 * SOUND. The old ring and the note band at the bottom give way to the CAPTURE loop strip at the top; each knob pair
 * has one graphic, a value rail sits under it, the name below the rail (the value replaces it while its knob is
 * turned), then the K key. Drawn like the approved drafts of tests/uxl_lfo_variants_test.c with the painters of
 * ui_play_cols.h. Included by ui_uxl.c before uxl_paint, so only where UXL_SPACE_PLAY_B is 1. */
#if UXL_SPACE_PLAY_B && CARAVEL_UX_CAPTURE && CARAVEL_UX_EVOLVE && CARAVEL_UX_SHARED_PAGES
#define UXL_PCP 1
#define UXL_PCP_Y0 72   /* the graphics band, y72..130; the strip above it, the columns below */
#define UXL_PCP_Y1 130
enum { UXL_PCP_BARS, UXL_PCP_TEMPO, UXL_PCP_ARP, UXL_PCP_ARP2 };

/* the pages that take this layout: no shared body, no EVOLVE verb, every target a plain track or global parameter */
static int uxl_pcp_page(uint32_t area, uint32_t g)
{
    if (uxl.pv || uxl_chorus_frame_on)
        return 0;
#if CARAVEL_UX_CAPTURE
    if (uxl.cap_view)                                                   /* REC held: the LENGTH and QUANT cards on every page */
        return 1;
#endif
    if (area == UXL_MOVE && uxl_ev_group() >= 0)                        /* the verb pages: RANDOM, JOURNEY, ELASTIC, PAIR */
        return 1;
    if (area == UXL_HARM && g == 0u)                                    /* the chord page */
        return 1;
    if (!(area == UXL_MIX || area == UXL_ARP || area == UXL_SOUND || (area == UXL_SHAPE && g == 1u)))
        return 0;
    return 1;
}
static unsigned uxl_pcp_kind(uint32_t area, uint32_t g)
{
    if (area == UXL_MIX) return g == 1u ? UXL_PCP_TEMPO : UXL_PCP_BARS;
    if (area == UXL_ARP) return g == 1u ? UXL_PCP_ARP2 : UXL_PCP_ARP;
    return UXL_PCP_BARS;
}

typedef struct { uint8_t n, norm[4], en[4], glob[4], live[4], blocked[4], noeff[4]; int8_t neutral[4]; uint8_t orig[4]; char l[4][12], t[4][20]; } uxl_pcp_t;
static unsigned uxl_pcp_live(hp_ref_t r, const param_desc_t *d)
{
#if CARAVEL_ELASTIC_P1
    if (r.kind == HP_TRACK && hp_el1.on && hp_el_free_track[r.track]) {
        int slot = uxl_el_slot_of(r.track, hp_tid(r));
        if (slot >= 0)
            return uxl_slot_pos(d, hp_elastic_p13_row_value(r.track, (unsigned)slot));
    }
#endif
    return 255u;
}
/* where ENV + knob would put a parameter first (the factory preset's value, else its default), 0..127 of its range; -1: nothing to show */
static int uxl_orig_pos(hp_ref_t r, const param_desc_t *d)
{
    int32_t v, span;
    if (!d) return -1;
    v = d->def; span = d->max - d->min;
    if (span <= 0 || d->fmt == F_ENUM) return -1;
    if (r.kind == HP_TRACK && hp_owner(r) < NTRK && hp_tid(r) < P_COUNT && trk[hp_owner(r)].user == 0u) {
        int16_t pv[P_COUNT];
        lfo2_config_t l2;
        preset_sound_values(trk[hp_owner(r)].eng_req, trk[hp_owner(r)].preset, pv, &l2);
        v = pv[hp_tid(r)];
    }
    return (int)clamp((v - d->min) * 127 / span, 0, 127);
}
static void uxl_pcp_get(uxl_pcp_t *o, const uxl_tg_t tg[4], uint32_t n)
{
    uint32_t k;
    memset(o, 0, sizeof *o);
    memset(o->live, 255, sizeof o->live);
    for (k = 0; k < 4u && k < n; k++) {
        hp_ref_t r;
        const param_desc_t *d;
        const char *u;
        int32_t v, span;
        if (!tg[k].kind) continue;
        r = uxl_ref(&tg[k]);
        d = hp_desc(r);
        if (!d) continue;
        v = hp_get(r);
        o->live[k] = (uint8_t)uxl_pcp_live(r, d);
        param_format(d, v, o->t[k], &u);
        if (u && *u && str_len(o->t[k]) + 2u < sizeof o->t[k]) {
            str_cpy(o->t[k] + str_len(o->t[k]), " ", sizeof o->t[k] - str_len(o->t[k]));
            str_cpy(o->t[k] + str_len(o->t[k]), u, sizeof o->t[k] - str_len(o->t[k]));
        }
        str_cpy(o->l[k], tg[k].lab ? tg[k].lab : d->label, sizeof o->l[k]);
        span = d->max > d->min ? d->max - d->min : 1;
        o->norm[k] = (uint8_t)clamp((v - d->min) * 127 / span, 0, 127);
        o->neutral[k] = d->min < 0 ? (int8_t)((0 - d->min) * 127 / span) : -1;
        o->en[k] = d->fmt == F_ENUM;
        o->orig[k] = (uint8_t)(uxl_orig_pos(r, d) + 1);
        o->glob[k] = tg[k].kind == HP_GLOBAL;
        if (r.kind == HP_TRACK && r.track < NTRK) o->noeff[k] = (uint8_t)uxl_sound_noeffect_id(&trk[r.track], r.id);   /* SOUND: set, but silent in this setting */
        o->n = (uint8_t)(k + 1u);
    }
}
static uint16_t uxl_pcp_c(unsigned hot, unsigned a, unsigned b) { return (hot == a || hot == b) ? T_TEXT : T_ACCENT; }

/* ---- CAPTURE: the loop strip, y..y+22 ---- */
static void uxl_pcp_strip(int y)
{
    const int X0 = 12, W = 216, H = 22;                    /* the loop takes the whole row: the header carries the capture chip (rule 8) */
    uint32_t i = cap_selected(), now = perf_bars_q16, g0 = cap_gen[i], k;
    cap_view_t v;
    uint32_t st, len, nb, span;
    int32_t lo = 127, hi = 0;
    cap_view(i, &v);
    st = v.st;
    len = (uint32_t)v.bars << 12;
    nb = v.ln && len ? (uint32_t)v.bars : CAP_BARS[cap_li[i]];
    span = nb << 12;
    for (k = 0; k < v.rn; k++) {                           /* the pitch range of what is in view */
        const cap_ev_t *e = cap_view_ring(&v, i, k);
        if (e->vel && cap_age(now, e->t) <= span) {
            if ((int32_t)e->note < lo) lo = e->note;
            if ((int32_t)e->note > hi) hi = e->note;
        }
    }
    if (st && len)
        for (k = 0; k < v.ln; k++) {
            const cap_ev_t *e = &cap_loop[i][k];
            if (e->vel) {
                if ((int32_t)e->note < lo) lo = e->note;
                if ((int32_t)e->note > hi) hi = e->note;
            }
        }
    if (hi < lo) { lo = 48; hi = 72; }
    lo -= 2; hi += 2;
    if (hi - lo < 12) hi = lo + 12;
    cv_rrect(X0, y, W, H, UXL_DC_R, T_SURF, T_BG);
    if (st && len) {                                       /* a loop: fixed bar lines, its notes by position, the head */
        uint32_t ph = cap_head(&v, now);
        uint16_t c = st == 1u ? T_ACCENT : T_MID;
        for (k = 0; k <= nb; k += nb > 16u ? 4u : nb > 8u ? 2u : 1u)
            cv_rect(X0 + (int32_t)(k * (uint32_t)(W - 1) / nb), y, 1, H, T_LINE);
        for (k = 0; k < v.ln; k++) {
            const cap_ev_t *e = &cap_loop[i][k];
            uint32_t j, d = len >> 4 > 0u ? len >> 4 : 1u;
            int32_t x, w, yy;
            if (!e->vel) continue;
            for (j = 1; j < v.ln; j++) {
                const cap_ev_t *o = &cap_loop[i][(k + j) % v.ln];
                if (!o->vel && o->note == e->note) { d = (o->t + len - e->t) % len; break; }
            }
            x = X0 + (int32_t)((uint32_t)e->t * (uint32_t)(W - 12) / len);
            w = (int32_t)(d * (uint32_t)(W - 12) / len);
            if (w < 2) w = 2;
            if (w > 14) w = 14;
            yy = y + H - 4 - ((int32_t)e->note - lo) * (H - 6) / (hi - lo);
            cv_rect(x, yy, w, 3, c);
        }
        cv_rect(X0 + (int32_t)(ph * (uint32_t)(W - 2) / len), y - 2, 2, H + 4, st == 1u ? T_TEXT : T_MID);
    } else {                                               /* nothing looping: the last bars, the newest at the right edge */
        uint32_t cur = now & ~0xFFFFu;
        for (k = 0; k <= nb; k += nb > 16u ? 4u : nb > 8u ? 2u : 1u) {
            uint32_t tb = cur - (k << 16);
            int32_t x = X0 + W - (int32_t)(((uint32_t)CAP_U(now - tb) * (uint32_t)W) / span);
            if ((v.wrapped || cur >= (k << 16)) && x >= X0 && x < X0 + W)
                cv_rect(x, y, 1, H, T_LINE);
        }
        for (k = 0; k < v.rn; k++) {
            const cap_ev_t *e = cap_view_ring(&v, i, k);
            uint32_t j, on = cap_age(now, e->t), off = 0, start;
            int32_t x0, x1, yy;
            if (!e->vel) continue;
            for (j = k + 1u; j < v.rn; j++) {
                const cap_ev_t *o = cap_view_ring(&v, i, j);
                if (!o->vel && o->note == e->note) { off = cap_age(now, o->t); break; }
            }
            if (off > span) continue;
            start = on > span ? span : on;
            x0 = X0 + W - (int32_t)(((uint32_t)start * (uint32_t)W) / span);
            x1 = X0 + W - (int32_t)(((uint32_t)off * (uint32_t)W) / span);
            yy = y + H - 4 - ((int32_t)e->note - lo) * (H - 6) / (hi - lo);
            cv_rect(x0, yy, x1 - x0 < 2 ? 2 : x1 - x0, 3, T_ACCENT);
        }
    }
    if (cap_gen[i] != g0) ui.force = 1;                    /* a write fell inside the frame: draw it again */
}

#if !UXL_LOOP_PAGE
/* ---- REC held: LENGTH (K1) and QUANT (K2) as the two choice cards ---- */
static void uxl_pcp_rec(void)
{
    static const char *const Q[6] = {"OFF", "1/16", "1/8", "1/4", "1/2", "1/1"};
    uint32_t i, track = cap_selected(), on = cap_li[track], mode;
    cap_view_t cv;
    int c;
    cap_view(track, &cv);
    mode = cv.ln ? (uint32_t)cv.requested : 0u;
    if (mode > 5u) mode = 0u;
    for (c = 0; c < 2; c++) {
        int x0 = c ? 124 : 8, cx = c ? 177 : 61;
        uint16_t col = c ? T_THEME : T_ACCENT;
        uint32_t sel = c ? mode : on;
        cv_frame(x0 - 1, UXL_PCP_Y0 - 4, 108, 62, T_LINE);
        for (i = 0; i < 6u; i++) {
            int x = x0 + 2 + (int)(i % 3u) * 35, y = UXL_PCP_Y0 - 1 + (int)(i / 3u) * 28;
            char b[6];
            const char *s;
            if (c) s = Q[i];
            else {
                uint32_t bars = CAP_BARS[i];
                if (bars >= 10u) { b[0] = (char)('0' + bars / 10u); b[1] = (char)('0' + bars % 10u); b[2] = 0; }
                else { b[0] = (char)('0' + bars); b[1] = 0; }
                s = b;
            }
            if (i == sel) {
                cv_rrect(x, y, 34, 26, 4, col, T_BG);
                cv_text_on(x + (34 - text_w(&AF_M, s)) / 2, y + CAP_IN(M, 26), &AF_M, s, T_INK, col);
            } else {
                cv_frame(x, y, 34, 26, c && !cv.ln ? T_DIM : T_MID);
                cv_text_on(x + (34 - text_w(&AF_M, s)) / 2, y + CAP_IN(M, 26), &AF_M, s, c && !cv.ln ? T_DIM : T_TEXT, T_BG);
            }
        }
        uxl_b_text(cx, 152, c ? "QUANT" : "LENGTH", col);
        uxl_b_key(cx, 167, (unsigned)c, c);
    }
    if (!cv.ln) uxl_b_text(177, 133, "NO LOOP", T_DIM);
    else if (cv.quant_pending) uxl_b_text(177, 133, "NEXT LOOP", T_ACCENT);
    else if (cv.st == 2u) uxl_b_text(177, 133, "PAUSED", T_MID);
}
#endif

/* ---- the graphics of the generic pages in design language C (ui_design_c.h): one panel y68..131, the value of a knob
 * is the position of its numbered handle ---- */
#define UXL_PCP_PX 8
#define UXL_PCP_PY 68
#define UXL_PCP_PW 224
#define UXL_PCP_PH 64            /* with a choice chip under it; without one the panel reaches down to y147 (UXL_PCP_PH_TALL) */
#define UXL_PCP_PH_TALL 80
static int uxl_pcp_ph(const uxl_pcp_t *o){for(int k=0;k<4;k++)if(o->en[k]&&o->l[k][0])return UXL_PCP_PH;return UXL_PCP_PH_TALL;}
#define UXL_PCP_HOT(k) (hot == (unsigned)(k))
static void uxl_pcp_hdl(const uxl_pcp_t *o, unsigned hot, int k, int x, int y)
{
    uxl_dc_handle(x, y, UXL_PCP_HOT(k), uxl_dc_col(o->glob[k]), k, T_SURF);
}
static uint16_t uxl_pcp_dc(const uxl_pcp_t *o, int k) { return uxl_dc_col(o->glob[k]); }
/* the original (what ENV + knob goes back to) of the knob k, 0..127, or -1 when it is not shown: none, or too close to the handle to see */
static int uxl_pcp_og(const uxl_pcp_t *o, int k)
{
    int g = (int)o->orig[k] - 1, d = g - (int)o->norm[k];
    return (g < 0 || d < 3 && d > -3) ? -1 : g;
}
static void uxl_pcp_ghost(int x, int y) { cv_rect(x - 1, y - 1, 3, 3, T_TEXT); }
/* SOUND KNOBS (ANALOG): CUT = knee of the filter (handle on the baseline), RES = its peak; ATK and REL = the envelope's ends */
static void uxl_pcp_dc_knobs(int x, int y, int w, int h, const uxl_pcp_t *o, unsigned hot)
{
    int half = (w - 6) / 2, base = y + h - 14, top = y + 16, cut = o->norm[0], res = o->norm[1];
    int cx = x + 20 + cut * (half - 48) / 127, last = 0, xx;
    uxl_dc_hguide(x + 10, base, half - 14);
    uxl_dc_base = base;
    for (xx = x + 12; xx < x + half - 8; xx++) {
        int dd = xx - cx, yy = top + 12;
        if (dd > 0) yy += dd * dd / 14;
        if (dd > -10 && dd < 10) yy -= res * (10 - (dd < 0 ? -dd : dd)) / 40;
        if (yy > base) yy = base;
        if (xx > x + 12) uxl_dc_line(xx - 1, last, xx, yy, uxl_pcp_dc(o, 0));
        last = yy;
    }
    uxl_dc_base = -1;
    uxl_dc_vguide(x + half + 3, y + 10, h - 20);
    {
        int ex = x + half + 12, a = o->norm[2] * 14 / 127 + 6, r = o->norm[3] * 17 / 127 + 10, px = ex + 10 + a, rx = px + 20;
        uxl_dc_hguide(ex, base, w - half - 20);
        uxl_dc_base = base;
        uxl_dc_line(ex, base, px, top, uxl_pcp_dc(o, 2));
        uxl_dc_line(px, top, rx, top + 14, uxl_pcp_dc(o, 2));
        uxl_dc_line(rx, top + 14, rx + 10, top + 14, uxl_pcp_dc(o, 3));
        uxl_dc_line(rx + 10, top + 14, rx + 10 + r, base, uxl_pcp_dc(o, 3));
        uxl_dc_base = -1;
        uxl_pcp_hdl(o, hot, 2, px, top);
        uxl_pcp_hdl(o, hot, 3, rx + 10 + r, base);
    }
    {   int g, ex = x + half + 12, a = o->norm[2] * 14 / 127 + 6, rx = ex + 10 + a + 20;          /* the originals, drawn under the handles */
        if ((g = uxl_pcp_og(o, 0)) >= 0) uxl_pcp_ghost(x + 20 + g * (half - 48) / 127, base);
        if ((g = uxl_pcp_og(o, 1)) >= 0) uxl_pcp_ghost(cx, top + 12 - g * 10 / 40);
        if ((g = uxl_pcp_og(o, 2)) >= 0) uxl_pcp_ghost(ex + 10 + g * 14 / 127 + 6, top);
        if ((g = uxl_pcp_og(o, 3)) >= 0) uxl_pcp_ghost(rx + 10 + g * 17 / 127 + 10, base);
    }
    uxl_pcp_hdl(o, hot, 0, cx, base);
    uxl_pcp_hdl(o, hot, 1, cx, top + 12 - res * 10 / 40);
}
/* SOUND EDIT: WAVE = the shape, DTN = the second oscillator's offset, MIX = its level, NOIS = dots that grow to the right */
static void uxl_pcp_dc_osc(int x, int y, int w, int h, const uxl_pcp_t *o, unsigned hot)
{
    const char *t = o->t[0];
    int cy = y + h / 2 - 2, amp = h / 2 - 14, per = 64, dt = o->norm[1] * 14 / 127, mx = o->norm[2], nz = o->norm[3], pass, i;
    uxl_dc_hguide(x + 10, cy, w - 20);
    for (pass = 0; pass < 2; pass++) {
        int last = 0, off = pass ? dt : 0, a = pass ? amp * (30 + mx * 70 / 127) / 100 : amp;
        uint16_t c = pass ? ux_mix(T_SURF, uxl_pcp_dc(o, 2), 75) : uxl_pcp_dc(o, 0);
        for (i = 0; i < w - 28; i++) {
            int ph = ((i + off) % per) * 360 / per, v, yy;
            if (!strncmp(t, "SQ", 2) || !strncmp(t, "PU", 2)) v = ph < 180 ? 256 : -256;
            else if (!strncmp(t, "TR", 2)) v = ph < 180 ? -256 + ph * 512 / 180 : 256 - (ph - 180) * 512 / 180;
            else if (!strncmp(t, "SA", 2)) v = 256 - ph * 512 / 360;
            else v = uxl_sin(ph);
            yy = cy - v * a / 256;
            if (i) uxl_dc_line(x + 14 + i - 1, last, x + 14 + i, yy, c);
            last = yy;
        }
    }
    {   int g;                                                              /* the originals, drawn under the handles */
        if ((g = uxl_pcp_og(o, 1)) >= 0) uxl_pcp_ghost(x + 14 + (per - g * 14 / 127) % per, cy);
        if ((g = uxl_pcp_og(o, 2)) >= 0) uxl_pcp_ghost(x + 14 + (per / 4 - dt + per) % per, cy - amp * (30 + g * 70 / 127) / 100);
        if ((g = uxl_pcp_og(o, 3)) >= 0) uxl_pcp_ghost(x + 18 + g * (w - 36) / 127, y + h - 12);
    }
    uxl_pcp_hdl(o, hot, 1, x + 14 + (per - dt) % per, cy);
    uxl_pcp_hdl(o, hot, 2, x + 14 + (per / 4 - dt + per) % per, cy - amp * (30 + mx * 70 / 127) / 100);
    {
        int ty = y + h - 12, nx = x + 18 + nz * (w - 36) / 127;
        for (i = 0; i < nx - x - 18; i += 3) cv_rect(x + 18 + i, ty - 4 + (i * 7) % 9, 2, 2, uxl_pcp_dc(o, 3));
        uxl_pcp_hdl(o, hot, 3, nx, ty);
    }
}
/* VOICE: the note line and what follows it (POLY: three lines, MONO: a jump, LEG: a glide whose length is GLD) */
static void uxl_pcp_dc_voice(int x, int y, int w, int h, const uxl_pcp_t *o, unsigned hot)
{
    const char *m = o->t[0];
    int gl = o->norm[1], lo = y + h - 16, hi = y + 16, n1 = x + 18, n2 = x + w / 2;
    if (!strncmp(m, "POLY", 4)) {
        int j;
        for (j = 0; j < 3; j++) {
            int yy = hi + j * 14;
            uxl_dc_line(n1, yy + 20, n2 - 10, yy + 20, T_ACCENT);
            uxl_dc_line(n2, yy, x + w - 18, yy, uxl_pcp_dc(o, 1));
        }
        return;
    }
    {
        int mono = !strncmp(m, "MONO", 4), gw = 4 + gl * 80 / 127;
        uxl_dc_line(n1, lo, n2 - 8, lo, T_ACCENT);
        if (mono) uxl_dc_line(n2, hi, x + w - 18, hi, uxl_pcp_dc(o, 1));
        else {
            uxl_dc_line(n2 - 8, lo, n2 - 8 + gw, hi, uxl_pcp_dc(o, 1));
            uxl_dc_line(n2 - 8 + gw, hi, x + w - 18, hi, uxl_pcp_dc(o, 1));
        }
        uxl_pcp_hdl(o, hot, 1, mono ? n2 : n2 - 8 + gw, hi);
    }
}
/* MIX TEMPO: BPM = how many beats fit (handle on the last long beat), SWG = every second beat late (handle on the first short one) */
static void uxl_pcp_dc_tempo(int x, int y, int w, int h, const uxl_pcp_t *o, unsigned hot)
{
    int bp = o->norm[0], sw = o->norm[1], cy = y + h / 2 - 2, n = 6 + bp / 12, gap = (w - 36) / n, i;
    int h1x = 0, h1y = 0, h2x = 0, h2y = 0;
    uxl_dc_hguide(x + 10, cy, w - 20);
    for (i = 0; i < n; i++) {
        int off = (i & 1) ? sw * (gap / 2) / 127 : 0, xx = x + 18 + i * gap + off;
        cv_rect(xx - 1, cy - (i & 1 ? 10 : 20), 3, (i & 1 ? 20 : 40), i & 1 ? uxl_pcp_dc(o, 1) : T_ACCENT);
        if (i == 1) { h1x = xx; h1y = cy - 10; }
        if (i == ((n - 1) & ~1)) { h2x = xx; h2y = cy - 20; }
    }
    uxl_pcp_hdl(o, hot, 1, h1x, h1y);
    uxl_pcp_hdl(o, hot, 0, h2x, h2y);
}
/* ARP: MODE = the order of the steps, OCT = the height of the highest one (handle on it), GATE = the length of the notes (handle on the last) */
static void uxl_pcp_dc_arp(int x, int y, int w, int h, const uxl_pcp_t *o, unsigned hot)
{
    const char *m = o->t[0];
    int up = !strncmp(m, "UP", 2) && m[2] != 'D', dn = !strncmp(m, "DN", 2) || !strncmp(m, "DOWN", 4), ud = !strncmp(m, "UPDN", 4);
    int off = !strncmp(m, "OFF", 3), oct = 1 + o->norm[2] * 3 / 127, gate = o->norm[3], base = y + h - 12, n = 8, gap = (w - 36) / n, bw = 3 + gate * (gap - 5) / 127;
    int top = 0, tx = 0, i, lh = 12;
    uxl_dc_hguide(x + 10, base, w - 20);
    for (i = 0; i < n; i++) {
        int s = up ? i : dn ? n - 1 - i : ud ? (i < n / 2 ? i : n - 1 - i) : -1, hh = s < 0 ? 12 : 8 + s * (h - 36) * oct / (n * 3 + 2), xx = x + 18 + i * gap;
        if (off) hh = 4;
        if (hh > h - 28) hh = h - 28;
        cv_rect(xx, base - hh, bw, hh, off ? T_MID : T_ACCENT);
        if (hh >= top) { top = hh; tx = xx; }
        if (i == n - 1) lh = hh;
    }
    uxl_pcp_hdl(o, hot, 3, x + 18 + (n - 1) * gap + bw, base - lh / 2 - (lh > 14 ? 0 : 0));
    if (!off) uxl_pcp_hdl(o, hot, 2, tx + bw / 2, base - top);
}
/* a column of a levels page: a track, the filled part, the handle on the value */
static void uxl_pcp_dc_bars(int x, int y, int w, int h, const uxl_pcp_t *o, unsigned hot)
{
    int k;
    (void)w;
    for (k = 0; k < 4; k++) {
        int cx = 36 + k * 56, in = h - 20, f, ty = y + 10;
        uint16_t c = uxl_pcp_dc(o, k);
        if (!o->l[k][0] || o->blocked[k] || o->en[k]) continue;
        f = (int)o->norm[k] * in / 127;
        cv_rect(cx, ty, 2, in, T_LINE);
        if (o->neutral[k] >= 0) {
            int z = (int)o->neutral[k] * in / 127, lo = f < z ? f : z, hi = f < z ? z : f;
            if (hi > lo) cv_rect(cx, ty + in - hi, 2, hi - lo, c);
            cv_rect(cx - 3, ty + in - z, 8, 1, T_MID);
        } else if (f) cv_rect(cx, ty + in - f, 2, f, c);
        if (o->orig[k] && o->orig[k] - 1 != o->neutral[k]) {       /* the original (preset value / default): a notch each side of the handle */
            int oz = (int)(o->orig[k] - 1) * in / 127;
            cv_rect(cx - 15, ty + in - oz, 6, 2, T_TEXT);       /* (outside the handle: it sits on the value, the notch stays visible when the value is the original) */
            cv_rect(cx + 10, ty + in - oz, 6, 2, T_TEXT);
        }
        uxl_pcp_hdl(o, hot, k, cx, ty + in - f);
    }
}
/* HARM pages: an octave of keys (the root lit, its handle on the key; root<0: no handle), and the four durations as blocks */
static void uxl_pcp_dc_keys(int x, int y, int w, int h, const uxl_pcp_t *o, unsigned hot, int rootk)
{
    static const uint8_t WH[7] = {0, 2, 4, 5, 7, 9, 11}, BL[5] = {1, 3, 6, 8, 10};
    int root = rootk >= 0 ? ((int)o->norm[rootk] * 11 + 63) / 127 : -1, i, kw = (w - 28) / 7, x0 = x + 14, top = y + 8, kh = h - 16;
    uint16_t lit = rootk >= 0 ? uxl_pcp_dc(o, rootk) : T_MID, pale = ux_mix(T_SURF, T_TEXT, 30);
    for (i = 0; i < 7; i++) cv_rrect(x0 + i * kw + 1, top, kw - 2, kh, 3, WH[i] == root ? lit : pale, T_SURF);
    for (i = 0; i < 5; i++) {
        int bx = x0 + (BL[i] < 5 ? (BL[i] + 1) / 2 : (BL[i] + 2) / 2) * kw - kw / 4 - (BL[i] == 3 ? 0 : 0);
        if (BL[i] > 5) bx = x0 + ((BL[i] - 6) / 2 + 4) * kw - kw / 4;
        cv_rrect(bx, top, kw / 2 + 1, kh * 6 / 10, 2, BL[i] == root ? lit : T_BG, T_SURF);
    }
    if (root >= 0) {
        int wi = -1, bi = -1, cx;
        for (i = 0; i < 7; i++) if (WH[i] == root) wi = i;
        for (i = 0; i < 5; i++) if (BL[i] == root) bi = i;
        if (wi >= 0) cx = x0 + wi * kw + kw / 2;
        else { cx = x0 + (root < 5 ? (root + 1) / 2 : (root - 6) / 2 + 4) * kw; (void)bi; }
        uxl_pcp_hdl(o, hot, rootk, cx < 22 ? 22 : cx > 217 ? 217 : cx, wi >= 0 ? top + kh - 12 : top + kh * 3 / 10);
    }
}
static void uxl_pcp_dc_dur(int x, int y, int w, int h, const uxl_pcp_t *o, unsigned hot)
{
    int k, bx = x + 22, cy = y + h / 2;
    (void)w;
    for (k = 0; k < 4; k++) {
        int bw = 14 + (int)o->norm[k] * 30 / 127;
        uint16_t c = uxl_pcp_dc(o, k);
        cv_rrect(bx, cy - 12, bw, 24, UXL_DC_R, ux_mix(T_SURF, c, 85), T_SURF);   /* (55 % read as a dull teal next to the cyan handle) */
        uxl_pcp_hdl(o, hot, k, bx + bw / 2 < 22 ? 22 : bx + bw / 2 > 217 ? 217 : bx + bw / 2, cy - 22 < y + 12 ? y + 12 : cy - 22);
        bx += bw + 12;
    }
}
/* ---- the picture of an engine behind the graphics of its SOUND pages (owner 2026-12-05): a tint and a background in the
 * graph panel only. The ink stays cyan / white, the engine chip stays, MONO and GREY (no hue to spare) and every engine
 * without a picture keep the plain panel. Few rects, no per-pixel work: rows of a gradient, a glow as eight stacked
 * ellipses, sparse dots from a hash. uxl_eng_style is set by the page painter (0 none, else 1 + the picture) ---- */
static int uxl_pcp_engine_case(unsigned eng);
static uint8_t uxl_eng_style;
static uint16_t uxl_eng_rgb(unsigned r, unsigned g, unsigned b) { return (uint16_t)(((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3)); }
static uint32_t uxl_eng_hash(uint32_t x, uint32_t y, uint32_t s)
{
    uint32_t h = x * 7919u + y * 104729u + s * 15485863u;
    h ^= h >> 13; h *= 2654435761u; h ^= h >> 16;
    return h;
}
static uint32_t uxl_eng_isqrt(uint32_t v)
{
    uint32_t r = 0, b = 1u << 30;
    while (b > v) b >>= 2;
    while (b) { if (v >= r + b) { v -= r + b; r = (r >> 1) + b; } else r >>= 1; b >>= 2; }
    return r;
}
/* 0 none, else 1 + the picture: ANALOG 0, PHYS 1, SEM 2, HADES 3, DRONE 4, ENSEMBLE 5, NOISE 6 (by uxl_pcp_engine_case) */
static unsigned uxl_eng_style_of(unsigned engine)
{
    static const int8_t PIC[7] = {0, 6, 2, 3, 1, 4, 5};       /* the cases of uxl_pcp_engine_case: 0 ANALOG, 1 NOISE, 2 SEM, 3 HADES, 4 PHYS, 5 DRONE, 6 ENSEMBLE */
    int c = uxl_pcp_engine_case(engine);
    return c >= 0 && c < 7 && PIC[c] >= 0 ? (unsigned)PIC[c] + 1u : 0u;
}
static int uxl_eng_plain(void) { return ux.mono || ux.key == ux.text; }
/* one row of the panel: x0..x0+w, y; the corner rows are inset so the rounded panel keeps its shape */
static void uxl_eng_row(int x, int y, int w, int h, int row, uint16_t c)
{
    int r = row < h - 1 - row ? row : h - 1 - row, in = r < 1 ? 5 : r < 2 ? 3 : r < 3 ? 2 : r < 4 ? 1 : 0;
    cv_rect(x + 1 + in, y + row, w - 2 - 2 * in, 1, c);
}
#ifdef UXL_ENG_BG_TEST
static uint8_t uxl_eng_bg_off;                                /* tests only: the same page without the picture */
#endif
static void uxl_pcp_eng_bg(unsigned engine, int x, int y, int w, int h)
{
#if PHYS_PICS
    const unsigned model = engine >> 8;                          /* (UXL_BG) */
    engine &= 255u;
#endif
    unsigned st = uxl_eng_style_of(engine);                /* of the track the panel or row shows, whichever painter draws it */
#ifdef UXL_ENG_BG_TEST
    if (uxl_eng_bg_off) return;
#endif
    if (!st || uxl_eng_plain()) return;
    st--;
#if PHYS_PICS
    /* PHYS: from the engine's green at the top into a colour of the MODEL, and the lines in the model's way. Colour; half waves of the
     * first line, how many more from line to line; height (of 64 panel rows), how much more from line to line; the grid (wide: buckets) */
    static const uint8_t PHYS_LOOK[6][8] = {
        {22, 92, 26, 1, 1, 5, 0, 3},                        /* MODAL: partials, leaf green */
        {104, 92, 8, 1, 0, 4, 0, 3},                        /* STRNG: swinging strings, straw yellow */
        {100, 40, 26, 1, 0, 2, 3, 3},                       /* MEMB: a skin pushed up, clay */
        {4, 74, 108, 2, 1, 4, 0, 3},                        /* SYMP: strings against each other, sea */
        {74, 40, 140, 2, 0, 6, 0, 14},                      /* BBD: buckets, violet */
        {130, 28, 92, 4, 0, 6, 0, 14},                      /* B.LOOP: buckets, again and again, berry */
    };
    const uint8_t *const lk = PHYS_LOOK[model % 6u];
#endif
    static const uint8_t TOP[7][3] = {{30, 22, 12}, {18, 26, 8}, {12, 14, 46}, {30, 10, 14}, {4, 22, 28}, {30, 14, 32}, {18, 16, 34}};
    static const uint8_t BOT[7][3] = {{52, 38, 20}, {40, 56, 16}, {26, 30, 92}, {64, 20, 26}, {10, 60, 66}, {56, 26, 52}, {50, 46, 90}};
    static const uint8_t GLW[7][3] = {{210, 150, 60}, {0, 0, 0}, {0, 0, 0}, {255, 60, 50}, {110, 220, 200}, {0, 0, 0}, {0, 0, 0}};
    const int str = ux.light ? 20 : 62;                          /* how far the panel moves from its own colour toward the picture */
    const int gcx = x + w / 2, gcy = st == 4u ? y + h * 2 / 5 : st == 3u ? y + h : y + h * 3 / 5;
    const int grx = st == 4u ? 64 : st == 3u ? 100 : 80, gry = st == 4u ? h * 2 / 3 : st == 3u ? h * 3 / 5 : h / 2;
    const int gpc = ux.light ? 14 : (st == 3u ? 22 : st == 0u ? 24 : 26);
    const int has_glow = GLW[st][0] != 0;
    for (int row = 1; row < h - 1; row++) {
        int t = row * 100 / (h - 1);
        uint16_t a = uxl_eng_rgb(TOP[st][0], TOP[st][1], TOP[st][2]), b = uxl_eng_rgb(BOT[st][0], BOT[st][1], BOT[st][2]);
#if PHYS_PICS
        if (st == 1u) b = uxl_eng_rgb(lk[0], lk[1], lk[2]);
#endif
        uint16_t base = ux_mix(T_SURF, ux_mix(a, b, st == 3u ? t * t / 100 : t), str);
        uxl_eng_row(x, y, w, h, row, base);
        if (has_glow) {
            int dy = y + row - gcy;
            if (dy < 0) dy = -dy;
            if (dy < gry) {
                int half = grx * (int)uxl_eng_isqrt((uint32_t)(gry * gry - dy * dy)) / gry;
                uint16_t gc = uxl_eng_rgb(GLW[st][0], GLW[st][1], GLW[st][2]);
                for (int k = 1; k <= 8; k++) {
                    int hw = half * (9 - k) / 8, x0 = gcx - hw, x1 = gcx + hw;
                    if (x0 < x + 4) x0 = x + 4;
                    if (x1 > x + w - 4) x1 = x + w - 4;
                    if (x1 > x0 && row > 3 && row < h - 4) cv_rect(x0, y + row, x1 - x0, 1, ux_mix(base, gc, gpc * k / 8));
                }
            }
        }
    }
    {   /* the details of each picture: the way the engine works, in a form of its own (owner 2026-12-06: the six had to differ by more than hue) */
        uint16_t ink;
        const int lt = ux.light;
        switch (st) {
        case 0: { /* ANALOG: a sawtooth trace on the scope, the ticks of a meter along the bottom */
            const int ym = y + h / 2, am = h / 5;
            ink = ux_mix(T_SURF, uxl_eng_rgb(240, 190, 100), lt ? 20 : 27);
            for (int xx = x + 8; xx + 22 < x + w - 6; xx += 22) {
                cv_line(xx, ym + am, xx + 22, ym - am, ink);
                cv_line(xx + 22, ym - am, xx + 22, ym + am, ink);
            }
            for (int xx = x + 8; xx < x + w - 6; xx += 12) cv_rect(xx, y + h - 9, 1, (xx - x) % 36 == 8 ? 6 : 3, ink);
            break;
        }
        case 1:   /* PHYS: strings between two posts, each with a standing wave */
            ink = ux_mix(T_SURF, uxl_eng_rgb(190, 225, 120), lt ? 20 : 30);
#if PHYS_PICS
            ink = ux_mix(T_SURF, uxl_eng_rgb(lk[0] + 115, lk[1] + 115, lk[2] + 115), lt || h < 40 ? 20 : 32);   /* (a row has text on them) */
            for (int j = 1; j <= 5; j++) {
                const int yj = y + h * j / 6, gr = lk[7], k = lk[3] + lk[4] * (j - 1);
                const int amp = (lk[5] + lk[6] * (j - 1)) * h / 64, sg = (j & 2) && !lk[6] ? 1 : -1;
                int ya = yj;
                cv_rect(x + 5, yj - 4, 2, 9, ink);
                cv_rect(x + w - 7, yj - 4, 2, 9, ink);
                for (int xx = x + 8; xx < x + w - 10; xx += gr) {
                    const int yy = yj + sg * amp * uxl_sin(180 * k * (xx - x - 8) / (w - 18)) / 256;
                    cv_rect(xx, ya < yy ? ya : yy, 1, (ya < yy ? yy - ya : ya - yy) + 1, ink);
                    cv_rect(xx, yy, xx + gr > x + w - 8 ? x + w - 8 - xx : gr, 1, ink);
                    ya = yy;
                }
            }
            break;
#endif
            for (int j = 1; j <= 5; j++) {
                const int yj = y + h * j / 6, amp = 2 + (j & 1) * 2, sg = (j & 2) ? 1 : -1;
                cv_rect(x + 5, yj - 4, 2, 9, ink);
                cv_rect(x + w - 7, yj - 4, 2, 9, ink);
                for (int xx = x + 8; xx < x + w - 10; xx += 3)
                    cv_rect(xx, yj + sg * amp * uxl_sin(180 * (xx - x - 8) / (w - 18)) / 256, 3, 1, ink);
            }
            break;
        case 2: { /* SEM: the graticule of a scope and a triangle trace over it */
            const int ym = y + h / 2, am = h / 4;
            ink = ux_mix(T_SURF, uxl_eng_rgb(150, 170, 255), lt ? 18 : 24);
            for (int xx = x + 28; xx < x + w - 6; xx += 28) cv_rect(xx, y + 5, 1, h - 10, ink);
            for (int yy = y + 22; yy < y + h - 5; yy += 22) cv_rect(x + 6, yy, w - 12, 1, ink);
            ink = ux_mix(T_SURF, uxl_eng_rgb(150, 170, 255), lt ? 18 : 27);
            for (int xx = x + 8; xx + 28 < x + w - 6; xx += 28) {
                cv_line(xx, ym, xx + 7, ym - am, ink);
                cv_line(xx + 7, ym - am, xx + 21, ym + am, ink);
                cv_line(xx + 21, ym + am, xx + 28, ym, ink);
            }
            break;
        }
        case 3:   /* HADES: flame tongues from the bottom, sparks above them */
            ink = ux_mix(T_SURF, uxl_eng_rgb(235, 80, 60), lt ? 12 : 17);
            for (uint32_t i = 0; i < 5u; i++) {
                int tc = x + w * (int)(2u * i + 1u) / 10 + (int)(uxl_eng_hash(i, 7, 3) % 9u) - 4;
                int th = h * (36 + (int)(uxl_eng_hash(i, 8, 3) % 34u)) / 100;
                for (int r = 0; r < th; r += 2) {
                    int hw = 1 + 10 * (th - r) / th;
                    cv_rect(tc - hw, y + h - 5 - r, 2 * hw, 2, ink);
                }
            }
            ink = ux_mix(T_SURF, uxl_eng_rgb(255, 150, 120), lt ? 26 : 40);
            for (uint32_t i = 0; i < 26u; i++) {
                uint32_t hx = uxl_eng_hash(i, 1, 3), hy = uxl_eng_hash(i, 2, 3);
                int sx = x + 7 + (int)(hx % (uint32_t)(w - 14)), r = (int)(hy % (uint32_t)(h - 12)), sy = y + h - 8 - r * r / (h - 12);
                cv_rect(sx, sy, 1, 3, ink);
            }
            break;
        case 4: { /* DRONE: rings of a halo over a horizon, its reflection below, a few stars */
            const int hy = y + h * 3 / 5, cx = x + w / 2, cy = y + h * 2 / 5;
            ink = ux_mix(T_SURF, uxl_eng_rgb(230, 240, 255), lt ? 26 : 29);
            for (uint32_t i = 0; i < 12u; i++) {
                uint32_t sx = uxl_eng_hash(i, 5, 4), sy = uxl_eng_hash(i, 6, 4);
                cv_rect(x + 8 + (int)(sx % (uint32_t)(w - 16)), y + 6 + (int)(sy % (uint32_t)(h * 2 / 5)), 1, 1, ink);
            }
            ink = ux_mix(T_SURF, uxl_eng_rgb(110, 220, 200), lt ? 22 : 30);
            for (int ring = 0; ring < 3; ring++) {
                const int rx = 34 + ring * 26, ry = h * (22 + ring * 12) / 100;
                int prev = rx;
                for (int dy = -ry; dy <= ry; dy++) {
                    int half = rx * (int)uxl_eng_isqrt((uint32_t)(ry * ry - dy * dy)) / ry, yy = cy + dy, lo = half < prev ? half : prev, wd = (half > prev ? half - prev : prev - half) + 1;
                    prev = half;
                    if (yy < y + 3 || yy > hy || cx + lo + wd > x + w - 4 || cx - lo - wd < x + 4) continue;
                    cv_rect(cx + lo, yy, wd, 1, ink);
                    cv_rect(cx - lo - wd + 1, yy, wd, 1, ink);
                }
            }
            cv_rect(x + 6, hy, w - 12, 1, ink);
            for (int j = 1; j <= 3; j++) if (hy + j * 5 < y + h - 1) cv_rect(x + 30 + j * 12, hy + j * 5, w - 60 - j * 24, 1, ink);   /* inside a low row too */
            break;
        }
        case 6: { /* NOISE (owner 2026-12-12: a colour and a picture of its own): ash lavender; wind, slanted streaks across the panel,
                   * and the dust it carries, grains strewn over it */
            ink = ux_mix(T_SURF, uxl_eng_rgb(190, 184, 240), lt ? 22 : 40);
            for (uint32_t i = 0; i < 9u; i++) {           /* each inside the panel, the low rows of the MIXER too */
                const int len = 18 + (int)(uxl_eng_hash(i, 6, 6) % 26u), dy = len / 3 + 3, room = h - 8 - dy;
                if (room < 1) continue;
                const int sx = x + 4 + (int)(uxl_eng_hash(i, 4, 6) % (uint32_t)(w - 8 - len)), sy = y + 4 + (int)(uxl_eng_hash(i, 5, 6) % (uint32_t)room);
                cv_line(sx, sy, sx + len, sy + dy - 1, ink);
                if (i & 1u) cv_line(sx + 4, sy + 3, sx + len * 2 / 3, sy + dy, ink);
            }
            ink = ux_mix(T_SURF, uxl_eng_rgb(220, 216, 250), lt ? 24 : 34);
            for (uint32_t i = 0; i < 110u; i++) {
                const uint32_t hx = uxl_eng_hash(i, 1, 6), hy = uxl_eng_hash(i, 2, 6);
                const int sx = x + 6 + (int)(hx % (uint32_t)(w - 12)), sy = y + 4 + (int)(hy % (uint32_t)(h - 8));
                if (sy < y + 3 || sy > y + h - 4) continue;
                cv_rect(sx, sy, 1 + (uxl_eng_hash(i, 3, 6) % 9u == 0u), 1, ink);
            }
            break;
        }
        default: { /* ENSEMBLE: a swarm in three clusters, a few bigger members */
            const int cxs[3] = {w * 22 / 100, w * 55 / 100, w * 82 / 100}, cys[3] = {h * 45 / 100, h * 62 / 100, h * 38 / 100};
            ink = ux_mix(T_SURF, uxl_eng_rgb(210, 120, 215), lt ? 34 : 58);
            for (uint32_t i = 0; i < 110u; i++) {
                const uint32_t c = uxl_eng_hash(i, 9, 5) % 3u;
                int dx = (int)(uxl_eng_hash(i, 1, 5) % 31u) + (int)(uxl_eng_hash(i, 2, 5) % 31u) - 30;
                int dy = (int)(uxl_eng_hash(i, 3, 5) % 17u) + (int)(uxl_eng_hash(i, 4, 5) % 17u) - 16;
                int sz = 1 + (uxl_eng_hash(i, 5, 5) % 7u == 0u) + (uxl_eng_hash(i, 6, 5) % 19u == 0u);
                int sx = cxs[c] + dx, sy = cys[c] + dy;
                if (sx < 6 || sx > w - 8 || sy < 4 || sy > h - 7) continue;
                cv_rect(x + sx, y + sy, sz, sz, ink);
            }
            break;
        }
        }
    }
}
static void uxl_pcp_graphics(unsigned kind, const uxl_pcp_t *o, unsigned hot)
{
    const int S0 = UXL_PCP_Y0, S1 = UXL_PCP_Y1;
    const int PX = UXL_PCP_PX, PY = UXL_PCP_PY, PW = UXL_PCP_PW, PH = uxl_pcp_ph(o);
    int i;
    uxl_dc_panel(PX, PY, PW, PH);
    switch (kind) {
    case UXL_PCP_BARS:
        if (!strcmp(o->l[0], "WAVE") && !strcmp(o->l[1], "DTN")) uxl_pcp_dc_osc(PX, PY, PW, PH, o, hot);
        else if (!strcmp(o->l[0], "VCE") && !strcmp(o->l[1], "GLD")) uxl_pcp_dc_voice(PX, PY, PW, PH, o, hot);
        else if (!strcmp(o->l[1], "ROOT") && !o->en[1]) uxl_pcp_dc_keys(PX, PY, PW, PH, o, hot, 1);
        else if (!strcmp(o->l[0], "MODE")) uxl_pcp_dc_keys(PX, PY, PW, PH, o, hot, -1);
        else if (!strcmp(o->l[0], "DUR")) uxl_pcp_dc_dur(PX, PY, PW, PH, o, hot);
        else uxl_pcp_dc_bars(PX, PY, PW, PH, o, hot);
        break;
    case UXL_PCP_TEMPO:
        uxl_pcp_dc_tempo(PX, PY, PW, PH, o, hot);
        break;
    case UXL_PCP_ARP:
        uxl_pcp_dc_arp(PX, PY, PW, PH, o, hot);
        break;
    default: {                                             /* ARP MORE: swing offsets, probability dots, hold bar (panel and hairline of language C) */
        uint16_t c0 = uxl_pcp_c(hot, 0, 0), c1 = uxl_pcp_c(hot, 1, 1), c2 = uxl_pcp_c(hot, 2, 2);
        int sw = (int)o->norm[0] * 18 / 127, on = 1 + (int)o->norm[1] * 8 / 127, held = o->t[2][0] != 'O';
        uxl_dc_vguide(118, S0 - 4 + 8, S1 - S0 + 8 - 16);
        for (i = 0; i < 4; i++) cv_rect(16 + i * 24 + ((i & 1) ? sw : 0), S0 + 4, 6, 22, c0);
        for (i = 0; i < 8; i++) {
            int x = 18 + i * 11, y = S1 - 14;
            if (i < on) cv_rect(x, y, 7, 7, c1); else cv_frame(x, y, 7, 7, c1);
        }
        cv_rect(140, S0 + 20, 8, 30, c2);
        cv_rect(140, S0 + 20, held ? 80 : 24, 8, c2);
        if (held) cv_text(148, S0 + 40, &AF_S, "HOLD", T_MID);
        break;
    }
    }
}

/* ---- SOUND page 1 per engine (ANALOG, PHYS by model, SEM, HADES, DRONE, ENSEMBLE): the graphics of the approved drafts ---- */
#define PSP0 UXL_PCP_Y0
#define PSP1 UXL_PCP_Y1
static void uxl_pcp_g_filter(int x,int w,int type,unsigned cut,unsigned res,uint16_t c)
{   /* LP(0) BP(1) HP(2) notch(3): knee by CUT, buckel by RES */
    int top=PSP0+16,bot=PSP1-6,kn=x+14+(int)cut*(w-44)/127,bump=3+(int)res*24/127,mid=(top+bot)/2;
    if(type==0){cv_line_t(x,top,kn-9,top,c,2);cv_line_t(kn-9,top,kn-3,top-bump,c,2);cv_line_t(kn-3,top-bump,kn+3,top+1,c,2);cv_line_t(kn+3,top+1,kn+18,bot,c,2);cv_line_t(kn+18,bot,x+w,bot,c,2);}
    else if(type==2){cv_line_t(x,bot,kn-18,bot,c,2);cv_line_t(kn-18,bot,kn-3,top+1,c,2);cv_line_t(kn-3,top+1,kn+3,top-bump,c,2);cv_line_t(kn+3,top-bump,kn+9,top,c,2);cv_line_t(kn+9,top,x+w,top,c,2);}
    else if(type==3){cv_line_t(x,top,kn-18,top,c,2);cv_line_t(kn-18,top,kn-3,bot-4,c,2);cv_line_t(kn-3,bot-4,kn+3,bot-4,c,2);cv_line_t(kn+3,bot-4,kn+18,top,c,2);cv_line_t(kn+18,top,x+w,top,c,2);}
    else{cv_line_t(x,bot,kn-20,bot,c,2);cv_line_t(kn-20,bot,kn-4,mid-bump/2,c,2);cv_line_t(kn-4,mid-bump/2,kn+4,mid-bump/2,c,2);cv_line_t(kn+4,mid-bump/2,kn+20,bot,c,2);cv_line_t(kn+20,bot,x+w,bot,c,2);}
}
static void uxl_pcp_g_env(int x,unsigned a,unsigned r,uint16_t c)
{
    int top=PSP0+8,bot=PSP1-6,aa=8+(int)a*40/127,rr=8+(int)r*40/127,hold=24;
    cv_line_t(x,bot,x+aa,top,c,2);cv_line_t(x+aa,top,x+aa+hold,top,c,2);
    cv_line_t(x+aa+hold,top,x+aa+hold+rr/3,top+(bot-top)*3/5,c,2);cv_line_t(x+aa+hold+rr/3,top+(bot-top)*3/5,x+aa+hold+rr,bot,c,2);
}
static void uxl_pcp_g_sine(int x0,int x1,int cy,int amp,int cycles,int ph,uint16_t c)
{
    int px=x0,py=cy;
    for(int x=x0;x<=x1;x+=2){int a=ph+(x-x0)*360*cycles/(x1-x0);int y=cy-amp*uxl_sin(a)/256;if(x>x0)cv_line_t(px,py,x,y,c,2);px=x;py=y;}
}
static int uxl_pcp_engine_case(unsigned eng)
{
    return eng == 0u ? 0 : eng == ENGI_NOISE ? 1 : eng == ENGI_PHYS ? 4 : eng == ENGI_SEM ? 2 : eng == ENGI_HADES ? 3 : eng == ENGI_DRONE ? 5 : eng == ENGI_ENSEMBLE ? 6 : -1;
}
static void uxl_pcp_engine(int e, const uxl_pcp_t *o, unsigned hot)
{
    unsigned nv[4];
    const char (*t)[20] = o->t;
    int cy = (PSP0 + PSP1) / 2;
    for (int k = 0; k < 4; k++) nv[k] = o->norm[k];
    (void)cy;
    uxl_dc_panel(UXL_PCP_PX,UXL_PCP_PY,UXL_PCP_PW,uxl_pcp_ph(o));
    if(e<=5&&e!=0&&e!=1)uxl_dc_vguide(118,PSP0+4,PSP1-PSP0-8);
    if(e==0||e==1){uxl_pcp_dc_knobs(UXL_PCP_PX,UXL_PCP_PY,UXL_PCP_PW,uxl_pcp_ph(o),o,hot);return;}
    switch(e){
    case 0:case 1:  /* ANALOG (e=0), NOISE (e=1): the knobs (above) */
        uxl_pcp_g_filter(14,94,0,nv[0],nv[1],uxl_pcp_c(hot,0,1));uxl_pcp_g_env(132,nv[2],nv[3],uxl_pcp_c(hot,2,3));break;
    case 2:{        /* SEM: the filter TYPE (SEM MODE) picks BP or HP alone; with TYPE STATE the STATE knob morphs LP (0) - notch (64) - HP (127). VINT = pitch wobble */
        int ft=(int)TSEL->p[P_FTYPE],ty=ft==1?1:ft==2?2:nv[2]<32u?0:nv[2]<96u?3:2;
        uxl_pcp_g_filter(14,94,ty,nv[0],nv[1],uxl_pcp_c(hot,0,1));
        cv_text(128,PSP0,&AF_S,ty==0?"LP":ty==1?"BP":ty==3?"NOTCH":"HP",uxl_pcp_c(hot,2,2));
        uxl_pcp_g_sine(132,226,cy+6,4+(int)nv[3]*16/127,3,0,uxl_pcp_c(hot,3,3));break;}
    case 3:{        /* HADES: DRV clips the wave (top), BODY = low shelf at 120 Hz (bottom) */
        int amp=18,clip=amp-(int)nv[2]*(amp-4)/127,wy=PSP0+19;
        uxl_pcp_g_filter(14,94,0,nv[0],nv[1],uxl_pcp_c(hot,0,1));
        int px=132,py=wy;
        for(int x=132;x<=226;x+=2){int a=(x-132)*720/94;int y=uxl_sin(a)*amp/256;if(y>clip)y=clip;if(y<-clip)y=-clip;if(x>132)cv_line_t(px,py,x,wy-y,uxl_pcp_c(hot,2,2),2);px=x;py=wy-y;}
        {int sy=PSP1-14,lift=2+(int)nv[3]*14/127,sx=132,ex=226;
         uint16_t c=uxl_pcp_c(hot,3,3);cv_line_t(sx,sy-lift,sx+26,sy-lift,c,2);cv_line_t(sx+26,sy-lift,sx+44,sy,c,2);cv_line_t(sx+44,sy,ex,sy,c,2);
         cv_rect(sx,sy+1,ex-sx,1,T_LINE);cv_text(sx+2,PSP1-8,&AF_S,"120",T_MID);}
        break;}
    case 4:{        /* PHYS, by model: 0 MODAL 1 STRNG 2 MEMB 3 SYMP */
        uint16_t cs=uxl_pcp_c(hot,0,1),cd=uxl_pcp_c(hot,2,2),cp=uxl_pcp_c(hot,3,3),c0=uxl_pcp_c(hot,0,0),c1=uxl_pcp_c(hot,1,1);
        int M=(int)TSEL->p[P_E0];
#if PHYS_PICS
        if(M>=PM_BBD){    /* WAVE with NOISE on it; TONE: the tilt below it and to the right; FDBK: the repeats, every other one down when inverted */
            int wy=PSP0+15,px=14,py=wy,fb=(int)nv[3]-64,inv=fb<0,h=26<<8;
            unsigned r=1;
            for(int x=14;x<=108;x+=2){
                int ph=((x-14)*512/47)&511,tri=ph<256?ph-128:383-ph,saw=ph/2-128,sq=ph<256?127:-127,w=(int)nv[0],y;
                y=w<42?(uxl_sin(ph*360/512-90)/2*(42-w)+tri*w)/42:w<85?(tri*(85-w)+saw*(w-42))/43:(saw*(127-w)+sq*(w-85))/42;
                r=r*1103515245u+12345u;
                y=(y*(160-(int)nv[1])+((int)(r>>16&255)-128)*(int)nv[1])/160;
                y=wy-y*13/128;if(x>14)cv_line_t(px,py,x,y,c0,2);px=x;py=y;}
            uxl_pcp_g_filter(132,94,0,nv[2],0,cd);
            fb=64-(inv?-fb:fb);fb=256-fb*fb/17;                  /* a repeat's share, Q8 */
            for(int i=0;i<10;i++){int hh=h>>9;if(hh<1)hh=1;cv_rect(16+i*10,inv&&(i&1)?PSP1-12:PSP1-12-hh,6,hh,i?cp:c1);h=h*fb>>8;}
            break;
        }
#endif
        /* K1/K2 (left) */
        if(M==0||M==2){   /* spectrum: positions by STRC (modal) or HARM (membrane: inharmonic -> harmonic), heights by BRIT */
            static const int DRUM[12]={100,159,214,230,265,292,300,331,342,363,380,398};
            cv_rect(12,PSP1-6,98,1,T_LINE);
            for(int n=1;n<=12;n++){
                int x;
                if(M==0)x=14+(n-1)*7+(int)nv[0]*(n*n-1)*7/(127*25);
                else{int ih=(DRUM[n-1]-100)*7/50+0,hm=(n-1)*7*2/1;x=14+(ih*(127-(int)nv[0])+hm*(int)nv[0])/127;}
                if(x>106)break;
                int hh=52-(n-1)*(52-4)/11*(127-(int)nv[1])/127;if(hh<4)hh=4;
                cv_rect(x,PSP1-7-hh,3,hh,cs);}
        } else if(M==1){  /* string: STRC low = curved bridge (buzz at the end), high = stiffness (shorter waves at the end); BRIT = tilt below */
            int wy=PSP0+16,px=14,py=wy,strc=(int)nv[0];
            for(int x=14;x<=108;x+=2){int d=x-14;int a=d*360*2/94;
                if(strc>=32)a+=(strc-32)*d*d/2400; int y=wy-14*uxl_sin(a)/256;
                if(strc<32&&d>66){y+=((d&2)?1:-1)*(32-strc)/5;}
                if(x>14)cv_line_t(px,py,x,y,c0,2);px=x;py=y;}
            for(int n=1;n<=8;n++){int hh=22-(n-1)*(22-3)/7*(127-(int)nv[1])/127;if(hh<3)hh=3;cv_rect(18+n*10,PSP1-7-hh,6,hh,c1);}
            cv_rect(12,PSP1-6,98,1,T_LINE);
        } else {          /* SYMP: K1 CHRD = pitches of the 3 sympathetic strings above the note, K2 BRIT = tilt */
            int r=0;for(int i=0;i<7;i++)if(!strncmp(t[0],N_PHYS_CHORD[i],3))r=i;
            cv_rect(16,PSP0+30,60,2,c0);   /* the note */
            for(int i=0;i<PX_NSYMP;i++){int cents=PHYS_CHORDS[r][i];int y=PSP0+30-cents*26/1200;if(y<PSP0+2)y=PSP0+2;cv_rect(24+i*12,y,44-i*12,2,c0);}
            cv_text(82,PSP0+24,&AF_S,t[0],hot==0?T_TEXT:T_MID);
            for(int n=1;n<=8;n++){int hh=18-(n-1)*(18-3)/7*(127-(int)nv[1])/127;if(hh<3)hh=3;cv_rect(18+n*10,PSP1-7-hh,6,hh,c1);}
            cv_rect(12,PSP1-6,98,1,T_LINE);
        }
        /* K3 DAMP: decay (right top) */
        {int wy=PSP0+14,px=132,py=wy;for(int x=132;x<=228;x+=2){int d=x-132;int env=13*(100-d*(30+(int)nv[2]*70/127)/96)/100;if(env<1)env=1;int y=wy-env*uxl_sin(d*360*6/96)/256;if(x>132)cv_line_t(px,py,x,y,cd,2);px=x;py=y;}}
        /* K4 (right bottom) */
        if(M==2){          /* POS: centre -> rim on the drum head */
            int cx=180,cy=PSP1-14,R=13;
            for(int a=0;a<360;a+=6){int x=cx+(R*uxl_sin(a)+128)/256,y=cy-(R*uxl_sin(a+90)+128)/256;cv_rect(x,y,2,2,T_MID);}
            int mx=cx+(int)nv[3]*R/127;cv_rect(mx-3,cy-3,7,7,cp);
        } else if(M==3){   /* SYMP: how strongly the sympathetic strings ring along */
            for(int i=0;i<3;i++){int wy=PSP1-26+i*10,px=132,py=wy,amp=1+(int)nv[3]*4/127;
                for(int x=132;x<=228;x+=2){int y=wy-amp*uxl_sin((x-132)*360*(5+i)/96)/256;if(x>132)cv_line_t(px,py,x,y,cp,2);px=x;py=y;}}
        } else {           /* POS: strike / pluck point on the string */
            int sy=PSP1-14,mx=132+(int)nv[3]*94/127;cv_rect(132,sy,96,2,T_MID);cv_rect(mx-1,sy-12,3,26,cp);cv_rect(mx-5,sy+8,11,5,cp);
        }
        break;}
    case 5:{        /* DRONE: left COUPLE = links between cells, CHAR = wave shape; right DRIFT = wander band, TONE = highs in the spectrum */
        uint16_t cc=uxl_pcp_c(hot,0,0),ch=uxl_pcp_c(hot,1,1),cd=uxl_pcp_c(hot,2,2),ct=uxl_pcp_c(hot,3,3);
        for(int i=0;i<4;i++){int x=22+i*25;if(i<3)cv_rect(x+4,PSP0+14-((1+(int)nv[0]*5/127)/2),21,1+(int)nv[0]*5/127,cc);cv_rect(x,PSP0+11,7,7,cc);}
        {int wy=PSP0+44,px=14,py=wy,amp=11;for(int x=14;x<=108;x+=2){int sv=uxl_sin((x-14)*360*2/94);sv=sv*(256+(int)nv[1]*7)/256;if(sv>256)sv=256;if(sv<-256)sv=-256;int y=wy-amp*sv/256;if(x>14)cv_line_t(px,py,x,y,ch,2);px=x;py=y;}}
        {int cy2=PSP0+17,band=2+(int)nv[2]*14/127;cv_rect(130,cy2-band,96,1,T_MID);cv_rect(130,cy2+band,96,1,T_MID);
         int px=130,py=cy2;for(int x=130;x<=226;x+=2){int d=x-130;int y=cy2-band*(uxl_sin(d*360/70)+uxl_sin(d*360/37+90))/512;if(x>130)cv_line_t(px,py,x,y,cd,2);px=x;py=y;}}
        {cv_rect(130,PSP1-6,96,1,T_LINE);for(int i=0;i<8;i++){int hh=24-i*(24-3)/7*(127-(int)nv[3])/127;if(hh<3)hh=3;cv_rect(134+i*11,PSP1-7-hh,7,hh,ct);}}
        break;}
    default:{       /* ENSEMBLE: voices spread by ENS, wet share by MIX, MORPH tilts */
        uint16_t c=hot<4?T_TEXT:T_ACCENT;
        int spread=6+(int)nv[1]*100/127;
        for(int i=-3;i<=3;i++){int x=120+i*spread/3,h=(i==0)?(10+(127-(int)nv[3])*50/127):(6+(int)nv[3]*40/127);
            int tilt=(int)nv[0]*i*3/127;cv_rect(x-3,PSP1-4-h+tilt,6,h,c);}
        break;}
    }
}

/* names below the rails, the K keys under them; a named choice is a box, always showing its value */
/* PLAY: the status row sits under the K tags, where the NO EFFECT frame is: the frame takes the row (uxl_noeff_row, ui_uxl.c) */
static void uxl_pcp_foot(const uxl_pcp_t *o, unsigned hot, int show)
{
    int k;
    for (k = 0; k < 4; k++) {
        int cx = 36 + k * 56;
        uint16_t cc;
        if (!o->l[k][0]) continue;
        cc = o->blocked[k] ? T_DIM : (unsigned)k == hot ? T_TEXT : o->glob[k] ? T_THEME : T_ACCENT;
        const char *label = uxl_short_name(show && hot == (unsigned)k ? o->t[k] : o->l[k]);
        const aafont_t *face = text_w(&AF_M, label) <= 54 ? &AF_M : &AF_S;
        uxl_text_c(cx, 149 + CAP_IN(M, 15) - (face == &AF_M ? CAP_IN(M, 15) : CAP_IN(S, 15)),
                   face, label, cc);
        uxl_dc_ktag(cx, 167, (unsigned)k, o->glob[k], (unsigned)k == hot);
        if (o->en[k]) {                                    /* a named choice is a chip above its name, always showing its value */
            int w = text_w(&AF_M, o->t[k]) + 14;
            uxl_dc_chip(cx, 134, w < 44 ? 44 : w > 54 ? 54 : w, 16, o->t[k], o->blocked[k] ? T_DIM : uxl_dc_col(o->glob[k]));
        }
        if (o->noeff[k] && !ui.msg_t) {                    /* set, but the engine / the routes cannot use it: a muted frame under the K tag (never the page
                                                            * colour, never on the handle); a message takes the row for its time */
            const char *w = text_w(&AF_S, "NO EFFECT") + 6 <= 56 ? "NO EFFECT" : "NO FX";
            int ww = text_w(&AF_S, w) + 6;
            const int ny = 199 - UXL_STRIP_STATUS_UP - 3;  /* the status row's place, above the strip at y199, 3 px clear of it (flush it read as covering the strip's tabs) */
            uxl_dc_outline(cx - ww / 2, ny, ww, 11, T_MID, T_BG);
            uxl_text_c(cx, ny + CAP_IN(S, 11), &AF_S, w, T_MID);
            if (uxl.play) uxl_noeff_row = 1;
        }
    }
    if (!uxl.play && !o->l[3][0] && !ui.home && cur_page()->fam == FAM_GLO) {   /* BUILD's GLO pages, K4 free: where the MENU is
                                                         * (round 3: novices looked for the display and MIDI settings here) */
        uxl_text_c(204, 149 + CAP_IN(M, 18), &AF_M, "MENU", T_TEXT);   /* (60 cm rule 2026-12-18: the normal face) */
        uxl_text_c(204, 167 + CAP_IN(M, 18), &AF_M, "GLO x2", T_THEME);
    }
    if (!uxl.play && !o->l[2][0] && !ui.home && cur_page()->fam == FAM_SCL) {   /* BUILD [SEL]'s first page, K3 free: the chord is
                                                         * K3 of SEL SET (round 3: PLAY's first SEL page has CHORD, BUILD's not) */
        uxl_text_c(148, 149 + CAP_IN(M, 18), &AF_M, "CHORD", T_TEXT);  /* (60 cm rule 2026-12-18: the normal face) */
        uxl_text_c(148, 167 + CAP_IN(M, 18), &AF_M, "HOLD SEL", T_ACCENT);
    }
    if (!uxl.play && !o->en[2] && !o->en[3] && !ui.home && cur_page()->fam == FAM_EDIT) {   /* BUILD [EDIT]'s first page: how far the
                                                         * page with CUT is (round 3: PLAY's first EDIT page has CUT, BUILD's not) */
        uint8_t list[NPAGES];
        uint32_t i, n = uxl_build_family(FAM_EDIT, list), at = 0, fl = 0;   /* (the order SELECT turns through) */
        for (i = 0; i < n; i++) {
            if (list[i] == ui.page) at = i + 1u;
#if UXL_BUILD_PAGE_SETS
            if (ENGINES[TSEL->eng_req % NENGINES] == &ENG_ANALOG && str_eq(PAGES[list[i]].title, "EDIT 2")) fl = i + 1u;   /* (FILTER is hidden) */
#else
            if (str_eq(PAGES[list[i]].title, "FILTER")) fl = i + 1u;
#endif
        }
        if (at == 1u && fl > at) {
            char h[24];
            str_cpy(h, "CUT: SELECT +", sizeof h);   /* round 4: name the knob too (a novice followed the */
            fmt_int(h + str_len(h), (int32_t)(fl - at)); /* way and turned K1 = TYPE); EDIT 2 is {CUT RES DRV KTR}, FILTER {TYPE CUT RES KTR} */
            str_cpy(h + str_len(h), UXL_BUILD_PAGE_SETS ? " K1" : " K2", sizeof h - str_len(h));   /* (no comma: its tail is cut at y148) */
            uxl_text_r(232, 130 + CAP_IN(M, 18), &AF_M, h, T_TEXT);   /* (60 cm rule 2026-12-18: the normal face) */
        }
    }
}


/* ---- action pages: a mini keyboard with the HOLD chip, the verb on each action key (MOVE: LFO + D E F G, HARM: SEL + D E F G) ---- */
#define UXL_PCP_KB_Y 68       /* the keyboard row y68..96 */
#define UXL_PCP_VG0 100       /* the verb's graphic, y100..133 */
#define UXL_PCP_VG1 133
static int uxl_pcp_lfo(void) { return uxl_lfo_down(); }
static unsigned uxl_pcp_blink(void) { return (unsigned)(fm1_ms / 450u) & 1u; }
/* the pages with a HOLD chip: the blink phase is part of what they show while the key is not down */
static uint32_t uxl_pcp_blink_sig(void)
{
#if CARAVEL_STASIS2
    if (uxl.play && uxl_chorus_frame_on == 2u && song.g[G_RTYPE] == 3u)      /* SENDS with the HOLD FX keyboard */
        return (fm1_in.buttons & (1u << panel.btn[B_FX])) ? 7u + (fm1_in.notes & 0xFFFFFFu) * 3u : 1u + uxl_pcp_blink();
#endif
    if (!uxl.play || uxl.pv || uxl.lvl || uxl_chorus_frame_on) return 0u;
    if (uxl_pcp_lfo()) return 0u;
    if (uxl.area == UXL_MOVE && uxl_ev_group() >= 0) return 1u + uxl_pcp_blink();
    if (uxl.area == UXL_HARM && uxl_group_now() == 0u && ui.ly != LAYER_SCL) return 1u + uxl_pcp_blink();
    return 0u;
}
/* the four verb keys, read from the key state: index of the one that is down, -1 none */
static int uxl_pcp_pressed(const uint8_t keys[4])
{
    for (int i = 0; i < 4; i++)
        if (fm1_in.notes & (1u << keys[i])) return i;
    return -1;
}
static void uxl_pcp_verbs_kb(const char *hold2, const char *const verb[4], const uint8_t keys[4], int held)
{
    uxl_pc_hold_kb(UXL_PCP_KB_Y, hold2, 4, verb, held, (int)uxl_pcp_blink(), uxl_pcp_pressed(keys));
}
#if CARAVEL_ELASTIC_P1
static uint32_t uxl_pcp_spring_sig(void)
{
    const hp_er_t *row = &hp_er_track[song.sel];
    uint32_t sig = row->valid + (uint32_t)hp_el1.on * 257u;
    if (!hp_el1.on) return sig;
    for (unsigned k = 0; k < HP_ER_MAX; k++) {
        if (!(row->valid & (1u << k))) continue;
        const param_desc_t *d = track_desc(TSEL, row->id[k]);
        if (!d) continue;
        sig = sig * 33u + row->id[k] + (uint32_t)row->spring[k].paused * 65537u;
        sig = sig * 33u + uxl_slot_pos(d, row->spring[k].anchor);
        sig = sig * 33u + uxl_slot_pos(d, hp_elastic_p13_row_value(song.sel, k));
    }
    return sig;
}
static int uxl_pcp_springs(void)
{
    const hp_er_t *row = &hp_er_track[song.sel];
    if (!hp_el1.on || !row->valid) return 0;
    unsigned count = hp_er_count(row), column = 0;
    int width = 216 / (int)count;
    for (unsigned k = 0; k < HP_ER_MAX; k++) {
        if (!(row->valid & (1u << k))) continue;
        const param_desc_t *d = track_desc(TSEL, row->id[k]);
        if (!d) continue;
        int x0 = 12 + (int)column++ * width, y = 122;
        int anchor = x0 + uxl_slot_pos(d, row->spring[k].anchor) * (width - 10) / 127;
        int live = x0 + uxl_slot_pos(d, hp_elastic_p13_row_value(song.sel, k)) * (width - 10) / 127;
        cv_free_text(x0, 100, &AF_S, d->label, T_TEXT, T_BG, width - 4);
        cv_rect(x0, y, width - 6, 1, T_LINE);
        cv_frame(anchor - 2, y - 2, 5, 5, T_MID);
        int px = anchor, py = y;
        for (int link = 1; link <= 6; link++) {
            int x = anchor + (live - anchor) * link / 6;
            int yy = y + (link == 6 ? 0 : (link & 1) ? -3 : 3);
            cv_line(px, py, x, yy, T_ACCENT);
            px = x; py = yy;
        }
        cv_rect(live - 2, y - 2, 5, 5, T_TEXT);
        if (row->spring[k].paused) {
            cv_rect(x0 + 38, 112, 1, 5, T_TEXT);
            cv_rect(x0 + 41, 112, 1, 5, T_TEXT);
        }
    }
    return 1;
}
#endif
/* a handle of a verb page: kept inside x22..217 so that a rest handle and a turned one never touch the rails */
static void uxl_pcp_vh(const uxl_pcp_t *o, unsigned hot, int k, int x, int y)
{
    if (!o->l[k][0] || o->en[k]) return;
    uxl_pcp_hdl(o, hot, k, x < 22 ? 22 : x > 217 ? 217 : x, y);
}
static void uxl_pcp_verb_graphic(uint32_t ev, const uxl_pcp_t *o, unsigned hot)
{
    const int V0 = UXL_PCP_VG0, V1 = UXL_PCP_VG1, cy = (V0 + V1) / 2;
    uint16_t c0 = uxl_dc_col(0);
    int nv0 = o->en[0] ? -1 : (int)o->norm[0], nv1 = o->en[1] ? -1 : (int)o->norm[1];
    int nv2 = o->en[2] ? -1 : (int)o->norm[2], nv3 = o->en[3] ? -1 : (int)o->norm[3];
    uxl_dc_panel(8, V0 - 1, 224, V1 - V0 + 3);
    switch (ev) {
    case 0: {                                           /* RANDOM: BARS = how long the drift runs, DEPTH = how far it strays */
        int nb = nv0 < 0 ? 4 : 1 + nv0 * 7 / 127, i, dep = nv1 < 0 ? 30 : nv1 * 12 / 127;
        for (i = 0; i < 8; i++) {
            int x = 24 + i * 11;
            if (i < nb) cv_rrect(x, V0 + 4, 8, V1 - V0 - 6, 2, c0, T_SURF);
            else cv_rrect(x, V0 + 4, 8, V1 - V0 - 6, 2, T_LINE, T_SURF);
        }
        {
            int px = 126, py = cy, x;
            uint32_t r = 777u;
            uxl_dc_hguide(126, cy, 92);
            for (x = 126; x <= 218; x += 8) {
                int y;
                r = r * 1103515245u + 12345u;
                y = cy + ((int)((r >> 16) % 25u) - 12) * dep / 12;
                if (x > 126) uxl_dc_line(px, py, x, y, c0);
                px = x; py = y;
            }
        }
        uxl_pcp_vh(o, hot, 0, 24 + (nb - 1) * 11 + 4, cy);
        uxl_pcp_vh(o, hot, 1, 217, cy);
        break; }
    case 1: {                                           /* JOURNEY: waypoints joined by a path; WAIT = the dash under the last stop */
        static const int8_t WY[6] = {22, 8, 26, 4, 20, 12};
        int i, px = 0, py = 0, wl = nv2 < 0 ? 20 : 6 + nv2 * 30 / 127;
        for (i = 0; i < 6; i++) {
            int x = 30 + i * 32, y = V0 + 3 + WY[i] * (V1 - V0 - 14) / 26;
            if (i) uxl_dc_line(px, py, x, y, c0);
            uxl_disc(x, y, 3, c0);
            px = x; py = y;
        }
        uxl_dc_hguide(158, V1 - 5, 40);
        cv_line_t(158, V1 - 5, 158 + wl > 198 ? 198 : 158 + wl, V1 - 5, c0, 2);
        uxl_pcp_vh(o, hot, 2, 158 + wl, V1 - 5);
        break; }
    case 2: {                                           /* ELASTIC: a spring that is pulled, returns and overshoots (PULL, RETURN, RANGE, BOUNCE) */
#if CARAVEL_ELASTIC_P1
        if (uxl_pcp_springs()) break;
#endif
        int pull = nv0 < 0 ? 64 : nv0, ret = nv1 < 0 ? 64 : nv1, rng = nv2 < 0 ? 100 : nv2, bnc = nv3 < 0 ? 64 : nv3;
        int lim = 4 + rng * 11 / 127, px = 18, py = cy, x, hy = cy, ey = cy;
        uxl_dc_hguide(14, cy - lim, 204);
        uxl_dc_hguide(14, cy + lim, 204);
        for (x = 18; x <= 218; x += 2) {
            int d = x - 18, env = (pull * 14 / 127) * (100 - d * (20 + ret * 80 / 127) / 200) / 100, y;
            if (env < 0) env = 0;
            y = cy - env * uxl_sin(d * 360 * (1 + bnc * 5 / 127) / 200 + 90) / 256;
            if (y < cy - lim) y = cy - lim;
            if (y > cy + lim) y = cy + lim;
            if (x > 18) uxl_dc_line(px, py, x, y, c0);
            if (x == 26) hy = y;
            ey = y;
            px = x; py = y;
        }
        uxl_pcp_vh(o, hot, 0, 26, hy);
        uxl_pcp_vh(o, hot, 1, 217, ey);
        uxl_pcp_vh(o, hot, 2, 190, cy - lim);
        uxl_pcp_vh(o, hot, 3, 100, cy + lim);
        break; }
    default: {                                          /* PAIR: the morph between A (0 %) and B (100 %), on a ruler under it */
        int m = nv0 < 0 ? 64 : nv0, x, px = 20, py = cy;
        for (x = 20; x <= 218; x += 2) {
            int a = (x - 20) * 360 * 2 / 198, ya = (uxl_sin(a) > 0 ? 1 : -1) * 8, yb = uxl_sin(a) * 9 / 256, y;
            cv_rect(x, cy - ya, 1, 1, T_MID);
            cv_rect(x, cy + yb, 1, 1, T_MID);
            y = cy - (ya * (127 - m) + (-yb) * m) / 127;
            if (x > 20) uxl_dc_line(px, py, x, y, c0);
            px = x; py = y;
        }
        cv_text(14, V0, &AF_S, "A", T_MID);
        cv_text(220 - 6, V0, &AF_S, "B", T_MID);
        uxl_dc_hguide(30, V1 - 3, 180);
        uxl_pcp_vh(o, hot, 0, 30 + m * 180 / 127, V1 - 3);
        break; }
    }
}
/* a MOVE verb page (or any column page while LFO is held): the verbs on the keys, the verb's setup below */
static void uxl_pcp_verb(uint32_t ev, unsigned hot)
{
    const char *vb[4];
    uxl_pcp_t o;
    uint32_t b = UXL_EVB[ev], k;
    int held = uxl_pcp_lfo();
    memset(&o, 0, sizeof o);
    memset(o.live, 255, sizeof o.live);
    for (k = 0; k < 4u; k++) {
        char nm[16], val[24];
        int32_t f;
        uxl_ev_cap(b, k, nm, val);
        if (nm[0] == '-') continue;
        f = uxl_ev_frac(b, k);
        str_cpy(o.l[k], nm, sizeof o.l[k]);
        str_cpy(o.t[k], val, sizeof o.t[k]);
        o.norm[k] = (uint8_t)(f < 0 ? 0 : f * 127 / 76);
        o.neutral[k] = -1;
        o.en[k] = f < 0;
        o.n = (uint8_t)(k + 1u);
    }
    for (k = 0; k < 4u; k++) vb[k] = uxl_pc_word(uxl_ev_label(b, k));
    uxl_pc_lit = uxl_ev_lit(b);
    uxl_pcp_verbs_kb("LFO", vb, action_keys, held);
    uxl_pc_lit = 0u;
    uxl_pcp_verb_graphic(ev, &o, hot);
    uxl_pcp_foot(&o, hot, uxl.hot_t != 0);
}


/* HARM, chord page: ROOT (piano), CHORD (one slot per chord, the target lit), LEFT (bars left, 16 cells), LATCH; SEL + D E F G are PREV NEXT HOLD RESET */
static void uxl_pcp_harm(const uxl_tg_t tg[4], uint32_t n, unsigned hot)
{
    static const char *const hn[4] = {"PREV", "NEXT", "HOLD", "RST"};
    static const uint8_t HK[4] = {21, 23, 24, 26}, blk[12] = {0, 1, 0, 1, 0, 0, 1, 0, 1, 0, 1, 0}, bl2[3] = {1, 0, 1};
    uxl_tg_t t2[4];
    uxl_pcp_t o;
    uxl_hc_t hc;
    int held = ui.ly == LAYER_SCL, i;
    unsigned root = (unsigned)TSEL->p[P_ROOT] % 12u;
    memcpy(t2, tg, sizeof t2);
    t2[1].kind = t2[2].kind = 0;                          /* the chord and the countdown are not parameters */
    uxl_pcp_get(&o, t2, n);
    uxl_hc_get(&hc);
    if (!harm_has_key(TSEL)) {                            /* K1 turns the HARMONY key there: show that one, as global */
        root = harmony_key_root_eff() % 12u;
        str_cpy(o.l[0], "H ROOT", sizeof o.l[0]);
        str_cpy(o.t[0], N_NOTE[root], sizeof o.t[0]);
        o.norm[0] = (uint8_t)(root * 127u / 11u);
        o.live[0] = 255u;
        o.orig[0] = o.noeff[0] = 0;
        o.glob[0] = 1;
    }
    str_cpy(o.l[1], "CHORD", sizeof o.l[1]);
    str_cpy(o.l[2], "LEFT", sizeof o.l[2]);
    o.en[1] = 1;
    o.glob[1] = o.glob[2] = 1;
    if (hc.ok) {
        char nm[12];
        fmt_int(o.t[1], (int32_t)uxl_hc_target() + 1);
        str_cpy(o.t[1] + str_len(o.t[1]), " ", sizeof o.t[1] - str_len(o.t[1]));
        uxl_hc_name(nm, uxl_hc_target(), sizeof nm);
        str_cpy(o.t[1] + str_len(o.t[1]), nm, sizeof o.t[1] - str_len(o.t[1]));
        if (hc.hold) str_cpy(o.t[2], "INF", sizeof o.t[2]);
        else fmt_int(o.t[2], hc.left);
        o.norm[2] = (uint8_t)((hc.hold || hc.left > 16u ? 16u : hc.left) * 127u / 16u);
    } else {
        str_cpy(o.t[1], "OFF", sizeof o.t[1]);
        str_cpy(o.t[2], "OFF", sizeof o.t[2]);
        o.norm[2] = 0;
    }
    o.neutral[1] = o.neutral[2] = -1;
    o.n = 4;
    if (uxl.play) uxl_pcp_verbs_kb("SEL", hn, HK, held);   /* (BUILD's CHORDS: hold SEL is SEL SET, the keys no verbs) */
    uxl_dc_panel(UXL_PCP_PX, UXL_PCP_VG0 - 1, UXL_PCP_PW, UXL_PCP_VG1 - UXL_PCP_VG0 + 14);
    for (i = 0; i < 12; i++) {                            /* K1: one octave, the root lit, its handle on the key */
        int x = 14 + i * 8;
        cv_rrect(x, UXL_PCP_VG0 + 2, 7, blk[i] ? 7 : 14, 2, i == (int)root ? uxl_dc_col(o.glob[0]) : blk[i] ? T_LINE : T_MID, T_SURF);
    }
    uxl_pcp_hdl(&o, hot, 0, 14 + (int)root * 8 + 3 < 22 ? 22 : 14 + (int)root * 8 + 3, UXL_PCP_VG0 + 12);
    for (i = 0; i < (int)hcount(); i++) {                 /* K2: one slot per chord (narrow from five on), the target lit */
        int sw = hcount() > 4u ? 11 : 24, x = 14 + i * (sw + 2), cur = hc.ok && i == (int)uxl_hc_target(), act = hc.ok && i == (int)hc.cur;
        uint16_t c = cur ? uxl_dc_col(1) : T_MID;
        if (cur) cv_rrect(x, UXL_PCP_VG0 + 19, sw, 12, 3, c, T_SURF);
        else uxl_dc_outline(x, UXL_PCP_VG0 + 19, sw, 12, c, T_SURF);
        if (!cur && act) cv_rrect(x + (sw > 11 ? 8 : 3), UXL_PCP_VG0 + 23, sw > 11 ? 8 : 5, 4, 1, T_TEXT, T_SURF);
    }
    {
        int last = 130, lit = 0;
        for (i = 0; i < 16; i++) {                        /* K3: the bars left, as filled cells; the handle at the end of the lit ones */
            int x = 130 + i * 6, on = hc.ok && (hc.hold || i < (int)hc.left);
            if (on) { cv_rrect(x, UXL_PCP_VG0 + 4, 5, 22, 1, uxl_dc_col(1), T_SURF); last = x + 2; lit = 1; }
            else uxl_dc_outline(x, UXL_PCP_VG0 + 4, 5, 22, T_MID, T_SURF);
        }
        (void)lit;
        uxl_pcp_hdl(&o, hot, 2, last < 22 ? 22 : last > 217 ? 217 : last, UXL_PCP_VG0 + 15);
    }
    uxl_pcp_foot(&o, hot, (uxl.play ? uxl.hot_t : ui.hot_t) != 0);
}

/* the body of a ring page: the strip, then either REC held's cards or the graphics and the columns */
static void uxl_pcp_body(const uxl_tg_t tg[4], uint32_t n, uint32_t area, uint32_t g)
{
    uxl_pcp_t o;
    unsigned hot = uxl.hot_t ? uxl.hot_k : 255u;
    uxl_pcp_strip(44);
    if (area == UXL_SOUND && g == 0u && TSEL->engine == ENGI_PHYS && !uxl.cap_view)   /* PHYS: the model decides what K1..K4 are */
        uxl_pc_chip(182, 28, 48, N_PHYS_MODEL[(unsigned)TSEL->p[P_E0] % PM_COUNT], T_ACCENT, T_ACCENT, 0);
#if !UXL_LOOP_PAGE
    if (uxl.cap_view) {
        uxl_pcp_rec();
        return;
    }
#endif
    if (area == UXL_MOVE && (uxl_ev_group() >= 0 || uxl_pcp_lfo())) {                /* the verb pages; LFO held on any other column page shows the verbs last shown */
        uxl_pcp_verb(uxl_ev_group() >= 0 ? (uint32_t)uxl_ev_group() : uxl.ev, hot);
        return;
    }
    if (uxl_pcp_lfo()) {
        uxl_pcp_verb(uxl.ev, hot);
        return;
    }
    if (area == UXL_HARM) {
        uxl_pcp_harm(tg, n, hot);
        return;
    }
    uxl_pcp_get(&o, tg, n);
    uxl_pcp_t visible = o;
    for (unsigned k = 0; k < 4u; k++)
        if (o.live[k] <= 127u) visible.norm[k] = o.live[k];
    uxl_eng_style = (uint8_t)uxl_eng_style_of(TSEL->engine);   /* every page's panel (owner 2026-12-05), not only SOUND's */
    if (area == UXL_SOUND && g == 0u && uxl_pcp_engine_case(TSEL->engine) >= 0)
        uxl_pcp_engine(uxl_pcp_engine_case(TSEL->engine), &visible, hot);
    else
        uxl_pcp_graphics(uxl_pcp_kind(area, g), &visible, hot);
    uxl_pcp_foot(&o, hot, uxl.hot_t != 0);
}
#else
#define UXL_PCP 0
#endif
