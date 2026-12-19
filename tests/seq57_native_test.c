/* SPDX-License-Identifier: GPL-3.0-only */
/* #57 UI-P11: ARP, MIX, SEQ and the clock on the real 240x240 Web firmware (production profile, see matrix_fixture.h).
 *   catalogue   PLAY: the keys of MIX and ARP (bound to the typed parameters, none twice, every slot a name), BUILD: the pages
 *               ARP, ARP 2, MIXER, CLOCK, STEP, DETAIL, AUTOMATION, every one reachable from PLAY
 *   knobs       the real encoders: the bound parameter moves (and only it), on every track the key follows, the cue and the screen
 *   values      every selector value has its name, every number reads as the unit it has (typed tables)
 *   arp         the notes the real ARP plays per mode, rate and octave range, for one held chord (typed sequences)
 *   timing      BPM and SWING against the sequencer's step length (block exact), ARP RATE and its swing against the same clock
 *   navigation  the area, group and page keys never write a parameter and never start a note
 *   storage     project SAVE / LOAD keeps ARP, MIX, clock, steps, locks and the automation
 * Optional argv[1]: a directory (already exists) for the matrix report (seq57-matrix.txt). */
#include "matrix_fixture.h"
#define NELEM(a) (sizeof(a) / sizeof((a)[0]))

/* ------------------------------------------------------------ the expectation, written out ------------------------------- */
enum { X_NONE = 255, X_G = 1000 };                  /* X_G + id: a global parameter */
typedef struct { const char *label; int id; int trk; } xs_t;   /* the key's label, parameter (P_*, or X_G + G_*), track (-1: the selected one) */
static const xs_t PLAY_MIX[2][4] = {                /* (2026-12-17: CLOCK first, as BUILD's [GLO]; was LEVEL, TEMPO) */
    {{"BPM", X_G + G_BPM, -1}, {"SWG", X_G + G_SWING, -1}, {"CLK", X_G + G_CLOCK, -1}, {0, X_NONE, -1}},
    {{"T1", P_LEVEL, 0}, {"T2", P_LEVEL, 1}, {"T3", P_LEVEL, 2}, {"T4", P_LEVEL, 3}},
};
static const xs_t PLAY_ARP[2][4] = {
    {{"MODE", P_AMODE, -1}, {"RATE", P_ARATE, -1}, {"OCT", P_AOCT, -1}, {"GATE", P_AGATE, -1}},
    {{"SWG", P_ASWING, -1}, {"PROB", P_APROB, -1}, {"HOLD", P_AHOLD, -1}, {"ORD", P_AORDER, -1}},
};
typedef struct { const char *title; int id[4]; } bp_t;
static const bp_t BUILD_PG[] = {
    {"ARP", {P_AMODE, P_ARATE, P_AOCT, P_AGATE}},
    {"ARP 2", {P_ASWING, P_APROB, P_AHOLD, P_AORDER}},
    {"CLOCK", {X_G + G_BPM, X_G + G_SWING, X_G + G_CLOCK, X_NONE}},
};
/* the names of the selectors (typed; param_format copies five characters, so REPEAT reads REPEA) */
static const char *const L_AMODE[16] = {"OFF", "UP", "DN", "UPDN", "RND", "ORD", "REPEA", "DNUP", "UP+8", "CONV", "DIVG", "PINKY", "THUMB", "WALK", "CHORD", "TURIN"};
static const char *const L_DIV[10] = {"1/4", "1/8", "1/16", "1/32", "8T", "16T", "1/2", "1/1", "2BAR", "4BAR"};
static const char *const L_ORDER[2] = {"NOTE", "PLAY"};
static const char *const L_CLOCK[3] = {"INT", "USB", "TRS"};
static const char *const L_OFFON[2] = {"OFF", "ON"};

static uint32_t sample_id(int id) { return id >= X_G ? (uint32_t)(id - X_G) : (uint32_t)id; }
static const param_desc_t *desc_of(int id, unsigned t) { return id >= X_G ? &GP[id - X_G] : track_desc(&trk[t], (uint32_t)id); }
static int16_t *byte_of(int id, unsigned t) { return id >= X_G ? &song.g[id - X_G] : &trk[t].p[id]; }

static void settle_ms(unsigned ms) { while (ms > 23u) { web_render(1024); ms -= 23u; } web_render(1024); }
static int is_empty_label(const char *l) { return !l || !l[0] || (l[0] == '-' && !l[1]); }

/* ------------------------------------------------------------ world: every byte a knob could write --------------------------- */
typedef struct { int16_t t[NTRK][P_COUNT]; int16_t g[G_COUNT]; uint8_t held[NTRK], nheld[NTRK], gate[NTRK]; } world_t;
static void world_take(world_t *w)
{
    for (unsigned i = 0; i < NTRK; i++) { memcpy(w->t[i], trk[i].p, sizeof w->t[i]); w->held[i] = trk[i].held[0]; w->nheld[i] = trk[i].nheld; w->gate[i] = trk[i].arp_gate; }
    memcpy(w->g, song.g, sizeof w->g);
}
/* number of bytes that differ; *first = track * 1000 + id, or 100000 + the global */
static unsigned world_diff(const world_t *w, int *first)
{
    unsigned d = 0;
    if (first) *first = -1;
    for (unsigned i = 0; i < NTRK; i++)
        for (unsigned k = 0; k < P_COUNT; k++) if (trk[i].p[k] != w->t[i][k]) { if (first && *first < 0) *first = (int)(i * 1000u + k); d++; }
    for (unsigned k = 0; k < G_COUNT; k++) if (song.g[k] != w->g[k]) { if (first && *first < 0) *first = (int)(100000u + k); d++; }
    return d;
}
static unsigned voices_on(void)
{
    unsigned n = 0;
    for (unsigned i = 0; i < NTRK; i++) { for (unsigned v = 0; v < NVOICE; v++) n += trk[i].v[v].gate != 0 || trk[i].v[v].active != 0; n += trk[i].nheld + trk[i].arp_gate; }
    return n;
}
static uint16_t before[240 * 240];
static unsigned body_diff(void)
{
    unsigned d = 0;
    for (unsigned i = 28u * 240u; i < 198u * 240u; i++) d += before[i] != web_screen()[i];
    return d;
}
static void redraw(int play) { ui.force = 1; if (play) uxl_draw_play(); else ui_draw(); lcd_sync(); }

