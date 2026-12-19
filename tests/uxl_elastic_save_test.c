/* SPDX-License-Identifier: GPL-3.0-only */
/* ELASTIC's springs go with the project, with RESTORE LAST and in the loop trailer of the USB backup. */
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
#include <stdlib.h>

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
/* the parameter knob k turns on the page on show, as uxl_knob finds it (the extra pages: as BUILD edits it) */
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
static int sprung_knob(unsigned k)              /* knob k of the page on show turns a parameter a spring can take, on track 1 */
{
    hp_ref_t r;
    return knob_ref(k, &r) && r.kind == HP_TRACK && hp_owner(r) == 0u &&
           hp_elastic_p1_ref_target(hp_track_ref(0, hp_tid(r), 0), 0);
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
/* the four springs bound on a track, as text: parameter, PULL, RETURN, RANGE, BOUNCE */
typedef struct { unsigned on, valid, free_, bg, row, id[4], pull[4], back[4], range[4], bounce[4]; } snap_t;
static snap_t snap(unsigned t)
{
    snap_t s;
    memset(&s, 0, sizeof s);
    s.on = hp_el1_track[t].on;
    if (!s.on) return s;
    s.valid = hp_er_track[t].valid; s.free_ = hp_el_free_track[t]; s.bg = (uxl.el_bg >> t) & 1u; s.row = hp_el1_track[t].row;
    for (unsigned k = 0; k < 4u; k++) {
        if (!(s.valid & (1u << k))) continue;
        s.id[k] = hp_er_track[t].id[k]; s.pull[k] = hp_el_stimes[t][k].pull; s.back[k] = hp_el_stimes[t][k].back;
        s.range[k] = hp_el_scfg[t][k].range; s.bounce[k] = hp_el_stimes[t][k].bounce;
    }
    return s;
}
static int same(snap_t a, snap_t b) { return !memcmp(&a, &b, sizeof a); }
/* how far spring k of a track gets from its value within 5 s */
static int32_t swings(unsigned t, unsigned k)
{
    int32_t lo = 0, hi = 0;
    for (unsigned i = 0; i < 5000u; i++) {
        web_ms();
        int32_t x = hp_er_track[t].spring[k].x;
        if (x < lo) lo = x;
        if (x > hi) hi = x;
    }
    return hi - lo;
}
/* turns of up to n different spring parameters of the selected track, each with its own PULL */
static unsigned springs(unsigned n)
{
    unsigned got = 0;
    for (unsigned id = 0; id < P_COUNT && got < n; id++) {
        hp_ref_t r = hp_track_ref(song.sel, id, 0);
        if (!track_desc(&trk[song.sel], id) || !uxl_el_turn(r, 1)) continue;
        uxl_el_setup_turn_ex(0, (int32_t)(5u * (got + 1u)), 0, 0);       /* PULL of the spring just touched */
        got++;
    }
    return got;
}
/* runs until the queued launch is through; where every note of the loop starts, counted from the launch's bar line */
typedef struct { unsigned n; int32_t at[64]; uint32_t bar; } fired_t;
static fired_t launch_and_listen(unsigned slot, unsigned ms)
{
    fired_t f;
    uint32_t launched = 0, held[4];
    memset(&f, 0, sizeof f);
    assert(!project_pattern_queue(slot));
    memcpy(held, cap_held[0], sizeof held);
    for (unsigned i = 0; i < 20000u && ms; i++) {
        web_ms();
        if (!launched && !LAUNCH_STATE.live_pending) {
            launched = 1;
            memset(held, 0, sizeof held);
            f.bar = cap_zero;
            cap_p_fired_max = 0;
        }
        if (launched) {
            ms--;
            for (unsigned w = 0; w < 4u; w++)
                if ((cap_held[0][w] & ~held[w]) && f.n < 64u) f.at[f.n++] = (int32_t)(perf_bars_q16 - f.bar);
        }
        memcpy(held, cap_held[0], sizeof held);
    }
    assert(launched);
    return f;
}
/* every note heard is one of the loop's, at its place on the launch's bar grid; none is missing after `from` */
static void on_the_grid(fired_t f, uint32_t from)
{
    const uint32_t len = cap_len[0], grid = cap_grid_origin(0);
    unsigned want = 0;
    /* (a note taken just ahead of the bar sounds as the loop starts: not counted) */
    while (f.n && f.at[0] < 100) {
        unsigned plain = 0;
        for (unsigned j = 0; j < cap_ln[0]; j++)
            if (cap_loop[0][j].vel && (((uint32_t)f.at[0] - ((uint32_t)cap_loop[0][j].t << 4) - grid) & (len - 1u)) < 200u) plain = 1;
        if (plain) break;
        memmove(f.at, f.at + 1, --f.n * sizeof f.at[0]);
    }
    assert(f.n);
    for (unsigned j = 0; j < cap_ln[0]; j++) {
        const uint32_t t = (((uint32_t)cap_loop[0][j].t << 4) + grid) & (len - 1u);
        if (!cap_loop[0][j].vel) continue;
        for (uint32_t at = t; at <= (uint32_t)f.at[f.n - 1] + 200u; at += len)
            if (at >= from) want++;
    }
    for (unsigned i = 0; i < f.n; i++) {
        unsigned hit = 0;
        for (unsigned j = 0; j < cap_ln[0]; j++)
            if (cap_loop[0][j].vel && (((uint32_t)f.at[i] - ((uint32_t)cap_loop[0][j].t << 4) - grid) & (len - 1u)) < 200u) hit = 1;
        assert(hit);
    }
    assert(f.n == want);
}
int main(void)
{
    snap_t a0, a1;
    web_nor_erase();
    web_boot();
    web_test_build();
    steps(2800);
    web_master(700);
    uxl.play = 1;
    ui.force = 1;
    steps(600);

    press(B_PLAY);                                        /* a loop as well: loops and springs share the trailer */
    key(7); key(9);
    steps(2500);
    press(B_REC);
    assert(view().ln);
    press(B_PLAY);
    uxl_hp_sync();
    song.sel = 0; uxl_el_arm_toggle();
    assert(springs(3u) == 3u);
    song.sel = 1; uxl_el_arm_toggle();
    assert(springs(1u) == 1u);
    uxl_el_bg_toggle();                                   /* track 2: in the background */
    song.sel = 0;
    steps(600);
    a0 = snap(0); a1 = snap(1);
    assert(a0.on && a0.free_ && a0.valid == 7u && !a0.bg && a1.on && a1.bg && a1.valid == 1u);
    assert(a0.pull[0] != a0.pull[1] && a0.pull[1] != a0.pull[2]);       /* each spring its own */

    assert(!hp_project_save(0, 0));
    assert(hp_lp_loops);
    steps(2000);
    {
        const uint32_t ln = view().ln, engine = trk[0].eng_req;
        hp_elastic_p1_clear();
        uxl.el_bg = 0;
        cap_forget();
        set_engine_of(&trk[0], engine ? 0u : 1u);         /* the load has to change the engine back first */
        steps(600);
        assert(!snap(0).on);
        assert(hp_project_load(0));
        steps(600);
        assert(trk[0].engine == engine && view().ln == ln);
    }
    assert(same(snap(0), a0) && same(snap(1), a1) && !snap(2).on);
    song.sel = 0;                                         /* a loaded spring pulls and moves */
    assert(uxl_el_turn(hp_track_ref(0, a0.id[1], 0), 3));
    assert(hp_er_track[0].valid == 7u && hp_er_track[0].spring[1].active);
    steps(300);
    assert(hp_el1_track[0].on && hp_er_track[0].valid == 7u);
    a0 = snap(0);                                         /* (that touch gave the spring the settings of the moment) */
    assert(!hp_project_save(0, 0));
    steps(2000);

    /* a project saved without ELASTIC switches it off */
    hp_elastic_p1_clear();
    assert(!hp_project_save(1, 0));
    steps(2000);
    assert(hp_project_load(0));
    steps(600);
    assert(same(snap(0), a0));
    assert(hp_project_load(1));
    steps(600);
    assert(!snap(0).on && !snap(1).on);

    /* RESTORE LAST: the springs are enough to make the autosave write, and come back at power-on */
    assert(hp_project_load(0));
    steps(15000);
    web_boot();
    web_test_build();
    steps(3000);
    assert(same(snap(0), a0) && same(snap(1), a1));
    song.sel = 0;
    uxl.play = 1;
    uxl_el_arm_toggle();                                  /* A1 off: after the autosave they stay off */
    steps(15000);
    web_boot();
    web_test_build();
    steps(3000);
    assert(!snap(0).on && same(snap(1), a1));

    /* the trailer as the USB backup carries it: accepted whole, refused when damaged */
    {
        static uint8_t b[HP_LP_MAX];
        uint32_t n;
        hp_lp_take(254u, 0u);
        n = hp_lp_n;
        assert(n > sizeof(hp_lp_head_t) + HP_SP_REC);     /* track 2's springs behind the loop */
        memcpy(b, hp_lp, n);
        assert(hp_lp_ok(b, n));
        hp_elastic_p1_clear();
        hp_lp_apply(b, n);
        steps(100);
        assert(same(snap(1), a1));
        b[n - 1] ^= 1u;
        assert(!hp_lp_ok(b, n));
    }
    {   /* RETURN INF in the background, as it is played: after a load the springs swing on, as far as before */
        int32_t was[2], goal[2];
        uint8_t kept[HP_SP_REC], again[HP_SP_REC];
        web_nor_erase();
        web_boot();
        web_test_build();
        steps(2800);
        uxl.play = 1;
        song.sel = 0;
        uxl_hp_sync();
        uxl_el_arm_toggle();
        uxl_el_setup_turn_ex(1, 101, 0, 0);               /* RETURN: INF */
        uxl_el_setup_turn_ex(2, 50, 0, 0);                /* RANGE */
        assert(springs(2u) == 2u);
        assert(hp_el_stimes[0][0].back == HP_ES_RETURN_INF);
        uxl_el_bg_toggle();
        steps(8000);                                      /* (past the pull) */
        for (unsigned k = 0; k < 2u; k++) {
            goal[k] = hp_el_row_time_track[0][k].goal_q8;
            was[k] = swings(0, k);
            assert(was[k] > 0);
        }
        assert(hp_sp_pack(0, kept) == HP_SP_REC && kept[4 + 5]);
        assert(!hp_project_save(0, 0));
        steps(2000);
        hp_elastic_p1_clear();
        assert(hp_project_load(0));
        steps(8000);
        for (unsigned k = 0; k < 2u; k++) {
            assert(abs(hp_el_row_time_track[0][k].goal_q8 - goal[k]) <= 128 + abs(goal[k]) / 50);
            assert(swings(0, k) > was[k] / 2);
        }
        assert(hp_sp_pack(0, again) == HP_SP_REC && !memcmp(kept, again, HP_SP_REC));   /* no drift from load to load */
    }
    {   /* BOUNCE turned between two pulls: each spring keeps the bounce it swings with */
        unsigned id, bounce[2];
        web_nor_erase();
        web_boot();
        web_test_build();
        steps(2800);
        uxl.play = 1;
        song.sel = 0;
        uxl_hp_sync();
        hp_elastic_p1_clear();                            /* (the emulator's boot keeps RAM) */
        uxl_el_arm_toggle();
        uxl_el_setup_turn_ex(1, 101, 0, 0);
        uxl_el_setup_turn_ex(2, 50, 0, 0);
        assert(springs(1u) == 1u);
        uxl_el_setup_turn_ex(3, 2, 0, 0);                 /* the knob now stands elsewhere ... */
        for (id = hp_er_track[0].id[0] + 1u; id < P_COUNT && !uxl_el_turn(hp_track_ref(0, id, 0), 1); id++) {}
        assert(id < P_COUNT);                             /* ... for the second parameter */
        steps(8000);
        for (unsigned k = 0; k < 2u; k++) bounce[k] = hp_el_row_time_track[0][k].bounce_snapshot;
        assert(bounce[0] != bounce[1]);
        assert(!hp_project_save(0, 0));
        steps(2000);
        hp_elastic_p1_clear();
        assert(hp_project_load(0));
        steps(600);
        for (unsigned k = 0; k < 2u; k++)
            assert(hp_el_row_time_track[0][k].bounce_snapshot == bounce[k] && hp_el_stimes[0][k].bounce == bounce[k]);
    }
    {   /* A2 FREE: the springs run on in the background, turns are plain. A turn of a sprung parameter frees it: the value
         * set wins, the other spring runs on. With SYNC 1/4, BOUNCE and the transport running; the freed spring does not
         * come back with the project. On an extra page of SOUND (the turn edits as BUILD does: before, the spring stayed). */
        unsigned id0, id1, pages = 0;
        int16_t was, now;
        web_nor_erase();
        web_boot();
        web_test_build();
        steps(2800);
        uxl.play = 1;
        song.sel = 0;
        uxl_hp_sync();
        hp_elastic_p1_clear();
        uxl.el_bg = 0;
        press(B_EDIT);                                    /* PLAY SOUND, the first extra page where K3 takes a spring: VOICE 2, PAN */
        for (unsigned g = 0; g < 12u && !(uxl_group_now() >= UXL_EXTRA_BASE && sprung_knob(2)); g++)
            turn(EN_SELECT, 1), pages++;
        assert(uxl.area == UXL_SOUND && uxl_group_now() >= UXL_EXTRA_BASE && sprung_knob(2));
        uxl_el_arm_toggle();
        uxl_el_setup_turn_ex(1, 101, 0, 0);               /* RETURN: INF */
        uxl_el_setup_turn_ex(2, 50, 0, 0);                /* RANGE */
        uxl_el_setup_turn_ex(3, 2, 0, 0);                 /* BOUNCE */
        uxl_el_setup_turn_ex(3, 2, 1, 0);                 /* SYNC 1/4 */
        assert(hp_el_sync_track[0] == 2u);
        assert(!strcmp(uxl_ev_label(ACT_BANK_ELASTIC, 1u), "FREE") && !uxl_ev_lit(ACT_BANK_ELASTIC));
        turn(EN_K3, 2);
        for (unsigned g = 0; g < pages; g++) turn(EN_SELECT, -1);      /* the second spring on KNOBS (K1), then back */
        assert(uxl_group_now() == 0u && sprung_knob(0));
        turn(EN_K1, 2);
        for (unsigned g = 0; g < pages; g++) turn(EN_SELECT, 1);
        assert(uxl_group_now() >= UXL_EXTRA_BASE && sprung_knob(2));
        assert(hp_er_track[0].valid == 3u);
        id0 = hp_er_track[0].id[0];
        id1 = hp_er_track[0].id[1];
        press(B_PLAY);                                    /* the transport runs: BOUNCE on the beat */
        assert(song.playing);
        uxl_el_bg_toggle();
        assert((uxl.el_bg & 1u) && uxl_ev_lit(ACT_BANK_ELASTIC) == 2u);
        steps(8000);
        assert(swings(0, 0) > 0 && swings(0, 1) > 0);
        was = trk[0].p[id0];
        turn(EN_K3, -3);
        now = trk[0].p[id0];
        assert(now != was);
        assert(hp_er_track[0].valid == 2u && hp_er_audio[0][0] == 0u && hp_er_track[0].id[1] == id1);
        for (unsigned i = 0; i < 4000u; i++) {             /* it stays where it was set */
            web_ms();
            assert(trk[0].p[id0] == now && !(hp_er_track[0].valid & 1u) && !hp_er_audio[0][0]);
        }
        assert(swings(0, 1) > 0);                         /* the other one runs on */
        assert(hp_el1_track[0].on && (uxl.el_bg & 1u));
        turn(EN_K3, 1);                                   /* turned again: still plain, no new spring */
        assert(hp_er_track[0].valid == 2u && trk[0].p[id0] != now);
        now = trk[0].p[id0];
        press(B_PLAY);
        steps(600);
        assert(!hp_project_save(0, 0));
        steps(2000);
        hp_elastic_p1_clear();
        uxl.el_bg = 0;
        assert(hp_project_load(0));
        steps(600);
        assert(hp_el1_track[0].on && hp_er_track[0].valid == 2u && hp_er_track[0].id[1] == id1 && (uxl.el_bg & 1u));
        assert(trk[0].p[id0] == now);
        uxl_el_bg_toggle();                               /* A2 again: turns pull again, a new spring on it */
        assert(!(uxl.el_bg & 1u) && !uxl_ev_lit(ACT_BANK_ELASTIC));
        turn(EN_K3, 1);
        assert(hp_er_track[0].valid == 3u);
        uxl_el_setup_turn_ex(3, -2, 1, 0);                /* (back to SYNC FREE for what follows) */
        hp_elastic_p1_clear();
    }
    {   /* LOAD while playing: the queued launch brings the loop and the springs too */
        snap_t q0;
        uint32_t ln;
        fired_t f;
        web_nor_erase();
        web_boot();
        web_test_build();
        steps(2800);
        uxl.play = 1;
        song.sel = 0;
        uxl_hp_sync();
        hp_elastic_p1_clear();
        cap_forget();
        press(B_PLAY);
        key(7); key(9); key(12);
        steps(2500);
        press(B_REC);
        ln = view().ln;
        assert(ln >= 2u);
        press(B_PLAY);
        uxl_el_arm_toggle();
        assert(springs(2u) == 2u);
        steps(600);
        q0 = snap(0);
        assert(!hp_project_save(0, 0));                  /* A: loop and springs */
        steps(2000);
        hp_elastic_p1_clear();
        cap_forget();
        assert(!hp_project_save(1, 0));                  /* B: neither */
        steps(2000);

        press(B_PLAY);
        steps(1300);
        assert(!view().ln && !snap(0).on);
        f = launch_and_listen(0, 9000);
        assert(view().ln == ln && cap_st[0] == 1u && same(snap(0), q0));
        assert(cap_o[0] == f.bar + cap_grid_origin(0));  /* its bar 1 where the new steps begin */
        assert(cap_p_fired_max <= 1u);                   /* no burst */
        on_the_grid(f, 0u);

        f = launch_and_listen(1, 600);                   /* B: the loop plays on, ELASTIC goes off */
        assert(view().ln == ln && cap_st[0] == 1u && !snap(0).on);

        /* track 1 shorter than a bar: the launch falls inside a bar, nothing before that place is played at once */
        cap_forget();
        trk[0].p[P_SLEN] = 12;
        steps(5000);
        f = launch_and_listen(0, 9000);
        assert(view().ln == ln && cap_st[0] == 1u && same(snap(0), q0) && cap_p_fired_max <= 1u && f.n);
        on_the_grid(f, 0u);

        /* saved while playing, not yet written to flash: the launch takes it from RAM */
        assert(!hp_project_save(2, 0));
        assert(hp_pending_mask & 4u);
        hp_elastic_p1_clear();
        cap_forget();
        f = launch_and_listen(2, 600);
        assert(view().ln == ln && same(snap(0), q0));
        press(B_PLAY);
        steps(3000);
        assert(!hp_pending_mask);

        /* FULL LOAD: the launch changes the engine back, the springs follow it */
        {
            const uint32_t engine = trk[0].eng_req;
            ui_prefs2 |= PREF_FULL_LOAD >> 16;
            hp_elastic_p1_clear();
            cap_forget();
            set_engine_of(&trk[0], engine ? 0u : 1u);
            press(B_PLAY);
            steps(900);
            f = launch_and_listen(0, 3000);
            assert(trk[0].engine == engine && view().ln == ln && same(snap(0), q0));
            press(B_PLAY);
            steps(600);
            ui_prefs2 &= ~(PREF_FULL_LOAD >> 16);
        }

        /* LOAD while stopped, then PLAY, wherever the bar clock stands: the same start, no burst */
        for (unsigned run = 0; run < 3u; run++) {
            fired_t g;
            uint32_t held[4];
            press(B_PLAY);
            steps(700u + 530u * run);
            press(B_PLAY);
            cap_forget();
            assert(hp_project_load(0));
            steps(600);
            memset(&g, 0, sizeof g);
            memset(held, 0, sizeof held);
            cap_p_fired_max = 0;
            web_buttons(1u << B_PLAY);
            for (unsigned i = 0; i < 9000u; i++) {
                web_ms();
                if (i == 60u) web_buttons(0);
                if (!song.playing) continue;
                g.bar = cap_zero;
                for (unsigned w = 0; w < 4u; w++)
                    if ((cap_held[0][w] & ~held[w]) && g.n < 64u) g.at[g.n++] = (int32_t)(perf_bars_q16 - g.bar);
                memcpy(held, cap_held[0], sizeof held);
            }
            assert(cap_st[0] == 1u && cap_p_fired_max <= 1u);
            on_the_grid(g, 0u);
            press(B_PLAY);
            steps(600);
        }
    }
    {   /* SYNC (SPRINGS K4): RETURN starts on the transport's grid, FREE while stopped; the project keeps it */
        char nm[16], val[24];
        uint32_t sig, waits, starts, worst;
        uint8_t was;
        web_nor_erase();
        web_boot();
        web_test_build();
        steps(2800);
        if (song.playing) press(B_PLAY);
        uxl.play = 1;
        song.sel = 0;
        uxl_hp_sync();
        hp_elastic_p1_clear();
        cap_forget();
        uxl_el_cap_ex(3, nm, val, 1, 1);
        assert(!strcmp(nm, "SYNC") && !strcmp(val, "FREE") && !hp_el_sync_track[0]);
        assert(uxl_el_arc_frac(3, 1, 1) == 0);
        sig = hp_el_persist_sig();
        uxl_el_setup_turn_ex(3, 2, 1, 1);
        uxl_el_cap_ex(3, nm, val, 1, 1);
        assert(!strcmp(val, "1/4") && hp_el_sync_track[0] == 2u && hp_el_persist_sig() != sig);   /* the autosave sees it */
        uxl_el_setup_turn_ex(3, 9, 1, 1);
        uxl_el_cap_ex(3, nm, val, 1, 1);
        assert(!strcmp(val, "1") && uxl_el_arc_frac(3, 1, 1) == 76);
        uxl_el_setup_turn_ex(3, -2, 1, 1);
        uxl_el_cap_ex(3, nm, val, 1, 1);
        assert(!strcmp(val, "1/4") && hp_el_sync_track[1] == 0u);   /* the selected track's own */
        uxl_el_setup_turn_ex(0, -100, 0, 1);              /* PULL 16 ms: the wait is the grid's */
        uxl_el_arm_toggle();
        assert(springs(1u) == 1u);
        uxl_el_setup_turn_ex(0, -100, 0, 0);
        /* stopped: as FREE, RETURN right after PULL */
        steps(3000);
        assert(uxl_el_turn(hp_track_ref(0, hp_er_track[0].id[0], 0), 2));
        waits = 0;
        for (unsigned i = 0; i < 400u; i++) { web_ms(); if (hp_el_row_time_track[0][0].phase == 3u) waits++; }
        assert(!waits && hp_el_row_time_track[0][0].phase == 2u);
        /* playing: the spring holds at its goal, then swings from the next quarter note on */
        press(B_PLAY);
        assert(song.playing);
        starts = 0; worst = 0;
        for (unsigned g = 0; g < 6u; g++) {
            steps(137u * g + 40u);
            assert(uxl_el_turn(hp_track_ref(0, hp_er_track[0].id[0], 0), g & 1u ? -2 : 2));
            waits = 0; was = hp_el_row_time_track[0][0].phase;
            for (unsigned i = 0; i < 1500u; i++) {
                web_ms();
                uint8_t ph = hp_el_row_time_track[0][0].phase;
                if (ph == 3u) {
                    waits++;
                    assert(hp_er_track[0].spring[0].x == hp_el_row_time_track[0][0].goal_q8);
                }
                if (was == 3u && ph == 2u) {
                    uint32_t off = clk_grid_q8 & 1023u;       /* past the quarter note, in 1/16 Q8 */
                    if (off > worst) worst = off;
                    starts++;
                }
                was = ph;
            }
            assert(waits);
        }
        assert(starts == 6u && worst < 32u);                 /* each on its quarter note, within a few ms */
        press(B_PLAY);
        /* kept with the project, FREE again in a project without it */
        assert(!hp_project_save(0, 0));
        steps(2000);
        uxl_el_setup_turn_ex(3, -9, 1, 1);
        assert(!hp_el_sync_track[0]);
        assert(!hp_project_save(1, 0));
        steps(2000);
        assert(hp_project_load(0));
        steps(600);
        assert(hp_el_sync_track[0] == 2u && !hp_el_sync_track[1]);
        assert(hp_project_load(1));
        steps(600);
        assert(!hp_el_sync_track[0]);
        printf("SYNC: grid start worst %u/256 of a 1/16\n", (unsigned)worst);
    }
    puts("uxl_elastic_save: OK");
    return 0;
}
