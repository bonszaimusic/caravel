/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Leo Kuroshita (@kurogedelic), Hügelton Instruments */
/* Parameter descriptors, formatting and the page table. */
static const char *const N_LWAVE[] = {"SIN", "TRI", "SAW", "SQR", "S&H"};
/* LFO 2 (1.2, #154). SYNC: OFF (RATE), or one cycle per note value of the tempo, longest first (LSYNC_DIV: its N_DIV);
 * TRIG: NOTE restarts it at PHS on a fresh phrase (as before), FREE never; POL: BI -1..+1 (as before), UNI 0..+1 */
static const char *const N_LSYNC[] = {"OFF", "4BAR", "2BAR", "1/1", "1/2", "1/4", "1/8", "8T", "1/16", "16T", "1/32"};
static const uint8_t LSYNC_DIV[11] = {0, 9, 8, 7, 6, 0, 1, 4, 2, 5, 3};
static const char *const N_LTRIG[] = {"NOTE", "FREE"};
static const char *const N_LPOL[] = {"BI", "UNI"};
static const char *const N_AMODE[] = {"OFF", "UP", "DN", "UPDN", "RND", "ORD", "REPEAT",   /* (append-only: seq.c AM_*) */
                                       "DNUP", "UP+8", "CONV", "DIVG", "PINKY", "THUMB", "WALK", "CHORD", "TURING"};
static const char *const N_DIV[] = {"1/4", "1/8", "1/16", "1/32", "8T", "16T", "1/2", "1/1", "2BAR", "4BAR"};
/* the delay's TIME (G_DTIME): N_DIV's ten (their values kept), then 1.5.1's dotted ones appended (stored values:
 * append-only). A list of its own: ARP RATE, SEQ DIV and LFO SYNC keep N_DIV's ten (fx.c delay_samples) */
static const char *const N_DTIME[] = {"1/4", "1/8", "1/16", "1/32", "8T", "16T", "1/2", "1/1", "2BAR", "4BAR",
                                      "1/8D", "1/16D", "1/4D"};
static const char *const N_SCALE[] = {"CHR", "MAJ", "MIN", "DOR", "MIX", "PEN", "MPEN", "HARM",
                                    "PHRY", "LYD", "LOC", "MEL", "BLUES", "WHOLE", "DIMHW", "DIMWH"};
static const char *const N_ONOFF[] = {"OFF", "ON"};
/* ANALOG's filter TYPE (1.5, #104; eng_analog.c): the SVF's low-pass (as always), band-pass, high-pass output */
static const char *const N_FTYPE[] = {"LP", "BP", "HP"};
/* ENV SYNC (1.5, #175; voice.c esync_coef): ATK DEC REL as note values of the tempo, shortest first. 0..127 split
 * evenly over these 25 (param_format's F_INT name list: value v is ESYNC_NAMES[v * 25 / 128]); ESYNC_UNITS: each in
 * 1/384 of a bar of 4/4 (a quarter 96), 0 = the shortest time ATK / DEC / REL 0 has. 0-terminated (param_format) */
#define ESYNC_N 25u
static const char *const ESYNC_NAMES[ESYNC_N + 1u] = {
    "0", "1/64T", "1/64", "1/32T", "1/64D", "1/32", "1/16T", "1/32D", "1/16", "1/8T", "1/16D", "1/8", "1/4T", "1/8D",
    "1/4", "1/2T", "1/4D", "1/2", "1/1T", "1/2D", "1/1", "1/1D", "2BAR", "3BAR", "4BAR", 0};
static const uint16_t ESYNC_UNITS[ESYNC_N] = {0, 4, 6, 8, 9, 12, 16, 18, 24, 32, 36, 48, 64, 72,
                                              96, 128, 144, 192, 256, 288, 384, 576, 768, 1152, 1536};
static const param_desc_t ESYNC_DESC[3] = {   /* ATK DEC REL with ENV SYNC on: the range and defaults as ever */
    {"ATK", F_INT, 0, 127, 10, ESYNC_NAMES, 0},
    {"DEC", F_INT, 0, 127, 70, ESYNC_NAMES, 0},
    {"REL", F_INT, 0, 127, 60, ESYNC_NAMES, 0},
};
static uint32_t esync_idx(int32_t v) { return (uint32_t)(v & 127) * ESYNC_N >> 7; }   /* (param_format's split) */
/* seq.c kb_map; 1 = SNAP (stored projects: the former ON); 3 = SEQ: SNAP, and the sequencer's notes snap too as
 * they play (seq.c seq_step; the steps keep what was written). Append-only: older projects hold 0..2 */
static const char *const N_QUANT[] = {"OFF", "SNAP", "WHITE", "SEQ", "SEQ+T"};
/* chord keys (chord.c): OFF, the diatonic triad / seventh of the track's ROOT and SCALE on the key, fixed shapes */
static const char *const N_LATCH[] = {"OFF", "NEW", "STACK"};
#if !FELUCCA_FM4
/* CHORD SOURCE / EXT (core.h P_CSRC, P_CEXT: ids 76, 77): SOURCE's six names are ready, its descriptor allows 0..1 (OFF, HARM)
 * until the live sources T1..T4 (2..5) exist. EXT's names are at most 5 characters (param_format copies 5) and in the stored
 * order (core.h chordext_disp) */
static const char *const N_CSRC[] = {"OFF", "HARM", "T1", "T2", "T3", "T4"};
static const char *const N_CEXT[] = {"7+9", "7", "ALL"};
static const char *const N_FXM[] = {"PARALLEL", "BALANCE"};
#endif
static const char *const N_CHRD[] = {"OFF", "DIA3", "DIA7", "MAJ", "MIN", "DOM7", "MAJ7", "MIN7", "SUS4", "POW", "BUS"};
static const char *const N_VOIC[] = {"CLOSE", "OPEN", "INV1", "INV2", "+OCT"};   /* VC_CLOSE .. VC_BASS */
static const char *const N_VOICE[] = {"POLY", "MONO", "LEG", "UNI"};   /* V_POLY .. V_UNISON */
static const char *const N_GLMODE[] = {"RATE", "TIME"};
static const char *const N_PRIO[] = {"LAST", "LOW", "HIGH"};
static const char *const N_ALLOC[] = {"ROT", "REUSE"};
static const char *const N_ORDER[] = {"NOTE", "PLAY"};
static const char *const N_CLOCK[] = {"INT", "USB", "TRS"};
static const char *const N_MIDI_INPUT[] = {"USB", "TRS"};
/* MIDI IN (seq.c midi_base): 1..4 -> parts, 5..16 ignored / all -> selected / (1.2, append-only) 5..8, 9..12, 13..16 -> parts
 * / (1.5.5, #202) TRACK: each track its own channel (song.mch, MENU > MIDI > T1..T4 CHANNEL) */
static const char *const N_ROUTE[] = {"CH1-4", "SEL", "CH5-8", "CH9-12", "CH13-16", "TRACK"};
static const char *const N_NOTE[] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
static const char *const N_DASH[] = {"--"};
#if CARAVEL_REVERB_MINIMAL
/* Old stored 0/1 remain HALL aliases. Slot 3 is STASIS, not ABYSS. */
#if CARAVEL_FX_ARCH_V2
static const char *const N_RTYPE[] = {"DELAY", "DELAY", "DELAY", "STASIS", "SHIMMER"};
#else
static const char *const N_RTYPE[] = {"HALL", "HALL", "HALL", "STASIS"};
#endif
static const char *const N_STCAP[] = {"LIVE", "HOLD"};  /* CAPT captures already-playing sound */
#if !CARAVEL_STASIS2
static const char *const N_STLAYER[] = {"ADD", "BLEND"};
#endif
/* Former FRZ/global ID 26 becomes continuously variable EVOLVE. */
#else
static const char *const N_RTYPE[] = {"ROOM", "SPRING", "HALL", "STASIS"};
#endif
static const char *const N_GO[] = {"--", "GO"};
static const char *const N_SLCR[] = {"OFF", "GATE", "STUT"};             /* SL_OFF .. SL_STUT (slicer.c) */
static const char *const N_SLDIV[] = {"1/8", "1/16", "1/32", "8T", "16T", "32T"};   /* SL_DEN */
/* the INSERT's types (1.5, fx.c IT_*; append-only: stored). Its three values A B C mean what the type says (ins_desc) */
static const char *const N_ITYPE[] = {"OFF", "SOFT", "HARD", "FOLD", "FUZZ", "CRUSH", "PHASR", "FLANG", "CHOR"};
/* CRUSH: BITS 1..16 and RATE (the held sample's rate, fx.c INS_HOLD) over the range in 16 even parts (0-terminated) */
static const char *const N_IBITS[] = {"1", "2", "3", "4", "5", "6", "7", "8", "9", "10", "11", "12", "13", "14", "15",
                                      "16", 0};
static const char *const N_IRATE[] = {"689", "919", "1.1k", "1.4k", "1.8k", "2.2k", "2.8k", "3.7k", "4.4k", "5.5k",
                                      "7.4k", "8.8k", "11k", "15k", "22k", "44k", 0};
/* modulation matrix (mod.c): sources, destinations (E1..E8 = P_E0..P_E7: shown with the engine's labels).
 * Append-only (stored values keep their meaning): S&H SLEW and DEPTH (#132) came after EXPR and E8; VEL and TIME
 * (1.5.6, #213: at the note) after DEPTH */
static const char *const N_MSRC[] = {"OFF", "LFO", "ENV", "VEL", "KEY", "RAND", "MODW", "AT", "EXPR", "S&H", "SLEW", "LFO2", "S&H2", "SLEW2"};
static const char *const N_MDST[] = {"OFF", "PITCH", "CUT", "SHP", "AMP", "PAN", "DIST", "CHO", "DLY", "REV", "RATE",
                                     "VIB", "E1", "E2", "E3", "E4", "E5", "E6", "E7", "E8", "DEPTH", "VEL", "TIME", "MORPH", "PHS FB"
#if FELUCCA_PAIR_MORPH
                                     , "PAIR"
#endif
#if CARAVEL_REVERB_MINIMAL
                                     , "CAPT", "STR", "MOTN" /* shared STASIS bus targets */
#endif
#if CARAVEL_STASIS_EXPAND
#if CARAVEL_STASIS2
                                     , "POS" /* same stored MOD destination ID as legacy SCAN */
#else
                                     , "SCAN" /* independently modulatable STASIS read position */
#endif
#endif
};
static const char *const N_ENGNAME[] = {"ANALOG", FELUCCA_FM4 ? "DIGITAL" : "-", "PHASE", "LOFI", "SAMPLE", "VOICE", "TRIO", "WHEEL", "GRAIN", "PHYS",
                                             "DRUM", "NOISE", "FM6",
                                             "-",
                                             "SEM", "HADES", "DRONE", "ENSEMB",
};

