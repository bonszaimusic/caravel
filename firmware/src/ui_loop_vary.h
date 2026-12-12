/* SPDX-License-Identifier: GPL-3.0-only */
/* Copyright (C) 2026 bonszaimusic */
/* PLAY's LOOP page 2, VARY (SELECT on the LOOP page): the four knobs change the selected track's loop at every detent.
 *   K1 EUCLID  OFF, 1..16: a new rhythm, the hits spread evenly over the 16ths of each bar; the loop's notes go round them
 *              in order. With no loop it makes one (LENGTH long) from the track's scale and root.
 *   K2 VARY    0..100 %: that many notes move (a scale step or two, an octave, the note of another). One draw per pass:
 *              right adds notes to it, left takes them back; from 0 up again is a new draw.
 *   K3 SHIFT   the row of notes slides against the rhythm (+1: each hit takes the next one's note).
 *   K4 FORM    ORIG, REV (the row backwards), INV (upside down, in the scale), R+I.
 * Everything is worked out from a copy of the loop (vy_src) taken at the first turn: all four at their start is that loop
 * again. UNDO (SEQ held + E) or SAVE held puts it back; a made loop is cleared instead (SAVE held then brings it back).
 * A take, an overdub, a clear or a load changes the loop's epoch (capture.c cap_vepoch): the copy is dropped, the knobs
 * start again. Only the result is saved, as the loop: the knobs are not (no format change).
 * The UI does the work (pairing, rhythm, notes, sorting) into capture.c's stage; the audio context only checks and copies
 * it (CAP_OP_VARY). One stage at a time: a turn while one is on its way is sent with the next frame (vy_flush). */
enum { VY_EUC, VY_VAR, VY_SHF, VY_FRM };
static struct {
    uint8_t on, i, n, made, bars, seed, dirty;
    int8_t p[4];
    uint16_t bf;
    uint32_t epoch;
} vy;
static cap_ev_t vy_src[CAP_N];                   /* (.bss: the pool has no room left) */
static struct { uint8_t at[CAP_N / 2u], p[CAP_N / 2u], q[CAP_N / 2u]; } vy_g;   /* the hits: first event, its note, the new note */
#define VY_T(j) ((uint32_t)vy_src[vy_g.at[j]].t)
static const char *const VY_FORM[4] = {"ORIG", "REV", "INV", "R+I"};

