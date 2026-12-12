/* SPDX-License-Identifier: GPL-3.0-only */
/* Copyright (C) 2026 bonszaimusic */
/* PLAY's LOOP page 2, VARY (ui_loop_vary.h), on the real Web firmware: SELECT turns to it, every detent of K1..K4 changes
 * the loop (EUCLID, VARY, SHIFT, FORM), all four back at their start give the loop as it was, UNDO and SAVE held put it
 * back, K1 makes a loop where there is none, a new take starts the knobs again. */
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
#include <string.h>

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
static void undo_key(void) { hold(B_SEQ, 500); key(action_keys[1]); let_go(); }
/* the loop's note-ons: pitches and times in order; returns how many */
static uint32_t ons(uint32_t i, uint8_t *p, uint32_t *t)
{
    uint32_t n = 0;
    for (uint32_t k = 0; k < cap_ln[i]; k++)
        if (cap_loop[i][k].vel) {
            if (p) p[n] = (uint8_t)cap_loop[i][k].note;
            if (t) t[n] = cap_loop[i][k].t;
            n++;
        }
    return n;
}
/* every note-on has its release of the same pitch, and the list is in time */
static int paired(uint32_t i)
{
    int open[128] = {0};
    for (uint32_t k = 0; k < cap_ln[i]; k++) {
        if (k && cap_loop[i][k].t < cap_loop[i][k - 1u].t) return 0;
        open[cap_loop[i][k].note] += cap_loop[i][k].vel ? 1 : -1;
    }
    for (unsigned n = 0; n < 128u; n++)
        if (open[n]) return 0;
    return 1;
}
static const char *vy_shown(uint32_t k) { static char b[12]; vy_value(k, b, sizeof b); return b; }

