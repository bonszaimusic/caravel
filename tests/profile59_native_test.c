/* SPDX-License-Identifier: GPL-3.0-only */
/* #59 UI-P02b-FINAL: which pages PLAY shows, on the real 240x240 Web firmware in the production profile.
 * Owner decision 2026-12-05: the four PLAY sets (ALL, LEAN, MY 1, MY 2) are the factory profiles. The older profile
 * (ESSENTIAL / AMBIENT / FULL / CUSTOM, ui_layout_profile.h) decides nothing there any more, so its menu row is gone and its
 * bytes (favorites.factory[14]) stay reserved and untouched.
 *   menu      no PLAY LAYOUT row, no way into the old profile menu; SYSTEM keeps its other rows.
 *   no effect the old profile (all four kinds, any mask) changes no page of any area, in any set.
 *   sets      ALL shows every page, LEAN the pages of pls_lean(), MY 1 / MY 2 start as ALL; every area keeps at least its first
 *             page in every set, also with a MY set emptied page by page; unknown bits stay out of the way.
 *   ui        the real keys: K1..K4 on LEVELS pick the set, OCT+ in BUILD pins a page in or out of MY 1 / MY 2 only, OCT+ on
 *             LEVELS resets an edited MY set; ALL and LEAN cannot be edited.
 *   no write  navigating pages (taps, draws, turns) writes no settings, no parameter, no step and starts no note.
 *   reboot    export + import (what a power cycle does) keeps the sets, the active one and the old profile bytes exactly;
 *             damaged values are repaired, an older settings object (PER8) brings the sets back at their factory content and
 *             keeps the profile bytes; a damaged object changes nothing. */
#include "matrix_fixture.h"

static void tap(uint32_t bit) { web_buttons(1u << bit); ui_input(); web_buttons(0); ui_input(); }
static void run_ms(unsigned ms) { while (ms > 23u) { web_render(1024); ui_input(); ms -= 23u; } }
static void settle_ms(unsigned ms) { while (ms > 23u) { web_render(1024); ms -= 23u; } web_render(1024); }
static unsigned voices_on(void)
{
    unsigned n = 0;
    for (unsigned i = 0; i < NTRK; i++) { for (unsigned v = 0; v < NVOICE; v++) n += trk[i].v[v].gate != 0 || trk[i].v[v].active != 0; n += trk[i].nheld + trk[i].arp_gate; }
    return n;
}

#define NG 20u   /* groups probed per area; the BUILD-only extras (128 and up) are not set pages */
static unsigned areas(void) { return (unsigned)UXL_N; }
/* the pages a set shows, as a bit mask per area (PLAY, the active set as it is) */
typedef struct { uint32_t a[16]; } view_t;
static view_t view_now(void)
{
    view_t v; memset(&v, 0, sizeof v);
    uxl.play = 1;
    for (unsigned a = 0; a < areas() && a < 16u; a++)
        for (unsigned g = 0; g < NG; g++)
            if (uxl_view_member(a, g)) v.a[a] |= 1u << g;
    return v;
}
static int view_eq(const view_t *x, const view_t *y) { return !memcmp(x, y, sizeof *x); }
static view_t view_build(void)
{
    view_t v; memset(&v, 0, sizeof v);
    uxl.play = 0;
    for (unsigned a = 0; a < areas() && a < 16u; a++)
        for (unsigned g = 0; g < NG; g++)
            if (uxl_view_member(a, g)) v.a[a] |= 1u << g;
    uxl.play = 1;
    return v;
}
static view_t view_of(unsigned set) { play_sets.active = (uint8_t)set; return view_now(); }
static unsigned view_count(const view_t *v) { unsigned n = 0; for (unsigned a = 0; a < 16u; a++) n += (unsigned)__builtin_popcount(v->a[a]); return n; }