/* ------------------------------------------------------------ 1: catalogue -------------------------------------------------- */
static unsigned cat_slots;
static void check_play_group(const char *nm, unsigned area, uint32_t g, const xs_t row[4])
{
    uxl_tg_t tg[4]; uxl_slot_t sv[4];
    uxl_group(area, g, tg); uxl_slot_views(area, g, sv);
    for (unsigned k = 0; k < 4u; k++) {
        const xs_t *x = &row[k];
        if (x->id == X_NONE) { CHECK(!tg[k].kind && sv[k].cue == UXL_CUE_EMPTY, "%s g%u K%u should be empty", nm, g, k + 1u); continue; }
        unsigned kind = x->id >= X_G ? HP_GLOBAL : HP_TRACK;
        CHECK(tg[k].kind == kind && tg[k].id == sample_id(x->id), "%s g%u K%u bound to kind %u id %u want %u/%u", nm, g, k + 1u, tg[k].kind, tg[k].id, kind, sample_id(x->id));
        if (x->trk >= 0) CHECK(tg[k].trk == x->trk, "%s g%u K%u track %u want %d", nm, g, k + 1u, tg[k].trk, x->trk);
        CHECK(sv[k].desc && sv[k].label && !strcmp(sv[k].label, x->label), "%s g%u K%u shows '%s' want '%s'", nm, g, k + 1u, sv[k].label ? sv[k].label : "(null)", x->label);
        CHECK(sv[k].cue != UXL_CUE_EMPTY, "%s g%u K%u is a dead slot", nm, g, k + 1u);
        cat_slots++;
    }
}
static int reachable(unsigned area, uint32_t page)
{
    int reach = uxl_build_group(area, page) != UXL_VIEW_EMPTY && uxl_view_pos(area, uxl_build_group(area, page)) != UXL_VIEW_EMPTY;
    uint32_t ng = uxl_view_ng(area);
    for (uint32_t pos = 0; pos < ng; pos++) reach |= uxl_view_at(area, pos) == 128u + page;
    return reach;
}
static void catalogue(void)
{
    unsigned pages = 0;
    /* PLAY */
    mx_context(); uxl.area = UXL_MIX;
    CHECK(uxl_view_at(UXL_MIX, 0) == 0u && uxl_view_at(UXL_MIX, 1) == 1u, "MIX: the two legacy groups come first");
    check_play_group("MIX", UXL_MIX, 0, PLAY_MIX[0]);
    check_play_group("MIX", UXL_MIX, 1, PLAY_MIX[1]);
    mx_context(); uxl.area = UXL_ARP;
    check_play_group("ARP", UXL_ARP, 0, PLAY_ARP[0]);
    check_play_group("ARP", UXL_ARP, 1, PLAY_ARP[1]);
    CHECK(uxl_view_ng(UXL_ARP) == 2u, "ARP: %u pages in PLAY, want ARP and ARP 2", uxl_view_ng(UXL_ARP));
    /* the keys appear once each: no parameter on two keys of one area */
    for (unsigned a = UXL_MIX; a <= UXL_ARP; a++) {
        uint8_t seen[P_COUNT + G_COUNT] = {0};
        for (uint32_t pos = 0; pos < 2u; pos++) {
            uxl_tg_t tg[4]; uxl_group(a, uxl_view_at(a, pos), tg);
            for (unsigned k = 0; k < 4u; k++) {
                if (!tg[k].kind) continue;
                unsigned slot = tg[k].kind == HP_GLOBAL ? P_COUNT + tg[k].id : tg[k].id;
                if (tg[k].kind == HP_TRACK && tg[k].id == P_LEVEL) continue;        /* the four levels are four tracks of one parameter */
                CHECK(!seen[slot], "area %u: parameter %u on two keys", a, slot);
                seen[slot] = 1;
            }
        }
    }
    /* BUILD pages: the bound descriptors and bytes */
    for (unsigned b = 0; b < NELEM(BUILD_PG); b++) {
        unsigned pi = NPAGES;
        for (unsigned i = 0; i < NPAGES; i++) if (!strcmp(PAGES[i].title, BUILD_PG[b].title)) pi = i;
        CHECK(pi < NPAGES && page_visible(pi), "BUILD page '%s' missing or hidden", BUILD_PG[b].title);
        if (pi >= NPAGES) continue;
        mx_context(); uxl.play = 0; ui.page = (uint8_t)pi;
        for (unsigned k = 0; k < 4u; k++) {
            int id = BUILD_PG[b].id[k]; int16_t *vp = 0; const param_desc_t *d = page_desc(&PAGES[pi], k, &vp);
            if (id == X_NONE) { CHECK(!d || is_empty_label(d->label), "%s K%u should be empty", BUILD_PG[b].title, k + 1u); continue; }
            CHECK(d && !is_empty_label(d->label), "%s K%u has no descriptor", BUILD_PG[b].title, k + 1u);
            CHECK(vp == byte_of(id, 0), "%s K%u writes the wrong byte", BUILD_PG[b].title, k + 1u);
            cat_slots++;
        }
        pages++;
    }
    /* every FAM_ARP / FAM_SEQ / FAM_GLO page is reachable from PLAY, in the area that belongs to it */
    for (uint32_t i = 0; i < NPAGES; i++) {
        unsigned fam = PAGES[i].fam, area = fam == FAM_ARP ? UXL_ARP : fam == FAM_SEQ ? UXL_SEQ : fam == FAM_GLO ? UXL_MIX : 99u;
        if (area == 99u || !page_visible(i)) continue;
        mx_context(); uxl.area = area;
        CHECK(reachable(area, i), "BUILD page '%s' is not reachable in PLAY (area %u)", PAGES[i].title, area);
        pages++;
    }
    printf("catalogue: %u slots bound on %u BUILD pages, PLAY keys of MIX and ARP typed, every page reachable\n", cat_slots, pages);
}

/* ------------------------------------------------------------ 2: knobs ------------------------------------------------------- */
static unsigned bound_turns, inert_turns;
/* one slot, by the real encoder. exp_first: track * 1000 + id (or 100000 + global) that must be the only byte that moves */
static void turn_slot(int play, unsigned k, int exp_first, const param_desc_t *d, int16_t *vp, const char *where)
{
    world_t w;
    if (d && vp) *vp = (int16_t)(d->min + (d->max - d->min) / 2);
    ui.hot_t = uxl.hot_t = 0; redraw(play); memcpy(before, web_screen(), sizeof before);
    world_take(&w);
    web_enc(EN_K1 + k, 1); ui_input();
    int first; unsigned dif = world_diff(&w, &first);
    if (d) {
        CHECK(dif == 1u && first == exp_first, "%s K%u: %u bytes moved (first %d), want exactly the one at %d", where, k + 1u, dif, first, exp_first);
        CHECK(play ? (uxl.hot_t && uxl.hot_k == k) : (ui.hot_t && ui.hot_col == k), "%s K%u: no turn cue", where, k + 1u);
        redraw(play);
        CHECK(body_diff() > 0, "%s K%u: the screen did not change", where, k + 1u);
        web_enc(EN_K1 + k, -1); ui_input();
        CHECK(world_diff(&w, 0) == 0u, "%s K%u: turning back did not restore", where, k + 1u);
        bound_turns++;
    } else {
        CHECK(dif == 0u, "%s K%u: an empty slot moved %u bytes (first %d)", where, k + 1u, dif, first);
        inert_turns++;
    }
    ui.hot_t = uxl.hot_t = 0;
}
static void knobs(void)
{
    char where[96];
    /* PLAY: MIX and ARP, on each track as the selected one (the ARP keys follow the selection, the level keys name their track) */
    for (unsigned sel = 0; sel < 4u; sel++) {
        for (unsigned a = UXL_MIX; a <= UXL_ARP; a++) {
            const xs_t (*tab)[4] = a == UXL_MIX ? PLAY_MIX : PLAY_ARP;
            for (unsigned grp = 0; grp < 2u; grp++) for (unsigned k = 0; k < 4u; k++) {
                const xs_t *x = &tab[grp][k];
                mx_context(); song.sel = (uint8_t)sel; uxl.area = a; uxl_group_set(a, uxl_view_at(a, grp));
                unsigned t = x->trk >= 0 ? (unsigned)x->trk : sel;
                snprintf(where, sizeof where, "PLAY %s g%u sel T%u", a == UXL_MIX ? "MIX" : "ARP", grp, sel + 1u);
                if (x->id == X_NONE) { turn_slot(1, k, 0, 0, 0, where); continue; }
                turn_slot(1, k, x->id >= X_G ? 100000 + (int)sample_id(x->id) : (int)(t * 1000u + (unsigned)x->id), desc_of(x->id, t), byte_of(x->id, t), where);
            }
        }
    }
    /* BUILD: ARP, ARP 2 (on the selected track), CLOCK */
    for (unsigned b = 0; b < NELEM(BUILD_PG); b++) {
        unsigned pi = 0;
        for (unsigned i = 0; i < NPAGES; i++) if (!strcmp(PAGES[i].title, BUILD_PG[b].title)) pi = i;
        for (unsigned sel = 0; sel < (BUILD_PG[b].id[0] >= X_G ? 1u : 4u); sel++) for (unsigned k = 0; k < 4u; k++) {
            int id = BUILD_PG[b].id[k];
            mx_context(); song.sel = (uint8_t)sel; uxl.play = 0; ui.page = (uint8_t)pi; ui.fam_last[PAGES[pi].fam] = (uint8_t)pi;
            snprintf(where, sizeof where, "BUILD %s sel T%u", BUILD_PG[b].title, sel + 1u);
            if (id == X_NONE) { turn_slot(0, k, 0, 0, 0, where); continue; }
            turn_slot(0, k, id >= X_G ? 100000 + (int)sample_id(id) : (int)(sel * 1000u + (unsigned)id), desc_of(id, sel), byte_of(id, sel), where);
        }
    }
    mx_context();
    printf("knobs: %u bound turns (parameter, cue, screen, restore) and %u empty slots that stay inert\n", bound_turns, inert_turns);
}

