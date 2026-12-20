/* SPDX-License-Identifier: GPL-3.0-only */
/* SOUND-Grafiken je Engine (owner 2026-12-05): each of the seven engines has its own tint and background picture in the graph panel
 * of its SOUND pages, in PLAY (every group of SOUND) and BUILD (EDIT family). On the real 240x240 firmware, production profile,
 * every palette, the same page drawn with and without the picture (the test switch UXL_ENG_BG_TEST):
 *   panel only   no pixel outside the graph panel changes (header, strip, knob columns, rails, chip stay as they are)
 *   ink on top   no pixel that the graphics, handles or chips drew changes: the picture is only behind them
 *   plain        MONO, GREY and an engine without a picture draw the very same frame
 *   own          each engine's panel differs from the plain one and from every other engine's, on every palette with a hue
 *   legible      the text colour keeps at least 60 %, the accent colour at least 45 % of its luma distance to the plain panel on every picture pixel */
#define UXL_ENG_BG_TEST 1
#include "matrix_fixture.h"

static void settle_ms(unsigned ms) { while (ms > 23u) { web_render(1024); ms -= 23u; } web_render(1024); }
#if CARAVEL_PHYS_BBD                                        /* PHYS: a look per MODEL, each tested as an engine of its own */
#define NENG7 12u
static const unsigned ENG7[NENG7] = {0, ENGI_PHYS, ENGI_SEM, ENGI_HADES, ENGI_DRONE, ENGI_ENSEMBLE, ENGI_NOISE, ENGI_PHYS, ENGI_PHYS, ENGI_PHYS, ENGI_PHYS, ENGI_PHYS};
static const char *const ENAME[NENG7] = {"ANALOG", "PHYS", "SEM", "HADES", "DRONE", "ENSEMBLE", "NOISE", "STRNG", "MEMB", "SYMP", "BBD", "BLOOP"};
#else
#define NENG7 7u
static const unsigned ENG7[NENG7] = {0, ENGI_PHYS, ENGI_SEM, ENGI_HADES, ENGI_DRONE, ENGI_ENSEMBLE, ENGI_NOISE};
static const char *const ENAME[NENG7] = {"ANALOG", "PHYS", "SEM", "HADES", "DRONE", "ENSEMBLE", "NOISE"};
#endif
static uint16_t frame_on[240 * 240], frame_off[240 * 240];
static unsigned frames_done, pic_px;
static uint8_t light_done_e[NENG7];
static unsigned luma(uint16_t c) { c = (uint16_t)c; unsigned r = (c >> 11) << 3, g = ((c >> 5) & 63u) << 2, b = (c & 31u) << 3; return (r * 54u + g * 183u + b * 19u) >> 8; }
static unsigned dist(unsigned a, unsigned b) { return a > b ? a - b : b - a; }
static void grab(uint16_t *dst) { memcpy(dst, web_screen(), 240u * 240u * 2u); }
static void dump_ppm(const char *name, const uint16_t *p)
{
    const char *dir = getenv("ENGIMG_FRAMES"); char path[512];
    if (!dir || !dir[0]) return;
    snprintf(path, sizeof path, "%s/%s.ppm", dir, name);
    FILE *f = fopen(path, "wb"); if (!f) return;
    fputs("P6\n240 240\n255\n", f);
    for (unsigned i = 0; i < 240u * 240u; i++) { uint16_t c = __builtin_bswap16(p[i]); fputc(((c >> 11) & 31u) * 255u / 31u, f); fputc(((c >> 5) & 63u) * 255u / 63u, f); fputc((c & 31u) * 255u / 31u, f); }
    fclose(f);
}
static void use_engine(unsigned eng)
{
    song.sel = 0;
    set_engine_of(&trk[0], (uint8_t)eng);
    trk[0].engine = trk[0].eng_req; trk[0].xf_on = 0;
}
static void sound_context(void)
{
    mx_context();                 /* PLAY, area SOUND, the ALL set */
    uxl.area = UXL_SOUND;
}
static void render(int play, unsigned grp_pos, int bg_on)
{
    sound_context();
    if (play) { uxl.play = 1; uxl_group_set(UXL_SOUND, uxl_view_at(UXL_SOUND, grp_pos)); }
    else { uxl.play = 0; ui.home = 0; }
    uxl_eng_bg_off = (uint8_t)!bg_on;
    ui.force = 1; ui.hot_t = uxl.hot_t = 0;
    if (play) uxl_draw_play(); else ui_draw();
    lcd_sync();
    uxl_eng_bg_off = 0;
}
/* the rect that may change: the tall panel, x8..231, y68..147 */
static int in_panel(unsigned x, unsigned y) { return x >= 8u && x < 232u && y >= 68u && y < 148u; }