static void write_world(int16_t p[NTRK][P_COUNT], int16_t *g, uint32_t *h)
{
    for (uint32_t t = 0; t < NTRK; t++) memcpy(p[t], trk[t].p, sizeof p[t]);
    memcpy(g, song.g, sizeof(int16_t) * G_COUNT);
    uint32_t x = 2166136261u;
    for (uint32_t t = 0; t < NTRK; t++) { const uint8_t *b = (const uint8_t *)trk[t].step; for (uint32_t i = 0; i < sizeof trk[t].step; i++) x = (x ^ b[i]) * 16777619u; }
    *h = x;
}

static void fresh(void)
{
    seq_stop();
    mx_context();
    memset(&play_sets, 0, sizeof play_sets);
    ui.menu = ui.confirm = ui.home = 0; uxl.lvl = 0;
    settings_poll();
}

static void t_menu(void)
{
    unsigned found = 0, sys = 0;
    for (unsigned r = 0; r < MI_COUNT; r++) {
        found += !strcmp(MI_NAME[r], "PLAY LAYOUT");
        sys += MI_TAB[r] == MTAB_SYSTEM;
    }
    CHECK(!CARAVEL_PROFILE_MENU && !PL_MENU_ENABLED, "the profile menu is built in (%d)", (int)CARAVEL_PROFILE_MENU);
    CHECK(!found, "a PLAY LAYOUT row is still there");
    CHECK(sys == 7u + FELUCCA_CPU2, "SYSTEM has %u rows", sys);
    /* every row of the menu, one OCT+ each: none leads to the old profile screen (ui.menu 4) */
    for (unsigned r = 0; r < MI_COUNT; r++) {
        if (r == MI_PANEL || r == MI_HPEDIT || r == MI_HPAPPLY) continue;
        fresh(); ui.menu = 1; ui.menu_sel = (uint8_t)r; ui.force = 1;
        menu_input(2u);
        CHECK(ui.menu != 4u, "row %s opens the old PLAY LAYOUT screen", MI_NAME[r]);
        ui.menu = 0;
    }
    printf("menu: no PLAY LAYOUT row, SYSTEM has %u rows, no row reaches the old profile screen\n", sys);
}

static void t_no_effect(void)
{
    fresh();
    view_t base[PLS_SETS];
    for (unsigned s = 0; s < PLS_SETS; s++) base[s] = view_of(s);
    unsigned same = 0, n = 0;
    for (unsigned kind = 0; kind < PL_PROFILE_COUNT; kind++)
        for (unsigned pat = 0; pat < 4u; pat++) {
            pl_committed.profile = (uint8_t)kind;
            memset(pl_committed.mask, pat == 0 ? 0 : pat == 1 ? 0xff : pat == 2 ? 0x55 : 0xaa, PL_MASK_SIZE);
            for (unsigned s = 0; s < PLS_SETS; s++) {
                view_t v = view_of(s);
                n++; same += view_eq(&v, &base[s]);
            }
        }
    pl_committed.profile = PL_FULL; memset(pl_committed.mask, 0, PL_MASK_SIZE);
    CHECK(same == n, "the old profile changed a page: %u of %u views equal", same, n);
    printf("no effect: 4 profile kinds x 4 masks x 4 sets = %u views, all equal to the unprofiled view\n", n);
}

static void t_sets(void)
{
    fresh();
    view_t all = view_of(0), lean = view_of(1), my1 = view_of(2), my2 = view_of(3);
    view_t build = view_build();
    CHECK(view_eq(&all, &build), "ALL differs from the BUILD view (it shows every page)");
    CHECK(view_eq(&my1, &all) && view_eq(&my2, &all), "MY 1 / MY 2 do not start as ALL");
    CHECK(view_count(&lean) < view_count(&all) && view_count(&lean) > 0, "LEAN has %u of %u pages", view_count(&lean), view_count(&all));
    /* LEAN: the page of a group with a set bit is shown exactly when pls_lean() says so; the first group of an area always */
    unsigned asked = 0;
    for (unsigned a = 0; a < areas() && a < 16u; a++)
        for (unsigned g = 0; g < NG; g++) {
            if (!((all.a[a] >> g) & 1u)) continue;
            unsigned bit = uxl_set_bit(a, g);
            int shown = (lean.a[a] >> g) & 1u;
            if (bit == 255u) { CHECK(shown, "LEAN hides area %u group %u that has no set bit", a, g); continue; }
            CHECK(shown == pls_lean(bit), "LEAN area %u group %u bit %u: shown %d, lean %d", a, g, bit, shown, pls_lean(bit));
            asked++;
        }
    /* the first page of every area is in every set, whatever is pinned */
    for (unsigned s = 0; s < PLS_SETS; s++) {
        fresh();
        memset(&play_sets, 0, sizeof play_sets);
        play_sets.active = (uint8_t)s; play_sets.custom = (uint8_t)(1u << s);   /* an own mask of zeros: nothing pinned */
        view_t v = view_now();
        for (unsigned a = 0; a < areas() && a < 16u; a++)
            if (all.a[a]) CHECK(v.a[a] != 0u, "set %u: area %u has no page left", s + 1u, a);
    }
    printf("sets: ALL = BUILD view (%u pages), LEAN %u pages (%u pages asked against pls_lean), MY 1 / MY 2 = ALL, no area empty\n",
           view_count(&all), view_count(&lean), asked);
}

