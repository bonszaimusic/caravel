/* SPDX-License-Identifier: GPL-3.0-only */
/* Design language C (owner decision 2026-12-05) on PLAY and SPACE: frame generator and rails check on the real firmware.
 * argv[1] = existing output directory for unscaled PPM frames (or "-" for none): rest and every knob turned, AMBER, MONO, GREY.
 * A frame generator without assertions of its own (the rails check is tests/uxl_rails_audit_test.c). */
#define UXL_SPB_NO_MAIN 1
#include "uxl_space_play_b_native_test.c"
static unsigned frames;
static void dump_frame(const char *dir, const char *name)
{
    char path[512];
    FILE *f;
#ifdef UXL_FRAME_HOOK
    UXL_FRAME_HOOK(name);                     /* tests/uxl_ui_lint_test.c reads the texts drawn for this frame */
#endif
    if (!strcmp(dir, "-")) return;
    assert(snprintf(path, sizeof path, "%s/%s.ppm", dir, name) < (int)sizeof path);
    f = fopen(path, "wb");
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
#ifndef UXL_FRAMES_MAIN
#define UXL_FRAMES_MAIN main
#endif
int UXL_FRAMES_MAIN(int argc, char **argv)
{
    static const struct { const char *n; unsigned idx; } pal[3] = { { "amber", 2 }, { "mono", UI_BW_INDEX }, { "grey", UI_GREY_INDEX } };
    static const unsigned areas[] = { UXL_SPACE, UXL_SOUND, UXL_MIX, UXL_ARP, UXL_MOVE, UXL_HARM, UXL_SHAPE };
    assert(argc == 2);
    web_nor_erase();
    web_boot();
    for (unsigned i = 0; i < 1200; i++) web_render(44);
    seq_stop();
    project_init_runtime();
    memset(&uxl, 0, sizeof uxl);
    hp_el1.on = 0;
    for (unsigned p = 0; p < 3; p++) {
        palette_set(pal[p].idx);
        ux.style = ST_FLAT;
        for (unsigned ai = 0; ai < sizeof areas / sizeof areas[0]; ai++) {
            unsigned area = areas[ai];
            for (unsigned mode = FX_DELAY; mode <= FX_STASIS; mode++) {
                unsigned count;
                if (area != UXL_SPACE && mode == FX_STASIS) continue;
                context(); memset(&play_sets, 0, sizeof play_sets);
                song.g[G_RTYPE] = (int16_t)mode;
                count = uxl_view_ng(area);
                for (unsigned pos = 0; pos < count; pos++) {
                    for (unsigned hot = 0; hot < 5; hot++) {
                        char name[96];
                        if (p && hot > 1) continue;
                        context(); memset(&play_sets, 0, sizeof play_sets);
                        song.g[G_RTYPE] = (int16_t)mode;
                        uxl.area = area;
                        uxl_group_set(area, uxl_view_at(area, pos));
                        set_levels(64);
                        uxl.hot_t = hot ? 40 : 0;
                        uxl.hot_k = (uint8_t)(hot ? hot - 1 : 0);
                        ui.hot_t = (uint8_t)(hot ? 40 : 0);   /* the shared INSERT / ENV bodies read the input layer's hot knob */
                        ui.hot_col = (uint8_t)(hot ? hot - 1 : 0);
                        draw(); draw();
                        snprintf(name, sizeof name, "%s_a%u_m%u_p%02u_h%u", pal[p].n, area, mode, pos, hot);
                        dump_frame(argv[1], name);
                        frames++;
                    }
                }
            }
        }
    }
    /* the same pages (reverb mode DELAY) with every value at its minimum and its maximum, and in the LEAN set (one page per area, the
     * set chip and no tabs), amber: UI rule 14 asks for min / default / max and for every set */
    {
        static const struct { const char *tag; unsigned lev, set; } ex[3] = { { "min", 0, 0 }, { "max", 127, 0 }, { "lean", 64, 1 } };
        palette_set(2);
        ux.style = ST_FLAT;
        for (unsigned e = 0; e < 3; e++)
            for (unsigned ai = 0; ai < sizeof areas / sizeof areas[0]; ai++) {
                unsigned area = areas[ai], count;
                context(); memset(&play_sets, 0, sizeof play_sets);
                play_sets.active = (uint8_t)ex[e].set;
                song.g[G_RTYPE] = FX_DELAY;
                count = uxl_view_ng(area);
                for (unsigned pos = 0; pos < count; pos++) {
                    char name[96];
                    context(); memset(&play_sets, 0, sizeof play_sets);
                    play_sets.active = (uint8_t)ex[e].set;
                    song.g[G_RTYPE] = FX_DELAY;
                    uxl.area = area;
                    uxl_group_set(area, uxl_view_at(area, pos));
                    set_levels(ex[e].lev);
                    uxl.hot_t = 0;
                    ui.hot_t = 0;
                    draw(); draw();
                    snprintf(name, sizeof name, "amber_%s_a%u_p%02u_h0", ex[e].tag, area, pos);
                    dump_frame(argv[1], name);
                    frames++;
                }
            }
    }
    /* the classic BUILD pages (SAVE family, MIXER, ...): rest only, every palette */
    for (unsigned p = 0; p < 3; p++) {
        palette_set(pal[p].idx);
        ux.style = ST_FLAT;
        for (unsigned pg = 0; pg < NPAGES; pg++)
            for (unsigned hot = 0; hot < (p ? 1u : 5u); hot++) {   /* amber also with each knob just turned */
                char name[96];
                context(); memset(&play_sets, 0, sizeof play_sets);
                song.g[G_RTYPE] = FX_DELAY;
                uxl.play = 0;
                ui.page = (uint8_t)pg;
                ui.hot_t = (uint8_t)(hot ? 40 : 0);
                ui.hot_col = (uint8_t)(hot ? hot - 1 : 0);
                if (PAGES[pg].graph == GR_MACROMAP) {            /* a macro with three routes, the second selected */
                    static const int id[3] = {P_ATK, P_DEC, P_SUS}, am[3] = {30, -20, 12};
                    for (unsigned j = 0; j < 3; j++) {
                        hp.macro[song.sel][0].route[j].ref = hp_track_ref(song.sel, id[j], 0xFFFF);
                        hp.macro[song.sel][0].route[j].amount = (int8_t)am[j];
                    }
                    hp_macro_sel = 0; hp_route_sel = 1;
                }
                ui.force = 1; ui_draw(); lcd_sync();
                ui.force = 1; ui_draw(); lcd_sync();
                snprintf(name, sizeof name, "%s_build_p%02u_h%u", pal[p].n, pg, hot);
                dump_frame(argv[1], name);
                frames++;
            }
    }
    /* SOUND: the BUILD pages of the EDIT family on each of the six engines (T1 switched), amber, each knob turned */
    {
        static const char *const en[6] = {"ANALOG", "PHYS", "SEM", "HADES", "DRONE", "ENSEMB"};
        palette_set(2);
        ux.style = ST_FLAT;
        for (unsigned e = 0; e < 6; e++) {
            unsigned ei = 0;
            for (unsigned i = 0; i < NENGINES; i++)
                if (!strncmp(ENGINES[i]->name, en[e], 3)) ei = i;
            for (unsigned pg = 0; pg < NPAGES; pg++) {
                if (PAGES[pg].fam != FAM_EDIT) continue;
                for (unsigned hot = 0; hot < 5; hot++) {
                    char name[96];
                    context(); memset(&play_sets, 0, sizeof play_sets);
                    uxl.play = 0; song.sel = 0;
                    set_engine_of(&trk[0], ei);
                    ui.msg_t = 0;                             /* (the load's HOLD [SAVE] UNDO: a message, not this rest frame) */
                    ui.page = (uint8_t)pg;
                    if (!page_visible(pg)) continue;
                    ui.hot_t = (uint8_t)(hot ? 40 : 0);
                    ui.hot_col = (uint8_t)(hot ? hot - 1 : 0);
                    ui.force = 1; ui_draw(); lcd_sync();
                    ui.force = 1; ui_draw(); lcd_sync();
                    snprintf(name, sizeof name, "amber_snd_e%u_p%02u_h%u", e, pg, hot);
                    dump_frame(argv[1], name);
                    frames++;
                }
            }
        }
    }
    /* overlays: the MENU (every tab), the confirm dialogs, amber, as the BUILD pages */
    {
        palette_set(2);
        ux.style = ST_FLAT;
        for (unsigned mt = 1; mt <= 3; mt++)
            for (unsigned sel = 0; sel < 3; sel++) {
                char name[96];
                context(); memset(&play_sets, 0, sizeof play_sets);
                uxl.play = 0; ui.hot_t = 0; ui.menu = (uint8_t)mt; ui.menu_sel = (uint8_t)sel;
                ui.force = 1; ui_draw(); lcd_sync();
                ui.force = 1; ui_draw(); lcd_sync();
                snprintf(name, sizeof name, "amber_menu_m%u_s%u", mt, sel);
                dump_frame(argv[1], name);
                frames++;
                ui.menu = 0;
            }
        for (unsigned cf = CF_CLEAR_SEQ; cf <= CF_CLEAR_MOTION; cf++) {
            char name[96];
            context(); memset(&play_sets, 0, sizeof play_sets);
            uxl.play = 0; ui.hot_t = 0; ui.menu = 0; ui.confirm = (uint8_t)cf; ui.confirm_trk = 0;
            ui.force = 1; ui_draw(); lcd_sync();
            ui.force = 1; ui_draw(); lcd_sync();
            snprintf(name, sizeof name, "amber_confirm_c%02u", cf);
            dump_frame(argv[1], name);
            frames++;
            ui.confirm = 0;
        }
    }
    printf("design C frames %u (rails: tests/uxl_rails_audit_test.c; device: NOT RUN)\n", frames);
    return 0;
}
