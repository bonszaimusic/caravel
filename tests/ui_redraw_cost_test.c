/* SPDX-License-Identifier: GPL-3.0-only */
/* UI redraw cost and stale paint (owner device feedback 2026-12-05, #107: K knobs react slowly, old text stays on the page).
 * The panel takes 16 bit per pixel over a 12 MHz SPI (~77 ms for 240x240), so every redundant repaint is felt as lag:
 *   cost       one K detent (PLAY and BUILD, five areas): the pixels sent in the 150 ms after it stay under a budget
 *              (before the fix the whole screen went out every frame while the knob was hot: 10 screens)
 *   settled    150 ms of idle, 1.5 s after the last input: nothing is sent (no per-frame repaint)
 *   preset     PRESETS in PLAY loads the sound at once (no SAFE PREVIEW confirmation: uxl.pv stays 0)
 *   stale      a message line (HOLD [..] QUICK) is gone from the screen two frames after it expired, in every BUILD area
 *   band       playing alone repaints nothing; a note just played runs the note band
 *   gaps       a full redraw of the PLAY mixer fills nothing black straight onto the panel (it flashed across the page strip)
 *   flash      no pixel is sent twice with different content within 20 ms (a page strip or footer that is wiped by a body and repainted
 *              by a second blit flickers: PLAY pages that show a BUILD body, #107 third video), slicer on and off, K turned
 * Usage: ui_redraw_cost (run from the checkout root) */
#include <stdint.h>
#include <string.h>
static void od_blit(int x, int y, int r0, int w, int h);
#define GFX_HOOK_TEXT(x0, y0, x1, y1, s, f) ((void)0)
#define GFX_HOOK_BLIT(x, y, r) od_blit(x, y, r, cv_w, cv_h)
#define GFX_HOOK_BEGIN() ((void)0)
#define GFX_HOOK_PIXELS(n) ((void)0)
#define WEB_LCD_TRACE 1
#include "matrix_fixture.h"

static uint16_t od_val[240 * 240];
static uint8_t od_set[240 * 240];
static unsigned od_px, od_on, od_row0 = 999u, od_tick;
static void od_blit(int x, int y, int r0, int w, int h)
{
    if (!od_on) return;
    for (int cy = r0; cy < h; cy++)
        for (int cx = 0; cx < w; cx++) {
            unsigned i = (unsigned)(y + cy) * 240u + (unsigned)(x + cx);
            uint16_t v = cv_px[cy * w + cx];
            if (i >= 240u * 240u) continue;
            if (od_set[i] && od_val[i] != v && (y + cy >= 199 || y + cy < 28)) { od_px++; if ((unsigned)(y + cy) < od_row0) od_row0 = (unsigned)(y + cy); }
            od_set[i] = 1; od_val[i] = v;
        }
}
static void steps(unsigned ms) { while (ms--) { if (++od_tick >= 20u) { od_tick = 0; memset(od_set, 0, sizeof od_set); } web_ms(); } }
static void press(unsigned b, unsigned ms) { web_buttons(1u << b); steps(ms); web_buttons(0); steps(ms); }
static unsigned bad;
#define CHECK(c, ...) do { if (!(c)) { bad++; printf("FAIL: " __VA_ARGS__); printf("\n"); } } while (0)