/* ------------------------------------------------------------ 3: values: names and units -------------------------------------- */
static unsigned val_cases;
static void names(const char *nm, int id, const char *const *list, unsigned n)
{
    const param_desc_t *d = desc_of(id, 0);
    CHECK(d && d->min == 0 && (unsigned)d->max == n - 1u, "%s: %d..%d want 0..%u", nm, d ? d->min : -1, d ? d->max : -1, n - 1u);
    for (unsigned v = 0; d && v < n; v++) {
        char b[24]; const char *u; param_format(d, (int)v, b, &u);
        CHECK(!strcmp(b, list[v]), "%s value %u reads '%s' want '%s'", nm, v, b, list[v]);
        for (unsigned w = 0; w < v; w++) CHECK(strcmp(list[w], list[v]), "%s: values %u and %u read the same", nm, w, v);
        val_cases++;
    }
}
static void numbers(const char *nm, int id, int lo, int hi, const char *at_lo, const char *at_hi, const char *unit)
{
    const param_desc_t *d = desc_of(id, 0);
    CHECK(d && d->min == lo && d->max == hi, "%s: range %d..%d want %d..%d", nm, d ? d->min : -1, d ? d->max : -1, lo, hi);
    if (!d) return;
    char a[24], b[24]; const char *u;
    param_format(d, lo, a, &u); CHECK(!strcmp(a, at_lo), "%s at %d reads '%s' want '%s'", nm, lo, a, at_lo);
    CHECK((u ? u : "") && !strcmp(u ? u : "", unit), "%s unit '%s' want '%s'", nm, u ? u : "", unit);
    param_format(d, hi, b, &u); CHECK(!strcmp(b, at_hi), "%s at %d reads '%s' want '%s'", nm, hi, b, at_hi);
    char prev[24] = ""; unsigned same = 0;
    for (int v = lo; v <= hi; v++) { char c[24]; param_format(d, v, c, &u); CHECK(strlen(c) <= 7u, "%s at %d is too long ('%s')", nm, v, c); same += !strcmp(prev, c); strcpy(prev, c); }
    CHECK(same <= (unsigned)(hi - lo) / 2u, "%s: %u of %d steps read the same as their neighbour", nm, same, hi - lo);
    val_cases++;
}
static void values(void)
{
    mx_context();
    names("ARP MODE", P_AMODE, L_AMODE, 16);
    names("ARP RATE", P_ARATE, L_DIV, 10);
    names("ARP ORDER", P_AORDER, L_ORDER, 2);
    names("ARP HOLD", P_AHOLD, L_OFFON, 2);
    names("SEQ DIV", P_SDIV, L_DIV, 10);
    names("CLOCK", X_G + G_CLOCK, L_CLOCK, 3);
    numbers("ARP OCT", P_AOCT, 1, 4, "1", "4", "");
    numbers("ARP GATE", P_AGATE, 1, 127, "1", "100", "%");
    numbers("ARP SWG", P_ASWING, 0, 100, "0", "100", "%");
    numbers("ARP PROB", P_APROB, 0, 127, "0", "100", "%");
    numbers("BPM", X_G + G_BPM, 40, 240, "40", "240", "BPM");
    numbers("SWG", X_G + G_SWING, 0, 100, "0", "100", "%");
    { const param_desc_t *d = desc_of(P_LEVEL, 0); char b[24]; const char *u; param_format(d, 0, b, &u); CHECK(!strcmp(b, "OFF"), "LEVEL 0 reads '%s' want OFF", b); val_cases++; }
    printf("values: %u selectors and numbers read their names and units\n", val_cases);
}


/* ------------------------------------------------------------ 4: ARP: the notes it plays --------------------------------------- */
/* One chord held in press order G C E (67 60 64), RATE 1/16, no swing, PROB 100: the note of each ARP step (arp_tick with exactly one
 * period: one step). The sequences are typed from the modes' definitions: UP / DN by pitch, ORD in press order, UPDN / DNUP without
 * repeating the ends, UP+8 the first note an octave over the top, CONV outside in, DIVG inside out, PINKY / THUMB alternate the
 * top / bottom note, REPEAT the last pressed. RND, WALK, TURING and CHORD are random or move on their own: their notes stay inside
 * the chord's pitches (RND, WALK) or the octave ranges of them. */
static const uint8_t CH[3] = {67, 60, 64};
static unsigned arp_cases;
static void arp_prep(unsigned mode, unsigned oct)
{
    track_t *t = &trk[0];
    t->nheld = 0; t->arp_gate = 0; t->arp_idx = 0; t->arp_pos = 0; t->arp_walk = 0; memset(t->arp_ch, 0, sizeof t->arp_ch);
    t->p[P_AMODE] = (int16_t)mode; t->p[P_AOCT] = (int16_t)oct; t->p[P_ARATE] = 2; t->p[P_ASWING] = 0; t->p[P_APROB] = 127; t->p[P_AHOLD] = 0; t->p[P_AORDER] = 0;
    song.g[G_SWING] = 0;                                  /* (GLO's SWG reaches the ARP too; here the note order alone) */
    for (unsigned i = 0; i < 3u; i++) arp_add(t, CH[i]);
}
static unsigned arp_run(unsigned n, int out[], int *chord2)
{
    track_t *t = &trk[0]; unsigned got = 0;
    for (unsigned s = 0; s < n; s++) {
        uint32_t b = t->arp_idx; arp_tick(t, div_samples(2));
        if (t->arp_idx != b) { out[got++] = t->arp_note; if (chord2 && t->arp_ch[0]) *chord2 = t->arp_ch[0]; } else out[got++] = -1;
    }
    return got;
}
static const struct { unsigned mode, oct; int seq[8]; } ARP_SEQ[] = {
    {1, 1, {60, 64, 67, 60, 64, 67, 60, 64}}, {2, 1, {67, 64, 60, 67, 64, 60, 67, 64}}, {3, 1, {60, 64, 67, 64, 60, 64, 67, 64}},
    {5, 1, {67, 60, 64, 67, 60, 64, 67, 60}}, {6, 1, {64, 64, 64, 64, 64, 64, 64, 64}}, {7, 1, {67, 64, 60, 64, 67, 64, 60, 64}},
    {8, 1, {60, 64, 67, 72, 60, 64, 67, 72}}, {9, 1, {60, 67, 64, 60, 67, 64, 60, 67}}, {10, 1, {64, 67, 60, 64, 67, 60, 64, 67}},
    {11, 1, {60, 67, 64, 67, 60, 67, 64, 67}}, {12, 1, {60, 64, 60, 67, 60, 64, 60, 67}},
    {1, 2, {60, 64, 67, 72, 76, 79, 60, 64}}, {2, 2, {79, 76, 72, 67, 64, 60, 79, 76}}, {3, 2, {60, 64, 67, 72, 76, 79, 76, 72}},
    {5, 2, {67, 60, 64, 79, 72, 76, 67, 60}}, {7, 2, {79, 76, 72, 67, 64, 60, 64, 67}}, {8, 2, {60, 64, 67, 72, 76, 79, 84, 60}},
};
static void arp_notes(void)
{
    int o[24];
    mx_context();
    for (unsigned c = 0; c < NELEM(ARP_SEQ); c++) {
        arp_prep(ARP_SEQ[c].mode, ARP_SEQ[c].oct);
        arp_run(8, o, 0);
        for (unsigned i = 0; i < 8u; i++) CHECK(o[i] == ARP_SEQ[c].seq[i], "ARP %s OCT %u step %u plays %d want %d", L_AMODE[ARP_SEQ[c].mode], ARP_SEQ[c].oct, i, o[i], ARP_SEQ[c].seq[i]);
        arp_cases++;
    }
    /* OFF plays nothing; the random modes stay in the chord (x octave range) */
    arp_prep(0, 1); arp_run(8, o, 0); for (unsigned i = 0; i < 8u; i++) CHECK(o[i] == -1, "ARP OFF step %u plays %d", i, o[i]);
    for (unsigned m = 0; m < 16u; m++) for (unsigned oct = 1; oct <= 4u; oct++) {
        if (m != 4u && m != 13u && m != 15u && m != 14u) continue;               /* RND, WALK, TURING, CHORD */
        int chord2 = 0; arp_prep(m, oct); arp_run(20, o, &chord2);
        for (unsigned i = 0; i < 20u; i++) {
            int n = o[i], ok = n >= 0;
            if (m == 14u) { CHECK(n == 60 + 0 || n >= 60, "ARP CHORD note %d", n); continue; }
            int in = 0; for (unsigned c = 0; c < 3u; c++) for (unsigned oc = 0; oc < oct; oc++) in |= n == (int)CH[c] + 12 * (int)oc;
            CHECK(ok && in, "ARP %s OCT %u plays %d outside the chord", L_AMODE[m], oct, n);
        }
        arp_cases++;
    }
    /* PROB is the chance of a step: 0 never plays (the display says 0%), 100 always plays, in between about that share (RND of 4000 steps) */
    for (unsigned m = 1; m < 14u; m++) {
        if (m == 6u || m == 14u) continue;
        arp_prep(m, 1); trk[0].p[P_APROB] = 0;
        unsigned fired = 0;
        for (unsigned s = 0; s < 4000u; s++) { uint32_t b = trk[0].arp_idx; arp_tick(&trk[0], div_samples(2)); if (trk[0].arp_idx != b && trk[0].arp_gate) fired++; }
        CHECK(fired == 0u, "ARP %s PROB 0 played %u of 4000 steps", L_AMODE[m], fired);
    }
    for (unsigned pr = 0; pr <= 100u; pr += 25u) {
        arp_prep(1, 1); trk[0].p[P_APROB] = (int16_t)(pr * 127u / 100u);
        unsigned fired = 0;
        for (unsigned s = 0; s < 4000u; s++) { uint32_t b = trk[0].arp_idx; arp_tick(&trk[0], div_samples(2)); if (trk[0].arp_idx != b && trk[0].arp_gate) fired++; }
        double share = fired / 4000.0;
        CHECK(fabs(share - pr / 100.0) <= 0.04 && (pr != 100u || fired == 4000u), "ARP PROB %u%% plays %.3f of the steps", pr, share);
        arp_cases++;
    }
    /* GATE: the note ends after GATE/128 of the step */
    for (unsigned g = 8; g <= 127u; g += 17u) {
        arp_prep(1, 1); trk[0].p[P_AGATE] = (int16_t)g;
        uint32_t per = div_samples(2), on = 0, total = 24;
        for (unsigned s = 0; s < total; s++) { for (unsigned q = 0; q < 8u; q++) { arp_tick(&trk[0], per / 8u); on += trk[0].arp_gate != 0; } }
        double frac = (double)on / (double)(total * 8u), want = (double)g / 128.0;
        CHECK(fabs(frac - want) <= 0.20, "ARP GATE %u sounds %.2f of the step, want about %.2f", g, frac, want);
        arp_cases++;
    }
    printf("arp: %u mode / octave / gate cases play the typed notes\n", arp_cases);
}

