/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 bonszaimusic
 * The PRESETS strip (owner 2026-12-19): turning PRESETS shows the sound loaded, its engine and its neighbours in the list on the
 * lower half of the screen. It follows every detent, stays STRIP_MS after the last one while the page above goes on, then
 * the page is whole again; a button or another knob ends it at once. ALGORITHM picks the track and shows no strip.
 * In the device profile also: the LFO family's setup pages are in BUILD only, each behind its page (owner 2026-12-19).
 * PLAY and BUILD, driven through the web emulator's input path. */
#define FELUCCA_HOME_PERF 1
#define FELUCCA_PERF_HW 1
#define FELUCCA_PAIR_MORPH 1
#define FELUCCA_CPU2 0
#define CARAVEL_ACTION_BANKS 1
#define FELUCCA_RANDOM_MORPH 1
#define CARAVEL_SLIM 1
#define CARAVEL_STASIS_EXPAND 1
#define CARAVEL_REVERB_MINIMAL 1
#define CARAVEL_FORMAT2 1
#define CARAVEL_UX_LAYERS 1
#define CARAVEL_UX_EVOLVE 1
#define CARAVEL_ELASTIC_P1 1
#define CARAVEL_ELASTIC_PLAYABLE 1
#define CARAVEL_UX_CAPTURE 1
#define CARAVEL_STASIS2 1
#define CARAVEL_STASIS_SCOPE_V6 1
#define CARAVEL_UX_BUILD_FX_PLAY_STYLE 1
#include "../web/emu/felucca_web.c"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static uint32_t held, cases;
static void frame(void) { web_render(705); }
static void wait_ms(uint32_t ms) { uint32_t t = fm1_ms; while (fm1_ms - t < ms) frame(); }
static void down(uint32_t b) { held |= 1u << b; web_buttons(held); }
static void up(uint32_t b) { held &= ~(1u << b); web_buttons(held); }
static void turn(uint32_t r, int s) { web_enc(r, s); frame(); frame(); }
static void reset(int play)                                /* the mode as a player gets there: HOME held one second toggles it */
{
    held = 0; web_buttons(0); web_keys(0); wait_ms(1500);
    song.sel = 0; ui.msg_t = 0;
    if ((int)uxl.play != play) { down(B_HOME); wait_ms(1100); up(B_HOME); wait_ms(300); }
    assert((int)uxl.play == play && !ui.menu && !ui.confirm && !ui.layer);
    cases++;
}
static uint32_t half(uint32_t low)                         /* the screen's upper / lower half as a number */
{
    uint32_t h = 2166136261u, i;
    for (i = low * 120u * 240u; i < (low + 1u) * 120u * 240u; i++) h = (h ^ web_fb[i]) * 16777619u;
    return h;
}
#define RULE (web_fb[120u * 240u + 5u] == swap16(T_TEXT))    /* the strip's first row */
static void run(int play)
{
    uint32_t low0, one, two, total, at, i, e, k;
    reset(play); wait_ms(3000);
    low0 = half(1);
    at = preset_pos(&total);
    assert(!strip.on && !RULE && total > 2u);
    turn(EN_PRESET, 1); one = half(1);
    assert(strip.on && RULE && one != low0 && preset_pos(&total) == (at + 1u) % total);
    turn(EN_PRESET, 1); two = half(1);
    assert(two != one);                                   /* turned on at once: the strip names the new sound */
    turn(EN_PRESET, -1);
    assert(half(1) == one);                               /* and back: exactly as before */
    web_keys(1u << 5); wait_ms(200); web_keys(0);         /* a key plays: the strip stays (trying sounds) */
    assert(strip.on && half(1) == one);
    wait_ms(STRIP_MS - 600u);
    assert(strip.on && half(1) == one);
    wait_ms(700);
    assert(!strip.on && !RULE);
    cases++;
    turn(EN_PRESET, 1); assert(strip.on && RULE);          /* another knob ends it */
    turn(EN_K1, 1); wait_ms(50); assert(!strip.on && !RULE);
    turn(EN_PRESET, 1); assert(strip.on);                  /* a button ends it */
    down(B_EDIT); frame(); frame(); assert(!strip.on); up(B_EDIT); wait_ms(300);
    cases++;
    reset(play);
    for (i = 0; i < total; i++) {                         /* the whole list, across the engines and round its end */
        turn(EN_PRESET, 1);
        e = preset_at(preset_pos(&at), &k);
        assert(strip.on && RULE && (e == NENGINES || (e == TSEL->eng_req && k == TSEL->preset)));
    }
    cases++;
    reset(play);
    turn(EN_ALGO, 1); assert(song.sel == 1u && !strip.on);  /* ALGORITHM: the track */
    turn(EN_PRESET, 1); assert(strip.on);
    turn(EN_ALGO, -1); assert(song.sel == 0u && !strip.on);
    cases++;
}
#if UXL_BUILD_PAGE_SETS
static void lfo_setups(void)
{
    static const char *const WANT[] = {"MOD", "RANDOM", "JOURNEY", "SPRINGS", "SPRING", "PAIR"};
    uint8_t o[UXL_VIEW_CAP], list[NPAGES];
    uint32_t n, i, set;
    for (set = 0; set < 2u; set++) {                      /* PLAY, ALL and LEAN: no setup page */
        uxl.play = 1; play_sets.active = (uint8_t)set;
        n = uxl_view_order(UXL_MOVE, o);
        assert(n >= 5u);
        for (i = 0; i < n; i++) assert(o[i] < UXL_EXTRA_BASE);
    }
    play_sets.active = 0; uxl.play = 0;
    n = uxl_build_family(FAM_LFO, list);
    assert(n == 11u && str_eq(PAGES[list[0]].title, "LFO DEST"));
    for (i = 0; i < 6u; i++) assert(str_eq(PAGES[list[n - 6u + i]].title, WANT[i]));
    for (i = 0; i < n; i++)                               /* IN PLAY: not on the four setups */
        assert(uxl_build_member(UXL_MOVE, list[i]) == (i != 6u && i != 7u && i != 9u && i != 10u));
    cases++;
}
#endif
int main(void)
{
    web_nor_erase(); web_boot(); for (uint32_t i = 0; i < 1200; i++) web_render(44);
    web_keys(1u); frame(); web_keys(0); wait_ms(500);       /* (the intro closes with a key) */
    run(1);
    run(0);
#if UXL_BUILD_PAGE_SETS
    lfo_setups();
#endif
    printf("PRESETS strip: follows every detent, whole list, duration, ends by knob, button and track: PASS (%u cases)\n", (unsigned)cases);
    return 0;
}