static uint32_t px_after_turn(unsigned k)
{
    uint32_t p0;
    steps(1700);                                         /* hot and message timeouts over */
    p0 = web_screen_pixels();
    steps(150);
    CHECK(web_screen_pixels() - p0 <= 57600u, "idle: %u pixels sent in 150 ms with nothing touched (page %u)", (unsigned)(web_screen_pixels() - p0), (unsigned)ui.page);   /* (a scope or the playhead may move: at most one screen, never one per frame) */
    p0 = web_screen_pixels();
    web_enc(EN_K1 + k, 1);
    steps(150);
    return web_screen_pixels() - p0;
}
/* the screen as it is against the same page drawn fresh (the firmware does not learn of the forced frame): differing pixels in y193..207 */
static uint16_t shown[240 * 240];
static unsigned stale_px(void)
{
    static char keep_ui[sizeof ui], keep_uxl[sizeof uxl];
    unsigned n = 0;
    memcpy(shown, web_screen(), sizeof shown);
    memcpy(keep_ui, &ui, sizeof ui); memcpy(keep_uxl, &uxl, sizeof uxl);
    ui.force = 1; uxl.sig = ~0u; ui.head_sig = ~0u; ui.foot_sig = ~0u; ui.graph_sig = ~0u;
    if (uxl.play) uxl_draw_play(); else ui_draw();
    lcd_sync();
    for (unsigned y = 193; y < 207; y++)
        for (unsigned x = 4; x < 120; x++)
            if (shown[y * 240 + x] != web_screen()[y * 240 + x]) n++;
    memcpy(web_screen(), shown, sizeof shown);
    memcpy(&ui, keep_ui, sizeof ui); memcpy(&uxl, keep_uxl, sizeof uxl);
    return n;
}
int main(void)
{
    static const unsigned areas[5] = {B_FX, B_SCL, B_ENV, B_LFO, B_EDIT};
    web_nor_erase(); web_boot(); web_test_build(); steps(2800); web_master(1023);
    uxl.play = 1; ui.force = 1; steps(100);
    for (unsigned mode = 0; mode < 2; mode++) {
        if (mode) { press(B_HOME, 40); uxl.play = 0; ui.home = 0; ui.force = 1; steps(300); }
        for (unsigned a = 0; a < 5; a++) {
            press(areas[a], 30);
            for (unsigned k = 0; k < 4; k += 3) {
                uint32_t px = px_after_turn(k);
                uint32_t budget = mode ? 2u * 57600u : 5u * 57600u;
                CHECK(px <= budget, "%s area %u K%u: %u pixels in 150 ms after one detent (budget %u)", mode ? "BUILD" : "PLAY", a, k + 1, (unsigned)px, (unsigned)budget);
            }
        }
    }
    {   /* stale message line: BUILD, each area */
        static const unsigned all[8] = {B_FX, B_SCL, B_ENV, B_LFO, B_EDIT, B_GLO, B_ARP, B_SEQ};
        for (unsigned a = 0; a < 8; a++) {
            press(all[a], 30);
            steps(2200);                                 /* the message (~1.4 s) is over, repainted */
            CHECK(!ui.msg_t, "area %u: message still running", a);
            { unsigned n = stale_px(); CHECK(n == 0, "area %u page %u: %u pixels of the message line differ from a fresh frame", a, (unsigned)ui.page, n); }
        }
    }
    {   /* PLAY: the preset turn loads the sound at once */
        uint32_t before;
        press(B_HOME, 40); uxl.play = 1; ui.force = 1; steps(300);
        before = trk[song.sel].preset;
        web_enc(EN_PRESET, 1); steps(60);
        CHECK(!uxl.pv, "PLAY preset turn opened the SAFE PREVIEW (uxl.pv %u)", (unsigned)uxl.pv);
        CHECK(trk[song.sel].preset != before, "PLAY preset turn did not load a sound (preset %u -> %u)", (unsigned)before, (unsigned)trk[song.sel].preset);
        {   /* the chosen sound is named in the PLAY head (x120..181, y2..26) at once, and a changed preset changes the name */
            static uint16_t h0[24 * 62], h1[24 * 62];
            unsigned ink = 0, diff = 0, n = 0;
            steps(300);
            for (unsigned y = 0; y < 24; y++) memcpy(&h0[y * 62], web_screen() + (y + 2) * 240 + 120, 62 * 2);
            for (unsigned i = 0; i < 24u * 62u; i++) ink += h0[i] != h0[0];
            CHECK(ink > 40, "PLAY head: no sound name after a preset turn (%u ink pixels)", ink);
            for (unsigned t = 0; t < 3; t++) { web_enc(EN_PRESET, 1); steps(300); }
            for (unsigned y = 0; y < 24; y++) memcpy(&h1[y * 62], web_screen() + (y + 2) * 240 + 120, 62 * 2);
            for (unsigned i = 0; i < 24u * 62u; i++) { diff += h0[i] != h1[i]; n++; }
            CHECK(diff > 20, "PLAY head: the name did not change with the preset (%u of %u pixels)", diff, n);
        }
    }
    {   /* flash (page strip, widget and head rows only: the body may repaint itself with new values): PLAY pages with a BUILD body (FX SLICER with the slicer on, EDIT voice pages), K turned */
        static const unsigned fl_areas[2] = {B_FX, B_EDIT};
        press(B_HOME, 40); uxl.play = 1; ui.force = 1; steps(300);
        song.sel = 1; TSEL->p[P_SLCR] = SL_GATE; TSEL->p[P_SLDEPTH] = 100;
        for (unsigned a = 0; a < 2; a++) {
            press(fl_areas[a], 30);
            for (unsigned pg = 0; pg < 12; pg++) {
                steps(900);
                od_px = 0; od_row0 = 999u; od_on = 1;
                for (unsigned t = 0; t < 8; t++) { web_enc(EN_K1 + (t & 3u), (t & 4u) ? -1 : 1); steps(100); }
                steps(300);
                od_on = 0;
                CHECK(od_px == 0, "flash: area %u page %u group %u: %u pixels rewritten with other content, first row %u", fl_areas[a], pg, (unsigned)uxl_group_now(), od_px, od_row0);
                web_enc(EN_SELECT, 1); steps(200);
            }
        }
    }
    {   /* tremor: while the master limiter works hard the 28 header rows are painted again, shifted; at rest they are back in place and nothing is painted */
        static uint16_t rest[28 * 240];
        unsigned moved = 0, wrong_rows = 0;
        uxl.lvl = 0; uxl.play = 1; ui.force = 1; steps(600);
        lim_env = LIM_T; steps(100);
        memcpy(rest, web_screen(), sizeof rest);
        for (unsigned t = 0; t < 10; t++) {
            lim_env = 3 * LIM_T; steps(61);
            if (memcmp(rest, web_screen(), sizeof rest)) moved++;
        }
        CHECK(moved >= 5, "tremor: the header moved in only %u of 10 frames with the limiter at 3x", moved);
        lim_env = LIM_T; steps(500);
        for (unsigned i = 0; i < 28u * 240u; i++) wrong_rows += rest[i] != web_screen()[i];
        CHECK(wrong_rows == 0, "tremor: %u header pixels stay out of place after the limiter rested", wrong_rows);
        { uint32_t p0 = web_screen_pixels(); steps(150); CHECK(web_screen_pixels() - p0 <= 57600u, "tremor: %u pixels sent in 150 ms at rest", (unsigned)(web_screen_pixels() - p0)); }
    }
    {   /* playing with an empty note band: a PLAY page is not sent again and again (device 2026-12-07: GLO mixer flickered at 16 full screens a second) */
        uint32_t p0, n;
        song.sel = 1; TSEL->p[P_SLCR] = 0; song.sel = 0;
        press(B_HOME, 40); uxl.play = 1; ui.force = 1; steps(300);
        press(B_GLO, 30); press(B_PLAY, 30); steps(1500);
        CHECK(song.playing, "band: the transport does not run");
        p0 = web_screen_pixels(); steps(2000); n = web_screen_pixels() - p0;
        CHECK(n <= 3u * 57600u, "band: %u pixels sent in 2 s of playing with nothing to show", (unsigned)n);
        web_keys(1u << 7); steps(60); web_keys(0); steps(200);
        p0 = web_screen_pixels(); steps(500); n = web_screen_pixels() - p0;
        CHECK(n >= 3u * 57600u, "band: it stands although a note was just played (%u pixels in 500 ms)", (unsigned)n);
        press(B_PLAY, 30);
    }
    {   /* the mixer is a BUILD body inside PLAY: its full redraw must not black out rows before blitting them (device 2026-12-07) */
        unsigned fills = 0;
        press(B_HOME, 40); uxl.play = 1; ui.force = 1; steps(300);
        press(B_GLO, 30); steps(600);
        for (unsigned i = 0; i < 6u && strcmp(cur_page()->title, "MIXER"); i++) { web_enc(EN_SELECT, 1); steps(600); }
        CHECK(!strcmp(cur_page()->title, "MIXER") && uxl.play, "gaps: no PLAY mixer (%s)", cur_page()->title);
        web_trace_n = 0; ui.force = 1; steps(20);
        for (unsigned i = 0; i < web_trace_n && i < 4096u; i++)
            fills += !web_trace[i][5] && web_trace[i][1] + web_trace[i][3] > 28u;
        CHECK(web_trace_n && !fills, "gaps: %u black fills under the PLAY mixer on a full redraw", fills);
    }
    printf("ui redraw cost: %s\n", bad ? "FAILED" : "ok");
    return bad ? 1 : 0;
}
