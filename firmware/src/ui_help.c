/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Leo Kuroshita (@kurogedelic), Hügelton Instruments */
/* HELP (1.5, Discussion #156; MENU > SYSTEM > HELP, OFF by default): a short, visual hint per page and per layer, key
 * caps and two or three words, never a screen of text.
 *   a page   entered (a page button, HOME): its hint in the footer's first row for HELP_FRAMES (~2 s; in place of the
 *            steps or the OCT+ / OCT- hint, which come back after), ui_draw.c draw_foot
 *   a layer  while its map shows: a second footer row under the layer's own (ui_layer.c draw_layer)
 * A hint is "[KEYCAP]WORDS" up to three times (gfx.c kc_tag names the keycaps); help_parse splits it for cv_key_row.
 * Pages by their title (a page added later has none until it is written here); HOME, HOME LEVELS and the DRUM grid by
 * what they are. Every hint fits its row with every word (tests/ui_test.c test_help: no word dropped). The setting and
 * the timer: ui.c help_on, help_start (PREF_HELP, ui.help_t) */

extern uint8_t chord_ext_row;
static const char H_EDIT[] = "[K1-4]SOUND[EDIT]HOLD: ENGINES";
static const char H_LANES[] = "[K1-4]LANE LEVELS[EDIT]HOLD: MUTES";
static const char H_FMOP[] = "[K1]OPERATOR[SAVE]HOLD: UNDO";
static const struct { const char *title, *hint; } HELP_PAGE[] = {
#if FELUCCA_HOME_PERF
    {"PAIR", "[K1]PARTNER[K2]ON[K3]MORPH"},
    {"MACRO 1-4", "[K1-4]PLAY[OCT+]MAP"},
    {"MACRO MAP", "[K2]SLOT[K3]PARAM[K4]AMOUNT"},
    {"HOME EDIT", "[K1]ROW[K2]CELL[OCT+]DO"},
#endif
    {"ENV", "[K1-4]A D S R[ENV]ENV DEST"},
    {"ENV DEST", "[K1-4]ENV AMOUNTS[ENV]ENV"},
    {"LFO", "[K1-4]SHAPE[LFO]HOLD: MOMENTARY"},
    {"LFO SYNC", "[K1]SYNC TO BPM[LFO]LFO2"},
    {"LFO DEST", "[K1-4]LFO AMOUNTS[LFO]MOD"},
    {"LFO2", "[K1-4]SHAPE[LFO]LFO2 SYNC"},
    {"LFO2 SYNC", "[K1]SYNC TO BPM[LFO]LFO DEST"},
    {"MOD", "[K1]SLOT[K2]SOURCE[K3]DEST"},
    {"FX", "[K1-4]SENDS[FX]HOLD: PERFORM"},
    {"SLICER", "[K1]ON[K2]PATTERN[FX]FX"},
    {"INSERT", "[K1]TYPE[K2]MIX[K3]FX HOLD"},
    {"INSERT 2", "[K1-4]A B C FILTER[FX]SLICER"},
#if CARAVEL_UX_SHARED_PAGES   /* (no [FX] destination: the FX order differs by build and reverb type) */
    {"DLY", "[K1-4]ALL TRACKS"},
    {"REVERB", "[K1]TYPE"},
    {"CHORUS", "[K1]RATE[K2]DEPTH"},   /* (K3 / K4 are empty) */
#else
    {"DLY", "[K1-4]ALL TRACKS[FX]REVERB"},
    {"REVERB", "[K1]ROOM SPRING HALL[FX]CHORUS"},
    {"CHORUS", "[K1-4]ALL TRACKS[FX]INSERT"},
#endif
    {"SCL", "[K2]SCALE[K3]QUANTIZE[SCL]CHORDS"},
    {"CHORD", "[K1]CHORD[K3]LATCH[SCL]SCL"},
    {"LINK", "[SCL]ROW[K1]HARM[K2]RETRIG"},
    {"HARMONY", "[SCL]ROW[SELECT]NEXT"},
    {"EDIT 1", H_EDIT},
    {"EDIT 2", H_EDIT},
#if CARAVEL_UX_SHARED_PAGES
    {"FILTER", "[K1]LP BP HP[K2]CUTOFF"},
#else
    {"FILTER", "[K1]LP BP HP[K2]CUTOFF[EDIT]VOICE"},
#endif
    {"SEM MODE", "[K1]STATE BP HP[K2]PWM[K3]SPREAD"},
    {"LANES", H_LANES},
    {"LANES 2", H_LANES},
    {"SLICES", "[K1]SLICE[K2]MOVE[OCT+]SPLIT, JOIN"},
    {"OPERATOR", H_FMOP},
    {"OP ENV", H_FMOP},
    {"OPERATOR 2", H_FMOP},
    {"VOICE", "[K1]POLY, MONO[K2]GLIDE"},
#if UXL_BUILD_PAGE_SETS
    {"VOICE 2", "[K2]DETUNE[K3]PAN"},
#else
    {"VOICE 2", "[K2]DETUNE[K3]PAN[K4]MUTE"},
#endif
#if CARAVEL_UX_SHARED_PAGES
    {"MORE", "[K1]SPREAD"},
#else
    {"MORE", "[K1]SPREAD[K2]MORPH[K3]PHS FB"},
#endif
    {"SONG", "[K1]SECTION[KEYS]A-D[PLAY]SONG"},
    {"X KIT", "[K1]BP[K2]FEEDBACK[K3]IMAGE"},
    {"X-MOD", "[K1]RATE[K2]DEPTH[K4]RANDOM"},
    {"X SOUND", "[K1]SOUND[K2]SIDE[K3]PITCH"},
    {"X SOUND 2", "[K1]SOUND[K2]DECAY[K3]NOISE"},
    {"X MODE", "[K1]SOUND[K2]MODE[K3]PM.TYPE"},
    {"X LAYER", "[K1]SOUND[K2]LAYER[K4]SEND"},
    {"USER", "[K1]SLOT[OCT+]SAVE[SAVE]PRESETS"},
    {"PRESETS", "[K2]ENGINE[K3]FAV[K4]LIST"},
    {"PHRASES", "[K1]PHRASE[OCT+]LOAD[SAVE]TOOLS"},
    {"PROJECT", "[K2]INIT, ERASE[K4]SAVE"},   /* (1.5.5, #199: ERASE) */
    {"TOOLS", "[K1]CLEAR[K2]INIT, CLEAN[OCT+]DO"},   /* (1.5.5, #190: KNOB 2 on, CLEAN INIT) */
    {"ARP", "[K1]MODE[KEYS]CHORD[ARP]ARP 2"},
    {"ARP 2", "[K3]LATCH[K4]ORDER[ARP]ARP"},
    {"STEP", "[KEYS]WRITE[K1]STEP[SEQ]+[REC]STEP REC"},
    {"DETAIL", "[PRESETS]STEP[K1]CHANCE, 1:4, FILL"},   /* (1.5.5: the conditions past 100 %) */
    {"AUTOMATION", "[K1]ROW[OCT+]DO[EDIT]DELETE"},
    {"MIXER", "[K4]MUTE[ALGO]TRACK[HOME]CLOCK"},
    {"CLOCK", "[SELECT]TEMPO[GLO]HOLD: TAP"},
};
#define H_HOME "[PRESETS]SOUND[HOME]HOLD: MENU"
#define H_LEVELS "[K1-4]T1-T4 LEVEL[HOME]MIXER"
#define H_GRID "[KEYS]STEPS[K2]LANE[SEQ]RATCH"
/* a layer's (LAYER_*): what its footer row (LAYERS[].foot) does not say */
static const char *const HELP_LAYER[LAYER_N] = {
    "", "[KEYS]BLACK: MUTES[FX]2 TAPS: LOCK", "[PLAY]RESTART[OCT+]RESET", "[KEYS]ROOT[K1-4]ROOT SCL CHORD",
    "[K1]ENGINE[K2]SOUND[K3]FAV", "[G5]GEN[KEYS]TOOLS[OCT-]UNDO", "[K1]CLICK[K2]COUNT-IN[K3]LEVEL",
};

