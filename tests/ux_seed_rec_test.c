/* SPDX-License-Identifier: GPL-3.0-only */
/* Viewer reports on 2.2.0 (2026-12-17), seed cases 2 and 4, on the real Web firmware (production profile, matrix_fixture.h)
 * run millisecond by millisecond (web_ms: audio halves, main loop): keys and buttons are held across transport time,
 * which the manual probe (tools/manual.py) cannot do.
 *   case 2  BUILD, LIVE REC with the ARP on: every arp note is recorded as a note of its own step (seq.c rec_note), so
 *           a note followed by another cannot get longer on STEP's KNOB 3 (LEN). The header names the step in the way.
 *   case 4  REC armed in BUILD stays armed in PLAY, where REC is the capture; a knob turned there (GLO LEVEL) is
 *           recorded into the track's automation (motion.c motion_capture). The header says so when it happens. */
#include "matrix_fixture.h"

static void ms(unsigned n) { while (n--) web_ms(); }
static void tap(unsigned b) { web_buttons(1u << b); ms(60); web_buttons(0); ms(400); }
static void hold_button(unsigned b, unsigned t) { web_buttons(1u << b); ms(t); web_buttons(0); ms(400); }
static void turn(unsigned role, int n) { web_enc(role, n); ms(40); }
static int said(const char *s) { return ui.msg_t && !strcmp(ui.msg, s); }
/* the pattern as one character a step: T tie, . rest, _ empty, 1..4 the notes of a note step */
static const char *pattern(const track_t *t)
{
    static char b[NSTEP + 1];
    unsigned i, n = (unsigned)t->p[P_SLEN];
    for (i = 0; i < n; i++) {
        const step_t *s = &t->step[i];
        b[i] = s->time == ST_TIE ? 'T' : s->time == ST_REST ? '.' : s->n ? (char)('0' + s->n) : '_';
    }
    b[n] = 0;
    return b;
}
static unsigned notes_from(const track_t *t, unsigned i)   /* note steps in a row from step i */
{
    unsigned n = 0;
    while (i + n < (unsigned)t->p[P_SLEN] && t->step[i + n].time == ST_NOTE && t->step[i + n].n) n++;
    return n;
}
static unsigned first_note(const track_t *t)
{
    unsigned i;
    for (i = 0; i < (unsigned)t->p[P_SLEN] && !(t->step[i].time == ST_NOTE && t->step[i].n); i++) {}
    return i;
}

