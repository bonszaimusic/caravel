/* SPDX-License-Identifier: GPL-3.0-only */
/* #55 UI-P09 SEL / HARM: KEY, CHORD, EXT, HARMONY on the real 240x240 Web firmware in the production profile (matrix fixture).
 * The rule under test is key ownership: a track with its own key (role NOTES, a local CHORD) owns ROOT / SCALE / QUANT; a track
 * that plays from the HARMONY bus, a chord from it, or EXT has none, its ROOT and SCALE knobs set the global HARMONY key and its
 * stored ROOT / SCALE / QUANT stay untouched.
 *   catalogue  every HARM page of PLAY (the HARM area's groups) and BUILD (family SCL) is typed and drawn, in every role.
 *   knobs      the real encoders, one detent on each slot, on each track as the selected one, in four roles: only the selected track
 *              moves (never another), at most one parameter, shared roles: hidden key bytes unchanged and the global key moves
 *              instead; local roles: the global key does not move; no note starts; turning back restores a track parameter.
 *   navigation the area, family and page keys never write a parameter, never write the flash and never start a note, in every role.
 *   storage    a project keeps the roles, every track's ROOT / SCALE / QUANT / CHRD / VOIC / LATCH and the HARMONY key. */
#include "matrix_fixture.h"

static void tap(uint32_t bit) { web_buttons(1u << bit); ui_input(); web_buttons(0); ui_input(); }
static void run_ms(unsigned ms) { while (ms > 23u) { web_render(1024); ui_input(); ms -= 23u; } }
static void settle_ms(unsigned ms) { while (ms > 23u) { web_render(1024); ms -= 23u; } web_render(1024); }
static void redraw(int play) { ui.force = 1; if (play) uxl_draw_play(); else ui_draw(); lcd_sync(); }
static unsigned voices_on(void)
{
    unsigned n = 0;
    for (unsigned i = 0; i < NTRK; i++) { for (unsigned v = 0; v < NVOICE; v++) n += trk[i].v[v].gate != 0 || trk[i].v[v].active != 0; n += trk[i].nheld + trk[i].arp_gate; }
    return n;
}
static const char *const ROLE_NAME[4] = {"NOTES", "FOLLOW", "CHORD", "EXT"};
static const uint8_t ROLE_ID[4] = {HROLE_NOTES, HROLE_FOLLOW, HROLE_CHORD, HROLE_EXT};

typedef struct { int16_t t[NTRK][P_COUNT]; int16_t g[G_COUNT]; uint8_t km, kr, ks; } world_t;
static void world_take(world_t *w)
{
    for (unsigned i = 0; i < NTRK; i++) memcpy(w->t[i], trk[i].p, sizeof w->t[i]);
    memcpy(w->g, song.g, sizeof w->g);
    w->km = harmony_key_mode; w->kr = harmony_key_root; w->ks = harmony_key_scale;
}

static int world_eq(const world_t *a, const world_t *b)   /* field by field: the struct has padding */
{
    return !memcmp(a->t, b->t, sizeof a->t) && !memcmp(a->g, b->g, sizeof a->g) && a->km == b->km && a->kr == b->kr && a->ks == b->ks;
}

/* every track in the given role (the selected one is the subject; the others carry distinct stored keys to catch a stray write) */
static void set_up(unsigned sel, unsigned role)
{
    mx_context(); seq_stop(); song.sel = (uint8_t)sel;
    for (unsigned t = 0; t < NTRK; t++) {
        link_src[t] = 0;                         /* KEY FROM off: a link copies keys between tracks and would hide a stray write */
        harm_choose_role(&trk[t], t == sel ? ROLE_ID[role] : HROLE_NOTES);
        trk[t].p[P_ROOT] = (int16_t)(1u + t); trk[t].p[P_SCALE] = (int16_t)(2u + t); trk[t].p[P_QUANT] = (int16_t)(t & 1u);
        trk[t].nheld = 0; trk[t].arp_gate = 0; trk[t].latched = 0;
        for (unsigned v = 0; v < NVOICE; v++) trk[t].v[v].gate = trk[t].v[v].active = 0;
    }
    harmony_key_mode = 1; harmony_key_root = 9; harmony_key_scale = 7;
}