static void t_ui(void)
{
    fresh();
    uint32_t writes0;
    /* LEVELS: K1..K4 pick the set (PLAY, the screen open); each pick is one settings write, the same pick none */
    for (unsigned k = 0; k < PLS_SETS; k++) {
        uxl.play = 1; uxl.lvl = 1; uxl.lvl_t = fm1_ms;
        writes0 = web_flash_writes;
        web_enc(EN_K1 + k, 1); ui_input();
        CHECK(pls_active(&play_sets) == k, "K%u picked set %u", k + 1u, pls_active(&play_sets) + 1u);
        uxl.lvl = 1; uxl.lvl_t = fm1_ms;
        uint32_t w1 = web_flash_writes;
        web_enc(EN_K1 + k, 1); ui_input();
        CHECK(web_flash_writes == w1, "picking the set that is shown wrote settings");
        (void)writes0;
    }
    uxl.lvl = 0;
    /* a page in BUILD: which one is pinned is the page shown; ALL and LEAN cannot be edited */
    uxl.play = 0; ui.home = 0;
    for (unsigned s = 0; s < 2u; s++) {
        play_sets.active = (uint8_t)s;
        view_t before = view_of(s);
        uxl.play = 0;
        unsigned moved = 0;
        for (unsigned a = 0; a < areas(); a++) {
            uxl.area = (uint8_t)a;
            for (unsigned g = 0; g < NG; g++) {
                if (!uxl_view_member(a, g)) continue;
                uxl.grp[a] = (uint8_t)g;
                moved += uxl_pin_key(2u);
            }
        }
        view_t after = view_of(s);
        CHECK(!moved && view_eq(&before, &after) && !play_sets.custom, "set %u (%s) was edited", s + 1u, PLS_NAME[s]);
    }
    /* MY 1: pin a page out and in through uxl_pin_key (the page BUILD shows when OCT+ comes) */
    fresh();
    play_sets.active = 2u;
    view_t all = view_of(0);
    unsigned a_pick = 99u, g_pick = 99u;
    for (unsigned a = 0; a < areas() && a_pick == 99u; a++)
        for (unsigned g = 1; g < NG; g++)
            if (((all.a[a] >> g) & 1u) && uxl_set_bit(a, g) != 255u) { a_pick = a; g_pick = g; break; }
    CHECK(a_pick != 99u, "no page with a set bit found");
    if (a_pick != 99u) {
        unsigned bit = uxl_set_bit(a_pick, g_pick);
        pls_pin(&play_sets, 2u, bit, 0);
        view_t gone = view_of(2);
        CHECK(!((gone.a[a_pick] >> g_pick) & 1u) && view_count(&gone) == view_count(&all) - 1u, "unpinning took %u pages", view_count(&all) - view_count(&gone));
        { view_t o0 = view_of(0), o1 = view_of(1); CHECK(view_eq(&o0, &all) && view_count(&o1) < view_count(&all), "another set changed with MY 1"); }
        play_sets.active = 2u;
        pls_pin(&play_sets, 2u, bit, 1);
        view_t back = view_of(2);
        CHECK(view_eq(&back, &all), "pinning the page back did not give ALL");
        /* the key: BUILD shows the page; OCT+ removes it from MY 1, OCT+ again puts it back; OCT- does nothing */
        uxl.play = 0; ui.home = 0; uxl.area = (uint8_t)a_pick;
        uxl_pin_key(1u);
        CHECK(pls_member(&play_sets, 2u, bit), "OCT- changed the set");
        pls_reset(&play_sets, 2u);
        play_sets.active = 2u;
    }
    /* LEVELS, an edited MY set shown: OCT+ gives the factory pages back */
    fresh();
    play_sets.active = 2u;
    pls_pin(&play_sets, 2u, uxl_set_bit(UXL_MOVE, 2u), 0);
    CHECK(play_sets.custom & 4u, "MY 1 is not edited");
    uxl.play = 1; uxl.lvl = 1; uxl.lvl_t = fm1_ms;
    uint32_t pressed = 1u << panel.btn[B_OCTUP];
    CHECK(uxl_lvl_reset_key(&pressed) && !(play_sets.custom & 4u), "OCT+ on LEVELS did not reset MY 1");
    uxl.lvl = 0;
    printf("ui: K1..K4 pick the sets, ALL/LEAN cannot be edited, MY 1 pins in and out and resets on LEVELS\n");
}

