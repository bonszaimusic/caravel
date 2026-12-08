/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 bonszaimusic
 * The LOOP page's play window and rotation on the real capture engine: which loop note sounds at every block, when a change takes
 * over, where an overdub lands, and that a whole loop that is not rotated plays as it always did. */
#define FELUCCA_CPU2 0
#define CARAVEL_UX_CAPTURE 1
#define UI_TEST_NO_MAIN 1
#include <stdint.h>
static void action_refresh(void);
static void action_dispatch(uint32_t keys);
#include "ui_harness.h"
#if CARAVEL_ACTION_BANKS
#include "../experiments/action-banks/action_control.c"
#endif

static unsigned failures;
#define REQUIRE(s, expr) do { int pass = !!(expr); printf("capture window: %s: %s\n", s, pass ? "PASS" : "FAIL"); failures += !pass; } while (0)

#define BAR 4096u                     /* 1/4096 bar, the events' unit */
#define STEP 64u                      /* one test block */
static void fresh(void)
{
    ui_power_on(); hp_init();
    for (unsigned i = 0; i < NTRK; i++) {
        cap_wipe(i); cap_li[i] = 1u;
        cap_wl[i] = cap_fr[i] = cap_rot[i] = cap_wla[i] = cap_fra[i] = cap_rota[i] = 0; cap_bf[i] = 0;
        set_engine_of(&trk[i], 0); apply_preset_to(&trk[i], 0);
        trk[i].engine = trk[i].eng_req; trk[i].p[P_VOICE] = V_POLY;
        trk[i].p[P_CHRD] = CH_OFF; trk[i].p[P_CSRC] = 0; trk[i].p[P_QUANT] = QN_OFF;
        trk[i].p[P_LATCH] = LT_OFF; trk[i].p[P_AMODE] = 0;
    }
    harmony_on = 0; song.playing = 1; song.sel = 0;
    cap_clock_prev = 0; cap_clock_wrapped = 0; cap_bar_seen = 0;
    perf_bars_q16 = perf_bars_rem = 0;
}
/* four bars, a note on every beat: note 48 + beat, from 64 to 512 units into the beat */
static void four_bars(void)
{
    unsigned n = 0;
    for (unsigned b = 0; b < 16u; b++) {
        cap_loop[0][n++] = (cap_ev_t){b * 1024u + STEP, 48u + b, 100};
        cap_loop[0][n++] = (cap_ev_t){b * 1024u + 512u, 48u + b, 0};
    }
    cap_ln[0] = (uint8_t)n; cap_len[0] = 4u << 16; cap_o[0] = 0; cap_st[0] = 1; cap_last[0] = -1;
}
static int sounding(void)
{
    int found = -1, count = 0;
    for (int n = 0; n < 128; n++)
        if (cap_held[0][n >> 5] & (1u << (n & 31))) { found = n; count++; }
    return count > 1 ? -2 : found;
}
static void at(uint32_t units) { perf_bars_q16 = units << 4; cap_tick(); }
/* the note expected at a stored position */
static int note_at(uint32_t pos) { return pos % 1024u >= STEP && pos % 1024u < 512u ? 48 + (int)(pos / 1024u) : -1; }
/* run from..to and compare with expect(t) */
static unsigned run(uint32_t from, uint32_t to, uint32_t (*expect)(uint32_t))
{
    unsigned bad = 0;
    for (uint32_t t = from; t < to; t += STEP) {
        at(t);
        if (sounding() != note_at(expect(t))) bad++;
    }
    return bad;
}
static uint32_t whole(uint32_t t) { return t % (4u * BAR); }
static uint32_t bar3(uint32_t t) { return 2u * BAR + t % BAR; }
static uint32_t beat(uint32_t t) { return 2u * BAR + 1024u + t % 1024u; }
/* heard n eighths of a bar later than stored */
static uint32_t late3(uint32_t t) { return (t + 4u * BAR - 3u * 512u) % (4u * BAR); }
static uint32_t early1(uint32_t t) { return (t + 512u) % (4u * BAR); }
static uint32_t bar3_late2(uint32_t t) { return 2u * BAR + t % BAR - 1024u; }
/* one bar from half a bar in: bar 1's second half and bar 2's first, each at its own half of the clock's bar */
static uint32_t half_in(uint32_t t) { return t % BAR >= 2048u ? t % BAR : BAR + t % BAR; }