/* ------------------------------------------------------------ 1+2: catalogue and knobs ------------------------------------------ */
static unsigned cat_pages, knob_turns, moved_turns, global_moves;
static uint32_t seen_local;                                   /* bit: which of ROOT SCALE QUANT CHRD VOIC LATCH a local-key track's knob moved */
static const uint16_t SEEN_ID[6] = {P_ROOT, P_SCALE, P_QUANT, P_CHRD, P_VOIC, P_LATCH};
static void one_turn(int play, unsigned sel, unsigned role, unsigned k, const char *where, int global_page)
{
    world_t w; world_take(&w);
    const int shared = !harm_has_key(&trk[sel]);
    ui.hot_t = uxl.hot_t = 0; redraw(play);
    web_enc(EN_K1 + k, 1); ui_input();
    unsigned dtrk = 0; int sel_id = -1;
    for (unsigned t = 0; t < NTRK; t++)
        for (unsigned i = 0; i < P_COUNT; i++)
            if (trk[t].p[i] != w.t[t][i]) {
                CHECK(t == sel, "%s %s T%u K%u: T%u param %u moved", where, ROLE_NAME[role], sel + 1u, k + 1u, t + 1u, i);
                dtrk++; sel_id = (int)i;
            }
    unsigned dg = 0; for (unsigned i = 0; i < G_COUNT; i++) dg += song.g[i] != w.g[i];
    int key_moved = harmony_key_mode != w.km || harmony_key_root != w.kr || harmony_key_scale != w.ks;
    CHECK(dtrk <= 1u, "%s %s T%u K%u: %u track parameters moved", where, ROLE_NAME[role], sel + 1u, k + 1u, dtrk);
    CHECK(voices_on() == 0u, "%s %s T%u K%u: a note started", where, ROLE_NAME[role], sel + 1u, k + 1u);
    if (shared && !global_page) {
        CHECK(trk[sel].p[P_ROOT] == w.t[sel][P_ROOT] && trk[sel].p[P_SCALE] == w.t[sel][P_SCALE] && trk[sel].p[P_QUANT] == w.t[sel][P_QUANT],
              "%s %s T%u K%u: a shared-key track's stored key moved", where, ROLE_NAME[role], sel + 1u, k + 1u);
    }
    if (!shared && !global_page)
        CHECK(!key_moved, "%s %s T%u K%u: the HARMONY key moved for a track with its own key", where, ROLE_NAME[role], sel + 1u, k + 1u);
    if (dtrk || key_moved || dg) moved_turns++;
    if (dtrk == 1u && !shared) for (unsigned i = 0; i < 6u; i++) if ((int)SEEN_ID[i] == sel_id) seen_local |= 1u << i;
    if (key_moved && shared) global_moves++;
    knob_turns++;
    /* turning back restores a track parameter */
    if (dtrk == 1u && !key_moved && !dg) {
        web_enc(EN_K1 + k, -1); ui_input();
        CHECK(trk[sel].p[sel_id] == w.t[sel][sel_id], "%s %s T%u K%u: turning back did not restore param %d", where, ROLE_NAME[role], sel + 1u, k + 1u, sel_id);
    }
    ui.hot_t = uxl.hot_t = 0;
}
static void catalogue_and_knobs(void)
{
    char where[96];
    unsigned play_groups = 0, build_pages = 0;
    for (unsigned role = 0; role < 4u; role++) for (unsigned sel = 0; sel < NTRK; sel++) {
        /* PLAY: every group of the HARM area */
        set_up(sel, role); uxl.play = 1; uxl.area = UXL_HARM;
        uint32_t ng = uxl_view_ng(UXL_HARM);
        CHECK(ng >= 1u, "PLAY HARM has no group");
        for (uint32_t pos = 0; pos < ng; pos++) {
            set_up(sel, role); uxl.play = 1; uxl.area = UXL_HARM; uxl_group_set(UXL_HARM, uxl_view_at(UXL_HARM, pos));
            redraw(1); cat_pages++; play_groups += role == 0u && sel == 0u;
            const uint32_t grp = uxl_view_at(UXL_HARM, pos);
            const int global_page = grp >= UXL_EXTRA_HARM + 4u;            /* the HARMONY progression pages: the global key is theirs for every role */
            for (unsigned k = 0; k < 4u; k++) { snprintf(where, sizeof where, "PLAY HARM g%u", (unsigned)grp); set_up(sel, role); uxl.play = 1; uxl.area = UXL_HARM; uxl_group_set(UXL_HARM, grp); one_turn(1, sel, role, k, where, global_page); }
        }
        /* BUILD: every visible page of the family */
        for (unsigned i = 0; i < NPAGES; i++) {
            if (PAGES[i].fam != FAM_SCL) continue;
            set_up(sel, role); uxl.play = 0; ui.home = 0; ui.page = (uint8_t)i; ui.fam_last[FAM_SCL] = (uint8_t)i;
            if (!page_visible(i)) continue;
            redraw(0); cat_pages++; build_pages += role == 0u && sel == 0u;
            for (unsigned k = 0; k < 4u; k++) {
                snprintf(where, sizeof where, "BUILD %s", PAGES[i].title);
                set_up(sel, role); uxl.play = 0; ui.home = 0; ui.page = (uint8_t)i; ui.fam_last[FAM_SCL] = (uint8_t)i;
                one_turn(0, sel, role, k, where, PAGES[i].graph == GR_HARMONY || PAGES[i].graph == GR_LINK);
            }
        }
    }
    CHECK(play_groups >= 1u && build_pages >= 3u, "inventory: %u PLAY groups, %u BUILD pages", play_groups, build_pages);
    CHECK(seen_local == 0x3fu, "a local-key track's knobs reached only %02x of ROOT SCALE QUANT CHORD VOICES LATCH", seen_local);
    CHECK(moved_turns >= 8u && global_moves >= 2u, "the knobs moved only %u times, the global key %u times", moved_turns, global_moves);
    printf("catalogue + knobs: %u page views (HARM area %u groups, family SCL %u pages) in 4 roles x 4 tracks, %u knob turns (%u moved something, %u moved the global key of a shared-key track)\n",
           cat_pages, play_groups, build_pages, knob_turns, moved_turns, global_moves);
}

