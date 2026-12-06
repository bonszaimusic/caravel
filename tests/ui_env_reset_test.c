/* SPDX-License-Identifier: GPL-3.0-only */
/* ENV held + a K knob resets the parameter (owner idea 2026-12-05, #107 B), PLAY and BUILD:
 *   a track sound parameter of a factory preset goes back to the preset's value;
 *   held again (it is there already) a bipolar one goes to 0, any other to its default;
 *   one reset per knob and hold (the further detents of the same hold change nothing);
 *   ENV used with a knob is no page tap (the area stays);
 *   a parameter without an original (not a plain parameter) gives NO RESET HERE and is not changed.
 * Usage: ui_env_reset (run from the checkout root) */
#include "matrix_fixture.h"

static void steps(unsigned ms) { while (ms--) web_ms(); }
static void press(unsigned b, unsigned ms) { web_buttons(1u << b); steps(ms); web_buttons(0); steps(ms); }
static unsigned bad;
#define CHECK(c, ...) do { if (!(c)) { bad++; printf("FAIL: " __VA_ARGS__); printf("\n"); } } while (0)

static int32_t preset_value(uint32_t id)
{
    int16_t v[P_COUNT]; lfo2_config_t l2;
    preset_sound_values(trk[song.sel].eng_req, trk[song.sel].preset, v, &l2);
    return v[id];
}
/* ENV held, K turned `n` detents, ENV let go */
static void env_turn(unsigned k, int n)
{
    web_buttons(1u << B_ENV); steps(60);
    for (int i = 0; i < n; i++) { web_enc(EN_K1 + k, 1); steps(40); }
    web_buttons(0); steps(60);
}
static void run(const char *mode, unsigned k, uint32_t id)
{
    track_t *t = &trk[song.sel];
    uint8_t area = uxl.area, page = ui.page;
    int32_t orig = preset_value(id), other;
    const param_desc_t *d = &TP[id];
    t->user = 0;
    other = orig + (orig + 20 <= d->max ? 20 : -20);
    t->p[id] = (int16_t)other; steps(50);
    env_turn(k, 3);                                      /* three detents: one reset only */
    CHECK(t->p[id] == orig, "%s K%u P%u: %d after the reset, preset value %d (was %d)", mode, k + 1, (unsigned)id, (int)t->p[id], (int)orig, (int)other);
    CHECK(uxl.area == area && ui.page == page, "%s K%u: ENV with a knob changed the page (area %u->%u page %u->%u)", mode, k + 1, area, uxl.area, page, ui.page);
    CHECK(ui.msg_t != 0, "%s K%u: no message after the reset", mode, k + 1);
    t->p[id] = (int16_t)orig; steps(50);                 /* now at the preset value: the second hold goes to default / zero */
    env_turn(k, 1);
    {
        int32_t want = (d->min < 0 && d->max > 0) ? 0 : d->def;
        CHECK(t->p[id] == want || orig == want, "%s K%u P%u: %d after the second reset, wanted %d", mode, k + 1, (unsigned)id, (int)t->p[id], (int)want);
    }
    t->p[id] = (int16_t)orig; steps(50);
    t->user = 1;                                         /* a user sound has no factory original: default / zero at once */
    t->p[id] = (int16_t)other; steps(50);
    env_turn(k, 1);
    {
        int32_t want = (d->min < 0 && d->max > 0) ? 0 : d->def;
        CHECK(t->p[id] == want, "%s K%u P%u: user sound %d after the reset, wanted %d", mode, k + 1, (unsigned)id, (int)t->p[id], (int)want);
    }
    t->user = 0; t->p[id] = (int16_t)orig;
}
int main(void)
{
    web_nor_erase(); web_boot(); web_test_build(); steps(2800); web_master(1023);
    trk[song.sel].preset = 1; apply_preset_to(&trk[song.sel], 1);
    /* PLAY, SHAPE (ENV) area: K1 is ATTACK (see UXL areas); the tap on ENV picks the area */
    uxl.play = 1; ui.force = 1; steps(100);
    press(B_ENV, 40); steps(200);
    run("PLAY", 0, P_ATK);
    run("PLAY", 3, P_REL);
    /* BUILD, ENV page */
    press(B_HOME, 40); uxl.play = 0; ui.home = 0; ui.force = 1; steps(300);
    for (unsigned i = 0; i < 8; i++) {                   /* the ENV key goes round its pages: the one with ATTACK on K1 */
        hp_ref_t r0;
        press(B_ENV, 40); steps(200);
        if (uxl_inter_ref(0, &r0) && r0.kind == HP_TRACK && hp_tid(r0) == P_ATK) break;
    }
    CHECK(strcmp(cur_page()->title, "ENV") == 0, "BUILD: ENV page not found (page %s)", cur_page()->title);
    run("BUILD", 0, P_ATK);
    run("BUILD", 1, P_DEC);
    {   /* a bipolar parameter, by the reset call itself (any page's knob goes the same way) */
        track_t *t = &trk[song.sel];
        uint32_t id;
        for (id = 0; id < P_E0; id++) if (TP[id].min < 0 && TP[id].max > 0 && id != P_SLEN) break;
        if (id < P_E0) {
            hp_ref_t r = hp_track_ref(song.sel, id, ui.page);
            t->user = 1; t->p[id] = (int16_t)(TP[id].max); uxl_rst_done = 0;
            uxl_env_reset(0, r);
            CHECK(t->p[id] == 0, "bipolar P%u: %d after the reset, wanted 0", (unsigned)id, (int)t->p[id]);
            t->user = 0;
        } else printf("no bipolar sound parameter found\n");
    }
    printf("ui env reset: %s\n", bad ? "FAILED" : "ok");
    return bad ? 1 : 0;
}
