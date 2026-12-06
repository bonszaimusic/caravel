/* SPDX-License-Identifier: GPL-3.0-only */
/* The shared fixture of the matrix tests of the rest-UI packages (#57 ARP / MIX / SEQ / CAPTURE, #58 SAVE / SYSTEM / overlays):
 * the real 240x240 Web firmware in the production profile (shared pages, FX V2, track rails, SHIMMER off), the CHECK counter
 * and the helpers to drive it (context, draw, the real encoders and keys). Included once by a test that has main(). */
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
#define CARAVEL_FX_ARCH_V2 1
#define CARAVEL_SHIMMER_OFF 1
#define CARAVEL_TRACK_RAILS 1
#define UXL_RAIL_STATS 1
#include "../web/emu/felucca_web.c"
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <math.h>
#if !UXL_SPACE_PLAY_B
#error "the matrix tests require the actual B renderer"
#endif
static unsigned fails, checks;
#define CHECK(c, ...) do { checks++; if (!(c)) { fails++; if (fails < 60u) { printf("FAIL %s:%d ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } } while (0)
static FILE *rep;
#define REP(...) do { if (rep) fprintf(rep, __VA_ARGS__); } while (0)
/* PLAY with every page of every area shown (the ALL set) */
static void mx_context(void)
{
    ui.home = ui.menu = ui.confirm = ui.layer = 0; ui.msg_t = ui.help_t = 0;
    uxl.play = 1; uxl.inter = uxl.hot_t = uxl.pv = uxl.cap_view = uxl.lvl = 0; ui.hot_t = 0;
    fm1_in.buttons = 0; fm1_in.notes = 0;
    uxl.area = UXL_SOUND; pl_committed.profile = PL_FULL; song.sel = 0;
    memset(&play_sets, 0, sizeof play_sets);
}
static void mx_draw(void) { ui.force = 1; uxl_draw_play(); lcd_sync(); }
static void mx_build_draw(void) { ui.force = 1; ui_draw(); lcd_sync(); }