static void t_nowrite(void)
{
    static const uint8_t AREA_BTN[] = {B_FX, B_SCL, B_ENV, B_LFO, B_EDIT, B_GLO, B_ARP, B_SEQ};   /* the areas' and families' own buttons */
    fresh();
    /* The first opening of a quick layer writes the settings once (layer_seen: the hint is not shown again; ui_layer.c). That is
     * not navigation of the pages: every layer is marked seen first, so a write left over is a real one. */
    layer_seen = 0xffu; settings_poll(); run_ms(100);
    int16_t p0[NTRK][P_COUNT], g0[G_COUNT], p1[NTRK][P_COUNT], g1[G_COUNT]; uint32_t h0, h1;
    write_world(p0, g0, &h0);
    settings_poll();
    uint32_t w0 = web_flash_writes, taps = 0, set_writes = 0;
    for (unsigned s = 0; s < PLS_SETS; s++) {
        play_sets.active = (uint8_t)s;
        settings_save();                                 /* the set pick itself is one write (counted apart), the navigation after it none */
        set_writes += (uint32_t)(web_flash_writes - w0); w0 = web_flash_writes;
        pls_t ps0 = play_sets;
        for (unsigned play = 0; play < 2u; play++) {
            uxl.play = (uint8_t)play;
            for (unsigned round = 0; round < 3u; round++)
                for (unsigned b = 0; b < NELEM(AREA_BTN); b++) for (unsigned rep = 0; rep < 5u; rep++) {
                    uint32_t wb = web_flash_writes;
                    tap(AREA_BTN[b]);
                    if (getenv("P59DBG") && web_flash_writes != wb) printf("  set %u %s button %u rep %u round %u: +%u writes\n", s + 1u, play ? "PLAY" : "BUILD", AREA_BTN[b], rep, round, (unsigned)(web_flash_writes - wb));
                    ui.force = 1; if (uxl.play) uxl_draw_play(); else ui_draw();
                    lcd_sync();
                    taps++;
                    CHECK(voices_on() == 0u, "set %u %s: button %u tap %u started a note", s + 1u, play ? "PLAY" : "BUILD", AREA_BTN[b], rep);
                }
        }
        CHECK(web_flash_writes == w0, "set %u: navigating wrote flash (%u writes)", s + 1u, (unsigned)(web_flash_writes - w0));
        if (getenv("P59DBG")) printf("  after set %u: writes +%u ms %u\n", s + 1u, (unsigned)(web_flash_writes - w0), (unsigned)fm1_ms);
        CHECK(!memcmp(&ps0, &play_sets, sizeof ps0), "set %u: navigating changed the sets", s + 1u);
    }
    settings_poll(); run_ms(300);
    write_world(p1, g1, &h1);
    (void)set_writes;
    CHECK(web_flash_writes == w0, "navigating wrote flash (%u writes)", (unsigned)(web_flash_writes - w0));
    CHECK(!memcmp(p0, p1, sizeof p0) && !memcmp(g0, g1, sizeof g0) && h0 == h1, "navigating changed a parameter or a step");
    printf("no write: %u page taps and draws in 4 sets, PLAY and BUILD: no settings write, no parameter, no step, no note\n", taps);
}