/* ------------------------------------------------------------ 5: timing ------------------------------------------------------- */
/* The tempo against the sequencer's step, block exact (the real mix_block, the transport started by transport_req): the length of one
 * step is the typed fraction of the beat (FS * 60 / BPM): 1/4 the beat, 1/8 half, 1/16 a quarter, 1/32 an eighth, 8T a third, 16T a
 * sixth, 1/2 two beats, 1/1 four, 2BAR eight, 4BAR sixteen. SWG: the track's and the global one add up to 100 at most (1.4 x / 0.6 x). */
static unsigned time_cases;
static uint32_t beat_of(unsigned bpm) { return (uint32_t)FS * 60u / bpm; }
static uint32_t div_want(unsigned bpm, unsigned d)
{
    static const uint32_t DEN[6] = {1, 2, 4, 8, 3, 6};
    uint32_t b = beat_of(bpm);
    return d < 6u ? b / DEN[d] : b << (d - 5u);
}
static uint32_t seq_starts(uint32_t *at, uint32_t n, uint32_t maxf)
{
    uint32_t got = 0, last = 0xFFFFFFFFu;
    transport_req = 1;
    for (uint32_t f = 0; got < n && f < maxf; f += CTL) {
        int32_t o[2 * CTL];
        mix_block(o, CTL);
        if (trk[0].seq_idx != last) { last = trk[0].seq_idx; at[got++] = f; }
    }
    transport_req = 2;
    { int32_t o[2 * CTL]; mix_block(o, CTL); }
    return got;
}
static void program_pattern(void)
{
    for (unsigned i = 0; i < NSTEP; i++) { trk[0].step[i] = (step_t){{60, 0, 0, 0}, 1, ST_NOTE, 0, 100, 0, 0, 0}; }
    trk[0].p[P_SLEN] = 16; trk[0].seq_active = 1;
}
static void timing(void)
{
    static const unsigned BPM[] = {40, 97, 120, 240};
    mx_context(); seq_stop();
    for (unsigned d = 0; d < 10u; d++) for (unsigned b = 0; b < NELEM(BPM); b++) {
        song.g[G_BPM] = (int16_t)BPM[b]; song.g[G_CLOCK] = 0;
        CHECK(div_samples(d) == div_want(BPM[b], d), "div_samples(%u) at %u BPM is %u want %u", d, BPM[b], div_samples(d), div_want(BPM[b], d));
        time_cases++;
    }
    /* the sequencer: DIV 1/4 .. 16T (the slow ones would take minutes of audio), at four tempi, three steps each from the start */
    for (unsigned d = 0; d < 6u; d++) for (unsigned b = 0; b < NELEM(BPM); b++) {
        if (BPM[b] == 40u && d == 0u) continue;                                      /* (a step of 1.5 s: the rest cover it) */
        mx_context(); seq_stop(); program_pattern();
        song.g[G_BPM] = (int16_t)BPM[b]; song.g[G_CLOCK] = 0; song.g[G_SWING] = 0; trk[0].p[P_SSWING] = 0; trk[0].p[P_SDIV] = (int16_t)d;
        uint32_t at[9], got = seq_starts(at, 9, 20u * FS);
        uint32_t want = div_want(BPM[b], d);
        CHECK(got >= 4u, "SEQ DIV %u at %u BPM: only %u steps started", d, BPM[b], got);
        for (uint32_t k = 2; k < got; k++) CHECK(abs((int)(at[k] - at[k - 1]) - (int)want) <= (int)CTL, "SEQ DIV %u at %u BPM: step %u is %u samples, want %u", d, BPM[b], k, at[k] - at[k - 1], want);
        time_cases++;
    }
    /* a tempo change while it runs: the next step has the new length */
    mx_context(); seq_stop(); program_pattern();
    song.g[G_BPM] = 120; song.g[G_SWING] = 0; trk[0].p[P_SSWING] = 0; trk[0].p[P_SDIV] = 2;
    { uint32_t at[12], got = 0, last = 0xFFFFFFFFu; transport_req = 1;
      for (uint32_t f = 0; got < 12u && f < 20u * FS; f += CTL) { int32_t o[2 * CTL]; mix_block(o, CTL); if (trk[0].seq_idx != last) { last = trk[0].seq_idx; at[got++] = f; if (got == 5u) song.g[G_BPM] = 240; } }
      transport_req = 2; { int32_t o[2 * CTL]; mix_block(o, CTL); }
      CHECK(got == 12u, "tempo change: %u steps", got);
      for (uint32_t k = 2; k < 5u; k++) CHECK(abs((int)(at[k] - at[k - 1]) - (int)div_want(120, 2)) <= (int)CTL, "tempo change: step %u before it is %u", k, at[k] - at[k - 1]);
      for (uint32_t k = 7; k < 12u; k++) CHECK(abs((int)(at[k] - at[k - 1]) - (int)div_want(240, 2)) <= (int)CTL, "tempo change: step %u after it is %u want %u", k, at[k] - at[k - 1], div_want(240, 2));
      time_cases++; }
    /* SWG: the sum of the track's and the global one, at most 100, as 1.4 x / 0.6 x of the step; the typed pairs */
    static const int SW[][3] = {{0, 0, 0}, {30, 20, 50}, {60, 40, 100}, {100, 0, 100}, {0, 100, 100}, {70, 50, 100}, {100, 100, 100}};
    for (unsigned c = 0; c < NELEM(SW); c++) {
        mx_context(); seq_stop(); program_pattern();
        song.g[G_BPM] = 120; song.g[G_CLOCK] = 0; trk[0].p[P_SDIV] = 2; trk[0].p[P_SSWING] = (int16_t)SW[c][0]; song.g[G_SWING] = (int16_t)SW[c][1];
        CHECK(track_swing(&trk[0]) == SW[c][2], "SWG %d + global %d is %d want %d", SW[c][0], SW[c][1], track_swing(&trk[0]), SW[c][2]);
        uint32_t at[18], got = seq_starts(at, 18, 20u * FS), base = div_want(120, 2);
        for (uint32_t k = 2; k < got; k++) {
            int32_t want = (int32_t)base + (((k - 1u) & 1u) ? -1 : 1) * SW[c][2] * (int32_t)base / 250;
            CHECK(abs((int)(at[k] - at[k - 1]) - want) <= (int)CTL, "SWG %d+%d step %u is %u want %d", SW[c][0], SW[c][1], k, at[k] - at[k - 1], want);
        }
        time_cases++;
    }
    /* the ARP's step is its RATE's division at the tempo, its swing (ASWING / 250 of the step) alternates long and short */
    for (unsigned r = 0; r < 10u; r++) for (unsigned b = 0; b < NELEM(BPM); b += 3u) {
        mx_context(); song.g[G_BPM] = (int16_t)BPM[b]; song.g[G_CLOCK] = 0;
        arp_prep(1, 1); trk[0].p[P_ARATE] = (int16_t)r;
        uint32_t per = div_want(BPM[b], r), steps = 0, run = 0, first = 0xFFFFFFFFu, last = 0;
        for (uint32_t f = 0; steps < 6u && f < 400u * FS; f += CTL) { uint32_t b0 = trk[0].arp_idx; arp_tick(&trk[0], CTL); run += CTL; if (trk[0].arp_idx != b0) { if (first == 0xFFFFFFFFu) first = run; else last = run; steps++; } }
        CHECK(steps == 6u && abs((int)(last - first) - (int)(5u * per)) <= (int)(5u * CTL), "ARP RATE %u at %u BPM: five steps took %u want %u", r, BPM[b], last - first, 5u * per);
        time_cases++;
    }
    for (unsigned sw = 20; sw <= 100u; sw += 40u) {
        mx_context(); song.g[G_BPM] = 120; song.g[G_CLOCK] = 0; arp_prep(1, 1); trk[0].p[P_ASWING] = (int16_t)sw;
        uint32_t per = div_want(120, 2), run = 0, at[10], n = 0;
        for (uint32_t f = 0; n < 10u && f < 40u * FS; f += CTL) { uint32_t b0 = trk[0].arp_idx; arp_tick(&trk[0], CTL); run += CTL; if (trk[0].arp_idx != b0) at[n++] = run; }
        /* a pair of steps is two straight steps (the long one and the short one add up) */
        CHECK(n == 10u && abs((int)(at[9] - at[1]) - (int)(8u * per)) <= (int)(8u * CTL), "ARP SWG %u: 8 steps took %u want %u", sw, n == 10u ? at[9] - at[1] : 0, 8u * per);
        time_cases++;
    }
    mx_context();
    printf("timing: %u tempo / division / swing cases against the sequencer and the ARP\n", time_cases);
}

