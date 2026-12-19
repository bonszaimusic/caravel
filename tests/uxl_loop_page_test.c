/* SPDX-License-Identifier: GPL-3.0-only */
/* Copyright (C) 2026 bonszaimusic */
/* PLAY's LOOP page on the real 240x240 Web firmware: SEQ tapped opens it, SEQ held only shows the actions (nothing is
 * cleared by holding), the four knobs, the keys D E G, the ways out. The engine side: capture_window_test.
 * Optional argv[1]: directory (already exists) for PPM frames. */
#define UXL_ENG_BG_TEST 1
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
#include "../web/emu/felucca_web.c"
#include <assert.h>
#include <stdio.h>

static const char *dir;
static void steps(unsigned ms) { while (ms--) web_ms(); }
static void press(unsigned b) { web_buttons(1u << b); steps(60); web_buttons(0); steps(300); }
static void hold(unsigned b, unsigned ms) { web_buttons(1u << b); steps(ms); }
static void let_go(void) { web_buttons(0); steps(300); }
static void key(unsigned k) { web_keys(1u << k); steps(260); web_keys(0); steps(240); }
static void turn(unsigned role, int n)
{
    for (int i = 0; i < (n < 0 ? -n : n); i++) { web_enc(role, n < 0 ? -1 : 1); steps(80); }
    steps(300);
}
static cap_view_t view(void) { cap_view_t v; cap_view(cap_selected(), &v); return v; }
/* the parameter knob k turns on the page on show, as uxl_knob finds it */
static int knob_ref(unsigned k, hp_ref_t *r)
{
    uxl_tg_t tg[4];
    if (uxl_group_now() >= UXL_EXTRA_BASE) {
        int ok;
        uxl_extra_enter(uxl_group_now());
        uxl.play = 0;
        ok = uxl_inter_ref(k, r);
        uxl.play = 1;
        return ok && hp_desc(*r);
    }
    uxl_group(uxl.area, uxl_group_now(), tg);
    *r = uxl_ref(&tg[k]);
    return hp_desc(*r) != 0;
}
static void frame(const char *name)
{
    char p[600];
    ui.msg_t = 0;
    ui.force = 1;
    steps(120);
    if (!dir) return;
    snprintf(p, sizeof p, "%s/%s.ppm", dir, name);
    const uint16_t *fb = web_screen();
    FILE *f = fopen(p, "wb");
    assert(f);
    fprintf(f, "P6\n240 240\n255\n");
    for (int i = 0; i < 240 * 240; i++) {
        uint16_t c = (uint16_t)((fb[i] >> 8) | (fb[i] << 8));
        unsigned char q[3] = {(unsigned char)((c >> 11) << 3), (unsigned char)(((c >> 5) & 63) << 2), (unsigned char)((c & 31) << 3)};
        fwrite(q, 1, 3, f);
    }
    fclose(f);
}
int main(int argc, char **argv)
{
    cap_view_t v;
    uint32_t ln, area;
    dir = argc > 1 ? argv[1] : 0;
    web_nor_erase();
    web_boot();
    web_test_build();
    steps(2800);
    web_master(700);
    uxl.play = 1;
    ui.force = 1;
    steps(600);
    area = uxl.area;

    press(B_SEQ);
    assert(uxl.loop && !uxl.loop_card && uxl_lp_here());
    frame("stopped");
    press(B_PLAY);
    frame("playing");
    turn(EN_K1, 1);                                       /* no loop: K1 is the next take's length */
    assert(cap_li[cap_selected()] == 2u);
    key(7); key(9); key(11); key(12);
    frame("live");
    steps(2500);
    key(7); key(14);
    press(B_REC);
    v = view();
    assert(v.st == 1u && v.ln && v.bars == 4u && !v.wl && !v.fr && !v.rot);
    ln = v.ln;
    frame("loop");

    turn(EN_K3, 1);                                       /* FROM without a part: nothing */
    assert(view().fr == 0u);
    turn(EN_K1, -1);
    assert(view().wl == 4u && view().ln == ln);           /* 2 of 4 bars; the take keeps every note */
    turn(EN_K3, 1);
    assert(view().fr == 4u);
    turn(EN_K3, 9);
    assert(view().fr == 8u);                              /* the part stays inside the loop */
    turn(EN_K1, -9);
    assert(view().wl == 1u);                              /* down to 1/4 bar */
    turn(EN_K4, 1);
    assert(view().rot == 1u);                             /* ROTATE: an eighth later */
    turn(EN_K4, -1);
    turn(EN_K4, -1);
    assert(view().rot == 31u);                            /* round: an eighth earlier of 4 bars */
    turn(EN_K4, 1);
    turn(EN_K4, 1);
    turn(EN_K4, 1);
    turn(EN_K4, 1);
    assert(view().rot == 3u);
    turn(EN_K2, 3);
    assert(view().requested == 3u);
    steps(2400);
    frame("window");
    turn(EN_K2, -9);
    turn(EN_K1, 9);
    steps(2400);
    frame("rotated");
    turn(EN_K4, -1);
    turn(EN_K4, -1);
    turn(EN_K4, -1);
    v = view();
    assert(!v.wl && !v.fr && !v.rot && v.ln == ln);        /* all of it again */

    hold(B_SEQ, 2000);                                    /* held: the actions, and nothing happens to the loop */
    v = view();
    assert(uxl.loop_card && v.st == 1u && v.ln == ln);
    assert(uxl_swallow(action_keys[0]) && uxl_swallow(action_keys[3]));
    frame("card");
    let_go();
    v = view();
    assert(uxl.loop && !uxl.loop_card && v.st == 1u && v.ln == ln);

    hold(B_SEQ, 500); key(action_keys[0]); let_go();      /* D: pause, again: run */
    assert(view().st == 2u);
    hold(B_SEQ, 500); key(action_keys[0]); let_go();
    assert(view().st == 1u);
    hold(B_SEQ, 500); key(action_keys[2]); let_go();      /* F is free */
    assert(view().st == 1u && view().ln == ln);
    hold(B_SEQ, 500); key(action_keys[3]); let_go();      /* G: clear */
    assert(view().ln == 0u && uxl.loop);
    frame("cleared");
    hold(B_SEQ, 500); key(action_keys[1]); let_go();      /* E: back */
    assert(view().ln == ln);

    {   /* SELECT only turns between LOOP and VARY (uxl_loop_vary_test): the page stays, the one below does not turn */
        const uint32_t group = uxl_group_now();
        turn(EN_SELECT, 3);
        assert(uxl.loop_pg == 1u);
        turn(EN_SELECT, -5);
        assert(uxl.loop && !uxl.loop_pg && uxl.area == area && uxl_group_now() == group);
    }
    {   /* LFO held has nothing to do here: the page stays, D..G play, a turn stays, and letting go changes no page */
        hold(B_LFO, 600);
        assert(uxl_lp_here() && uxl.loop && !uxl_lfo_down() && !uxl_swallow(action_keys[0]));
        turn(EN_K4, 1);
        assert(view().rot == 1u);
        let_go();
        assert(view().rot == 1u && uxl.loop && uxl.area == area && view().ln == ln);
        turn(EN_K4, -1);
        assert(!view().rot);
        hold(B_LFO, 600); let_go();                       /* held only: no jump to the LFO page */
        assert(uxl.loop && uxl.area == area);
    }
    press(B_SEQ);                                         /* tapped again: stays */
    assert(uxl.loop && view().st);
    press(B_HOME);                                        /* HOME closes; no levels screen */
    assert(!uxl.loop && !uxl.lvl && uxl.area == area);
    hold(B_SEQ, 600);                                     /* held on another page: only while held */
    assert(uxl.loop_card && uxl_lp_here());
    let_go();
    assert(!uxl.loop && !uxl.loop_card && !uxl_lp_here() && view().ln == ln);
    hold(B_REC, 600);                                     /* REC held shows the loop, and takes nothing when let go */
    assert(uxl.cap_view && uxl_lp_here());
    turn(EN_K1, -1);
    assert(view().wl);
    let_go();
    assert(!uxl.cap_view && !uxl_lp_here() && view().ln == ln);
    press(B_SEQ);
    press(B_ENV);                                         /* another area's button goes there */
    assert(!uxl.loop && uxl.area != area);
    frame("env");
    press(B_SEQ);
    press(B_ENV);                                         /* .. and its own button only closes the page */
    assert(!uxl.loop);
    {   /* ARP and GLO have no verbs: no key row, D..G play. A turn with LFO held is MOMENTARY there too, on every group:
         * it goes back when LFO is let go. A sound page keeps LFO's verbs. A hold is no page change anywhere. */
        static const uint8_t QUIET[2] = {B_ARP, B_GLO};
        for (unsigned i = 0; i < 2u; i++) {
            press(QUIET[i]);
            area = uxl.area;
            hold(B_LFO, 600);
            assert(!uxl_lfo_down() && uxl_lfo_mom() && uxl.area == area);
            for (unsigned j = 0; j < 4u; j++) {                   /* D E F G: notes, not verbs */
                assert(!uxl_swallow(action_keys[j]));
                web_buttons(1u << B_LFO); web_keys(1u << action_keys[j]); steps(120);
                assert(kb_note[action_keys[j]] != KB_SILENT);
                web_keys(0); steps(120);
            }
            let_go();
            assert(uxl.area == area && !uxl.mom);
            uint32_t seen[6], groups = 0;
            for (unsigned g = 0; g < 6u; g++, turn(EN_SELECT, 1)) {
                hp_ref_t r[2];
                int32_t was[2];
                unsigned kk[2], n = 0;
                const uint32_t now = uxl_group_now();
                int again = 0;
                for (unsigned q = 0; q < groups; q++) again |= seen[q] == now;
                if (again) continue;
                seen[groups] = now;
                for (unsigned k = 0; k < 4u && n < 2u; k++)
                    if (knob_ref(k, &r[n])) { kk[n] = k; was[n] = hp_get(r[n]); n++; }
                assert(n == 2u);
                hold(B_LFO, 300);
                for (unsigned k = 0; k < 2u; k++) {
                    const param_desc_t *d = hp_desc(r[k]);
                    web_buttons(1u << B_LFO); turn(EN_K1 + kk[k], was[k] > (d->min + d->max) / 2 ? -3 : 3);
                    assert(hp_get(r[k]) != was[k]);
                }
                assert(uxl.mom && uxl.area == area);
                let_go();
                for (unsigned k = 0; k < 2u; k++)
                    assert(hp_get(r[k]) == was[k]);
                assert(!uxl.mom && uxl.area == area && uxl_group_now() == now);
                groups++;
            }
            assert(groups >= 2u);
        }
        {   /* GLO LEVEL (MIX's second group, after CLOCK): the four knobs are the four tracks' LEVEL, four entries of the
             * journal; all four go back */
            int32_t was[4];
            press(B_GLO);
            for (unsigned g = 0; g < 6u && uxl_group_now() != 1u; g++) turn(EN_SELECT, 1);
            assert(uxl.area == UXL_MIX && uxl_group_now() == 1u);
            for (unsigned t = 0; t < 4u; t++) was[t] = trk[t].p[P_LEVEL];
            hold(B_LFO, 300);
            for (unsigned t = 0; t < 4u; t++) { web_buttons(1u << B_LFO); turn(EN_K1 + t, -4); }
            for (unsigned t = 0; t < 4u; t++) assert(trk[t].p[P_LEVEL] < was[t]);
            assert(uxl.mom == 15u);
            let_go();
            for (unsigned t = 0; t < 4u; t++) assert(trk[t].p[P_LEVEL] == was[t]);
            assert(!uxl.mom && uxl.area == UXL_MIX);
            turn(EN_K2, -2);                                     /* without LFO: the turn stays */
            assert(trk[1].p[P_LEVEL] < was[1]);
            turn(EN_K2, 2);
            assert(trk[1].p[P_LEVEL] == was[1]);
        }
        press(B_ENV);
        area = uxl.area;
        hold(B_LFO, 600);
        assert(uxl_lfo_down() && uxl_swallow(action_keys[0]));
        let_go();
        assert(uxl.area == area);
        press(B_LFO);                                     /* a tap still goes to LFO */
        assert(uxl.area == UXL_MOVE);
    }
    {   /* SAVE > PROJECT, INIT: a new project has no loop, nothing to undo and nothing played before it for REC */
        press(B_SEQ);
        assert(view().ln);
        press(B_SAVE);
        for (unsigned i = 0; i < 8u && cur_page()->id[3] != G_SAVE; i++) turn(EN_SELECT, -1);
        turn(EN_K2, 1);
        press(B_OCTUP);
        assert(ui.confirm == CF_INIT_PROJECT);
        press(B_OCTUP);
        steps(600);
        assert(!ui.confirm && !view().ln && !view().st);
        press(B_SEQ);
        frame("init");
        hold(B_SEQ, 500); key(action_keys[1]); let_go();  /* E: undo finds nothing */
        assert(!view().ln);
        press(B_PLAY);
        steps(600);
        press(B_REC);
        assert(!view().ln);
    }
    {   /* STOP in the middle of a loop, PLAY: what was over stays over, what still sounded there sounds again */
        uint32_t on[3], off[3], note[3], n = 0, len, ln;
        web_nor_erase();
        web_boot();
        web_test_build();
        steps(2800);
        uxl.play = 1;
        song.sel = 0;
        cap_forget();
        if (song.playing) press(B_PLAY);
        press(B_PLAY);
        key(7); key(9);
        web_keys(1u << 12); steps(1300); web_keys(0);         /* a long one */
        steps(700);
        press(B_REC);
        ln = cap_ln[0];
        len = CAP_U(cap_len[0]);
        for (uint32_t j = 0; j < ln; j++)
            if (cap_loop[0][j].vel) {
                assert(n < 3u);
                note[n] = cap_loop[0][j].note; on[n] = cap_loop[0][j].t;
                for (uint32_t k = 1; k < ln; k++) {
                    const cap_ev_t *e = &cap_loop[0][(j + k) % ln];
                    if (!e->vel && e->note == note[n]) { off[n] = e->t; break; }
                }
                n++;
            }
        assert(n == 3u);
        for (unsigned run = 0; run < 2u; run++) {
            /* run 0: stopped inside the longest note; run 1: stopped in the silence behind it */
            uint32_t l = 0, at, heard = 0, want = 0, held[4];
            for (uint32_t j = 1; j < n; j++)
                if (((off[j] - on[j]) & (len - 1u)) > ((off[l] - on[l]) & (len - 1u))) l = j;
            at = (run ? off[l] + 200u : on[l] + (((off[l] - on[l]) & (len - 1u)) / 2u)) & (len - 1u);
            press(B_PLAY);
            assert(!song.playing && cap_st[0] == 2u && cap_wait[0]);
            cap_pph[0] = at << 4;
            /* the notes that start before the pass ends, or are sounding at the place it goes on from */
            for (uint32_t j = 0; j < n; j++)
                if (((at - on[j]) & (len - 1u)) < ((off[j] - on[j]) & (len - 1u))) want |= 1u << j;
            cap_p_fired_max = 0;
            web_buttons(1u << B_PLAY);
            for (unsigned i = 0; i < 90u; i++) {
                web_ms();
                for (uint32_t j = 0; j < n; j++)
                    if (cap_held[0][note[j] >> 5] & (1u << (note[j] & 31u))) heard |= 1u << j;
            }
            web_buttons(0);
            assert(song.playing && cap_st[0] == 1u && heard == want && cap_p_fired_max <= 1u);
            /* the place went on from where it stood, and the next pass is whole */
            assert(((CAP_U(perf_bars_q16 - cap_o[0]) - at) & (len - 1u)) < 400u);
            memset(held, 0, sizeof held);
            heard = 0;
            for (unsigned i = 0; i < 9000u; i++) {
                web_ms();
                for (uint32_t j = 0; j < n; j++)
                    if (cap_held[0][note[j] >> 5] & ~held[note[j] >> 5] & (1u << (note[j] & 31u))) heard |= 1u << j;
                memcpy(held, cap_held[0], sizeof held);
            }
            assert(heard == 7u);
        }
    }
    puts("uxl_loop_page: OK");
    return 0;
}