/* the track's FILTER (Caravel 0.3.0, fx.c track_filter; P_FILT): -64 .. 63, negative a low-pass, positive a high-pass, 0 OFF. Not an enum: its
 * names only mark the format (param_format shows OFF, or the share with LP / HP as its unit, as the FX layer's FILTER card does) */
static const char *const FILT_NAMES[] = {"LP", "HP"};

#define PD(l, f, mn, mx, df) {l, f, mn, mx, df, 0, 0}
#define PE(l, n, df) {l, F_ENUM, 0, (int16_t)(sizeof(n) / sizeof(n[0]) - 1), df, n, 0}

static const param_desc_t TP[P_COUNT] = {
    [P_MORPH] = PD("MORPH", F_PCT, 0, FELUCCA_MORPH ? 127 : 0, 0),
    [P_PD_FB] = PD("PHS FB", F_PCT, 0, FELUCCA_PHASE_FB ? 127 : 0, 0),
    [P_LEVEL] = PD("LVL", F_DB, 0, 127, 104),
    [P_ATK] = PD("ATK", F_TIME, 0, 127, 10),
    [P_DEC] = PD("DEC", F_TIME, 0, 127, 70),
    [P_SUS] = PD("SUS", F_PCT, 0, 127, 90),
    [P_REL] = PD("REL", F_TIME, 0, 127, 60),
    [P_ED_FLT] = PD("FLT", F_BIPCT, -64, 63, 0),
    [P_ED_PIT] = PD("PIT", F_BIPCT, -64, 63, 0),
    [P_ED_SHP] = PD("SHP", F_BIPCT, -64, 63, 0),
    [P_LATCH] = PE("LATCH", N_LATCH, 0),   /* (the retired P_ED_FX slot, core.h) */
    [P_LRATE] = PD("RATE", F_LFOHZ, 0, 127, 60),
    [P_LWAVE] = PE("WAVE", N_LWAVE, 0),
    [P_LPHASE] = PD("PHS", F_INT, 0, 127, 0),
    [P_LFADE] = PD("FADE", F_TIME, 0, 127, 0),
    [P_LD_PIT] = PD("PIT", F_BIPCT, -64, 63, 0),
    [P_LD_FLT] = PD("FLT", F_BIPCT, -64, 63, 0),
    [P_LD_SHP] = PD("SHP", F_BIPCT, -64, 63, 0),
    [P_LD_AMP] = PD("AMP", F_PCT, 0, 127, 0),
    [P_AMODE] = PE("MODE", N_AMODE, 0),
    [P_ARATE] = PE("RATE", N_DIV, 2),
    [P_AOCT] = PD("OCT", F_INT, 1, 4, 1),
    [P_AGATE] = PD("GATE", F_PCT, 1, 127, 64),
    [P_ASWING] = PD("SWG", F_PCT, 0, 100, 0),
    [P_APROB] = PD("PROB", F_PCT, 0, 127, 127),
    [P_AHOLD] = PE("HOLD", N_ONOFF, 0),
    [P_AORDER] = PE("ORD", N_ORDER, 0),
    [P_ROOT] = PD("ROOT", F_NOTE, 0, 11, 0),
    [P_SCALE] = PE("SCL", N_SCALE, 0),
    [P_QUANT] = PE("QNT", N_QUANT, 0),
    [P_TRANS] = PD("TRN", F_SEMI, -24, 24, 0),
    [P_SLEN] = PD("LEN", F_STEPS, 1, NSTEP, 16),
    [P_SDIV] = PE("DIV", N_DIV, 2),
    [P_SSWING] = PD("SWG", F_PCT, 0, 100, 0),
    [P_SGATE] = PD("GATE", F_PCT, 1, 127, 64),
    [P_DIST] = PD("DST", F_PCT, 0, 127, 0),
    [P_CHOR] = PD("CHO", F_PCT, 0, 127, 0),
    [P_DLY] = PD("DLY", F_PCT, 0, 127, 0),
    [P_REV] = PD("REV", F_PCT, 0, 127, 0),
    [P_VOICE] = PE("VCE", N_VOICE, 0),
    [P_GLIDE] = PD("GLD", F_TIME, 0, 127, 0),
    [P_GLMODE] = PE("GLMOD", N_GLMODE, 0),
    [P_PRIO] = PE("PRIO", N_PRIO, 0),
    [P_ALLOC] = PE("ALLOC", N_ALLOC, 0),
    [P_DETUNE] = PD("DTUNE", F_INT, 0, 127, 40),
    [P_PAN] = PD("PAN", F_BIPCT, -64, 63, 0),
    [P_MUTE] = PE("MUTE", N_ONOFF, 0),
    [P_SLCR] = PE("SLCR", N_SLCR, 0),
    [P_SLPAT] = PD("PAT", F_INT, 1, 16, 1),        /* SL_PAT[] */
    [P_SLRATE] = PE("RATE", N_SLDIV, 1),
    [P_SLDEPTH] = PD("DEPTH", F_PCT, 0, 127, 127),
#define MSLOT(k) [P_M##k##SRC] = PE("SRC" #k, N_MSRC, 0), [P_M##k##DST] = PE("DST" #k, N_MDST, 0), \
                 [P_M##k##AMT] = PD("AMT" #k, F_BIPCT, -64, 63, 0)
    MSLOT(1), MSLOT(2), MSLOT(3), MSLOT(4),
#undef MSLOT
/* the OP ENV / OP LEVEL values of DIGITAL (ids 61..80): with FELUCCA_FM4 its operator envelopes; without it
 * inert, on no page and in no editor layout, read only when a DIGITAL sound converts (fm4_convert.c). Their labels
 * stay: the editor's library files key parameters by label ("ATK#2" ..), so an old file's values still find them.
 * Except three: without FELUCCA_FM4 the ids 76, 77, 79 (operator 4's ATK, DEC, REL) are CHORD SOURCE, EXT and OCT
 * (core.h P_CSRC ..), with labels of their own (the library key must differ from ATK/DEC/REL); param_desc_of gives
 * DIGITAL's conversion the operator values' range back */
#define FMOP_ADR(k) [P_FM##k##_ATK] = PD("ATK", F_TIME, 0, 127, 0), \
                    [P_FM##k##_DEC] = PD("DEC", F_TIME, 0, 127, 0), \
                    [P_FM##k##_REL] = PD("REL", F_TIME, 0, 127, 0)
#define FMOP_SL(k) [P_FM##k##_SUS] = PD("SUS", F_PCT, 0, 127, 127), \
                   [P_FM##k##_LEVEL] = PD("LVL", F_PCT, 0, 127, 127)
#if CARAVEL_STASIS2 && !FELUCCA_FM4
/* operator 4's LEVEL id is the track's DRY (core.h P_DRY): 100 % by default as the operator value was */
#define FMOP_SL4 [P_SSEND] = PD("STASIS", F_PCT, 0, 127, 0), [P_DRY] = PD("DRY", F_PCT, 0, 127, 127)
#else
#define FMOP_SL4 FMOP_SL(4)
#endif
#if CARAVEL_STASIS2 && !FELUCCA_FM4
/* operator 3's ATK, DEC, REL are the track's FX balance (core.h P_FXM, P_WET, P_WMIX): default 0 = PARALLEL, as the operator values were */
#define FMOP_ADR3 [P_FXM] = PE("FXM", N_FXM, 0), [P_WET] = PD("WET", F_PCT, 0, 127, 0), [P_WMIX] = PD("MIX", F_PCT, 0, 127, 0)
#else
#define FMOP_ADR3 FMOP_ADR(3)
#endif
    FMOP_ADR(1), FMOP_SL(1), FMOP_ADR(2), FMOP_SL(2), FMOP_ADR3, FMOP_SL(3), FMOP_SL4,
#if FELUCCA_FM4
    FMOP_ADR(4),
#else
    [P_CSRC] = {"CSRC", F_ENUM, 0, 5, 0, N_CSRC, 0},
    [P_CEXT] = PE("CEXT", N_CEXT, 0),
    [P_COCT] = {"COCT", F_INT, -2, 2, 0, 0, "oct"},
#endif
#undef FMOP_ADR
#undef FMOP_ADR3
#undef FMOP_SL
    [P_CHRD] = PE("CHRD", N_CHRD, 0),
    [P_VOIC] = PE("VOIC", N_VOIC, 0),
/* the DRUM engine's lane levels (eng_drum.c, #97): 100 % = the kit as designed (the sound before 1.1) */
#define LANE(k, l) [P_LN0 + (k)] = PD(l, F_PCT, 0, 127, 127)
    LANE(0, "KICK"), LANE(1, "SNARE"), LANE(2, "CLAP"), LANE(3, "HATCL"),
    LANE(4, "HATOP"), LANE(5, "TOM"), LANE(6, "RIM"), LANE(7, "BELL"),
#undef LANE
    [P_LSYNC] = PE("SYNC", N_LSYNC, 0),
    [P_LTRIG] = PE("TRIG", N_LTRIG, 0),
    [P_LPOL] = PE("POL", N_LPOL, 0),
    [P_SQNT] = PE("QNTZ", N_ONOFF, 1),            /* ON: every step on its start, as before 1.2 */
    [P_SPRD] = PD("SPRD", F_PCT, 0, 127, 0),      /* #148: 0 = every voice on PAN, as before (fx.c mix_spread) */
    /* the INSERT (1.5, fx.c track_insert): TYPE OFF = as before. A B C as the editor protocol names them; the device
     * shows the type's own labels (ins_desc) */
    [P_ITYPE] = PE("INSRT", N_ITYPE, 0),
    [P_IA] = PD("INS A", F_PCT, 0, 127, 64),
    [P_IB] = PD("INS B", F_PCT, 0, 127, 96),
    [P_IC] = PD("INS C", F_PCT, 0, 127, 96),
    [P_IMIX] = PD("MIX", F_PCT, 0, 127, 127),
    [P_FTYPE] = PE("TYPE", N_FTYPE, 0),           /* 1.5 (#104): ANALOG's filter, LP = as before (eng_analog.c) */
    [P_ESYNC] = PE("ESYNC", N_ONOFF, 0),          /* 1.5 (#175): OFF = ATK DEC REL in ms, as before (voice.c esync) */
    [P_FILT] = {"FILT", F_BIPCT, -64, 63, 0, FILT_NAMES, 0},   /* 0.3.0: OFF = nothing runs, as before */
};

/* the INSERT's A B C as its TYPE means them (TP's ranges and defaults): the drives DRIVE TONE LEVEL, CRUSH BITS RATE
 * LPF, the swept ones RATE DEPTH FDBK; OFF TP's own */
#define PU(l, f, df, n, u) {l, f, 0, 127, df, n, u}
static const param_desc_t INS_DESC[3][3] = {
    {PU("DRIVE", F_PCT, 64, 0, 0), PU("TONE", F_CUTOFF, 96, 0, 0), PU("LEVEL", F_DB, 96, 0, 0)},
    {PU("BITS", F_INT, 64, N_IBITS, 0), PU("RATE", F_INT, 96, N_IRATE, "Hz"), PU("LPF", F_CUTOFF, 96, 0, 0)},
    {PU("RATE", F_LFOHZ, 64, 0, 0), PU("DEPTH", F_PCT, 96, 0, 0), PU("FDBK", F_PCT, 96, 0, 0)},
};
#undef PU
static const param_desc_t *ins_desc(int32_t type, uint32_t k)
{
    if (type <= 0 || type >= (int32_t)NELEM(N_ITYPE))
        return &TP[P_IA + k];
    return &INS_DESC[type < 5 ? 0 : type == 5 ? 1 : 2][k];   /* (IT_SOFT .. IT_FUZZ, IT_CRUSH, the swept ones) */
}

static const param_desc_t GP[G_COUNT] = {
    [G_BPM] = PD("BPM", F_BPM, 40, 240, 120),
    [G_SWING] = PD("SWG", F_PCT, 0, 100, 0),
    [G_CLOCK] = PE("CLK", N_CLOCK, 0),
    [G_TUNE] = PD("TUNE", F_INT, -50, 50, 0),     /* cents; edited on MENU > AUDIO TUNE (1.2: menu_items.c MI_TUNE) */
    [G_DTIME] = PE("TIME", N_DTIME, 1),
    [G_DFDBK] = PD("FDBK", F_PCT, 0, 120, 60),
    [G_DCOLOR] = PD("COLR", F_PCT, 0, 127, 70),
    [G_DMIX] = PD("MIX", F_PCT, 0, 127, 90),
    [G_RSIZE] = PD("SIZE", F_PCT, 0, 127, 90),
    [G_RDAMP] = PD("DAMP", F_PCT, 0, 127, 60),
    [G_CRATE] = PD("CRT", F_LFOHZ, 0, 127, 40),
    [G_CDEPTH] = PD("CDP", F_PCT, 0, 127, 60),
    /* G_MIDI, G_SYNC, G_INFO: the old SYSTEM page's (gone in 1.2), on no page: MIDI's value was never read (its card
     * showed the USB state), SYNC was a placeholder, CPU a reading; the USB state and the CPU load are MENU > SYSTEM >
     * INFO's now (ui_menu.c). Kept: the ids and G_COUNT are fixed by the formats and the protocol */
    [G_MIDI] = PE("MIDI", N_MIDI_INPUT, 0),
#if CARAVEL_STASIS2
    /* Retired LAYER slots keep their wire IDs and exact old value bounds.
     * They are not exposed as parameters and must never be repurposed. */
    [G_SYNC] = PE("RESV", N_ONOFF, 0),
#elif CARAVEL_REVERB_MINIMAL
    [G_STMODE] = PE("MODE", N_STLAYER, 0),
#else
    [G_SYNC] = PE("SYNC", N_DASH, 0),
#endif
    /* MIDI IN's routing, edited on MENU > MIDI > MIDI IN (1.2: menu_items.c MI_MIDIIN; up to 1.1.5 GLO > SYSTEM ROUT),
     * stored with the project as before. (was "--": stored 0 = CH1-4, as MIDI IN always was) */
    [G_ROUTE] = PE("ROUT", N_ROUTE, 0),
#if CARAVEL_STASIS2
    [G_INFO] = PD("RESV", F_PCT, 0, 127, 32),
#elif CARAVEL_REVERB_MINIMAL
    [G_STAMT] = PD("AMT", F_PCT, 0, 127, 32),
#else
    [G_INFO] = PD("CPU", F_INT, 0, 0, 0),
#endif
    [G_SLOT] = PD("SLOT", F_INT, 1, 4, 1),
    [G_NAME] = PE("NAME", N_DASH, 0),
    [G_LOAD] = PE("LOAD", N_GO, 0),
    [G_SAVE] = PE("SAVE", N_GO, 0),
    [G_ENGSEL] = PE("ENG", N_ENGNAME, 0),
#if CARAVEL_STASIS2
    [G_ENGGO] = {"RESV", F_INT, 1, 30, 6, 0, "s"},
#elif CARAVEL_REVERB_MINIMAL
    [G_STTIME] = {"TIME", F_INT, 1, 30, 6, 0, "s"},
#else
    [G_ENGGO] = PE("SET", N_GO, 0),
#endif
    [G_CLRSEQ] = PE("CLRSQ", N_GO, 0),
    [G_INITSND] = PE("INIT", N_GO, 0),
    /* the reverb's model on the REVERB page: the id of the old GM drum channel (G_DRCH, inert since 1.0) */
    [G_RTYPE] = PE("TYPE", N_RTYPE, 3),         /* STASIS for new projects/init in Caravel 1.0; loaded projects keep theirs */
    /* inert: they set the GM drum part (level, reverb send), which is gone (drums are the DRUM engine
     * on any part). On no page; kept so the ids and G_COUNT, which the project format and the
     * editor protocol depend on, do not move */
#if CARAVEL_REVERB_MINIMAL
    /* Experimental STASIS controls, using old obsolete drum globals.
     * CAPT combines record and freeze; EVOLVE continuously moves stereo scans.
     * Legacy GM drum fields require separate project migration review. */
    [G_DRLVL] = PE("CAPT", N_STCAP, 0),
    [G_DRREV] = PD("MOTN", F_PCT, 0, 127, 45),
#else
    [G_DRLVL] = PD("-", F_INT, 0, 0, 0),
    [G_DRREV] = PD("-", F_INT, 0, 0, 0),
#endif
};

static const param_desc_t L2_DESC[L2_N] = {
    PD("RATE", F_LFOHZ, 0, 127, 0), PE("WAVE", N_LWAVE, 0),
    PD("PHS", F_INT, 0, 127, 0), PD("FADE", F_TIME, 0, 127, 0),
    PE("SYNC", N_LSYNC, 0), PE("TRIG", N_LTRIG, 0), PE("POL", N_LPOL, 0),
};
static const param_desc_t *lfo2_desc(uint32_t id) { return lfo2_target(id) ? &L2_DESC[id - L2_FIRST] : 0; }
static int virtual_target(uint32_t id) { return lfo2_target(id)
#if FELUCCA_HOME_PERF
 || hp_virtual(id)
#endif
; }
static int32_t lfo2_get(uint32_t k, uint32_t id) { return k < NTRK && lfo2_target(id) ? lfo2_config[k].p[id - L2_FIRST] : 0; }
static void lfo2_set(uint32_t k, uint32_t id, int32_t value)
{
    const param_desc_t *d = lfo2_desc(id);
    if (k < NTRK && d) lfo2_config[k].p[id - L2_FIRST] = (uint8_t)clamp(value, d->min, d->max);
}
static void lfo2_load(uint32_t k, const lfo2_config_t *c)
{
    if (k >= NTRK) return;
    memset(&lfo2_state[k], 0, sizeof lfo2_state[k]);
    memset(&lfo2_config[k], 0, sizeof lfo2_config[k]);
    if (c && lfo2_valid(c)) lfo2_config[k] = *c;
    lfo2_state[k].ph = (uint32_t)lfo2_config[k].p[L2_PHASE] << 25;
}

static const param_desc_t *track_desc(const track_t *t, uint32_t id)
{
    if (id >= P_E0 && id <= P_E7) {                   /* the engine asked for (t->engine follows after a fade) */
        const engine_t *e = ENGINES[eng_idx(t->eng_req)];
        const param_desc_t *d = e->desc ? e->desc(t, id - P_E0) : 0;   /* a mode-dependent label / names */
        return d ? d : &e->edit[id - P_E0];
    }
    if (id >= P_IA && id <= P_IC)                     /* the INSERT's values as its TYPE names them */
        return ins_desc(t->p[P_ITYPE], id - P_IA);
    if (t->p[P_ESYNC] && (id == P_ATK || id == P_DEC || id == P_REL))   /* ENV SYNC: note values (1.5, #175) */
        return &ESYNC_DESC[id == P_ATK ? 0 : id == P_DEC ? 1 : 2];
    if (id == P_FTYPE && t->eng_req == ENGI_SEM) return &SEM_TYPE;
    return &TP[id];
}

/* the descriptor of parameter id for engine e without the engine's desc hook (the device display
 * only; range and default are the same): what the editor protocol, user presets and projects use */
static const param_desc_t *param_desc_of(uint32_t e, uint32_t id)
{
    if (e == ENGI_SEM && id == P_FTYPE) return &SEM_TYPE;
    return id >= P_E0 ? &ENGINES[e]->edit[id - P_E0] : &TP[id];
}

/* a retired F_ENUM value kept as an alias, so stored values stay valid: SAMPLE SET and GRAIN SRC 1, once
 * TRANH, and 4, once PERC (a SAMPLE sound of it loads as DRUM: core.h drum_from_perc), play PIANO
 * (tools/gen_samples.py SMP_SET_ORIG); DRUM KIT 1..3, once HAND CYM H+CYM, play 66 10 77 (eng_drum.c DK_PLAYS).
 * It shows the original's name; knobs step over it and the editor's SET lands on the original. -> the value v
 * stands for */
static int32_t enum_orig(const param_desc_t*d,int32_t v){(void)d;return v;}

/* a stored value as the parameter takes it (projects, user presets, motion): inside d's range, and a retired
 * DRUM KIT (1..3) as the kit it plays, so KIT never holds one again. (SAMPLE / GRAIN's aliases keep their
 * number: they are what the sound was saved with, and play the original anyway.) FM6's SLOT is never stored as a
 * bank slot: 9..40 (1.4.1's B1..B32; 1.0.2's B1..B27 were 8..34) is 8, OWN, and the patch comes with what is loaded */
static int32_t param_fit(const param_desc_t *d, int32_t v)
{
#if !FELUCCA_FM4
    if (d->names == N_CSRC && (v < d->min || v > d->max))   /* CHORD SOURCE: a value outside its range (an old operator value) is OFF, not the last source */
        return 0;
#endif
#if CARAVEL_STASIS2 && !FELUCCA_FM4
    if (d->names == N_FXM && (v < d->min || v > d->max))    /* FX balance model: an old operator value is PARALLEL (the historic mix), not BALANCE */
        return 0;
#endif
    v = clamp(v, d->min, d->max);
    return v;
}

#if CARAVEL_STASIS2 && !FELUCCA_FM4
/* WET / DRY on the SENDS page (core.h P_FXM): the page always shows WET and MIX. A PARALLEL track shows the ones that stand for its DRY, DLY (STASIS) and REV
 * (wetdry.h wd_derive: nothing sounds different); the first turn of either converts it (wd_convert), and from then on they are the track's own. */
static void wd_view(const track_t *t, int32_t *w, int32_t *m)
{
    if (wd_on(t->p)) { *w = t->p[P_WET]; *m = t->p[P_WMIX]; return; }
    wd_derive(t->p[P_DRY], song.g[G_RTYPE] == 3 ? t->p[P_SSEND] : t->p[P_DLY], t->p[P_REV], w, m);
}
static void wd_convert(track_t *t)
{
    int32_t w, m;
    if (wd_on(t->p)) return;
    wd_view(t, &w, &m);
    t->p[P_WET] = (int16_t)w; t->p[P_WMIX] = (int16_t)m;
    t->p[P_FXM] = 1;                                   /* last: the mix never sees BALANCE with the old WET and MIX */
}
/* the SENDS page's K3 and K4 (a page of the FX family with GR_FX, or the arch's FX page 0) */
static int wd_slot(uint32_t slot) { return slot == 2u || slot == 3u; }
#endif

/* v is a value a knob passes over: an alias, or one of FM6's bank slots without a voice */
static int enum_skip(const param_desc_t *d, int32_t v)
{
    return enum_orig(d, v) != v;
}
/* a knob moved an F_ENUM from `from` to v: past any value it skips in that direction; with none left to the end, the
 * last one it does not skip on the way from `from` (else `from`) */
static int32_t enum_step(const param_desc_t *d, int32_t from, int32_t v)
{
    int32_t dir = v > from ? 1 : -1, w = v;
    while (w != from && enum_skip(d, w))
        w = w + dir > d->max || w + dir < d->min ? from : w + dir;
    while (w == from && v != from && enum_skip(d, v))
        v -= dir;
    return w == from ? v : w;
}

/* #48: the note divisions in the order of their length, longest first (triplets between their neighbours), on the
 * knobs and the gauges; the stored values (N_DIV, N_SLDIV indices: projects, presets, the editor protocol) stay.
 * -> the shown order of d's values (index: position, entry: value), 0 = the values' own order */
static const uint8_t DIV_ORDER[10] = {9, 8, 7, 6, 0, 1, 4, 2, 5, 3};   /* 4BAR 2BAR 1/1 1/2 1/4 1/8 8T 1/16 16T 1/32 */
static const uint8_t SLDIV_ORDER[6] = {0, 3, 1, 4, 2, 5};              /* 1/8 8T 1/16 16T 1/32 32T */
static const uint8_t DTIME_ORDER[13] = {9, 8, 7, 6, 12, 0, 10, 1, 11, 4, 2, 5, 3};   /* 4BAR 2BAR 1/1 1/2 1/4D 1/4 1/8D
                                                                                      * 1/8 1/16D 8T 1/16 16T 1/32 */
/* UI order only: the append-only source/destination IDs remain unchanged in sounds and MIDI. */
static const uint8_t MSRC_ORDER[] = {0, 1, 9, 10, 11, 12, 13, 2, 3, 4, 5, 6, 7, 8};
static const uint8_t MDST_ORDER[] = {0, 1, 2, 3, 4, 5, 23, 24, 10, 11, 20,
                                      12, 13, 14, 15, 16, 17, 18, 19, 21, 22, 6, 7, 8, 9
#if FELUCCA_PAIR_MORPH
                                      , 25
#endif
#if CARAVEL_REVERB_MINIMAL
#if FELUCCA_PAIR_MORPH
                                      , 26, 27, 28
#else
                                      , 25, 26, 27
#endif
#endif
#if CARAVEL_STASIS_EXPAND
                                      , (uint8_t)(sizeof N_MDST / sizeof N_MDST[0] - 1u)   /* SCAN, the last name (it was missing: a knob turned to the end read one byte past the table) */
#endif
};
_Static_assert(sizeof MSRC_ORDER == sizeof N_MSRC / sizeof N_MSRC[0] && sizeof MDST_ORDER == sizeof N_MDST / sizeof N_MDST[0],
               "MSRC_ORDER / MDST_ORDER list every name once (param_turn indexes them up to max - min)");
_Static_assert(sizeof DIV_ORDER == sizeof N_DIV / sizeof N_DIV[0] && sizeof SLDIV_ORDER == sizeof N_SLDIV / sizeof N_SLDIV[0] &&
               sizeof DTIME_ORDER == sizeof N_DTIME / sizeof N_DTIME[0],
               "DIV_ORDER / SLDIV_ORDER / DTIME_ORDER list every name once");
static const uint8_t *enum_order(const param_desc_t *d)
{
    return d->names == N_MSRC ? MSRC_ORDER : d->names == N_MDST ? MDST_ORDER :
           d->names == N_DIV ? DIV_ORDER : d->names == N_SLDIV ? SLDIV_ORDER : d->names == N_DTIME ? DTIME_ORDER : 0;
}
static int32_t enum_rank(const param_desc_t *d, int32_t v)   /* v's place in the shown order (+ min): the gauges */
{
    const uint8_t *o = enum_order(d);
    int32_t r;
    for (r = 0; o && r < d->max - d->min; r++)
        if (o[r] == v - d->min)
            break;
    return o ? r + d->min : v;
}
/* a knob turned `steps` (signed) from v: clamped, over the shown order, past aliases (enum_step) */
static int32_t param_turn(const param_desc_t *d, int32_t v, int32_t steps)
{
#if CARAVEL_REVERB_MINIMAL
    if (d->names == N_RTYPE)
#if CARAVEL_FX_ARCH_V2
        return clamp((int32_t)fx_mode_of(v) + steps, FX_DELAY, FX_MODE_LAST);
#else
        return clamp((v < 2 ? 2 : v) + steps, 2, 3);
#endif
#endif
    const uint8_t *o = enum_order(d);
    if (o)
        return o[clamp(enum_rank(d, v) - d->min + steps, 0, d->max - d->min)] + d->min;
    if (d->names == ESYNC_NAMES) {                    /* ENV SYNC: a note value a step (the first value showing it) */
        int32_t k = clamp((int32_t)esync_idx(v) + steps, 0, ESYNC_N - 1);
        return (k * 128 + ESYNC_N - 1) / ESYNC_N;
    }
    return enum_step(d, v, clamp(v + steps, d->min, d->max));
}

static uint8_t fmt_named;        /* the last param_format was a name (F_ENUM, even "4"): ui_draw.c's digits do not roll it */

#if CARAVEL_STASIS2 && CARAVEL_STASIS_EXPAND && !FELUCCA_FM4
static const param_desc_t ST_FEED_DESC, ST_HALL_DESC;   /* (defined with BUILD's STASIS pages below; param_format shows them as gains) */
#endif
#if CARAVEL_FX_ARCH_V2 && CARAVEL_UX_SHARED_PAGES && CARAVEL_UX_LAYERS && CARAVEL_UX_EVOLVE && CARAVEL_STASIS2 && CARAVEL_STASIS_EXPAND && !FELUCCA_FM4
#define FXA_SHM_PAGES 1
#else
#define FXA_SHM_PAGES 0
#endif
#if FXA_SHM_PAGES
#include "ui_fx_mode.h"
static const param_desc_t FXA_RETURN_DESC=PD("RETURN",F_PCT,0,127,64);
#endif
/* value string (<= 5 chars) and unit for a parameter value */
static void param_format(const param_desc_t *d, int32_t v, char *val, const char **unit)
{
    *unit = "";
    fmt_named = d->fmt == F_ENUM;
    switch (d->fmt) {
    case F_PCT:                                     /* a 0..100 range (SWG) is its value, others a share of 127 */
#if CARAVEL_STASIS2 && CARAVEL_STASIS_EXPAND && !FELUCCA_FM4
        if (d == &ST_FEED_DESC || d == &ST_HALL_DESC
#if FXA_SHM_PAGES
            || d == &FXA_RETURN_DESC
#endif
            ) {  /* the hall's gains as the law gives them (fx.c ST_GAIN_Q12): 0 / 100 / 300 % */
            uint32_t g = (uint32_t)v;
            g = g <= 64u ? g * 64u : 4096u + (g - 64u) * 8192u / 63u;
            fmt_int(val, (int32_t)((g * 100u + 2048u) >> 12u));
            *unit = "%";
            break;
        }
#endif
        fmt_int(val, d->max == 100 ? v : (v * 100 + 63) / 127);
        *unit = "%";
        break;
    case F_BIPCT:                                   /* -64..63 as -100..+100 % (1.5.5, #199: each side over its own
                                                     * range; up to 1.5.1 / 64 both ways, the top read +98) */
        if (d->names == FILT_NAMES) {               /* the track's FILTER: OFF, or 1 .. 100 with LP / HP as its unit */
            if (!v) {
                str_cpy(val, "OFF", 6);
            } else {
                fmt_int(val, v < 0 ? -v * 100 / 64 : v * 100 / 63);
                *unit = FILT_NAMES[v > 0];
            }
            break;
        }
        fmt_int(val, v * 100 / 64);
        if (v > 0) {
            char t[8];
            fmt_int(t, v * 100 / 63);
            val[0] = '+';
            str_cpy(val + 1, t, 6);
        }
        *unit = "%";
        break;
    case F_TIME: {
        uint32_t ms10 = TIME_MS_X10[v & 127];
        if (ms10 < 100u) {
            fmt_fix(val, (int32_t)ms10, 1);
            *unit = "ms";
        } else if (ms10 < 10000u) {
            fmt_int(val, (int32_t)((ms10 + 5u) / 10u));
            *unit = "ms";
        } else {
            fmt_fix(val, (int32_t)(ms10 / 100u), 2);
            if (ms10 >= 100000u)
                fmt_fix(val, (int32_t)(ms10 / 1000u), 1);
            *unit = "s";
        }
        break;
    }
    case F_LFOHZ: {
        uint32_t h = LFO_HZ_X100[v & 127];
        if (h < 1000u)
            fmt_fix(val, (int32_t)h, 2);
        else
            fmt_fix(val, (int32_t)(h / 10u), 1);
        *unit = "Hz";
        break;
    }
    case F_CUTOFF: {
        uint32_t h = CUTOFF_HZ[v & 127];
        if (h < 1000u) {
            fmt_int(val, (int32_t)h);
            *unit = "Hz";
        } else {
            fmt_fix(val, (int32_t)(h / 100u), 1);
            *unit = "kHz";
        }
        break;
    }
    case F_DB:
        if (v <= 0) {
            str_cpy(val, "OFF", 6);
        } else {
            fmt_fix(val, LEVEL_DB_X10[v], 1);
            *unit = "dB";
        }
        break;
    case F_SEMI:
        fmt_int(val, v);
        if (v > 0) {
            char t[8];
            fmt_int(t, v);
            val[0] = '+';
            str_cpy(val + 1, t, 6);
        }
        *unit = "st";
        break;
    case F_ENUM:
        str_cpy(val, d->names[v < d->min ? d->min : v > d->max ? d->max : v], 6);
        if (d->unit)
            *unit = d->unit;
        break;
    case F_BPM:
        fmt_int(val, v);
        *unit = "BPM";
        break;
    case F_NOTE:
        str_cpy(val, N_NOTE[v % 12], 6);
        break;
    case F_ONOFF:
        str_cpy(val, N_ONOFF[v ? 1 : 0], 6);
        break;
    case F_STEPS:
        fmt_int(val, v);
        *unit = "STEP";
        break;
    default:
        if (d->names) {                               /* F_INT with a 0-terminated name list: the range */
            uint32_t k = 0;                           /* split evenly over the names (engine desc hooks) */
            while (d->names[k])
                k++;
            str_cpy(val, d->names[(uint32_t)(clamp(v, d->min, d->max) - d->min) * k / (uint32_t)(d->max - d->min + 1)], 6);
        } else {
            fmt_int(val, v);
        }
        if (d->unit)
            *unit = d->unit;
        break;
    }
}

/* ------------------------------------------------------------ pages --- */
enum { FAM_HOME, FAM_ENV, FAM_LFO, FAM_FX, FAM_SCL, FAM_EDIT, FAM_GLO, FAM_SAVE, FAM_ARP, FAM_SEQ, FAM_TRK,
       FAM_COUNT };
enum { SC_TRACK, SC_GLOBAL, SC_ENGINE, SC_STEP, SC_TRK };   /* SC_TRK: the TRACKS page (ui_input.c tracks_edit) */
enum { GR_NONE, GR_ADSR, GR_LFO, GR_STEPS, GR_ARP, GR_SCALE, GR_FX, GR_ROLL, GR_BROWSE, GR_SLOTS, GR_USER, GR_TRK,
       GR_SLCR, GR_MOD, GR_PATS, GR_SONG, GR_TOOLS, GR_CHORD, GR_HARMONY, GR_LINK, GR_SLICES, GR_EVENTS,
       GR_FMOP, GR_FMOP2, GR_FMENV, GR_INS, GR_DXKIT, GR_DXMOT, GR_DXSOUND, GR_DXSOUND2, GR_DXMODE, GR_DXLAYER, GR_LFO2, GR_LFO2SYNC, GR_LFOSYNC
#if FELUCCA_PAIR_MORPH
       , GR_PAIR
#if FELUCCA_HOME_PERF
       , GR_MACRO, GR_MACROMAP, GR_HOMEEDIT
#endif
#endif
#if CARAVEL_REVERB_MINIMAL
       , GR_STLAYER
#endif
#if CARAVEL_STASIS_EXPAND
       , GR_STGRAIN
#endif
#if CARAVEL_UX_EVOLVE
       , GR_EVOLVE
#endif
};

#include "ui_page_id.h"
typedef struct {
    const char *title;
    uint8_t fam, scope, graph;
    uint8_t id[4];               /* param ids; 0xFF = empty slot */
#if CARAVEL_UX_SHARED_PAGES
    uint8_t shared_key;          /* explicit backend identity, not a stored page index */
#endif
} page_t;

#if FELUCCA_PAIR_MORPH && FELUCCA_HOME_PERF && CARAVEL_UX_LAYERS && CARAVEL_UX_EVOLVE && CARAVEL_UX_SHARED_PAGES && CARAVEL_FX_ARCH_V2 && CARAVEL_STASIS2 && !FELUCCA_FM4 && FXA_SHM_PAGES && defined(CARAVEL_SHIMMER_OFF) && CARAVEL_SHIMMER_OFF
#define UXL_BUILD_PAGE_SETS 1           /* the page sets of PLAY and BUILD (ui.c, ui_uxl.c) */
#else
#define UXL_BUILD_PAGE_SETS 0
#endif
/* One place per control (owner 2026-12-19): with the page sets the track's MUTE is MIXER's K4 (VOICE 2 keeps PAN: a step locks it from
 * there), and ANALOG's filter TYPE is MORE's K3, so its FILTER page (CUT RES KTR again, EDIT 2's) is hidden. FILTER keeps its index. */
#if UXL_BUILD_PAGE_SETS
#define PG_VOICE2_K4 0xFF
#define PG_MORE_K3 P_FTYPE
#else
#define PG_VOICE2_K4 P_MUTE
#define PG_MORE_K3 P_PD_FB
#endif
static const page_t PAGES[] = {
    {"ENV", FAM_ENV, SC_TRACK, GR_ADSR, {P_ATK, P_DEC, P_SUS, P_REL} UXL_PAGE_TAG(UXL_PAGE_ENV)},
    {"ENV DEST", FAM_ENV, SC_TRACK, GR_NONE, {P_ED_FLT, P_ED_PIT, P_ED_SHP, P_ESYNC} UXL_PAGE_TAG(UXL_PAGE_NONE)},   /* (P_ED_FX: no longer a sound parameter, LATCH is on the CHORD page);
                                                                             * 1.5: ESYNC, ENV's times as note values */
#if FELUCCA_HOME_PERF
#if !CARAVEL_UX_EVOLVE                                 /* (E69: PAIR is MOVE's, in the LFO block: at the end of the table) */
    {"PAIR", FAM_ENV, SC_TRACK, GR_PAIR, {0xFF,0xFF,0xFF,0xFF} UXL_PAGE_TAG(UXL_PAGE_NONE)},
#endif
    {"MACRO 1-4", FAM_ENV, SC_TRACK, GR_MACRO, {0xFF,0xFF,0xFF,0xFF} UXL_PAGE_TAG(UXL_PAGE_NONE)},
    {"MACRO MAP", FAM_ENV, SC_TRACK, GR_MACROMAP, {0xFF,0xFF,0xFF,0xFF} UXL_PAGE_TAG(UXL_PAGE_NONE)},
#endif
    {"LFO", FAM_LFO, SC_TRACK, GR_LFO, {P_LRATE, P_LWAVE, P_LPHASE, P_LFADE} UXL_PAGE_TAG(UXL_PAGE_LFO_SOURCE)},
    {"LFO SYNC", FAM_LFO, SC_TRACK, GR_LFOSYNC, {P_LSYNC, P_LTRIG, P_LPOL, 0xFF} UXL_PAGE_TAG(UXL_PAGE_LFO_SYNC)},   /* 1.2: SYNC TRIG POL */
    {"LFO2", FAM_LFO, SC_TRACK, GR_LFO2, {0xFF, 0xFF, 0xFF, 0xFF} UXL_PAGE_TAG(UXL_PAGE_LFO2_SOURCE)},
    {"LFO2 SYNC", FAM_LFO, SC_TRACK, GR_LFO2SYNC, {0xFF, 0xFF, 0xFF, 0xFF} UXL_PAGE_TAG(UXL_PAGE_LFO2_SYNC)},
    {"LFO DEST", FAM_LFO, SC_TRACK, GR_NONE, {P_LD_PIT, P_LD_FLT, P_LD_SHP, P_LD_AMP} UXL_PAGE_TAG(UXL_PAGE_LFO_DEST)},
    {"MOD", FAM_LFO, SC_TRACK, GR_MOD, {0xFF, P_M1SRC, P_M1DST, P_M1AMT} UXL_PAGE_TAG(UXL_PAGE_MOD)},   /* KNOB 1: the slot (mod_ui_slot) */
    {"FX", FAM_FX, SC_TRACK, GR_FX, {P_DIST, P_CHOR, P_DLY, P_REV} UXL_PAGE_TAG(UXL_PAGE_NONE)},
    {"DLY", FAM_FX, SC_GLOBAL, GR_NONE, {G_DTIME, G_DFDBK, G_DCOLOR, G_DMIX} UXL_PAGE_TAG(UXL_PAGE_DELAY)},
#if FXA_SHM_PAGES
    /* Same legacy registry index, new view-only mixed scope mapping. */
    {"FX MODE", FAM_FX, SC_GLOBAL, GR_NONE, {G_RTYPE, G_RSIZE, G_RDAMP, G_DRREV} UXL_PAGE_TAG(UXL_PAGE_NONE)},
#elif CARAVEL_REVERB_MINIMAL
    /* One conditional page: HALL = TYPE SIZE DAMP; STASIS = TYPE CAPT STR MOTN.
     * page_desc switches IDs per knob without changing stored parameter IDs. */
    {"REVERB", FAM_FX, SC_GLOBAL, GR_NONE, {G_RTYPE, G_RSIZE, G_RDAMP, G_DRREV} UXL_PAGE_TAG(UXL_PAGE_NONE)},
#else
    {"REVERB", FAM_FX, SC_GLOBAL, GR_NONE, {G_RTYPE, G_RSIZE, G_RDAMP, 0xFF} UXL_PAGE_TAG(UXL_PAGE_NONE)},
#endif
    {"CHORUS", FAM_FX, SC_GLOBAL, GR_NONE, {G_CRATE, G_CDEPTH, 0xFF, 0xFF} UXL_PAGE_TAG(UXL_PAGE_CHORUS)},
#if CARAVEL_REVERB_MINIMAL
#if CARAVEL_STASIS2
    /* Keep the historical page index stable for saved HOME references; it held no live edit/action controls and was never visible. With the
     * source pages it is BUILD's SETUP: what PLAY keeps on the FX keys or does not show (TYPE, CAPT, HISTORY). The page count is limited by the
     * packed page field of the HOME store (home_store_hw.c), so no new page is appended for it */
#if CARAVEL_STASIS_EXPAND
    {"SETUP", FAM_FX, SC_GLOBAL, GR_STGRAIN, {0xFF, 0xFF, 0xFF, 0xFF} UXL_PAGE_TAG(UXL_PAGE_NONE)},
#else
    {"", FAM_FX, SC_GLOBAL, GR_STLAYER, {0xFF, 0xFF, 0xFF, 0xFF} UXL_PAGE_TAG(UXL_PAGE_NONE)},
#endif
#else
    {"LAYER", FAM_FX, SC_GLOBAL, GR_STLAYER, {G_STMODE, G_STAMT, G_STTIME, 0xFF} UXL_PAGE_TAG(UXL_PAGE_NONE)},
#endif
#if CARAVEL_STASIS_EXPAND
    /* Native FX page exposes the very SAME int16_t fields as ACTION SETUP. */
    {CARAVEL_STASIS2 ? "TEXTURE" : "GRAIN", FAM_FX, SC_GLOBAL, GR_STGRAIN, {0xFF,0xFF,0xFF,0xFF} UXL_PAGE_TAG(UXL_PAGE_NONE)},
#endif
#endif
    {"INSERT", FAM_FX, SC_TRACK, GR_INS, {P_ITYPE, P_IMIX, 0xFF, 0xFF} UXL_PAGE_TAG(UXL_PAGE_NONE)},   /* 1.5: the track's INSERT (fx.c): TYPE and dry / wet; 0.3.0: FX HOLD is KNOB 3 (no parameter), the type's curve the fourth card */
    {"INSERT 2", FAM_FX, SC_TRACK, GR_INS, {P_IA, P_IB, P_IC, P_FILT} UXL_PAGE_TAG(UXL_PAGE_NONE)},    /* .. the type's A B C (its own labels) and the track's FILTER (0.3.0) */
    {"SLICER", FAM_FX, SC_TRACK, GR_SLCR, {P_SLCR, P_SLPAT, P_SLRATE, P_SLDEPTH} UXL_PAGE_TAG(UXL_PAGE_NONE)},   /* (the FX family's order is the two-group layout's: FX|DLY, REVERB|CHORUS, INSERT|INSERT 2, SLICER with its graph) */
    {"KEY", FAM_SCL, SC_TRACK, GR_SCALE, {0xFF, P_ROOT, P_SCALE, P_QUANT} UXL_PAGE_TAG(UXL_PAGE_NONE)}, /* HARM-first: key from / root / scale / quant */
    {"CHORD", FAM_SCL, SC_TRACK, GR_CHORD, {P_CHRD, P_VOIC, P_LATCH, 0xFF} UXL_PAGE_TAG(UXL_PAGE_NONE)},   /* SCL again: the chord keys (chord.c) */
    {"HARM", FAM_SCL, SC_TRACK, GR_LINK, {0xFF, 0xFF, 0xFF, 0xFF} UXL_PAGE_TAG(UXL_PAGE_NONE)},            /* single role + conditional source and details */
    {"HARMONY", FAM_SCL, SC_GLOBAL, GR_HARMONY, {0xFF, 0xFF, 0xFF, 0xFF} UXL_PAGE_TAG(UXL_PAGE_NONE)},       /* global independent progression */
    {"EDIT 1", FAM_EDIT, SC_ENGINE, GR_NONE, {P_E0, P_E1, P_E2, P_E3} UXL_PAGE_TAG(UXL_PAGE_NONE)},
    {"EDIT 2", FAM_EDIT, SC_ENGINE, GR_NONE, {P_E4, P_E5, P_E6, P_E7} UXL_PAGE_TAG(UXL_PAGE_NONE)},
    {"SEM MODE", FAM_EDIT, SC_TRACK, GR_NONE, {P_FTYPE, P_LD_SHP, P_SPRD, 0xFF} UXL_PAGE_TAG(UXL_PAGE_NONE)},
    {"X KIT", FAM_EDIT, SC_TRACK, GR_DXKIT, {0xFF, 0xFF, 0xFF, 0xFF} UXL_PAGE_TAG(UXL_PAGE_NONE)},
    {"X-MOD", FAM_EDIT, SC_TRACK, GR_DXMOT, {0xFF, 0xFF, 0xFF, 0xFF} UXL_PAGE_TAG(UXL_PAGE_NONE)},
    {"X SOUND", FAM_EDIT, SC_TRACK, GR_DXSOUND, {0xFF, 0xFF, 0xFF, 0xFF} UXL_PAGE_TAG(UXL_PAGE_NONE)},
    {"X SOUND 2", FAM_EDIT, SC_TRACK, GR_DXSOUND2, {0xFF, 0xFF, 0xFF, 0xFF} UXL_PAGE_TAG(UXL_PAGE_NONE)},
    {"X MODE", FAM_EDIT, SC_TRACK, GR_DXMODE, {0xFF, 0xFF, 0xFF, 0xFF} UXL_PAGE_TAG(UXL_PAGE_NONE)},
    {"X LAYER", FAM_EDIT, SC_TRACK, GR_DXLAYER, {0xFF, 0xFF, 0xFF, 0xFF} UXL_PAGE_TAG(UXL_PAGE_NONE)},
    {"LANES", FAM_EDIT, SC_TRACK, GR_NONE, {P_LN0, P_LN1, P_LN2, P_LN3} UXL_PAGE_TAG(UXL_PAGE_NONE)},   /* DRUM only: the lane levels */
    {"LANES 2", FAM_EDIT, SC_TRACK, GR_NONE, {P_LN4, P_LN5, P_LN6, P_LN7} UXL_PAGE_TAG(UXL_PAGE_NONE)},
    {"SLICES", FAM_EDIT, SC_TRACK, GR_SLICES, {0xFF, 0xFF, 0xFF, 0xFF} UXL_PAGE_TAG(UXL_PAGE_NONE)},   /* SLICE only: the slices by hand (ui_slice.c) */
    {"OPERATOR", FAM_EDIT, SC_TRACK, GR_FMOP, {0xFF, 0xFF, 0xFF, 0xFF} UXL_PAGE_TAG(UXL_PAGE_NONE)},    /* FM6 only: KNOB 1 the operator, then its */
    {"OP ENV", FAM_EDIT, SC_TRACK, GR_FMENV, {0xFF, 0xFF, 0xFF, 0xFF} UXL_PAGE_TAG(UXL_PAGE_NONE)},     /* bytes of the track's patch (ui_fm6op.c): */
    {"OPERATOR 2", FAM_EDIT, SC_TRACK, GR_FMOP2, {0xFF, 0xFF, 0xFF, 0xFF} UXL_PAGE_TAG(UXL_PAGE_NONE)}, /* CRS FINE LEVEL / STG RATE LEVEL / MODE DTUN VEL */
    {"OP1 ENV", FAM_EDIT, SC_TRACK, GR_ADSR, {P_FM1_ATK, P_FM1_DEC, P_FM1_SUS, P_FM1_REL} UXL_PAGE_TAG(UXL_PAGE_NONE)},
    {"OP2 ENV", FAM_EDIT, SC_TRACK, GR_ADSR, {P_FM2_ATK, P_FM2_DEC, P_FM2_SUS, P_FM2_REL} UXL_PAGE_TAG(UXL_PAGE_NONE)},
    {"OP3 ENV", FAM_EDIT, SC_TRACK, GR_ADSR, {P_FM3_ATK, P_FM3_DEC, P_FM3_SUS, P_FM3_REL} UXL_PAGE_TAG(UXL_PAGE_NONE)},
    {"OP4 ENV", FAM_EDIT, SC_TRACK, GR_ADSR, {P_FM4_ATK, P_FM4_DEC, P_FM4_SUS, P_FM4_REL} UXL_PAGE_TAG(UXL_PAGE_NONE)},
    {"OP LEVEL", FAM_EDIT, SC_TRACK, GR_NONE, {P_FM1_LEVEL, P_FM2_LEVEL, P_FM3_LEVEL, P_FM4_LEVEL} UXL_PAGE_TAG(UXL_PAGE_NONE)},
    {"VOICE", FAM_EDIT, SC_TRACK, GR_NONE, {P_VOICE, P_GLIDE, P_GLMODE, P_PRIO} UXL_PAGE_TAG(UXL_PAGE_NONE)},
    {"VOICE 2", FAM_EDIT, SC_TRACK, GR_NONE, {P_ALLOC, P_DETUNE, P_PAN, PG_VOICE2_K4} UXL_PAGE_TAG(UXL_PAGE_NONE)},
    {"FILTER", FAM_EDIT, SC_TRACK, GR_NONE, {P_FTYPE, P_E4, P_E5, P_E7} UXL_PAGE_TAG(UXL_PAGE_NONE)},   /* ANALOG only (1.5, #104): TYPE CUT RES KTR; beside MORE (the two-group layout) */
    /* Custom: MORE gathers the single parameters that had a page each (VOICE 3's SPREAD #148, MORPH, FEEDBACK); a slot the
     * track's engine does not have is empty (more_slot_ok), so KNOB 1 is always SPREAD */
    {"MORE", FAM_EDIT, SC_TRACK, GR_NONE, {P_SPRD, P_MORPH, PG_MORE_K3, 0xFF} UXL_PAGE_TAG(UXL_PAGE_NONE)},
    /* 1.2 (Discussion #153): a family's pages go round in this order, a tap of its button each (ui.c open_family) */
    /* SAVE's pages go round PROJECT (the whole music: what is saved first), USER, PRESETS, PHRASES, TOOLS. SAVE from another page
     * enters PROJECT too (ui.c open_family; up to 1.0 USER, the quick save of 1.5, #173), whatever the order here */
    {"PROJECT", FAM_SAVE, SC_GLOBAL, GR_SLOTS, {G_SLOT, 0xFF, G_LOAD, G_SAVE} UXL_PAGE_TAG(UXL_PAGE_NONE)},
    {"USER", FAM_SAVE, SC_GLOBAL, GR_USER, {0xFF, 0xFF, 0xFF, 0xFF} UXL_PAGE_TAG(UXL_PAGE_NONE)},       /* user presets: SLOT LOAD ERASE SAVE */
    {"PRESETS", FAM_SAVE, SC_GLOBAL, GR_BROWSE, {0xFF, 0xFF, 0xFF, 0xFF} UXL_PAGE_TAG(UXL_PAGE_NONE)},   /* browser: PRESETS knob / KNOB 1 */
    {"PHRASES", FAM_SAVE, SC_GLOBAL, GR_PATS, {0xFF, 0xFF, 0xFF, 0xFF} UXL_PAGE_TAG(UXL_PAGE_NONE)},    /* pattern loader: PAT LOAD (ui.c pat_load) */
    {"TOOLS", FAM_SAVE, SC_GLOBAL, GR_TOOLS, {G_CLRSEQ, G_INITSND, 0xFF, 0xFF} UXL_PAGE_TAG(UXL_PAGE_NONE)},
    {"ARP", FAM_ARP, SC_TRACK, GR_ARP, {P_AMODE, P_ARATE, P_AOCT, P_AGATE} UXL_PAGE_TAG(UXL_PAGE_NONE)},
    {"ARP 2", FAM_ARP, SC_TRACK, GR_NONE, {P_ASWING, P_APROB, P_AHOLD, P_AORDER} UXL_PAGE_TAG(UXL_PAGE_NONE)},
    {"STEP", FAM_SEQ, SC_STEP, GR_ROLL, {0, 1, 2, 3} UXL_PAGE_TAG(UXL_PAGE_NONE)},
    {"DETAIL", FAM_SEQ, SC_STEP, GR_ROLL, {0, 1, 2, 3} UXL_PAGE_TAG(UXL_PAGE_NONE)},   /* 1.5.1 (#199): the cursor step's CHANCE RATCH NUDGE VEL
                                                             * (ui.c detail_on, ui_input.c sd_turn) */
    {"AUTOMATION", FAM_SEQ, SC_TRACK, GR_EVENTS, {0xFF, 0xFF, 0xFF, 0xFF} UXL_PAGE_TAG(UXL_PAGE_NONE)},  /* the locks, events, CHANCE and RATCH as a
                                                                             * list, PLAY and CLEAR (ui_events.c) */
    /* HOME's pages (1.2): HOME tapped on HOME the MIXER (up to 1.1.5 GLO's; LEVEL PAN REV MUTE), again CLOCK (up to 1.1.5
     * GLO > GLOBAL; its TUNE is MENU > AUDIO's now), again HOME (ui.c home_tap) */
    {"MIXER",
#if FELUCCA_HOME_PERF
    FAM_GLO,
#else
    FAM_TRK,
#endif
    SC_TRK, GR_TRK, {0, 1, 2, 3} UXL_PAGE_TAG(UXL_PAGE_NONE)},
    {"CLOCK",
#if FELUCCA_HOME_PERF
    FAM_GLO,
#else
    FAM_TRK,
#endif
    SC_GLOBAL, GR_NONE, {G_BPM, G_SWING, G_CLOCK, 0xFF} UXL_PAGE_TAG(UXL_PAGE_NONE)},
#if FELUCCA_PAIR_MORPH
#if !FELUCCA_HOME_PERF
    {"PAIR", FAM_TRK, SC_TRACK, GR_PAIR, {0xFF, 0xFF, 0xFF, 0xFF} UXL_PAGE_TAG(UXL_PAGE_NONE)},
#endif
#endif
#if FELUCCA_HOME_PERF && !CARAVEL_UX_EVOLVE             /* (E69: HOME is dissolved, no page to edit it) */
    {"HOME EDIT", FAM_TRK, SC_TRACK, GR_HOMEEDIT, {0xFF,0xFF,0xFF,0xFF} UXL_PAGE_TAG(UXL_PAGE_NONE)},
#endif
#if CARAVEL_UX_EVOLVE
    /* the setup of the EVOLVE verbs (E58): what is chosen once, the live part is in PLAY (ui_uxl.c) */
    {"RANDOM", FAM_LFO, SC_TRACK, GR_EVOLVE, {0xFF, 0xFF, 0xFF, 0xFF} UXL_PAGE_TAG(UXL_PAGE_NONE)},
    {"JOURNEY", FAM_LFO, SC_TRACK, GR_EVOLVE, {0xFF, 0xFF, 0xFF, 0xFF} UXL_PAGE_TAG(UXL_PAGE_NONE)},
#if CARAVEL_ELASTIC_P1
    {"SPRING", FAM_LFO, SC_TRACK, GR_EVOLVE, {0xFF, 0xFF, 0xFF, 0xFF} UXL_PAGE_TAG(UXL_PAGE_NONE)},
    {"SPRINGS", FAM_LFO, SC_TRACK, GR_EVOLVE, {0xFF, 0xFF, 0xFF, 0xFF} UXL_PAGE_TAG(UXL_PAGE_SPRINGS)},
#endif
#if FELUCCA_PAIR_MORPH && FELUCCA_HOME_PERF
    {"PAIR", FAM_LFO, SC_TRACK, GR_PAIR, {0xFF, 0xFF, 0xFF, 0xFF} UXL_PAGE_TAG(UXL_PAGE_NONE)},
#endif
#endif
#if CARAVEL_AFTERBURNER
    /* Append-only: keep every existing PAGES[] index stable for HOME
     * references and project/performance snapshots. FX navigation uses
     * stasis_fx_pages() and explicitly locates this page by title. */
    {"AFTER", FAM_FX, SC_GLOBAL, GR_NONE, {0xFF, 0xFF, 0xFF, 0xFF} UXL_PAGE_TAG(UXL_PAGE_NONE)},
#endif
#if CARAVEL_STASIS2
    /* A new page appended after all legacy indices: no old HOME page ref
     * changes its meaning. These fields stay volatile until FORMAT2 V5
     * serialization is separately budgeted and versioned. */
    {"REGION", FAM_FX, SC_GLOBAL, GR_STGRAIN, {0xFF,0xFF,0xFF,0xFF} UXL_PAGE_TAG(UXL_PAGE_NONE)},
#endif
#if FXA_SHM_PAGES
    /* Append only: virtual typed controls have no persisted raw parameter IDs. */
    {"SHIMMER", FAM_FX, SC_GLOBAL, GR_NONE, {0xFF,0xFF,0xFF,0xFF} UXL_PAGE_TAG(UXL_PAGE_SHIMMER)},
    {"SHIMMER ROUTE", FAM_FX, SC_GLOBAL, GR_NONE, {0xFF,0xFF,0xFF,0xFF} UXL_PAGE_TAG(UXL_PAGE_SHM_ROUTE)},
    {"HALL", FAM_FX, SC_GLOBAL, GR_NONE, {0xFF,0xFF,0xFF,0xFF} UXL_PAGE_TAG(UXL_PAGE_HALL)},
#endif
};
#define NPAGES (sizeof(PAGES) / sizeof(PAGES[0]))
#if CARAVEL_UX_SHARED_PAGES
/* Shared BUILD and PLAY lookup: a backend key must resolve uniquely in its
 * declared family. Display names and page ordinals are not identities. */
static uint32_t page_shared_index(uint32_t key, uint32_t fam)
{
    if (key == UXL_PAGE_NONE) return NPAGES;
    uint32_t found = NPAGES;
    for (uint32_t i = 0; i < NPAGES; i++)
        if (PAGES[i].shared_key == key) {
            if (found != NPAGES || PAGES[i].fam != fam) return NPAGES;
            found = i;
        }
    return found;
}
#endif
/* The final three FX V2 pages carry session-only typed targets, not HOME
 * source-page hints. Keep them outside the packed-page capacity check. */
#define NPAGES_FX_SESSION_ONLY (FXA_SHM_PAGES ? 3u : 0u)
static uint8_t mod_ui_slot;      /* the MOD page: the matrix slot (0..3) KNOB 2..4 edit */

static int more_slot_ok(uint32_t id);              /* (ui.c: MORPH / PHS FB only on the engines that have them) */
#if CARAVEL_REVERB_MINIMAL
/* Present STASIS's texture parameters without renaming HALL's SIZE / DAMP.
 * The underlying stored globals are deliberately shared. */
static const param_desc_t ST_STR_DESC = PD("STR", F_PCT, 0, 127, 90);
/* G_DRREV preserves old EVOLV data but controls the single combined MOTN.
 * G_RDAMP continues to store HALL DAMP and is not read while STASIS plays. */
static const param_desc_t ST_MOTION_DESC = PD("MOTN", F_PCT, 0, 127, 45);
#if CARAVEL_STASIS_EXPAND
#if CARAVEL_STASIS2
static const char *const N_STGRAIN[] = {"23ms","46ms","93ms","186ms"};
#else
static const char *const N_STGRAIN[] = {"93ms","186ms","372ms"};
#endif
#if CARAVEL_STASIS2
/* The capture rate decides how much audio fits in the ring: 44.1 / 22.05 / 11.025 kHz = 1.5 / 3.0 / 5.9 s.
 * It is the length of the SOURCE history, not of a grain, so the page says so. */
static const char *const N_STWINDOW[] = {"1.5s","3.0s","5.9s"};
#define ST_HISTORY_LABEL "HISTORY"
#else
static const char *const N_STWINDOW[] = {"HQ","LONG","DRONE"};
#define ST_HISTORY_LABEL "WINDOW"
#endif
static const param_desc_t ST_GRAIN_DESC[4] = {
 PE("GRAIN",N_STGRAIN,ST_GRAIN_DEFAULT),
#if CARAVEL_STASIS2
 PD("POS",F_PCT,0,127,0),
#else
 PD("SCAN",F_PCT,0,127,0),
#endif
 PE(ST_HISTORY_LABEL,N_STWINDOW,0),
 PE("REVERSE",N_ONOFF,0)
};
#if CARAVEL_STASIS2
static const param_desc_t ST_REGION_DESC[4] = {
  PD("POS",F_PCT,0,127,0),
  PD("LENGTH",F_PCT,0,127,64),
  PE("REVERSE",N_ONOFF,0),
  PE(ST_HISTORY_LABEL,N_STWINDOW,0)
};
#endif
#endif
#endif
#if CARAVEL_AFTERBURNER
static const param_desc_t AFTER_DESC[4] = {
    PE("AFTER", N_ONOFF, 0),
    {"TIME", F_INT, 10, 60, 30, 0, "s"},
    PD("AMT", F_PCT, 0, 127, 32),
    PD("DAMP", F_PCT, 0, 127, 70)
};
#endif
#if CARAVEL_STASIS2 && CARAVEL_STASIS_EXPAND && !FELUCCA_FM4
/* BUILD's STASIS pages stand where PLAY's areas do (ui_uxl.c UXL_AREA: SENDS K1..K4 = DIST CHOR STASIS REV; TEXTURE = GRAIN STR MOTN TONE;
 * REGION = POS LENGTH REVERSE SOURCE; TANK = TYPE FEED DRY HALL), the same targets, so a parameter has one knob in both. TANK is the REVERB page while the
 * TYPE is STASIS; SETUP holds what PLAY does not show (TYPE again, CAPT, HISTORY). FEED, HALL and SOURCE are not variables of int16_t: the page reads a
 * copy (sb_*) made when it asks, and its turns go to stasis_build_turn (ui_input.c) */
enum { SB_NONE, SB_TEXTURE, SB_REGION, SB_TANK, SB_SETUP };
static const char *const N_STSRC[] = {"LIVE", "NEW", "STOP", "REL", "ARM", "FRZ", "WAIT", "FILL", "LIMIT"};   /* (<= 5 chars: ui_uxl.c UXL_ST_*) */
static const param_desc_t ST_FEED_DESC = PD("FEED", F_PCT, 0, 127, 64), ST_HALL_DESC = PD("HALL", F_PCT, 0, 127, 64);
static const param_desc_t ST_TONE_DESC = {"TONE", F_INT, 0, 127, 64, 0, ""};
static const param_desc_t ST_SOURCE_DESC = PE("SOURCE", N_STSRC, 0);
static int16_t sb_feed, sb_hall, sb_state;
static uint8_t stasis_build_state(void);            /* ui_uxl.c: LIVE .. LIMIT */
static uint32_t stasis_build_kind(const page_t *pg)
{
    if (!pg || pg->scope != SC_GLOBAL) return SB_NONE;
#if FXA_SHM_PAGES
    if(str_eq(pg->title,"FX MODE"))return SB_NONE;
#endif
    if (pg->graph == GR_STGRAIN)
        return str_eq(pg->title, "TEXTURE") ? SB_TEXTURE : str_eq(pg->title, "REGION") ? SB_REGION : str_eq(pg->title, "SETUP") ? SB_SETUP : SB_NONE;
    return pg->id[0] == G_RTYPE && song.g[G_RTYPE] == 3 ? SB_TANK : SB_NONE;
}
/* HOME/INTERACT can only represent real, existing stable HP IDs. A BUILD
 * page's scope is not the storage owner of every slot (TANK's DRY is per
 * track; FEED/HALL/SOURCE are read copies). Never subtract their pointers
 * from song.g or the track array to manufacture a persisted reference. */
static inline int stasis_build_hp_target(uint32_t kind,uint32_t slot,uint32_t *track,uint32_t *id)
{
    *track=0u;
    if(song.g[G_RTYPE]!=3u) return 0;
    if(kind==SB_TANK && slot==2u){*track=1u;*id=P_DRY;return 1;}
    if((kind==SB_TANK || kind==SB_SETUP) && slot==0u){
#if FXA_SHM_PAGES
        if(kind==SB_SETUP)return 0;
#endif
        *id=G_RTYPE;return 1;
    }
#if !CARAVEL_FX_ARCH_V2
    if(kind==SB_TEXTURE && slot==1u){*id=G_RSIZE;return 1;}
#endif
    /* Runtime-only and source controls have no existing eligible HP ID. */
    return 0;
}
static const param_desc_t *stasis_build_desc(uint32_t kind, uint32_t slot, int16_t **valp)
{
    *valp = 0;
    slot &= 3u;
    if (kind == SB_TEXTURE) {
        if (slot == 0u) { *valp = &st_expand.grain; return &ST_GRAIN_DESC[0]; }
        if (slot == 1u) {
#if CARAVEL_FX_ARCH_V2
            *valp=&fx_arch_st_strength;
#else
            *valp=&song.g[G_RSIZE];
#endif
            return &ST_STR_DESC;
        }
        if (slot == 2u) { *valp = &song.g[G_DRREV]; return &ST_MOTION_DESC; }
        *valp = &stasis_tone; return &ST_TONE_DESC;
    }
    if (kind == SB_REGION) {
        if (slot == 0u) { *valp = &st_expand.scan; return &ST_REGION_DESC[0]; }
        if (slot == 1u) { *valp = &st_expand.length; return &ST_REGION_DESC[1]; }
        if (slot == 2u) { *valp = &st_expand.reverse; return &ST_REGION_DESC[2]; }
        sb_state = stasis_build_state(); *valp = &sb_state; return &ST_SOURCE_DESC;
    }
    if (kind == SB_TANK) {
        if (slot == 0u) { *valp = &song.g[G_RTYPE]; return &GP[G_RTYPE]; }
        if (slot == 1u) { sb_feed = st_hall_feed; *valp = &sb_feed; return &ST_FEED_DESC; }
        if (slot == 2u) { *valp = &TSEL->p[P_DRY]; return &TP[P_DRY]; }
        sb_hall = st_hall_ret; *valp = &sb_hall; return &ST_HALL_DESC;
    }
    /* SETUP retains CAPT and HISTORY, MODE now has its own view. */
#if FXA_SHM_PAGES
    if(!fx_mode_setup_slot(slot))return 0;
#endif
    if (slot == 0u) { *valp = &song.g[G_RTYPE]; return &GP[G_RTYPE]; }
    if (slot == 1u) { *valp = &song.g[G_DRLVL]; return &GP[G_DRLVL]; }
    if (slot == 2u) { *valp = &st_expand.quality; return &ST_REGION_DESC[3]; }
    return 0;
}
#endif
static const param_desc_t *page_desc(const page_t *pg, uint32_t slot, int16_t **valp)
{
    /* A descriptor-only query need not request the writable value pointer. */
    int16_t *unused;
    if (!valp) valp = &unused;
    uint32_t id = pg->id[slot];
#if CARAVEL_STASIS2 && !FELUCCA_FM4
    if (pg->graph == GR_FX && wd_slot(slot) && pg->id[0] == P_DIST) {   /* BUILD's SENDS page: K3 WET, K4 MIX (core.h P_FXM) */
        uint32_t wid = slot == 2u ? P_WET : P_WMIX;
        if (!wd_on(TSEL->p)) {                          /* PARALLEL: the values its mix stands for, in a copy (drawing never writes the track; the first turn converts it first, ui_input.c) */
            static int16_t shown[2];
            int32_t w, m;
            wd_view(TSEL, &w, &m);
            shown[0] = (int16_t)w; shown[1] = (int16_t)m;
            *valp = &shown[slot - 2u];
            return &TP[wid];
        }
        *valp = &TSEL->p[wid];
        return &TP[wid];
    }
#endif
#if FXA_SHM_PAGES
    if(pg->fam==FAM_FX&&str_eq(pg->title,"FX MODE")){
        *valp=0;
        switch(fx_mode_slot(fx_mode_of(song.g[G_RTYPE]),slot)){
        case 1u:*valp=&song.g[G_RTYPE];return &GP[G_RTYPE];
        case 3u:
#if CARAVEL_STASIS2 && !FELUCCA_FM4
            if(wd_on(TSEL->p))return 0; /* BALANCE: DRY is inert (WET on SENDS) */
#endif
            *valp=&TSEL->p[P_DRY];return &TP[P_DRY];
        default:return 0; /* typed FEED handled separately */
        }
    }
#endif
#if CARAVEL_STASIS2 && CARAVEL_STASIS_EXPAND && !FELUCCA_FM4
    {
        uint32_t kind = stasis_build_kind(pg);
        if (kind) return stasis_build_desc(kind, slot, valp);
    }
#endif
#if CARAVEL_STASIS2 && !FELUCCA_FM4
    if (pg->graph == GR_FX && slot == 2u && song.g[G_RTYPE] == 3)
        id = P_SSEND;                  /* BUILD's SENDS page: the delay has no ring under STASIS, the slot is the STASIS send */
#endif
#if CARAVEL_AFTERBURNER
    if (str_eq(pg->title, "AFTER")) {
        static int16_t *const fields[4] = {
            &afterburner.on, &afterburner.time, &afterburner.amt, &afterburner.damp
        };
        *valp = fields[slot];
        return &AFTER_DESC[slot];
    }
#endif
#if CARAVEL_STASIS_EXPAND
#if CARAVEL_STASIS2
    if(str_eq(pg->title,"REGION")) {
        static int16_t *const fields[4]={
            &st_expand.scan,&st_expand.length,&st_expand.reverse,&st_expand.quality
        };
        *valp=fields[slot];
        return &ST_REGION_DESC[slot];
    }
#endif
    if(pg->graph==GR_STGRAIN){
        static int16_t *const fields[4]={
            &st_expand.grain,&st_expand.scan,&st_expand.quality,&st_expand.reverse
        };
        *valp=fields[slot];
        return &ST_GRAIN_DESC[slot];
    }
#endif
#if CARAVEL_REVERB_MINIMAL
    if (pg->id[0] == G_RTYPE) {        /* the REVERB page alone */
        if (song.g[G_RTYPE] == 3) {
            /* TYPE / CAPT / STR / MOTN, without a second STASIS page */
            static const uint8_t st_ids[4] = {G_RTYPE, G_DRLVL, G_RSIZE, G_DRREV};
            id = st_ids[slot];
        } else if (slot == 3u)
            id = 0xFFu;                /* HALL: TYPE / SIZE / DAMP / empty */
    }
#endif
    if (id == 0xFFu) {
        *valp = 0;
        return 0;
    }
    if (pg->scope == SC_STEP || pg->scope == SC_TRK) {
        *valp = 0;
        return 0;
    }
    if (pg->scope == SC_GLOBAL) {
        *valp = &song.g[id];
#if CARAVEL_REVERB_MINIMAL
        if (pg->id[0] == G_RTYPE && song.g[G_RTYPE] == 3)
            return id == G_RSIZE ? &ST_STR_DESC : id == G_DRREV ? &ST_MOTION_DESC : &GP[id];
#endif
        return &GP[id];
    }
    if (pg->id[1] == P_MORPH && pg->scope == SC_TRACK && !more_slot_ok(id)) {   /* MORE: an engine without that one */
        *valp = 0;
        return 0;
    }
    if (pg->graph == GR_MOD)                          /* SRC DST AMT of the slot shown */
        id += 3u * mod_ui_slot;
    *valp = &TSEL->p[id];
    return track_desc(TSEL, id);
}