static void set(uint32_t op, uint32_t v) { cap_post(op, 0, v); cap_commands(); }

int main(void)
{
    fresh(); four_bars();
    REQUIRE("the whole loop plays every note in its place, over three passes", !run(0, 12u * BAR, whole));

    /* PLAY 1 BAR from bar 3, chosen in the middle of a bar: the loop goes on until the bar line */
    fresh(); four_bars();
    run(0, BAR + 1024u, whole);
    set(CAP_OP_PLAY, 3); set(CAP_OP_FROM, 8);
    REQUIRE("a chosen window waits for the bar line", !run(BAR + 1024u, 2u * BAR, whole));
    REQUIRE("from the bar line only bar 3 plays, over and over", !run(2u * BAR, 9u * BAR, bar3));
    set(CAP_OP_PLAY, 0);
    run(9u * BAR, 10u * BAR, bar3);
    REQUIRE("back to the whole loop it is where it would have been", !run(10u * BAR, 18u * BAR, whole));

    /* one beat: the stutter */
    fresh(); four_bars();
    set(CAP_OP_PLAY, 1); set(CAP_OP_FROM, 9);
    run(0, BAR, whole);
    REQUIRE("a quarter bar repeats one beat", !run(BAR, 5u * BAR, beat));

    /* ROTATE: eighths of a bar, from the next bar line */
    fresh(); four_bars();
    set(CAP_OP_ROTATE, 3);
    REQUIRE("a rotation waits for the bar line", !run(0, BAR, whole));
    REQUIRE("rotated by three eighths every note comes that much later", !run(BAR, 9u * BAR, late3));
    set(CAP_OP_ROTATE, 31);
    run(9u * BAR, 10u * BAR, late3);
    REQUIRE("the last step of the turn is one eighth early", !run(10u * BAR, 14u * BAR, early1));
    set(CAP_OP_ROTATE, 32);
    run(14u * BAR, 15u * BAR, early1);
    REQUIRE("all the way round is as recorded again", !cap_rot[0] && !run(15u * BAR, 23u * BAR, whole));
    set(CAP_OP_ROTATE, 3);
    run(23u * BAR, 25u * BAR + 9u * 1024u, late3);
    at(25u * BAR + 9u * 1024u);
    cap_pause(0);
    perf_bars_q16 += 5u << 16;
    cap_resume(0);
    {
        uint32_t x, p = cap_pos(perf_bars_q16 - cap_o[0], 4u * BAR, 0, 0, 3, 0, &x);
        REQUIRE("a rotated loop goes on where it paused", p == late3(25u * BAR + 9u * 1024u));
    }

    /* the part is cut out of the rotated loop */
    fresh(); four_bars();
    set(CAP_OP_PLAY, 3); set(CAP_OP_FROM, 8); set(CAP_OP_ROTATE, 2);
    run(0, BAR, whole);
    REQUIRE("one bar of a loop rotated by a beat", !run(BAR, 6u * BAR, bar3_late2));

    /* an overdub on a rotated loop is stored where it comes back at the moment it was played */
    fresh(); four_bars();
    cap_tt[0] = 0; cap_taken_serial[0] = cap_serial[0];
    set(CAP_OP_ROTATE, 3);
    run(0, 6u * BAR, whole);                                  /* (the expectation is not checked here) */
    perf_bars_q16 = (6u * BAR + 2000u) << 4; cap_put(0, 90, 80);
    perf_bars_q16 = (6u * BAR + 2300u) << 4; cap_put(0, 90, 0);
    perf_bars_q16 = (6u * BAR + 2400u) << 4;
    {
        uint32_t over = 0, ons = cap_take(0, 2, &over), on = 0, off = 0;
        for (unsigned k = 0; k < cap_ln[0]; k++)
            if (cap_loop[0][k].note == 90) { if (cap_loop[0][k].vel) on = cap_loop[0][k].t; else off = cap_loop[0][k].t; }
        REQUIRE("overdub on a rotated loop", ons == 1 && over && on == late3(6u * BAR + 2000u) && off == late3(6u * BAR + 2300u));
        REQUIRE("overdub keeps the rotation", cap_rot[0] == 3 && cap_rota[0] == 3);
    }

    /* the window's own limits */
    REQUIRE("FROM stays inside the loop", cap_from_fit(15, 3, 4u * BAR) == 12);
    REQUIRE("FROM keeps its beat at any window", cap_from_fit(7, 3, 4u * BAR) == 7 && cap_from_fit(7, 2, 4u * BAR) == 7);

    /* FROM half a bar in: another PLAY, the whole loop and back, it is still there */
    fresh(); four_bars();
    set(CAP_OP_PLAY, 1); set(CAP_OP_FROM, 2);
    set(CAP_OP_PLAY, 3);
    run(0, BAR, whole);
    REQUIRE("a bar from the middle of a bar: every note stays on its place in the bar", !run(BAR, 6u * BAR, half_in));
    REQUIRE("a longer PLAY keeps FROM", cap_fr[0] == 2 && cap_fra[0] == 2);
    set(CAP_OP_PLAY, 0);
    run(6u * BAR, 8u * BAR, half_in);
    REQUIRE("the whole loop plays from nowhere, FROM is remembered", cap_fra[0] == 0 && cap_fr[0] == 2);
    set(CAP_OP_PLAY, 3);
    run(8u * BAR, 9u * BAR, whole);
    REQUIRE("back to a part: FROM as before", cap_fra[0] == 2);
    set(CAP_OP_PLAY, 5); set(CAP_OP_FROM, 12); set(CAP_OP_PLAY, 6);
    cap_pause(0); cap_set_apply(0, perf_bars_q16);
    REQUIRE("a window that would pass the end is held back, for as long as it would",
            cap_fr[0] == 12 && cap_from_fit(cap_fr[0], 4, 4u * BAR) == 8 && cap_from_fit(cap_fr[0], 3, 4u * BAR) == 12);
    fresh(); four_bars();
    set(CAP_OP_PLAY, 7);
    REQUIRE("a window as long as the loop or longer is the whole loop", cap_wl[0] == 0);

    /* the bar grid: bar 1 starts at the bar line nearest to the take's origin */
    REQUIRE("origin early in a bar: that bar is bar 1", cap_grid_off(1000, 4u * BAR) == 1000);
    REQUIRE("origin late in a bar: the next bar is bar 1", cap_grid_off(3500, 4u * BAR) == 4u * BAR - 596u);

    /* a take in the middle of a bar: the grid is kept, the stored notes are as before */
    fresh();
    cap_li[0] = 1;                                            /* 2 bars */
    perf_bars_q16 = (3u * BAR + 100u) << 4; cap_put(0, 60, 90);
    perf_bars_q16 = (3u * BAR + 600u) << 4; cap_put(0, 60, 0);
    perf_bars_q16 = (4u * BAR + 700u) << 4;
    {
        uint32_t over = 0, ons = cap_take(0, 2, &over);
        REQUIRE("take: one note", ons == 1 && !over);
        REQUIRE("take: stored against the moment of REC, as before",
                cap_loop[0][0].t == ((3u * BAR + 100u) - (4u * BAR + 700u - 2u * BAR)) && cap_o[0] == perf_bars_q16);
        REQUIRE("take: where in the bar the loop started", cap_bf[0] == 700);
    }

    /* an overdub while only bar 3 plays lands in bar 3 */
    fresh(); four_bars();
    cap_tt[0] = 0; cap_taken_serial[0] = cap_serial[0];
    set(CAP_OP_PLAY, 3); set(CAP_OP_FROM, 8);
    run(0, 6u * BAR, whole);                                  /* (the expectation is not checked here) */
    perf_bars_q16 = (6u * BAR + 2000u) << 4; cap_put(0, 90, 80);
    perf_bars_q16 = (6u * BAR + 2300u) << 4; cap_put(0, 90, 0);
    perf_bars_q16 = (6u * BAR + 2400u) << 4;
    {
        uint32_t over = 0, ons = cap_take(0, 2, &over), on = 0, off = 0;
        for (unsigned k = 0; k < cap_ln[0]; k++)
            if (cap_loop[0][k].note == 90) { if (cap_loop[0][k].vel) on = cap_loop[0][k].t; else off = cap_loop[0][k].t; }
        REQUIRE("overdub in a window", ons == 1 && over && on == 2u * BAR + 2000u && off == 2u * BAR + 2300u);
        REQUIRE("overdub keeps the length and the window", cap_len[0] == 4u << 16 && cap_wla[0] == 3);
    }
    /* a note held across the window's turn ends with the window */
    perf_bars_q16 = (7u * BAR + 4000u) << 4; cap_put(0, 91, 80);
    perf_bars_q16 = (8u * BAR + 200u) << 4; cap_put(0, 91, 0);
    perf_bars_q16 = (8u * BAR + 300u) << 4;
    {
        uint32_t over = 0, on = 0, off = 0;
        (void)cap_take(0, 2, &over);
        for (unsigned k = 0; k < cap_ln[0]; k++)
            if (cap_loop[0][k].note == 91) { if (cap_loop[0][k].vel) on = cap_loop[0][k].t; else off = cap_loop[0][k].t; }
        REQUIRE("held over the turn", on == 2u * BAR + 4000u && off == 3u * BAR - 1u);
    }

    /* a new take starts plain */
    cap_wipe(0);
    perf_bars_q16 = (9u * BAR) << 4; cap_put(0, 62, 90);
    perf_bars_q16 = (9u * BAR + 100u) << 4; cap_put(0, 62, 0);
    {
        uint32_t over = 0;
        (void)cap_take(0, 1, &over);
        REQUIRE("a new take plays whole and as recorded", !cap_wl[0] && !cap_wla[0] && !cap_rot[0] && !cap_rota[0] && !cap_fr[0]);
    }
    /* a project from the time of SPEED: it loads and plays as recorded; ROTATE is kept, and held inside the loop */
    {
        uint8_t r[CAP_REC_HEAD + 8u] = {0, 2, 4, 0, 0, 2};
        const uint32_t on = 100u | 60u << 18 | 90u << 25, off = 600u | 60u << 18;
        memcpy(r + CAP_REC_HEAD, &on, 4);
        memcpy(r + CAP_REC_HEAD + 4u, &off, 4);
        REQUIRE("a record with a speed is still one", cap_record_size(r, sizeof r) == sizeof r);
        fresh(); cap_import(r);
        REQUIRE("its speed is dropped, not rotated", !cap_rot[0] && !cap_rota[0]);
        r[5] = 0; r[10] = 35;
        fresh(); cap_import(r);
        REQUIRE("a rotation is held inside the loop", cap_rot[0] == 3 && cap_rota[0] == 3);
        {
            uint8_t out[CAP_REC_MAX * NTRK];
            uint32_t skipped, n = cap_export(out, sizeof out, &skipped);
            REQUIRE("and written back", n == sizeof r && out[5] == 0 && out[10] == 3);
        }
    }
    printf("capture window: failures=%u\n", failures);
    return failures != 0;
}
