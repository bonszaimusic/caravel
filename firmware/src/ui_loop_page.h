/* SPDX-License-Identifier: GPL-3.0-only */
/* Copyright (C) 2026 bonszaimusic */
/* PLAY's LOOP page (SEQ): the capture large over the sound's engine picture. K1 PLAY (how much of it plays), K2 QUANT,
 * K3 FROM (where that part starts), K4 ROTATE; without a loop K1 is the LENGTH of the next take. SELECT turns to page 2,
 * VARY (ui_loop_vary.h: K1 EUCLID K2 VARY K3 SHIFT K4 FORM), the same band and keys. SEQ held lays the four
 * actions (D pause / run, E undo, G clear; F free), whose row is always on the page: holding SEQ alone changes nothing. REC held shows the page too.
 * Nothing here writes: it reads the capture engine's snapshot and its event lists, as the small note band does.
 * Three canvases, each with its own signature: head and title, the band, the knobs and the strip. */
enum { UXL_LP_X = 8, UXL_LP_W = 224, UXL_LP_Y = 88, UXL_LP_H = 42, UXL_LP_TOP = 50, UXL_LP_KB = 52, UXL_LP_LOW = 148 };
static uint32_t uxl_lp_sig[3];

typedef struct {
    cap_view_t v;
    uint32_t i, len_u, off, take_u;     /* the track; its loop and the grid's shift; the next take (all 1/4096 bar) */
    uint8_t loop, live, card;           /* a loop is there; notes played that the next take would get; SEQ is held */
} uxl_lp_t;

static void uxl_lp_get(uxl_lp_t *l)
{
    l->i = cap_selected();
    cap_view(l->i, &l->v);
    l->loop = l->v.ln && l->v.bars;
    l->len_u = l->loop ? (uint32_t)l->v.bars << 12 : 0u;
    l->off = l->loop ? cap_grid_off(l->v.bf, l->len_u) + ((uint32_t)l->v.rot << 9) : 0u;   /* the notes: as chosen */
    l->take_u = (uint32_t)CAP_BARS[cap_li[l->i]] << 12;
    l->live = !l->loop && song.playing && l->v.rn &&
              cap_age(perf_bars_q16, cap_view_ring(&l->v, l->i, l->v.rn - 1u)->t) <= l->take_u;
    l->card = uxl.loop_card;
}
static void uxl_lp_add(char *b, uint32_t n, uint32_t max)      /* the number n at the end of b */
{
    char t[12];
    fmt_int(t, (int32_t)n);
    str_cpy(b + str_len(b), t, max - str_len(b));
}
static void uxl_lp_bars(char *b, uint32_t units, uint32_t max)   /* "4 BARS", "1 BAR", "1/2 BAR", "1/4 BAR" */
{
    b[0] = 0;
    if (units < 4096u) { str_cpy(b, units == 1024u ? "1/4 BAR" : "1/2 BAR", max); return; }
    uxl_lp_add(b, units >> 12, max);
    str_cpy(b + str_len(b), units == 4096u ? " BAR" : " BARS", max - str_len(b));
}
/* the part of the loop that is chosen: 0 = all of it */
static uint32_t uxl_lp_window(const uxl_lp_t *l)
{
    uint32_t w = cap_win_u(l->v.wl);
    return l->loop && w < l->len_u ? w : 0u;
}
static void uxl_lp_info(const uxl_lp_t *l, char *b, uint32_t max)
{
    uint32_t w = uxl_lp_window(l);
    b[0] = 0;
    if (!l->loop) { str_cpy(b, "EMPTY", max); return; }
    if (l->v.st == 2u) { str_cpy(b, "PAUSED", max); return; }
    if (l->v.full) { str_cpy(b, "FULL", max); return; }
    if (!w) { uxl_lp_bars(b, l->len_u, max); return; }
    if (w < 4096u) str_cpy(b, w == 1024u ? "1/4" : "1/2", max);
    else uxl_lp_add(b, w >> 12, max);
    str_cpy(b + str_len(b), " OF ", max - str_len(b));
    uxl_lp_add(b, l->v.bars, max);
}

