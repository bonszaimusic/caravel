/* SPDX-License-Identifier: GPL-3.0-only */
/* Real firmware fixtures reused for the package-7 render census and host timings.
 * Run in the native validation image. argv[1] is an existing output directory. */
#define UXL_SPB_NO_MAIN 1
#include "uxl_space_play_b_native_test.c"
#include <time.h>

static void capture_state(unsigned state)
{
    perf_bars_q16 = 4096;
    cap_st[0] = state == 1 || state == 3 ? 1 : state == 2 ? 2 : 0;
    cap_full[0] = state == 3;
    cap_ln[0] = state >= 1 && state <= 3 ? 4 : 0;
    cap_len[0] = 2u << 16;
    cap_o[0] = cap_pph[0] = 0;
    cap_loop[0][0] = (cap_ev_t){0, 60, 100};
    cap_loop[0][1] = (cap_ev_t){1024, 60, 0};
    cap_loop[0][2] = (cap_ev_t){2048, 67, 100};
    cap_loop[0][3] = (cap_ev_t){3072, 67, 0};
    cap_rn[0] = 4;
    cap_rh[0] = 4;
    for (unsigned i = 0; i < 4; i++) cap_ring[0][i] = cap_loop[0][i];
    cap_publish();
    uxl.cap_view = state == 4;
}
static void review_dump(const char *dir, const char *name)
{
    char path[512];
    assert(snprintf(path, sizeof path, "%s/%s.ppm", dir, name) < (int)sizeof path);
    FILE *f = fopen(path, "wb");
    assert(f);
    fputs("P6\n240 240\n255\n", f);
    for (unsigned i = 0; i < 240u * 240u; i++) {
        uint16_t c = __builtin_bswap16(web_screen()[i]);
        fputc(((c >> 11) & 31) * 255 / 31, f);
        fputc(((c >> 5) & 63) * 255 / 63, f);
        fputc((c & 31) * 255 / 31, f);
    }
    assert(!fclose(f));
}
static void review_timing(unsigned area, unsigned group)
{
    context(); memset(&play_sets, 0, sizeof play_sets);
    uxl.area = area;
    uxl_group_set(area, group);
    capture_state(0);
    fm1_ms = 0;
    draw();
    const unsigned repeats = 100;
    clock_t start = clock();
    for (unsigned i = 0; i < repeats; i++) draw();
    double full_us = (double)(clock() - start) * 1000000 / CLOCKS_PER_SEC / repeats;
    start = clock();
    for (unsigned i = 0; i < repeats; i++) {
        ui.force = 0;
        uxl_draw_play();
        lcd_sync();
    }
    double idle_us = (double)(clock() - start) * 1000000 / CLOCKS_PER_SEC / repeats;
    unsigned changes = 0;
    uint32_t previous = uxl_play_sig();
    start = clock();
    for (unsigned ms = 15; ms <= 9000; ms += 15) {
        fm1_ms = ms;
        uint32_t sig = uxl_play_sig();
        changes += sig != previous;
        previous = sig;
        ui.force = 0;
        uxl_draw_play();
        lcd_sync();
    }
    double blink_us = (double)(clock() - start) * 1000000 / CLOCKS_PER_SEC;
    printf("HOST area=%u group=%u full_us=%.1f idle_us=%.1f changes_9s=%u elapsed_cpu_us=%.1f\n",
           area, group, full_us, idle_us, changes, blink_us);
    assert(changes == (area == UXL_MOVE ? 20u : 0u));
    if (area == UXL_MOVE) {
        fm1_in.buttons = 1u << panel.btn[B_LFO];
        previous = uxl_play_sig();
        for (unsigned ms = 9015; ms <= 18000; ms += 15) {
            fm1_ms = ms;
            assert(uxl_play_sig() == previous);
        }
        puts("HOLD LFO: zero blink invalidations over 9 seconds");
    }
}
int main(int argc, char **argv)
{
    assert(argc == 2);
    web_nor_erase();
    web_boot();
    for (unsigned i = 0; i < 1200; i++) web_render(44);
    seq_stop();
    project_init_runtime();
    memset(&uxl, 0, sizeof uxl);
    hp_el1.on = 0;
    memset(&play_sets, 0, sizeof play_sets);
    palette_set(2);
    ux.style = ST_FLAT;
    unsigned frames = 0;
    for (unsigned mode = FX_DELAY; mode <= FX_STASIS; mode++) {
        for (unsigned area = 0; area < UXL_N; area++) {
            if (mode == FX_STASIS && area != UXL_SPACE) continue;
            context(); memset(&play_sets, 0, sizeof play_sets);
            song.g[G_RTYPE] = mode;
            unsigned count = uxl_view_ng(area);
            for (unsigned pos = 0; pos < count; pos++) {
                for (unsigned state = 0; state < 5; state++) {
                    context(); memset(&play_sets, 0, sizeof play_sets);
                    song.g[G_RTYPE] = mode;
                    uxl.area = area;
                    uxl_group_set(area, uxl_view_at(area, pos));
                    capture_state(state);
                    draw(); draw();
                    cap_view_t view;
                    cap_view(0, &view);
                    assert(view.st == cap_st[0] && view.full == cap_full[0]);
                    char name[64];
                    snprintf(name, sizeof name, "play_m%u_a%u_p%02u_c%u", mode, area, pos, state);
                    review_dump(argv[1], name);
                    frames++;
                }
            }
        }
        capture_state(0);
        for (unsigned pg = 0; pg < NPAGES; pg++) {
            context(); memset(&play_sets, 0, sizeof play_sets);
            song.g[G_RTYPE] = mode;
            uxl.play = 0;
            if (!page_visible(pg)) continue;
            ui.page = pg;
            ui.force = 1; ui_draw(); lcd_sync();
            ui.force = 1; ui_draw(); lcd_sync();
            char name[64];
            snprintf(name, sizeof name, "build_m%u_p%02u", mode, pg);
            review_dump(argv[1], name);
            frames++;
        }
    }
    review_timing(UXL_MIX, 0);
    review_timing(UXL_MOVE, 1);
    printf("Review frames %u. Timings are native host CPU measurements, device tests NOT RUN.\n", frames);
    return 0;
}