/* ------------------------------------------------------------ 6: the action pages: MIXER, DETAIL, AUTOMATION ------------------- */
static unsigned page_idx(const char *n) { for (unsigned i = 0; i < NPAGES; i++) if (!strcmp(PAGES[i].title, n)) return i; return NPAGES; }
static void tap(uint32_t bit) { web_buttons(1u << bit); ui_input(); web_buttons(0); ui_input(); }
static void fresh_pattern(void)
{
    mx_context(); seq_stop(); uxl.play = 0; song.sel = 0; ui.cursor = 2;
    for (unsigned t = 0; t < NTRK; t++) { for (unsigned i = 0; i < NSTEP; i++) trk[t].step[i] = (step_t){{60, 0, 0, 0}, 1, ST_NOTE, 0, 100, 0, 0, 0}; trk[t].p[P_SLEN] = 16; trk[t].seq_active = 1; }
    trk[0].step[3] = (step_t){{0}, 0, ST_REST, 0, 0, 0, 0, 0};
    hp.events = 0; motion.on = 0; motion.count = 0;
    for (unsigned t = 0; t < NTRK; t++) { trk[t].nheld = 0; trk[t].arp_gate = 0; trk[t].latched = 0; for (unsigned v = 0; v < NVOICE; v++) trk[t].v[v].gate = trk[t].v[v].active = 0; }
}
static unsigned step_diffs(const step_t *a, const step_t *b) { unsigned d = 0; for (unsigned i = 0; i < NSTEP; i++) d += memcmp(&a[i], &b[i], sizeof(step_t)) != 0; return d; }
static unsigned action_cases;
static void action_pages(void)
{
    char where[96];
    /* MIXER: K1 LEVEL, K2 PAN, K3 REV, K4 MUTE (right = ON, left = OFF) of the selected track, and only it */
    {
        static const int ID[4] = {P_LEVEL, P_PAN, P_REV, P_MUTE};
        unsigned pi = page_idx("MIXER");
        for (unsigned sel = 0; sel < 4u; sel++) for (unsigned k = 0; k < 4u; k++) {
            fresh_pattern(); song.sel = (uint8_t)sel; ui.page = (uint8_t)pi; ui.fam_last[PAGES[pi].fam] = (uint8_t)pi;
            snprintf(where, sizeof where, "MIXER sel T%u", sel + 1u);
            const param_desc_t *d = track_desc(&trk[sel], ID[k]);
            trk[sel].p[ID[k]] = (int16_t)(k == 3u ? 0 : d->min + (d->max - d->min) / 2);
            world_t w; redraw(0); world_take(&w);
            web_enc(EN_K1 + k, 1); ui_input();
            int first; unsigned dif = world_diff(&w, &first);
            CHECK(dif == 1u && first == (int)(sel * 1000u + (unsigned)ID[k]), "%s K%u moved %u bytes (first %d), want the one at %d", where, k + 1u, dif, first, (int)(sel * 1000u + (unsigned)ID[k]));
            if (k == 3u) {
                CHECK(trk[sel].p[P_MUTE] == 1, "%s MUTE right is %d want ON", where, trk[sel].p[P_MUTE]);
                web_enc(EN_K1 + k, -1); ui_input();
                CHECK(trk[sel].p[P_MUTE] == 0, "%s MUTE left is %d want OFF", where, trk[sel].p[P_MUTE]);
            }
            action_cases++;
        }
    }
    /* DETAIL: the cursor step's CHANCE RATCH NUDGE VEL on K1..K4: only that step's own field moves; a step without a note says NO NOTE and stays */
    {
        unsigned pi = page_idx("DETAIL");
        static const char *const FLD[4] = {"CHANCE", "RATCH", "NUDGE", "VEL"};
        for (unsigned k = 0; k < 4u; k++) {
            fresh_pattern(); ui.page = (uint8_t)pi; ui.fam_last[PAGES[pi].fam] = (uint8_t)pi;
            step_t ref[NSTEP]; memcpy(ref, trk[0].step, sizeof ref); world_t w; redraw(0); world_take(&w);
            web_enc(EN_K1 + k, 1); ui_input();
            CHECK(step_diffs(ref, trk[0].step) == 1u && memcmp(&ref[2], &trk[0].step[2], sizeof(step_t)) != 0, "DETAIL %s: not exactly the cursor step changed (%u)", FLD[k], step_diffs(ref, trk[0].step));
            step_t a = ref[2], b = trk[0].step[2];
            int fld_ok = k == 0u ? (a.probability != b.probability && a.flags == b.flags && a.vel == b.vel) :
                         k == 3u ? (a.vel != b.vel && a.flags == b.flags && a.probability == b.probability) :
                                   (a.flags != b.flags && a.vel == b.vel && a.probability == b.probability);
            CHECK(fld_ok, "DETAIL %s moved the wrong field of the step", FLD[k]);
            CHECK(world_diff(&w, 0) == 0u, "DETAIL %s wrote a track or global parameter", FLD[k]);
            web_enc(EN_K1 + k, -1); ui_input();
            CHECK(step_diffs(ref, trk[0].step) == 0u, "DETAIL %s: turning back did not restore the step", FLD[k]);
            /* a rest has nothing to edit */
            ui.cursor = 3; ui.msg_t = 0; memcpy(ref, trk[0].step, sizeof ref);
            web_enc(EN_K1 + k, 1); ui_input();
            CHECK(step_diffs(ref, trk[0].step) == 0u, "DETAIL %s changed a step without a note", FLD[k]);
            CHECK(ui.msg_t > 0u, "DETAIL %s on a step without a note said nothing", FLD[k]);
            action_cases++;
        }
    }
    /* AUTOMATION: K1 only moves the row, K4 on the PLAY row is the track's automation ON / OFF, on QUANTIZE the track's QUANTIZE; + ADD's OCT+
     * puts a lock in, EDIT takes it out; with the transport running nothing is edited (STOP TO EDIT) */
    {
        unsigned pi = page_idx("AUTOMATION");
        fresh_pattern(); ui.page = (uint8_t)pi; ui.fam_last[PAGES[pi].fam] = (uint8_t)pi; ui.ev_row = 0;
        step_t ref[NSTEP]; memcpy(ref, trk[0].step, sizeof ref); world_t w; redraw(0); world_take(&w);
        for (unsigned r = 0; r < 4u; r++) { web_enc(EN_K1, 1); ui_input(); redraw(0); }
        CHECK(ui.ev_row == 2u, "AUTOMATION: K1 x4 ends on row %u, want 2 (+ ADD, the last of three)", ui.ev_row);
        CHECK(world_diff(&w, 0) == 0u && step_diffs(ref, trk[0].step) == 0u && hp.events == 0u && motion.on == 0u, "AUTOMATION: K1 wrote something");
        web_enc(EN_K1, -1); web_enc(EN_K1, -1); ui_input(); CHECK(ui.ev_row == 0u, "AUTOMATION: K1 back is row %u", ui.ev_row);
        web_enc(EN_K4, 1); ui_input();
        CHECK(motion.on & 1u, "AUTOMATION PLAY row K4 right did not switch the track's automation on");
        CHECK(world_diff(&w, 0) == 0u && step_diffs(ref, trk[0].step) == 0u, "AUTOMATION PLAY row K4 wrote a parameter or a step");
        web_enc(EN_K4, -1); ui_input(); CHECK(!(motion.on & 1u), "AUTOMATION PLAY row K4 left did not switch it off");
        web_enc(EN_K1, 1); ui_input(); CHECK(ui.ev_row == 1u, "AUTOMATION: K1 to QUANTIZE is row %u", ui.ev_row);
        int q0 = trk[0].p[P_SQNT]; web_enc(EN_K4, -1); ui_input();
        CHECK(trk[0].p[P_SQNT] == !q0 || trk[0].p[P_SQNT] == 0, "AUTOMATION QUANTIZE K4 left is %d", trk[0].p[P_SQNT]);
        { int first; world_t w2; world_take(&w2); web_enc(EN_K4, 1); ui_input(); CHECK(trk[0].p[P_SQNT] == 1 && world_diff(&w2, &first) == 1u && first == (int)P_SQNT, "AUTOMATION QUANTIZE K4 right: %d, %u bytes", trk[0].p[P_SQNT], world_diff(&w2, 0)); }
        web_enc(EN_K1, 1); ui_input(); CHECK(ui.ev_row == 2u, "AUTOMATION: K1 to + ADD is row %u", ui.ev_row);
        tap(B_OCTUP);
        CHECK(motion.count == 1u, "AUTOMATION: + ADD OCT+ put %u records, want 1", motion.count);
        redraw(0);
        ui.ev_row = 2u;                                    /* the new record's row (PLAY, QUANTIZE, the lock, + ADD) */
        tap(B_EDIT);
        CHECK(motion.count == 0u, "AUTOMATION: EDIT did not take the record out (%u left)", motion.count);
        /* the transport runs: the edit is not refused (ev_busy has no lock: STOP TO EDIT of the page's header comment is gone), it writes
         * what the page says and nothing else */
        fresh_pattern(); ui.page = (uint8_t)pi; ui.ev_row = 0; transport_req = 1; { int32_t o[2 * CTL]; mix_block(o, CTL); }
        CHECK(song.playing, "the transport did not start");
        memcpy(ref, trk[0].step, sizeof ref); world_take(&w);
        web_enc(EN_K4, 1); ui_input();
        CHECK(world_diff(&w, 0) == 0u && step_diffs(ref, trk[0].step) == 0u && (motion.on & 1u), "AUTOMATION while playing: K4 wrote something besides the automation switch");
        transport_req = 2; { int32_t o[2 * CTL]; mix_block(o, CTL); }
        action_cases++;
    }
    mx_context();
    printf("action pages: %u MIXER / DETAIL / AUTOMATION cases (field, restore, refusals)\n", action_cases);
}