static void case2(void)
{
    track_t *t = &trk[0];
    unsigned at, i;
    char want[24];
    /* without the ARP: a held key is one note and its TIEs, KNOB 3 changes its length */
    web_test_build(); ms(100);
    memset(t->step, 0, sizeof t->step); t->p[P_SLEN] = 16; t->p[P_AMODE] = 0;
    tap(B_REC);
    CHECK(song.rec == 1u && song.playing, "case 2: REC in BUILD arms LIVE REC and starts the music");
    web_keys(1u << 5); ms(1000); web_keys(0); ms(300);
    tap(B_REC); tap(B_PLAY);
    at = first_note(t);
    CHECK(at < 16u && t->step[at + 1u].time == ST_TIE && t->step[at + 2u].time == ST_TIE,
          "case 2: a held key without the ARP is one note with TIEs (%s)", pattern(t));
    tap(B_SEQ);
    CHECK(!strcmp(PAGES[ui.page].title, "STEP"), "case 2: SEQ opens STEP (%s)", PAGES[ui.page].title);
    turn(EN_K1, (int)at - (int)ui.cursor);
    i = note_len(t, at);
    turn(EN_K3, -1);
    CHECK(ui.cursor == at && note_len(t, at) == i - 1u, "case 2: KNOB 3 shortens it (LEN %u -> %u)", i, note_len(t, at));

    /* with the ARP on: the arp's notes, each its own step */
    web_test_build(); ms(100);
    memset(t->step, 0, sizeof t->step); t->p[P_AMODE] = 1;
    ui.home = 1; ui.force = 1; ms(100);                   /* (on STEP, REC stopped would arm step recording) */
    tap(B_REC);
    CHECK(song.rec == 1u && song.playing, "case 2: REC on HOME arms LIVE REC again");
    web_keys(1u << 5 | 1u << 9); ms(1200); web_keys(0); ms(300);
    tap(B_REC); tap(B_PLAY);
    at = first_note(t);
    printf("case 2: recorded with the ARP: %s\n", pattern(t));
    CHECK(at < 16u && notes_from(t, at) >= 6u, "case 2: the ARP records one note per step (%s)", pattern(t));
    CHECK(!song.rec && !song.playing, "case 2: REC and PLAY tapped again: disarmed, stopped");
    tap(B_SEQ);
    turn(EN_K1, (int)(at + 2u) - (int)ui.cursor);
    CHECK(ui.cursor == at + 2u && step_on(&t->step[ui.cursor]), "case 2: KNOB 1 selects a recorded arp note");
    CHECK(note_len(t, ui.cursor) == 1u, "case 2: it is one step long");
    ui.msg_t = 0;
    turn(EN_K3, 1);
    snprintf(want, sizeof want, "STEP %u HAS A NOTE", ui.cursor + 2u);
    CHECK(note_len(t, ui.cursor) == 1u && said(want), "case 2: LEN cannot grow over the next arp note; header names it: %s (%s)",
          want, ui.msg_t ? ui.msg : "-");
    /* the step in the way cleared (SEQ held + F5), the note gets longer */
    turn(EN_K1, 1);
    web_buttons(1u << B_SEQ); ms(300); web_keys(1u << 24); ms(60); web_keys(0); ms(60); web_buttons(0); ms(400);
    turn(EN_K1, (int)(at + 2u) - (int)ui.cursor);
    turn(EN_K3, 1);
    CHECK(note_len(t, at + 2u) == 2u, "case 2: with that step cleared (SEQ + F5), LEN grows (%s)", pattern(t));
    t->p[P_AMODE] = 0;
}

static void case4(void)
{
    track_t *t = &trk[0];
    int16_t lv;
    unsigned n;
    web_test_build(); ms(100);
    memset(&motion, 0, sizeof motion);
    ui.home = 1; ui.force = 1; ms(100);
    tap(B_REC);
    CHECK(song.rec == 1u && song.playing, "case 4: REC in BUILD arms LIVE REC, the music plays");
    hold_button(B_HOME, 1200);
    CHECK(uxl.play, "case 4: HOME held: PLAY");
    CHECK(song.rec == 1u, "case 4: the arming stays in PLAY (header: the REC mark, the track on red)");
    tap(B_GLO); tap(B_GLO);
    lv = t->p[P_LEVEL]; n = motion.count;
    ui.msg_t = 0;
    turn(EN_K1, -10);
    CHECK(t->p[P_LEVEL] < lv, "case 4: PLAY GLO page 2, K1 turns T1 LEVEL (%d -> %d)", lv, t->p[P_LEVEL]);
    CHECK(motion.count > n, "case 4: the turn is recorded into T1's automation (%u events)", motion.count);
    CHECK(said("AUTOMATION RECORDED"), "case 4: the header says so (%s)", ui.msg_t ? ui.msg : "-");
    tap(B_REC);
    CHECK(song.rec == 1u, "case 4: REC in PLAY is the capture: the arming stays (owner question in SEED_2_4.md)");
    /* not armed: a turn is a plain edit, nothing recorded, nothing said */
    web_test_build(); ms(100);
    tap(B_REC);
    CHECK(!song.rec, "case 4: REC in BUILD disarms");
    hold_button(B_HOME, 1200);
    tap(B_GLO); tap(B_GLO);
    n = motion.count; ui.msg_t = 0;
    turn(EN_K1, 5);
    CHECK(motion.count == n && !said("AUTOMATION RECORDED"), "case 4: disarmed, a LEVEL turn records nothing");
}

int main(void)
{
    web_boot(); ms(1500);
    case2();
    case4();
    printf("ux_seed_rec: %u checks, %u failed\n", checks, fails);
    return fails != 0;
}
