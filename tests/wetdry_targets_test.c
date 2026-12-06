/* SPDX-License-Identifier: GPL-3.0-only */
/* WET and MIX (core.h P_WET, P_WMIX) as targets of ELASTIC, RANDOM, JOURNEY, INTERACT, the snapshots and the momentary knobs
 * (home_ui.c hp_get / hp_set): a PARALLEL track reads the WET / MIX its mix stands for and the first write takes it to BALANCE
 * with the other value kept; they are eligible targets of a random morph.
 * Usage: wetdry_targets (run from the checkout root) */
#include "matrix_fixture.h"

static hp_ref_t wref(uint32_t t, uint32_t id) { return hp_track_ref(t, id, 0xFFFFu); }

int main(void)
{
    web_nor_erase(); web_boot(); web_test_build(); for (unsigned i = 0; i < 2800; i++) web_ms();
    mx_context();
    for (uint32_t t = 0; t < 2; t++) {
        track_t *tk = &trk[t];
        hp_ref_t w = wref(t, P_WET), m = wref(t, P_WMIX);
        int32_t vw, vm;
        tk->p[P_FXM] = 0; tk->p[P_WET] = 0; tk->p[P_WMIX] = 0;
        tk->p[P_DRY] = 90; tk->p[P_DLY] = 40; tk->p[P_REV] = 70;
        wd_view(tk, &vw, &vm);
        CHECK(hp_desc(w) && hp_desc(m), "t%u: WET / MIX have a descriptor", t);
        CHECK(hp_rm_safe(w, hp_desc(w)) && hp_rm_safe(m, hp_desc(m)), "t%u: WET / MIX are safe morph targets", t);
        CHECK(hp_get(w) == vw && hp_get(m) == vm, "t%u: PARALLEL reads the derived WET %d / MIX %d, got %d / %d", t, (int)vw, (int)vm, (int)hp_get(w), (int)hp_get(m));
        CHECK(!wd_on(tk->p), "t%u: reading does not convert", t);
        hp_set(w, 33, 0);
        CHECK(wd_on(tk->p), "t%u: the first write takes the track to BALANCE", t);
        CHECK(tk->p[P_WET] == 33 && tk->p[P_WMIX] == vm, "t%u: WET 33 and MIX kept (%d), got %d / %d", t, (int)vm, (int)tk->p[P_WET], (int)tk->p[P_WMIX]);
        hp_set(m, 77, 1);
        CHECK(tk->p[P_WET] == 33 && tk->p[P_WMIX] == 77, "t%u: MIX 77, WET stays, got %d / %d", t, (int)tk->p[P_WET], (int)tk->p[P_WMIX]);
        CHECK(hp_get(w) == 33 && hp_get(m) == 77, "t%u: BALANCE reads its own values", t);
        /* the other tracks and the sound's own sends are not touched */
        CHECK(tk->p[P_DRY] == 90 && tk->p[P_DLY] == 40 && tk->p[P_REV] == 70, "t%u: DRY / DLY / REV stay stored", t);
        tk->p[P_FXM] = 0; tk->p[P_WET] = 0; tk->p[P_WMIX] = 0;
    }
    CHECK(!wd_on(trk[2].p), "an untouched track stays PARALLEL");
    /* in the default target catalog (SENDS K3, K4) a random morph on the selected track reaches them */
    song.sel = 0;
    CHECK(uxl_morph_has(wref(0, P_WET)) && uxl_morph_has(wref(0, P_WMIX)), "WET and MIX are in the random-morph targets of the SENDS page");
    if (fails) { printf("FAIL: %u of %u checks\n", fails, checks); return 1; }
    printf("PASS wetdry_targets: %u checks\n", checks);
    return 0;
}