/* ---- head and title, y 0..49 ---- */
static void uxl_lp_top(const uxl_lp_t *l)
{
    char info[16];
    cv_begin(240, UXL_LP_TOP, T_BG);
    cv_bg = T_BG;
    cv_oy = 0;
    uxl_y0 = 0;
    uxl_paint_head();
    uxl_lp_info(l, info, sizeof info);
    cv_text(10, 31, &AF_M, uxl.loop_pg && !uxl.cap_view ? "VARY" : "LOOP", T_ACCENT);
    if (uxl.loop && !uxl.cap_view)                       /* the page: SELECT turns to the other */
        cv_text(14 + text_w(&AF_M, "VARY"), 35, &AF_S, uxl.loop_pg ? "2/2" : "1/2", T_MID);
    cv_text(230 - text_w(&AF_M, info), 31, &AF_M, info, T_TEXT);
    cv_blit(0, 0);
}

/* ---- the band ---- */
static int32_t uxl_lp_x(uint32_t g, uint32_t span) { return UXL_LP_X + 2 + (int32_t)(g * (uint32_t)(UXL_LP_W - 4) / span); }
static void uxl_lp_note(uint32_t g, uint32_t d, uint32_t span, int32_t y, uint16_t c, int outline)
{
    uint32_t part;
    if (d > span) d = span;
    part = g + d > span ? span - g : d;
    for (;;) {
        int32_t x = uxl_lp_x(g, span), w = uxl_lp_x(g + part, span) - x;
        if (w > 3) w--;
        if (w < 2) w = 2;
        if (x + w > UXL_LP_X + UXL_LP_W - 1) w = UXL_LP_X + UXL_LP_W - 1 - x;
        if (outline) cv_frame(x, y - 1, w < 4 ? 4 : w, 7, c);
        else cv_rect(x, y, w, 5, c);
        if (part == d) break;
        d -= part;                                      /* the rest of a note over the loop's turn */
        part = d;
        g = 0;
    }
}
static int32_t uxl_lp_row(int32_t note, int32_t lo, int32_t hi)
{
    return UXL_LP_Y + UXL_LP_H - 10 - (note - lo) * (UXL_LP_H - 18) / (hi - lo);
}
/* the notes the next REC would take or add: the ring after the last take, inside the take's reach */
static uint32_t uxl_lp_reach(const uxl_lp_t *l)
{
    uint32_t now = perf_bars_q16, pass, w;
    if (!l->loop) return l->take_u;
    w = cap_win_u(l->v.wla);
    pass = w && w < l->len_u ? w : l->len_u;
    if (pass < 4096u) pass = 4096u;
    w = CAP_U(now - cap_tt[l->i]);
    return w < pass ? w : pass;
}
static int uxl_lp_fresh(const uxl_lp_t *l, uint32_t k, uint32_t reach)
{
    const cap_ev_t *e = cap_view_ring(&l->v, l->i, k);
    if (cap_age(perf_bars_q16, e->t) > reach) return 0;
    return !l->loop || (int32_t)(cap_serial[l->i] - l->v.rn + k + 1u - cap_taken_serial[l->i]) > 0;
}
/* the age at which the ring's note k ends (0: still held) */
static uint32_t uxl_lp_off_age(const uxl_lp_t *l, uint32_t k)
{
    const cap_ev_t *e = cap_view_ring(&l->v, l->i, k);
    for (uint32_t j = k + 1u; j < l->v.rn; j++) {
        const cap_ev_t *o = cap_view_ring(&l->v, l->i, j);
        if (!o->vel && o->note == e->note) return cap_age(perf_bars_q16, o->t);
    }
    return 0;
}
static const cap_ev_t *uxl_lp_list(const uxl_lp_t *l, uint32_t *n)
{
    if (l->v.quant && cap_qn[l->i]) { *n = cap_qn[l->i]; return cap_qloop[l->i]; }
    *n = l->v.ln;
    return cap_loop[l->i];
}
static void uxl_lp_range(const uxl_lp_t *l, const cap_ev_t *ev, uint32_t n, uint32_t reach, int32_t *lo, int32_t *hi)
{
    uint32_t k;
    *lo = 127;
    *hi = 0;
    for (k = 0; k < n; k++)
        if (ev[k].vel) {
            if ((int32_t)ev[k].note < *lo) *lo = ev[k].note;
            if ((int32_t)ev[k].note > *hi) *hi = ev[k].note;
        }
    for (k = 0; song.playing && k < l->v.rn; k++) {
        const cap_ev_t *e = cap_view_ring(&l->v, l->i, k);
        if (!e->vel || !uxl_lp_fresh(l, k, reach)) continue;
        if ((int32_t)e->note < *lo) *lo = e->note;
        if ((int32_t)e->note > *hi) *hi = e->note;
    }
    if (*hi < *lo) { *lo = 48; *hi = 72; }
    *lo -= 2;
    *hi += 2;
    if (*hi - *lo < 12) *hi = *lo + 12;
}
static void uxl_lp_loop_body(const uxl_lp_t *l)
{
    const uint32_t len = l->len_u, mask = len - 1u, bars = l->v.bars, w = uxl_lp_window(l);
    const uint32_t from = (uint32_t)l->v.fr << 10, reach = uxl_lp_reach(l);
    const uint32_t heard = l->off + (((uint32_t)l->v.rota - l->v.rot) << 9);   /* head and outlines: as it plays */
    const uint32_t step = bars > 16u ? 4u : bars > 8u ? 2u : 1u;
    const int pending = l->v.wl != l->v.wla || l->v.fr != l->v.fra || l->v.rot != l->v.rota;
    const uint16_t in = l->v.st == 2u ? T_MID : T_ACCENT, out = ux_mix(T_BG, T_MID, 55);
    uint32_t n, k;
    const cap_ev_t *ev = uxl_lp_list(l, &n);
    int32_t lo, hi;
    uxl_lp_range(l, ev, n, reach, &lo, &hi);
    for (k = 0; k < bars; k += step) {
        const int32_t x = UXL_LP_X + (int32_t)(k * (uint32_t)UXL_LP_W / bars);
        const int32_t half = (int32_t)(step * (uint32_t)UXL_LP_W / bars) / 2;
        const uint32_t a = k << 12, z = (k + step) << 12;
        char d[4] = {0};
        if (k) cv_rect(x, UXL_LP_Y, 1, UXL_LP_H, T_LINE);
        uxl_lp_add(d, k + 1u, sizeof d);
        cv_text(x + half - text_w(&AF_S, d) / 2, UXL_LP_Y + UXL_LP_H + 3, &AF_S, d,
                !w || (from < z && from + w > a) ? T_TEXT : T_MID);
    }
    for (k = 0; k < n; k++) {
        const cap_ev_t *e = &ev[k];
        uint32_t j, d = len >> 4, g;
        if (!e->vel) continue;
        for (j = 1; j < n; j++) {
            const cap_ev_t *o = &ev[(k + j) % n];
            if (!o->vel && o->note == e->note) { d = (o->t - e->t) & mask; break; }
        }
        g = (e->t + l->off) & mask;
        uxl_lp_note(g, d, len, uxl_lp_row(e->note, lo, hi), !w || ((g - from) & mask) < w ? in : out, 0);
    }
    if (song.playing) {                                  /* what REC would add: outlined, where it was heard */
        const uint32_t origin = CAP_U(l->v.st == 2u ? perf_bars_q16 - l->v.o : l->v.o);
        const int warped = l->v.wla || l->v.rota;
        for (k = 0; k < l->v.rn; k++) {
            const cap_ev_t *e = cap_view_ring(&l->v, l->i, k);
            uint32_t rel, d, off_age;
            if (!e->vel || !uxl_lp_fresh(l, k, reach)) continue;
            off_age = uxl_lp_off_age(l, k);
            d = cap_age(perf_bars_q16, e->t) - off_age;
            rel = warped ? cap_heard(l->i, e->t, origin, len) : ((e->t - origin) & CAP_TMASK) & mask;
            uxl_lp_note((rel + heard) & mask, d, len, uxl_lp_row(e->note, lo, hi), T_TEXT, 1);
        }
    }
    if (w) {
        const int32_t x = UXL_LP_X + (int32_t)(from * (uint32_t)UXL_LP_W / len);
        int32_t ww = (int32_t)(w * (uint32_t)UXL_LP_W / len);
        if (ww < 5) ww = 5;
        cv_frame(x, UXL_LP_Y - 2, ww + 1, UXL_LP_H + 4, T_TEXT);
        if (!pending) cv_frame(x + 1, UXL_LP_Y - 1, ww - 1, UXL_LP_H + 2, T_TEXT);   /* thin until the bar line */
    }
    {
        const uint32_t pos = cap_head(&l->v, perf_bars_q16);
        cv_rect(uxl_lp_x((pos + heard) & mask, len) - 1, UXL_LP_Y - 3, 2, UXL_LP_H + 6, l->v.st == 1u ? T_TEXT : T_MID);
    }
}
/* no loop: the bar lines run, the newest at the right edge; the band is what the next take would be */
static void uxl_lp_empty_body(const uxl_lp_t *l)
{
    const uint32_t span = l->take_u, bars = span >> 12, now = perf_bars_q16, cur = now & ~0xFFFFu;
    const uint32_t step = bars > 16u ? 4u : bars > 8u ? 2u : 1u;
    uint32_t k;
    int32_t lo, hi;
    if (!song.playing) {
        uxl_text_c(120, UXL_LP_Y + 6, &AF_M, "PLAY, THEN REC", T_TEXT);   /* (round 3: the take needs both) */
        uxl_text_c(120, UXL_LP_Y + 27, &AF_S, "STEP SEQ: HOLD HOME", T_TEXT);
        return;
    }
    for (k = 0; k <= bars; k += step) {
        const int32_t x = UXL_LP_X + UXL_LP_W - (int32_t)((uint32_t)CAP_U(now - (cur - (k << 16))) * (uint32_t)UXL_LP_W / span);
        if ((l->v.wrapped || cur >= (k << 16)) && x >= UXL_LP_X && x < UXL_LP_X + UXL_LP_W - 1)
            cv_rect(x, UXL_LP_Y, 2, UXL_LP_H, ux_mix(T_BG, T_TEXT, 45));
    }
    if (!l->live) {
        uxl_text_c(120, UXL_LP_Y + 3, &AF_M, "PLAY NOTES", T_TEXT);
        uxl_text_c(120, UXL_LP_Y + 22, &AF_M, "THEN REC", T_ACCENT);
        return;
    }
    uxl_lp_range(l, 0, 0, span, &lo, &hi);
    for (k = 0; k < l->v.rn; k++) {
        const cap_ev_t *e = cap_view_ring(&l->v, l->i, k);
        uint32_t on, off_age;
        if (!e->vel) continue;
        on = cap_age(now, e->t);
        off_age = uxl_lp_off_age(l, k);
        if (off_age > span) continue;
        if (on > span) on = span;
        uxl_lp_note(span - on, on - off_age, span, uxl_lp_row(e->note, lo, hi), T_ACCENT, 0);
    }
    cv_rect(UXL_LP_X + UXL_LP_W - 3, UXL_LP_Y - 3, 2, UXL_LP_H + 6, T_TEXT);
    uxl_text_c(120, UXL_LP_Y + UXL_LP_H + 3, &AF_S, "REC TAKES THIS", T_TEXT);
}
/* the action keys, always on the page (the row every PLAY page with keys has): SEQ blinks until it is held */
static void uxl_lp_keys(const uxl_lp_t *l, uint32_t pressed)
{
    const char *verbs[4] = {"PAUS", "UNDO", "", "CLR"};
    int p = -1;
    if (l->v.st == 2u) verbs[0] = "RUN";
    for (uint32_t k = 0; k < 4u; k++)
        if (pressed >> action_keys[k] & 1u) p = (int)k;
    uxl_pc_hold_kb(UXL_LP_KB, "SEQ", 4, verbs, l->card, (int)uxl_pcp_blink(), p);
}
static void uxl_lp_band(const uxl_lp_t *l, uint32_t pressed)
{
    cv_begin(240, UXL_LP_LOW - UXL_LP_TOP, T_BG);
    cv_bg = T_BG;
    cv_oy = -UXL_LP_TOP;
    uxl_dc_panel(UXL_LP_X, UXL_LP_Y, UXL_LP_W, UXL_LP_H);
    if (l->loop) uxl_lp_loop_body(l);
    else uxl_lp_empty_body(l);
    uxl_lp_keys(l, pressed);
    cv_oy = 0;
    cv_blit(0, UXL_LP_TOP);
}