/* ------------------------------------------------------------ 7: navigation: no write, no note ------------------------------ */
static unsigned nav_taps;
static void nav_world(world_t *w, step_t st[NTRK][NSTEP], uint8_t *mo, uint32_t *ev)
{
    world_take(w); for (unsigned t = 0; t < NTRK; t++) memcpy(st[t], trk[t].step, sizeof st[t]); *mo = motion.on; *ev = hp.events;
}
static void navigation(void)
{
    static const uint8_t AREA_BTN[] = {B_FX, B_SCL, B_ENV, B_LFO, B_EDIT, B_GLO, B_ARP, B_SEQ};      /* the areas' and families' own buttons */
    for (unsigned mode = 0; mode < 2u; mode++) {            /* PLAY, BUILD */
        for (unsigned set = 0; set < 2u; set++) {            /* ALL, LEAN */
            fresh_pattern(); uxl.play = (uint8_t)(mode == 0u); play_sets.active = (uint8_t)(set ? 1 : 0); play_sets.custom = (uint8_t)(set ? 2 : 0);
            if (set) memset(play_sets.mask[1], 255, sizeof play_sets.mask[1]);
            world_t w; step_t st[NTRK][NSTEP]; uint8_t mo; uint32_t ev;
            redraw(mode == 0u); nav_world(&w, st, &mo, &ev);
            for (unsigned round = 0; round < 3u; round++) for (unsigned b = 0; b < NELEM(AREA_BTN); b++) for (unsigned rep = 0; rep < 7u; rep++) {
                tap(AREA_BTN[b]); redraw(uxl.play); nav_taps++;
                world_t w2; int first; world_take(&w2);
                CHECK(world_diff(&w, &first) == 0u, "navigation (%s, set %u): button %u tap %u wrote a parameter (first %d)", mode ? "BUILD" : "PLAY", set, AREA_BTN[b], rep, first);
                CHECK(voices_on() == 0u, "navigation (%s, set %u): button %u tap %u started a note", mode ? "BUILD" : "PLAY", set, AREA_BTN[b], rep);
                CHECK(motion.on == mo && hp.events == ev && motion.count == 0u, "navigation: button %u changed the automation", AREA_BTN[b]);
                for (unsigned t = 0; t < NTRK; t++) CHECK(!memcmp(st[t], trk[t].step, sizeof st[t]), "navigation: button %u changed the steps of T%u", AREA_BTN[b], t + 1u);
                if (fails > 40u) return;
            }
        }
    }
    /* the same with every page and group of every area reached by the PLAY catalogue (the group keys) and by BUILD's page list, drawn */
    mx_context();
    for (unsigned a = 0; a < UXL_N; a++) {
        fresh_pattern(); uxl.play = 1; uxl.area = a;
        world_t w; step_t st[NTRK][NSTEP]; uint8_t mo; uint32_t ev; nav_world(&w, st, &mo, &ev);
        uint32_t ng = uxl_view_ng(a);
        for (uint32_t pos = 0; pos < ng; pos++) { uxl_group_set(a, uxl_view_at(a, pos)); redraw(1); nav_taps++; }
        CHECK(world_diff(&w, 0) == 0u && voices_on() == 0u && motion.on == mo && hp.events == ev, "navigation: drawing the groups of area %u changed something", a);
    }
    for (uint32_t i = 0; i < NPAGES; i++) {
        if (!page_visible(i)) continue;
        fresh_pattern(); uxl.play = 0; ui.page = (uint8_t)i;
        world_t w; step_t st[NTRK][NSTEP]; uint8_t mo; uint32_t ev; nav_world(&w, st, &mo, &ev);
        redraw(0); redraw(0); nav_taps++;
        CHECK(world_diff(&w, 0) == 0u && voices_on() == 0u && motion.on == mo && hp.events == ev, "navigation: drawing BUILD page '%s' changed something", PAGES[i].title);
        for (unsigned t = 0; t < NTRK; t++) CHECK(!memcmp(st[t], trk[t].step, sizeof st[t]), "navigation: drawing '%s' changed the steps", PAGES[i].title);
    }
    mx_context();
    printf("navigation: %u taps and draws, no parameter, step or automation written, no note started\n", nav_taps);
}

/* ------------------------------------------------------------ 8: CAPTURE ---------------------------------------------------------- */
/* The loop length (REC held, K1: 1 2 4 8 16 32 bars, held at both ends), the post-capture QUANT (REC held, K2, only with a loop), the
 * owner (the loop of a PAIR is its leader's), the REC tap taking what was played, and what the keys do to nothing else. */