static int32_t vy_in(const track_t *t, int32_t n) { return (int32_t)((scale_mask(t) >> (uint32_t)((n - t->p[P_ROOT] + 120) % 12)) & 1u); }
static int32_t vy_step(const track_t *t, int32_t n, int32_t d)       /* d steps of the track's scale */
{
    while (d) {
        const int32_t s = d > 0 ? 1 : -1;
        uint32_t g = 12;
        do
            n += s;
        while (g-- && !vy_in(t, n));
        d -= s;
    }
    return clamp(n, 0, 127);
}
static uint32_t vy_hash(uint32_t a)
{
    a ^= a >> 16;
    a *= 0x7feb352du;
    a ^= a >> 15;
    a *= 0x846ca68bu;
    return a ^ (a >> 16);
}
/* no loop: a row of 16 notes to make one from, a walk through the scale near C4 (only its notes are used: K1 sets the hits) */
static void vy_make(uint32_t i)
{
    const track_t *t = &trk[i];
    int32_t n = 60 + t->p[P_ROOT] % 12;
    uint32_t k;
    if (n > 66) n -= 12;
    if (!vy_in(t, n)) n = vy_step(t, n, 1);
    for (k = 0; k < 16u; k++) {
        const uint32_t r = rng() % 8u;
        vy_src[2u * k] = (cap_ev_t){k << 8, (uint32_t)n, k & 3u ? 92u : 112u};
        vy_src[2u * k + 1u] = (cap_ev_t){(k << 8) + 192u, (uint32_t)n, 0u};
        n = vy_step(t, n, r < 3u ? 1 : r < 6u ? -1 : r == 6u ? 2 : -2);
        if (n > 74) n = vy_step(t, n, -3);
        if (n < 50) n = vy_step(t, n, 3);
    }
    vy.n = 32;
}
/* the copy is the selected track's loop as it is now: 1, or 0 when it cannot be taken now */
static int vy_sync(uint32_t i)
{
    const uint32_t e = cap_vepoch[i];
    uint32_t n;
    if (vy.on && vy.i == i && vy.epoch == e) return 1;
    if (cap_vbusy) return 0;
    n = cap_ln[i];
    vy.on = 1;
    vy.i = (uint8_t)i;
    vy.epoch = e;
    vy.dirty = 0;
    vy.p[0] = vy.p[1] = vy.p[2] = vy.p[3] = 0;
    vy.seed = (uint8_t)rng();
    vy.made = !n;
    if (n) {
        memcpy(vy_src, cap_loop[i], n * sizeof vy_src[0]);
        vy.n = (uint8_t)n;
        vy.bars = (uint8_t)(cap_len[i] >> 16);
        vy.bf = cap_bf[i];
        RING_PUBLISH();                                  /* the copy is done before the epoch is read again */
        if (cap_vepoch[i] != e || !vy.bars) { vy.on = 0; return 0; }    /* (a take fell into the copy) */
    } else {
        vy.bars = CAP_BARS[cap_li[i] < 6u ? cap_li[i] : 1u];
        vy.bf = 0;
        vy_make(i);
    }
    return 1;
}
/* the end of the source's note-on k (1/4096 bar, its length): the next release of its pitch, round the loop */
static uint32_t vy_dur(uint32_t k, uint32_t mask)
{
    uint32_t j, x = k;
    for (j = 1; j < vy.n; j++) {
        if (++x >= vy.n) x = 0;
        if (vy_src[x].note == vy_src[k].note && !vy_src[x].vel) {
            const uint32_t d = (vy_src[x].t - vy_src[k].t) & mask;
            return d ? d : 64u;
        }
    }
    return 256u;
}
static int vy_put(cap_vstage_t *s, uint32_t t, int32_t note, uint32_t vel, uint32_t d, uint32_t mask)
{
    if (s->n + 2u > CAP_N) return 0;
    note = clamp(note, 0, 127);
    s->ev[s->n++] = (cap_ev_t){t & mask, (uint32_t)note, vel ? vel : 1u};
    s->ev[s->n++] = (cap_ev_t){(t + d) & mask, (uint32_t)note, 0u};
    return 1;
}
/* the knobs on the copy: the new loop into the stage. Returns its events (0: nothing to send) */
static uint32_t vy_render(cap_vstage_t *s)
{
    const track_t *t = &trk[vy.i];
    const uint32_t len = (uint32_t)vy.bars << 12, mask = len - 1u, goff = cap_grid_off(vy.bf, len);
    const int32_t amt = vy.p[VY_VAR], frm = vy.p[VY_FRM];
    uint32_t k, j, ng = 0, hits = (uint32_t)vy.p[VY_EUC];
    int32_t lo = 127, hi = 0;
    s->n = 0;
    /* the hits of the copy: notes that start within 1/64 bar of each other are one (a chord keeps its shape) */
    for (k = 0; k < vy.n; k++) {
        const cap_ev_t *e = &vy_src[k];
        if (!e->vel) continue;
        if (ng && ((e->t - VY_T(ng - 1u)) & mask) < 64u) continue;
        if (ng == CAP_N / 2u) break;
        vy_g.at[ng] = (uint8_t)k;
        vy_g.p[ng] = (uint8_t)e->note;
        if (e->note < lo) lo = e->note;
        if (e->note > hi) hi = e->note;
        ng++;
    }
    if (!ng) return 0;
    /* the row of notes: SHIFT, FORM, then VARY */
    for (j = 0; j < ng; j++) {
        int32_t x = ((int32_t)j + vy.p[VY_SHF]) % (int32_t)ng, p;
        uint32_t h;
        if (x < 0) x += (int32_t)ng;
        if (frm & 1) x = (int32_t)ng - 1 - x;
        p = vy_g.p[x];
        if (frm & 2) {
            p = lo + hi - p;
            if (!vy_in(t, p)) p = vy_step(t, p, -1);
        }
        h = vy_hash((uint32_t)vy.seed << 8 ^ j);
        if ((int32_t)(h % 10u) < amt) {
            const uint32_t r = (h >> 8) % 20u;
            const int32_t d = (h >> 16) & 1u ? 1 : -1;
            if (r < 8u) p = vy_step(t, p, d);
            else if (r < 13u) p = vy_step(t, p, 2 * d);
            else if (r < 17u) p += (p + 12 * d < 24 || p + 12 * d > 108) ? -12 * d : 12 * d;
            else p = vy_g.p[(h >> 20) % ng];
        }
        vy_g.q[j] = (uint8_t)clamp(p, 0, 127);
    }
    if (!hits) {                                         /* the rhythm as it is: every note moves with its hit */
        for (k = 0, j = 0; k < vy.n; k++) {
            const cap_ev_t *e = &vy_src[k];
            if (!e->vel) continue;
            while (j + 1u < ng && ((e->t - VY_T(j + 1u)) & mask) < ((e->t - VY_T(j)) & mask)) j++;
            if (!vy_put(s, e->t, (int32_t)e->note + vy_g.q[j] - vy_g.p[j], e->vel, vy_dur(k, mask), mask)) break;
        }
    } else {                                             /* EUCLID: HITS of every 16 sixteenths, the row round them */
        const uint32_t steps = len >> 8;
        uint32_t st, at = 0, full = 0;
        if (hits > 16u) hits = 16u;
        for (st = 0; st < steps && !full; st++) {
            uint32_t gap = 1, a, d;
            if ((st & 15u) * hits % 16u >= hits) continue;
            while (st + gap < steps && ((st + gap) & 15u) * hits % 16u >= hits) gap++;
            j = at++ % ng;
            for (k = 0; k < vy.n && !full; k++) {    /* the notes of hit j, its chord too */
                const cap_ev_t *e = &vy_src[k];
                if (!e->vel || ((e->t - VY_T(j)) & mask) >= 64u) continue;
                d = vy_dur(k, mask);
                a = (gap << 8) - 24u;
                if (d > a) d = a;
                full = !vy_put(s, (st << 8) - goff, (int32_t)e->note + vy_g.q[j] - vy_g.p[j], e->vel, d, mask);
            }
        }
    }
    /* in time; at one time the releases first */
    for (k = 1; k < s->n; k++) {
        const cap_ev_t e = s->ev[k];
        j = k;
        while (j && (s->ev[j - 1u].t > e.t || (s->ev[j - 1u].t == e.t && s->ev[j - 1u].vel && !e.vel))) {
            s->ev[j] = s->ev[j - 1u];
            j--;
        }
        s->ev[j] = e;
    }
    return s->n;
}
/* every frame: a turn not sent yet goes now, when the stage is free */
static void vy_flush(void)
{
    cap_vstage_t *s = &cap_vstage;
    if (!vy.dirty || cap_vbusy) return;
    vy.dirty = 0;
    if (!vy.on || cap_vepoch[vy.i] != vy.epoch) { vy.on = 0; return; }
    if (vy.made && !vy.p[VY_EUC]) return;
    if (!vy_render(s)) return;
    s->i = vy.i;
    s->epoch = vy.epoch;
    s->bars = vy.bars;
    s->fresh = !cap_ln[vy.i];
    RING_PUBLISH();                                      /* the stage is written before the audio context may read it */
    cap_vbusy = 1;
    if (!cap_post(CAP_OP_VARY, vy.i, 0u)) {
        cap_vbusy = 0;
        ui_message("CAPTURE BUSY");
    }
}
/* the knobs of page 2 */
static void vy_knob(uint32_t k, int32_t s)
{
    const uint32_t i = cap_selected();
    int32_t v;
    if (!s || k > 3u) return;
    if (!cap_ln[i] && !song.playing) { ui_message("NO CLOCK: PRESS PLAY"); return; }
    if (!vy_sync(i)) { ui_message("CAPTURE BUSY"); return; }
    if (vy.made && !vy.p[VY_EUC] && k != VY_EUC) { ui_message("EMPTY: K1 MAKES ONE"); return; }
    v = vy.p[k] + (s > 0 ? 1 : -1);
    if (k == VY_EUC) v = clamp(v, vy.made ? 1 : 0, 16);
    else if (k == VY_VAR) v = clamp(v, 0, 10);
    else if (k == VY_SHF) v = clamp(v, -16, 16);
    else v = clamp(v, 0, 3);
    if (v == vy.p[k]) return;
    if (k == VY_VAR && !vy.p[k]) vy.seed = (uint8_t)rng();   /* up from 0: a new draw */
    vy.p[k] = (int8_t)v;
    vy.dirty = 1;
    ui.force = 1;
}
/* UNDO (SEQ held + E, SAVE held in PLAY): 1 = VARY took it (the loop as it was before the first turn, or a made loop cleared) */
static int vy_undo(void)
{
    const uint32_t i = cap_selected();
    if (!vy.on || vy.i != i || cap_vepoch[i] != vy.epoch) return 0;
    if (vy.made) {
        vy.on = 0;
        if (!cap_ln[i]) return 0;
        if (!cap_post(CAP_OP_WIPE, i, 0u)) ui_message("CAPTURE BUSY");
        else undo_loop = (uint8_t)(i + 1u);
        return 1;
    }
    if (!vy.p[0] && !vy.p[1] && !vy.p[2] && !vy.p[3]) return 0;
    vy.p[0] = vy.p[1] = vy.p[2] = vy.p[3] = 0;
    vy.dirty = 1;
    ui_message("LOOP PUT BACK");
    return 1;
}
/* the value a knob shows: the copy's, while it is this track's loop; else the start */
static void vy_value(uint32_t k, char *b, uint32_t max)
{
    const uint32_t i = cap_selected();
    const int on = vy.on && vy.i == i && vy.epoch == cap_vepoch[i];
    const int32_t v = on ? vy.p[k] : 0;
    char n[8];
    b[0] = 0;
    if (k == VY_FRM) { str_cpy(b, VY_FORM[v & 3], max); return; }
    if (k == VY_EUC && !v) { str_cpy(b, "OFF", max); return; }
    if (k == VY_SHF && v > 0) str_cpy(b, "+", max);
    fmt_int(n, k == VY_VAR ? v * 10 : v);
    str_cpy(b + str_len(b), n, max - str_len(b));
    str_cpy(b + str_len(b), k == VY_EUC ? "/16" : k == VY_VAR ? " %" : "", max - str_len(b));
}
static uint32_t vy_sig(void) { return vy.on * 7u + vy.i * 11u + (uint32_t)(uint8_t)vy.p[0] * 13u + (uint32_t)(uint8_t)vy.p[1] * 131u +
                                      (uint32_t)(uint8_t)vy.p[2] * 1031u + (uint32_t)(uint8_t)vy.p[3] * 10007u + vy.epoch * 3u; }