static const char H_EUCLID[] = "[K1]HITS[K2]STEPS[K3]ROTATE";   /* SEQ TOOLS' EUCLID open (1.5.5) */
/* the hint of the page shown, 0 = none */
static const char *help_page(void)
{
    uint32_t i;
    const char *t;
#if FELUCCA_HOME_PERF
#if CARAVEL_UX_LAYERS
    if(ui.home)return "[K1-4]LEVELS[ALGO]TRACK[HOME]HOLD: MODE";
#else
    if(ui.home)return "[K1-4]ROW[SELECT]ROW[ALGO]TRACK";
#endif
    if(str_eq(cur_page()->title,"MIXER"))return "[K4]MUTE[SELECT]PAGE";
#if CARAVEL_UX_SHARED_PAGES
    if(str_eq(cur_page()->title,"ENV DEST"))return "[K1-4]ENV AMOUNTS";
#else
    if(str_eq(cur_page()->title,"ENV DEST"))return "[K1-4]ENV AMOUNTS[ENV]PAIR";
#endif
#endif
    if (ui.home)
        return home_levels() ? H_LEVELS : H_HOME;
    if (grid_on() && !detail_on())
        return H_GRID;
    t = cur_page()->title;
    if (cur_page()->graph == GR_CHORD && chord_ext_row)   /* the CHORD page's virtual row (ui_input.c) */
        return "[K1]SOURCE[K2]EXT[K3]OCT";
    if (sel_mode() != SEL_BPM && str_eq(t, "CLOCK"))   /* (1.5.5: SELECT steps the pages; 1.5.6: or plays) */
        return "[K1]TEMPO[GLO]HOLD: TAP";
    for (i = 0; i < NELEM(HELP_PAGE); i++)
        if (str_eq(HELP_PAGE[i].title, t))
            return HELP_PAGE[i].hint;
    return 0;
}
/* "[K1]SLOT[OCT+]SAVE" -> kh[] (at most 3), their words in b (bn bytes); the number of hints */
static uint32_t help_parse(const char *s, khint_t *kh, char *b, uint32_t bn)
{
    uint32_t n = 0, i = 0, len;
    int32_t id;
    while (s && n < 3u && (id = kc_tag(s, &len)) >= 0) {
        s += len;
        kh[n].key = (uint8_t)id;
        kh[n++].act = b + i;
        while (*s && *s != '[' && i + 2u < bn)
            b[i++] = *s++;
        b[i++] = 0;
    }
    return n;
}
/* a hint as a row of key hints from x 8 to 232 at y (the footer's rows: 2, 21); 0 = nothing to draw */
static int help_row(const char *s, int32_t y)
{
    khint_t kh[3];
    char b[48];
    uint32_t n = help_parse(s, kh, b, sizeof b);
    if (n) {                                          /* (HELP ON's rows keep the small face of 2.2.0: their three
                                                         * hints and words do not fit a row in M; the 60 cm rule of
                                                         * 2026-12-18 made the other key hints M) */
        kh_face = &AF_S;
        cv_key_row(8, 232, y, kh, n, 7u, T_BG);
        kh_face = &AF_M;
    }
    return n != 0u;
}