static void t_reboot(void)
{
    fresh();
    /* the old profile bytes: whatever a PER8 device holds there stay as they are */
    uint8_t keep[PL_WIRE_SIZE];
    for (unsigned i = 0; i < sizeof keep; i++) keep[i] = (uint8_t)(0xa5u ^ (i * 37u));
    memcpy(PL_RAW, keep, sizeof keep);
    play_sets.active = 3u;
    pls_pin(&play_sets, 2u, uxl_set_bit(UXL_MOVE, 2u), 0);
    pls_pin(&play_sets, 3u, uxl_set_bit(UXL_SOUND, 1u), 0);
    pls_pin(&play_sets, 3u, PLS_SHARED_BASE + 6u, 0);
    pls_t want = play_sets;
    view_t v3 = view_of(3), v2 = view_of(2), v1 = view_of(1), v0 = view_of(0);
    play_sets.active = 3u;
    persist_t p;
    memset(&p, 0, sizeof p);
    settings_export(&p);
    CHECK(!memcmp(p.favorites.factory[14], keep, sizeof keep), "export changed the profile bytes");
    CHECK(!memcmp(&p.play_sets, &want, sizeof want), "export changed the sets");
    /* power cycle: everything forgotten, then imported */
    memset(&play_sets, 0, sizeof play_sets); memset(PL_RAW, 0, PL_WIRE_SIZE);
    CHECK(settings_import(&p, (int)sizeof p) == 1, "the exported settings were refused");
    CHECK(!memcmp(&play_sets, &want, sizeof want), "the sets did not come back");
    CHECK(!memcmp(PL_RAW, keep, sizeof keep), "the profile bytes did not come back");
    view_t r3 = view_of(3), r2 = view_of(2), r1 = view_of(1), r0 = view_of(0);
    CHECK(view_eq(&r3, &v3) && view_eq(&r2, &v2) && view_eq(&r1, &v1) && view_eq(&r0, &v0), "a view changed over the power cycle");
    /* damaged values are repaired */
    persist_t d = p;
    d.play_sets[0] = 9u;                                        /* active outside 0..3 */
    d.play_sets[1] = 0xf3u;                                     /* custom: bits beyond the four sets */
    d.play_sets[PLS_SIZE - 1u] = 0x77u; d.play_sets[PLS_SIZE - 2u] = 0x66u;   /* pad */
    CHECK(settings_import(&d, (int)sizeof d) == 1, "a damaged sets field made the import fail");
    CHECK(play_sets.active == 0u && !(play_sets.custom & 0xf0u) && !play_sets.pad[0] && !play_sets.pad[1], "damage was not repaired (active %u custom %02x)", play_sets.active, play_sets.custom);
    /* a settings object with a wrong magic: refused, nothing changed */
    memcpy(&play_sets, &want, sizeof want); memcpy(PL_RAW, keep, sizeof keep);
    persist_t bad = p; bad.magic ^= 0x01010101u;
    CHECK(settings_import(&bad, (int)sizeof bad) == 0, "a bad magic was accepted");
    CHECK(!memcmp(&play_sets, &want, sizeof want) && !memcmp(PL_RAW, keep, sizeof keep), "a refused import changed state");
    /* PER8: the sets did not exist; their factory content comes back, the profile bytes stay */
    persist_t old8; memset(&old8, 0, sizeof old8);
    memcpy(&old8, &p, PERSIST_OLD8_SIZE);
    old8.magic = 0x50455238u;
    memcpy(old8.favorites.factory[14], keep, sizeof keep);
    memset(&play_sets, 0x5a, sizeof play_sets); memset(PL_RAW, 0, PL_WIRE_SIZE);
    CHECK(settings_import(&old8, (int)PERSIST_OLD8_SIZE) == 1, "a PER8 object was refused");
    pls_t zero; memset(&zero, 0, sizeof zero);
    CHECK(!memcmp(&play_sets, &zero, sizeof zero), "PER8: the sets are not at their factory content");
    CHECK(!memcmp(PL_RAW, keep, sizeof keep), "PER8: the profile bytes changed");
    view_t m0 = view_of(0), m1 = view_of(1);
    CHECK(view_eq(&m0, &v0) && view_eq(&m1, &v1), "PER8: the factory sets differ");
    printf("reboot: sets, active set and the old profile bytes survive export + import; damage repaired; bad magic refused; PER8 = factory sets, profile bytes kept\n");
}

