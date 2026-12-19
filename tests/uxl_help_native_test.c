/* SPDX-License-Identifier: GPL-3.0-only */
/* HELP ON in BUILD: the pages without a footer (ring, layout C, SAVE, EVOLVE) show their hint over the bottom band
 * (y 218..239) while help_t runs; a status message has priority. Native Web firmware, real LCD pixels. */
#define FELUCCA_HOME_PERF 1
#define FELUCCA_PERF_HW 1
#define FELUCCA_PAIR_MORPH 1
#define FELUCCA_CPU2 0
#define CARAVEL_ACTION_BANKS 1
#define FELUCCA_RANDOM_MORPH 1
#define CARAVEL_SLIM 1
#define CARAVEL_STASIS_EXPAND 1
#define CARAVEL_REVERB_MINIMAL 1
#define CARAVEL_STASIS2 1
#define CARAVEL_FORMAT2 1
#define CARAVEL_UX_CAPTURE 1
#define CARAVEL_STASIS_SCOPE_V6 1
#define CARAVEL_UX_BUILD_FX_PLAY_STYLE 1
#define CARAVEL_UX_LAYERS 1
#define CARAVEL_UX_EVOLVE 1
#define CARAVEL_ELASTIC_P1 1
#define CARAVEL_ELASTIC_PLAYABLE 1
#define CARAVEL_UX_SHARED_PAGES 1
#include "../web/emu/felucca_web.c"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#define BAND 218
static uint16_t off[240 * 240], on[240 * 240];
static void take(uint16_t *to) { memcpy(to, web_screen(), sizeof off); }
static int same(const uint16_t *a, uint32_t y0, uint32_t y1) { return !memcmp(a + y0 * 240, web_screen() + y0 * 240, (y1 - y0) * 240 * sizeof *a); }
static void dump(const char *page, const char *what)    /* optional screenshots: HELP_SHOTS=dir, raw RGB565 */
{
    const char *dir = getenv("HELP_SHOTS");
    char f[256];
    if (!dir) return;
    int n = snprintf(f, sizeof f, "%s/", dir);
    snprintf(f + n, sizeof f - n, "%s_%s.raw", page, what);
    for (char *c = f + n; *c; c++) if (*c == ' ' || *c == '/') *c = '_';
    FILE *h = fopen(f, "wb");
    assert(h);
    fwrite(web_screen(), 2, 240 * 240, h);
    fclose(h);
}
static void frame(void) { ui_draw(); }
static void full(void) { ui.force = 1; ui_draw(); ui.force = 1; ui_draw(); }
static void rst(uint32_t page)
{
    seq_stop(); project_init_runtime(); memset(&uxl, 0, sizeof uxl); web_buttons(0); web_keys(0);
    song.sel = 0; TSEL->engine = TSEL->eng_req; pl_committed.profile = PL_FULL;
    ui.home = ui.menu = ui.confirm = ui.layer = 0; ui.msg_t = 0; ui.msg[0] = 0; ui.msg2[0] = 0;
    ui.help_t = 0; ui.hot_t = 0; ui.ml.on = 0; uxl.play = 0; fm1_in.buttons = 0; fm1_in.notes = 0;
    song.g[G_RTYPE] = 2; menu_put(MI_HELP, 0); ui.page = (uint8_t)page;
}
static uint32_t footless(void) { return uxl_ring_page() || uxl_save_page() || uxl_c_page() || cur_page()->graph == GR_EVOLVE; }
static void one(uint32_t page)
{
    const char *title = PAGES[page].title;
    rst(page);
    full(); full();
    take(off);
    menu_put(MI_HELP, 1); help_start();
    frame();                                            /* no ui.force: the page's own signature must bring it */
    assert(!same(off, BAND, 240));
    assert(same(off, 28, BAND));                        /* nothing above the band moves */
    take(on); dump(title, "help");
    full();
    assert(same(on, BAND, 240));                        /* a full repaint keeps it */
    /* a status message wins */
    ui_message("SAVED");
    menu_put(MI_HELP, 0); ui.help_t = 0; full(); take(on);   /* the message's frame without a hint (help_t decides, not the setting) */
    menu_put(MI_HELP, 1); help_start(); ui_message("SAVED"); frame();
    assert(same(on, 28, 240));
    dump(title, "message");
    while (ui.msg_t) frame();
    assert(ui.help_t);
    frame();
    assert(!same(off, BAND, 240));                      /* the rest of the 2 s after it */
    /* MIDI LEARN: no hint */
    ui.ml.on = 1; assert(!uxl_help_line()); ui.ml.on = 0;
    /* expiry, again without ui.force */
    help_start();
    uint32_t n = 0;
    while (ui.help_t && n < 1000u) { frame(); n++; }
    assert(n == HELP_FRAMES);
    frame();
    assert(same(off, 28, 240));
    dump(title, "off");
}
int main(void)
{
    web_nor_erase(); web_boot();
    for (uint32_t i = 0; i < 1200; i++) web_render(44);
    seq_stop();
    ui_prefs |= PREF_ANIM_OFF;
    uint32_t done = 0, ring = 0, save = 0, flat = 0;
    for (uint32_t p = 0; p < NPAGES; p++) {
        rst(p);
        if (!page_visible(p) || dual_bottom(&PAGES[p])) continue;
        full();
        if (ui.page != p) continue;
        menu_put(MI_HELP, 1);
        if (!help_page()) { printf("  no hint: %s\n", PAGES[p].title); continue; }
        if (!footless()) { flat++; printf("  footer page (unchanged path): %s\n", PAGES[p].title); continue; }
        ring += uxl_ring_page() != 0; save += uxl_save_page() != 0;
        printf("  %s: \"%s\"\n", PAGES[p].title, help_page());
        one(p);
        done++;
    }
    assert(done >= 20u && ring && save);
    /* CHORUS: the text names the two knobs it has, and every part fits its row */
    {
        const uxl_shared_t *ch = uxl_shared_by_id(UXL_SHARED_CHORUS);
        assert(ch);
        uint32_t p = uxl_shared_page(ch);
        rst(p);
        assert(str_eq(help_page(), "[K1]RATE[K2]DEPTH"));
        assert(PAGES[p].id[0] == G_CRATE && PAGES[p].id[1] == G_CDEPTH && PAGES[p].id[2] == 0xFF && PAGES[p].id[3] == 0xFF);
        khint_t kh[3]; char b[48];
        uint32_t n = help_parse(help_page(), kh, b, sizeof b);
        int32_t w = 12;
        assert(n == 2u && kh[0].key == KC_K1 && kh[1].key == KC_K2);
        kh_face = &AF_S;                                /* (the HELP row's face, ui_help.c help_row) */
        for (uint32_t i = 0; i < n; i++) w += kh_w(kh[i].key, kh[i].act);
        kh_face = &AF_M;
        assert(w <= 224);
    }
    /* DLY, REVERB, ENV DEST, FILTER name no destination; MORE only its K1; K1 of REVERB is the TYPE, DLY's four knobs are global */
    {
        static const struct { const char *title, *hint; } T[] = {{"DLY", "[K1-4]ALL TRACKS"}, {"REVERB", "[K1]TYPE"}, {"ENV DEST", "[K1-4]ENV AMOUNTS"},
                   {"FILTER", "[K1]LP BP HP[K2]CUTOFF"}, {"MORE", "[K1]SPREAD"}};
        for (uint32_t k = 0; k < 5u; k++)
            for (uint32_t p = 0; p < NPAGES; p++) {
                if (!str_eq(PAGES[p].title, T[k].title)) continue;
                rst(p);
                assert(str_eq(help_page(), T[k].hint));
                if (k == 1u) assert(PAGES[p].id[0] == G_RTYPE);
                else if (k == 2u) assert(PAGES[p].id[0] == P_ED_FLT && PAGES[p].id[1] == P_ED_PIT);
                else if (k == 3u) assert(PAGES[p].id[0] == P_FTYPE && PAGES[p].id[1] == P_E4);
                else if (k == 4u) assert(PAGES[p].id[0] == P_SPRD);
                else assert(PAGES[p].id[0] == G_DTIME && PAGES[p].id[3] == G_DMIX && PAGES[p].scope == SC_GLOBAL);
                khint_t kh[3]; char b[48];
                kh_face = &AF_S;
                assert(help_parse(help_page(), kh, b, sizeof b) == (k == 3u ? 2u : 1u) && kh_w(kh[0].key, kh[0].act) <= 224);
                kh_face = &AF_M;
            }
    }
    printf("uxl_help_native PASS: %u footerless pages (%u footer pages)\n", done, flat);
    return 0;
}