static void check_pair(const char *where, unsigned pal, unsigned eng_i, int plain_expected)
{
    uint16_t surf = (uint16_t)T_SURF;
    unsigned outside = 0, covered = 0, changed = 0, weak = 0;
    unsigned tl = luma(T_TEXT), al = luma(T_ACCENT), sl = luma(surf);
    for (unsigned y = 0; y < 240u; y++) for (unsigned x = 0; x < 240u; x++) {
        uint16_t on = frame_on[y * 240u + x], off = frame_off[y * 240u + x];
        if (on == off) continue;
        changed++;
        if (!in_panel(x, y)) { outside++; continue; }
        if (off != __builtin_bswap16(surf) && off != surf) covered++;           /* something the page drew was changed */
        else {
            unsigned b = luma(__builtin_bswap16(on));
            if (dist(tl, b) * 10u < dist(tl, sl) * 6u || dist(al, b) * 20u < dist(al, sl) * 9u) weak++;
        }
    }
    pic_px += changed;
    if (plain_expected) CHECK(changed == 0u, "%s pal %u %s: %u pixels differ where no picture is expected", where, pal, ENAME[eng_i], changed);
    else {
        CHECK(outside == 0u, "%s pal %u %s: %u pixels outside the panel changed", where, pal, ENAME[eng_i], outside);
        CHECK(covered == 0u, "%s pal %u %s: %u drawn pixels were covered", where, pal, ENAME[eng_i], covered);
        CHECK(changed >= 400u, "%s pal %u %s: the picture is only %u pixels", where, pal, ENAME[eng_i], changed);
        CHECK(weak == 0u, "%s pal %u %s: %u picture pixels are too close to the text / accent colour", where, pal, ENAME[eng_i], weak);
    }
    frames_done++;
}
static unsigned hash_panel(const uint16_t *f)
{
    uint32_t h = 2166136261u;
    for (unsigned y = 68; y < 148u; y++) for (unsigned x = 8; x < 232u; x++) h = (h ^ f[y * 240u + x]) * 16777619u;
    return h;
}
/* MIXER (owner 2026-12-07): every row, the selected one too, carries the picture of its own track's engine */
static void mixer_frame(int play, unsigned sel, const unsigned eng[4], int bg_on, uint16_t *dst)
{
    for (unsigned t = 0; t < 4u; t++) { set_engine_of(&trk[t], (uint8_t)eng[t]); trk[t].engine = trk[t].eng_req; trk[t].xf_on = 0; }
    mx_context(); song.sel = (uint8_t)sel;
    unsigned page = 0;
    while (page < NPAGES && strcmp(PAGES[page].title, "MIXER")) page++;
    if (play) { uxl.play = 1; uxl.area = UXL_MIX; uxl_group_set(UXL_MIX, UXL_EXTRA_BASE + page); }
    else { uxl.play = 0; ui.home = 0; ui.page = (uint8_t)page; ui.fam_last[PAGES[page].fam] = (uint8_t)page; }
    uxl_eng_bg_off = (uint8_t)!bg_on;
    ui.force = 1; ui.hot_t = uxl.hot_t = 0; ui.msg_t = 0;
    if (play) uxl_draw_play(); else ui_draw();
    lcd_sync(); uxl_eng_bg_off = 0;
    CHECK(!strcmp(cur_page()->title, "MIXER"), "mixer: page %s", cur_page()->title);
    grab(dst);
}
static void mixer_rows(unsigned pal, int plain)
{
    static const unsigned SETS[3][4] = {{0, ENGI_SEM, ENGI_DRONE, ENGI_ENSEMBLE}, {ENGI_HADES, ENGI_PHYS, ENGI_ENSEMBLE, 0}, {ENGI_DRONE, ENGI_NOISE, ENGI_HADES, ENGI_NOISE}};
    static uint16_t own[240 * 240], off[240 * 240], uni[240 * 240];
    for (int play = 0; play < 2; play++)
        for (unsigned set = 0; set < 3u; set++)
            for (unsigned sel = 0; sel < 4u; sel++) {
                const int y0 = play ? 33 : 53, pitch = play ? 30 : 33, h = play ? 29 : 30;
                mixer_frame(play, sel, SETS[set], 1, own); mixer_frame(play, sel, SETS[set], 0, off);
                unsigned covered = 0, outside = 0;
                for (int y = 0; y < 240; y++) for (int x = 0; x < 240; x++) {
                    unsigned k = (unsigned)(y * 240 + x);
                    if (own[k] == off[k]) continue;
                    if (y < y0 || y >= y0 + 4 * pitch || (y - y0) % pitch >= h) outside++;
                    else if (off[k] != __builtin_bswap16((uint16_t)T_SURF) && off[k] != (uint16_t)T_SURF) covered++;
                }
                CHECK(!outside && !covered, "mixer %s pal %u set %u sel %u: %u pixels outside the rows, %u drawn pixels covered", play ? "PLAY" : "BUILD", pal, set, sel, outside, covered);
                for (unsigned t = 0; t < 4u; t++) {
                    const unsigned all[4] = {SETS[set][t], SETS[set][t], SETS[set][t], SETS[set][t]};
                    mixer_frame(play, sel, all, 1, uni);
                    unsigned differ = 0, pic = 0;                       /* x200..225: right of the faders, background only */
                    for (int y = y0 + (int)t * pitch; y < y0 + (int)t * pitch + h; y++) for (int x = 200; x < 226; x++) {
                        unsigned k = (unsigned)(y * 240 + x);
                        differ += own[k] != uni[k]; pic += own[k] != off[k];
                    }
                    CHECK(!differ, "mixer %s pal %u set %u sel %u: row %u is not drawn for its own engine (%u pixels)", play ? "PLAY" : "BUILD", pal, set, sel, t + 1u, differ);
                    CHECK(plain ? !pic : pic > 0u, "mixer %s pal %u set %u sel %u row %u: %u picture pixels", play ? "PLAY" : "BUILD", pal, set, sel, t + 1u, pic);
                }
                if (pal == UI_DEFAULT_INDEX && sel == 0u) { char n[64]; snprintf(n, sizeof n, "mixer_%s_%u", play ? "play" : "build", set); dump_ppm(n, own); }
                frames_done++;
            }
}
int main(void)
{
    web_nor_erase(); web_boot(); web_test_build(); settle_ms(2800);
    web_master(1023);
    static unsigned panel_hash[UI_NPALETTES][NENG7];
    for (unsigned pal = 0; pal < UI_NPALETTES; pal++) {
        palette_set(pal);
        const int plain = ux.mono || ux.key == ux.text;
        for (unsigned e = 0; e < NENG7; e++) {
            use_engine(ENG7[e]);
            if (ENG7[e] == ENGI_PHYS) trk[0].p[P_E0] = e > 6u ? (int16_t)(e - 6u) : 0;
            sound_context();
            unsigned ng = uxl_view_ng(UXL_SOUND);
            for (unsigned pos = 0; pos < ng; pos++) {
                render(1, pos, 1); grab(frame_on); render(1, pos, 0); grab(frame_off);
                char w[48]; snprintf(w, sizeof w, "PLAY g%u", pos);
                check_pair(w, pal, e, plain);
                if (pos == 0) { panel_hash[pal][e] = hash_panel(frame_on); if (pal == UI_DEFAULT_INDEX) { char n[64]; snprintf(n, sizeof n, "play_%s_g0", ENAME[e]); dump_ppm(n, frame_on); } if (ux.light && !light_done_e[e]) { light_done_e[e] = 1; char n[64]; snprintf(n, sizeof n, "light_%s_g0", ENAME[e]); dump_ppm(n, frame_on); } }
                if (pal == UI_DEFAULT_INDEX && pos == 1) { char n[64]; snprintf(n, sizeof n, "play_%s_g1", ENAME[e]); dump_ppm(n, frame_on); }
            }
            /* BUILD: the EDIT family pages */
            for (unsigned i = 0; i < NPAGES; i++) {
                if (PAGES[i].fam != FAM_EDIT || !page_visible(i)) continue;
                sound_context(); uxl.play = 0; ui.page = (uint8_t)i; ui.fam_last[FAM_EDIT] = (uint8_t)i;
                render(0, 0, 1); grab(frame_on); render(0, 0, 0); grab(frame_off);
                char w[48]; snprintf(w, sizeof w, "BUILD %s", PAGES[i].title);
                check_pair(w, pal, e, plain);
                if (pal == UI_DEFAULT_INDEX && !strcmp(PAGES[i].title, "EDIT 1")) { char n[64]; snprintf(n, sizeof n, "build_%s", ENAME[e]); dump_ppm(n, frame_on); }
            }
        }
        mixer_rows(pal, plain);
        /* an engine without a picture draws the very same frame */
        use_engine(ENGI_FM6); sound_context();
        render(1, 0, 1); grab(frame_on); render(1, 0, 0); grab(frame_off);
        CHECK(!memcmp(frame_on, frame_off, sizeof frame_on), "pal %u: an engine without a picture changed the frame", pal);
        frames_done++;
        if (!plain)
            for (unsigned a = 0; a < NENG7; a++) for (unsigned b = a + 1u; b < NENG7; b++)
                CHECK(panel_hash[pal][a] != panel_hash[pal][b], "pal %u: %s and %s have the same panel", pal, ENAME[a], ENAME[b]);
    }
    palette_set(0);
    printf("engine imagery: %u palettes x 7 engines, PLAY and BUILD, %u frame pairs, %u changed pixels: panel only, ink on top, plain for MONO / GREY / no picture, legible\n", (unsigned)UI_NPALETTES, frames_done, pic_px);
    printf("%u checks, %u failed: %s\n", checks, fails, fails ? "FAIL" : "PASS");
    return fails != 0;
}