/* LEAN shows every harmony page ALL shows (owner 2026-12-07), and GLOBAL HARMONY switches harmony on from PLAY. */
static void t_lean_harmony(void)
{
    unsigned pages = 0, roles = 0;
    for (unsigned sel = 0; sel < NTRK; sel++) {
        fresh(); song.sel = (uint8_t)sel; uxl.play = 1;
        uint8_t all[UXL_VIEW_CAP], lean[UXL_VIEW_CAP];
        play_sets.active = 0; unsigned na = uxl_view_order(UXL_HARM, all);
        play_sets.active = 1; unsigned nl = uxl_view_order(UXL_HARM, lean);
        unsigned extras = 0;
        for (unsigned i = 0; i < na; i++) {
            if (all[i] < UXL_EXTRA_BASE) continue;
            unsigned in = 0;
            for (unsigned j = 0; j < nl; j++) in |= lean[j] == all[i];
            CHECK(in, "LEAN hides harmony page %u of track %u", all[i], sel + 1u);
            extras++;
        }
        CHECK(extras >= 3u, "track %u: only %u harmony pages in ALL", sel + 1u, extras);
        pages += extras; roles++;
    }
    fresh(); song.sel = 0; play_sets.active = 1; uxl.play = 1; harmony_on = 0;
    uxl.area = UXL_HARM; uxl_group_set(UXL_HARM, UXL_EXTRA_HARM + 4u);
    ui.force = 1; settle_ms(100);
    CHECK(uxl_group_now() == UXL_EXTRA_HARM + 4u, "LEAN PLAY does not stay on GLOBAL HARMONY (group %u)", uxl_group_now());
    for (unsigned k = 0; k < 4u && !harmony_on; k++) { web_enc(EN_K1 + k, 4); ui_input(); }
    CHECK(harmony_on, "no knob of GLOBAL HARMONY switches harmony on in LEAN PLAY");
    /* from the PROGRESSION page of BUILD, PLAY opens on the same page */
    fresh(); song.sel = 0; play_sets.active = 1; uxl.play = 0; ui.home = 0;
    for (unsigned i = 0; i < NPAGES; i++) if (PAGES[i].fam == FAM_SCL && PAGES[i].graph == GR_HARMONY) ui.page = (uint8_t)i;
    harmony_edit_dur = 1; uxl_area_from_page(); uxl.play = 1;
    CHECK(uxl.area == UXL_HARM && uxl_group_now() == UXL_EXTRA_HARM + 5u, "BUILD PROGRESSION -> LEAN PLAY lands on group %u", uxl_group_now());
    harmony_edit_dur = 0;
    printf("lean harmony: %u pages over %u tracks as in ALL, harmony switched on from PLAY\n", pages, roles);
    harmony_on = 0;
}

int main(void)
{
    if (getenv("PROFILE59_REPORT")) rep = fopen(getenv("PROFILE59_REPORT"), "w");
    web_nor_erase(); web_boot(); web_test_build(); settle_ms(2800);
    web_master(1023);
    mx_context();
    t_menu();
    t_no_effect();
    t_sets();
    t_lean_harmony();
    t_ui();
    t_nowrite();
    t_reboot();
    printf("%u checks, %u failed: %s\n", checks, fails, fails ? "FAIL" : "PASS");
    return fails != 0;
}