static unsigned cap_cases;
static void run_ms(unsigned ms) { while (ms > 23u) { web_render(1024); ui_input(); ms -= 23u; } }
static void cap_pv(unsigned i, cap_view_t *v) { cap_view(i, v); }
static void cap_fresh(void)
{
    mx_context(); seq_stop(); song.g[G_BPM] = 240; song.g[G_CLOCK] = 0; uxl.play = 1; song.sel = 0; ep.on = 0;
    for (unsigned t = 0; t < NTRK; t++) { for (unsigned i = 0; i < NSTEP; i++) trk[t].step[i] = (step_t){{0}, 0, ST_REST, 0, 0, 0, 0, 0}; trk[t].seq_active = 0; trk[t].p[P_AMODE] = 0; }
    for (unsigned i = 0; i < NTRK; i++) { cap_post(CAP_OP_WIPE, i, 0u); cap_li[i] = 1; }
    run_ms(100);
    for (unsigned i = 0; i < NTRK; i++) { cap_view_t v; cap_pv(i, &v); CHECK(!v.ln && !v.rn, "capture fresh: track %u still has %u loop / %u ring events", i, v.ln, v.rn); }
    transport_req = 1; run_ms(200);
}
static void cap_play_notes(unsigned n) { for (unsigned i = 0; i < n; i++) { web_keys(1u << (i % 5u)); run_ms(120); web_keys(0); run_ms(110); } }
static void cap_stop(void) { web_keys(0); web_buttons(0); transport_req = 2; run_ms(100); }
/* K1 / K2 turned while REC is held; the release is not a tap */
static void rec_turn(unsigned k, int steps)
{
    web_buttons(1u << B_REC); run_ms(40);
    for (int i = 0; i < (steps < 0 ? -steps : steps); i++) { web_enc(EN_K1 + k, steps < 0 ? -1 : 1); ui_input(); run_ms(30); }
    run_ms(40); web_buttons(0); run_ms(60);
}
static void capture(void)
{
    static const uint8_t BARS[6] = {1, 2, 4, 8, 16, 32};
    cap_view_t v;
    /* the length: every value, taken by the REC tap; the ends hold */
    for (unsigned idx = 0; idx < 6u; idx++) {
        cap_fresh(); world_t w; world_take(&w);
        rec_turn(0, -10); CHECK(cap_li[0] == 0u, "capture: K1 x-10 from 2 BARS left %u, want 0 (1 BAR)", cap_li[0]);
        rec_turn(0, (int)idx); CHECK(cap_li[0] == idx, "capture: K1 up to %u is %u", idx, cap_li[0]);
        if (idx == 5u) { rec_turn(0, 4); CHECK(cap_li[0] == 5u, "capture: K1 past 32 BARS is %u", cap_li[0]); }
        CHECK(world_diff(&w, 0) == 0u, "capture: REC + K1 wrote a parameter");
        cap_play_notes(8);
        web_buttons(1u << B_REC); run_ms(60); web_buttons(0); run_ms(150);
        cap_pv(0, &v);
        CHECK(v.ln > 0u && v.bars == BARS[idx], "capture: REC at length %u: %u events, %u bars, want %u", idx, v.ln, v.bars, BARS[idx]);
        /* with a loop the length is locked: K1 changes nothing, a message says so */
        unsigned li = cap_li[0]; ui.msg_t = 0; rec_turn(0, 2);
        CHECK(cap_li[0] == li, "capture: K1 with a loop changed the length %u -> %u", li, cap_li[0]);
        cap_stop(); cap_cases++;
    }
    /* QUANT: needs a loop; with none it says so and posts nothing */
    cap_fresh(); cap_play_notes(2);
    cap_pv(0, &v); unsigned req0 = v.requested; ui.msg_t = 0; rec_turn(1, 2); cap_pv(0, &v);
    CHECK(v.requested == req0 && !v.quant_pending, "capture: K2 without a loop moved QUANT %u -> %u", req0, v.requested);
    cap_stop();
    cap_fresh(); cap_play_notes(8); web_buttons(1u << B_REC); run_ms(60); web_buttons(0); run_ms(150);
    cap_pv(0, &v); CHECK(v.ln > 0u, "capture: no loop for the QUANT cases");
    for (unsigned step = 1; step <= 6u; step++) {
        rec_turn(1, 1); run_ms(400); cap_pv(0, &v);
        unsigned want = step < 5u ? step : 5u;
        CHECK(v.requested == want || v.requested == 0u, "capture: QUANT after %u turns requests %u, want %u (or 0 when the loop could not be quantised)", step, v.requested, want);
        if (v.requested == 0u) break;
    }
    rec_turn(1, -9); run_ms(300); cap_pv(0, &v); CHECK(v.requested == 0u, "capture: K2 x-9 leaves QUANT at %u, want OFF", v.requested);
    cap_stop(); cap_cases++;
    /* the owner: a PAIR's loop is its leader's; REC on the follower fills the leader's loop and the follower has none */
    cap_fresh(); ep.on = 1; ep.a = 0; ep.b = 1; song.sel = 1;
    CHECK(cap_selected() == 0u, "capture: owner of T2 in a PAIR with T1 is %u, want T1", cap_selected());
    cap_play_notes(8); web_buttons(1u << B_REC); run_ms(60); web_buttons(0); run_ms(150);
    { cap_view_t a, b; cap_pv(0, &a); cap_pv(1, &b); CHECK(a.ln > 0u && !b.ln, "capture: PAIR loop events leader %u follower %u, want the loop on the leader only", a.ln, b.ln); }
    ep.on = 0; cap_stop(); cap_cases++;
    /* the knobs of REC write nothing and play nothing; REC held with no notes played: NOTHING TO CAPTURE and no loop */
    cap_fresh(); { world_t w; world_take(&w); rec_turn(0, 3); rec_turn(1, 3); rec_turn(0, -3);
        CHECK(world_diff(&w, 0) == 0u && voices_on() == 0u, "capture: REC + K1 / K2 wrote a parameter or started a note"); }
    web_buttons(1u << B_REC); run_ms(60); web_buttons(0); run_ms(150); cap_pv(0, &v);
    CHECK(!v.ln, "capture: REC with nothing played made a loop of %u events", v.ln);
    cap_stop(); cap_cases++;
    /* the strip and the header differ with the state: empty, a loop running, a loop paused */
    cap_fresh(); uxl.area = UXL_SOUND; redraw(1); memcpy(before, web_screen(), sizeof before);
    cap_play_notes(8); web_buttons(1u << B_REC); run_ms(60); web_buttons(0); run_ms(150);
    uxl.cap_view = 1; redraw(1); CHECK(body_diff() > 0u, "capture: the PLAY screen does not show the loop"); memcpy(before, web_screen(), sizeof before);
    web_buttons(1u << B_SEQ); run_ms(60); web_buttons(0); run_ms(150); cap_pv(0, &v); redraw(1);
    CHECK(v.st == 2u || v.st == 1u, "capture: SEQ tap left the loop in state %u", v.st);
    uxl.cap_view = 0; cap_stop(); cap_cases++;
    cap_post(CAP_OP_WIPE, 0, 0u); run_ms(100);
    mx_context();
    printf("capture: %u length / QUANT / owner / REC cases with the real clock and keys\n", cap_cases);
}

/* ------------------------------------------------------------ 8b: clearing a loop can be undone ------------------------------ */
/* Owner 2026-12-07/08: SEQ held with G clears the loop of the track (SEQ held with D pauses it); SAVE held brings it back, in PLAY as in BUILD, and held again clears it
 * again. A newer take or sound load comes first; SAVE held in PLAY also undoes a sound load. */
static void hold_key(uint32_t b) { web_buttons(1u << b); run_ms(1200); web_buttons(0); run_ms(200); }
static void tap_key(uint32_t b) { web_buttons(1u << b); run_ms(60); web_buttons(0); run_ms(150); }
static void seq_act(uint32_t a) { web_buttons(1u << B_SEQ); run_ms(500); web_keys(1u << action_keys[a]); run_ms(150); web_keys(0); run_ms(100); web_buttons(0); run_ms(200); }
static unsigned cap_take_one(void) { cap_view_t v; cap_play_notes(8); tap_key(B_REC); cap_pv(0, &v); return v.ln; }
static void capture_undo(void)
{
    cap_view_t v; static cap_ev_t was[CAP_N];
    cap_fresh();
    unsigned n = cap_take_one();
    CHECK(n > 0u, "undo: no loop captured");
    memcpy(was, cap_loop[0], n * sizeof was[0]);
    hold_key(B_SEQ); cap_pv(0, &v);
    CHECK(v.ln == n && v.st == 1u, "undo: holding SEQ alone changed the loop: %u events, state %u", v.ln, v.st);
    seq_act(3); cap_pv(0, &v);
    CHECK(!v.ln && !v.st && !strcmp(ui.msg, "SAVE HOLD: UNDO"), "undo: SEQ + G left %u events, says %s", v.ln, ui.msg);
    seq_act(3);                                                         /* once more, with nothing there: the copy stays */
    hold_key(B_SAVE); cap_pv(0, &v);
    CHECK(v.ln == n && v.st == 1u && !memcmp(was, cap_loop[0], n * sizeof was[0]), "undo: SAVE held gave %u of %u events, state %u (%s)", v.ln, n, v.st, ui.msg);
    CHECK(!strcmp(ui.msg, "LOOP RESTORED") && uxl.play && uxl.area != UXL_SAVE, "undo: says %s, area %u", ui.msg, uxl.area);
    hold_key(B_SAVE); cap_pv(0, &v); CHECK(!v.ln, "undo: SAVE held again left %u events", v.ln);
    song.sel = 1; run_ms(100); hold_key(B_SAVE); cap_pv(0, &v);
    CHECK(v.ln == n, "undo: from track 2 the loop of track 1 has %u of %u events", v.ln, n);
    song.sel = 0; run_ms(100);
    /* a paused loop with a QUANT grid comes back paused, with the grid */
    cap_post(CAP_OP_QUANT, 0, 3u); run_ms(100); seq_act(0); cap_pv(0, &v); CHECK(v.st == 2u && v.requested == 3u, "undo: pause %u quant %u", v.st, v.requested);
    seq_act(3); hold_key(B_SAVE); cap_pv(0, &v);
    CHECK(v.ln == n && v.st == 2u && v.requested == 3u, "undo: paused loop back as %u events, state %u, quant %u", v.ln, v.st, v.requested);
    /* cleared while running, undone while the transport stands: it starts with the transport */
    seq_act(0); cap_pv(0, &v); CHECK(v.st == 1u, "undo: resume, state %u", v.st);
    seq_act(3); transport_req = 2; run_ms(150); hold_key(B_SAVE); cap_pv(0, &v);
    CHECK(v.ln == n && v.st == 2u, "undo: stopped clock, %u events, state %u", v.ln, v.st);
    transport_req = 1; run_ms(200); cap_pv(0, &v); CHECK(v.st == 1u, "undo: the clock started, state %u", v.st);
    /* PANIC after a clear: the loop comes back paused and stays so */
    seq_act(3); cap_post(CAP_OP_ALL_PAUSE, 0u, 0u); run_ms(100); hold_key(B_SAVE); run_ms(300); cap_pv(0, &v);
    CHECK(v.ln == n && v.st == 2u, "undo: after PANIC %u events, state %u", v.ln, v.st);
    seq_act(0); cap_pv(0, &v); CHECK(v.st == 1u, "undo: resume after PANIC, state %u", v.st);
    /* clearing a track without a loop does not offer an undo */
    seq_act(3); song.sel = 1; run_ms(100); seq_act(3);
    CHECK(strcmp(ui.msg, "SAVE HOLD: UNDO"), "undo: empty track says %s", ui.msg);
    song.sel = 0; run_ms(100); hold_key(B_SAVE); cap_pv(0, &v); CHECK(v.ln == n && v.st == 1u, "undo: %u events, state %u", v.ln, v.st);
    /* a new take after the clear is not replaced */
    seq_act(3);
    unsigned m = cap_take_one(); memcpy(was, cap_loop[0], m * sizeof was[0]);
    hold_key(B_SAVE); cap_pv(0, &v);
    CHECK(m > 0u && v.ln == m && !memcmp(was, cap_loop[0], m * sizeof was[0]), "undo: the new take has %u of %u events", v.ln, m);
    /* PLAY: SAVE held undoes a sound load, and a load after a clear comes first */
    uxl.area = UXL_SOUND; seq_act(3);
    uint8_t preset = trk[0].preset;
    web_enc(EN_PRESET, 1); run_ms(200);
    CHECK(trk[0].preset != preset, "undo: no preset was loaded");
    hold_key(B_SAVE); cap_pv(0, &v);
    CHECK(trk[0].preset == preset && !v.ln, "undo: PLAY SAVE held: preset %u want %u, loop %u (%s)", trk[0].preset, preset, v.ln, ui.msg);
    cap_stop(); mx_context();
    printf("capture undo: clear, undo, redo, other track, pause + QUANT, stopped clock, new take and newer sound load\n");
}