/* ---- the knobs and the strip, y 148..239 ---- */
static void uxl_lp_knob(uint32_t k, const char *label, const char *val, int off)
{
    char key[3] = {'K', (char)('1' + k), 0};
    const int32_t cx = 30 + (int32_t)k * 60;
    const aafont_t *f = text_w(&AF_M, val) > 58 ? &AF_S : &AF_M;
    const uint16_t c = off ? T_MID : T_ACCENT;
    uxl_text_c(cx, 150, f, val, off ? T_MID : T_TEXT);
    uxl_text_c(cx, 164, text_w(&AF_M, label) <= 58 ? &AF_M : &AF_S, label, c);   /* (round 5: EUCLID VARY LENGTH ... in M) */
    cv_frame(cx - 13, 182, 26, 14, c);
    uxl_text_c(cx, 182 + CAP_IN(S, 14), &AF_S, key, c);   /* (clear of the frame on both sides) */
}
static const char *const UXL_LP_QUANT[6] = {"OFF", "1/16", "1/8", "1/4", "1/2", "1/1"};
static void uxl_lp_knobs(const uxl_lp_t *l)
{
    char b[12];
    uint32_t w;
    if (uxl.loop_pg && !uxl.cap_view) {                  /* page 2: VARY */
        static const char *const N[4] = {"EUCLID", "VARY", "SHIFT", "FORM"};
        for (w = 0; w < 4u; w++) {
            vy_value(w, b, sizeof b);
            uxl_lp_knob(w, N[w], b, !l->loop && w);
        }
        return;
    }
    if (!l->loop) {
        uxl_lp_bars(b, l->take_u, sizeof b);
        uxl_lp_knob(0, "LENGTH", b, 0);
        return;
    }
    w = uxl_lp_window(l);
    uxl_lp_bars(b, w ? w : l->len_u, sizeof b);
    uxl_lp_knob(0, "PLAY", b, 0);
    uxl_lp_knob(1, "QUANT", UXL_LP_QUANT[l->v.requested < 6u ? l->v.requested : 0u], 0);
    b[0] = 0;
    if (!w) str_cpy(b, "-", sizeof b);
    else {
        uxl_lp_add(b, (l->v.fr >> 2) + 1u, sizeof b);
        if (w < 4096u || (l->v.fr & 3u)) {                /* the beat too where it matters: "3.2" */
            str_cpy(b + str_len(b), ".", sizeof b - str_len(b));
            uxl_lp_add(b, (l->v.fr & 3u) + 1u, sizeof b);
        }
    }
    uxl_lp_knob(2, "FROM", b, !w);
    {   /* eighths of a bar, the shorter way round: +3/8, -1/8 */
        const uint32_t n = l->len_u >> 9, r = l->v.rot;
        str_cpy(b, !r ? "0" : r > n / 2u ? "-" : "+", sizeof b);
        if (r) {
            uxl_lp_add(b, r > n / 2u ? n - r : r, sizeof b);
            str_cpy(b + str_len(b), "/8", sizeof b - str_len(b));
        }
        uxl_lp_knob(3, "ROTATE", b, 0);
    }
}
static void uxl_lp_low(const uxl_lp_t *l, int fresh)
{
    const char *hint = l->loop ? fresh ? "REC = ADD" : "" : l->live ? "REC = CAPTURE" : uxl.loop_pg ? "K1 = NEW LOOP" : "";
    char chip[10];
    cv_begin(240, 240 - UXL_LP_LOW, T_BG);
    cv_bg = T_BG;
    cv_oy = -UXL_LP_LOW;
    uxl_lp_knobs(l);
    pls_chip_text(&play_sets, chip);
    uxl_pc_set_chip(3, 202, UXL_STRIP_CHIP_W, chip);
    cv_rrect(UXL_STRIP_CHIP_W + 9, 200, 56, 18, 3, T_TEXT, T_BG);
    cv_text_on(UXL_STRIP_CHIP_W + 37 - text_w(&AF_M, "LOOP") / 2, 200 + CAP_IN(M, 18), &AF_M, "LOOP", T_INK, T_TEXT);
    cv_text(234 - text_w(&AF_S, hint), 202, &AF_S, hint, T_MID);
    if (ui.msg_t)
        cv_free_text(4, 220, &AF_M, ui.msg, T_TEXT, T_BG, 232);   /* (60 cm rule: M) */
    cv_oy = 0;
    cv_blit(0, UXL_LP_LOW);
}

