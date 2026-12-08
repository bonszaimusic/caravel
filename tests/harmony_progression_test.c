/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 bonszaimusic
 * The PROGRESSION page, driven through the web emulator's input path in PLAY and BUILD: 1..8 chords with ROOT, SCALE
 * and BARS each, NEW on the free place, DEL confirmed by OCT+, the project round trip, and chord recognition (SEL held).
 * Argv (optional): a directory for screen dumps (PPM). */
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
#include "../web/emu/felucca_web.c"
#include <assert.h>
#include <stdio.h>

static uint32_t held;
static const char *shots;
static void frame(void) { web_render(705); }
static void frames(uint32_t n) { while (n--) frame(); }
static void press(uint32_t b) { held |= 1u << b; web_buttons(held); frame(); held &= ~(1u << b); web_buttons(held); frames(20); }
static void turn(uint32_t r, int s) { web_enc(r, s); frame(); frames(20); }
static void shot(const char *name)
{
    char path[512];
    FILE *f;
    const uint16_t *fb = web_screen();
    if (!shots)
        return;
    ui.msg_t = 0; ui.force = 1; frames(30);
    snprintf(path, sizeof path, "%s/%s.ppm", shots, name);
    f = fopen(path, "wb");
    assert(f);
    fprintf(f, "P6\n240 240\n255\n");
    for (int i = 0; i < 240 * 240; i++) {
        uint16_t c = (uint16_t)((fb[i] >> 8) | (fb[i] << 8));
        unsigned char p[3] = { (unsigned char)((c >> 11) << 3), (unsigned char)(((c >> 5) & 63) << 2), (unsigned char)((c & 31) << 3) };
        fwrite(p, 1, 3, f);
    }
    fclose(f);
}
static int on_page(void)
{
    uint32_t g = PAGES[ui.page].graph;
    if (!harmony_edit_dur)
        return 0;
    return uxl.play ? uxl.area == UXL_HARM && uxl_group_now() == UXL_EXTRA_HARM + 5u : g == GR_HARMONY && !ui.home;
}
static void open_page(uint32_t play)
{
    held = 0; web_buttons(0); web_keys(0); frames(40);
    ui.home = 1; ui.menu = ui.confirm = ui.layer = ui.lock = 0; ui.ly = 0; ui.msg_t = 0;
    uxl.play = (uint8_t)play; harmony_edit_dur = 0;
    for (uint32_t i = 0; i < 20u && !on_page(); i++) {
        press(B_SCL);
        frames(40);
    }
    assert(on_page());
}
static void run(uint32_t play)
{
    const char *m = play ? "play" : "build";
    char n[32];
    seq_stop(); project_init_runtime(); song.sel = 0;
    assert(hcount() == 2u);
    open_page(play);
    harmony_pos = 0; frames(4);
    snprintf(n, sizeof n, "%s_1_first", m); shot(n);
    turn(EN_K1, 1);
    assert(harm_prog_pos() == 1u);
    turn(EN_K2, 3);                                      /* KEY: only the notes of the key */
    assert((harmony_scale_abs() >> hroot_get(1)) & 1u);
    turn(EN_K3, 2);                                      /* own scale MIN: all twelve roots */
    assert(hscale_get(1) == 2u);
    { uint32_t r = hroot_get(1); turn(EN_K2, 1); assert(hroot_get(1) == (r + 1u) % 12u); }
    hroot_set(1, 3); ui.force = 1; frames(4);            /* Eb minor, the owner's example */
    turn(EN_K4, 1);
    assert(hdur_get(1) == 1u && hcount() == 2u);
    snprintf(n, sizeof n, "%s_2_minor", m); shot(n);

    turn(EN_K1, 5);                                      /* stops on the free place */
    assert(harm_prog_pos() == 2u);
    turn(EN_K2, 1); turn(EN_K3, 1); turn(EN_K4, -1);
    assert(hcount() == 2u);
    snprintf(n, sizeof n, "%s_3_free", m); shot(n);
    turn(EN_K4, 1);                                      /* NEW: a copy of the last chord, one bar */
    assert(hcount() == 3u && harm_prog_pos() == 2u && hroot_get(2) == 3u && hscale_get(2) == 2u && hdur_get(2) == 0u);

    turn(EN_K4, -1);                                     /* below one bar: DEL waits */
    assert(harmony_del && hcount() == 3u);
    snprintf(n, sizeof n, "%s_4_del", m); shot(n);
    press(B_OCTDN);
    assert(!harmony_del && hcount() == 3u);
    turn(EN_K4, -1); turn(EN_K4, 1);
    assert(!harmony_del && hcount() == 3u && hdur_get(2) == 0u);
    turn(EN_K4, -1); press(B_OCTUP);
    assert(!harmony_del && hcount() == 2u);

    while (hcount() < HARM_MAX) { turn(EN_K1, 20); turn(EN_K4, 1); }
    turn(EN_K1, 20);
    assert(harm_prog_pos() == HARM_MAX - 1u);            /* no ninth place */
    snprintf(n, sizeof n, "%s_5_full", m); shot(n);
    while (hcount() > 1u) { turn(EN_K1, 20); turn(EN_K1, -1); harmony_pos = 0; ui.force = 1; frames(4); turn(EN_K4, -4); assert(harmony_del); press(B_OCTUP); }
    harmony_pos = 0; turn(EN_K4, -4);
    assert(!harmony_del && hcount() == 1u);              /* the only chord stays */
}
static void roundtrip(void)
{
    static const uint8_t root[8] = { 0, 3, 8, 11, 1, 6, 10, 4 }, scale[8] = { 0, 2, 2, 1, 3, 0, 15, 0 }, dur[8] = { 1, 3, 0, 2, 1, 0, 3, 2 };
    seq_stop(); project_init_runtime();
    for (uint32_t n = 1; n <= HARM_MAX; n++) {
        harmony_count = (uint8_t)n;
        for (uint32_t i = 0; i < HARM_MAX; i++) { hroot_set(i, root[i]); hscale_set(i, scale[i]); hdur_set(i, dur[i]); }
        assert(!project_save(0));                     /* 0: saved */
        project_init_runtime();
        assert(hcount() == 2u && !hscale_get(1));
        project_load(0);
        assert(hcount() == n);
        for (uint32_t i = 0; i < n; i++)
            assert(hroot_get(i) == root[i] && hscale_get(i) == scale[i] && hdur_get(i) == dur[i]);
    }
}
static void list_changes(void)
{
    seq_stop(); project_init_runtime();
    harmony_count = 4;
    for (uint32_t i = 0; i < 4u; i++) { hroot_set(i, (uint8_t)(i * 2u)); hdur_set(i, 0); }
    harmony_base_bar = (HARM_BAR() - 101u) & 0xFFFFu;
    harmony_bar = 101u;                                  /* the second chord sounds */
    assert(harmony_chord_at(harmony_bar) == 1u);
    assert(harmony_chord_del(3) && harmony_chord_at(harmony_bar) == 1u);
    assert(harmony_chord_add() && harmony_chord_at(harmony_bar) == 1u);
    assert(harmony_chord_del(0) && harmony_chord_at(harmony_bar) == 0u && hroot_get(0) == 2u);
    assert(harmony_bar == ((HARM_BAR() - harmony_base_bar) & 0xFFFFu));
    open_page(0);
    harmony_pos = 0; hroot_set(0, 1); ui.force = 1; frames(4);   /* C#: outside the key, stored as it is */
    turn(EN_K3, -1);
    assert(hroot_get(0) == 1u && !hscale_get(0));
    turn(EN_K4, -4);
    assert(harmony_del);
    project_init_runtime();
    assert(!harmony_del && !harm_prog_pos());
}
static uint32_t gates(void)
{
    uint32_t n = 0;
    for (uint32_t t = 0; t < NTRK; t++)
        for (uint32_t v = 0; v < NVOICE; v++)
            n += trk[t].v[v].gate != 0;
    return n;
}
static void hold(uint32_t b) { held |= 1u << b; web_buttons(held); frames(60); }
static void let_go(uint32_t b) { held &= ~(1u << b); web_buttons(held); frames(30); }
/* the keys of up to four MIDI notes (key 0 = F3 = 53) down together, then up */
static void grip(int a, int b, int c, int d)
{
    uint32_t m = 1u << (a - 53) | 1u << (b - 53) | 1u << (c - 53) | (d ? 1u << (d - 53) : 0u);
    web_keys(m); frames(8);
    assert(gates());                                     /* the chord is heard while it is read */
    web_keys(0); frames(8);
    assert(!gates());
}
#define IS(i, r, sc) (hroot_get(i) == (r) && hscale_get(i) == (sc))
static int named(uint32_t i, const char *want)           /* the page's chord name is the chord that was played */
{
    char nm[16];
    uint16_t rel;
    uint32_t r = harmony_prepared_desc(i, &rel);
    chord_name(nm, r, rel);
    return !strcmp(nm, want);
}
static void recognise(uint32_t play)
{
    seq_stop(); project_init_runtime(); song.sel = 0;
    harmony_on = 1; for (uint32_t t = 0; t < NTRK; t++) harmony_follow[t] = 1;
    open_page(play);
    harmony_pos = 0; frames(4);
    hold(B_SCL);
    assert(harm_learn_mask && !layer_open() && !ui.layer && on_page());
    if (play) shot("learn_hold");
    grip(64, 68, 71, 0);  assert(IS(0, 4, 1) && named(0, "E"));           /* E major, outside C major: its own MAJ */
    grip(57, 60, 64, 0);  assert(IS(0, 9, 0) && named(0, "Am"));          /* A minor is in the key: KEY */
    grip(55, 59, 62, 65); assert(IS(0, 7, 0) && named(0, "G"));           /* G7: KEY */
    grip(53, 56, 60, 0);  assert(IS(0, 5, 2) && named(0, "Fm"));          /* F minor */
    grip(64, 67, 72, 0);  assert(IS(0, 0, 0));           /* C, first inversion */
    grip(60, 64, 67, 70); assert(IS(0, 0, 4));           /* C7: MIX */
    grip(59, 62, 65, 0);  assert(IS(0, 11, 0) && named(0, "Bdim"));       /* B dim is the key's seventh chord */
    grip(61, 64, 67, 0);  assert(IS(0, 1, 10) && named(0, "C#dim"));      /* C# dim: LOC */
    grip(60, 64, 68, 0);  assert(IS(0, 1, 10) && harm_learn_bad);   /* aug cannot be stored */
    grip(60, 65, 67, 0);  assert(IS(0, 1, 10) && harm_learn_bad);   /* nor sus4 */
    if (play) shot("learn_sus");
    grip(74, 76, 77, 79); assert(IS(0, 1, 10));          /* PLAY's PREV NEXT HOLD RESET keys are notes here */
    assert(!harmony_command && !harmony_hold);
    { uint32_t d = hdur_get(0); int16_t r = TSEL->p[P_ROOT]; turn(EN_K4, 1); assert(hdur_get(0) == d + 1u && TSEL->p[P_ROOT] == r); }
    { int o = KB_OCTAVE(song.sel); press(B_OCTUP); press(B_OCTDN); press(B_OCTDN); assert(KB_OCTAVE(song.sel) == o); }
    { int16_t sc[NTRK]; for (uint32_t t = 0; t < NTRK; t++) { trk[t].p[P_SCALE] = (int16_t)(1 + t); sc[t] = trk[t].p[P_SCALE]; }
      press(B_OCTUP); for (uint32_t t = 0; t < NTRK; t++) assert(trk[t].p[P_SCALE] == sc[t]); }
    midi_event(0x90, 0, 62, 100); midi_event(0x90, 0, 66, 100); midi_event(0x90, 0, 69, 100); frames(8);
    assert(IS(0, 2, 1) && gates());                      /* D major over MIDI: read and played */
    midi_event(0x80, 0, 62, 0); midi_event(0x80, 0, 66, 0); midi_event(0x80, 0, 69, 0); frames(8);
    assert(!gates());
    harmony_pos = (uint8_t)hcount(); ui.force = 1; frames(4);
    grip(63, 66, 70, 0);                                 /* on the free place: a new chord, D# minor */
    assert(hcount() == 3u && IS(2, 3, 2) && harm_prog_pos() == 2u);
    if (play) shot("learn_new");
    let_go(B_SCL);
    assert(!harm_learn_mask && on_page());               /* a hold is no tap */
    midi_event(0x90, 0, 60, 100); frames(8);
    assert(gates() && hcount() == 3u && IS(2, 3, 2));    /* without SEL the note plays and changes nothing */
    midi_event(0x80, 0, 60, 0); frames(200);
    harmony_pos = 0; ui.force = 1; frames(4);           /* SEL for a moment only, the chord over MIDI: stored, no tap */
    held |= 1u << B_SCL; web_buttons(held); frames(2);
    midi_event(0x90, 0, 65, 100); midi_event(0x90, 0, 69, 100); midi_event(0x90, 0, 72, 100); frames(1);
    held &= ~(1u << B_SCL); web_buttons(held); frames(30);
    midi_event(0x80, 0, 65, 0); midi_event(0x80, 0, 69, 0); midi_event(0x80, 0, 72, 0);
    assert(on_page() && IS(0, 5, 0) && !harm_learn_mask);
    hold(B_SCL);                                         /* SEL let go while the chord still sounds: no note hangs */
    web_keys(1u << 7 | 1u << 11 | 1u << 14); frames(8); assert(gates());
    let_go(B_SCL); assert(gates() && on_page() && !harm_learn_mask);
    web_keys(0); frames(8); assert(!gates());
    press(B_SCL); frames(40);
    assert(!on_page() && !harm_learn_mask && !layer_open());            /* the short tap goes on, round, PLAY and BUILD */
}
static int sounds(int a, int b, int c)                   /* the selected track holds exactly these three notes */
{
    int n = 0;
    for (uint32_t v = 0; v < NVOICE; v++)
        if (TSEL->v[v].active && TSEL->v[v].gate) {
            int x = TSEL->v[v].note;
            if (x != a && x != b && x != c) return 0;
            n++;
        }
    return n == 3;
}
static void midi_e_major(int on)
{
    for (int i = 0; i < 3; i++)
        midi_event(on ? 0x90 : 0x80, 0, i == 0 ? 64 : i == 1 ? 68 : 71, on ? 100 : 0);
}
/* with SEL held the grip sounds as it is, whatever the track does to notes; without SEL the track does it again */
static void as_gripped(uint32_t play)
{
    const uint32_t E = 1u << (64 - 53) | 1u << (68 - 53) | 1u << (71 - 53);
    seq_stop(); project_init_runtime(); song.sel = 0;
    harmony_on = 1; harmony_follow[0] = 1; link_retrig[0] = 3;
    int16_t voice = TSEL->p[P_VOICE];
    TSEL->p[P_VOICE] = V_POLY;                           /* (the first track's sound is mono) */
    TSEL->p[P_QUANT] = QN_SNAP; TSEL->p[P_SCALE] = 1; TSEL->p[P_TRANS] = 2; TSEL->p[P_CHRD] = 3;
    open_page(play); harmony_pos = 0; frames(4);
    web_keys(E); frames(8); assert(gates() && !sounds(64, 68, 71)); web_keys(0); frames(200);
    hold(B_SCL);
    web_keys(E); frames(8); assert(sounds(64, 68, 71) && IS(0, 4, 1));
    retrigger_follow(0); frames(8); assert(sounds(64, 68, 71));   /* RETRIG HARM leaves a grip alone */
    web_keys(0); frames(8); assert(!gates());
    { uint8_t nn[CHORD_MAX]; cap_replay = 1; assert(chord_build(TSEL, 64, nn) == 3u); cap_replay = 0; }   /* a loop keeps its chords */
    midi_e_major(1); frames(8); assert(sounds(64, 68, 71));
    midi_e_major(0); frames(8); assert(!gates());
    let_go(B_SCL);
    midi_e_major(1); frames(8); assert(gates() && !sounds(64, 68, 71));
    midi_e_major(0); frames(200); assert(!gates());
    TSEL->p[P_QUANT] = 0; TSEL->p[P_TRANS] = 0; TSEL->p[P_CHRD] = 0; link_retrig[0] = 0;
    TSEL->p[P_VOICE] = voice;
}
/* chord names, SCALE LEDS and the sub-pages of a mode on a following / chord / EXT track; SEL held in PLAY and BUILD */
static void harmony_control_checks(void)
{
    char nm[12];
    uint32_t r, m, i;
    seq_stop(); project_init_runtime(); song.sel = 0;
    harmony_key_mode = 1u; harmony_key_root = 0u; harmony_key_scale = 1u;
    hroot_set(1, 9); hscale_set(1, 0);
    uxl_hc_name(nm, 1u, sizeof nm);
    assert(!strcmp(nm, "Am"));                           /* the tones relative to the root, not "A6" */

    ui_rec_prefs |= PREF_SCALE_LEDS >> 8;
    harm_choose_role(TSEL, HROLE_FOLLOW); harmony_on = 1; TSEL->p[P_SCALE] = 0;
    m = scale_leds(&r);
    assert(__builtin_popcount((m >> 7) & 0xFFFu) == 7);  /* the HARMONY key, not the track's chromatic */
    harmony_on = 0; m = scale_leds(&r);
    assert(__builtin_popcount((m >> 7) & 0xFFFu) == 12);

    for (i = 0; i < NPAGES && PAGES[i].graph != GR_CHORD; i++) ;
    assert(i < NPAGES);
    ui.page = (uint8_t)i; ui.home = 0; chord_ext_row = 0;
    harm_choose_role(TSEL, HROLE_CHORD); edit_param(0, -20);
    assert(TSEL->p[P_CHRD] == CH_DIA3 && harm_role(TSEL) == HROLE_CHORD);
    harm_choose_role(TSEL, HROLE_EXT); chord_ext_row = 1; edit_param(0, -20);
    assert(TSEL->p[P_CSRC] == 1);
    chord_ext_row = 0;

    for (uint32_t play = 0; play < 2u; play++) {
        seq_stop(); project_init_runtime(); song.sel = 0;
        harm_choose_role(TSEL, HROLE_FOLLOW);
        harmony_key_mode = 1u; harmony_key_root = 0u; harmony_key_scale = 1u;
        held = 0; web_buttons(0); web_keys(0); frames(40);
        ui.home = 1; ui.menu = ui.confirm = ui.layer = ui.lock = 0; ui.ly = 0; uxl.play = (uint8_t)play; ui.force = 1;
        harmony_edit_dur = 0; uxl.area = UXL_SPACE; frames(40);   /* not PROGRESSION: SEL reads chords there */
        int32_t root = TSEL->p[P_ROOT];
        held = 1u << B_SCL; web_buttons(held); frames(200);
        turn(EN_K1, 1);
        assert(harmony_key_root == 1u && TSEL->p[P_ROOT] == root);
        held = 0; web_buttons(0); frames(60);
    }
}

int main(int argc, char **argv)
{
    shots = argc > 1 ? argv[1] : 0;
    web_nor_erase(); web_boot(); frames(80);
    pl_committed.profile = PL_FULL;
    run(1);
    run(0);
    roundtrip();
    list_changes();
    recognise(1);
    recognise(0);
    as_gripped(1);
    as_gripped(0);
    harmony_control_checks();
    puts("harmony progression: PLAY + BUILD page, NEW, DEL, round trip of 1..8 chords, chord recognition");
    return 0;
}