/* the two named cases of the rule, each on its own: where ROOT / SCALE of the HARM area land */
static void ownership_named(void)
{
    unsigned found_local = 0, found_shared = 0;
    for (unsigned role = 0; role < 4u; role++) {
        set_up(1, role); uxl.play = 1; uxl.area = UXL_HARM;
        const int shared = !harm_has_key(&trk[1]);
        uint32_t ng = uxl_view_ng(UXL_HARM);
        for (uint32_t pos = 0; pos < ng; pos++) for (unsigned k = 0; k < 4u; k++) {
            set_up(1, role); uxl.play = 1; uxl.area = UXL_HARM; uxl_group_set(UXL_HARM, uxl_view_at(UXL_HARM, pos));
            world_t w; world_take(&w);
            web_enc(EN_K1 + k, 1); ui_input();
            if (shared) {
                if (harmony_key_root != w.kr || harmony_key_scale != w.ks) { found_shared++; CHECK(harmony_key_mode == 1u, "a key edit left the HARMONY key coupled (mode %u)", harmony_key_mode); }
            } else if (trk[1].p[P_ROOT] != w.t[1][P_ROOT] || trk[1].p[P_SCALE] != w.t[1][P_SCALE]) {
                found_local++;
            }
        }
    }
    CHECK(found_local >= 2u, "a local-key track's ROOT / SCALE are not on PLAY HARM (%u)", found_local);
    CHECK(found_shared >= 2u, "a shared-key track's ROOT / SCALE do not set the HARMONY key (%u)", found_shared);
    printf("ownership: local roles edit their own ROOT / SCALE (%u slots), shared roles set the HARMONY key (%u slots) and leave the stored key\n", found_local, found_shared);
}

/* ------------------------------------------------------------ 3: navigation: no write, no note -------------------------------- */
static void navigation(void)
{
    static const uint8_t BTN[] = {B_SCL, B_FX, B_ENV, B_LFO, B_EDIT, B_GLO, B_ARP, B_SEQ};
    unsigned taps = 0;
    layer_seen = 0xffu;
    for (unsigned role = 0; role < 4u; role++) for (unsigned mode = 0; mode < 2u; mode++) {
        set_up(1, role); uxl.play = (uint8_t)(mode == 0u); uxl.area = UXL_HARM;
        settings_save(); run_ms(100);               /* what earlier cases left in RAM is written first: a later write is then a real one */
        world_t w; world_take(&w);
        pls_t ps = play_sets; uint32_t writes = web_flash_writes;
        for (unsigned round = 0; round < 3u; round++) for (unsigned b = 0; b < NELEM(BTN); b++) for (unsigned rep = 0; rep < 5u; rep++) {
            { uint32_t wb = web_flash_writes; tap(BTN[b]); if (getenv("H55DBG") && web_flash_writes != wb) printf("  %s %s btn %u rep %u round %u: +%u\n", ROLE_NAME[role], mode ? "BUILD" : "PLAY", BTN[b], rep, round, (unsigned)(web_flash_writes - wb)); }
            redraw(uxl.play); taps++;
            CHECK(voices_on() == 0u, "navigation %s %s: button %u tap %u started a note", ROLE_NAME[role], mode ? "BUILD" : "PLAY", BTN[b], rep);
        }
        settings_poll(); run_ms(300);
        world_t w2; world_take(&w2);
        CHECK(world_eq(&w, &w2), "navigation %s %s: a parameter or the key moved", ROLE_NAME[role], mode ? "BUILD" : "PLAY");
        CHECK(web_flash_writes == writes, "navigation %s %s: %u flash writes", ROLE_NAME[role], mode ? "BUILD" : "PLAY", (unsigned)(web_flash_writes - writes));
        CHECK(!memcmp(&ps, &play_sets, sizeof ps), "navigation: the sets moved");
    }
    mx_context();
    printf("navigation: %u taps and draws in 4 roles, PLAY and BUILD: no parameter, key or flash write, no note\n", taps);
}