/* are there notes REC would add to the loop? (the strip's hint) */
static int uxl_lp_any_fresh(const uxl_lp_t *l)
{
    uint32_t reach, k;
    if (!l->loop || !song.playing) return 0;
    reach = uxl_lp_reach(l);
    for (k = l->v.rn; k--;)
        if (cap_view_ring(&l->v, l->i, k)->vel && uxl_lp_fresh(l, k, reach)) return 1;
    return 0;
}
static void uxl_lp_draw(void)
{
    uxl_lp_t l;
    uint32_t s[3], gen, pressed, moving, state;
    char pn[16];
    int fresh;
    uxl_lp_get(&l);
    gen = cap_gen[l.i];
    fresh = uxl_lp_any_fresh(&l);
    pressed = l.card ? fm1_in.notes & uxl_vk_mask() : 0u;
    state = (uint32_t)l.v.st + l.v.full * 5u + l.v.bars * 11u + l.v.wl * 401u + l.v.fr * 4001u + l.v.rot * 50021u +
            l.loop * 7u + l.live * 13u + (uint32_t)song.playing * 17u + (uint32_t)l.card * 19u + l.i * 23u +
            (uint32_t)uxl.loop_pg * 29u + (uint32_t)uxl.cap_view * 37u;
    sound_name(TSEL, pn);
    s[0] = state * 31u + str_hash(11u, pn) + TSEL->eng_req * 17u + song.sel * 131u + (uint32_t)song.g[G_BPM] * 101u +
           (uint32_t)song.rec * 5u + (uint32_t)perf_held + (uint32_t)perf_latched * 3u + (uint32_t)perf_kill +
           (ui.bpm_t ? 29u : 0u);
    for (uint32_t t = 0; t < NTRK; t++)
        s[0] = s[0] * 31u + trk[t].eng_req * 2u + (uint32_t)trk[t].p[P_MUTE];
    /* the band moves with the beat */
    moving = song.playing ? perf_bars_q16 >> 11 : 0u;
    s[1] = state * 31u + moving * 131u + l.v.ln * 7u + l.v.quant * 11u + l.v.wla * 13u + l.v.fra * 37u + l.v.rota * 41u +
           l.take_u + TSEL->eng_req * 17u + pressed * 3u + gen * 1009u + (l.card ? 0u : uxl_pcp_blink()) * 77771u;
    s[2] = state * 31u + l.take_u + l.v.requested * 7u + (uint32_t)fresh * 3u + pls_active(&play_sets) * 53u +
           (ui.msg_t ? str_hash(7u, ui.msg) : 0u) + vy_sig() * 59u;
    if (ui.force || s[0] != uxl_lp_sig[0]) { uxl_lp_sig[0] = s[0]; uxl_lp_top(&l); }
    if (ui.force || s[1] != uxl_lp_sig[1]) { uxl_lp_sig[1] = s[1]; uxl_lp_band(&l, pressed); }
    if (ui.force || s[2] != uxl_lp_sig[2]) { uxl_lp_sig[2] = s[2]; uxl_lp_low(&l, fresh); }
    if (cap_gen[l.i] != gen) uxl_lp_sig[1] = ~s[1];      /* a write fell inside the frame: draw it again */
}