int main(void)
{
    cap_ev_t orig[CAP_N];
    uint8_t p0[CAP_N / 2], p[CAP_N / 2];
    uint32_t t0[CAP_N / 2], t[CAP_N / 2], ln, n, i, k, sig;
    web_nor_erase();
    web_boot();
    web_test_build();
    steps(2800);
    web_master(700);
    uxl.play = 1;
    ui.force = 1;
    steps(600);
    song.sel = 0;
    cap_forget();
    i = cap_selected();

    press(B_SEQ);
    assert(uxl.loop && !uxl.loop_pg);
    turn(EN_SELECT, 1);                                   /* page 2 */
    assert(uxl.loop && uxl.loop_pg == 1u);
    turn(EN_K1, 1);                                       /* stopped and no loop: nothing made */
    assert(!cap_ln[i] && !strcmp(vy_shown(0), "OFF"));
    if (!song.playing) press(B_PLAY);
    turn(EN_K2, 1);                                       /* no loop: only K1 makes one */
    assert(!cap_ln[i] && !strcmp(vy_shown(1), "0 %"));

    /* K1 makes a loop: the next take's length (2 bars), 5 hits a bar on the 16ths, notes of the scale */
    turn(EN_K1, 5);
    steps(200);
    assert(cap_ln[i] && cap_len[i] == 2u << 16 && cap_st[i] == 1u && !strcmp(vy_shown(0), "5/16"));
    n = ons(i, p, t);
    assert(n == 10u && paired(i));
    for (k = 0; k < n; k++) {
        const uint32_t st = t[k] >> 8;
        assert(!(t[k] & 255u) && (st & 15u) * 5u % 16u < 5u);
        assert((scale_mask(&trk[i]) >> (uint32_t)((p[k] - trk[i].p[P_ROOT] + 120) % 12)) & 1u);
    }
    turn(EN_K1, -1);
    assert(ons(i, 0, 0) == 8u && !strcmp(vy_shown(0), "4/16"));
    turn(EN_K1, -9);                                      /* a made loop keeps at least one hit */
    assert(ons(i, 0, 0) == 2u && !strcmp(vy_shown(0), "1/16"));
    undo_key();                                           /* UNDO: the made loop goes, SAVE held brings it back */
    assert(!cap_ln[i] && !strcmp(vy_shown(0), "OFF"));
    hold(B_SAVE, 1500); let_go();
    assert(ons(i, 0, 0) == 2u);
    hold(B_SEQ, 500); key(action_keys[3]); let_go();      /* G: cleared */
    assert(!cap_ln[i]);

    /* a played loop: 4 bars */
    turn(EN_SELECT, -1);
    assert(!uxl.loop_pg);
    turn(EN_K1, 1);
    key(7); key(9); key(11); key(12);
    steps(2500);
    key(7); key(14);
    press(B_REC);
    ln = cap_ln[i];
    assert(ln && cap_len[i] == 4u << 16);
    memcpy(orig, cap_loop[i], sizeof orig);
    n = ons(i, p0, t0);
    assert(n >= 4u);
    sig = cap_save_sig();
    turn(EN_SELECT, 1);

    turn(EN_K4, 1);                                       /* REV: the row backwards, the rhythm stays */
    assert(!strcmp(vy_shown(3), "REV") && ons(i, p, t) == n && paired(i) && cap_save_sig() != sig);
    for (k = 0; k < n; k++) assert(t[k] == t0[k] && p[k] == p0[n - 1u - k]);
    turn(EN_K4, -1);                                      /* back at the start: the loop as it was */
    assert(cap_ln[i] == ln && !memcmp(orig, cap_loop[i], ln * sizeof orig[0]));
    turn(EN_K3, 1);                                       /* SHIFT +1: each hit the next one's note */
    assert(!strcmp(vy_shown(2), "+1") && ons(i, p, t) == n);
    for (k = 0; k < n; k++) assert(t[k] == t0[k] && p[k] == p0[(k + 1u) % n]);
    turn(EN_K3, -1);
    turn(EN_K2, 10);                                      /* VARY 100 %: the notes move, the rhythm stays */
    assert(!strcmp(vy_shown(1), "100 %") && ons(i, p, t) == n && paired(i));
    for (k = 0; k < n; k++) assert(t[k] == t0[k]);
    turn(EN_K2, -10);
    assert(!memcmp(orig, cap_loop[i], ln * sizeof orig[0]));
    turn(EN_K1, 3);                                       /* EUCLID 3: 3 hits a bar, the notes in their order */
    assert(ons(i, p, t) == 12u && paired(i));
    for (k = 0; k < 12u; k++) assert(p[k] == p0[k % n]);
    turn(EN_K4, 2);                                       /* INV on top */
    assert(!strcmp(vy_shown(3), "INV") && ons(i, 0, 0) == 12u && paired(i));
    undo_key();                                           /* UNDO: as it was before the first turn, the knobs at their start */
    assert(cap_ln[i] == ln && !memcmp(orig, cap_loop[i], ln * sizeof orig[0]));
    assert(!strcmp(vy_shown(0), "OFF") && !strcmp(vy_shown(3), "ORIG"));
    turn(EN_K3, -2);
    hold(B_SAVE, 1500); let_go();                         /* SAVE held: the same */
    assert(!memcmp(orig, cap_loop[i], ln * sizeof orig[0]) && !strcmp(vy_shown(2), "0"));

    turn(EN_K2, 4);                                       /* a new take: the knobs start again on the new loop */
    key(9); key(11);
    press(B_REC);                                         /* (an overdub) */
    assert(!strcmp(vy_shown(1), "0 %"));

    /* All three of 2026-12-12 in one project: NOISE on the track, ELASTIC SYNC not FREE, a loop VARY made */
    {
        cap_ev_t keep[CAP_N];
        uint32_t kln, kp, kd;
        set_engine_of(&trk[0], ENGI_NOISE);
        apply_preset_to(&trk[0], 9u);                     /* SCREAM: RES at the top, DIRT 36 */
        kp = trk[0].p[P_E2]; kd = trk[0].p[P_E7];
        hp_el_sync_track[0] = 2u;                         /* SYNC 1/4 */
        hp_dirty = 1;
        turn(EN_K1, 3);                                   /* EUCLID 3 on the loop */
        turn(EN_K4, 1);                                   /* REV */
        steps(200);
        if (song.playing) press(B_PLAY);
        steps(300);
        kln = cap_ln[i];
        memcpy(keep, cap_loop[i], kln * sizeof keep[0]);
        assert(kln && trk[0].eng_req == ENGI_NOISE);
        assert(!hp_project_save(2, 0));
        steps(2000);
        set_engine_of(&trk[0], 0u);                       /* something else on the track, SYNC FREE, no loop */
        hp_el_sync_track[0] = 0u;
        cap_forget();
        steps(600);
        assert(trk[0].eng_req != ENGI_NOISE && !cap_ln[i]);
        assert(hp_project_load(2));
        steps(600);
        assert(trk[0].eng_req == ENGI_NOISE && trk[0].preset == 9u && trk[0].p[P_E2] == kp && trk[0].p[P_E7] == kd);
        assert(hp_el_sync_track[0] == 2u && !hp_el_sync_track[1]);
        assert(cap_ln[i] == kln && !memcmp(keep, cap_loop[i], kln * sizeof keep[0]));
        printf("NOISE + SYNC 1/4 + VARY loop (%u events): saved and loaded\n", (unsigned)kln);

        /* the audio context refuses a stage with a time past the loop's end or out of order; the loop stays */
        for (k = 0; k < 3u; k++) {
            uint32_t len = cap_len[i] >> 4, vc;
            while (cap_vbusy) steps(5);
            vc = cap_vc[i];
            memcpy(cap_vstage.ev, cap_loop[i], kln * sizeof keep[0]);
            cap_vstage.n = (uint8_t)kln;
            cap_vstage.i = (uint8_t)i;
            cap_vstage.fresh = 0;
            cap_vstage.epoch = cap_vepoch[i];
            if (k == 0u) cap_vstage.ev[kln - 1u].t = len;                     /* past the end */
            if (k == 1u) { cap_vstage.ev[0].t = cap_vstage.ev[1].t + 1u; }   /* out of order */
            cap_vbusy = 1;
            assert(cap_post(CAP_OP_VARY, i, 0u));
            steps(50);
            assert(!cap_vbusy);
            if (k < 2u) assert(cap_vc[i] == vc && cap_ln[i] == kln && !memcmp(keep, cap_loop[i], kln * sizeof keep[0]));
            else assert(cap_vc[i] == (uint8_t)(vc + 1u) && cap_ln[i] == kln);   /* a sound stage is still taken */
        }
        printf("VARY stage: past the end and out of order refused in the audio context\n");
    }
    printf("uxl loop vary: PASS\n");
    return 0;
}