/* ------------------------------------------------------------ 4: storage ------------------------------------------------------- */
static void storage(void)
{
    static const uint16_t IDS[] = {P_ROOT, P_SCALE, P_QUANT, P_CHRD, P_VOIC, P_LATCH, P_CSRC};
    unsigned cases = 0;
    for (unsigned c = 0; c < 4u; c++) {
        set_up(c, c); uxl.play = 1;
        for (unsigned t = 0; t < NTRK; t++) for (unsigned i = 0; i < NELEM(IDS); i++) {
            if (IDS[i] == P_CSRC || IDS[i] == P_CHRD) continue;       /* set by the role */
            const param_desc_t *d = track_desc(&trk[t], IDS[i]);
            trk[t].p[IDS[i]] = (int16_t)(d->min + ((d->max - d->min) * (int)((i * 3u + t + c) % 8u + 1u)) / 10);
        }
        harmony_key_mode = 1; harmony_key_root = (uint8_t)(3u + c); harmony_key_scale = (uint8_t)(5u + c);
        static int16_t want[NTRK][P_COUNT]; uint8_t wf[NTRK], wr[NTRK];
        for (unsigned t = 0; t < NTRK; t++) { memcpy(want[t], trk[t].p, sizeof want[t]); wf[t] = harmony_follow[t]; wr[t] = (uint8_t)harm_role(&trk[t]); }
        uint8_t wm = harmony_key_mode, wk = harmony_key_root, ws = harmony_key_scale;
        { int rc = hp_project_save(0, 0); CHECK(!rc, "storage case %u: save returned %d: %s", c, rc, ui.msg); }
        for (unsigned t = 0; t < NTRK; t++) { for (unsigned i = 0; i < NELEM(IDS); i++) trk[t].p[IDS[i]] = 0; harmony_follow[t] = 0; }
        harmony_key_mode = 0; harmony_key_root = 0; harmony_key_scale = 0;
        CHECK(hp_project_load(0), "storage case %u: load", c);
        for (unsigned t = 0; t < NTRK; t++) {
            for (unsigned i = 0; i < NELEM(IDS); i++) CHECK(trk[t].p[IDS[i]] == want[t][IDS[i]], "storage case %u T%u: param %u is %d want %d", c, t + 1u, IDS[i], trk[t].p[IDS[i]], want[t][IDS[i]]);
            CHECK(harmony_follow[t] == wf[t] && harm_role(&trk[t]) == wr[t], "storage case %u T%u: the role changed (%u want %u)", c, t + 1u, harm_role(&trk[t]), wr[t]);
        }
        CHECK(harmony_key_mode == wm && harmony_key_root == wk && harmony_key_scale == ws, "storage case %u: HARMONY key %u/%u/%u want %u/%u/%u", c, harmony_key_mode, harmony_key_root, harmony_key_scale, wm, wk, ws);
        cases++;
    }
    mx_context();
    printf("storage: %u projects keep every track's role, ROOT / SCALE / QUANT / CHORD / VOICES / LATCH and the HARMONY key through SAVE + LOAD\n", cases);
}

int main(void)
{
    web_nor_erase(); web_boot(); web_test_build(); settle_ms(2800);
    web_master(1023);
    catalogue_and_knobs();
    ownership_named();
    navigation();
    storage();
    printf("%u checks, %u failed: %s\n", checks, fails, fails ? "FAIL" : "PASS");
    return fails != 0;
}