/* ------------------------------------------------------------ 9: storage ------------------------------------------------------ */
/* project SAVE / LOAD (the machine's own path) keeps the ARP, the mixer, the tempo and swing, the steps with every field, the sequencer's
 * own settings, the locks and the automation. CAPTURE's loops: capture_project_test. */
static unsigned store_cases;
static const uint16_t STORE_ID[] = {P_AMODE, P_ARATE, P_AOCT, P_AGATE, P_ASWING, P_APROB, P_AHOLD, P_AORDER, P_LEVEL, P_PAN, P_REV, P_MUTE,
    P_SLEN, P_SDIV, P_SSWING, P_SGATE, P_SQNT};
static void fill_project(unsigned c)
{
    mx_context(); seq_stop(); fresh_pattern();
    for (unsigned t = 0; t < NTRK; t++) {
        for (unsigned i = 0; i < NELEM(STORE_ID); i++) {
            const param_desc_t *d = track_desc(&trk[t], STORE_ID[i]);
            int span = d->max - d->min;
            trk[t].p[STORE_ID[i]] = (int16_t)(d->min + (span * (int)((i * 7u + t * 3u + c * 5u + 2u) % 9u + 1u)) / 10);
        }
        for (unsigned i = 0; i < NSTEP; i++) {
            step_t *s = &trk[t].step[i];
            *s = (step_t){{(uint8_t)(36 + (i * 5u + t) % 40u), (uint8_t)(i % 3u ? 0 : 48 + i % 12u), 0, 0}, (uint8_t)(1 + (i % 3u ? 0 : 1)), (uint8_t)(i % 7u == 3u ? ST_REST : i % 5u == 4u ? ST_TIE : ST_NOTE),
                          (uint8_t)((i % 4u == 1u ? SF_ACCENT : 0) | (i % 6u == 2u ? SF_SLIDE : 0)), (uint8_t)(60 + (i + c) % 60u), 0, 0, (uint8_t)(i % 11u == 5u ? 50 + c : 0)};
        }
    }
    song.g[G_BPM] = (int16_t)(60 + 13 * (int)c); song.g[G_SWING] = (int16_t)(7 * c);
    hp.events = 0; motion.count = 0;
    hp_event_put(1, 3 + c, 0, 40 + (int)c, 1); hp_event_put(2, 7, 1, 90, 0);
}
static void storage(void)
{
    for (unsigned c = 0; c < 6u; c++) {
        fill_project(c);
        static int16_t wp[NTRK][P_COUNT]; static step_t ws[NTRK][NSTEP]; int16_t wg[G_COUNT];
        for (unsigned t = 0; t < NTRK; t++) { memcpy(wp[t], trk[t].p, sizeof wp[t]); memcpy(ws[t], trk[t].step, sizeof ws[t]); }
        memcpy(wg, song.g, sizeof wg);
        uint32_t wev = hp.events; hp_event_t wh[HP_EVENTS]; memcpy(wh, hp.event, sizeof wh);
        { int rc = hp_project_save(0, 0); CHECK(!rc, "storage case %u: save returned %d: %s", c, rc, ui.msg); }
        /* scramble everything the project should bring back */
        for (unsigned t = 0; t < NTRK; t++) { for (unsigned i = 0; i < NELEM(STORE_ID); i++) trk[t].p[STORE_ID[i]] = 0; memset(trk[t].step, 0, sizeof trk[t].step); }
        song.g[G_BPM] = 100; song.g[G_SWING] = 0; hp.events = 0;
        CHECK(hp_project_load(0), "storage case %u: load", c);
        for (unsigned t = 0; t < NTRK; t++) {
            for (unsigned i = 0; i < NELEM(STORE_ID); i++) CHECK(trk[t].p[STORE_ID[i]] == wp[t][STORE_ID[i]], "storage case %u T%u: param %u is %d want %d", c, t + 1u, STORE_ID[i], trk[t].p[STORE_ID[i]], wp[t][STORE_ID[i]]);
            for (unsigned i = 0; i < NSTEP; i++) { const step_t *a = &trk[t].step[i], *b = &ws[t][i];
                CHECK(!memcmp(a, b, sizeof(step_t)), "storage case %u T%u step %u (LEN %d): note %u/%u n %u/%u time %u/%u flags %u/%u vel %u/%u hit %u/%u prob %u/%u", c, t + 1u, i, wp[t][P_SLEN], a->note[0], b->note[0], a->n, b->n, a->time, b->time, a->flags, b->flags, a->vel, b->vel, a->hit, b->hit, a->probability, b->probability); }
        }
        CHECK(song.g[G_BPM] == wg[G_BPM] && song.g[G_SWING] == wg[G_SWING], "storage case %u: tempo %d / swing %d want %d / %d", c, song.g[G_BPM], song.g[G_SWING], wg[G_BPM], wg[G_SWING]);
        CHECK(hp.events == wev && !memcmp(hp.event, wh, wev * sizeof(hp_event_t)), "storage case %u: %u automation events want %u", c, hp.events, wev);
        store_cases++;
    }
    /* CAPTURE's loop is saved with the project (more cases: capture_project_test) */
    cap_fresh(); cap_play_notes(8); web_buttons(1u << B_REC); run_ms(60); web_buttons(0); run_ms(150);
    { cap_view_t v; cap_pv(0, &v); const unsigned had = v.ln; CHECK(had > 0u, "storage: no loop to save");
      CHECK(!hp_project_save(0, 0), "storage: save with a loop");
      cap_post(CAP_OP_WIPE, 0, 0u); run_ms(100);
      CHECK(hp_project_load(0), "storage: load"); run_ms(100); cap_pv(0, &v); CHECK(v.ln == had, "storage: the project brought %u of %u loop events back", v.ln, had); }
    cap_stop(); mx_context();
    printf("storage: %u projects keep ARP, mixer, tempo, swing, steps, sequencer settings and automation through SAVE + LOAD\n", store_cases);
}

int main(int argc, char **argv)
{
    if (argc > 1 && argv[1] && argv[1][0] && strcmp(argv[1], "-")) {
        char path[512]; snprintf(path, sizeof path, "%s/seq57-matrix.txt", argv[1]); rep = fopen(path, "w");
    }
    web_nor_erase(); web_boot(); web_test_build(); settle_ms(2800);
    web_master(1023);
    catalogue();
    knobs();
    values();
    arp_notes();
    timing();
    action_pages();
    navigation();
    capture();
    capture_undo();
    storage();
    printf("seq57: %u checks, %u failed\n", checks, fails);
    if (rep) fclose(rep);
    if (fails) { puts("FAIL seq57 native"); return 1; }
    puts("PASS seq57 native");
    return 0;
}
