/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 bonszaimusic
 *
 * CARAVEL_UX_LAYERS: the two live layers of the 1.0.0 concept (docs/VORSCHLAEGE_1_0_0_GESAMTMATRIX_2026-11-15.md):
 *   BUILD  the pages as they are, plus a tab "BUILD" in the header and an overview on HOME (the four tracks);
 *   PLAY   one view of its own: seven AREAS (one per button), each with one or two GROUPS of four parameters; KNOB 1..4
 *          are the four arcs of the orbit. Only what is played live: everything else is BUILD (E40).
 * HOME held 1 s toggles BUILD and PLAY (nothing else may be held); GLO tapped twice opens the menu, from BUILD only.
 * Included by ui_draw.c after home_ui.c (it reads and sets parameters through the HOME performance model, hp_get/hp_set);
 * the input hooks are called from ui_input.c and ui_layer.c. Prototype for the browser emulator (FELUCCA_WEB). */
#if defined(CARAVEL_STASIS_SCOPE_V6) && CARAVEL_STASIS_SCOPE_V6
#if !CARAVEL_STASIS2 || !CARAVEL_STASIS_EXPAND || !CARAVEL_UX_LAYERS || !CARAVEL_UX_CAPTURE
#error "STASIS Scope V6 needs STASIS2, STASIS_EXPAND, UX_LAYERS and UX_CAPTURE"
#endif
#endif
#if CARAVEL_UX_LAYERS
/* PLAY's LOOP page under SEQ (ui_loop_page.h): drawn with the SPACE PLAY painters, so the condition is theirs (the shipped
 * build); other builds keep SEQ as pause / hold to clear. */
#if CARAVEL_UX_CAPTURE && CARAVEL_FX_ARCH_V2 && CARAVEL_STASIS2 && !FELUCCA_FM4 && FXA_SHM_PAGES && defined(CARAVEL_SHIMMER_OFF) && CARAVEL_SHIMMER_OFF
#define UXL_LOOP_PAGE 1
#else
#define UXL_LOOP_PAGE 0
#endif
#if !FELUCCA_FM4
/* Configured track role, independent of the bus/EXT readiness. Bit 11 is left. */
static const uint16_t TRACK_ROLE_MASK[5][12] = {
    {0x030,0x028,0x024,0x020,0x020,0x020,0x020,0x020,0x3E0,0x7E0,0x7E0,0x3C0},
    {0xC00,0xC00,0x400,0x400,0x410,0x408,0x7FE,0x008,0x010,0x000,0x000,0x000},
    {0x0F0,0x1F8,0x1F8,0x0F0,0x000,0x000,0x79E,0xFDF,0xFDF,0x79E,0x000,0x000},
    {0x000,0x3C0,0x7E4,0x3C4,0x01F,0x3C4,0x7E4,0x3C0,0x000,0x000,0x000,0x000},
    {0x060,0x462,0x264,0x1F8,0x0F0,0xFFF,0x0F0,0x1F8,0x264,0x462,0x060,0x000}
};
static void track_role_glyph(int32_t x, int32_t y, uint32_t role, uint16_t color)
{
    if (role >= NELEM(TRACK_ROLE_MASK)) return;
    for (uint32_t row = 0; row < 12u; row++)
        for (uint32_t col = 0; col < 12u; col++)
            if (TRACK_ROLE_MASK[role][row] & (0x800u >> col))
                cv_rect(x + (int32_t)col, y + (int32_t)row, 1, 1, color);
}
#endif
/* Private BUILD-FX visual experiment. Disabled for every existing profile. */
#ifndef CARAVEL_UX_BUILD_FX_PLAY_STYLE
#define CARAVEL_UX_BUILD_FX_PLAY_STYLE 0
#endif
#ifndef CARAVEL_UX_EVOLVE
#define CARAVEL_UX_EVOLVE 0
#endif
#if !CARAVEL_UX_EVOLVE
#error "CARAVEL_UX_LAYERS requires CARAVEL_UX_EVOLVE=1 (EVOLVE=0 builds are not supported)"
#endif
/* Private, opt-in first shared-page integration. Legacy profiles unchanged. */
#ifndef CARAVEL_UX_SHARED_PAGES
#define CARAVEL_UX_SHARED_PAGES 0
#endif
#if CARAVEL_UX_BUILD_FX_PLAY_STYLE && !CARAVEL_UX_EVOLVE
#error "BUILD FX PLAY STYLE requires CARAVEL_UX_EVOLVE=1"
#endif
#if CARAVEL_UX_EVOLVE && !(FELUCCA_RANDOM_MORPH && CARAVEL_ACTION_BANKS && FELUCCA_HOME_PERF)
#error "CARAVEL_UX_EVOLVE needs the HOME performance model, ACTION banks and RANDOM MORPH"
#endif
#define UXL_KFILT 0xF0u                 /* per-track FILTER */
#define UXL_KTONE 0xF1u                 /* separate global STASIS TONE */
#define UXL_KCHORD 0xF2u                /* PLAY HARM: the chord selector (jumps at the next bar line, keeps the progress) */
#if CARAVEL_FX_ARCH_V2 && CARAVEL_UX_SHARED_PAGES
#define UXL_KFXA 0xF5u /* session-only typed FX adapter; never a persisted HP ID */
#endif
#define UXL_KLEFT 0xF3u                 /* PLAY HARM: the bars left in the chord (turn: longer / shorter; past 16: HOLD) */
#if CARAVEL_STASIS2
#include "stasis_ui_new.h"
#define UXL_KSTASIS 0xF4u               /* source REGION controls, outside persisted HOME hp_ref IDs */
enum { UXL_ST_GRAIN, UXL_ST_POS, UXL_ST_LENGTH, UXL_ST_REVERSE, UXL_ST_STATE, UXL_ST_FEED, UXL_ST_HALL, UXL_ST_STR };
static const param_desc_t UXL_ST_STATE_DESC = {"SOURCE", F_INT, 0, 3, 0, 0, ""};
/* the STASIS hall's two runtime controls (fx.c st_hall_feed / st_hall_ret): 64 = 100 %, 127 = x3 */
#if CARAVEL_UX_BUILD_FX_PLAY_STYLE
/* Display the gain law, not the encoder's normalized position. */
static void uxl_stasis_gain_fmt(char *b,uint32_t cap,int32_t value)
{
    uint32_t q=ST_GAIN_Q12(clamp(value,0,127));
    fmt_int(b,(int32_t)((q*100u+2048u)>>12u));
    str_cpy(b+str_len(b),"%",cap-str_len(b));
}
static uint8_t uxl_stasis_build_page(const page_t *pg)
{
    return (uint8_t)(pg && song.g[G_RTYPE]==3u &&
                      (pg->graph==GR_STGRAIN || pg->id[0]==G_RTYPE || pg->graph==GR_FX));
}
/* Recording state takes precedence over the region geometry. */
enum { UXL_ST_LIVE, UXL_ST_NEW, UXL_ST_STOP, UXL_ST_RELEASE, UXL_ST_ARM,
       UXL_ST_FROZEN, UXL_ST_WAIT, UXL_ST_FILL, UXL_ST_LIMIT };
static uint8_t uxl_stasis_source_state(void)
{
    return st.new_source?UXL_ST_NEW:st.stopping?UXL_ST_STOP:
           st.releasing?UXL_ST_RELEASE:st.cap_pending?UXL_ST_ARM:
           st.auto_hold?UXL_ST_FROZEN:st.region_status==STREG_WAIT?UXL_ST_WAIT:
           st.region_status==STREG_FILL?UXL_ST_FILL:
           st.region_status==STREG_LIMIT?UXL_ST_LIMIT:UXL_ST_LIVE;
}
static uint8_t stasis_build_state(void) { return uxl_stasis_source_state(); }   /* params.c: BUILD's REGION page, K4 SOURCE */
static const char *uxl_stasis_state_name(uint32_t state)
{
    static const char *const NAMES[]={"LIVE","NEW","STOP","RELEASE","ARM","FROZEN","WAIT","FILL","LIMIT"};
    return NAMES[state<=UXL_ST_LIMIT?state:UXL_ST_LIVE];
}
static const char *uxl_stasis_source_label(void)
{
    return uxl_stasis_state_name(uxl_stasis_source_state());
}
static uint8_t uxl_stasis_history_locked(void)
{
    /* Same conditions as stasis_exp_turn(2), no alternative edit path. */
    return (uint8_t)(song.g[G_DRLVL] || mod_stasis.capt || st.auto_hold ||
                     st.cap_pending || st.releasing);
}
#else
static uint8_t stasis_build_state(void)              /* (the PLAY look off: the state of the REGION page's K4 as the names list orders it) */
{
    return (uint8_t)(st.stopping ? 2 : st.auto_hold ? 5 : st.region_status == STREG_WAIT ? 6 : st.region_status == STREG_FILL ? 7 :
                     st.region_status == STREG_LIMIT ? 8 : 0);
}
#endif
static const param_desc_t *uxl_stasis_desc(uint32_t id)
{
#if CARAVEL_FX_ARCH_V2
    if(id==UXL_ST_STR)return &ST_STR_DESC;
#endif
    return id==UXL_ST_GRAIN ? &ST_GRAIN_DESC[0] :
           id==UXL_ST_POS ? &ST_REGION_DESC[0] :
           id==UXL_ST_LENGTH ? &ST_REGION_DESC[1] :
           id==UXL_ST_REVERSE ? &ST_REGION_DESC[2] :
           id==UXL_ST_FEED ? &ST_FEED_DESC :
           id==UXL_ST_HALL ? &ST_HALL_DESC :
           &UXL_ST_STATE_DESC;
}
static int16_t uxl_stasis_get(uint32_t id)
{
#if CARAVEL_FX_ARCH_V2
    if(id==UXL_ST_STR)return fx_arch_st_strength;
#endif
    return id==UXL_ST_GRAIN ? st_expand.grain :
           id==UXL_ST_POS ? st_expand.scan :
           id==UXL_ST_LENGTH ? st_expand.length :
           id==UXL_ST_REVERSE ? st_expand.reverse :
           id==UXL_ST_FEED ? (int16_t)st_hall_feed :
           id==UXL_ST_HALL ? (int16_t)st_hall_ret :
           (int16_t)st.region_status;
}
static void uxl_stasis_set(uint32_t id,int16_t value)
{
#if CARAVEL_FX_ARCH_V2
    if(id==UXL_ST_STR){fx_arch_set(FXA_STR,0,value);return;}
#endif
    if(id==UXL_ST_GRAIN)st_expand.grain=value;
    else if(id==UXL_ST_POS)st_expand.scan=value;
    else if(id==UXL_ST_LENGTH)st_expand.length=value;
    else if(id==UXL_ST_REVERSE)st_expand.reverse=value;
    else if(id==UXL_ST_FEED)st_hall_feed=(uint8_t)clamp(value,0,127);
    else if(id==UXL_ST_HALL)st_hall_ret=(uint8_t)clamp(value,0,127);
}
#endif
#if CARAVEL_STASIS2
#define UXL_KSPECIAL(x) ((x) >= UXL_KFILT && (x) <= UXL_KSTASIS)
#else
#define UXL_KSPECIAL(x) ((x) >= UXL_KFILT && (x) <= UXL_KLEFT)
#endif
static const param_desc_t UXL_FILT_DESC = {"FILTER", F_INT, -100, 100, 0, 0, ""};
#if CARAVEL_STASIS_EXPAND
static const param_desc_t UXL_STTONE_DESC = {"TONE", F_INT, 0, 127, 64, 0, ""};
#endif
static const param_desc_t UXL_FX_DESC = {"FX", F_INT, 0, 100, 0, 0, ""};
/* SPACE/FILTER: K1 edits this track's persisted P_FILT; K2..K4 are the live CRUSH/THROW/DEPTH macros (perform.c perf_k). */
static int32_t uxl_fx_get(uint32_t id) {
    if (!id) { int32_t v = tf_eff(TSEL); return v < 0 ? v * 100 / 64 : v * 100 / 63; }
    return id == 3u && !perf_harm_on() ? 100 - perf_k[3] : perf_k[id & 3u];
}
static void uxl_fx_turn(uint32_t id, uint32_t k, int32_t s)
{
    id &= 3u;
    if (id == 3u && !perf_harm_on())
        s = -s;
    int32_t delta = accel(EN_K1 + k, s, id ? 100 : 127);
    if (!id) tf_macro_turn(delta);
    else perf_k[id] = (int8_t)clamp((int32_t)perf_k[id] + delta, 0, 100);
}
static const char *uxl_fxm_label(uint32_t id) { return id == 0u ? "FILTER" : id == 1u ? "CRUSH" : id == 2u ? "THROW" : perf_harm_on() ? "SHIMR" : "DEPTH"; }
static void uxl_fx_text(uint32_t id, char *b, uint32_t n)
{
    int32_t v = uxl_fx_get(id);
    if (id == 0u) {
        if (v) { str_cpy(b, v < 0 ? "LP " : "HP ", n); fmt_int(b + 3, v < 0 ? -v : v); }
        else str_cpy(b, "OFF", n);
    } else if (id == 3u || v) {
        fmt_int(b, v);
        str_cpy(b + str_len(b), " %", n - str_len(b));
    } else {
        str_cpy(b, "OFF", n);
    }
}
#if UXL_BUILD_PAGE_SETS
#define UXL_EXTRA_BASE 128u
#define UXL_EXTRA_HARM 208u
static unsigned uxl_extra_page(unsigned group);
static unsigned uxl_extra_order(unsigned area, uint8_t *out);
static int uxl_extra_available(unsigned area, unsigned group);
static void uxl_extra_enter(unsigned group);
static const char *uxl_extra_name(unsigned group);
static void uxl_extra_draw(void);
static uint8_t uxl_in_extra;        /* 1 while a BUILD page body is drawn inside PLAY (uxl_extra_draw: MIXER, CLOCK, SONG, STEP, SAVE ...) */
static void edit_param(uint32_t slot, int32_t steps);
#endif
enum { UXL_SPACE, UXL_HARM, UXL_SHAPE, UXL_MOVE, UXL_SOUND, UXL_MIX, UXL_ARP,
#if UXL_BUILD_PAGE_SETS
       UXL_SEQ, UXL_SAVE,
#endif
       UXL_N };
#if CARAVEL_TRACK_RAILS
#define UXL_RING_INSET 4          /* the track rails own x0..7 and x232..239 */
#else
#define UXL_RING_INSET 0
#endif

typedef struct { uint8_t kind; uint16_t id; uint8_t trk; const char *lab; } uxl_tg_t;   /* trk 255: the selected track */
typedef struct { const char *name; uint8_t n; uxl_tg_t t[4]; } uxl_gr_t;
typedef struct { const char *name; uint8_t btn, ng; uxl_gr_t g[5]; } uxl_area_t;   /* (MOVE has five: LFO and the EVOLVE verbs) */

#if CARAVEL_ELASTIC_P1
#define UXL_EVN 4
#else
#define UXL_EVN 3
#endif
#define UXL_T(k, i) {HP_TRACK, (i), 255, 0}
#define UXL_G(i) {HP_GLOBAL, (i), 255, 0}
#if CARAVEL_STASIS2
#define UXL_ST(i) {UXL_KSTASIS, (i), 255, 0}
#endif
/* SOUND's third page: ANALOG's alone (DRV KTR; its KNOBS page has ATK and REL). Not "EDIT 2": that is BUILD's page CUT RES DRV KTR */
#if UXL_BUILD_PAGE_SETS
#define UXL_SOUND_C "DRIVE"
#else
#define UXL_SOUND_C "EDIT 2"
#endif
static const uxl_area_t UXL_AREA[UXL_N] = {
    /* (E61: the delay and room settings are the FX pages in BUILD; two groups at most, E40) */
    /* (E74, E77: SPACE has SENDS (all four), FILTER (the FX layer's four macros FILTER CRUSH THROW DEPTH as arcs: they stay when FX is let
     * go) and STASIS (its three and the FILTER on K4, which would be empty); the delay's own settings are BUILD's) */
    {"SPACE", B_FX,
#if CARAVEL_STASIS2
     5,
#else
     3,
#endif
     {{"SENDS", 4, {UXL_T(0, P_DIST), UXL_T(0, P_CHOR), UXL_T(0, P_DLY), UXL_T(0, P_REV)}},
      {"FILTER", 4, {{UXL_KFILT, 0, 255, 0}, {UXL_KFILT, 1, 255, 0}, {UXL_KFILT, 2, 255, 0}, {UXL_KFILT, 3, 255, 0}}},
#if CARAVEL_STASIS2
      /* Stage 3: only implemented targets. Source controls use the same
       * st_expand fields as BUILD GRAIN/REGION and the FORMAT-2 A6 codec. */
      {"TEXTURE", 4, {UXL_ST(UXL_ST_GRAIN),
#if CARAVEL_FX_ARCH_V2
       UXL_ST(UXL_ST_STR),
#else
       {HP_GLOBAL,G_RSIZE,255,"STR"},
#endif
       {HP_GLOBAL,G_DRREV,255,"MOTN"}, {UXL_KTONE, 0, 255, 0}}},
      {"REGION", 4, {UXL_ST(UXL_ST_POS), UXL_ST(UXL_ST_LENGTH), UXL_ST(UXL_ST_REVERSE), UXL_ST(UXL_ST_STATE)}},
      {"TANK", 4, {UXL_G(G_RTYPE), UXL_ST(UXL_ST_FEED), UXL_T(0, P_DRY), UXL_ST(UXL_ST_HALL)}}
#else
      {"STASIS", 4, {UXL_G(G_DRREV), UXL_G(G_STAMT), UXL_G(G_STTIME),
#if CARAVEL_STASIS_EXPAND
                      {UXL_KTONE, 0, 255, 0}
#else
                      {UXL_KFILT, 0, 255, 0}
#endif
      }}
#endif
     }},
    {"HARM", B_SCL, 1, {{"CHORDS", 4, {UXL_T(0, P_ROOT), {UXL_KCHORD, 0, 255, 0}, {UXL_KLEFT, 0, 255, 0}, UXL_T(0, P_LATCH)}}}},
    {"SHAPE", B_ENV, 2, {{"ENV", 4, {UXL_T(0, P_ATK), UXL_T(0, P_DEC), UXL_T(0, P_SUS), UXL_T(0, P_REL)}},
                         {"MACRO 1-4", 4, {{HP_MACRO, 0, 255, 0}, {HP_MACRO, 1, 255, 0}, {HP_MACRO, 2, 255, 0}, {HP_MACRO, 3, 255, 0}}}}},
#if CARAVEL_UX_EVOLVE
    /* MOVE: A the LFO; B.. EVOLVE (E55, E62): one group per verb, RANDOM, JOURNEY, ELASTIC, PAIR; the arcs are what is changed while playing */
    {"MOVE", B_LFO, 1 + UXL_EVN, {{"LFO", 4, {UXL_T(0, P_LRATE), UXL_T(0, P_LD_PIT), UXL_T(0, P_LD_FLT), UXL_T(0, P_LD_AMP)}},
                        {"RANDOM", 0, {{0}}}, {"JOURNEY", 0, {{0}}},
#if CARAVEL_ELASTIC_P1
                        {"ELASTIC", 0, {{0}}},
#endif
                        {"PAIR", 0, {{0}}}}},
#else
    {"MOVE", B_LFO, 1, {{"LFO", 4, {UXL_T(0, P_LRATE), UXL_T(0, P_LD_PIT), UXL_T(0, P_LD_FLT), UXL_T(0, P_LD_AMP)}}}},
#endif
    {"SOUND", B_EDIT, 3, {{"KNOBS", 4, {{0}, {0}, {0}, {0}}}, {"EDIT", 4, {{0}, {0}, {0}, {0}}}, {UXL_SOUND_C, 4, {{0}, {0}, {0}, {0}}}}},   /* A: the engine's four default knobs; B, C: its other EDIT slots (E50): uxl_group */
    /* MIX: CLOCK first, as BUILD's [GLO] (UX 2026-12-17: one tempo page, BPM SWG CLK, in both modes), then LEVEL */
    {"MIX", B_GLO, 2, {{"CLOCK", 3, {UXL_G(G_BPM), UXL_G(G_SWING), UXL_G(G_CLOCK), {0}}},
                       {"LEVEL", 4, {{HP_TRACK, P_LEVEL, 0, "T1"}, {HP_TRACK, P_LEVEL, 1, "T2"}, {HP_TRACK, P_LEVEL, 2, "T3"}, {HP_TRACK, P_LEVEL, 3, "T4"}}}}},
    {"ARP", B_ARP, 2, {{"ARP", 4, {UXL_T(0, P_AMODE), UXL_T(0, P_ARATE), UXL_T(0, P_AOCT), UXL_T(0, P_AGATE)}},
#if UXL_BUILD_PAGE_SETS
                       /* BUILD's ARP 2, knob for knob: one page, one name (owner 2026-12-19) */
                       {"ARP 2", 4, {UXL_T(0, P_ASWING), UXL_T(0, P_APROB), UXL_T(0, P_AHOLD), UXL_T(0, P_AORDER)}}
#else
                       {"MORE", 3, {UXL_T(0, P_ASWING), UXL_T(0, P_APROB), UXL_T(0, P_AHOLD), {0}}}
#endif
                       }},
#if UXL_BUILD_PAGE_SETS
    {"SEQ", B_SEQ, 0, {{0}}},
    {"SAVE", B_SAVE, 0, {{0}}},
#endif
};
/* the display order of the areas' chips: the panel's (FX SEL ENV LFO EDIT GLO, then ARP) */

static struct {
    uint8_t play;                       /* 0 BUILD, 1 PLAY */
    uint8_t area, grp[UXL_N];           /* legacy group last used in each area */
#if CARAVEL_UX_SHARED_PAGES
    uint16_t shared_id[UXL_N];          /* stable shared identity; zero = legacy group */
    uint16_t pl_shared_id;              /* identity at entry */
    uint8_t return_hidden, return_page, return_home; /* hidden PLAY request across BUILD fallback */
#endif
    uint8_t hot_k, hot_t;               /* the arc just turned (its value in the middle), frames left */
    uint8_t glo_n;                      /* GLO taps in a row (BUILD): two open the menu */
    uint32_t glo_ms;                    /* .. when the last was let go */
    uint32_t sig;                       /* what the PLAY view drew last */
    uint32_t hint_until;                /* entry help A: five seconds, first input dismisses */
    uint32_t lvl_t;                     /* the LEVELS screen (PLAY, HOME tapped): when it opened */
    uint8_t lvl;                        /* .. it shows how to switch between PLAY and BUILD; any input closes it */
    uint8_t cap_view, cap_auto;         /* CAPTURE: its view while REC is held; frames of the view after an action */
    uint8_t rec_viewed, seq_fired;      /* the view was shown in this REC press (no capture on release); SEQ held 700 ms cleared the loop */
    uint8_t rec_knob_used;             /* K1/K2 REC gesture always consumes the release/tap */
    uint8_t loop, loop_card;            /* the LOOP page is open (SEQ tapped); SEQ held: its actions */
    uint8_t loop_pg;                    /* .. its page: 0 LOOP, 1 VARY (SELECT) */
    uint32_t rec_t, seq_t;              /* REC / SEQ pressed since (fm1_ms | 1) */
    uint8_t mom;                        /* MOMENTARY in PLAY: the arcs (bit k) turned with LFO held, to go back when it is let go */
    uint8_t start;                      /* PLAY's start page (FX SENDS at power-on): the first FX tap lands there, as BUILD's (UX 2026-12-18) */
    int16_t mom_v[4];                   /* .. their values before */
    hp_ref_t mom_r[4];                  /* .. and what they were (the area may change while LFO is held) */
    uint8_t pv;                         /* SAFE PREVIEW: PRESETS only chooses, OCT+ loads, OCT- cancels (E10) */
    uint16_t pv_idx;                    /* the sound chosen: an index into the PRESETS list */
    uint8_t ev;                         /* EVOLVE: the verb the keys under LFO act on (0 RANDOM, 1 JOURNEY, 2 ELASTIC, 3 PAIR): the last one shown */
    uint8_t pl_area, pl_grp;            /* the area and group PLAY was entered with (HOME held: BUILD follows when they changed) */
    uint8_t el_bg;                      /* ELASTIC: the tracks (bit t) whose springs run in the background: turns are plain again */
    uint8_t inter, uset;                /* INTERACT (BUILD): the mode is on; the tracks (bit t) that have a set of their own */
    uint8_t ev_a, ev_g, ev_init;        /* EVOLVE: the group last played, an arc turned (a ROW is this group's four targets) */
} uxl;
#if CARAVEL_TRACK_RAILS
/* The shared compact bodies (ENV, LFO family, MOD) are PLAY's and BUILD's alike: both keep x0..7 and x232..239
 * free for the track rails, so the two modes draw the same body. */
static int32_t uxl_rail_inset(void){return 4;}
#else
#define uxl_rail_inset() 0
#endif
static void uxl_play_enter(void) { uxl.play = 1u; }

#define UXL_ON 1
#define UXL_PLAY (uxl.play)

static void layer_tap(uint32_t l);      /* ui_layer.c */
static void uxl_area_tap(uint32_t area);
static int uxl_free(void);
#if CARAVEL_UX_CAPTURE
static void uxl_cap_rec(void);
static void uxl_cap_loop(void);
static void uxl_cap_poll(void);
static uint32_t uxl_cap_get(uint32_t i, uint32_t what)    /* the snapshot of a track: 0 state, 1 full, 2 loop events, 3 live events */
{
    cap_view_t v;
    cap_view(i, &v);
    return what == 0u ? v.st : what == 1u ? v.full : what == 2u ? v.ln : v.rn;
}
#endif
static void action_stasis(uint32_t action);   /* action_control.c: legacy or V5 gestures */
static int page_tap(uint32_t b);        /* ui_input.c */
static void name_rename(void);          /* ui_name.c */
static int uxl_save_rename(void);
#if UXL_BUILD_PAGE_SETS
static int uxl_chords_view(void);
#endif

static const uint8_t UXL_SIN[91] = {0,4,9,13,18,22,27,31,36,40,44,49,53,58,62,66,71,75,79,83,88,92,96,100,104,108,112,116,120,124,128,132,136,139,143,147,150,154,158,161,165,168,171,175,178,181,184,187,190,193,196,199,202,204,207,210,212,215,217,219,222,224,226,228,230,232,234,236,237,239,241,242,243,245,246,247,248,249,250,251,252,253,254,254,255,255,255,255,255,255,255};
static int32_t uxl_sin(int32_t a)       /* Q8, a in degrees, any */
{
    a %= 360;
    if (a < 0) a += 360;
    if (a <= 90) return UXL_SIN[a] > 255 ? 256 : UXL_SIN[a];
    if (a <= 180) return UXL_SIN[180 - a] > 255 ? 256 : UXL_SIN[180 - a];
    if (a <= 270) return -(UXL_SIN[a - 180] > 255 ? 256 : UXL_SIN[a - 180]);
    return -(UXL_SIN[360 - a] > 255 ? 256 : UXL_SIN[360 - a]);
}

/* SOUND: the engine's EDIT slots that are not among its four default knobs (those are group A), in order, if there are any */
/* The shared UI enumerates off-screen tracks without changing keyboard ownership.
 * Leave the legacy flag-OFF definitions and selected-track expressions intact. */
#if CARAVEL_UX_SHARED_PAGES
#define UXL_CATALOG_TRACK catalog_track
static uint32_t uxl_sound_rest_for(const track_t *catalog_track, uint8_t out[8])
#else
#define UXL_CATALOG_TRACK TSEL
static uint32_t uxl_sound_rest(uint8_t out[8])
#endif
{
    const engine_t *e = ENGINES[UXL_CATALOG_TRACK->eng_req % NENGINES];
    uint32_t k, j, n = 0;
    for (k = 0; k < 8u; k++) {
        uint32_t id = (uint32_t)P_E0 + k;
        const param_desc_t *d;
        int skip = 0;
        for (j = 0; j < 4u; j++)
            if (e->knob[j] == id)
                skip = 1;
        if (skip)
            continue;
        d = track_desc(UXL_CATALOG_TRACK, id);
        if (!d || !d->label || !d->label[0] || (d->label[0] == '-' && !d->label[1]))
            continue;
        out[n++] = (uint8_t)id;
    }
    return n;
}
/* How many groups the area has (SOUND: by the engine). */
#if CARAVEL_UX_SHARED_PAGES
#define UXL_CATALOG_REST(out) uxl_sound_rest_for(catalog_track, out)
static uint32_t uxl_legacy_area_ng_for(const track_t *catalog_track, uint32_t area)
#else
#define UXL_CATALOG_REST(out) uxl_sound_rest(out)
static uint32_t uxl_legacy_area_ng(uint32_t area)
#endif
{
    if (area == UXL_SOUND) {
        uint8_t r[8];
        uint32_t n = UXL_CATALOG_REST(r);
        return n == 0u ? 1u : n <= 4u ? 2u : 3u;
    }
    return UXL_AREA[area].ng;
}
/* the group's targets (SOUND: the engine's four default knobs) */
#if CARAVEL_UX_SHARED_PAGES
static uint32_t uxl_legacy_group_for(const track_t *catalog_track, uint32_t area, uint32_t g, uxl_tg_t out[4])
#else
static uint32_t uxl_legacy_group(uint32_t area, uint32_t g, uxl_tg_t out[4])
#endif
{
    const uxl_gr_t *gr = &UXL_AREA[area].g[g];
    uint32_t k;
#if CARAVEL_STASIS2
    /* Do not repurpose HALL SIZE/DAMP as STASIS STR/MOTN when HALL is
     * selected; TANK still offers TYPE so the user can enable STASIS. */
    if(area==UXL_SPACE && (g==2u||g==3u) && song.g[G_RTYPE]!=3u) {
        for(k=0;k<4u;k++)out[k]=(uxl_tg_t){0};
        return 0u;
    }
#endif
    if (area == UXL_SOUND) {
        const engine_t *e = ENGINES[UXL_CATALOG_TRACK->eng_req % NENGINES];
        uint8_t r[8];
        uint32_t n = UXL_CATALOG_REST(r), from = g ? (g - 1u) * 4u : 0u, m = 0;
        if (g == 0u) {
            for (k = 0; k < 4u; k++)
                out[k] = (uxl_tg_t){HP_TRACK, e->knob[k], 255, 0};
            return 4;
        }
        for (k = 0; k < 4u; k++)
            out[k] = from + k < n ? (uxl_tg_t){HP_TRACK, r[from + k], 255, 0} : (uxl_tg_t){0, 0, 0, 0};
        for (k = 0; k < 4u; k++)
            m += out[k].kind != 0u;
        return m;
    }
    for (k = 0; k < 4u; k++)
        out[k] = k < gr->n ? gr->t[k] : (uxl_tg_t){0, 0, 0, 0};
#if CARAVEL_STASIS2 && !FELUCCA_FM4
    /* SENDS K3: the delay stage has no ring while the reverb TYPE is STASIS (the ring is STASIS's), so the slot is the track's
     * STASIS send (core.h P_SSEND). DLY keeps its stored value for HALL */
    if (area == UXL_SPACE && g == 0u && song.g[G_RTYPE] == 3u)
        out[2] = (uxl_tg_t){HP_TRACK, P_SSEND, 255, 0};
#endif
#if CARAVEL_FX_ARCH_V2
    /* Until the shared FX renderer registers SHM as its own typed target,
     * never present or edit an unavailable DELAY send as if it were live. */
    if(area==UXL_SPACE&&g==0u&&fx_mode_of(song.g[G_RTYPE])==FX_SHIMMER)
        out[2]=(uxl_tg_t){0};
#endif
#if CARAVEL_STASIS2 && !FELUCCA_FM4
    /* SENDS K3 and K4 are WET and MIX in every mode (core.h P_FXM, docs/WET_DRY_2026-12-06.md); a PARALLEL track shows the ones its mix stands for */
    if (area == UXL_SPACE && g == 0u) {
        out[2] = (uxl_tg_t){HP_TRACK, P_WET, 255, 0};
        out[3] = (uxl_tg_t){HP_TRACK, P_WMIX, 255, 0};
    }
#endif
    return gr->n;
}
#undef UXL_CATALOG_REST
#undef UXL_CATALOG_TRACK
#if CARAVEL_UX_SHARED_PAGES
static uint32_t uxl_legacy_area_ng(uint32_t area)
{
    return uxl_legacy_area_ng_for(TSEL, area);
}
static uint32_t uxl_legacy_group(uint32_t area, uint32_t g, uxl_tg_t out[4])
{
    return uxl_legacy_group_for(TSEL, area, g, out);
}
#endif
/* View adapters: future page selection must not change the legacy target catalog. */
#if CARAVEL_UX_SHARED_PAGES
/* Stable IDs are independent of PAGES[] indices and legacy EVOLVE rows.
 * Only audited, identical BUILD bindings enter this first catalog slice. */
enum { UXL_SHARED_CHORUS = 0x0101, UXL_SHARED_DELAY = 0x0102, UXL_SHARED_SHIMMER = 0x0103, UXL_SHARED_SHM_ROUTE = 0x0104, UXL_SHARED_HALL = 0x0105, UXL_SHARED_LFO_DEST = 0x0201, UXL_SHARED_ENV = 0x0301 };
/* legacy=255: appended shared adapter; otherwise exact existing group.
 * Profile slots are append-only and independent of physical PAGES indices. */
typedef struct { uint16_t id; uint8_t area, fam, key, slot, legacy; const char *title; } uxl_shared_t;
static const uxl_shared_t UXL_SHARED[] = {
    {UXL_SHARED_CHORUS, UXL_SPACE, FAM_FX, UXL_PAGE_CHORUS, PL_CHORUS, 255u, "CHORUS"},
#if CARAVEL_FX_ARCH_V2
    {UXL_SHARED_DELAY, UXL_SPACE, FAM_FX, UXL_PAGE_DELAY, PL_DELAY, 255u, "DLY"},
#if FXA_SHM_PAGES
    {UXL_SHARED_SHIMMER, UXL_SPACE, FAM_FX, UXL_PAGE_SHIMMER, PL_SHIMMER, 255u, "SHIMMER"},
    {UXL_SHARED_SHM_ROUTE, UXL_SPACE, FAM_FX, UXL_PAGE_SHM_ROUTE, PL_SHM_ROUTE, 255u, "SHIMMER ROUTE"},
    {UXL_SHARED_HALL, UXL_SPACE, FAM_FX, UXL_PAGE_HALL, PL_HALL, 255u, "HALL"},
#endif
#endif
    {UXL_SHARED_LFO_DEST, UXL_MOVE, FAM_LFO, UXL_PAGE_LFO_DEST, PL_LFO_DEST, 255u, "LFO DEST"},
    {UXL_SHARED_ENV, UXL_SHAPE, FAM_ENV, UXL_PAGE_ENV, PL_ENV, 0u, "ENV"},
    {UXL_LFO_SOURCE_ID, UXL_MOVE, FAM_LFO, UXL_PAGE_LFO_SOURCE, PL_LFO_SOURCE, 255u, "LFO SOURCE"},
    {UXL_LFO_SYNC_ID, UXL_MOVE, FAM_LFO, UXL_PAGE_LFO_SYNC, PL_LFO_SYNC, 255u, "LFO SYNC"},
    {UXL_LFO2_SOURCE_ID, UXL_MOVE, FAM_LFO, UXL_PAGE_LFO2_SOURCE, PL_LFO2_SOURCE, 255u, "LFO2"},
    {UXL_LFO2_SYNC_ID, UXL_MOVE, FAM_LFO, UXL_PAGE_LFO2_SYNC, PL_LFO2_SYNC, 255u, "LFO2 SYNC"},
    {UXL_MOD_ID, UXL_MOVE, FAM_LFO, UXL_PAGE_MOD, PL_MOD, 255u, "MOD"}
#if CARAVEL_UX_EVOLVE && CARAVEL_ELASTIC_P1
    ,{UXL_SPRINGS_ID, UXL_MOVE, FAM_LFO, UXL_PAGE_SPRINGS, PL_SPRINGS, 255u, "SPRINGS"}
#endif
};
/* Newly shared MOVE pages: LIVE remains a separate legacy view. */
static uint8_t uxl_move_shared_body(uint16_t id)
{
    switch(id){
    case UXL_LFO_SOURCE_ID:return 12u;
    case UXL_LFO_SYNC_ID:return 13u;
    case UXL_LFO2_SOURCE_ID:return 14u;
    case UXL_LFO2_SYNC_ID:return 15u;
    case UXL_MOD_ID:return 18u;
    default:return 0;
    }
}
/* Projection cost (#44). The memo is valid only between uxl_memo_begin() and
 * uxl_memo_end(), around the read-only PLAY frame: within it each backend index
 * is resolved once, each availability evaluated once and the last view
 * projection reused. Nothing is carried into input handling or the next frame,
 * so a change of profile, layout or capability needs no invalidation.
 * .pool, not .bss. */
enum {
    UXL_SHARED_N = NELEM(UXL_SHARED),
    UXL_SHARED_BYTES = (UXL_SHARED_N + 7u) / 8u,
    UXL_VIEW_MAX_GROUPS = NELEM(UXL_AREA[0].g) + UXL_SHARED_N,
#if UXL_BUILD_PAGE_SETS
    UXL_VIEW_CAP = NPAGES + 16u
#else
    UXL_VIEW_CAP = UXL_VIEW_MAX_GROUPS > 16u ? UXL_VIEW_MAX_GROUPS : 16u
#endif
};
_Static_assert(NPAGES <= UINT8_MAX, "backend page index and not-found sentinel");
_Static_assert(UXL_VIEW_CAP <= UINT8_MAX, "view group indices and count");
_Static_assert(UXL_N < UINT8_MAX, "memo area sentinel");

/* The bit count is logical, not the padded storage width. */
static inline int uxl_bitmap_has(const uint8_t *bits, unsigned n, unsigned k)
{
    return k < n && (bits[k >> 3] & (1u << (k & 7u))) != 0u;
}
static inline void uxl_bitmap_set(uint8_t *bits, unsigned n, unsigned k)
{
    if (k < n) bits[k >> 3] |= (uint8_t)(1u << (k & 7u));
}
static struct {
    uint8_t on, known[UXL_SHARED_BYTES], avail[UXL_SHARED_BYTES];
    uint8_t found[UXL_SHARED_BYTES], ix[UXL_SHARED_N];
    uint8_t area1, n, o[UXL_VIEW_CAP]; /* last view projection; area + 1, 0 = none */
} uxl_memo __attribute__((section(".pool")));
static __attribute__((unused)) void uxl_memo_begin(void)
{
    for (unsigned i = 0; i < UXL_SHARED_BYTES; i++)
        uxl_memo.known[i] = uxl_memo.avail[i] = uxl_memo.found[i] = 0;
    uxl_memo.area1 = 0;
    uxl_memo.on = 1;
}
static __attribute__((unused)) void uxl_memo_end(void) { uxl_memo.on = 0; }
static uint32_t uxl_shared_page(const uxl_shared_t *d)
{
    if (!uxl_memo.on) return page_shared_index(d->key, d->fam);
    uint32_t k = (uint32_t)(d - UXL_SHARED);
    if (!uxl_bitmap_has(uxl_memo.found, UXL_SHARED_N, k)) {
        uxl_memo.ix[k] = (uint8_t)page_shared_index(d->key, d->fam);
        uxl_bitmap_set(uxl_memo.found, UXL_SHARED_N, k);
    }
    return uxl_memo.ix[k];
}
static int uxl_shared_available_now(const uxl_shared_t *d)
{
#if CARAVEL_FX_ARCH_V2
    if(d->id==UXL_SHARED_DELAY && fx_mode_of(song.g[G_RTYPE])!=FX_DELAY)return 0;
#endif
    uint32_t i = uxl_shared_page(d);
    return i < NPAGES && page_visible(i);
}
static int uxl_shared_available(const uxl_shared_t *d)
{
    if (!uxl_memo.on) return uxl_shared_available_now(d);
    unsigned k = (unsigned)(d - UXL_SHARED);
    if (!uxl_bitmap_has(uxl_memo.known, UXL_SHARED_N, k)) {
        if (uxl_shared_available_now(d)) uxl_bitmap_set(uxl_memo.avail, UXL_SHARED_N, k);
        uxl_bitmap_set(uxl_memo.known, UXL_SHARED_N, k);
    }
    return uxl_bitmap_has(uxl_memo.avail, UXL_SHARED_N, k);
}
static const uxl_shared_t *uxl_shared_for_group(uint32_t area, uint32_t g)
{
    if (area >= UXL_N) return 0;
    uint32_t i, pos = uxl_legacy_area_ng(area);
    for (i = 0; i < NELEM(UXL_SHARED); i++)
        if (UXL_SHARED[i].area == area && uxl_shared_available(&UXL_SHARED[i])) {
            const uxl_shared_t *d = &UXL_SHARED[i];
            if (d->legacy != 255u) { if (g == d->legacy) return d; continue; }
            if (g == pos) return d;
            pos++;
        }
    return 0;
}
/* ENV has its existing PLAY handler until its native pilot is ported. */
static int uxl_shared_adapter(uint32_t area, uint32_t g)
{
    const uxl_shared_t *d = uxl_shared_for_group(area, g);
    return d && d->legacy == 255u;
}
static const uxl_shared_t *uxl_shared_by_id(uint16_t id)
{
    uint32_t i;
    for (i = 0; i < NELEM(UXL_SHARED); i++)
        if (UXL_SHARED[i].id == id) return &UXL_SHARED[i];
    return 0;
}
static const uxl_shared_t *uxl_shared_lookup_page(const page_t *pg)
{
    uint32_t i;
    for (i = 0; i < NELEM(UXL_SHARED); i++) {
        uint32_t pi = uxl_shared_page(&UXL_SHARED[i]);
        if (pi < NPAGES && &PAGES[pi] == pg) return &UXL_SHARED[i];
    }
    return 0;
}
static const uxl_shared_t *uxl_shared_for_page(const page_t *pg, uint32_t *group)
{
    uint32_t i, j;
    for (i = 0; i < NELEM(UXL_SHARED); i++) {
        const uxl_shared_t *d = &UXL_SHARED[i];
        uint32_t pi = uxl_shared_page(d);
        if (pi >= NPAGES || &PAGES[pi] != pg || !uxl_shared_available(d)) continue;
        if (group) {
            if (d->legacy != 255u) *group = d->legacy;
            else {
                *group = uxl_legacy_area_ng(d->area);
                for (j = 0; j < i; j++)
                    if (UXL_SHARED[j].legacy == 255u && UXL_SHARED[j].area == d->area &&
                        uxl_shared_available(&UXL_SHARED[j])) (*group)++;
            }
        }
        return d;
    }
    return 0;
}
#endif
static uint32_t uxl_area_ng(uint32_t area)
{
    uint32_t n = uxl_legacy_area_ng(area);
#if CARAVEL_UX_SHARED_PAGES
    uint32_t i;
    for (i = 0; i < NELEM(UXL_SHARED); i++)
        if (UXL_SHARED[i].legacy == 255u && UXL_SHARED[i].area == area && uxl_shared_available(&UXL_SHARED[i])) n++;
#endif
    return n;
}
static uint32_t uxl_group(uint32_t area, uint32_t g, uxl_tg_t out[4])
{
#if CARAVEL_UX_SHARED_PAGES
    const uxl_shared_t *d = uxl_shared_for_group(area, g);
    if (d && d->legacy == 255u) {
        const page_t *pg = &PAGES[uxl_shared_page(d)];
        uint32_t k, n = 0;
        for (k = 0; k < 4u; k++) {
            out[k] = (uxl_tg_t){0};
#if FXA_SHM_PAGES
            if(fx_arch_ui_page(pg)){
                unsigned id=255u;
                const param_desc_t *typed=fx_arch_ui_desc(pg,k,&id);
                if(typed){out[k]=(uxl_tg_t){UXL_KFXA,(uint16_t)id,255,typed->label};n=k+1u;}
                continue;
            }
#endif
            if(d->id==UXL_LFO2_SOURCE_ID||d->id==UXL_LFO2_SYNC_ID){
                uint32_t id=lfo2_page_target(pg->graph,k);
                if(id){out[k]=(uxl_tg_t){HP_LFO2,(uint16_t)id,255,0};n=k+1u;}
                continue;
            }
            if (pg->id[k] == 0xFFu) continue;
            uint32_t id=pg->id[k];
            /* MOD K1 is a selector, not a HOME/EVOLVE parameter. K2..4
             * point to the selected real slot just as page_desc does. */
            if(d->id==UXL_MOD_ID)id+=3u*(mod_ui_slot<NMSLOT?mod_ui_slot:NMSLOT-1u);
            out[k] = (uxl_tg_t){pg->scope == SC_GLOBAL ? HP_GLOBAL : HP_TRACK, (uint16_t)id, 255, 0};
            /* the CHORUS graphic says RATE / DEPTH: so do PLAY's header line and overlays (else the short "CRT" / "CDP") */
            if (d->id == UXL_SHARED_CHORUS)
                out[k].lab = k == 0u ? "RATE" : "DEPTH";
            n = k + 1u; /* span, not population: retain sparse slots */
        }
        return n;
    }
    if (area >= UXL_N || g >= uxl_legacy_area_ng(area)) {
        uint32_t k;
        for (k = 0; k < 4u; k++) out[k] = (uxl_tg_t){0};
        return 0;
    }
#endif
#if FXA_SHM_PAGES
    if(area==UXL_SPACE&&g==4u){
        for(unsigned k=0;k<4u;k++)out[k]=(uxl_tg_t){0};
        out[0]=(uxl_tg_t){HP_GLOBAL,G_RTYPE,255,"MODE"};
        if(fx_mode_slot(fx_mode_of(song.g[G_RTYPE]),1u))
            out[1]=(uxl_tg_t){UXL_KFXA,FXA_ST_FEED,255,"FEED"};
#if FX_MODE_NO_DRY
        return 2u;      /* no track DRY here: WET / MIX live on SENDS */
#else
        out[2]=(uxl_tg_t){HP_TRACK,P_DRY,255,"DRY"};
        return 3u;
#endif
    }
#endif
    uint32_t n=uxl_legacy_group(area, g, out);
#if CARAVEL_FX_ARCH_V2 && CARAVEL_UX_SHARED_PAGES && !(CARAVEL_STASIS2 && !FELUCCA_FM4)   /* (with WET / DRY the SENDS page's K3 is WET in SHIMMER too) */
    if(area==UXL_SPACE&&g==0u&&fx_mode_of(song.g[G_RTYPE])==FX_SHIMMER)
        out[2]=(uxl_tg_t){UXL_KFXA,FXA_SEND,255,0};
#endif
    return n;
}
static hp_ref_t uxl_ref(const uxl_tg_t *t)
{
    hp_ref_t r = {0};
    r.kind = t->kind;
    r.id = t->id;
    r.track = t->trk == 255 ? song.sel : t->trk;
    r.engine = 255;
    return r;
}

/* F6 A: two short hints on entry, no help gesture on HOME.
 * Millisecond subtraction also handles wrap of fm1_ms. */
static uint32_t uxl_start_help(void)
{
    int32_t left=(int32_t)(uxl.hint_until-fm1_ms);
    if(!uxl.play || !uxl.hint_until || left<=0)return 0;
    return left>2500?1u:2u;
}

static uint32_t uxl_area_btn(void) { return UXL_AREA[uxl.area].btn; }
#if CARAVEL_UX_SHARED_PAGES
static uint32_t uxl_shared_group_for_id(uint32_t area, uint16_t id)
{
    const uxl_shared_t *d = uxl_shared_by_id(id);
    uint32_t g;
    if (!d || d->area != area || !uxl_shared_available(d)) return uxl_area_ng(area);
    if (d->legacy != 255u) return d->legacy;
    for (g = uxl_legacy_area_ng(area); g < uxl_area_ng(area); g++)
        if (uxl_shared_for_group(area, g) == d) return g;
    return uxl_area_ng(area);
}
static void uxl_group_set(uint32_t area, uint32_t g)
{
    const uxl_shared_t *d = uxl_shared_for_group(area, g);
    uxl.shared_id[area] = d ? d->id : 0;
    if (!d) {
#if UXL_BUILD_PAGE_SETS
        if (g >= UXL_EXTRA_BASE) {
            uxl.grp[area] = (uint8_t)g;
            uxl_extra_enter(g);
            return;
        }
#endif
        uxl.grp[area] = (uint8_t)(g < uxl_legacy_area_ng(area) ? g : 0u);
    }
#if CARAVEL_UX_EVOLVE && CARAVEL_ELASTIC_P1
    if (area==UXL_MOVE) hp_el_setup_page=0; /* temporary fallback ends on navigation */
#endif
}
#define UXL_VIEW_EMPTY UINT32_MAX
/* Stable ordering keys, not visible positions. Legacy protected anchors keep
 * each pilot area nonempty; no final pin policy for verbs is chosen here. */
static uint32_t uxl_shared_rank(const uxl_shared_t *d)
{
    if (d->legacy != 255u) return d->legacy;
#if CARAVEL_FX_ARCH_V2 && CARAVEL_STASIS2
    if (d->area == UXL_SPACE) {
        switch (d->id) {
        case UXL_SHARED_CHORUS:
#if FXA_SHM_PAGES
            return 8u;
#else
            return 1u;
#endif
        case UXL_SHARED_DELAY: return 4u;
        case UXL_SHARED_SHIMMER: return 5u;
        case UXL_SHARED_SHM_ROUTE: return 6u;
        case UXL_SHARED_HALL: return 7u;
        }
    }
#endif
    return 16u + d->slot;
}
static uint32_t uxl_group_rank(uint32_t area, uint32_t g)
{
    const uxl_shared_t *d = uxl_shared_for_group(area, g);
    if (d) return uxl_shared_rank(d);
#if CARAVEL_FX_ARCH_V2 && CARAVEL_STASIS2
    /* Match uxl_fx_order, including hidden-page fallback. Raw IDs unchanged. */
#if FXA_SHM_PAGES
    static const uint8_t FX_RANK[5] = {0,9,3,2,1};
#else
    static const uint8_t FX_RANK[5] = {0,9,3,2,8};
#endif
    if (area == UXL_SPACE && g < 5u) return FX_RANK[g];
#endif
    return g;
}
_Static_assert(PL_LFO_DEST == 5 && PL_LFO_SOURCE == 7 && PL_LFO_SYNC == 8, "pls_lean() names these shared slots");
#if CARAVEL_UX_SHARED_PAGES && CARAVEL_UX_EVOLVE && CARAVEL_ELASTIC_P1
_Static_assert(PL_SPRINGS == 12, "pls_lean() names the SPRINGS slot");
#endif
/* The set of pages PLAY shows (ui_play_sets.h): the first group of every area is always shown, the others by the
 * active set. BUILD shows all of them (uxl.play 0). */
/* the set bit of a group, 255 when it has none (the first group of an area is always shown) */
static unsigned uxl_set_bit(uint32_t area, uint32_t g)
{
    const uxl_shared_t *d = uxl_shared_for_group(area, g);
    if (d && d->legacy == 255u) return pls_bit_shared(d->slot);
    {
        unsigned leg = d ? d->legacy : g;
        return leg == 0u ? 255u : pls_bit_legacy(area, leg);
    }
}
static int uxl_set_shown(uint32_t area, uint32_t g)
{
    unsigned bit = uxl_set_bit(area, g);
    if (bit == 255u) return 1;                                              /* the first group, or a group without a bit */
    return pls_member(&play_sets, pls_active(&play_sets), bit);
}
static int uxl_view_member(uint32_t area, uint32_t g)
{
#if UXL_BUILD_PAGE_SETS
    if (g >= UXL_EXTRA_BASE) return uxl_extra_available(area, g);
#endif
    const uxl_shared_t *d = uxl_shared_for_group(area, g);
    if (uxl.play && !uxl_set_shown(area, g)) return 0;
#if UXL_BUILD_PAGE_SETS
    if (d) return 1;
#else
    if (d) return pl_member(&pl_committed, d->slot);
#endif
    if (area == UXL_SHAPE && g == 0u) return 0; /* ENV missing or ineligible */
#if CARAVEL_STASIS2
    if (area == UXL_SPACE && (g == 2u || g == 3u) && song.g[G_RTYPE] != 3u) return 0;
#endif
    return g < uxl_legacy_area_ng(area);
}
static uint32_t uxl_view_resolve(uint32_t area, uint32_t rank);
static uint32_t uxl_group_now(void)
{
    uint32_t a = uxl.area;
#if UXL_BUILD_PAGE_SETS
    if (!uxl.shared_id[a] && uxl.grp[a] >= UXL_EXTRA_BASE && uxl_extra_available(a, uxl.grp[a]))
        return uxl.grp[a];
#endif
    if (uxl.shared_id[a]) {
        const uxl_shared_t *d = uxl_shared_by_id(uxl.shared_id[a]);
        if (d && d->area == a) {
            uint32_t g = uxl_shared_group_for_id(a, d->id);
            if (g < uxl_area_ng(a) && uxl_view_member(a, g)) return g;
#if CARAVEL_UX_EVOLVE && CARAVEL_ELASTIC_P1
            if (d->id==UXL_SPRINGS_ID) return 3u; /* hidden: protected ELASTIC */
#endif
            /* Do not overwrite the requested identity on a context change. */
            return uxl_view_resolve(a, uxl_shared_rank(d));
        }
    }
#if CARAVEL_FX_ARCH_V2 && CARAVEL_STASIS2
    if(a==UXL_SPACE && fx_mode_of(song.g[G_RTYPE])!=3u &&
       (uxl.grp[a]==2u || uxl.grp[a]==3u))return 4u;
#endif
    uint32_t g = uxl.grp[a] < uxl_legacy_area_ng(a) ? uxl.grp[a] : 0u;
    return uxl_view_member(a,g) ? g : uxl_view_resolve(a,uxl_group_rank(a,g));
}
#else
static uint32_t uxl_group_now(void) { return uxl.grp[uxl.area] < uxl_area_ng(uxl.area) ? uxl.grp[uxl.area] : 0u; }
#endif

#if CARAVEL_UX_EVOLVE
/* ------------------------------------------------------------------ EVOLVE ---
 * RANDOM, JOURNEY, ELASTIC and PAIR as groups B.. of MOVE (E55). The machinery is the existing ACTION banks' (action_control.c):
 * MOVE B..E show the verb's SETUP on the four arcs (action_setup_caption / action_setup_turn), and the verbs are the four keys
 * D5 E5 F5 G5 held with LFO (A1..A4, as under SEL for HARM). The targets of a morph are what PLAY shows: the HOME rows are
 * written from the PLAY groups (uxl_hp_sync), a ROW is the group last played, a TRACK all of its groups. */
static void action_key(uint32_t key);   /* action_control.c */
static const uint8_t UXL_EVB[UXL_EVN] = {0u, ACT_BANK_JOURNEY,
#if CARAVEL_ELASTIC_P1
    ACT_BANK_ELASTIC,
#endif
    2u};
#define UXL_EV_PAIR (UXL_EVN - 1u)
static const char *const UXL_EVNAME[UXL_EVN] = {"RANDOM", "JOURNEY",
#if CARAVEL_ELASTIC_P1
    "ELASTIC",
#endif
    "PAIR"};
#if CARAVEL_UX_SHARED_PAGES && CARAVEL_ELASTIC_P1
static int uxl_springs_view(void)
{
    if(uxl.area!=UXL_MOVE)return 0;
    const uxl_shared_t *d=uxl_shared_for_group(UXL_MOVE,uxl_group_now());
    return d&&d->id==UXL_SPRINGS_ID;
}
static int uxl_el_page2(void){return uxl_springs_view()||(hp_el_setup_page&1u);}
#else
#define uxl_el_page2() (hp_el_setup_page & 1u)
#endif
static int uxl_ev_group(void) {
#if CARAVEL_UX_SHARED_PAGES && CARAVEL_ELASTIC_P1
    if(uxl_springs_view())return 2;
#endif
    return uxl.area == UXL_MOVE && uxl_group_now() >= 1u
#if CARAVEL_UX_SHARED_PAGES
    && uxl_group_now() <= UXL_EVN
#endif
    ? (int)uxl_group_now() - 1 : -1; }   /* the verb on show */
static void uxl_ev_loc(void)            /* the group last played: called when an arc of it is turned (not an EVOLVE group) */
{
    if (uxl_ev_group() < 0
#if CARAVEL_UX_SHARED_PAGES
        && uxl_group_now() < uxl_legacy_area_ng(uxl.area)
#endif
    ) {
        uxl.ev_a = uxl.area;
        uxl.ev_g = (uint8_t)uxl_group_now();
    }
}
/* Default target rows use the legacy catalog, not the visible page list. Keep its
 * order and dynamic bindings independent of view/profile selection. MOVE: LFO
 * only; MIX: no default morph targets. ROW still uses the last legacy group played. */
#if CARAVEL_UX_SHARED_PAGES
static uint32_t uxl_default_target_ng_for(const track_t *catalog_track, uint32_t area)
{
    return area == UXL_MOVE ? 1u : area == UXL_MIX ? 0u : uxl_legacy_area_ng_for(catalog_track, area);
}
#endif
static uint32_t uxl_default_target_ng(uint32_t area)
{
#if CARAVEL_UX_SHARED_PAGES
    return uxl_default_target_ng_for(TSEL, area);
#else
    return area == UXL_MOVE ? 1u : area == UXL_MIX ? 0u : uxl_legacy_area_ng(area);
#endif
}
/* The HOME rows of all tracks are written from the default target catalog. */
#if CARAVEL_UX_SHARED_PAGES
/* A single catalog adapter feeds both the default HOME rows and the read-only
 * target summary. Page visibility/profile is deliberately not consulted. */
static hp_ref_t uxl_catalog_ref(uint32_t t,const uxl_tg_t *g)
{
    hp_ref_t r={0};
    if(!g->kind||UXL_KSPECIAL(g->kind))return r;
    r.kind=g->kind;r.id=g->id;r.track=g->trk;r.engine=255u;
    if(r.kind==HP_TRACK){
        uint32_t owner=r.track==255u?t:r.track;
        if(owner>=NTRK||r.id>=P_COUNT)return (hp_ref_t){0};
        r=hp_track_ref(owner,r.id,0);
        r.track=g->trk;
    }else if(r.kind==HP_GLOBAL&&r.id>G_CDEPTH&&r.id!=G_RTYPE)return (hp_ref_t){0};
    return r;
}
#endif
static void uxl_hp_sync(void)
{
    uint32_t t, a, g, k, r, keep = song.sel;
    for (t = 0; t < NTRK; t++) {
        hp_track_t *h = &hp.track[t];
        uint32_t act = 0;
        if (uxl.uset & (1u << t))                        /* a set made in INTERACT stays as it is */
            continue;
#if !CARAVEL_UX_SHARED_PAGES
        song.sel = (uint8_t)t;
#endif
        r = 0;
        for (a = 0; a < UXL_N; a++) {
#if CARAVEL_UX_SHARED_PAGES
            uint32_t ng = uxl_default_target_ng_for(&trk[t], a);
#else
            uint32_t ng = uxl_default_target_ng(a);
#endif
            for (g = 0; g < ng; g++) {
                uxl_tg_t tg[4];
#if CARAVEL_UX_SHARED_PAGES
                uxl_legacy_group_for(&trk[t], a, g, tg);
#else
                uxl_legacy_group(a, g, tg);
#endif
                for (k = 0; k < 4u; k++) {
#if CARAVEL_UX_SHARED_PAGES
                    hp_ref_t x=uxl_catalog_ref(t,&tg[k]);
#else
                    hp_ref_t x = {0};
                    if (tg[k].kind && !UXL_KSPECIAL(tg[k].kind)) {
                        x.kind = tg[k].kind;
                        x.id = tg[k].id;
                        x.track = tg[k].trk;
                        x.engine = 255;
                        /* The set is saved with the project: only what the codec takes may stand in it (one other entry and the
                         * whole project cannot be saved). An engine control is stored as slot + engine (as hp_track_ref does);
                         * a global the format cannot hold (STASIS MOTN) is no target. */
                        if (x.kind == HP_TRACK && x.id >= P_E0) {
                            x.aux = 1;
                            x.id = (uint16_t)(x.id - P_E0);
                            x.engine = trk[x.track == 255 ? t : x.track].eng_req;
                        }
                        else if (x.kind == HP_GLOBAL && x.id > G_CDEPTH && x.id != G_RTYPE)    /* (uxl_inter_ref's rule) */
                            x = (hp_ref_t){0};
                    }
#endif
                    h->cell[r][k] = x;
                }
                if (t == keep && a == uxl.ev_a && g == uxl.ev_g)
                    act = r;
                r++;
            }
        }
        h->count = (uint8_t)r;
        h->active = (uint8_t)act;
    }
#if !CARAVEL_UX_SHARED_PAGES
    song.sel = (uint8_t)keep;
#endif
}
#if CARAVEL_ELASTIC_P1
/* ELASTIC in PLAY (E57): armed with A1, then every arc of every area whose parameter the springs allow is a spring, up to four
 * at a time (the one touched longest ago is let go for a fifth). No CELL or ROW: the springs are bound to the parameters, in a
 * HOME row of their own (UXL_EL_ROW) that nothing else writes. A1 again lets all go. */
#define UXL_EL_ROW 31u
static uint32_t uxl_el_age[NTRK][HP_ER_MAX];
static int uxl_el_slot_of(uint32_t t, uint32_t id)
{
    uint32_t k;
    for (k = 0; k < HP_ER_MAX; k++)
        if ((hp_er_track[t].valid & (1u << k)) && hp_er_track[t].id[k] == id)
            return (int)k;
    return -1;
}
static void uxl_el_arm_toggle(void)
{
    uint32_t t = song.sel;
    if (hp_el1.on) {
        hp_elastic_p1_clear_current();
        ui_message("ELASTIC OFF");
        ui.force = 1;
        return;
    }
    if (pair_member(&trk[t])) {
        ui_message("NOT ON A PAIR TRACK");
        return;
    }
    hp_el_scope = 1;
    uxl.el_bg &= (uint8_t)~(1u << t);
    hp_er_reset(&hp_er, (uint8_t)t, (uint8_t)UXL_EL_ROW, trk[t].engine);
    memset(hp.track[t].cell[UXL_EL_ROW], 0, sizeof hp.track[t].cell[UXL_EL_ROW]);
    hp_el1.on = 1;
    hp_el1.track = (uint8_t)t;
    hp_el1.row = (uint8_t)UXL_EL_ROW;
    hp_el1.slot = 255u;
    hp_el1.id = 0u;
    hp_el1.engine = trk[t].engine;
    hp_el_pick = 0u;
    hp_el_row_held = 0u;
    hp_el_free_track[t] = 1u;
    hp_elastic_p1_publish();
    ui_message("ARMED: TURN ANY KNOB");
    ui.force = 1;
}
static void uxl_el_clamp(uint32_t t, uint32_t slot)    /* a spring inside its (new) range */
{
    hp_elastic_t *e = &hp_er_track[t].spring[slot];
    hp_et_t *m = &hp_el_row_time_track[t][slot];
    hp_elastic_cfg_t cf = hp_el_scfg[t][slot];
    if (!hp_elastic_limit(e, cf)) {
        hp_et_cancel(e, m);
    } else {
        e->x = hp_et_clamp_x(e, e->x, cf);
        m->start_q8 = hp_et_clamp_x(e, m->start_q8, cf);
        m->goal_q8 = hp_et_clamp_x(e, m->goal_q8, cf);
    }
}
static void uxl_el_stamp(uint32_t t, uint32_t slot)    /* a touch: the spring takes the settings as they are now (the brush) */
{
    uint8_t old_range = hp_el_scfg[t][slot].range;
    hp_el_stimes[t][slot].pull = hp_el_times_track[t].pull;
    hp_el_stimes[t][slot].back = hp_el_times_track[t].back;
    hp_el_stimes[t][slot].bounce = hp_el_times_track[t].bounce;
    hp_el_scfg[t][slot] = hp_el_cfg_track[t];
    if (hp_el_scfg[t][slot].range < old_range)
        uxl_el_clamp(t, slot);
}
static void uxl_el_bg_toggle(void)                /* A2: the springs into the background (they run on), turns are plain; again: turns pull again */
{
    uint32_t t = song.sel;
    if (!hp_el1.on || !hp_el_free_track[t]) {
        ui_message("ELASTIC: A1 FIRST");
        return;
    }
    uxl.el_bg ^= (uint8_t)(1u << t);
    ui_message(uxl.el_bg & (1u << t) ? "SPRINGS RUN ON: TURNS ARE PLAIN" : "SPRINGS ON: TURNS PULL");
    ui.force = 1;
}
static int uxl_el_turn(hp_ref_t r0, int32_t s)   /* an arc turned while armed: 1 if it was a spring */
{
    uint32_t t = song.sel, id, k;
    int slot;
    const param_desc_t *d;
    hp_ref_t v;
    if (!hp_el1.on || !hp_el_free_track[t] || r0.kind != HP_TRACK || (uxl.el_bg & (1u << t)))
        return 0;                                       /* (in the background: the arc sets its value as usual) */
    id = hp_tid(r0);
#if CARAVEL_UX_SHARED_PAGES
    if(hp_owner(r0)!=t||id>=P_COUNT||(r0.engine!=255u&&r0.engine!=trk[t].eng_req))return 0;
#endif
    v = hp_track_ref(t, id, 0);
    d = track_desc(&trk[t], id);
    if (id >= P_COUNT || !d || !hp_elastic_p1_ref_target(v, t))
        return 0;                                       /* not a spring parameter: the arc sets it as usual */
    slot = uxl_el_slot_of(t, id);
    if (slot < 0) {
        for (k = 0; k < HP_ER_MAX; k++)
            if (!(hp_er.valid & (1u << k))) {
                slot = (int)k;
                break;
            }
        if (slot < 0) {                                 /* all four busy: the one touched longest ago goes */
            slot = 0;
            for (k = 1; k < HP_ER_MAX; k++)
                if ((int32_t)(uxl_el_age[t][slot] - uxl_el_age[t][k]) > 0)
                    slot = (int)k;
            hp_er_unbind(&hp_er, (uint32_t)slot);
            hp_er_audio[t][slot] = 0u;
            hp_et_reset(&hp_el_row_time[slot]);
        }
#if !CARAVEL_UX_SHARED_PAGES
        hp_rm_disengage(v);                             /* a spring owns this target now */
#endif
        hp.track[t].cell[UXL_EL_ROW][slot] = v;
        if (!hp_er_bind(&hp_er, (uint32_t)slot, (uint16_t)id, trk[t].p[id], d->min, d->max, fm1_ms))
            return 0;
        hp_et_reset(&hp_el_row_time[slot]);
        hp_el_stimes[t][slot] = hp_el_times_track[t];   /* a new spring starts with the track's settings, then has its own */
        hp_el_scfg[t][slot] = hp_el_cfg_track[t];
    }
#if CARAVEL_UX_SHARED_PAGES
    hp_rm_disengage(v); /* successful binding or re-touch owns the actual target */
#endif
    uxl_el_age[t][slot] = fm1_ms;
    uxl_el_stamp(t, (uint32_t)slot);                    /* (the spring takes the settings of the moment: PULL, RETURN, BOUNCE, RANGE) */
    if (!hp_el_row_held) {
        hp_et_touch(&hp_er.spring[slot], &hp_el_row_time[slot], s, fm1_ms, hp_el_stimes[t][slot], hp_el_scfg[t][slot]);
        hp_er.last = (uint8_t)slot;
    }
    hp_elastic_p1_publish();
    ui.force = 1;
    return 1;
}
/* A2 FREE (the springs run on in the background): a plain turn of a sprung parameter frees it, the value set wins and
 * the other springs run on. Called before the value is set, so the spring's audio offset is gone when it lands. */
static void uxl_el_bg_free(hp_ref_t r)
{
    uint32_t t;
    if (r.kind != HP_TRACK || (t = hp_owner(r)) >= NTRK) return;
    if (!hp_el1_track[t].on || !hp_el_free_track[t] || !(uxl.el_bg & (1u << t))) return;
#if CARAVEL_UX_SHARED_PAGES
    if (r.engine != 255u && r.engine != trk[t].eng_req) return;
#endif
    if (uxl_el_slot_of(t, hp_tid(r)) >= 0) hp_elastic_p1_manual(t, hp_tid(r));
}
/* the setup (E59, E63): page 1 is PULL RETURN RANGE BOUNCE as they are now: they stay when you change page, a touch of a parameter hands
 * them to its spring (each spring keeps its own until it is touched again), and a turn also acts live on the spring touched last.
 * Page 2 (A4 held) is for the track: COUPLE REFLECT SEED. */
static int uxl_el_cur(void)                     /* the spring touched last, -1: none */
{
    uint32_t t = song.sel;
    if (hp_el1.on && hp_el_free_track[t] && hp_er.last < HP_ER_MAX && (hp_er.valid & (1u << hp_er.last)))
        return (int)hp_er.last;
    return -1;
}
static void uxl_el_cap_ex(uint32_t k, char *name, char *value, int page2, int tmpl)
{
#if CARAVEL_UX_SHARED_PAGES && CARAVEL_ELASTIC_PLAYABLE
    uint32_t t=song.sel;
    hp_et_cfg_t tm=hp_el_times_track[t];hp_elastic_cfg_t cf=hp_el_cfg_track[t];
    int cur=tmpl||page2?-1:uxl_el_cur();
    if(cur>=0){tm=hp_el_stimes[t][cur];cf=hp_el_scfg[t][cur];}
    if(page2){
        static const uint8_t M[4]={2,1,3,255};
        if(k==3u){str_cpy(name,"SYNC",16);str_cpy(value,hp_el_sync_label(hp_el_sync_track[t]),24);return;}   /* where RETURN starts */
        if(k>=4u||M[k]==255u){str_cpy(name,"--",16);str_cpy(value,"--",24);return;}
        hp_el_caption_values(M[k],name,value,1,hp_el_scope,tm,cf);
        if(k==2u&&hp_el_seed_blocked())str_cpy(value+str_len(value)," LOCK",24-str_len(value));
    }else if(k<4u)hp_el_caption_values(k==3u?0u:k+1u,name,value,k==3u,hp_el_scope,tm,cf);
    else{str_cpy(name,"--",16);str_cpy(value,"--",24);}
#else
    uint32_t t = song.sel, keep_pg = hp_el_setup_page;
    hp_et_cfg_t keep_t = hp_el_times_track[t];
    hp_elastic_cfg_t keep_c = hp_el_cfg_track[t];
    int cur = tmpl ? -1 : uxl_el_cur();             /* BUILD template vs PLAY last-touched spring */
    /* BUILD edits the track-wide template; PLAY shows the last touched spring. */
    if (page2) {                                    /* the track's: COUPLE REFLECT SEED */
        static const uint8_t M[4] = {2, 1, 3, 255};
#if CARAVEL_ELASTIC_PLAYABLE
        if ((k & 3u) == 3u) {                       /* SYNC: where RETURN starts */
            str_cpy(name, "SYNC", 16);
            str_cpy(value, hp_el_sync_label(hp_el_sync_track[t]), 24);
            return;
        }
#endif
        if (M[k & 3u] == 255u) {
            str_cpy(name, "--", 16);
            str_cpy(value, "--", 24);
            return;
        }
        hp_el_setup_page = 1;
        hp_elastic_p1_setup_caption(M[k & 3u], name, value);
#if CARAVEL_UX_SHARED_PAGES && CARAVEL_ELASTIC_PLAYABLE
        if(k==2u&&hp_el_seed_blocked())str_cpy(value+str_len(value)," LOCK",24-str_len(value));
#endif
        hp_el_setup_page = (uint8_t)keep_pg;
        return;
    }
    if (cur >= 0) {                                 /* the spring's own values on show */
        hp_el_times_track[t] = hp_el_stimes[t][cur];
        hp_el_cfg_track[t] = hp_el_scfg[t][cur];
    }
    if (k == 3u) {
        hp_el_setup_page = 1;
        hp_elastic_p1_setup_caption(0, name, value);
    } else {
        hp_el_setup_page = 0;
        hp_elastic_p1_setup_caption(k + 1u, name, value);
    }
    hp_el_setup_page = (uint8_t)keep_pg;
    hp_el_times_track[t] = keep_t;
    hp_el_cfg_track[t] = keep_c;
#endif
}
static void uxl_el_cap(uint32_t k, char *name, char *value) { uxl_el_cap_ex(k, name, value, uxl_el_page2(), 0); }
/* Every ELASTIC value arc follows the *same* settings that its label displays.
 * BUILD uses the track's new-spring template; PLAY shows the last touched
 * spring when one is selected. Angles are limited to the 76-degree quadrant. */
static int32_t uxl_el_arc_frac(uint32_t k, int page2, int tmpl)
{
    const uint32_t t = song.sel;
    hp_et_cfg_t tm = hp_el_times_track[t];
    hp_elastic_cfg_t cf = hp_el_cfg_track[t];
    int cur = page2 || tmpl ? -1 : uxl_el_cur();
    if (cur >= 0) {
        tm = hp_el_stimes[t][cur];
        cf = hp_el_scfg[t][cur];
    }
    if (page2) {
        if (k == 0u) return clamp((int32_t)tm.couple, 0, 100) * 76 / 100;
        if (k == 1u) return clamp((int32_t)tm.reflect, 0, 100) * 76 / 100;
        if (k == 2u) return (int32_t)tm.seed * 76 / 255;
        if (k == 3u) return (int32_t)hp_el_sync_track[t] * 76 / (int32_t)(HP_EL_SYNC_COUNT - 1u);   /* SYNC */
        return -1;
    }
    if (k == 0u) return clamp((int32_t)tm.pull, 0, 100) * 76 / 100;
    if (k == 1u) return clamp((int32_t)tm.back, 0, (int32_t)HP_ES_RETURN_INF) * 76 / (int32_t)HP_ES_RETURN_INF;
    if (k == 2u) return clamp((int32_t)cf.range, 0, 100) * 76 / 100;
    if (k == 3u) {
        /* The new clock-synced periods are discrete steps; legacy v4
         * numeric bounce values still have a meaningful visual range. */
        if (hp_es_is_sync(tm.bounce))
            return ((int32_t)hp_es_index(tm.bounce) - (int32_t)HP_ES_MIN_INDEX) * 76 /
                   (int32_t)(HP_ES_COUNT - HP_ES_MIN_INDEX - 1u);
        return clamp((int32_t)tm.bounce, 0, 1000) * 76 / 1000;
    }
    return -1;
}
static void uxl_el_setup_turn_ex(uint32_t k, int32_t s, int page2, int tmpl)
{
    uint32_t t = song.sel, keep_pg = hp_el_setup_page;
    int cur = tmpl ? -1 : uxl_el_cur();
    hp_et_cfg_t *tm;
    hp_elastic_cfg_t *cf;
    if (!s)
        return;
    if (page2) {
        static const uint8_t M[4] = {2, 1, 3, 255};
        if ((k & 3u) == 3u) {                       /* SYNC: FREE 1/8 1/4 1/2 1 (as BOUNCE: a step a detent); the next RETURN on it */
            hp_el_sync_track[t] = (uint8_t)clamp((int32_t)hp_el_sync_track[t] + s, 0, (int32_t)HP_EL_SYNC_COUNT - 1);
            hp_dirty = 1;
            ui.force = 1;
            return;
        }
        if (M[k & 3u] != 255u) {
            hp_el_setup_page = 1;
            hp_elastic_p1_setup_turn(M[k & 3u], s);
            hp_el_setup_page = (uint8_t)keep_pg;
        }
        return;
    }
    tm = &hp_el_times_track[t];                     /* the settings of the moment: the next touch gives them to its spring */
    cf = &hp_el_cfg_track[t];
#if CARAVEL_UX_SHARED_PAGES
    hp_et_cfg_t *live = cur >= 0 ? &hp_el_stimes[t][cur] : tm;
    hp_elastic_cfg_t *lc = cur >= 0 ? &hp_el_scfg[t][cur] : cf;
    if (k == 0u) {
        tm->pull = (uint8_t)clamp((int32_t)live->pull + s, 0, 100);
        if (cur >= 0) live->pull = tm->pull;
    } else if (k == 1u) {
        tm->back = (uint8_t)clamp((int32_t)live->back + s, 0, (int32_t)HP_ES_RETURN_INF);
        if (cur >= 0) live->back = tm->back;
        if (tm->back == HP_ES_RETURN_INF) {
            if (!hp_es_is_sync(tm->bounce)) tm->bounce = HP_ES_DEFAULT;
            if (cur >= 0 && !hp_es_is_sync(live->bounce)) live->bounce = HP_ES_DEFAULT;
        }
    } else if (k == 2u) {
        cf->range = (uint8_t)clamp((int32_t)lc->range + s, 0, 100);
        if (cur >= 0) {
            lc->range = cf->range;
            uxl_el_clamp(t, (uint32_t)cur);
        }
    } else if (k == 3u) {
        tm->bounce = hp_es_step(live->bounce, s);
        if (cur >= 0) live->bounce = tm->bounce;
    } else return;
#else
    if (k == 0u) {
        tm->pull = (uint8_t)clamp((int32_t)tm->pull + s, 0, 100);
    } else if (k == 1u) {
        tm->back = (uint8_t)clamp((int32_t)tm->back + s, 0, (int32_t)HP_ES_RETURN_INF);
        if (tm->back == HP_ES_RETURN_INF && !hp_es_is_sync(tm->bounce))
            tm->bounce = HP_ES_DEFAULT;             /* INF is a tempo gesture */
    } else if (k == 2u) {
        cf->range = (uint8_t)clamp((int32_t)cf->range + s, 0, 100);
    } else {
        tm->bounce = hp_es_step(tm->bounce, s);
    }
    if (cur >= 0) {                                 /* and live on the spring touched last */
        hp_el_stimes[t][cur].pull = tm->pull;
        hp_el_stimes[t][cur].back = tm->back;
        hp_el_stimes[t][cur].bounce = tm->bounce;
        if (k == 2u) {
            hp_el_scfg[t][cur] = *cf;
            uxl_el_clamp(t, (uint32_t)cur);
        }
    }
#endif
    hp_dirty = 1;
    if (cur >= 0)
        hp_elastic_p1_publish();
    ui.force = 1;
}
static void uxl_el_setup_turn(uint32_t k, int32_t s) { uxl_el_setup_turn_ex(k, s, uxl_el_page2(), 0); }
#endif
/* what stays on the arcs in PLAY (E60): only what is changed while playing; the rest is the setup in BUILD (the LFO family) */
static int uxl_ev_show(uint32_t b, uint32_t k)
{
#if CARAVEL_UX_SHARED_PAGES
    if (b == 0u) return k < 4u;
    if (b == ACT_BANK_JOURNEY) return k < 3u;
#if CARAVEL_ELASTIC_P1
    if (b == ACT_BANK_ELASTIC) return k < 4u;      /* SPRINGS: COUPLE REFLECT SEED SYNC */
#endif
#else
    if (b == 0u)
        return k < 2u;                              /* RANDOM: BARS DEPTH */
    if (b == ACT_BANK_JOURNEY)
        return 0;                                   /* JOURNEY: the verbs only */
#if CARAVEL_ELASTIC_P1
    if (b == ACT_BANK_ELASTIC)
        return !(hp_el_setup_page & 1u) || k == 0u; /* a spring's four; page 2: COUPLE */
#endif
#endif
    return k == 0u;                                 /* PAIR: MORPH */
}
static void uxl_ev_cap(uint32_t b, uint32_t k, char *name, char *value)
{
    if (!uxl_ev_show(b, k)) {
        str_cpy(name, "--", 16);
        str_cpy(value, "--", 24);
        return;
    }
#if CARAVEL_ELASTIC_P1
    if (b == ACT_BANK_ELASTIC) {
        uxl_el_cap(k, name, value);
        return;
    }
#endif
#if CARAVEL_UX_SHARED_PAGES
    uint8_t old=action_bank;
    if (b == ACT_BANK_JOURNEY && k == 2u) {
        str_cpy(name, "WAIT", 16);
        perf_format(value, 24, "%u BAR", hp_j_waits[hp_j.wait]);
        return;
    }
#endif
    action_bank=(uint8_t)b;
    action_setup_caption(k, name, value);
#if CARAVEL_UX_SHARED_PAGES
    action_bank=old;
#endif
}
static void uxl_ev_setup_turn(uint32_t b, uint32_t k, int32_t s)
{
    if (!uxl_ev_show(b, k))
        return;
#if CARAVEL_ELASTIC_P1
    if (b == ACT_BANK_ELASTIC) {
        uxl_el_setup_turn(k, s);
        return;
    }
#endif
    action_bank = (uint8_t)b;
#if CARAVEL_UX_SHARED_PAGES
    if (b == ACT_BANK_JOURNEY && k == 2u) {
        if (s && !ui.ml.on) {
            uint32_t next = (uint32_t)clamp((int32_t)hp_j.wait + (s > 0 ? 1 : -1), 0, 5);
            if (next != hp_j.wait) hp_j_set_wait(next);
        }
        return;
    }
#endif
    action_setup_turn(k, s);
}
/* what PLAY shows on action key k of verb bank b: ELASTIC A2 is FREE (the springs run on in the background, turns are
 * plain; EXCITE is gone in PLAY: E64), else the bank's own word. ui_play_cols.h shortens it to four letters. */
static const char *uxl_ev_label(uint32_t b, uint32_t k)
{
#if CARAVEL_ELASTIC_P1
    if (b == ACT_BANK_ELASTIC && k == 1u) return "FREE";
#endif
    return action_labels[b][k];
}
static uint8_t uxl_ev_lit(uint32_t b)   /* the keys of bank b shown lit: FREE while this track's springs are in the background */
{
#if CARAVEL_ELASTIC_P1
    if (b == ACT_BANK_ELASTIC && hp_el1.on && (uxl.el_bg & (1u << song.sel))) return 2u;
#endif
    (void)b;
    return 0u;
}
static void uxl_ev_verb(uint32_t i)     /* A1..A4 of the verb shown last */
{
    uxl_hp_sync();
    action_bank = UXL_EVB[uxl.ev];
#if CARAVEL_ELASTIC_P1
    if (UXL_EVB[uxl.ev] == ACT_BANK_ELASTIC && i == 0u) {
        uxl_el_arm_toggle();
        return;
    }
    if (UXL_EVB[uxl.ev] == ACT_BANK_ELASTIC && i == 1u) {   /* (EXCITE is gone: E64) */
        uxl_el_bg_toggle();
        return;
    }
#endif
    action_key(action_keys[i]);
    ui.force = 1;
}
static void uxl_ev_a4(int is_long)      /* A4: a tap and a hold (RANDOM, JOURNEY, ELASTIC) */
{
    uint32_t b = UXL_EVB[uxl.ev];
    uxl_hp_sync();
    action_bank = (uint8_t)b;
    if (b == 0u || b == ACT_BANK_JOURNEY) {
        if (is_long) {
            hp_rm_snapshot_store(action_snap_slot);
        } else if (b == 0u) {
            action_snap_slot = (uint8_t)((action_snap_slot + 1u) % HP_RM_SNAP_SLOTS);
            hp_rm_snapshot_say(song.sel, action_snap_slot);
        } else {
            hp_j_set_wait((hp_j.wait + 1u) % 6u);
        }
    }
#if CARAVEL_ELASTIC_P1
    else if (b == ACT_BANK_ELASTIC) {
        if (is_long) {
#if CARAVEL_UX_SHARED_PAGES
            int back=uxl_el_page2();
            uint32_t g=uxl_shared_group_for_id(UXL_MOVE,UXL_SPRINGS_ID);
            uxl.area=UXL_MOVE;
            if(back){uxl_group_set(UXL_MOVE,3u);ui_message("ELASTIC: SPRING");}
            else if(g<uxl_area_ng(UXL_MOVE)&&uxl_view_member(UXL_MOVE,g)){
                uxl_group_set(UXL_MOVE,g);ui_message("ELASTIC: SPRINGS");
            }else{
                uxl_group_set(UXL_MOVE,3u);
                hp_elastic_p1_setup_page_toggle();
                ui_message("HOLD G5 TO EXIT");
            }
#else
            hp_elastic_p1_setup_page_toggle();
            ui_message("ELASTIC: SETUP PAGE");
#endif
        } else {
            hp_elastic_p1_action(3u);
        }
    }
#endif
    ui.force = 1;
}
/* LFO held in PLAY: D5 E5 F5 G5 (the four white keys in a row, they light) are the verbs 1..4 (E67; E66's buttons are dropped) */
#if CARAVEL_STASIS2
/* PLAY SENDS while the reverb is STASIS: FX held makes D5 E5 F5 the STASIS actions (FRZ, NEW held long, REL) on that
 * page, as LFO does with the verbs; no FX map opens there. G5 is silent. The map on other pages keeps its own cells. */
static const uint8_t UXL_SK_KEY[3] = {21, 23, 24};
static volatile uint8_t uxl_sts_page;           /* uxl_sts_here(), kept for the key interrupt (set by layer_masks) */
#if CARAVEL_UX_SHARED_PAGES && CARAVEL_UX_EVOLVE
static int uxl_sts_here(void);                  /* with the page code, below */
#else
static int uxl_sts_here(void) { return 0; }     /* no PLAY pages in this build */
#endif
static int uxl_sts_keys(void) { return uxl_sts_page && (fm1_in.buttons & (1u << panel.btn[B_FX])); }
#endif
static uint32_t uxl_vk_mask(void)               /* the four keys as bits of the key state */
{
    uint32_t i, m = 0;
    for (i = 0; i < 4u; i++)
        m |= 1u << action_keys[i];
    return m;
}
#if UXL_LOOP_PAGE
/* the LOOP page is what the screen shows: opened by SEQ, or while SEQ or REC is held */
static int uxl_lp_here(void)
{
    return uxl.play && (uxl.loop || uxl.loop_card || uxl.cap_view) && !uxl.lvl && !uxl.pv;
}
#endif
/* LFO held for MOMENTARY turns (the value goes back when LFO is let go). In PLAY not on SAVE, HOME's levels or the
 * LOOP page (SEQ, REC): there LFO held does nothing. */
static int uxl_lfo_mom(void)
{
    if (!(fm1_in.buttons & (1u << panel.btn[B_LFO]))) return 0;
    if (!uxl.play) return 1;
#if UXL_BUILD_PAGE_SETS
    if (uxl.area == UXL_SAVE) return 0;
#endif
#if UXL_LOOP_PAGE
    if (uxl_lp_here()) return 0;
#endif
    return !uxl.lvl;
}
/* LFO held, with its verbs: the action key row and D..G as verb keys. In PLAY GLO and ARP have no verbs, so there
 * LFO held only makes the turns momentary (uxl_lfo_mom) and D..G go on playing. */
static int uxl_lfo_down(void)
{
    return uxl_lfo_mom() && (!uxl.play || (uxl.area != UXL_MIX && uxl.area != UXL_ARP));
}
static int uxl_swallow(uint32_t k)              /* PLAY, SEQ or LFO held: these four keys are verbs, never notes (also called from the audio side) */
{
    uint32_t i;
#if CARAVEL_STASIS2
    if (uxl_sts_keys())
        for (i = 0; i < 4u; i++)
            if (action_keys[i] == k)
                return 1;
#endif
    if (!uxl.play || !(uxl_lfo_down() || (fm1_in.buttons & (uint32_t)UXL_LOOP_PAGE << panel.btn[B_SEQ])))
        return 0;
    for (i = 0; i < 4u; i++)
        if (action_keys[i] == k)
            return 1;
    return 0;
}
static void uxl_ev_poll(void)
{
    static uint32_t prev, t_a4;
    static uint8_t fired;
#if CARAVEL_UX_SHARED_PAGES
    static uint8_t owner,verb,area,group;
#endif
    uint32_t edge = fm1_in.notes & ~prev, i, bit = 1u << action_keys[3];
    int lfo = uxl.play && uxl_lfo_down();
    prev = fm1_in.notes;
#if CARAVEL_UX_SHARED_PAGES
    if(t_a4&&(owner!=song.sel||verb!=uxl.ev||area!=uxl.area||group!=uxl_group_now()||!uxl_free()||ui.layer||uxl.pv||uxl.lvl||uxl.cap_view||!uxl.play)){
        t_a4=0;fired=0;
    }
    if(!uxl_free()||ui.layer||uxl.pv||uxl.lvl||uxl.cap_view)lfo=0;
    if(lfo){int e=uxl_ev_group();if(e>=0)uxl.ev=(uint8_t)e;}
#endif
    if (lfo) {
        for (i = 0; i < 3u; i++)
            if (edge & (1u << action_keys[i])) {
                ui.pg_down &= (uint16_t)~(1u << panel.btn[B_LFO]);   /* (LFO's release is no tap) */
                uxl_ev_verb(i);
            }
        if (edge & bit) {
            ui.pg_down &= (uint16_t)~(1u << panel.btn[B_LFO]);
            if (uxl.ev == UXL_EV_PAIR) {
                uxl_ev_verb(3u);
            } else {
                t_a4 = fm1_ms | 1u;
                fired = 0;
#if CARAVEL_UX_SHARED_PAGES
                owner=song.sel;verb=uxl.ev;area=uxl.area;group=(uint8_t)uxl_group_now();
#endif
            }
        }
        if (t_a4 && !fired && fm1_ms - (t_a4 & ~1u) >= 500u) {
            fired = 1;
            uxl_ev_a4(1);
        }
    }
    if (t_a4 && (!lfo || !(fm1_in.notes & bit))) {
        if (!fired)
            uxl_ev_a4(0);
        t_a4 = 0;
        fired = 0;
    }
}

/* ---------------------------------------------------------------- INTERACT ---
 * BUILD, ARP held 700 ms: the targets of RANDOM, JOURNEY, the snapshots and ELASTIC's row are chosen by hand (E56). On any page a
 * KNOB turned right puts its parameter into the selected track's set, left takes it out; the value is not changed. Up to 32 targets
 * per track. A track without a set uses what PLAY shows (uxl_hp_sync); taking the last one out gives that back. The set is kept in
 * the track's HOME rows (four to a row, the row of the one added last is the ROW of RANDOM and ELASTIC). */
#define UXL_SET_MAX 32u
static int uxl_inter_ref(uint32_t slot, hp_ref_t *out)    /* the parameter a knob has on this page (as hp_touch, without its effects) */
{
    const page_t *pg = cur_page();
#if CARAVEL_UX_SHARED_PAGES
    if(slot>=4u||pg->graph==GR_EVOLVE||(pg->graph==GR_MOD&&slot==0u))return 0;
#endif
    if (fx_delay_suspended(pg, slot)) return 0; /* unavailable FX cannot enter INTERACT */
#if CARAVEL_STASIS2 && !FELUCCA_FM4
    if (pg->graph == GR_FX && pg->id[0] == P_DIST && (slot == 2u || slot == 3u)) {   /* the SENDS page's WET and MIX (page_desc shows a PARALLEL track's in a copy, so no pointer arithmetic) */
        hp_ref_t w = hp_track_ref(song.sel, slot == 2u ? P_WET : P_WMIX, ui.page);
        if (!hp_desc(w)) return 0;
        *out = w;
        return 1;
    }
#endif
#if FXA_SHM_PAGES
    if(fx_arch_ui_page(pg)&&!fx_arch_ui_raw_slot(pg,slot))return 0;
#endif
#if CARAVEL_AFTERBURNER
    /* AFTER's controls are virtual, not pointers into song.g[]. */
    if (str_eq(pg->title, "AFTER")) return 0;
#endif
    hp_ref_t r = {0};
    r.track = song.sel;
    r.engine = 255;
    r.page = ui.page;
#if FXA_SHM_PAGES
    if(fx_arch_ui_page(pg)==4u&&slot==2u&&!FX_MODE_NO_DRY)r=hp_track_ref(song.sel,P_DRY,ui.page);else
#endif
    #if CARAVEL_STASIS2 && CARAVEL_STASIS_EXPAND && !FELUCCA_FM4
    if (stasis_build_kind(pg)) {
        uint32_t track,id;
        if (!stasis_build_hp_target(stasis_build_kind(pg),slot,&track,&id)) return 0;
        if (track) r=hp_track_ref(song.sel,id,ui.page);
        else {r.kind=HP_GLOBAL;r.id=id;}
    } else
    #endif
    if (pg->graph == GR_PAIR) { r.kind = HP_PAIR; r.id = slot; }
    else if (pg->graph == GR_MACRO) { r.kind = HP_MACRO; r.id = slot; }
    else if (lfo2_page(pg->graph)) { r.kind = HP_LFO2; r.id = lfo2_page_target(pg->graph, slot); }
 else if (pg->scope == SC_TRK) {
        static const uint8_t ids[] = {P_LEVEL, P_PAN, P_REV, P_MUTE};
        r = hp_track_ref(song.sel, ids[slot], ui.page);
    } else {
        int16_t *p;
        const param_desc_t *d = page_desc(pg, slot, &p);
        if (!d || !p || d->max == d->min || pg->scope == SC_STEP || pg->graph == GR_HOMEEDIT || pg->graph == GR_MACROMAP)
            return 0;
        if (pg->scope == SC_GLOBAL) {
            uint32_t id = (uint32_t)(p - song.g);
            if (id > G_CDEPTH && id != G_RTYPE) return 0;
            r.kind = HP_GLOBAL; r.id = (uint16_t)id;
        } else {
            r = hp_track_ref(song.sel, (uint32_t)(p - TSEL->p), ui.page);
        }
    }
    if (!hp_desc(r)) return 0;
    *out = r;
    return 1;
}
#if !CARAVEL_UX_SHARED_PAGES
static uint32_t uxl_set_count(uint32_t t)
{
    uint32_t n = 0, i, k;
    for (i = 0; i < hp.track[t].count; i++)
        for (k = 0; k < 4u; k++)
            n += hp.track[t].cell[i][k].kind != 0u;
    return n;
}
#endif
static int uxl_ref_same(hp_ref_t a, hp_ref_t b)   /* the same parameter, whichever way it was written (a page's, PLAY's) */
{
    if (a.kind != b.kind)
        return 0;
    if (a.kind == HP_GLOBAL)
        return a.id == b.id;
#if CARAVEL_UX_SHARED_PAGES
    if(a.kind==HP_PAIR&&a.id>=2u&&b.id==a.id&&hp_owner(a)<NTRK&&hp_owner(b)<NTRK&&pair_member(&trk[hp_owner(a)])&&pair_member(&trk[hp_owner(b)]))return 1;
#endif
    if (a.kind == HP_TRACK)
#if CARAVEL_UX_SHARED_PAGES
    {
        uint32_t t = hp_owner(a), id = hp_tid(a);
        if (t >= NTRK || id >= P_COUNT || t != hp_owner(b) || id != hp_tid(b)) return 0;
        if (a.engine == b.engine) return 1;
        /* Untyped PLAY references denote the current engine; do not let an
         * inactive typed target masquerade as the same current parameter. */
        /* The runtime morph identity treats a legacy explicit engine tag
         * on a common parameter like its untyped current-engine alias. */
        uint8_t eng = trk[t].eng_req;
        return (a.engine == 255u ? eng : a.engine) == (b.engine == 255u ? eng : b.engine);
    }
#else
        return hp_owner(a) == hp_owner(b) && hp_tid(a) == hp_tid(b);
#endif
    return hp_owner(a) == hp_owner(b) && a.id == b.id && a.aux == b.aux;
}
#if CARAVEL_UX_SHARED_PAGES
/* A stored relative reference belongs to its containing set, even if a
 * different track is currently selected. Do not rewrite persisted refs. */
static hp_ref_t uxl_set_ref(uint32_t t,hp_ref_t r)
{
    if(r.track==255u)r.track=(uint8_t)t;
    return r;
}
static uint32_t uxl_set_rows(uint32_t t)
{
    if(t>=NTRK)return 0;
    uint32_t n=hp.track[t].count;
    return n>HP_ROWS?HP_ROWS:n;
}
#endif
static int uxl_set_find(uint32_t t, hp_ref_t r, uint32_t *row, uint32_t *col)   /* in the set of track t? */
{
    uint32_t i, k;
#if CARAVEL_UX_SHARED_PAGES
    r=uxl_set_ref(t,r);
    for (i=0;i<uxl_set_rows(t);i++)
#else
    for (i = 0; i < hp.track[t].count; i++)
#endif
        for (k = 0; k < 4u; k++) {
            hp_ref_t a = hp.track[t].cell[i][k];
#if CARAVEL_UX_SHARED_PAGES
            a=uxl_set_ref(t,a);
#endif
            if (a.kind && uxl_ref_same(a, r)) {
                if (row) *row = i;
                if (col) *col = k;
                return 1;
            }
        }
    return 0;
}
#if CARAVEL_UX_SHARED_PAGES
/* Count canonical targets, not occupied cells. Old projects/HOME edits
 * may contain aliases. Keep their row layout intact on reads. */
static uint32_t uxl_set_count(uint32_t t)
{
    uint32_t n=0;
    for(uint32_t i=0;i<uxl_set_rows(t);i++)
        for(uint32_t k=0;k<4u;k++){
            hp_ref_t a=hp.track[t].cell[i][k];
            uint32_t row,col;
            if(a.kind&&uxl_set_find(t,a,&row,&col)&&row==i&&col==k)n++;
        }
    return n;
}
static int uxl_set_row_has(uint32_t t,uint32_t row,hp_ref_t r)
{
    if(row>=uxl_set_rows(t))return 0;
    r=uxl_set_ref(t,r);
    for(uint32_t k=0;k<4u;k++){
        hp_ref_t a=hp.track[t].cell[row][k];
        if(a.kind&&uxl_ref_same(uxl_set_ref(t,a),r))return 1;
    }
    return 0;
}
static void uxl_set_remove(uint32_t t,hp_ref_t r)
{
    r=uxl_set_ref(t,r);
    for(uint32_t i=0;i<uxl_set_rows(t);i++)
        for(uint32_t k=0;k<4u;k++){
            hp_ref_t *a=&hp.track[t].cell[i][k];
            if(a->kind&&uxl_ref_same(uxl_set_ref(t,*a),r))memset(a,0,sizeof *a);
        }
}
#endif
/* is this parameter among the targets a RANDOM or JOURNEY morph (and the snapshots) would move on the selected track now?
 * With a set of its own: in it (with SCOPE ROW: in its last four); else: in the legacy default target catalog (ROW: the last legacy group played). */
static int uxl_morph_has(hp_ref_t r)
{
#if CARAVEL_UX_SHARED_PAGES
    uint32_t t = song.sel, a, g, k;
#else
    uint32_t t = song.sel, row = 0, a, g, k;
#endif
    const param_desc_t *d = hp_desc(r);
    uxl_tg_t tg[4];
    if (!d || !hp_rm_safe(r, d) || hp_rm_fm6_patch(r))
        return 0;
    if (r.kind == HP_GLOBAL && r.id > G_CDEPTH && r.id != G_RTYPE)      /* no target (uxl_hp_sync): no mark either */
        return 0;
    if (uxl.uset & (1u << t))
#if CARAVEL_UX_SHARED_PAGES
        return hp_rm.scope==HP_RM_ROW?uxl_set_row_has(t,hp.track[t].active,r):uxl_set_find(t,r,0,0);
#else
        return uxl_set_find(t, r, &row, 0) && (hp_rm.scope != HP_RM_ROW || row == hp.track[t].active);
#endif
    for (a = 0; a < UXL_N; a++) {
        uint32_t ng = uxl_default_target_ng(a);
        for (g = 0; g < ng; g++) {
            if (hp_rm.scope == HP_RM_ROW && !(a == uxl.ev_a && g == uxl.ev_g))
                continue;
            uxl_legacy_group(a, g, tg);
            for (k = 0; k < 4u; k++)
                if (tg[k].kind && !UXL_KSPECIAL(tg[k].kind) &&
                    uxl_ref_same(uxl_ref(&tg[k]), r))
                    return 1;
        }
    }
    return 0;
}
static int uxl_inter_in(uint32_t slot)          /* the column's parameter is in the set (for the marks) */
{
    hp_ref_t r;
    return (uxl.uset & (1u << song.sel)) && uxl_inter_ref(slot, &r) && uxl_set_find(song.sel, r, 0, 0);
}
static void uxl_inter_msg(const char *w, hp_ref_t r, uint32_t n)
{
    char m[40];
    const param_desc_t *d = hp_desc(r);
    str_cpy(m, w, sizeof m);
    str_cpy(m + str_len(m), d && d->label ? d->label : "?", sizeof m - str_len(m));
    str_cpy(m + str_len(m), "  ", sizeof m - str_len(m));
    fmt_int(m + str_len(m), (int32_t)n);
    str_cpy(m + str_len(m), "/32", sizeof m - str_len(m));
    ui_message(m);
}
static void uxl_inter_knob(uint32_t k, int32_t s)
{
    hp_ref_t r;
    hp_track_t *h;
    uint32_t t = song.sel, row = 0, col = 0, n, i, j;
    if (ui.home) {
        ui_message("INTERACT: OPEN A PAGE");
        return;
    }
    if (!uxl_inter_ref(k, &r)) {
        ui_message("NOT A TARGET");
        return;
    }
#if CARAVEL_UX_SHARED_PAGES
    if (t >= NTRK) return;
#endif
    h = &hp.track[t];
#if CARAVEL_UX_SHARED_PAGES
    if (!s) return;
    if (s < 0 && !(uxl.uset & (1u << t))) {
        ui_message("NOT IN THE SET");
        return;
    }
#endif
    if (!(uxl.uset & (1u << t))) {                  /* the first one: the set starts empty (the PLAY default is dropped) */
#if CARAVEL_UX_SHARED_PAGES
#if CARAVEL_ELASTIC_P1
        memset(h->cell, 0, sizeof h->cell[0] * UXL_EL_ROW); /* row 31 belongs to live springs */
#else
        memset(h->cell, 0, sizeof h->cell);
#endif
#else
        memset(h->cell, 0, sizeof h->cell);
#endif
        h->count = 1;
        h->active = 0;
        uxl.uset |= (uint8_t)(1u << t);
    }
    n = uxl_set_count(t);
    if (s > 0) {
        if (uxl_set_find(t, r, &row, &col)) {
            ui_message("ALREADY IN THE SET");
            return;
        }
        if (n >= UXL_SET_MAX) {
            ui_message("SET FULL: 32 TARGETS");
            return;
        }
#if CARAVEL_UX_SHARED_PAGES
        for(i=0;i<uxl_set_rows(t)&&i<31u;i++)
#else
        for (i = 0; i < h->count; i++)
#endif
            for (j = 0; j < 4u; j++)
                if (!h->cell[i][j].kind)
                    goto place;
        if (h->count >= 31u) {                       /* (row 31 is the springs') */
            ui_message("SET FULL: ROWS");
            return;
        }
        i = h->count;                                /* no gap: a new row */
        j = 0;
        h->count++;
    place:
        h->cell[i][j] = r;
        h->active = (uint8_t)i;
        uxl_inter_msg("+ ", r, n + 1u);
    } else {
        if (!uxl_set_find(t, r, &row, &col)) {
            ui_message("NOT IN THE SET");
            return;
        }
#if CARAVEL_UX_SHARED_PAGES
#if CARAVEL_ELASTIC_P1
        /* A legacy HOME set can have 32 rows, including the row now
         * reserved for live PLAY springs. Do not clear an active binding
         * as a side effect of removing another alias. */
        if(hp_el_free_track[t]&&uxl_set_row_has(t,UXL_EL_ROW,r)){
            ui_message("STOP SPRINGS FIRST");
            return;
        }
#endif
        /* Explicit REMOVE takes this identity out of the entire custom
         * set, including imported aliases; unrelated rows stay as stored. */
        uxl_set_remove(t,r);
#else
        memset(&h->cell[row][col], 0, sizeof h->cell[row][col]);
#endif
        while (h->count > 1u && !h->cell[h->count - 1u][0].kind && !h->cell[h->count - 1u][1].kind &&
               !h->cell[h->count - 1u][2].kind && !h->cell[h->count - 1u][3].kind)
            h->count--;
        if (h->active >= h->count)
            h->active = (uint8_t)(h->count - 1u);
        if (n == 1u) {
            uxl.uset &= (uint8_t)~(1u << t);          /* the last one out: PLAY's default again */
            ui_message("EMPTY: PLAY'S DEFAULT");
        } else {
            uxl_inter_msg("- ", r, n - 1u);
        }
    }
    hp_dirty = 1;
    ui.force = 1;
}
static void uxl_inter_poll(void)                  /* BUILD, ARP held 700 ms: INTERACT on and off */
{
    static uint32_t t0;
    static uint8_t fired;
    uint32_t arp = 1u << panel.btn[B_ARP];
#if CARAVEL_UX_SHARED_PAGES
    static uint8_t owner,page,home;
    if(fm1_in.buttons & arp){
        if(fired)return;
        if(uxl.play || !uxl_free() || ui.layer || (fm1_in.buttons & ~arp) || fm1_in.notes ||
           (t0 && (owner!=song.sel || page!=ui.page || home!=ui.home))){
            if(t0)ui.pg_down &= (uint16_t)~arp;
            t0=0;fired=1;return; /* do not restart a cancelled hold until release */
        }
        if(!t0){owner=song.sel;page=ui.page;home=ui.home;}
    }
#endif
    if (!uxl.play && (fm1_in.buttons & arp) && !(fm1_in.buttons & ~arp) && !fm1_in.notes && uxl_free()) {
        if (!t0)
            t0 = fm1_ms | 1u;
        else if (!fired && fm1_ms - (t0 & ~1u) >= 700u) {
            fired = 1;
            uxl.inter ^= 1u;
            ui.pg_down &= (uint16_t)~(1u << panel.btn[B_ARP]);   /* (no page tap when it is let go) */
            ui_message(uxl.inter ? "INTERACT: KNOB > ADD, < REMOVE" : "INTERACT OFF");
            ui.force = 1;
        }
    } else {
        t0 = 0;
        fired = 0;
    }
}
/* the arcs: how far (0..76 degrees) a setup value is, -1: no arc */
#if CARAVEL_UX_SHARED_PAGES
static int32_t uxl_ev_frac_raw(uint32_t b,uint32_t k)
#else
static int32_t uxl_ev_frac(uint32_t b, uint32_t k)
#endif
{
    int32_t v, i, n = 0;
    if (b == ACT_BANK_JOURNEY) {
#if CARAVEL_UX_SHARED_PAGES
        if (k == 2u) return hp_j.wait * 76 / 5;
#endif
        v = action_setup_value(k);
        return k == 0u ? (v ? 76 : 0) : k == 1u ? v * 76 / 2 : -1;
    }
    if (b == 2u) {
        if (!ep.on)
            return -1;
        v = action_setup_value(k);
        if (k == 0u)
            return v * 76 / 127;
        return k < 3u && v >= -64 && v <= 63 ? (v + 64) * 76 / 127 : -1;
    }
#if CARAVEL_ELASTIC_P1
    if (b == ACT_BANK_ELASTIC)
        return uxl_el_arc_frac(k, uxl_el_page2(), 0);
#endif
    if (b != 0u)
        return -1;
    v = action_setup_value(k);
    if (k == 0u) {
        while (n < 6 && hp_rm_times[n] != v) n++;
        return n * 76 / 6;
    }
    if (k == 1u) {
        while (n < 5 && hp_rm_depths[n] != v) n++;
        return n * 76 / 5;
    }
    (void)i;
    return v * 76 / 2;
}
#if CARAVEL_UX_SHARED_PAGES
static int32_t uxl_ev_frac(uint32_t b,uint32_t k)
{
    uint8_t old=action_bank;action_bank=(uint8_t)b;
    int32_t v=uxl_ev_frac_raw(b,k);action_bank=old;return v;
}
#endif
#endif

/* ------------------------------------------------------------------ input --- */
#if CARAVEL_PHYS_BBD                                         /* nothing opens the SAFE PREVIEW any more: its flash for the PHYS pictures */
#define UXL_PV 0
#else
#define UXL_PV uxl.pv
#endif
static int uxl_pv_on(void) { return uxl.play && UXL_PV; }
static void uxl_presets(int32_t s)      /* PRESETS in PLAY: the sound is chosen at once, as in BUILD (owner 2026-12-05: the SAFE PREVIEW needed OCT+ to load; uxl.pv stays 0) */
{
    uxl.hint_until=0;
    uxl.pv = 0;
    preset_step(s);
    strip_show();
    uxl.hot_t = 0;
    ui.force = 1;
}
static void uxl_pv_resolve(int load)
{
    if (load) {
        preset_go(uxl.pv_idx);
        ui_message("LOADED");
    } else {
        ui_message("CANCELLED");
    }
    uxl.pv = 0;
    ui.force = 1;
}
/* SEL held in PLAY: D5 E5 F5 G5 are the HARM verbs PREV NEXT HOLD RESET (E2), the other keys stay the layer's ROOT */
/* OCT- and OCT+ held together for 700 ms: PANIC, in either layer (every note off, FX held off; the mutes stay) */
static void uxl_panic_only(void)
{
    static uint32_t t0;
    static uint8_t fired;
    uint32_t both = (1u << panel.btn[B_OCTDN]) | (1u << panel.btn[B_OCTUP]);
    if ((fm1_in.buttons & both) != both) {
        t0 = 0;
        fired = 0;
        return;
    }
    if (!t0) {
        t0 = fm1_ms | 1u;
        return;
    }
    if (!fired && fm1_ms - (t0 & ~1u) >= 700u) {
        fired = 1;
        panic_req |= (uint8_t)((1u << NTRK) - 1u);
        perf_kill = 1;
        perf_latched = 0;
#if CARAVEL_UX_CAPTURE
        (void)cap_post(CAP_OP_ALL_PAUSE, 0u, 0u);        /* (the audio context does it at its next block) */
#endif
        ui_say("PANIC", "");
        ui.msg_t = 90;
        ui.force = 1;
    }
}
static int32_t uxl_clamp8(int32_t v) { return v < -128 ? -128 : v > 127 ? 127 : v; }
#if CARAVEL_UX_SHARED_PAGES
/* Bounded journal keyed by actual parameter, not by physical encoder.
 * Refuse a new target before changing it when all four entries are used. */
static int uxl_mom_remember(hp_ref_t r, int32_t value)
{
    uint32_t j, free_slot = 4u;
    /* FULL launch replaces sound values in the audio context. The UI
     * settles its journal before publishing a FULL request; do not create
     * a new one until the launch/cancellation has been observed. */
    if ((LAUNCH_STATE.live_pending && LAUNCH_STATE.live_full) || LAUNCH_STATE.live_notice) {
        ui_message("WAIT: PROJECT LAUNCH");
        return 0;
    }
#if FXA_SHM_PAGES
    if(r.kind==UXL_KSTASIS&&r.id==UXL_ST_HALL)
        r=(hp_ref_t){.kind=UXL_KFXA,.id=FXA_REV_RETURN,.track=0,.engine=255};
#endif
    if (r.kind == HP_TRACK && r.track < NTRK)
        r = hp_track_ref(r.track, hp_tid(r), r.page);
    for (j = 0; j < 4u; j++) {
        if (!(uxl.mom & (1u << j))) {
            if (free_slot == 4u) free_slot = j;
            continue;
        }
        hp_ref_t a = uxl.mom_r[j];
        if (a.kind != r.kind || a.id != r.id || a.aux != r.aux) continue;
        if (r.kind == HP_GLOBAL || r.kind == UXL_KTONE
#if CARAVEL_STASIS2
            || r.kind == UXL_KSTASIS
#endif
            || (r.kind == UXL_KFILT && r.id != 0u) ||
            (a.track == r.track && a.engine == r.engine)) return 1;
    }
    if (free_slot == 4u) { ui_message("MOMENTARY FULL"); return 0; }
    uxl.mom_r[free_slot] = r;
    uxl.mom_v[free_slot] = (int16_t)value;
    uxl.mom |= (uint8_t)(1u << free_slot);
    return 1;
}
#endif
#if CARAVEL_UX_SHARED_PAGES
/* Called before synchronous sound/project replacement, including the
 * undo copy, or before publishing a FULL launch. Settle the whole gesture
 * so aliases and globals cannot cross a sound-generation boundary. */
static void uxl_mom_back(void)
{
    uint32_t k;
    if (uxl.mom) {
#else
static void uxl_mom_poll(void)
{
    uint32_t lfo = (fm1_in.buttons >> panel.btn[B_LFO]) & 1u, k;
    if (uxl.mom && (!lfo || !uxl.play)) {
#endif
#if CARAVEL_UX_SHARED_PAGES
        /* Undo in reverse acquisition order, including aliases of one field. */
        for (k = 4u; k-- > 0u;) {
#else
        for (k = 0; k < 4u; k++) {
#endif
            if (!(uxl.mom & (1u << k)))
                continue;
            if (uxl.mom_r[k].kind == UXL_KFILT) {            /* the FX macros (FILTER, CRUSH, THROW, DEPTH): their raw values back */
                if (!uxl.mom_r[k].id) trk[uxl.mom_r[k].track % NTRK].p[P_FILT] = uxl.mom_v[k];
                else perf_k[uxl.mom_r[k].id & 3u] = (int8_t)uxl_clamp8(uxl.mom_v[k]);
            }
#if CARAVEL_STASIS_EXPAND
            else if (uxl.mom_r[k].kind == UXL_KTONE) stasis_tone = uxl.mom_v[k];
#endif
#if CARAVEL_STASIS2
            else if (uxl.mom_r[k].kind == UXL_KSTASIS)
                uxl_stasis_set(uxl.mom_r[k].id,uxl.mom_v[k]);
#endif
#if CARAVEL_FX_ARCH_V2 && CARAVEL_UX_SHARED_PAGES
            else if(uxl.mom_r[k].kind==UXL_KFXA)
                fx_arch_set(uxl.mom_r[k].id,uxl.mom_r[k].track,uxl.mom_v[k]);
#endif
            else if (hp_desc(uxl.mom_r[k]))
                hp_set(uxl.mom_r[k], uxl.mom_v[k], 0);
        }
        uxl.mom = 0;
        ui.force = 1;
        ui_message("BACK");
    }
}
#if CARAVEL_UX_SHARED_PAGES
static int uxl_mom_context(void)
{
    return uxl.play && uxl_free() && !ui.layer && !uxl.pv && !uxl.lvl && !uxl.cap_view;
}
static void uxl_mom_poll(void)
{
    uint32_t lfo = (fm1_in.buttons >> panel.btn[B_LFO]) & 1u;
    if (uxl.mom && (!lfo || !uxl_mom_context())) uxl_mom_back();
}
#endif
#if CARAVEL_STASIS2
/* V5: B4 FREEZE, C5 NEW long, D5 RELEASE. F5/G5 are disabled
 * instead of silently restoring the retired FLANGER/PHASER shortcuts. */
static const uint8_t UXL_SV_KEY[3] = {18, 19, 21};
static const uint8_t UXL_SV_POS[5] = {10, 11, 12, 14, 15};
static uint32_t uxl_new_at;
static uint8_t uxl_new_held, uxl_new_fired, uxl_new_step;
static void fx_map_sync(void);             /* defined by ui_layer.c */
static uint8_t uxl_fx_last_type = 255u; /* detect active TYPE changes */
static uint32_t uxl_stasis_cell_state(uint32_t p)
{
    if(!uxl.play || song.g[G_RTYPE] != 3u) return 0u;
    if(p==10u) return st.auto_hold || song.g[G_DRLVL] ? 2u : 1u;
    if(p==11u) return uxl_new_fired ? 2u : uxl_new_held ? 3u : 1u;
    return p==12u ? 1u : 0u;
}
#else
static const uint8_t UXL_SV_KEY[4] = {18, 19, 24, 26};     /* B4 C5 F5 G5 */
static const uint8_t UXL_SV_POS[4] = {10, 11, 14, 15};     /* .. as white keys F3 .. G5 */
#endif
static void uxl_stasis_poll(void)
{
    static uint32_t prev;
    uint32_t edge = fm1_in.notes & ~prev;
    prev = fm1_in.notes;
#if CARAVEL_STASIS2
    const int page = uxl_sts_keys();
    const int map = !page && uxl.play && ui.ly == LAYER_FX &&
        (fm1_in.buttons & (1u << panel.btn[B_FX])) && song.g[G_RTYPE]==3u;
    const uint8_t *const key = page ? UXL_SK_KEY : UXL_SV_KEY;
    uint32_t active = map || page;
    if(!active || !(fm1_in.notes & (1u << key[1]))) {
        if(uxl_new_held || uxl_new_fired)ui.force=1;
        uxl_new_at=0u;uxl_new_held=uxl_new_fired=uxl_new_step=0u;
    }
    if(uxl.play && uxl_fx_last_type!=(uint8_t)song.g[G_RTYPE]){
        uxl_fx_last_type=(uint8_t)song.g[G_RTYPE];
        fx_map_sync(); /* restores ordinary FX map when TYPE leaves STASIS */
    }
    if(!active)return;
    if(edge & (1u << key[0]))action_stasis(0u);
    if(edge & (1u << key[2]))action_stasis(3u);
    if(edge & (1u << key[1])){
        uxl_new_at=fm1_ms;
        uxl_new_held=1u;
        uxl_new_fired=uxl_new_step=0u;
        ui_message(page ? "E5: HOLD FOR NEW SOURCE" : "C5: HOLD FOR NEW SOURCE");
        ui.force=1;
    }
    if(uxl_new_held && !uxl_new_fired){
        uint8_t step=stasis_new_progress_step(uxl_new_at,fm1_ms,uxl_new_held);
        if(step!=uxl_new_step){
            uxl_new_step=step;
            ui.force=1; /* four discrete updates, never a per-frame animation */
        }
        if(step==4u){
            uxl_new_fired=1u;
            action_stasis(1u); /* exactly once after 800 ms of continuous hold */
            ui.force=1;
        }
    }
#else
    uint32_t i;
    if (uxl.play && ui.ly == LAYER_FX && (fm1_in.buttons & (1u << panel.btn[B_FX])))
        for (i = 0; i < sizeof UXL_SV_KEY / sizeof UXL_SV_KEY[0]; i++)
            if (edge & (1u << UXL_SV_KEY[i]))
                action_stasis(i);
#endif
}
static uint8_t uxl_rst_done;                           /* knobs already reset during this ENV hold (one reset per knob and hold) */
static void uxl_hold_no_tap_poll(void)               /* PLAY and BUILD: ENV or LFO held (0.4 s) or used with a key is no page tap when it is let go (the page used to
                                                      * go round to the next one, with its own picture, each time the owner held LFO to try the verbs) */
{
    static uint32_t t0[2], prev;
    static const uint8_t BTN[2] = {B_ENV, B_LFO};
    uint32_t i, edge = fm1_in.notes & ~prev;
    prev = fm1_in.notes;
    if (!(fm1_in.buttons & (1u << panel.btn[B_ENV])))
        uxl_rst_done = 0;
    for (i = 0; i < 2u; i++) {
        uint32_t bit = 1u << panel.btn[BTN[i]];
        if (fm1_in.buttons & bit) {
            if (!t0[i])
                t0[i] = fm1_ms | 1u;
            if (fm1_ms - (t0[i] & ~1u) >= 400u || edge)
                ui.pg_down &= (uint16_t)~bit;
        } else {
            t0[i] = 0;
        }
    }
}
#if UXL_LOOP_PAGE
#include "ui_loop_vary.h"                         /* LOOP page 2: VARY */
static void uxl_loop_open(void)
{
    uxl.loop = 1;
    uxl.loop_pg = 0;
    uxl.lvl = 0;
    uxl.hot_t = 0;
    uxl.hint_until = 0;
    ui.force = 1;
}
static void uxl_loop_close(void)
{
    uxl.loop = 0;
    ui.force = 1;
}
#endif
static void uxl_panic_poll(void)
{
    uxl_hold_no_tap_poll();
#if CARAVEL_UX_CAPTURE
    uxl_cap_poll();
#endif
    uxl_panic_only();
    uxl_mom_poll();
    uxl_stasis_poll();
#if CARAVEL_UX_EVOLVE
    uxl_ev_poll();
    uxl_inter_poll();
#endif
#if CARAVEL_UX_CAPTURE
    {
        uint32_t rec = 1u << panel.btn[B_REC], seq = 1u << panel.btn[B_SEQ];
        if (uxl.play && (fm1_in.buttons & rec) ) {       /* REC held: K1 chooses the length, the length shows over the circle */
            if (!uxl.rec_t) {
                uxl.rec_t = fm1_ms | 1u;
                uxl.rec_viewed = 0;
                uxl.rec_knob_used = 0;
            } else if (!uxl.cap_view && fm1_ms - (uxl.rec_t & ~1u) >= 350u) {
                uxl.cap_view = 1;
                uxl.rec_viewed = 1;
                ui.force = 1;
            }
        } else {
            uint32_t was = uxl.rec_t;
            if (uxl.cap_view)
                ui.force = 1;
            uxl.cap_view = 0;
            uxl.rec_t = 0;
            if (was && uxl.play && !uxl.rec_viewed && uxl_free())   /* let go without the view: a tap, the capture */
                uxl_cap_rec();
            uxl.rec_viewed = 0;
        }
#if UXL_LOOP_PAGE
        {   /* SEQ tapped: the LOOP page. Held, or with D E G: the actions, as long as it is held. Holding alone changes nothing */
            static uint32_t kprev;
            const uint32_t edge = fm1_in.notes & ~kprev;
            kprev = fm1_in.notes;
            if (uxl.play && (fm1_in.buttons & seq)) {
                if (!uxl.seq_t) {
                    uxl.seq_t = fm1_ms | 1u;
                    uxl.seq_fired = 0;
                }
                if (uxl_free() && !uxl.loop_card && ((edge & uxl_vk_mask()) || fm1_ms - (uxl.seq_t & ~1u) >= 350u)) {
                    uxl.loop_card = 1;
                    uxl.seq_fired = 1;
                    uxl.lvl = 0;
                    ui.force = 1;
                }
                if (uxl.loop_card && uxl_free()) {
                    const uint32_t owner = cap_selected();
                    if (edge & (1u << action_keys[0]))
                        uxl_cap_loop();
                    if ((edge & (1u << action_keys[1])) && !vy_undo() && !cap_post(CAP_OP_UNDO, owner, 0u))
                        ui_message("CAPTURE BUSY");
                    if (edge & (1u << action_keys[3])) {
                        cap_view_t v;
                        cap_view(owner, &v);              /* (before the post: the audio context may clear at once) */
                        if (!cap_post(CAP_OP_WIPE, owner, 0u))
                            ui_message("CAPTURE BUSY");
                        else if (v.ln)
                            undo_loop = (uint8_t)(owner + 1u);
                    }
                }
            } else {
                if (uxl.seq_t && uxl.play && !uxl.seq_fired && uxl_free())
                    uxl_loop_open();
                uxl.seq_t = 0;
                if (uxl.loop_card) {
                    uxl.loop_card = 0;
                    ui.force = 1;
                }
            }
        }
#else
        if (uxl.play && (fm1_in.buttons & seq) ) {       /* SEQ held 700 ms: the loop and the live notes are wiped */
            if (!uxl.seq_t)
                uxl.seq_t = fm1_ms | 1u;
            else if (!uxl.seq_fired && fm1_ms - (uxl.seq_t & ~1u) >= 700u) {
                uxl.seq_fired = 1;
                uint32_t owner = cap_selected();
                cap_view_t v;
                cap_view(owner, &v);                      /* (before the post: the audio context may clear at once) */
                if (!cap_post(CAP_OP_WIPE, owner, 0u))
                    ui_message("CAPTURE BUSY");
                else if (v.ln)
                    undo_loop = (uint8_t)(owner + 1u);
                ui.force = 1;
            }
        } else {
            if (uxl.seq_t && uxl.play && !uxl.seq_fired && uxl_free())   /* a tap: the loop pauses or goes on */
                uxl_cap_loop();
            uxl.seq_fired = 0;
            uxl.seq_t = 0;
        }
#endif
    }
#endif
    {   /* EDIT in PLAY is a plain button (its hold layer is shut): a tap, the SOUND area */
        static uint32_t t_edit;
        if (uxl.play && (fm1_in.buttons & (1u << panel.btn[B_EDIT]))) {
            if (!t_edit)
                t_edit = fm1_ms | 1u;
        } else {
            if (t_edit && uxl.play && uxl_free() && !uxl_save_rename())
                uxl_area_tap(UXL_SOUND);
            t_edit = 0;
        }
    }
}
/* PLAY, FX held (SPACE): B4 C5 F5 G5 are the STASIS verbs HOLD ADD BLEND RELEASE (E26, E30: the hold-FLANGER and -PHASER are gone);
 * the effect map gives those four white keys no effect while PLAY is on */
static void uxl_fx_map_filter(void)
{
    uint32_t i;
    if (!uxl.play)
        return;
#if CARAVEL_STASIS2
    if(song.g[G_RTYPE]!=3u)return;
#endif
    for (i = 0; i < sizeof UXL_SV_POS / sizeof UXL_SV_POS[0]; i++)
        if (perf_map[UXL_SV_POS[i]] != PF_N) {
            perf_map[UXL_SV_POS[i]] = PF_N;
            perf_remap = 1;
        }
}
static const char *uxl_fx_label(uint32_t p)
{
#if CARAVEL_STASIS2
    static const char *const L[3] = {"FRZ", "NEW", "REL"};
#else
    static const char *const L[4] = {"HOLD", "ADD", "BLND", "REL"};
#endif
    uint32_t i;
    if (uxl.play
#if CARAVEL_STASIS2
        && song.g[G_RTYPE] == 3u
#endif
        )
        for (i = 0; i < sizeof UXL_SV_KEY / sizeof UXL_SV_KEY[0]; i++)
#if CARAVEL_STASIS2
            if (UXL_SV_POS[i] == p)
#else
            if (UXL_SV_POS[i] == p)
#endif
                return L[i];
    return 0;
}
static uint32_t uxl_harm_keys(uint32_t keys)
{
    static const uint8_t KEY[4] = {21, 23, 24, 26}, CMD[4] = {2, 3, 1, 4};   /* H_PREV H_NEXT H_HOLD H_RESET (seq.c) */
    static const char *const NAME[4] = {"HARM PREV", "HARM NEXT", "HARM HOLD", "HARM RESET"};
    uint32_t i;
    if (uxl.play && ui.ly == LAYER_GLO && (keys & (1u << 9))) {      /* GLO SET's D4, MIDI LEARN: BUILD only */
        keys &= ~(1u << 9);
        ui_message("LEARN: BUILD ONLY");
    }
    if (!uxl.play || ui.ly != LAYER_SCL)
        return keys;
    for (i = 0; i < 4u; i++)
        if (keys & (1u << KEY[i])) {
            keys &= ~(1u << KEY[i]);
            if (!harmony_on) {
                ui_message("LINK: ENABLE HARMONY");
            } else {
                harmony_command = CMD[i];
                ui_message(NAME[i]);
                ui.force = 1;
            }
        }
    return keys;
}
static int uxl_free(void) { return !ui.menu && !ui.confirm && !name_on() && !ui.uboot; }

#if CARAVEL_UX_SHARED_PAGES
static uint32_t uxl_view_ng(uint32_t area);
static uint32_t uxl_view_at(uint32_t area,uint32_t pos);
static uint32_t uxl_view_pos(uint32_t area,uint32_t g);
#else
#define uxl_view_ng(area) uxl_area_ng(area)
#define uxl_view_at(area,pos) (pos)
#define uxl_view_pos(area,g) (g)
#endif
static void uxl_show_area(void)
{
    char b[24];
    str_cpy(b, UXL_AREA[uxl.area].name, sizeof b);
    if (uxl_view_ng(uxl.area) > 1u) {
        uint32_t n = str_len(b);
        b[n] = ' ';
        b[n + 1u] = (char)('A' + uxl_view_pos(uxl.area,uxl_group_now()));
        b[n + 2u] = 0;
    }
    ui_message(b);
}

/* an area's button tapped in PLAY: the area; the same one again: its next group */
/* View order only. Raw group IDs and EVOLVE's catalog stay stable. */
#if CARAVEL_FX_ARCH_V2 && CARAVEL_UX_SHARED_PAGES && CARAVEL_STASIS2
static uint32_t uxl_fx_order(uint8_t out[UXL_VIEW_CAP])
{
    uint32_t n=0,g;
    out[n++]=0u;
#if FXA_SHM_PAGES
    out[n++]=4u; /* FX MODE before its dependent values; DRY remains here. */
#else
    g=uxl_shared_group_for_id(UXL_SPACE,UXL_SHARED_CHORUS);
    if(g<uxl_area_ng(UXL_SPACE))out[n++]=(uint8_t)g;
#endif
    if(fx_mode_of(song.g[G_RTYPE])==3u){out[n++]=3u;out[n++]=2u;}
    g=uxl_shared_group_for_id(UXL_SPACE,UXL_SHARED_DELAY);
    if(g<uxl_area_ng(UXL_SPACE))out[n++]=(uint8_t)g;
#if FXA_SHM_PAGES
    g=uxl_shared_group_for_id(UXL_SPACE,UXL_SHARED_SHIMMER);
    if(g<uxl_area_ng(UXL_SPACE))out[n++]=(uint8_t)g;
    g=uxl_shared_group_for_id(UXL_SPACE,UXL_SHARED_SHM_ROUTE);
    if(g<uxl_area_ng(UXL_SPACE))out[n++]=(uint8_t)g;
    g=uxl_shared_group_for_id(UXL_SPACE,UXL_SHARED_HALL);
    if(g<uxl_area_ng(UXL_SPACE))out[n++]=(uint8_t)g;
    g=uxl_shared_group_for_id(UXL_SPACE,UXL_SHARED_CHORUS);
    if(g<uxl_area_ng(UXL_SPACE))out[n++]=(uint8_t)g;
#else
    out[n++]=4u; /* legacy REVERB position */
#endif
    out[n++]=1u;
    return n;
}
#endif
#if CARAVEL_UX_SHARED_PAGES
/* Capacity follows the descriptor count, not the visible membership. Keep raw
 * group identity/EVOLVE catalog unchanged; project visibility into this one list. */
static uint32_t uxl_view_order(uint32_t area, uint8_t out[UXL_VIEW_CAP])
{
    uint8_t raw[UXL_VIEW_CAP];
    uint32_t n=0, count=0;
    if (area >= UXL_N) return 0;
    if (uxl_memo.on && uxl_memo.area1 == area + 1u) {
        for(uint32_t p=0;p<uxl_memo.n;p++) out[p]=uxl_memo.o[p];
        return uxl_memo.n;
    }
#if CARAVEL_FX_ARCH_V2 && CARAVEL_STASIS2
    if (area==UXL_SPACE) count=uxl_fx_order(raw);
    else
#endif
    {
        count=uxl_area_ng(area);
        for(uint32_t g=0;g<count;g++) raw[g]=(uint8_t)g;
    }
    for(uint32_t p=0;p<count;p++) if(uxl_view_member(area,raw[p])) out[n++]=raw[p];
#if CARAVEL_UX_EVOLVE && CARAVEL_ELASTIC_P1
    if(area==UXL_MOVE){
        uint32_t springs=uxl_shared_group_for_id(area,UXL_SPRINGS_ID);
        for(uint32_t p=0;p<n;p++)if(out[p]==springs){
            uint32_t to=0;
            while(to<p&&out[to]!=3u)to++;
            if(to<p){to++;for(uint32_t q=p;q>to;q--)out[q]=out[q-1];out[to]=(uint8_t)springs;}
            break;
        }
    }
#endif
#if UXL_BUILD_PAGE_SETS
    n += uxl_extra_order(area, out + n);
#endif
    if (uxl_memo.on) {
        for(uint32_t p=0;p<n;p++) uxl_memo.o[p]=out[p];
        uxl_memo.n=(uint8_t)n;
        uxl_memo.area1=(uint8_t)(area+1u);
    }
    return n;
}
static uint32_t uxl_view_ng(uint32_t area)
{
    uint8_t o[UXL_VIEW_CAP]; return uxl_view_order(area,o);
}
static uint32_t uxl_view_at(uint32_t area,uint32_t pos)
{
    uint8_t o[UXL_VIEW_CAP]; uint32_t n=uxl_view_order(area,o);
    return pos<n ? o[pos] : UXL_VIEW_EMPTY;
}
static uint32_t uxl_view_pos(uint32_t area,uint32_t g)
{
    uint8_t o[UXL_VIEW_CAP]; uint32_t n=uxl_view_order(area,o);
    for(uint32_t p=0;p<n;p++) if(o[p]==g) return p;
    return UXL_VIEW_EMPTY;
}
static uint32_t uxl_view_resolve(uint32_t area,uint32_t rank)
{
    uint8_t o[UXL_VIEW_CAP]; uint32_t n=uxl_view_order(area,o);
    for(uint32_t p=0;p<n;p++) if(uxl_group_rank(area,o[p])>=rank) return o[p];
    return n ? o[n-1u] : UXL_VIEW_EMPTY;
}
#endif

static void uxl_area_tap(uint32_t area)
{
#if UXL_LOOP_PAGE
    if (uxl.loop) {                                     /* the LOOP page goes; the area's own button only closes it */
        uxl_loop_close();
        if (area == uxl.area)
            return;
    }
#endif
    if (area == uxl.area && uxl.start) {
        /* the start page is SENDS without having opened it: tapping FX opens SENDS (stays), as in BUILD */
    } else if (area == uxl.area) {
        if (uxl_view_ng(area) > 1u) {
#if CARAVEL_UX_SHARED_PAGES
            uint32_t pos=uxl_view_pos(area,uxl_group_now()), n=uxl_view_ng(area);
            if(pos<n) uxl_group_set(area,uxl_view_at(area,(pos+1u)%n));
#else
            uxl.grp[area] = (uint8_t)((uxl_group_now() + 1u) % uxl_area_ng(area));
#endif
        }
    } else {
        uxl.area = (uint8_t)area;
    }
    uxl.start = 0;
    uxl.hot_t = 0;
    ui.force = 1;
    ui.msg_t = 0;
}
static void uxl_select(int32_t s)       /* SELECT in PLAY: the group within the area */
{
#if UXL_LOOP_PAGE
    if (uxl.loop) {                                     /* two pages, LOOP and VARY: SELECT never leaves them */
        if (s && uxl.loop_pg != (s > 0)) {
            uxl.loop_pg = s > 0;
            ui.force = 1;
        }
        return;
    }
#endif
    uxl.hint_until=0;
    uxl.start = 0;
    uint32_t ng = uxl_view_ng(uxl.area);
    if (ng > 1u) {
#if CARAVEL_UX_SHARED_PAGES
        uint32_t now = uxl_view_pos(uxl.area,uxl_group_now());
        if (now >= ng) return;
        /* SELECT returns a signed detent count, not just a direction. Clamp
         * the delta before adding so even an extreme burst cannot overflow.
         * group_set only records the cursor; intermediate pages have no actions. */
        int32_t delta = clamp(s, -(int32_t)now, (int32_t)(ng - 1u - now));
        uint32_t next = (uint32_t)((int32_t)now + delta);
        if (!s || next == now) return; /* no-op must not erase a hidden stable ID */
        uxl_group_set(uxl.area,uxl_view_at(uxl.area,next));
#else
        uxl.grp[uxl.area] = (uint8_t)clamp((int32_t)uxl_group_now() + (s > 0 ? 1 : -1), 0, (int32_t)ng - 1);
#endif
        uxl.hot_t = 0;
        ui.force = 1;
    }
}
/* HARM area: a track that plays from the HARMONY bus, a chord from it, or EXT has no key of its own (the BUILD KEY page is hidden for it too):
 * its ROOT and SCL arcs then set the global HARMONY key, as BUILD's HARM page does, and say so ("H ROOT", "H SCL", the G mark). */
static int uxl_hm_key_global(const uxl_tg_t *t)
{
    return uxl.area == UXL_HARM && t->kind == HP_TRACK && (t->id == P_ROOT || t->id == P_SCALE) && !harm_has_key(TSEL);
}
static void uxl_hm_key_turn(uint32_t id, int32_t s)
{
    int32_t st = s > 0 ? 1 : -1;
    uint32_t root = harmony_key_root_eff(), scale = harmony_key_scale_eff();
    if (id == P_ROOT) root = (uint32_t)((((int32_t)root + st) % 12 + 12) % 12);
    else scale = (uint32_t)clamp((int32_t)scale + st, 0, (int32_t)(sizeof N_SCALE / sizeof N_SCALE[0]) - 1);
    harmony_key_root = (uint8_t)root;
    harmony_key_scale = (uint8_t)scale;
    harmony_key_mode = 1u;                              /* an explicit edit decouples the key from T1 */
}
static uint32_t uxl_hc_target(void);
static void uxl_cap_knob(uint32_t k, int32_t s);
static int uxl_env_reset_held(void)                   /* ENV held while a knob turns: the knob resets its parameter (PLAY and BUILD) */
{
    return (fm1_in.buttons & (1u << panel.btn[B_ENV])) != 0u;
}
/* ENV + knob: a track sound parameter of a factory preset goes back to the preset's value; if it is there already (or is a user sound or
 * not a sound parameter), a bipolar one goes to 0 and any other to its default. One reset per knob and hold (the other detents of the
 * same hold are swallowed), so a second hold toggles preset -> neutral. */
static void uxl_env_reset(uint32_t k, hp_ref_t r)
{
    const param_desc_t *d = hp_desc(r);
    int32_t cur, want;
    const char *msg = "RESET: DEFAULT";
    if (k < 4u) {
        if (uxl_rst_done & (1u << k)) { uxl.hot_k = (uint8_t)k; uxl.hot_t = 40; ui.force = 1; return; }
        uxl_rst_done |= (uint8_t)(1u << k);
    }
    ui.pg_down &= (uint16_t)~(1u << panel.btn[B_ENV]);   /* ENV used with a knob is no page tap */
    if (!d) { ui_message("NO RESET HERE"); return; }
    cur = hp_get(r);
    want = (d->min < 0 && d->max > 0) ? 0 : d->def;
    if (r.kind == HP_TRACK && hp_owner(r) < NTRK && hp_tid(r) < P_COUNT && trk[hp_owner(r)].user == 0u) {
        const track_t *t = &trk[hp_owner(r)];
        int16_t v[P_COUNT];
        lfo2_config_t l2;
        preset_sound_values(t->eng_req, t->preset, v, &l2);
        if (v[hp_tid(r)] != cur) { want = v[hp_tid(r)]; msg = "RESET: PRESET"; }
        else msg = (d->min < 0 && d->max > 0) ? "RESET: ZERO" : "RESET: DEFAULT";
    } else if (d->min < 0 && d->max > 0) msg = "RESET: ZERO";
    if (want == cur) msg = "AT ORIGINAL";
    else hp_set(r, want, 1);
    ui_message(msg);
    uxl.hot_k = (uint8_t)k;
    uxl.hot_t = 40;
    ui.force = 1;
}
#if CARAVEL_UX_SHARED_PAGES
/* Numeric editing shared by mapped BUILD and PLAY pages. Callers still own
 * mode-specific automation, momentary, spring and lock semantics. */
static int32_t uxl_shared_turn_value(const param_desc_t *d, int32_t v, uint32_t k, int32_t s)
{
    return param_turn(d, v, accel(EN_K1 + k, s, d->fmt == F_ENUM ? 0 : d->max - d->min));
}
#endif
static void uxl_knob(uint32_t k, int32_t s)
{
    uxl.hint_until=0;
    uxl_tg_t tg[4];
#if CARAVEL_UX_CAPTURE
    if (fm1_in.buttons & (1u << panel.btn[B_REC])) {    /* REC held: the arcs are not turned, K1 is the CAPTURE length */
        uxl_cap_knob(k, s);
        return;
    }
#endif
#if UXL_BUILD_PAGE_SETS
    if (uxl_group_now() >= UXL_EXTRA_BASE) {
        uxl_extra_enter(uxl_group_now());
        uxl.play = 0;
        hp_ref_t target;
        int has_target = uxl_inter_ref(k, &target);
        uxl.play = 1;
        const param_desc_t *desc = has_target ? hp_desc(target) : 0;
        if (desc && uxl_env_reset_held()) {
            uxl_env_reset(k, target);
            return;
        }
        if (desc && uxl_lfo_mom()) {
            if (!uxl_mom_remember(target, hp_get(target))) return;
            hp_set(target, param_turn(desc, hp_get(target), s), 0);
        }
#if CARAVEL_ELASTIC_P1
        else if (desc && hp_el1.on && uxl_el_turn(target, s)) {
            /* The live spring owns the target; its base value stays stored. */
        }
#endif
        else {
#if CARAVEL_ELASTIC_P1
            if (desc) uxl_el_bg_free(target);
#endif
            uxl.play = 0;
            edit_param(k, s);
            uxl.play = 1;
        }
        ui.hot_col = (uint8_t)k; ui.hot_t = 40;
        return;
    }
#endif
    hp_ref_t r;
    const param_desc_t *d;
#if CARAVEL_UX_EVOLVE
    if (uxl_ev_group() >= 0) {                          /* EVOLVE: the arcs are the verb's setup */
#if CARAVEL_UX_SHARED_PAGES
        if (!s || !uxl_ev_show(UXL_EVB[uxl_ev_group()], k)) return;
#endif
        uxl.ev = (uint8_t)uxl_ev_group();
        uxl_ev_setup_turn(UXL_EVB[uxl_ev_group()], k, s);
        uxl.hot_k = (uint8_t)k;
        uxl.hot_t = 40;
        ui.force = 1;
        return;
    }
#endif
#if CARAVEL_UX_SHARED_PAGES
    {
        const uxl_shared_t *shared=uxl_shared_for_group(uxl.area,uxl_group_now());
        if(shared&&shared->id==UXL_MOD_ID&&k==0u){
            if(s)mod_ui_slot=(uint8_t)clamp((int32_t)mod_ui_slot+(s>0?1:-1),0,NMSLOT-1u);
            uxl.hot_k=0;uxl.hot_t=40;ui.force=1;
            return; /* never a parameter, motion, morph or MOM journal write */
        }
    }
#endif
    uxl_group(uxl.area, uxl_group_now(), tg);
#if CARAVEL_STASIS2 && !FELUCCA_FM4
    if(uxl.area==UXL_SPACE && uxl_group_now()==0u && (k==2u||k==3u) && s)
        wd_convert(TSEL);                               /* the first turn of WET or MIX takes the track to BALANCE (core.h P_FXM) */
#endif
#if CARAVEL_STASIS2
    if(uxl.area==UXL_SPACE && (uxl_group_now()==2u||uxl_group_now()==3u) &&
       song.g[G_RTYPE]!=3u) {
        ui_message("TANK: SET TYPE STASIS");
        return;
    }
#endif
    if (!tg[k].kind)
        return;
    if (uxl_env_reset_held()) {                         /* ENV held: reset instead of turn (only plain parameters have an original) */
        hp_ref_t rr = uxl_ref(&tg[k]);
        if (hp_desc(rr)) uxl_env_reset(k, rr);
        else if (!(uxl_rst_done & (1u << k))) { uxl_rst_done |= (uint8_t)(1u << k); ui_message("NO RESET HERE"); }
        return;
    }
#if CARAVEL_FX_ARCH_V2 && CARAVEL_UX_SHARED_PAGES
    if(tg[k].kind==UXL_KFXA){
        unsigned id=tg[k].id,owner=fx_arch_ui_owner(id,song.sel);
        const param_desc_t *typed=fx_arch_ui_id_desc(id);
        if(!typed||!fx_arch_ui_available(id))return;
#if FXA_SHM_PAGES
        if(uxl_lfo_mom()&&fx_arch_ui_legacy_lock(id,fx_arch_legacy_hall)){
            ui_message("AUTO DAMP: NORMAL TURN");return;
        }
#endif
#if FELUCCA_HOME_PERF
        hp_last_valid=0;
#endif
        if(uxl_lfo_mom()&&
           !uxl_mom_remember((hp_ref_t){.kind=UXL_KFXA,.id=(uint16_t)id,.track=(uint8_t)owner,.engine=255},fx_arch_get(id,owner)))return;
        fx_arch_ui_turn(id,owner,typed,accel(EN_K1+k,s,typed->fmt==F_ENUM?0:typed->max-typed->min));
        uxl.hot_k=(uint8_t)k;uxl.hot_t=40;
        return;
    }
#endif
#if CARAVEL_STASIS_EXPAND
    if (tg[k].kind == UXL_KTONE) {
        if (song.g[G_RTYPE] != 3u) { ui_message("SET REVERB STASIS"); return; }
#if CARAVEL_UX_SHARED_PAGES
        if (uxl_lfo_mom() &&
            !uxl_mom_remember((hp_ref_t){.kind=UXL_KTONE}, stasis_tone)) return;
#else
        if (uxl_lfo_mom() && !(uxl.mom & (1u << k))) {   /* LFO held: it goes back when LFO is let go */
            uxl.mom |= (uint8_t)(1u << k);
            uxl.mom_v[k] = stasis_tone;
            uxl.mom_r[k].kind = UXL_KTONE;
        }
#endif
        stasis_tone = (int16_t)clamp((int32_t)stasis_tone +
                                   accel(EN_K1 + k, s, 127), 0, 127);
        uxl.hot_k = (uint8_t)k;
        uxl.hot_t = 40;
        ui.force = 1;
        return;
    }
#endif
#if CARAVEL_STASIS2
    if (tg[k].kind == UXL_KSTASIS) {
        if (song.g[G_RTYPE]!=3u) { ui_message("SET TYPE STASIS"); return; }
        if (tg[k].id == UXL_ST_STATE) { ui_message("HOLD FX: B4 C5 D5"); return;   /* SOURCE is a status; the FX keys change it (action_control.c action_stasis) */ }
#if CARAVEL_UX_BUILD_FX_PLAY_STYLE
        /* PLAY and BUILD must reject the same impossible held grain size. */
        if(tg[k].id==UXL_ST_GRAIN) {
            int32_t wanted=param_turn(uxl_stasis_desc(tg[k].id),uxl_stasis_get(tg[k].id),s);
            uint32_t required=((ST_GRAIN_BASE<<(uint32_t)wanted)+4096u+ST_OFFSET+421u+4096u+
                              256u+stasis_record_factor()-1u)>>st.active_quality;
            if(st.auto_hold && st.valid<required) {
                ui_message("GRAIN TOO LONG");return;
            }
        }
#endif
#if CARAVEL_UX_SHARED_PAGES
        if (uxl_lfo_mom() &&
            !uxl_mom_remember((hp_ref_t){.kind=UXL_KSTASIS,.id=tg[k].id}, uxl_stasis_get(tg[k].id))) return;
#else
        if (uxl_lfo_mom() && !(uxl.mom & (1u << k))) {
            uxl.mom |= (uint8_t)(1u << k);
            uxl.mom_v[k] = uxl_stasis_get(tg[k].id);
            uxl.mom_r[k].kind = UXL_KSTASIS;
            uxl.mom_r[k].id = tg[k].id;
        }
#endif
        uxl_stasis_set(tg[k].id,(int16_t)param_turn(uxl_stasis_desc(tg[k].id),
                                      uxl_stasis_get(tg[k].id),s));
        uxl.hot_k=(uint8_t)k;uxl.hot_t=40u;ui.force=1;
        return;
    }
#endif
    if (tg[k].kind == UXL_KCHORD || tg[k].kind == UXL_KLEFT) {
        if (!harmony_on) { ui_message("HARMONY OFF"); return; }
        if (tg[k].kind == UXL_KCHORD) harmony_command = (uint8_t)(H_J0 + (uint32_t)((((int32_t)uxl_hc_target() + s) % (int32_t)hcount() + (int32_t)hcount()) % (int32_t)hcount()));   /* (s: the detents of this frame) */
        else harmony_command = s > 0 ? H_LONG : H_SHORT;
        uxl.hot_k = (uint8_t)k;
        uxl.hot_t = 40;
        ui.force = 1;
        return;
    }
    if (tg[k].kind == UXL_KFILT) {                      /* FILTER edits P_FILT; other FX macros keep their current live behavior */
#if CARAVEL_UX_SHARED_PAGES
        if (uxl_lfo_mom() &&
            !uxl_mom_remember((hp_ref_t){.kind=UXL_KFILT,.id=(uint16_t)(tg[k].id & 3u),.track=(uint8_t)song.sel}, tg[k].id ? perf_k[tg[k].id & 3u] : TSEL->p[P_FILT])) return;
#else
        if (uxl_lfo_mom() && !(uxl.mom & (1u << k))) {   /* LFO held: MOMENTARY, as for every other arc */
            uxl.mom |= (uint8_t)(1u << k);
            uxl.mom_r[k].kind = UXL_KFILT;
            uxl.mom_r[k].id = (uint16_t)(tg[k].id & 3u);
            uxl.mom_r[k].track = (uint8_t)song.sel;
            uxl.mom_v[k] = (int16_t)(tg[k].id ? perf_k[tg[k].id & 3u] : TSEL->p[P_FILT]);
        }
#endif
        uxl_fx_turn(tg[k].id, k, s);
        uxl.hot_k = (uint8_t)k;
        uxl.hot_t = 40;
        ui.force = 1;
        return;
    }
    if (uxl_hm_key_global(&tg[k])) {
        uxl_hm_key_turn(tg[k].id, s);
        uxl.hot_k = (uint8_t)k;
        uxl.hot_t = 40;
        ui.force = 1;
        return;
    }
#if CARAVEL_UX_EVOLVE && !CARAVEL_UX_SHARED_PAGES
    uxl_ev_loc();
#endif
    r = uxl_ref(&tg[k]);
    d = hp_desc(r);
    if (!d)
        return;
    if (uxl_lfo_mom()) {    /* LFO held: MOMENTARY, the value goes back when LFO is let go */
#if CARAVEL_UX_SHARED_PAGES
        if (!uxl_mom_remember(r, hp_get(r))) return;
#if CARAVEL_UX_EVOLVE
        hp_rm_disengage(r);
#if CARAVEL_ELASTIC_P1
        if(r.kind==HP_TRACK&&hp_owner(r)<NTRK)hp_elastic_p1_manual(hp_owner(r),hp_tid(r));
#endif
        uxl_ev_loc(); /* only after journal admission */
#endif
#else
        if (!(uxl.mom & (1u << k))) {
            uxl.mom |= (uint8_t)(1u << k);
            uxl.mom_v[k] = (int16_t)hp_get(r);
            uxl.mom_r[k] = r;
        }
#endif
#if CARAVEL_UX_SHARED_PAGES
        if (uxl_shared_adapter(uxl.area, uxl_group_now())
#if CARAVEL_FX_ARCH_V2 && CARAVEL_STASIS2 && !FELUCCA_FM4
            || (uxl.area==UXL_SPACE&&uxl_group_now()==0u)
#if FXA_SHM_PAGES
            || (uxl.area==UXL_SPACE&&uxl_group_now()==4u)
#endif
#endif
            )
            hp_set(r, uxl_shared_turn_value(d, hp_get(r), k, s), 0);
        else
#endif
        hp_set(r, param_turn(d, hp_get(r), s), 0);
    } else {
#if CARAVEL_UX_EVOLVE && CARAVEL_UX_SHARED_PAGES
        uxl_ev_loc(); /* descriptor exists; normal or spring turn accepted */
#endif
#if CARAVEL_ELASTIC_P1
        if (hp_el1.on && uxl_el_turn(r, s)) {           /* ELASTIC armed: a spring parameter is pulled, not set */
            uxl.hot_k = (uint8_t)k;
            uxl.hot_t = 40;
            ui.force = 1;
            return;
        }
        uxl_el_bg_free(r);                              /* A2 FREE: a sprung parameter turned plainly is freed */
#endif
#if CARAVEL_UX_SHARED_PAGES
        if (uxl_shared_adapter(uxl.area, uxl_group_now())
#if CARAVEL_FX_ARCH_V2 && CARAVEL_STASIS2 && !FELUCCA_FM4
            || (uxl.area==UXL_SPACE&&uxl_group_now()==0u)
#if FXA_SHM_PAGES
            || (uxl.area==UXL_SPACE&&uxl_group_now()==4u)
#endif
#endif
            ) {
            /* Match BUILD's numeric edit law. MIDI LEARN remains BUILD-only. */
            hp_set(r, uxl_shared_turn_value(d, hp_get(r), k, s), 1);
        } else
#endif
        hp_set(r, param_turn(d, hp_get(r), s), 1);
#if CARAVEL_UX_SHARED_PAGES
        if(r.kind==HP_LFO2)load_extend(&trk[hp_owner(r)]);
#endif
    }
    uxl.hot_k = (uint8_t)k;
    uxl.hot_t = 40;
    ui.force = 1;
}
static void uxl_overview_knob(uint32_t k, int32_t s)   /* BUILD, HOME: K1..K4 are the levels of the four tracks */
{
    hp_ref_t r = {0};
    const param_desc_t *d;
    r.kind = HP_TRACK;
    r.id = P_LEVEL;
    r.track = (uint8_t)k;
    r.engine = 255;
    d = hp_desc(r);
    if (d) {
        hp_set(r, param_turn(d, hp_get(r), s), 1);
        ui.force = 1;
    }
}
/* PLAY, SAVE's PROJECT or USER page: EDIT names the slot, as in BUILD (the foot's EDIT NAME; guess test 2026-12-18: it left
 * SAVE for SOUND). The name screen closes back to this page. 1: it took the tap */
static int uxl_save_rename(void)
{
#if UXL_BUILD_PAGE_SETS
    if (uxl.area == UXL_SAVE && uxl_group_now() >= UXL_EXTRA_BASE) {
        unsigned pg = uxl_extra_page(uxl_group_now());
        if (pg < NPAGES && (PAGES[pg].graph == GR_SLOTS || PAGES[pg].graph == GR_USER)) {
            uxl_extra_enter(uxl_group_now());
            name_rename();
            return 1;
        }
    }
#endif
    return 0;
}
static void uxl_page_tap(uint32_t b)    /* ENV LFO ARP (the layer buttons: uxl_layer_tap) */
{
    uint32_t a;
    for (a = 0; a < UXL_N; a++)
        if (UXL_AREA[a].btn == b) {
            uxl_area_tap(a);
            return;
        }
}
/* BUILD <-> PLAY stay in the same block of functions (E65): the family of the page you are on is the area you land in, and back */
static const uint8_t UXL_FAM[UXL_N] = {FAM_FX, FAM_SCL, FAM_ENV, FAM_LFO, FAM_EDIT, FAM_GLO, FAM_ARP
#if UXL_BUILD_PAGE_SETS
    , FAM_SEQ, FAM_SAVE
#endif
};
#if CARAVEL_UX_EVOLVE
static uint32_t uxl_evp_idx(void);
static uint32_t uxl_page_of(uint32_t graph, uint32_t nth)     /* the nth page with this graph; NPAGES: none */
{
    uint32_t i, n = 0;
    for (i = 0; i < NPAGES; i++)
        if (PAGES[i].graph == graph) {
            if (n == nth)
                return i;
            n++;
        }
    return NPAGES;
}
#endif
#if CARAVEL_UX_SHARED_PAGES
/* Exact PLAY counterparts of existing BUILD pages. This is navigation
 * metadata, not a second parameter table. Partial/setup-only pages stay
 * unmarked until their live bindings are unified. Do not use this mapping
 * to change the legacy EVOLVE target catalog. */
static uint32_t uxl_play_page_at(uint32_t area, uint32_t group)
{
    if (area >= UXL_N || group >= uxl_area_ng(area)) return NPAGES;
    const uxl_shared_t *d = uxl_shared_for_group(area, group);
    if (d) return uxl_shared_page(d); /* shared_for_group checks availability */
    if (group >= uxl_legacy_area_ng(area)) return NPAGES;
    const char *title = 0;
    if (area == UXL_SPACE) {
        if (group == 0u) title = "FX";
#if CARAVEL_STASIS2 && CARAVEL_STASIS_EXPAND && !FELUCCA_FM4
        else if (group == 2u) title = "TEXTURE";
        else if (group == 3u) title = "REGION";
#if FXA_SHM_PAGES
        else if (group == 4u) title = "FX MODE";
#else
        else if (group == 4u && song.g[G_RTYPE] == 3u) title = "REVERB";
#endif
#endif
    } else if (area == UXL_SHAPE) {
        if (group == 1u) title = "MACRO 1-4";
    } else if (area == UXL_ARP && group == 0u) title = "ARP";
#if UXL_BUILD_PAGE_SETS
    else if (area == UXL_ARP && group == 1u) title = "ARP 2";
#endif
    else if (area == UXL_MIX && group == 0u) title = "CLOCK";   /* (one tempo page: PLAY's CLOCK is BUILD's) */
    if (!title) return NPAGES;
    uxl_tg_t tg[4];
    if (!uxl_legacy_group(area, group, tg)) return NPAGES;
    for (uint32_t i = 0; i < NPAGES; i++)
        if (PAGES[i].shared_key == UXL_PAGE_NONE &&
            PAGES[i].fam == UXL_FAM[area] && str_eq(PAGES[i].title, title)
            && page_visible(i)) return i;
    return NPAGES;
}
static int uxl_play_page_find(const page_t *pg, uint32_t *area, uint32_t *group)
{
    if (!pg) return 0;
    const uxl_shared_t *shared = uxl_shared_lookup_page(pg);
    if (shared) {
        uint32_t g;
        if (!uxl_shared_for_page(pg, &g)) return 0;
        uint32_t pos = uxl_view_pos(shared->area, g);
        if (pos >= uxl_view_ng(shared->area) || uxl_view_at(shared->area, pos) != g) return 0;
        if (area) *area = shared->area;
        if (group) *group = g;
        return 1;
    }
    if (pg->shared_key != UXL_PAGE_NONE) return 0; /* malformed tagged page, no title alias */
    for (uint32_t a = 0; a < UXL_N; a++) {
        if (UXL_FAM[a] != pg->fam) continue;
        uint32_t n = uxl_view_ng(a);
        for (uint32_t pos = 0; pos < n; pos++) {
            uint32_t g = uxl_view_at(a, pos);
            uint32_t i = uxl_play_page_at(a, g);
            if (i >= NPAGES || &PAGES[i] != pg) continue;
            if (area) *area = a;
            if (group) *group = g;
            return 1;
        }
    }
    return 0;
}
#endif

static void uxl_area_from_page(void)             /* going to PLAY: the area of the BUILD page shown (the overview: the last one) */
{
    const page_t *pg = cur_page();
    uint32_t a;
    if (ui.home)
        return;
#if UXL_BUILD_PAGE_SETS
    if (uxl_chords_view()) {                           /* BUILD's CHORDS is PLAY's (group A) */
        uxl.area = UXL_HARM;
        uxl_group_set(UXL_HARM, 0u);
        return;
    }
    if (pls_active(&play_sets) != 1u || pg->fam == FAM_SCL) {
        for (unsigned area = 0; area < UXL_N; area++) {
            if (UXL_FAM[area] != pg->fam) continue;
            uint8_t extras[NPAGES];
            unsigned n = uxl_extra_order(area, extras);
            for (unsigned i = 0; i < n; i++) {
                if (uxl_extra_page(extras[i]) != ui.page) continue;
                if (area == UXL_HARM) {
                    unsigned step = pg->graph == GR_LINK ? (link_setup_row ? 7u : 0u) :
                        pg->graph == GR_SCALE ? 1u : pg->graph == GR_CHORD ? (chord_ext_row ? 3u : 2u) :
                        4u + (unsigned)clamp(harmony_edit_dur, 0, 1);
                    if (extras[i] != UXL_EXTRA_HARM + step) continue;
                }
                uxl.area = (uint8_t)area;
                uxl_group_set(area, extras[i]);
                return;
            }
        }
    }
#endif
#if CARAVEL_UX_SHARED_PAGES
    {
        uint32_t g,area;
        if(uxl_play_page_find(pg,&area,&g)){uxl.area=(uint8_t)area;uxl_group_set(area,g);return;}
        const uxl_shared_t *hidden=uxl_shared_lookup_page(pg);
        if(hidden){
            uxl.area=hidden->area;uxl.shared_id[hidden->area]=hidden->id;
#if CARAVEL_UX_EVOLVE && CARAVEL_ELASTIC_P1
            if(hidden->id==UXL_SPRINGS_ID)hp_el_setup_page=1u;
#endif
            return;
        }
        /* Entering from a different BUILD page explicitly selects legacy context. */
        for (a = 0; a < UXL_N; a++)
            if (UXL_FAM[a] == pg->fam) uxl.shared_id[a] = 0;
    }
#endif
#if CARAVEL_UX_EVOLVE
    if (pg->graph == GR_EVOLVE) {                   /* RANDOM, JOURNEY, SPRING, SPRINGS: MOVE's verbs */
        uint32_t idx = uxl_evp_idx();
        uxl.area = UXL_MOVE;
        uxl.grp[UXL_MOVE] = (uint8_t)(idx == 0u ? 1u : idx == 1u ? 2u : 3u);
        return;
    }
    if (pg->graph == GR_PAIR) {
        uxl.area = UXL_MOVE;
        uxl.grp[UXL_MOVE] = (uint8_t)UXL_EVN;
        return;
    }
#endif
    for (a = 0; a < UXL_N; a++)
        if (UXL_FAM[a] == pg->fam) {
            uxl.area = (uint8_t)a;
#if CARAVEL_UX_SHARED_PAGES
            /* Related fallback for noncanonical screens; no binding change. */
            if (a == UXL_SPACE) {
                uint32_t g = 0;
#if CARAVEL_STASIS2
                if (str_eq(pg->title, "TEXTURE")) g = 2u;
                else if (str_eq(pg->title, "REGION")) g = 3u;
                else if (str_eq(pg->title, "REVERB")) g = 4u;
#else
                if (str_eq(pg->title, "REVERB")) g = 2u;
#endif
                uxl_group_set(a, g);
            } else if (a == UXL_MOVE) uxl_group_set(a, 0u);
#endif
            return;
        }
}
static void uxl_page_from_area(void)             /* going to BUILD, the area changed in PLAY: the family of the area (or the verb's page) */
{
    uint32_t fam = UXL_FAM[uxl.area];
#if UXL_BUILD_PAGE_SETS
    if (uxl_group_now() >= UXL_EXTRA_BASE) {
        uxl_extra_enter(uxl_group_now());
        return;
    }
    if (uxl.area == UXL_HARM && uxl_group_now() == 0u) {   /* PLAY's CHORDS is BUILD's (the LINK page, CHORDS view) */
        uxl_extra_enter(UXL_EXTRA_HARM + 6u);
        return;
    }
#endif
#if CARAVEL_UX_SHARED_PAGES
    {
        uint32_t i=uxl_play_page_at(uxl.area,uxl_group_now());
        if(i<NPAGES){
            ui.page = (uint8_t)i;
            ui.fam_last[PAGES[i].fam] = ui.page;
            ui.home = 0;
            page_entered();
            return;
        }
    }
#endif
#if CARAVEL_UX_EVOLVE
    if (uxl.area == UXL_MOVE && uxl_group_now() >= 1u) {
        uint32_t v = uxl_group_now() - 1u, i;
#if CARAVEL_UX_SHARED_PAGES && CARAVEL_ELASTIC_P1
        if(v==2u&&uxl_el_page2())i=uxl_page_of(GR_EVOLVE,3u);
        else
#endif
        i = v == UXL_EV_PAIR ? uxl_page_of(GR_PAIR, 0) : uxl_page_of(GR_EVOLVE, v);
        if (i < NPAGES
#if CARAVEL_UX_SHARED_PAGES
            && page_visible(i)
#endif
           ) {
            ui.page = (uint8_t)i;
            ui.fam_last[PAGES[i].fam] = ui.page;
            ui.home = 0;
            page_entered();
            return;
        }
    }
#endif
#if CARAVEL_UX_SHARED_PAGES
    /* These are related legacy fallbacks, not identical shared bindings. */
    if (uxl.area == UXL_SPACE || uxl.area == UXL_MOVE) {
        const char *title = 0;
        uint32_t g = uxl_group_now(), i;
        if (uxl.area == UXL_MOVE) title = "LFO";
        if (uxl.area == UXL_SPACE) {
            title = "FX";
#if CARAVEL_STASIS2
            if (g == 2u) title = "TEXTURE";
            else if (g == 3u) title = "REGION";
            else if (g == 4u) title = "REVERB";
#else
            if (g == 2u) title = "REVERB";
#endif
        }
        for (i = 0; title && i < NPAGES; i++)
            if (PAGES[i].fam == fam && str_eq(PAGES[i].title, title) && page_visible(i)) {
                ui.page = (uint8_t)i;
                ui.fam_last[fam] = ui.page;
                ui.home = 0;
                page_entered();
                return;
            }
        for (i = 0; i < NPAGES; i++)
            if (PAGES[i].fam == fam && page_visible(i) && !uxl_shared_for_page(&PAGES[i], 0)) {
                ui.page = (uint8_t)i;
                ui.fam_last[fam] = ui.page;
                ui.home = 0;
                page_entered();
                return;
            }
    }
#endif
    if (ui.home || cur_page()->fam != fam)
        open_family(fam);
}
#if CARAVEL_UX_SHARED_PAGES
static uint16_t uxl_effective_shared_id(void)
{
    const uxl_shared_t *d = uxl_shared_for_group(uxl.area, uxl_group_now());
    return d ? d->id : 0;
}
/* Page entry can be a clamped/no-op detent. Invalidate only on a real
 * BUILD context change, including navigating away and back. */
static void uxl_build_page_changed(void)
{
    if (uxl.return_hidden && (ui.page != uxl.return_page || ui.home != uxl.return_home))
        uxl.return_hidden = 0;
}
static const uxl_shared_t *uxl_hidden_request(void)
{
    const uxl_shared_t *d = uxl_shared_by_id(uxl.shared_id[uxl.area]);
    return d && d->area == uxl.area && d->id != uxl_effective_shared_id() ? d : 0;
}
static int uxl_context_changed(void)
{
    uint16_t id = uxl_effective_shared_id();
    return uxl.area != uxl.pl_area || id != uxl.pl_shared_id ||
           (!id && uxl_group_now() != uxl.pl_grp);
}
#endif
static void uxl_toggle(void)            /* HOME held: BUILD <-> PLAY, only with nothing else held */
{
    uint32_t others = fm1_in.buttons & ~(1u << panel.btn[B_HOME]);
    if (!uxl_free() || others || fm1_in.notes)
        return;
    if (!uxl.play) {                                    /* to PLAY: the area of this block of functions */
#if CARAVEL_UX_SHARED_PAGES
        uxl_build_page_changed();
        uint8_t returning = uxl.return_hidden;
        uxl.return_hidden = 0;
        if (!returning) uxl_area_from_page();
#else
        uxl_area_from_page();
#endif
        uxl.pl_area = uxl.area;
        uxl.pl_grp = (uint8_t)uxl_group_now();
#if CARAVEL_UX_SHARED_PAGES
        uxl.pl_shared_id = uxl_effective_shared_id();
        /* A request that became eligible in BUILD is now effective in PLAY.
         * The next return to BUILD must follow it, not the old fallback. */
        if (returning && uxl.pl_shared_id &&
            (ui.home || uxl_play_page_at(uxl.area, uxl_group_now()) != ui.page))
            uxl.pl_shared_id = 0;
    } else {
        const uxl_shared_t *hidden = uxl_hidden_request();
        uxl.return_hidden = 0;
        if (uxl_context_changed() || (hidden && !ui.home &&
            (ui.page >= NPAGES || !page_visible(ui.page) ||
             uxl_shared_lookup_page(cur_page()) == hidden))) {
            uxl.play = 0;
            uxl_page_from_area();
            uxl.play = 1;
        }
        if (hidden) {
            uxl.return_hidden = 1;
            uxl.return_page = ui.page;
            uxl.return_home = ui.home;
        }
#else
    } else if (uxl.area != uxl.pl_area || uxl_group_now() != uxl.pl_grp) {
        uxl.play = 0;
        uxl_page_from_area();
        uxl.play = 1;
#endif
    }
    uxl.play ^= 1u;
    uxl.lvl = 0;
    uxl.start = 0;
#if CARAVEL_UX_EVOLVE
    uxl.inter = 0;
    if (uxl.play && !uxl.ev_init) {                     /* the first row a ROW means: SOUND A */
        uxl.ev_init = 1;
        uxl.ev_a = UXL_SOUND;
        uxl.ev_g = 0;
    }
#endif
    uxl.hint_until=uxl.play?fm1_ms+5000u:0u;
    uxl.pv = 0;
    uxl.hot_t = 0;
    ui.layer = 0;
    ui.force = 1;
    uxl.cap_view = 0;
    uxl.cap_auto = 0;
#if UXL_LOOP_PAGE
    uxl.loop = uxl.loop_card = 0;
#endif
    if(uxl.play)ui.msg_t=0;             /* the entry help, not a redundant PLAY message */
    else ui_message("BUILD");
}
/* Power-on (main.c, and the emulator's web_power_on): PLAY, the level the instrument is played in (CARAVEL_START_PLAY, default on; the tests' emulators
 * go on to BUILD by web_test_build). The LEVELS screen is open at the first power-on, until it has been shown once: its bit is kept with the settings
 * (bit 7 of the byte layer_seen uses, favorites.factory[15][31]; the layers use bits 1..6). Held buttons at power-on (the panel setup): BUILD as before. */
#ifndef CARAVEL_START_PLAY
#define CARAVEL_START_PLAY 1
#endif
#define UXL_SEEN (favorites.factory[15][31])
static void uxl_boot(void)
{
    if (!CARAVEL_START_PLAY)
        return;
    uxl.play = 0;
    uxl_toggle();
    uxl.start = uxl.play && uxl.area == UXL_SPACE;
    if (uxl.play && !((UXL_SEEN >> 7) & 1u)) {
        uxl.lvl = 1;
        uxl.lvl_t = fm1_ms;
        UXL_SEEN |= 0x80u;
        settings_save();
    }
}
#if CARAVEL_UX_CAPTURE
static void uxl_cap_rec(void)                       /* REC tapped: the live notes become the loop, or are added to it (overdub, E45) */
{
    if (!cap_post(CAP_OP_REC, cap_selected(), CAP_BARS[cap_li[cap_selected()]]))     /* (the audio context answers, uxl_cap_poll says it) */
        ui_message("CAPTURE BUSY");
}
static void uxl_cap_loop(void)                      /* the loop pauses or goes on */
{
    if (!cap_post(CAP_OP_TOGGLE, cap_selected(), 0u))
        ui_message("CAPTURE BUSY");
}
static void uxl_cap_poll(void)                      /* what the audio context did with the commands: the messages */
{
    static const char *const M[] = {0, "CAPTURED", "OVERDUB", "NOTHING TO CAPTURE", "NOTHING TO ADD", "LOOP FULL", "LOOP PAUSED",
                                    "LOOP RUNS", "NO LOOP", "NO CLOCK: PRESS PLAY", "CLEARED",
                                    "QUANT: NEXT LOOP", "QUANT OFF: NEXT", "LOOP RESTORED", "LOOP CHANGED"};
    uint32_t c;
#if UXL_LOOP_PAGE
    vy_flush();
#endif
    while ((c = cap_result()) != CAPR_NONE) {
        if (c < sizeof M / sizeof M[0])
            ui_message(c == CAPR_CLEARED && undo_loop == cap_selected() + 1u ? "SAVE HOLD: UNDO" : M[c]);
        if (c == CAPR_PAUSED || c == CAPR_RUNS)
            uxl.cap_auto = 150;
        ui.force = 1;
    }
}
#if UXL_LOOP_PAGE
/* the LOOP page's knobs, also with REC held. With a loop: K1 PLAY, K2 QUANT, K3 FROM, K4 SPEED (nothing is removed from
 * the take, a change is heard from the next bar line); without one K1 is the LENGTH of the next take. */
static void uxl_cap_knob(uint32_t k, int32_t s)
{
    const uint32_t owner = cap_selected();
    const int32_t dir = s > 0 ? 1 : -1;
    uint32_t len_u, op = 0, val = 0;
    cap_view_t v;
    if (!s || k > 3u) return;
    if (fm1_in.buttons & (1u << panel.btn[B_REC])) {
        /* Even a turn BEFORE the 350ms view threshold must never arm a REC tap
         * or a layer-tap overdub when the button is released. */
        uxl.rec_knob_used = 1u;
        uxl.rec_viewed = 1u;
        uxl.cap_view = 1u;
        ui.rec_t0 |= 2u;  /* btn_hold() consumes the corresponding release */
        ui.pg_down &= (uint16_t)~(1u << panel.btn[B_REC]);
    }
    ui.force = 1u;
    if (uxl.loop_pg && !uxl.cap_view) {                 /* page 2: VARY */
        vy_knob(k, s);
        return;
    }
    cap_view(owner, &v);
    if (!v.ln) {
        if (k == 0u)
            cap_li[owner] = (uint8_t)clamp((int32_t)cap_li[owner] + dir, 0, 5);
        else
            ui_message("CAPTURE LOOP FIRST");
        return;
    }
    len_u = (uint32_t)v.bars << 12;
    if (k == 0u) {                                      /* PLAY: all of it, then halves down to 1/4 bar */
        uint32_t max = 0, at;
        while (max < 7u && cap_win_u(max + 1u) < len_u) max++;
        at = v.wl && v.wl <= max ? v.wl : max + 1u;
        at = (uint32_t)clamp((int32_t)at + dir, 1, (int32_t)max + 1);
        val = at > max ? 0u : at;
        if (val != v.wl) op = CAP_OP_PLAY;
    } else if (k == 1u) {
        val = (uint32_t)clamp((int32_t)v.requested + dir, 0, 5);
        if (val != v.requested) op = CAP_OP_QUANT;
    } else if (k == 2u) {
        const uint32_t w = cap_win_u(v.wl);
        if (!w || w >= len_u) {
            ui_message("SHORTEN PLAY FIRST");
            return;
        }
        val = cap_from_fit((uint32_t)clamp((int32_t)v.fr + dir * (int32_t)(w >= 4096u ? 4u : w >> 10), 0, 127), v.wl, len_u);
        if (val != v.fr) op = CAP_OP_FROM;
    } else {
        val = (uint32_t)((int32_t)v.rot + dir) & ((len_u >> 9) - 1u);   /* ROTATE: round and round in eighths */
        op = CAP_OP_ROTATE;
    }
    if (op && !cap_post(op, owner, val))
        ui_message("CAPTURE BUSY");
}
#else
static void uxl_cap_knob(uint32_t k, int32_t s)   /* REC held: K1 LENGTH unchanged, K2 post-CAPTURE QUANT */
{
    uint32_t owner = cap_selected();
    cap_view_t v;
    if (!s || k > 1u) return;
    /* Even a turn BEFORE the 350ms view threshold must never arm a REC tap
     * or a layer-tap overdub when the button is released. */
    uxl.rec_knob_used = 1u;
    uxl.rec_viewed = 1u;
    uxl.cap_view = 1u;
    ui.rec_t0 |= 2u;  /* btn_hold() consumes the corresponding release */
    ui.pg_down &= (uint16_t)~(1u << panel.btn[B_REC]);
    if (k == 0u) {
        if (uxl_cap_get(owner, 2u)) {
            ui_message("CLEAR LOOP FIRST");
        } else {
            cap_li[owner] = (uint8_t)clamp((int32_t)cap_li[owner] +
                                             (s > 0 ? 1 : -1), 0, 5);
        }
    } else {
        uint32_t next;
        cap_view(owner, &v);
        if (!v.ln) {
            ui_message("CAPTURE LOOP FIRST"); /* no hidden pre-quant for future takes */
        } else {
            next = (uint32_t)clamp((int32_t)v.requested + (s > 0 ? 1 : -1), 0, 5);
            if (next != v.requested && !cap_post(CAP_OP_QUANT, owner, next))
                ui_message("CAPTURE BUSY");
        }
    }
    ui.force = 1u;
}
#endif
#endif
/* the layer buttons' taps (FX SEL EDIT GLO SEQ REC) */
static void uxl_layer_tap(uint32_t l)
{
    if (uxl.play) {
        switch (l) {
        case LAYER_FX: uxl_area_tap(UXL_SPACE); break;
        case LAYER_SCL: uxl_area_tap(UXL_HARM); break;
        case LAYER_EDIT: uxl_area_tap(UXL_SOUND); break;
        case LAYER_GLO: uxl_area_tap(UXL_MIX); break;
#if CARAVEL_UX_CAPTURE
        case LAYER_SEQ:
#if UXL_LOOP_PAGE
            if (!uxl.seq_fired) uxl_loop_open();
#else
            if (uxl.seq_fired) { uxl.seq_fired = 0; break; }
            uxl_cap_loop();
#endif
            break;
        default:
            if (uxl.rec_knob_used) {
                uxl.rec_knob_used = 0;
                uxl.rec_viewed = 0;
                break;
            }
            if (uxl.rec_viewed) { uxl.rec_viewed = 0; break; }
            uxl_cap_rec();
            break;
#else
        case LAYER_SEQ: ui_message("LOOP: LATER"); break;
        default: ui_message("CAPTURE: LATER"); break;
#endif
        }
        return;
    }
    if (l == LAYER_GLO) {               /* BUILD: tapped twice (300 ms): the menu */
        if (uxl.glo_n && fm1_ms - uxl.glo_ms <= 300u && uxl_free()) {
            uxl.glo_n = 0;
            ui.menu = 1;
            ui.force = 1;
            song.seq_mode = 0;
            return;
        }
        uxl.glo_n = 1;
        uxl.glo_ms = fm1_ms;
    } else {
        uxl.glo_n = 0;
    }
    layer_tap(l);
}
/* a layer's button held in PLAY: EDIT SET, SEQ TOOLS and REC SET change sounds and patterns: BUILD only */
static int uxl_layer_blocked(uint32_t l)
{
    return uxl.play && (l == LAYER_EDIT || l == LAYER_SEQ || l == LAYER_REC);
}
static void uxl_home_tap(void)
{
#if UXL_LOOP_PAGE
    if (uxl.play && uxl.loop) {                         /* the way back from the LOOP page */
        uxl_loop_close();
        return;
    }
#endif
    if (uxl.play) {                                     /* PLAY: HOME tapped shows how the levels are switched (the SOUND area is EDIT's) */
        uxl.lvl = !uxl.lvl;
        uxl.lvl_t = fm1_ms;
        uxl.hot_t = 0;
        ui.force = 1;
    } else {
        go_home();
    }
}

/* ------------------------------------------------------------------- draw --- */
static void uxl_text_c(int32_t cx, int32_t y, const aafont_t *f, const char *s, uint16_t fg)
{
    cv_text(cx - text_w(f, s) / 2, y, f, s, fg);
}
static void uxl_text_r(int32_t xr, int32_t y, const aafont_t *f, const char *s, uint16_t fg)
{
    cv_text(xr - text_w(f, s), y, f, s, fg);
}
/* ---- HARMONY position: which chord of the progression sounds, which comes next, in how many bars (BUILD's route map and PLAY's HARM area).
 * Read only; no state is stored. harmony_bar counts whole bars from the start; the fraction comes from the bar clock. */
typedef struct { uint8_t ok, n, cur, nxt, left, extra, hold, len, elapsed; uint16_t prog; uint8_t dur[HARM_MAX]; } uxl_hc_t;   /* len: this chord's bars as they now stand (elapsed + left) */   /* prog: 0..1000, the elapsed part of the current chord */
static void uxl_hc_get(uxl_hc_t *h)
{
    uint32_t total = 0, i, bar, idx, start, frac;
    h->ok = 0;
    if (!harmony_on)
        return;
    h->n = (uint8_t)hcount();
    for (i = 0; i < h->n; i++) {
        h->dur[i] = (uint8_t)(1u << hdur_get(i));
        total += h->dur[i];
    }
    bar = harmony_bar % total;
    idx = harmony_chord_at(harmony_bar);
    start = harmony_chord_start(idx);
    frac = (perf_bars_q16 - harmony_phase) & 0xFFFFu;
    h->cur = (uint8_t)idx;
    h->nxt = (uint8_t)((idx + 1u) % h->n);
    h->extra = harmony_extra;
    h->hold = harmony_hold && harmony_pending != H_RESUME;
    h->left = (uint8_t)(start + h->dur[idx] - bar + harmony_extra);
    h->elapsed = (uint8_t)(bar - start + harmony_rep);
    h->len = (uint8_t)(h->elapsed + h->left);
    h->prog = h->hold ? 1000u : (uint16_t)((((uint32_t)h->elapsed << 16) + frac) / h->len * 1000u >> 16);
    h->ok = 1;
}
static void uxl_hc_name(char *b, uint32_t idx, uint32_t cap)
{
    char t[16];
    harmony_card_name(idx, t, 1);                       /* (chord_name takes tones relative to the root) */
    str_cpy(b, t, cap);
}
/* the short form for the small places: the root, and "m" for a minor chord (the quality is shown in full in PLAY) */
static void uxl_hc_short(char *b, uint32_t idx, uint32_t minor)
{
    char t[16];
    uint32_t n = 1u;
    harmony_card_name(idx, t, 1);
    if (t[1] == '#' || t[1] == 'b') n = 2u;
    memcpy(b, t, n);
    b[n] = 0;
    if (minor && t[n] == 'm' && t[n + 1u] != 'a') { b[n] = 'm'; b[n + 1u] = 0; }
}
/* the chord the selector shows: the one a jump is going to (queued or pending), else the one sounding */
static uint32_t uxl_hc_target(void)
{
    uint32_t c = harmony_command >= H_J0 && harmony_command <= H_J7 ? harmony_command : harmony_pending;
    return c >= H_J0 && c - H_J0 < hcount() ? c - H_J0 : harmony_chord_at(harmony_bar);
}
static uint32_t uxl_hc_sig(void)                            /* the readout changes 8 times per chord at most */
{
    uxl_hc_t h;
    uxl_hc_get(&h);
    return h.ok ? 1u + (uint32_t)h.cur * 7u + (uint32_t)h.left * 31u + (uint32_t)(h.prog >> 7) * 131u + (uint32_t)h.hold * 977u + (uint32_t)harmony_pending * 53u : 0u;
}
/* BUILD's first SEL page, CHORDS (guess test 2026-12-18, row 7: PLAY = BUILD, the same function on the same knob): the LINK page with
 * link_chords_row, PLAY's HARM group A. K1 the root (the HARMONY key for a track without a key of its own), K2 the chord of the
 * progression, K3 the bars left in it, K4 LATCH; HARM (the track's role) follows it, as in PLAY. */
#if UXL_BUILD_PAGE_SETS
static int uxl_chords_view(void)
{
    return !ui.home && cur_page()->graph == GR_LINK && link_chords_row && !link_setup_row;
}
static void uxl_chords_turn(uint32_t k, int32_t s)
{
    uxl_tg_t tg[4];
    if (!s || k > 3u) return;
    if (k == 1u || k == 2u) {                           /* as PLAY's arcs (uxl_knob): commands to the progression */
        if (!harmony_on) { ui_message("HARMONY OFF"); return; }
        if (k == 1u) harmony_command = (uint8_t)(H_J0 + (uint32_t)((((int32_t)uxl_hc_target() + s) % (int32_t)hcount() + (int32_t)hcount()) % (int32_t)hcount()));
        else harmony_command = s > 0 ? H_LONG : H_SHORT;
    } else if (k == 0u && !harm_has_key(TSEL)) {
        uxl_hm_key_turn(P_ROOT, s);
    } else {
        hp_ref_t r;
        const param_desc_t *d;
        uxl_legacy_group(UXL_HARM, 0, tg);
        r = uxl_ref(&tg[k]);
        d = hp_desc(r);
        if (!d) return;
        hp_set(r, param_turn(d, hp_get(r), s), 1);
    }
    ui.hot_col = (uint8_t)k;
    ui.hot_t = 40;
    ui.force = 1;
}
/* the cards' values (the BUILD frame's redraw signature); the painter is PLAY's (uxl_pcp_harm) */
static const param_desc_t *uxl_chords_card(uint32_t col, int32_t *v)
{
    static const param_desc_t CH = {"CHORD", F_INT, -1, HARM_MAX, 0, 0, ""}, LF = {"LEFT", F_INT, 0, 255, 0, 0, ""};
    uxl_hc_t hc;
    uxl_hc_get(&hc);
    if (col == 0u) { *v = harm_has_key(TSEL) ? TSEL->p[P_ROOT] : (int32_t)harmony_key_root_eff(); return &TP[P_ROOT]; }
    if (col == 1u) { *v = hc.ok ? (int32_t)uxl_hc_target() : -1; return &CH; }
    if (col == 2u) { *v = hc.ok ? (hc.hold ? 255 : (int32_t)hc.left) : 0; return &LF; }
    if (col == 3u) { *v = TSEL->p[P_LATCH]; return &TP[P_LATCH]; }
    *v = 0;
    return 0;
}
#endif
/* PLAY: a 2 px line at the foot of the header, the chords of the progression side by side (their length in bars), the current one filling
 * as it plays, the next one lit: where the harmony is and when the next chord comes, in every area of PLAY. */
static void uxl_disc(int32_t cx, int32_t cy, int32_t r, uint16_t c);
static void uxl_hc_paint_bar(void)
{
    uxl_hc_t h;
    uint32_t i, tot = 0, len[HARM_MAX];
    int32_t x = 4, w = 232;
    uxl_hc_get(&h);
    if (!h.ok)
        return;
    for (i = 0; i < h.n; i++) {                         /* the current chord at its length as it now stands (LEFT turned) */
        len[i] = i == h.cur && !h.hold ? h.len : h.dur[i];
        tot += len[i];
    }
    for (i = 0; i < h.n; i++) {
        int32_t sw = (int32_t)(len[i] * (uint32_t)(w - 2 * ((int32_t)h.n - 1)) / tot);
        if (i == h.cur) {                               /* the actual position: the elapsed part light blue on the orange rest of the chord, the pearl at its end */
            int32_t fill = sw * (int32_t)h.prog / 1000, px = x + fill;
            cv_rect(x, 25, sw, 3, T_THEME);                         /* (y25..27: under the two name rows, whose letters end at y23) */
            cv_rect(x, 25, fill, 3, 0x6E5Fu);
            if (px < x + 2) px = x + 2;
            if (px > x + sw - 2) px = x + sw - 2;
            uxl_disc(px, 26, 2, T_TEXT);                            /* the pearl, 5 px: y24..28 */
        } else
            cv_rect(x, 26, sw, 2, i == h.nxt ? T_TEXT : T_LINE);
        x += sw + 2;
    }
}
/* PLAY, HARM area: one short line inside the CAPTURE ring, below its box: "NEXT F 1" = the next chord and the bars until it (this chord is in the HARM tab) */
static void uxl_hc_paint_play(void)
{
    uxl_hc_t h;
    char a[8], b[24];
    uxl_hc_get(&h);
    if (!h.ok) {
        uxl_text_c(120, 138, &AF_S, "OFF", T_DIM);
        return;
    }
    if (h.hold) {
        uxl_text_c(120, 138, &AF_S, "HOLD", T_THEME);
        return;
    }
    str_cpy(b, "NEXT ", sizeof b);
    uxl_hc_short(a, harmony_pending >= H_J0 && harmony_pending - H_J0 < h.n ? (uint32_t)(harmony_pending - H_J0) : h.nxt, 1u);
    str_cpy(b + str_len(b), a, sizeof b - str_len(b));
    str_cpy(b + str_len(b), " ", sizeof b - str_len(b));
    fmt_int(b + str_len(b), (int32_t)h.left);
    uxl_text_c(120, 138, &AF_S, b, T_TEXT);
}
static void uxl_pt(int32_t cx, int32_t cy, int32_t r, int32_t a, int32_t *x, int32_t *y)   /* a clockwise from 12 o'clock */
{
    *x = cx + (r * uxl_sin(a) + 128) / 256;
    *y = cy - (r * uxl_sin(a + 90) + 128) / 256;
}
static const uint8_t UXL_ATAN[65] = {0,1,2,3,4,4,5,6,7,8,9,10,11,11,12,13,14,15,16,17,17,18,19,20,21,21,22,23,24,24,25,26,27,27,28,29,29,30,31,31,32,33,33,34,35,35,36,36,37,37,38,39,39,40,40,41,41,42,42,43,43,44,44,45,45};
static int32_t uxl_ang(int32_t dx, int32_t dy)   /* degrees clockwise from 12 o'clock, 0..359 (dx right, dy up) */
{
    int32_t ax = dx < 0 ? -dx : dx, ay = dy < 0 ? -dy : dy, a;
    if (ax == 0 && ay == 0)
        return 0;
    if (ax <= ay)                                /* steeper than 45 degrees: from the vertical */
        a = UXL_ATAN[ay ? ax * 64 / ay : 0];
    else
        a = 90 - UXL_ATAN[ax ? ay * 64 / ax : 0];
    if (dx >= 0 && dy >= 0) return a;            /* top right */
    if (dx >= 0) return 180 - a;                 /* bottom right */
    if (dy < 0) return 180 + a;                  /* bottom left */
    return 360 - a;                              /* top left */
}
static int32_t uxl_y0;                           /* the strip being drawn: its first row (the arcs skip the rest) */
/* an arc of a ring (radii r0..r1, centre cx cy) over a0..a1 degrees: the track in c0, a0f..a1f in c1 (a pixel scan, no gaps) */
static void uxl_ring(int32_t cx, int32_t cy, int32_t r0, int32_t r1, int32_t a0, int32_t a1, int32_t a0f, int32_t a1f, uint16_t c0, uint16_t c1)
{
    int32_t x, y, xa = cx - r1, xb = cx + r1, ya = cy - r1, yb = cy + r1;
    int32_t lo = r0 * r0, hi = r1 * r1, K = 0, i;
    uint16_t s1[8];
    int shade = r1 - r0 >= 10;
    if (shade) {                                         /* the fill is a soft tube (light in the middle); the rail stays flat */
        static const int8_t TU[8] = {-14, -4, 6, 16, 16, 6, -4, -14};
        K = (int32_t)((8u << 16) / (uint32_t)(hi - lo + 1));
        for (i = 0; i < 8; i++)
            s1[i] = ux_mix(c1, TU[i] > 0 ? T_TEXT : T_BG, TU[i] > 0 ? TU[i] : -TU[i]);
    }
    if (ya < uxl_y0) ya = uxl_y0;
    if (yb > uxl_y0 + 119) yb = uxl_y0 + 119;
    for (y = ya; y <= yb; y++)
        for (x = xa; x <= xb; x++) {
            int32_t dx = x - cx, dy = cy - y, d2 = dx * dx + dy * dy, a;
            if (d2 < lo || d2 > hi)
                continue;
            a = uxl_ang(dx, dy);
            if (a < a0 || a > a1)
                continue;
            if (shade) {
                int32_t b = ((d2 - lo) * K) >> 16;
                cv_pset(x, y, a >= a0f && a <= a1f ? s1[b > 7 ? 7 : b] : c0);
            } else
                cv_pset(x, y, a >= a0f && a <= a1f ? c1 : c0);
        }
}
/* the value as an arc over its quadrant: bipolar parameters fill from their zero */
/* One rule for every arc on the device: cyan = a value of the selected track, orange = a global value (the same orange as the bus node and
 * the global labels). flags: bit 0 the arc is being turned (lighter), bit 1 global. */
#define UXL_ARC_HOT 1
#define UXL_ARC_G 2
/* The path pages (PLAY SENDS and TANK, BUILD's TANK, while the reverb is STASIS): a parameter that is a way in the signal path (STS, REV, DRY, FEED,
 * HALL, CHO) is tied to its arrow in the columns beside the ring (stasis_scope_v6.c stviz_sides) by the colour of its VALUE: the colour of its KNOB (K2 cyan,
 * K3 orange, K4 white; the knob keeps it from page to page), the arrow has the same colour and a style of its own (solid, dotted, dashed). The label and
 * the arc keep the rule of the whole device: orange = global, the track's own white / cyan. The swatch is always visible: K2 solid, K3 dashed,
 * K4 dotted; off-page paths are dash-dot and neutral. Brightness alone indicates route availability, not editability.
 * The turned one has a second arrowhead; width shows gain tiers for open paths. TYPE and DST have no way. */
enum { UXP_NONE, UXP_STS, UXP_REV, UXP_DRY, UXP_FEED, UXP_HALL, UXP_STR, UXP_CHO };
static uint16_t uxl_path_col(uint32_t k) { return k == 1u ? T_ACCENT : k == 2u ? T_THEME : k == 3u ? T_TEXT : T_MID; }
static uint16_t uxl_path_ink(uint32_t k, int active)
{
    return k == 255u ? (active ? T_TEXT : T_DIM) :
           active ? uxl_path_col(k) : ux_mix(uxl_path_col(k),T_BG,55);
}
/* Same knob has the same pattern on every page. Off-page paths have no swatch. */
static uint32_t uxl_path_style(uint32_t knob) { return knob == 1u ? 0u : knob == 2u ? 2u : knob == 3u ? 1u : 3u; }
static int uxl_path_pixel(uint32_t style, uint32_t i)
{
    return style == 0u || (style == 1u && i % 3u == 0u) ||
           (style == 2u && i % 5u < 3u) ||
           (style == 3u && (i % 8u < 3u || i % 8u == 5u));
}
#if CARAVEL_STASIS2 && !FELUCCA_FM4
#if CARAVEL_UX_BUILD_FX_PLAY_STYLE
/* Route availability, not PCM amplitude. Only binary gate transitions
 * invalidate the full frame (scope strips do not cover the side columns).
 * perf_mute(_sd) ramps BEFORE the sends and DRY; a zero gain closes all
 * four track paths. The existing ring and hall have independent gates. */
enum { UXP_GATE_TRACK = 1u, UXP_GATE_RECORD = 2u, UXP_GATE_GRAINS = 4u };
static uint32_t uxl_path_gate_sig(void)
{
    uint32_t k = (uint32_t)(TSEL - trk);
    uint32_t blocked = ((pf.mute & (1u << k)) && pf.mg[k] <= 0) ? UXP_GATE_TRACK : 0u;
    if (st.auto_hold || st.stopping) blocked |= UXP_GATE_RECORD;
    /* Grain heads or an existing crossfade can supply a signal. STOP and
     * RELEASE/NEW retain their old layer until the corresponding gain ends.
     * A fresh FILL/WAIT without heads/crossfade cannot feed STR or FEED. */
    int grains = st.gr_ready != 0;
#if CARAVEL_STASIS_EXPAND
    grains |= st.grain_xfade != 0;
#endif
    if (!grains || (st.stopping ? st.stop_gain <= 0 : st.releasing && st.release_gain <= 0))
        blocked |= UXP_GATE_GRAINS;
    return blocked;
}
#endif
static uint32_t uxl_path_of(const uxl_tg_t *t)
{
    if (t->kind == HP_TRACK) return t->id == P_SSEND ? UXP_STS : t->id == P_REV ? UXP_REV : t->id == P_DRY ? UXP_DRY : t->id == P_CHOR ? UXP_CHO : UXP_NONE;
    if (t->kind == UXL_KSTASIS) return t->id == UXL_ST_FEED ? UXP_FEED : t->id == UXL_ST_HALL ? UXP_HALL : UXP_NONE;
    return UXP_NONE;
}
static uint8_t uxl_path_page(void)
{
    uint32_t g = uxl_group_now();
    return (uint8_t)(uxl.play && uxl.area == UXL_SPACE && song.g[G_RTYPE] == 3 && (g == 0u || g == 4u));
}
/* a short sample of the arrow's line (colour and style) above the label: the second cue beside the colour */
static void uxl_path_swatch(uint32_t k, int32_t cx, int32_t cy)
{
    uint32_t st = uxl_path_style(k);
    int32_t x0 = (k & 1u) == 0u ? cx : cx - 14, i;
    for (i = 0; i < 14; i++)
        if (uxl_path_pixel(st, (uint32_t)i)) cv_rect(x0 + i, cy - 5, 1, 2, uxl_path_col(k));
}
#endif
/* the point at angle a (degrees clockwise from 12 o'clock) and radius r on the orbit ring */
static void uxl_ring_pt(int32_t a, int32_t r, int32_t *x, int32_t *y)
{
    *x = 120 + (r * uxl_sin(a) + 128) / 256;
    *y = 116 - (r * uxl_sin(a + 90) + 128) / 256;
}
/* a filled disc that touches only its own pixels (cv_rrect paints its corners: wrong on a ring) */
#if CARAVEL_STASIS2 && defined(CARAVEL_STASIS_SCOPE_V6) && CARAVEL_STASIS_SCOPE_V6
#include "stasis_scope_v6.c"
#endif
/* Keep the PCM scope/strip centre unchanged. Only its surrounding orbit is smaller. */
static int32_t uxl_orbit_radius(void)
{
#if CARAVEL_STASIS2 && defined(CARAVEL_STASIS_SCOPE_V6) && CARAVEL_STASIS_SCOPE_V6
    if (stviz_enabled()) return 61;
#endif
    return 65;
}
#if CARAVEL_STASIS2 && !FELUCCA_FM4 && CARAVEL_UX_BUILD_FX_PLAY_STYLE && defined(CARAVEL_STASIS_SCOPE_V6) && CARAVEL_STASIS_SCOPE_V6
/* Session-only, independent of PLAY's general entry help; never replaces a real message. */
static uint8_t uxl_path_hint_seen;
static uint32_t uxl_path_hint_until;
static uint8_t uxl_path_help(void)
{
    return (uint8_t)(uxl_path_hint_seen && uxl_path_page() && stviz_enabled() &&
                     (int32_t)(uxl_path_hint_until-fm1_ms)>0);
}
static void uxl_path_hint_tick(void)
{
    if(!uxl_path_hint_seen && uxl_path_page() && stviz_enabled() && !ui.msg_t && !uxl_start_help()){
        uxl_path_hint_seen=1u;
        uxl_path_hint_until=fm1_ms+5000u;
    }
}
#endif
static void uxl_disc(int32_t cx, int32_t cy, int32_t r, uint16_t c)
{
    int32_t dx, dy;
    for (dy = -r; dy <= r; dy++)
        for (dx = -r; dx <= r; dx++)
            if (dx * dx + dy * dy <= r * r + r / 2)
                cv_pset(cx + dx, cy + dy, c);
}
/* a round end of the 13 px ring */
static void uxl_ring_cap(int32_t a, uint16_t c, uint16_t under)
{
    int32_t x, y;
    (void)under;
    uxl_ring_pt(a, uxl_orbit_radius(), &x, &y);
    uxl_disc(x, y, 6, c);
}
/* the thumb: a light disc with a gap round it (it never merges into the ring) and a dot in the arc's colour */
static void uxl_ring_thumb(int32_t a, uint16_t dot, uint16_t disc)
{
    int32_t x, y;
    uxl_ring_pt(a, uxl_orbit_radius(), &x, &y);
    (void)dot;                                           /* a pearl: a shadow, a rim, the body and one gloss; the colour is the fill's job */
    uxl_disc(x + 1, y + 2, uxl_orbit_radius()==61?7:8, ux_mix(T_BG, 0x0000u, 70));
    uxl_disc(x, y, 8, T_BG);
    uxl_disc(x, y, 6, ux_mix(disc, T_BG, 35));
    uxl_disc(x - 1, y - 1, 5, disc);
    uxl_disc(x - 2, y - 2, 2, ux_mix(disc, 0xFFFFu, 75));
}
static void uxl_orbit_arc_f(uint32_t k, int32_t f, int32_t z, int flags)   /* f, z: degrees of the arc (0..76): the value, the zero */
{
    static const int16_t START[4] = {277, 7, 187, 97};         /* K1/K2 top, K3/K4 bottom, reading order; 76 degrees each */
    int32_t a0, a1;
    const int32_t CX = 120, CY = 116;
    uint16_t base = (flags & UXL_ARC_G) ? T_THEME : T_ACCENT, c = (flags & UXL_ARC_HOT) ? ux_mix(base, T_TEXT, 45) : base;
    a0 = START[k] + (f < z ? f : z);
    a1 = START[k] + (f < z ? z : f);
    uxl_ring(CX, CY, uxl_orbit_radius()-7, uxl_orbit_radius()+6, START[k], START[k] + 76, a0, a1 > a0 ? a1 : a0 - 1, T_LINE, c);
    uxl_ring_cap(START[k], T_LINE, T_BG);                         /* round ends: the rail, then the fill */
    uxl_ring_cap(START[k] + 76, T_LINE, T_BG);
    if (a1 > a0) {
        uxl_ring_cap(a0, c, T_LINE);
        uxl_ring_cap(a1, c, T_LINE);
    }
    uxl_ring_thumb(START[k] + f, c, (flags & UXL_ARC_HOT) ? T_TEXT : ux_mix(T_TEXT, T_BG, 12));
}
#if CARAVEL_UX_BUILD_FX_PLAY_STYLE
static void uxl_orbit_disabled(uint32_t k)
{
    static const int16_t START[4]={277,7,187,97};
    uxl_ring(120,116,uxl_orbit_radius()-7,uxl_orbit_radius()+6,START[k],START[k]+76,START[k],START[k]-1,T_LINE,T_LINE);
    uxl_ring_cap(START[k],T_LINE,T_BG);
    uxl_ring_cap(START[k]+76,T_LINE,T_BG);
}
#endif
/* a spring on an arc (E63): a coil from the value it returns to (the anchor) to the weight, which is where the parameter is now.
 * Stretched, the coil is longer; at rest it is a short coil beside the anchor, so an armed arc still reads as a spring. */
/* ELASTIC on an arc as a rubber band: the anchor is a hollow ring, the weight the thumb, between them a taut 3 px band along the rail
 * with fine ticks across it, one per ~5 degrees of stretch (the more it is pulled, the denser). At rest the band is gone and the thumb
 * carries a thin accent outline: armed. Both ends are clamped to the arc, so nothing can leave the ring. A handful of short lines only. */
static void uxl_orbit_spring(uint32_t k, int32_t fa, int32_t fl)
{
    static const int16_t START[4] = {277, 7, 187, 97};
    int32_t d, ad, n, i, x, y, px = 0, py = 0, ax, ay;
    fa = fa < 0 ? 0 : fa > 76 ? 76 : fa;
    fl = fl < 0 ? 0 : fl > 76 ? 76 : fl;
    d = fl - fa;
    ad = d < 0 ? -d : d;
    if (ad >= 2) {
        n = ad / 4 + 1;                                  /* the band: short straight pieces along the arc */
        for (i = 0; i <= n; i++) {
            int32_t ang = START[k] + fa + d * i / n;
            uxl_ring_pt(ang, uxl_orbit_radius(), &x, &y);
            if (i) {
                cv_line(px, py, x, y, T_ACCENT);
                cv_line(px + 1, py, x + 1, y, T_ACCENT);
                cv_line(px, py + 1, x, y + 1, T_ACCENT);
            }
            px = x;
            py = y;
        }
        for (i = 1; i < ad / 5; i++) {                   /* the tension ticks */
            int32_t ang = START[k] + fa + d * i * 5 / ad, x2, y2;
            uxl_ring_pt(ang, uxl_orbit_radius()-4, &x, &y);
            uxl_ring_pt(ang, uxl_orbit_radius()+4, &x2, &y2);
            cv_line(x, y, x2, y2, T_ACCENT);
        }
    } else {                                             /* armed, at rest: an outline round the thumb */
        uxl_ring_pt(START[k] + fl, uxl_orbit_radius(), &x, &y);
        uxl_disc(x, y, uxl_orbit_radius()==61?8:9, T_ACCENT);
    }
    uxl_ring_pt(START[k] + fa, uxl_orbit_radius(), &ax, &ay);           /* the anchor */
    uxl_disc(ax, ay, 6, T_ACCENT);
    uxl_disc(ax, ay, 3, T_BG);
    uxl_ring_thumb(START[k] + fl, T_BG, T_ACCENT);
}
static void uxl_orbit_arc(uint32_t k, const param_desc_t *d, int32_t v, int flags)
{
    int32_t span = d->max - d->min, f = span > 0 ? (v - d->min) * 76 / span : 0, z = 0;
    if (d->min < 0 && d->max > 0)
        z = (0 - d->min) * 76 / span;
    uxl_orbit_arc_f(k, f, z, flags);
}
static uint16_t uxl_hot(uint32_t k) { return uxl.hot_t && uxl.hot_k == k ? T_ACCENT : T_TEXT; }

#include "ui_design_c.h"   /* language C: radius, handle, K tag, chip, panel (before the shared bodies that use them) */
#if CARAVEL_UX_SHARED_PAGES && CARAVEL_UX_EVOLVE
#include "ui_shared_chorus.h"
/* P03 shared pilot contract (CHORUS, ENV, LFO LIVE / LFO DEST).
 * Binding: K(k+1) is exactly uxl_group(area, g)[k] through uxl_ref, the
 * reference uxl_knob writes. A pilot keeps no value copy and no binding table;
 * a BUILD page gets (area, g) from uxl_shared_for_page. LFO SOURCE is another
 * function and is not served by LFO LIVE's slots.
 * Gestures: turns, LFO-held MOMENTARY, ELASTIC pulls, INTERACT and HOT timing
 * stay with their existing handlers; nothing here handles input.
 * Ownership: the adapter and the renderers only read. No parameter or flash
 * write, no note, no timer. The pilot owns its renderer and passes HOT
 * (uxl.hot_k while uxl.hot_t, BUILD ui.hot_col) and INTERACT marks itself. */
typedef struct {
    hp_ref_t ref;
    const param_desc_t *desc;   /* the descriptor in force now (ENV SYNC changes it); 0: EMPTY */
    const char *label;
    int16_t value;              /* configured */
    uint8_t cue;                /* UXL_CUE_* */
    uint8_t norm, neutral;      /* 0..127 of the range, in the shown order */
    uint8_t live;               /* effective position while an armed spring drives it, else 255 */
    uint8_t held;               /* in the MOMENTARY journal: goes back when LFO is let go */
    uint8_t morph;              /* a Random / morph target */
} uxl_slot_t;
static uint8_t uxl_slot_pos(const param_desc_t *d, int32_t v)
{
    int32_t span=d->max-d->min;
    return (uint8_t)(span>0 ? clamp((enum_rank(d,v)-d->min)*127/span,0,127) : 0);
}
static int uxl_slot_held(hp_ref_t r)
{
    for(uint32_t j=0;j<4u;j++)
        if((uxl.mom&(1u<<j)) && uxl_ref_same(uxl.mom_r[j],r))return 1;
    return 0;
}
/* Shared slot read. The caller owns the short IRQ snapshot, including any
 * domain state that must be coherent with the parameter. Resolve the group
 * before locking and finish catalog/gesture annotations after unlocking. */
static void uxl_slot_capture(const uxl_tg_t tg[4], uint32_t n, uint32_t k, uxl_slot_t *s)
{
    memset(s,0,sizeof *s);
    s->live=255u;
    if(k>=n || (tg[k].kind!=HP_TRACK && tg[k].kind!=HP_GLOBAL && tg[k].kind!=HP_LFO2))return;
    hp_ref_t r=uxl_ref(&tg[k]);
    const param_desc_t *d=hp_desc(r);
    if(!d)return;
    s->ref=r;
    s->desc=d;
    s->label=tg[k].lab?tg[k].lab:d->label;
    s->value=(int16_t)hp_get(r);
#if CARAVEL_ELASTIC_P1
    if(r.kind==HP_TRACK && hp_el1.on && hp_el_free_track[r.track]) {
        int sl=uxl_el_slot_of(r.track,hp_tid(r));
        if(sl>=0)s->live=uxl_slot_pos(d,hp_elastic_p13_row_value(r.track,(uint32_t)sl));
    }
#endif
}
/* Finish display annotations only after releasing the IRQ snapshot. */
static void uxl_slot_finish(uxl_slot_t out[4])
{
    for(uint32_t k=0;k<4u;k++) {
        uxl_slot_t *s=&out[k];
        const param_desc_t *d=s->desc;
        if(!d)continue;
        s->cue=uxl_control_cue(1,d->min,d->max,d->names!=0);
        s->norm=uxl_slot_pos(d,s->value);
        s->neutral=uxl_slot_pos(d,0);
        s->held=(uint8_t)uxl_slot_held(s->ref);
        s->morph=(uint8_t)uxl_morph_has(s->ref);
    }
}
/* One consistent snapshot of the four slots. Pilot areas hold HP references
 * only; any other kind of target is reported EMPTY rather than guessed. */
static __attribute__((unused)) void uxl_slot_views(uint32_t area, uint32_t g, uxl_slot_t out[4])
{
    uxl_tg_t tg[4];
    uint32_t n=uxl_group(area,g,tg);
    uint32_t irq=perf_irq_save();      /* descriptor, value and spring position only */
    for(uint32_t k=0;k<4u;k++) uxl_slot_capture(tg,n,k,&out[k]);
    perf_irq_restore(irq);
    uxl_slot_finish(out);
}
/* ENV pilot: configured host-envelope model, not a measured audio envelope.
 * Use actual DSP coefficients, not a second time table or a saved edit state.
 * Active engine qualifications describe the host envelope's applicability;
 * requested engine is retained separately during a pending engine switch.
 * A spring's live position remains a distinct slot annotation. */
typedef struct {
    uxl_slot_t slot[4];
    uint32_t quarter, attack, decay, release, sustain;
    uint8_t track, sync, engine, requested, ownenv, amp, cells;
} uxl_env_view_t;
static void uxl_env_coeff(uxl_env_view_t *v)
{
    const int32_t a=v->slot[0].value, d=v->slot[1].value, r=v->slot[3].value;
    v->attack=v->sync?esync_one(v->quarter,a,0):ENV_LIN[a&127];
    v->decay=v->sync?esync_one(v->quarter,d,1):ENV_EXP[d&127];
    v->release=v->sync?esync_one(v->quarter,r,2):ENV_EXP[r&127];
    v->sustain=(uint32_t)(v->slot[2].value&127)<<17;
}
/* Both mode-specific renderers can use this same read model. No renderer,
 * phase or layout choice here. Resolve eligibility/catalog outside the lock;
 * take only parameter/engine state inside. The tempo is the current measured
 * or internal quarter from the existing DSP helper, sampled after unlock. */
static __attribute__((unused)) int uxl_env_state(uxl_env_view_t *v)
{
    uxl_tg_t tg[4];
    uint32_t g=uxl_shared_group_for_id(UXL_SHAPE,UXL_SHARED_ENV);
    memset(v,0,sizeof *v);
    if(g>=uxl_area_ng(UXL_SHAPE))return 0;
    uint32_t n=uxl_group(UXL_SHAPE,g,tg);
    if(n!=4u)return 0;
    uint32_t irq=perf_irq_save();
    v->track=(uint8_t)song.sel;
    const track_t *t=&trk[v->track];
    v->sync=(uint8_t)(t->p[P_ESYNC]!=0);
    v->engine=t->engine;
    v->requested=t->eng_req;
    const engine_t *e=ENGINES[eng_idx(v->engine)];
    v->ownenv=(uint8_t)(e->ownenv!=0);
    v->amp=(uint8_t)(e->amp!=0);
    v->cells=(uint8_t)(eng_idx(v->engine)==ENGI_DRONE && drone_cells(t));
    for(uint32_t k=0;k<4u;k++)uxl_slot_capture(tg,n,k,&v->slot[k]);
    perf_irq_restore(irq);
    for(uint32_t k=0;k<4u;k++)
        if(!v->slot[k].desc || v->slot[k].ref.kind!=HP_TRACK || v->slot[k].ref.track!=v->track)return 0;
    v->quarter=v->sync?beat_samples():0u;
    uxl_env_coeff(v);
    uxl_slot_finish(v->slot);
    return 1;
}
#if CARAVEL_FX_ARCH_V2 && CARAVEL_STASIS2 && !FELUCCA_FM4
#include "ui_shared_sends.h"
#include "ui_shared_delay.h"
#if FXA_SHM_PAGES
#include "ui_shared_shimmer.h"
#include "ui_shared_reverb.h"
#include "ui_shared_mode.h"
static uint8_t uxl_shm_raw[4];
static uint8_t uxl_reverb_raw[3],uxl_reverb_legacy;
#endif
#if CARAVEL_UX_BUILD_FX_PLAY_STYLE && CARAVEL_STASIS_EXPAND && defined(CARAVEL_STASIS_SCOPE_V6) && CARAVEL_STASIS_SCOPE_V6
#include "ui_shared_region.h"
#include "ui_shared_texture.h"
typedef struct { uint8_t raw[4],source,active_grain; } uxl_texture_view_t;
static uxl_texture_view_t uxl_texture_frame;
typedef struct { uint8_t raw[3], source, quality, available; char effective[2][16]; } uxl_region_view_t;
static uxl_region_view_t uxl_region_frame;
/* SETUP (body 21): CAPT level, requested + active HISTORY tier, source state, hold lock */
typedef struct { uint8_t capt, req, act, source, locked; } uxl_setup_view_t;
static uxl_setup_view_t uxl_setup_frame;
#endif
static uxl_sends_view_t uxl_sends_frame;
static uxl_delay_view_t uxl_delay_frame;
static const uint8_t UXL_DELAY_IDS[4]={G_DTIME,G_DFDBK,G_DCOLOR,G_DMIX};
#endif
/* One body snapshot per frame: PLAY and BUILD split at different rows.
 * Never resample a changing modulation/send value between the two strips. */
static uxl_chorus_view_t uxl_chorus_frame;
static uint8_t uxl_chorus_frame_on;
#if CARAVEL_FX_ARCH_V2 && CARAVEL_STASIS2 && !FELUCCA_FM4 && FXA_SHM_PAGES && defined(CARAVEL_SHIMMER_OFF) && CARAVEL_SHIMMER_OFF
#define UXL_SPACE_PLAY_B 1
#ifndef CARAVEL_TRACK_RAILS
#define CARAVEL_TRACK_RAILS 0   /* B painters without the rails: only PLAY uses them */
#endif
/* The B painters (no numbers where a gauge shows the value, 56 px columns inside x8..231) are PLAY's; with the track
 * rails (CARAVEL_TRACK_RAILS) BUILD's FX pages use them too, so both modes draw the same body and the same lanes. */
#define UXL_B_STYLE 1
#define UXL_B_STYLE_FOR(p) 1
/* Additional B-only read model. Both canvas passes share these values. */
static uxl_chorus_view_t uxl_b_filter_route;
static uint8_t uxl_b_throw,uxl_b_dry_live;
#else
#define UXL_SPACE_PLAY_B 0
#endif
#if CARAVEL_STASIS2
static int uxl_sts_here(void)
{
#if UXL_SPACE_PLAY_B
    return uxl.play && song.g[G_RTYPE] == 3u && uxl.area == UXL_SPACE && uxl_group_now() == 0u &&
#if CARAVEL_UX_CAPTURE
           !uxl.cap_view && !uxl.loop &&
#endif
           !uxl.lvl && !uxl.pv && (!ui.ly || ui.ly == LAYER_FX) && !ui.layer && !ui.lock && uxl_free();
#else
    return 0;
#endif
}
#endif
static int uxl_chorus_page(const page_t *pg)
{
    const uxl_shared_t *d = uxl_shared_for_page(pg, 0);
    return d && d->id == UXL_SHARED_CHORUS;
}
static int uxl_chorus_play_body(void)
{
    /* Modal preview and CAPTURE still own the middle; LFO does not. */
    return uxl_effective_shared_id() == UXL_SHARED_CHORUS && !uxl.lvl &&
           !uxl.pv && !uxl.cap_view;
}
/* ENV body: the read model above, packed into the one body frame (no RAM of its own). */
#include "ui_shared_env.h"
#include "ui_env_dest.h"
_Static_assert(sizeof(uxl_env_snap_t)<=sizeof(uxl_chorus_view_t),"ENV snapshot lives in the body frame");
static void uxl_env_snapshot(uxl_env_snap_t *s,int play)
{
    uxl_env_view_t v;
    memset(s,0,sizeof *s);
    s->pending=255u;
    memset(s->live,255,sizeof s->live);
    if(!uxl_env_state(&v))return;
    for(uint32_t k=0;k<4u;k++){
        s->value[k]=(uint8_t)clamp(v.slot[k].value,0,127);
        s->live[k]=v.slot[k].live;
    }
    memcpy(s->quarter,&v.quarter,4);
    s->sync=v.sync;
    s->ownenv=v.ownenv;
    s->amp=v.amp;
    s->cells=v.cells;
    if(v.requested!=v.engine)s->pending=v.requested;
    s->track=v.track;
    s->hot=(uint8_t)(play?(uxl.hot_t?uxl.hot_k:255u):(ui.hot_t?ui.hot_col:255u));
    s->interact=(uint8_t)(!play&&uxl.inter);
    for(uint32_t k=0;k<4u;k++)
        if(s->interact?uxl_inter_in(k):v.slot[k].morph)s->marked|=(uint8_t)(1u<<k);
}
#if UXL_SPACE_PLAY_B
static void uxl_b_env(const uxl_env_snap_t *s,const char *const formatted[4],uint32_t attack,uint32_t decay,uint32_t release,uint32_t sustain);
#endif
static void uxl_env_body(const uxl_env_snap_t *s)
{
    static const uint8_t ID[4]={P_ATK,P_DEC,P_SUS,P_REL};
    uxl_env_view_t v;
    char text[4][16];
    const char *label[4], *formatted[4], *unit;
    uint8_t named=fmt_named;
    memset(&v,0,sizeof v);
    v.sync=s->sync;
    memcpy(&v.quarter,s->quarter,4);
    for(uint32_t k=0;k<4u;k++){
        /* the descriptor in force in the captured state (track_desc's rule) */
        const param_desc_t *d=(s->sync&&k!=2u)?&ESYNC_DESC[k==3u?2u:k]:&TP[ID[k]];
        v.slot[k].value=s->value[k];
        param_format(d,s->value[k],text[k],&unit);
        if(unit&&*unit){
            str_cpy(text[k]+str_len(text[k])," ",sizeof text[k]-str_len(text[k]));
            str_cpy(text[k]+str_len(text[k]),unit,sizeof text[k]-str_len(text[k]));
        }
        label[k]=d->label;
        formatted[k]=text[k];
    }
    fmt_named=named;
    uxl_env_coeff(&v);
#if UXL_SPACE_PLAY_B
    if(UXL_B_STYLE){uxl_b_env(s,formatted,v.attack,v.decay,v.release,v.sustain);return;}
#endif
    uxl_env_paint(s,label,formatted,v.attack,v.decay,v.release,v.sustain);
}
/* LFO LIVE pilot (#48): PLAY MOVE group 0 only. There is no BUILD page with
 * these bindings; BUILD's LFO and LFO SYNC pages are the source with their own
 * parameters (body 12 / 13), LFO DEST is another function. The slots are
 * the group the knobs write; source and clock fields are read in the same
 * short snapshot. */
#include "ui_shared_lfo.h"
#include "ui_shared_filter.h"
#include "ui_shared_insert.h"
#if UXL_SPACE_PLAY_B
static void uxl_b_insert(const uxl_insert_snap_t *v,uint32_t second,const char *const label[4],const char *const value[4]);
#endif
_Static_assert(sizeof(uxl_insert_snap_t)<=sizeof(uxl_chorus_view_t),"INSERT snapshot lives in the body frame");
static void uxl_insert_snapshot(uxl_insert_snap_t *v,uint32_t second)
{
    memset(v,0,sizeof *v);
    uint32_t irq=perf_irq_save();
    const track_t *t=TSEL;
    v->track=(uint8_t)song.sel;
    v->type=(uint8_t)clamp(t->p[P_ITYPE],0,IT_N-1);
    v->mix=(uint8_t)clamp(t->p[P_IMIX],0,127);
    v->ia=(uint8_t)clamp(t->p[P_IA],0,127);
    v->ib=(uint8_t)clamp(t->p[P_IB],0,127);
    v->ic=(uint8_t)clamp(t->p[P_IC],0,127);
    v->filt=(int8_t)clamp(t->p[P_FILT],-64,63);
    v->hold=(uint8_t)!!menu_get(MI_FXHOLD);
    perf_irq_restore(irq);
    v->hot=(uint8_t)(ui.hot_t?ui.hot_col:255u);
    v->interact=(uint8_t)!!uxl.inter;
    for(uint32_t k=0;k<(second?4u:2u);k++){
        hp_ref_t ref;
        if(!uxl_inter_ref(k,&ref))continue;
        v->eligible|=(uint8_t)(1u<<k);
        if(v->interact?uxl_inter_in(k):uxl_morph_has(ref))v->marked|=(uint8_t)(1u<<k);
    }
}
static void uxl_insert_body(const uxl_insert_snap_t *v,uint32_t second)
{
    const int32_t raw[4]={second?v->ia:v->type,second?v->ib:v->mix,v->ic,v->filt};
    const char *label[4]={0},*value[4]={0},*unit;
    char formatted[4][24];
    uint8_t named=fmt_named;
    for(uint32_t k=0;k<(second?4u:3u);k++){
        if(!second&&k==2u){label[k]="FX HOLD";value[k]=v->hold?"ON":"OFF";continue;}
        const param_desc_t *d=second?(k<3u?ins_desc(v->type,k):&TP[P_FILT]):&TP[k?P_IMIX:P_ITYPE];
        label[k]=!second&&!k?"TYPE":second&&k==3u?"FILTER":d->label;
        param_format(d,raw[k],formatted[k],&unit);
        if(unit&&*unit){
            str_cpy(formatted[k]+str_len(formatted[k])," ",sizeof formatted[k]-str_len(formatted[k]));
            str_cpy(formatted[k]+str_len(formatted[k]),unit,sizeof formatted[k]-str_len(formatted[k]));
        }
        value[k]=formatted[k];
    }
    fmt_named=named;
#if UXL_SPACE_PLAY_B
    uxl_b_insert(v,second,label,value);
#else
    uxl_insert_paint(v,second,label,value);
#endif
}
_Static_assert(sizeof(uxl_filter_view_t)<=sizeof(uxl_chorus_view_t),"FILTER snapshot lives in the body frame");
static void uxl_filter_snapshot(uxl_filter_view_t *v)
{
    memset(v,0,sizeof *v);
    uint32_t irq=perf_irq_save();
    v->filt=(int8_t)tf_eff(TSEL);
    v->crush=(uint8_t)clamp(perf_k[1],0,100);
    v->throw_amt=(uint8_t)clamp(perf_k[2],0,100);
    v->depth=(uint8_t)clamp(perf_k[3],0,100);
    v->harm=(uint8_t)perf_harm_on();
    v->depth_key=(uint8_t)(perf_pick(perf_act)!=PF_N || (perf_act&PF_MOD)!=0);
    v->rev_throw=!!(pf.rw||pf.rw1);v->echo_throw=!!(pf.ew||pf.ew1);
#if CARAVEL_FX_ARCH_V2
    v->delay_parked=(uint8_t)(fx_mode_of(song.g[G_RTYPE])!=FX_DELAY);
#endif
    perf_irq_restore(irq);
    v->hot=(uint8_t)(uxl.hot_t?uxl.hot_k:255u);
}
#include "ui_shared_mod.h"
_Static_assert(sizeof(uxl_mod_snap_t)<=sizeof(uxl_chorus_view_t),"MOD snapshot lives in the body frame");
/* Use the active mode's actual owner/slot binding, never the retained
 * BUILD page while PLAY is showing a different shared MOVE page. */
static uint8_t uxl_move_marks(int play,uint8_t *eligible)
{
    uxl_tg_t tg[4];
    uint32_t n=play?uxl_group(UXL_MOVE,uxl_group_now(),tg):0u;
    uint8_t marks=0;
    *eligible=0;
    for(uint32_t k=0;k<4u;k++){
        hp_ref_t r;
        if(play){
            if(k>=n||!tg[k].kind)continue;
            r=uxl_ref(&tg[k]);
            const param_desc_t *d=hp_desc(r);
            if(!d||d->min==d->max)continue;
        }else if(!uxl_inter_ref(k,&r))continue;
        *eligible|=(uint8_t)(1u<<k);
        if((!play&&uxl.inter)?uxl_inter_in(k):uxl_morph_has(r))marks|=(uint8_t)(1u<<k);
    }
    return marks;
}
static void uxl_mod_snapshot(uxl_mod_snap_t *v,int play)
{
    memset(v,0,sizeof *v);
    uint32_t irq=perf_irq_save();
    const track_t *t=TSEL;
    v->track=(uint8_t)song.sel;
    v->slot=(uint8_t)clamp(mod_ui_slot,0,NMSLOT-1u);
    uint32_t pair_context=UXL_MOD_PAIR_DISABLED,stasis_mode=0u;
#if FELUCCA_PAIR_MORPH
    /* Same member and enable predicates as pair_mix_begin. */
    if(ep.on)
        pair_context=(song.sel==ep.a||song.sel==ep.b)?UXL_MOD_PAIR_MEMBER:UXL_MOD_PAIR_OTHER;
#endif
#if CARAVEL_REVERB_MINIMAL
    /* The next audio block uses this configured mode in fx_buses.
     * Do not claim instantaneous DSP activity or a measured modulation. */
#if CARAVEL_FX_ARCH_V2
    stasis_mode=fx_mode_of(song.g[G_RTYPE])==FX_STASIS;
#else
    stasis_mode=song.g[G_RTYPE]==3;
#endif
#endif
    for(uint32_t k=0;k<NMSLOT;k++){
        const int16_t *p=&t->p[P_M1SRC+3u*k];
        uint32_t dst=(uint32_t)p[1];
        uint8_t available=uxl_mod_availability((uint32_t)p[0],dst,
                                               t->eng_req,t->engine,t->p[P_E0],
                                               pair_context,stasis_mode);
        int32_t span=0;
        if(MD_ENGINE(dst)&&t->eng_req==t->engine){
            /* Same descriptor and topology span as mod_begin, not the
             * requested engine's mode-dependent display descriptor. */
            const param_desc_t *d=&ENGINES[eng_idx(t->engine)]->edit[dst-MD_E1];
            d=drone_topo_span(t->engine==ENGI_DRONE&&dst==MD_E1+3u,d);
            span=d->max-d->min;
        }
        available=uxl_mod_engine_availability(available,dst,t->eng_req,t->engine,span);
        if(uxl_mod_route_state((uint32_t)p[0],(uint32_t)p[1],p[2])==UXL_MOD_READY){
            v->mask|=(uint8_t)(1u<<k);
            if(available!=UXL_MOD_AVAILABLE)v->blocked|=(uint8_t)(1u<<k);
            if(uxl_mod_dormant(available))v->dormant|=(uint8_t)(1u<<k);
        }
        if(k!=v->slot){
            uxl_mod_other_set(v,k,uxl_mod_route_bits((uint32_t)p[0],dst,p[2]));
            continue;
        }
        v->availability=available;
        v->src=(uint8_t)((uint32_t)p[0]<MS_N?p[0]:0);
        v->dst=(uint8_t)((uint32_t)p[1]<MD_N?p[1]:0);
        v->amt=(int8_t)clamp(p[2],-64,63);
        v->bipolar=(uint8_t)!!MS_BIPOLAR(mod_kind(t,v->src));
    }
    perf_irq_restore(irq);
    str_cpy(v->dst_name,mod_dst_name(t,v->dst),sizeof v->dst_name);
    v->hot=(uint8_t)(play?(uxl.hot_t?uxl.hot_k:255u):(ui.hot_t?ui.hot_col:255u));
    v->interact=(uint8_t)(!play&&uxl.inter);
    uint8_t eligible;
    v->marked=uxl_move_marks(play,&eligible);
    v->eligible=eligible;
}
#if UXL_SPACE_PLAY_B
static void uxl_b_mod(const uxl_mod_snap_t *v,const char *amount);
static void uxl_b_lfo(const uxl_lfo_snap_t *v,unsigned kind,unsigned page,const char *const formatted[4]);
#endif
static void uxl_mod_body(const uxl_mod_snap_t *v)
{
    char amount[16];const char *unit;
    uint8_t named=fmt_named;
    param_format(&TP[P_M1AMT],v->amt,amount,&unit);
    if(unit&&*unit)str_cpy(amount+str_len(amount),unit,sizeof amount-str_len(amount));
    fmt_named=named;
#if UXL_SPACE_PLAY_B
    if(UXL_B_STYLE){uxl_b_mod(v,amount);return;}
#endif
    uxl_mod_paint(v,amount);
}
#include "ui_shared_strip.h"
_Static_assert(sizeof(uxl_lfo_snap_t)<=sizeof(uxl_chorus_view_t),"LFO snapshot lives in the body frame");
/* source and matrix fields; the caller holds the lock */
static void uxl_lfo_source(uxl_lfo_snap_t *s,const track_t *t)
{
    s->track=(uint8_t)song.sel;
    s->wave_pol=(uint8_t)((uint32_t)clamp(t->p[P_LWAVE],0,4)|(t->p[P_LPOL]?16u:0u)|(t->p[P_LTRIG]?32u:0u));
    s->sync=(uint8_t)((uint32_t)t->p[P_LSYNC]%NELEM(LSYNC_DIV));
    s->phase=(uint8_t)clamp(t->p[P_LPHASE],0,127);
    s->fade=(uint8_t)clamp(t->p[P_LFADE],0,127);
    s->shp=(int8_t)clamp(t->p[P_LD_SHP],-64,63);
    s->flags|=uxl_lfo_shape_flags(t->eng_req,t->engine);
    for(uint32_t k=0;k<NMSLOT;k++){
        int32_t src=t->p[P_M1SRC+3u*k], dst=t->p[P_M1DST+3u*k];
        if(!src||!dst||!t->p[P_M1AMT+3u*k])continue;
        if(dst==MD_RATE)s->flags|=UXL_LFO_MX_RATE;
        if(dst==MD_DEPTH)s->flags|=UXL_LFO_MX_DEPTH;
        if(src==MS_LFO)s->flags|=UXL_LFO_MX_ROUTE;
    }
}
static void uxl_lfo_timing(uxl_lfo_snap_t *s)
{
    /* the cycle in force: voice.c's note value with SYNC, else the DSP's own
     * phase step (LFO_HZ_X100 is too coarse for the slow end); 32-bit divides */
    uint32_t samples=s->sync?div_samples(LSYNC_DIV[s->sync]):(0xFFFFFFFFu/LFO_INC[s->rate])*CTL;
    uint32_t cs=(samples+FS/200u)/(FS/100u);
    if(cs>65535u)cs=65535u;
    s->cycle[0]=(uint8_t)cs;
    s->cycle[1]=(uint8_t)(cs>>8);
    /* the plot's cycle count follows the same cycle (SYNC: the note value) */
    uint32_t span=uxl_lfo_span_of(s->sync?0xFFFFFFFFu/(samples/CTL?samples/CTL:1u):LFO_INC[s->rate]);
    s->span[0]=(uint8_t)span;
    s->span[1]=(uint8_t)(span>>8);
}
static void uxl_lfo_snapshot(uxl_lfo_snap_t *s)
{
    uxl_tg_t tg[4];
    uxl_slot_t slot[4];
    uint32_t n=uxl_group(UXL_MOVE,0u,tg);
    memset(s,0,sizeof *s);
    memset(s->live,255,sizeof s->live);
    uint32_t irq=perf_irq_save();
    const track_t *t=TSEL;
    for(uint32_t k=0;k<4u;k++)uxl_slot_capture(tg,n,k,&slot[k]);
    uxl_lfo_source(s,t);
    perf_irq_restore(irq);
    uxl_slot_finish(slot);
    s->rate=(uint8_t)clamp(slot[0].value,0,127);
    s->pit=(int8_t)clamp(slot[1].value,-64,63);
    s->flt=(int8_t)clamp(slot[2].value,-64,63);
    s->amp=(uint8_t)clamp(slot[3].value,0,127);
    for(uint32_t k=0;k<4u;k++){
        s->live[k]=slot[k].live;
        if(slot[k].morph)s->marked|=(uint8_t)(1u<<k);
    }
    uxl_lfo_timing(s);
    s->hot=(uint8_t)(uxl.hot_t?uxl.hot_k:255u);
}
static void uxl_lfo_body(const uxl_lfo_snap_t *s)
{
    static const uint8_t ID[4]={P_LRATE,P_LD_PIT,P_LD_FLT,P_LD_AMP};
    const int32_t value[4]={s->rate,s->pit,s->flt,s->amp};
    char text[4][16], shp[24];
    const char *label[4], *formatted[4], *unit;
    uint8_t named=fmt_named;
    for(uint32_t k=0;k<4u;k++){
        const param_desc_t *d=&TP[ID[k]];
        param_format(d,value[k],text[k],&unit);
        if(unit&&*unit)str_cpy(text[k]+str_len(text[k]),unit,sizeof text[k]-str_len(text[k]));
        label[k]=d->label;
        formatted[k]=text[k];
    }
    param_format(&TP[P_LD_SHP],s->shp,shp,&unit);
    if(unit&&*unit)str_cpy(shp+str_len(shp),unit,sizeof shp-str_len(shp));
    fmt_named=named;
#if UXL_SPACE_PLAY_B
    if(UXL_B_STYLE){uxl_b_lfo(s,0u,0u,formatted);return;}
#endif
    uxl_lfo_paint(s,label,formatted,N_LWAVE[uxl_lfo_wave_of(s)],shp);
}
/* DEST BUILD and PLAY share real direct LFO1 targets, not LIVE's map. */
static void uxl_lfo_dest_snapshot(uxl_lfo_snap_t *s,int play)
{
    uxl_tg_t tg[4];
    uxl_slot_t slot[4];
    uint32_t n=0;
    if(play)n=uxl_group(UXL_MOVE,uxl_group_now(),tg);
    memset(s,0,sizeof *s);
    memset(s->live,255,sizeof s->live);
    uint32_t irq=perf_irq_save();
    const track_t *t=TSEL;
    uxl_lfo_source(s,t);
    s->rate=(uint8_t)clamp(t->p[P_LRATE],0,127);
    if(play){
        for(uint32_t k=0;k<4u;k++)uxl_slot_capture(tg,n,k,&slot[k]);
        s->pit=(int8_t)clamp(slot[0].value,-64,63);
        s->flt=(int8_t)clamp(slot[1].value,-64,63);
        s->shp=(int8_t)clamp(slot[2].value,-64,63);
        s->amp=(uint8_t)clamp(slot[3].value,0,127);
        for(uint32_t k=0;k<4u;k++)s->live[k]=slot[k].live;
    }else{
        s->pit=(int8_t)clamp(t->p[P_LD_PIT],-64,63);
        s->flt=(int8_t)clamp(t->p[P_LD_FLT],-64,63);
        s->shp=(int8_t)clamp(t->p[P_LD_SHP],-64,63);
        s->amp=(uint8_t)clamp(t->p[P_LD_AMP],0,127);
    }
    perf_irq_restore(irq);
    uxl_lfo_timing(s);
    s->hot=(uint8_t)(play?(uxl.hot_t?uxl.hot_k:255u):(ui.hot_t?ui.hot_col:255u));
    if(play){
        uxl_slot_finish(slot);
        for(uint32_t k=0;k<4u;k++)if(slot[k].morph)s->marked|=(uint8_t)(1u<<k);
    }else{
        if(uxl.inter)s->flags|=UXL_LFO_INTERACT;
        for(uint32_t k=0;k<4u;k++){
            hp_ref_t ref;
            if(!uxl_inter_ref(k,&ref))continue;
            if(uxl.inter?uxl_inter_in(k):uxl_morph_has(ref))s->marked|=(uint8_t)(1u<<k);
        }
    }
}
static void uxl_lfo_dest_body(const uxl_lfo_snap_t *s)
{
    static const uint8_t ID[4]={P_LD_PIT,P_LD_FLT,P_LD_SHP,P_LD_AMP};
    const int32_t value[4]={s->pit,s->flt,s->shp,s->amp};
    char text[4][16];
    const char *label[4],*formatted[4],*unit;
    uint8_t named=fmt_named;
    for(uint32_t k=0;k<4u;k++){
        const param_desc_t *d=&TP[ID[k]];
        param_format(d,value[k],text[k],&unit);
        if(unit&&*unit)str_cpy(text[k]+str_len(text[k]),unit,sizeof text[k]-str_len(text[k]));
        label[k]=d->label;formatted[k]=text[k];
    }
    fmt_named=named;
#if UXL_SPACE_PLAY_B
    if(UXL_B_STYLE){uxl_b_lfo(s,1u,0u,formatted);return;}
#endif
    uxl_lfo_dest_paint(s,label,formatted,N_LWAVE[uxl_lfo_wave_of(s)]);
}
/* BUILD LFO / LFO SYNC: the page's own parameters, plain values. */
static void uxl_lfo_build_snapshot(uxl_lfo_snap_t *s,int play)
{
    memset(s,0,sizeof *s);
    memset(s->live,255,sizeof s->live);
    uint32_t irq=perf_irq_save();
    const track_t *t=TSEL;
    uxl_lfo_source(s,t);
    s->rate=(uint8_t)clamp(t->p[P_LRATE],0,127);
    perf_irq_restore(irq);
    uxl_lfo_timing(s);
    s->hot=(uint8_t)(play?(uxl.hot_t?uxl.hot_k:255u):(ui.hot_t?ui.hot_col:255u));
    if(!play&&uxl.inter)s->flags|=UXL_LFO_INTERACT;
    uint8_t eligible;
    s->marked=uxl_move_marks(play,&eligible);
}
/* LFO2 has separate track storage and no LFO1 direct destinations.
 * Reuse the source geometry and fixed-size frame, not LFO1's state. */
static void uxl_lfo2_build_snapshot(uxl_lfo_snap_t *s,int play)
{
    memset(s,0,sizeof *s);
    memset(s->live,255,sizeof s->live);
    uint32_t irq=perf_irq_save();
    s->track=(uint8_t)song.sel;
    const uint8_t *p=lfo2_config[s->track].p;
    s->rate=(uint8_t)clamp(p[L2_RATE],0,127);
    s->wave_pol=(uint8_t)((uint32_t)clamp(p[L2_WAVE],0,4)|(p[L2_POL]?16u:0u)|(p[L2_TRIG]?32u:0u));
    s->sync=(uint8_t)((uint32_t)p[L2_SYNC]%NELEM(LSYNC_DIV));
    s->phase=(uint8_t)clamp(p[L2_PHASE],0,127);
    s->fade=(uint8_t)clamp(p[L2_FADE],0,127);
    perf_irq_restore(irq);
    uxl_lfo_timing(s);
    /* The configured cycle uses the same division, but LFO2's actual
     * phase increment rounds differently from the LFO1 preview. */
    if(s->sync){
        uint32_t span=uxl_lfo_span_of(lfo2_sync_inc(s->sync));
        s->span[0]=(uint8_t)span;
        s->span[1]=(uint8_t)(span>>8);
    }
    s->hot=(uint8_t)(play?(uxl.hot_t?uxl.hot_k:255u):(ui.hot_t?ui.hot_col:255u));
    s->flags=UXL_LFO_SECOND;
    if(!play&&uxl.inter)s->flags|=UXL_LFO_INTERACT;
    uint8_t eligible;
    s->marked=uxl_move_marks(play,&eligible);
}
static __attribute__((noinline)) void uxl_lfo_build_body(const uxl_lfo_snap_t *s,uint32_t page)
{
    static const uint8_t ID[2][4]={{P_LRATE,P_LWAVE,P_LPHASE,P_LFADE},{P_LSYNC,P_LTRIG,P_LPOL,P_LPOL}};
    const int32_t value[2][4]={{s->rate,(int32_t)uxl_lfo_wave_of(s),s->phase,s->fade},
                               {s->sync,!!(s->wave_pol&32u),(int32_t)uxl_lfo_uni(s),0}};
    char text[4][16];
    const char *label[4], *formatted[4], *unit;
    uint8_t named=fmt_named;
    for(uint32_t k=0;k<4u;k++){
        const param_desc_t *d=&TP[ID[page][k]];
        param_format(d,value[page][k],text[k],&unit);
        if(unit&&*unit)str_cpy(text[k]+str_len(text[k]),unit,sizeof text[k]-str_len(text[k]));
        label[k]=d->label;
        formatted[k]=text[k];
    }
    fmt_named=named;
#if UXL_SPACE_PLAY_B
    if(UXL_B_STYLE){uxl_b_lfo(s,page?3u:2u,page,formatted);return;}
#endif
    uxl_lfo_build_paint(s,page,label,formatted,N_LWAVE[uxl_lfo_wave_of(s)]);
}
static void uxl_lfo2_build_body(const uxl_lfo_snap_t *s,uint32_t page)
{
    const int32_t value[2][4]={{s->rate,(int32_t)uxl_lfo_wave_of(s),s->phase,s->fade},
                               {s->sync,!!(s->wave_pol&32u),(int32_t)uxl_lfo_uni(s),0}};
    char text[4][16];
    const char *label[4]={0}, *formatted[4]={0}, *unit;
    uint8_t named=fmt_named;
    for(uint32_t k=0;k<(page?3u:4u);k++){
        const param_desc_t *d=lfo2_desc(lfo2_page_target(page?GR_LFO2SYNC:GR_LFO2,k));
        if(!d){fmt_named=named;return;}
        param_format(d,value[page][k],text[k],&unit);
        if(unit&&*unit)str_cpy(text[k]+str_len(text[k]),unit,sizeof text[k]-str_len(text[k]));
        label[k]=d->label;
        formatted[k]=text[k];
    }
    fmt_named=named;
#if UXL_SPACE_PLAY_B
    if(UXL_B_STYLE){uxl_b_lfo(s,page?3u:2u,page,formatted);return;}
#endif
    uxl_lfo_build_paint(s,page,label,formatted,N_LWAVE[uxl_lfo_wave_of(s)]);
}
/* The page strip's names (PLAY): the current page in full, neighbours short
 * where the full name is long. */
static const char *uxl_strip_play_name(uint32_t area,uint32_t g,int full)
{
#if UXL_BUILD_PAGE_SETS
    if (g >= UXL_EXTRA_BASE) return uxl_extra_name(g);
#endif
    const uxl_shared_t *d=uxl_shared_for_group(area,g);
    if(d){
#if CARAVEL_FX_ARCH_V2
        if(d->id==UXL_SHARED_DELAY)return "DELAY";
#if FXA_SHM_PAGES
        if(d->id==UXL_SHARED_SHIMMER)return full?"SHIMMER":"SHIM";
        if(d->id==UXL_SHARED_SHM_ROUTE)return full?"SHM ROUTE":"ROUTE";
        if(d->id==UXL_SHARED_HALL)return "REVERB";
#endif
#endif
        if(d->id==UXL_SHARED_CHORUS)return "CHORUS";
        if(d->id==UXL_SHARED_LFO_DEST)return full?"LFO DEST":"DEST";
        if(d->id==UXL_LFO_SOURCE_ID)return full?"LFO SOURCE":"SRC";
        if(d->id==UXL_LFO_SYNC_ID)return full?"LFO SYNC":"SYNC";
        if(d->id==UXL_LFO2_SOURCE_ID)return "LFO2";
        if(d->id==UXL_LFO2_SYNC_ID)return full?"LFO2 SYNC":"SYNC2";
        if(d->id==UXL_MOD_ID)return "MOD";
        if(d->id==UXL_SPRINGS_ID)return "SPRINGS";
        if(d->id==UXL_SHARED_ENV)return "ENV";
    }
    if(area==UXL_SPACE){
        if(g==4u){
#if FXA_SHM_PAGES
            return full?"FX MODE":"MODE";
#else
            return "TANK";
#endif
        }
        return UXL_AREA[area].g[g<UXL_AREA[area].ng?g:0u].name;
    }
    if(area==UXL_MOVE){
        if(!g)return full?"LFO LIVE":"LFO";
        return g<UXL_AREA[area].ng?UXL_AREA[area].g[g].name:"?";
    }
    if(area==UXL_SHAPE)return g?(full?"MACRO 1-4":"MAC 1-4"):"ENV";   /* (guess test 2026-12-18: says what the four knobs are) */
    return UXL_AREA[area].g[g<UXL_AREA[area].ng?g:0u].name;
}
/* PLAY's compact pages have the strip unless the area has one page or the held
 * LFO's actions take the row; the header then keeps the name and the count. */
static int uxl_strip_play_has_current(void)
{
    uint8_t order[UXL_VIEW_CAP];
    uint32_t n=uxl_view_order(uxl.area,order), now=uxl_group_now();
    for(uint32_t i=0;n>=1u&&i<n;i++)if(order[i]==now)return 1;   /* (one page too: the strip then carries the set chip and names it) */
    return 0;
}
static int uxl_strip_play_shown(void)
{
    return uxl_strip_play_has_current() && !uxl_lfo_down();
}
static __attribute__((noinline)) void uxl_strip_play(int32_t y)
{
    const char *name[UXL_STRIP_NAMES];
    uint8_t order[UXL_VIEW_CAP];                            /* one projection for the whole row (#44) */
    uint32_t n=uxl_view_order(uxl.area,order), now=uxl_group_now(), at=0;
    while(at<n&&order[at]!=now)at++;
    if(at>=n)return;
    for(int32_t i=0;i<UXL_STRIP_NAMES;i++){
        int32_t p=(int32_t)at+i-UXL_STRIP_AT;
        name[i]=p>=0&&p<(int32_t)n?uxl_strip_play_name(uxl.area,order[p],i==UXL_STRIP_AT):"";
    }
    uxl_strip_paint(y,name,n,at);
}
/* 1 = CHORUS, 2 = SENDS, 3 = DELAY, 4 = REGION, 5 = TEXTURE, 6 = SHIMMER, 7 = SHIMMER ROUTE, 8 = REVERB, 10 = ENV, 11 = LFO LIVE (PLAY only), 12 / 13 = BUILD LFO / LFO SYNC, 14 / 15 = BUILD LFO2 / LFO2 SYNC, 16 = LFO DEST (BUILD and PLAY), 18 = BUILD MOD. The shell remains common. */
static uint8_t uxl_compact_page(const page_t *pg)
{
#if CARAVEL_FX_ARCH_V2 && CARAVEL_STASIS2 && !FELUCCA_FM4
    if(pg && pg->graph==GR_FX)return 2u;
#if CARAVEL_UX_BUILD_FX_PLAY_STYLE && CARAVEL_STASIS_EXPAND && defined(CARAVEL_STASIS_SCOPE_V6) && CARAVEL_STASIS_SCOPE_V6
    if(song.g[G_RTYPE]==FX_STASIS && stasis_build_kind(pg)==SB_REGION)return 4u;
    if(song.g[G_RTYPE]==FX_STASIS && stasis_build_kind(pg)==SB_TEXTURE)return 5u;
    if(song.g[G_RTYPE]==FX_STASIS && stasis_build_kind(pg)==SB_SETUP)return 21u;
#endif
    const uxl_shared_t *d=uxl_shared_for_page(pg,0);
    if(d&&d->id==UXL_SHARED_DELAY)return 3u;
#if FXA_SHM_PAGES
    if(d&&d->id==UXL_SHARED_SHIMMER)return 6u;
    if(d&&d->id==UXL_SHARED_SHM_ROUTE)return 7u;
    if(d&&d->id==UXL_SHARED_HALL)return 8u;
    if(fx_arch_ui_page(pg)==4u)return 9u;
#endif
#endif
    {
        const uxl_shared_t *e=uxl_shared_for_page(pg,0);
        if(e&&e->id==UXL_SHARED_ENV)return 10u;
        if(e&&e->id==UXL_SHARED_LFO_DEST)return 16u;
    }
    if(pg&&pg->graph==GR_INS){
        if(pg->id[0]==P_ITYPE)return 19u;
        if(pg->id[0]==P_IA)return 20u;
    }
    if(pg&&pg->graph==GR_MOD)return 18u;
    if(pg&&pg->graph==GR_LFO)return 12u;
    if(pg&&pg->graph==GR_LFOSYNC)return 13u;
    if(pg&&pg->graph==GR_LFO2)return 14u;
    if(pg&&pg->graph==GR_LFO2SYNC)return 15u;
    return (uint8_t)uxl_chorus_page(pg);
}
static uint8_t uxl_compact_play_body(void)
{
    /* Existing PLAY-only FILTER; ID 16 belongs to MOVE DEST. */
    if(!uxl.lvl&&!uxl.pv&&!uxl.cap_view&&uxl.area==UXL_SPACE&&uxl_group_now()==1u)return 17u;
#if CARAVEL_FX_ARCH_V2 && CARAVEL_STASIS2 && !FELUCCA_FM4
    if(!uxl.lvl&&!uxl.pv&&!uxl.cap_view){
        if(uxl.area==UXL_SPACE&&uxl_group_now()==0u)return 2u;
#if CARAVEL_UX_BUILD_FX_PLAY_STYLE && CARAVEL_STASIS_EXPAND && defined(CARAVEL_STASIS_SCOPE_V6) && CARAVEL_STASIS_SCOPE_V6
        if(uxl.area==UXL_SPACE&&uxl_group_now()==3u&&song.g[G_RTYPE]==FX_STASIS)return 4u;
        if(uxl.area==UXL_SPACE&&uxl_group_now()==2u&&song.g[G_RTYPE]==FX_STASIS)return 5u;
#endif
        if(uxl_effective_shared_id()==UXL_SHARED_DELAY)return 3u;
#if FXA_SHM_PAGES
        if(uxl_effective_shared_id()==UXL_SHARED_SHIMMER)return 6u;
        if(uxl_effective_shared_id()==UXL_SHARED_SHM_ROUTE)return 7u;
        if(uxl_effective_shared_id()==UXL_SHARED_HALL)return 8u;
        if(uxl.area==UXL_SPACE&&uxl_group_now()==4u)return 9u;
#endif
    }
#endif
    if(!uxl.lvl&&!uxl.pv&&!uxl.cap_view&&uxl_effective_shared_id()==UXL_SHARED_ENV)return 10u;
    if(!uxl.lvl&&!uxl.pv&&!uxl.cap_view&&uxl_effective_shared_id()==UXL_SHARED_LFO_DEST)return 16u;
    if(!uxl.lvl&&!uxl.pv&&!uxl.cap_view){
        uint8_t body=uxl_move_shared_body(uxl_effective_shared_id());
        if(body)return body;
    }
    if(!uxl.lvl&&!uxl.pv&&!uxl.cap_view&&uxl.area==UXL_MOVE&&uxl_group_now()==0u)return 11u;
    return (uint8_t)uxl_chorus_play_body();
}
static const char *uxl_compact_name(uint8_t body){return body==21u?"SETUP":body==19u?"INSERT":body==20u?"INSERT 2":body==18u?"MOD":body==17u?"FILTER":body==16u?"LFO DEST":body==15u?"LFO2 SYNC":body==14u?"LFO2":body==13u?"LFO SYNC":body==12u?"LFO":body==11u?"LFO LIVE":body==10u?"ENV":body==9u?"FX MODE":body==8u?"REVERB":body==7u?"SHM ROUTE":body==6u?"SHIMMER":body==5u?"TEXTURE":body==4u?"REGION":body==3u?"DELAY":body==2u?"SENDS":"CHORUS";}
static uxl_chorus_view_t uxl_chorus_state(int play)
{
    uxl_chorus_view_t v = {0};
    const int chorus=uxl_chorus_frame_on==1u;
    uxl_tg_t tg[4];
    uxl_slot_t slot[2];
    uint32_t k, n=0;
#if CARAVEL_FX_ARCH_V2 && CARAVEL_STASIS2 && !FELUCCA_FM4 && CARAVEL_UX_BUILD_FX_PLAY_STYLE && CARAVEL_STASIS_EXPAND && defined(CARAVEL_STASIS_SCOPE_V6) && CARAVEL_STASIS_SCOPE_V6
    uint32_t region_frames[2]={0,0}; /* raw samples are not redraw hash inputs */
#endif
    if(chorus) n=uxl_group(UXL_SPACE,uxl_shared_group_for_id(UXL_SPACE,UXL_SHARED_CHORUS),tg);
    uint32_t irq=perf_irq_save();
    if(chorus) {
        /* Both real global slots and the selected-track route are captured
         * under the same lock. The group is the same one the knobs use. */
        for(k=0;k<2u;k++) uxl_slot_capture(tg,n,k,&slot[k]);
        v.rate=(uint8_t)clamp(slot[0].value,0,127);
        v.depth=(uint8_t)clamp(slot[1].value,0,127);
    } else {
        /* Other compact FX bodies have not been ported by this pilot. */
        v.rate=(uint8_t)clamp(song.g[G_CRATE],0,127);
        v.depth=(uint8_t)clamp(song.g[G_CDEPTH],0,127);
    }
#if UXL_SPACE_PLAY_B
    if(UXL_B_STYLE_FOR(play)) {
        uxl_b_throw=(uint8_t)clamp(perf_k[2],0,100);
        uxl_b_dry_live=255u;
#if CARAVEL_ELASTIC_P1
        if(uxl_chorus_frame_on==9u && hp_el1.on && hp_el_free_track[song.sel]) {
            int sl=uxl_el_slot_of(song.sel,P_DRY);
            if(sl>=0)uxl_b_dry_live=(uint8_t)clamp(hp_elastic_p13_row_value(song.sel,(uint32_t)sl),0,127);
        }
#endif
    }
#endif
    v.send = (uint8_t)clamp(TSEL->p[P_CHOR], 0, 127);
    v.track = (uint8_t)song.sel;
    v.gate = !!((pf.mute & (1u << song.sel)) && pf.mg[song.sel] <= 0);
#if UXL_SPACE_PLAY_B
    if(UXL_B_STYLE_FOR(play) && TSEL->p[P_MUTE])v.gate=1;
#endif
    v.dry=127;
    v.rev=(uint8_t)clamp(TSEL->p[P_REV],0,127);
    v.aux=(uint8_t)clamp(TSEL->p[P_DLY],0,127);
    v.dly_mix=(uint8_t)clamp(song.g[G_DMIX],0,127);
#if CARAVEL_STASIS2 && !FELUCCA_FM4
    {   int32_t wv,mv;
        wd_view(TSEL,&wv,&mv);
        v.wet=(uint8_t)clamp(wv,0,127);v.wmix=(uint8_t)clamp(mv,0,127);
    }
#endif
#if CARAVEL_FX_ARCH_V2
    v.arch_v2=1;
    v.rev_type=(uint8_t)fx_mode_of(song.g[G_RTYPE]);
    v.hall=(uint8_t)fx_arch_get(FXA_REV_RETURN,song.sel);
    if(v.rev_type==FX_SHIMMER) {
        v.aux=(uint8_t)fx_arch_get(FXA_SEND,song.sel);
        v.shm_bus=(uint8_t)fx_arch_get(FXA_BUS,song.sel);
        v.feed=(uint8_t)fx_arch_get(FXA_FEED,song.sel);
    }
#else
    v.rev_type=(uint8_t)clamp(song.g[G_RTYPE],0,3);
#endif
#if CARAVEL_REVERB_MINIMAL
    if(v.rev_type<2u)v.rev_type=2;
#endif
    if(v.rev_type==3u)v.stasis=2; /* legacy STASIS has no independent grain send */
#if CARAVEL_STASIS2 && !FELUCCA_FM4
    v.dry=(uint8_t)clamp(TSEL->p[P_DRY],0,127);
    if(v.rev_type==3u) {
        int grains=st.gr_ready!=0;
#if CARAVEL_STASIS_EXPAND
        grains|=st.grain_xfade!=0;
#endif
        v.stasis=1;
        v.aux=(uint8_t)clamp(TSEL->p[P_SSEND],0,127);
        v.record_gate=!!(st.auto_hold||st.stopping);
        v.grain_gate=!!(!grains||(st.stopping?st.stop_gain<=0:st.releasing&&st.release_gain<=0));
        v.strength=(uint8_t)clamp(mod_stasis.strength,0,127);
        v.feed=(uint8_t)clamp(st_hall_feed,0,127);
        v.hall=(uint8_t)clamp(st_hall_ret,0,127);
    }
#endif
#if CARAVEL_FX_ARCH_V2 && CARAVEL_STASIS2 && !FELUCCA_FM4
    if(uxl_chorus_frame_on==2u){
        memset(&uxl_sends_frame,0,sizeof uxl_sends_frame);
        uxl_sends_frame.dist=(uint8_t)clamp(TSEL->p[P_DIST],0,127);
    }else if(uxl_chorus_frame_on==3u){
        for(k=0;k<4u;k++)uxl_delay_frame.raw[k]=(uint8_t)clamp(song.g[UXL_DELAY_IDS[k]],GP[UXL_DELAY_IDS[k]].min,GP[UXL_DELAY_IDS[k]].max);
    }
#if FXA_SHM_PAGES
    else if(!CARAVEL_SHIMMER_OFF&&(uxl_chorus_frame_on==6u||uxl_chorus_frame_on==7u)){   /* the SHIMMER pages are never shown with SHIMMER off */
        memset(uxl_shm_raw,0,sizeof uxl_shm_raw);
        for(k=0;k<4u;k++){
            unsigned id=255u;
            const param_desc_t *d=uxl_shm_binding(uxl_chorus_frame_on==7u,k,&id);
            if(d)uxl_shm_raw[k]=(uint8_t)clamp(fx_arch_get(id,fx_arch_ui_owner(id,v.track)),d->min,d->max);
        }
    }else if(uxl_chorus_frame_on==8u){
        for(k=0;k<3u;k++){
            unsigned id=255u;
            const param_desc_t *d=uxl_reverb_binding(k,&id);
            uxl_reverb_raw[k]=(uint8_t)clamp(fx_arch_get(id,0),d->min,d->max);
        }
        uxl_reverb_legacy=(uint8_t)(fx_arch_legacy_hall&&v.rev_type==FX_STASIS&&
                            uxl_reverb_raw[0]==115u&&uxl_reverb_raw[1]==50u);
    }
#endif
#if CARAVEL_UX_BUILD_FX_PLAY_STYLE && CARAVEL_STASIS_EXPAND && defined(CARAVEL_STASIS_SCOPE_V6) && CARAVEL_STASIS_SCOPE_V6
    else if(uxl_chorus_frame_on==4u){
        memset(&uxl_region_frame,0,sizeof uxl_region_frame);
        uxl_region_frame.raw[0]=(uint8_t)clamp(st_expand.scan,0,127);
        uxl_region_frame.raw[1]=(uint8_t)clamp(st_expand.length,0,127);
        uxl_region_frame.raw[2]=!!st_expand.reverse;
        uxl_region_frame.source=uxl_stasis_source_state();
        uxl_region_frame.quality=st.active_quality;
        uxl_region_frame.available=!!(st.region_status>=STREG_FIT&&st.region_length);
        region_frames[0]=st.region_young;region_frames[1]=st.region_length;
    }else if(uxl_chorus_frame_on==5u){
        uxl_texture_frame.raw[0]=(uint8_t)clamp(st_expand.grain,ST_GRAIN_DESC[0].min,ST_GRAIN_DESC[0].max);
        uxl_texture_frame.raw[1]=(uint8_t)clamp(fx_arch_st_strength,0,127);
        uxl_texture_frame.raw[2]=(uint8_t)clamp(song.g[G_DRREV],0,127);
        uxl_texture_frame.raw[3]=(uint8_t)clamp(stasis_tone,0,127);
        uxl_texture_frame.source=uxl_stasis_source_state();
        uxl_texture_frame.active_grain=(uint8_t)clamp(st.active_grain,0,ST_GRAIN_MAX);
    }else if(uxl_chorus_frame_on==21u){
        uxl_setup_frame.capt=(uint8_t)clamp(song.g[G_DRLVL],0,127);
        uxl_setup_frame.req=(uint8_t)clamp(st_expand.quality,0,2);
        uxl_setup_frame.act=(uint8_t)clamp(st.active_quality,0,2);
        uxl_setup_frame.source=uxl_stasis_source_state();
        uxl_setup_frame.locked=(uint8_t)uxl_stasis_history_locked();
    }
#endif
#endif
    perf_irq_restore(irq);
    v.hot = play ? (uxl.hot_t ? uxl.hot_k : 255u) : (ui.hot_t ? ui.hot_col : 255u);
    v.interact = (uint8_t)(!play && uxl.inter);
#if CARAVEL_FX_ARCH_V2 && CARAVEL_STASIS2 && !FELUCCA_FM4
    if(uxl_chorus_frame_on==2u){
        const uint32_t ids[4]={P_DIST,P_CHOR,P_WET,P_WMIX};
        for(k=0;k<4u;k++){
            hp_ref_t r;
            if(play)r=hp_track_ref(v.track,ids[k],0xFFFFu);
            else if(!uxl_inter_ref(k,&r))continue;
            if(!hp_desc(r))continue;
            uxl_sends_frame.eligible|=(uint8_t)(1u<<k);
            if(v.interact?uxl_inter_in(k):uxl_morph_has(r))v.marked|=(uint8_t)(1u<<k);
#if CARAVEL_ELASTIC_P1
            if(hp_el1.on&&hp_el_free_track[v.track]){
                int sl=uxl_el_slot_of(v.track,ids[k]);
                if(sl>=0){
                    uxl_sends_frame.springs|=(uint8_t)(1u<<k);
                    uxl_sends_frame.live[k]=(uint8_t)clamp(hp_elastic_p13_row_value(v.track,(uint32_t)sl),0,127);
                }
            }
#endif
        }
        return v;
    }
#if CARAVEL_UX_BUILD_FX_PLAY_STYLE && CARAVEL_STASIS_EXPAND && defined(CARAVEL_STASIS_SCOPE_V6) && CARAVEL_STASIS_SCOPE_V6
    if(uxl_chorus_frame_on==4u){
        for(k=0;k<2u;k++)
            stviz_fmt_region_frames(uxl_region_frame.effective[k],sizeof uxl_region_frame.effective[k],
                                     region_frames[k],uxl_region_frame.quality,uxl_region_frame.available);
        return v;
    }
    if(uxl_chorus_frame_on==5u||uxl_chorus_frame_on==21u)return v; /* no stable HP targets on TEXTURE / SETUP */
#endif
#if FXA_SHM_PAGES
    if(uxl_chorus_frame_on==9u){
#if !FX_MODE_NO_DRY
        hp_ref_t dry=hp_track_ref(v.track,P_DRY,0xFFFFu);
        if(v.interact?uxl_inter_in(2u):uxl_morph_has(dry))v.marked|=4u;
#endif
        return v;
    }
    if(uxl_chorus_frame_on==6u||uxl_chorus_frame_on==7u||uxl_chorus_frame_on==8u)return v;
#endif
    if(uxl_chorus_frame_on==3u){
        /* Global parameters cannot be Random/Elastic targets. The
         * explicit INTERACT set is shown only while editing that set. */
        if(v.interact)for(k=0;k<4u;k++)if(uxl_inter_in(k))v.marked|=(uint8_t)(1u<<k);
        return v;
    }
#endif
    for (k=0;k<2u;k++) {
        hp_ref_t r = {0};
        if(chorus) {
            if(!slot[k].desc)continue;
            r=slot[k].ref;
        } else {
            r.kind=HP_GLOBAL; r.track=song.sel; r.engine=255; r.id=(uint16_t)(k?G_CDEPTH:G_CRATE);
        }
        if (v.interact ? uxl_inter_in(k) : uxl_morph_has(r)) v.marked |= (uint8_t)(1u<<k);
    }
    return v;
}
#if UXL_SPACE_PLAY_B
#include "ui_space_play_b.h"
#include "ui_play_cols.h"
#endif
static void uxl_chorus_body(void)
{
    uxl_chorus_view_t v=uxl_chorus_frame;
    char rate[24], depth[24];
    const char *unit;
    uint8_t named=fmt_named;
    if(uxl_chorus_frame_on==10u){
        uxl_env_snap_t env;
        memcpy(&env,&uxl_chorus_frame,sizeof env);
        uxl_env_body(&env);
        return;
    }
    if(uxl_chorus_frame_on==19u||uxl_chorus_frame_on==20u){
        uxl_insert_snap_t insv;
        memcpy(&insv,&uxl_chorus_frame,sizeof insv);
        uxl_insert_body(&insv,uxl_chorus_frame_on==20u);
        return;
    }
    if(uxl_chorus_frame_on==17u){
        uxl_filter_view_t filter;
        memcpy(&filter,&uxl_chorus_frame,sizeof filter);
#if UXL_SPACE_PLAY_B
        if(UXL_B_STYLE){uxl_b_filter(&filter,&uxl_b_filter_route);return;}
#endif
        uxl_filter_paint(&filter);
        return;
    }
    if(uxl_chorus_frame_on==18u){
        uxl_mod_snap_t mod;
        memcpy(&mod,&uxl_chorus_frame,sizeof mod);
        uxl_mod_body(&mod);
        return;
    }
    if(uxl_chorus_frame_on==16u){
        uxl_lfo_snap_t lfo;
        memcpy(&lfo,&uxl_chorus_frame,sizeof lfo);
        uxl_lfo_dest_body(&lfo);
        return;
    }
    if(uxl_chorus_frame_on>=11u&&uxl_chorus_frame_on<=15u){
        uxl_lfo_snap_t lfo;
        memcpy(&lfo,&uxl_chorus_frame,sizeof lfo);
        if(uxl_chorus_frame_on==11u)uxl_lfo_body(&lfo);
        else if(uxl_chorus_frame_on<=13u)uxl_lfo_build_body(&lfo,uxl_chorus_frame_on-12u);
        else uxl_lfo2_build_body(&lfo,uxl_chorus_frame_on-14u);
        return;
    }
#if CARAVEL_FX_ARCH_V2 && CARAVEL_STASIS2 && !FELUCCA_FM4
    if(uxl_chorus_frame_on==2u){
#if !UXL_SPACE_PLAY_B
        char values[4][24];
        const char *formatted[4];
        const uint32_t ids[4]={P_DIST,P_CHOR,P_WET,P_WMIX};
        const uint8_t raw[4]={uxl_sends_frame.dist,v.send,v.wet,v.wmix};
        for(uint32_t k=0;k<4u;k++){
            const param_desc_t *d=&TP[ids[k]];
            param_format(d,raw[k],values[k],&unit);
            if(unit&&*unit){
                str_cpy(values[k]+str_len(values[k])," ",sizeof values[k]-str_len(values[k]));
                str_cpy(values[k]+str_len(values[k]),unit,sizeof values[k]-str_len(values[k]));
            }
            formatted[k]=values[k];
        }
#endif
        fmt_named=named;
#if UXL_SPACE_PLAY_B
#if CARAVEL_STASIS2
        uxl_sends_kb=(uint8_t)(uxl.play&&song.g[G_RTYPE]==3u);
#endif
        if(UXL_B_STYLE){uxl_b_sends(&v,&uxl_sends_frame);return;}
#endif
#if !UXL_SPACE_PLAY_B
        uxl_sends_paint(&v,&uxl_sends_frame,formatted);
#endif
        return;
    }
#if CARAVEL_UX_BUILD_FX_PLAY_STYLE && CARAVEL_STASIS_EXPAND && defined(CARAVEL_STASIS_SCOPE_V6) && CARAVEL_STASIS_SCOPE_V6
    if(uxl_chorus_frame_on==4u){
        char reverse[24];
        const uint8_t arc[3]={uxl_region_frame.raw[0],uxl_region_frame.raw[1],
                             uxl_region_frame.raw[2]?127u:0u};
        const char *formatted[3]={uxl_region_frame.effective[0],uxl_region_frame.effective[1],reverse};
        param_format(&ST_REGION_DESC[2],uxl_region_frame.raw[2],reverse,&unit);
        fmt_named=named;
#if UXL_SPACE_PLAY_B
        if(UXL_B_STYLE)uxl_b_region(&v,arc,formatted,uxl_region_frame.source);
        else
#endif
        uxl_region_tiles(&v,arc,formatted);
        if(stviz_has_last)stviz_paint(&stviz_frame,0,0);
        else {
            const char *state=uxl_stasis_state_name(uxl_region_frame.source);
            cv_text(120-text_w(&AF_S,state)/2,99,&AF_S,state,T_TEXT);
            cv_text(120-text_w(&AF_S,"SCOPE WAIT")/2,116,&AF_S,"SCOPE WAIT",T_MID);
        }
        return;
    }
    if(uxl_chorus_frame_on==21u){
        /* Corner cards like TEXTURE: K2 CAPT top right, K3 HISTORY bottom left; the dial keeps the middle.
         * Status lines sit in the empty K1 corner, outside the PCM strips (x72..168, y68..167). */
        char status[40],capt[24];
        const char *hist=N_STWINDOW[uxl_setup_frame.req];
        const char *u;
        param_format(&GP[G_DRLVL],uxl_setup_frame.capt,capt,&u);
        str_cpy(status,"ACT ",sizeof status);
        str_cpy(status+str_len(status),N_STWINDOW[uxl_setup_frame.act],sizeof status-str_len(status));
        if(uxl_setup_frame.act!=uxl_setup_frame.req)str_cpy(status+str_len(status)," PEND",sizeof status-str_len(status));
        fmt_named=named;
#if UXL_SPACE_PLAY_B
        if(UXL_B_STYLE){
            uxl_b_setup(&v,uxl_setup_frame.capt,capt,hist);
            /* the empty K4 corner shows the tier that is really recording; the hint sits under the dial (dial ends y~169, strip status row y187) */
            uxl_text_c(204,146,&AF_S,N_STWINDOW[uxl_setup_frame.act],T_TEXT);
            uxl_text_c(204,158,&AF_S,uxl_setup_frame.act!=uxl_setup_frame.req?"PEND":"ACTIVE",uxl_setup_frame.act!=uxl_setup_frame.req?T_TEXT:T_MID);
            uxl_text_c(120,172,&AF_S,uxl_setup_frame.locked?"RELEASE HOLD":"NEW CAPTURE",T_TEXT);
        }else
#endif
        {
        cv_text(4,32,&AF_S,status,uxl_setup_frame.act!=uxl_setup_frame.req?T_TEXT:T_MID);
        cv_text(4,44,&AF_S,uxl_setup_frame.locked?"RELEASE HOLD":"NEW CAPTURE",T_TEXT);
        uxl_control_head(122,30,114,1,"CAPT","",T_THEME,v.hot,0,0);
        uxl_region_setting(152,45,79,uxl_setup_frame.capt,v.hot==1u?T_TEXT:T_THEME);
        uxl_control_head(4,174,114,2,"HISTORY",hist,T_THEME,v.hot,0,0);
        }
        if(stviz_has_last)stviz_paint(&stviz_frame,0,0);
        else {
            const char *state=uxl_stasis_state_name(uxl_setup_frame.source);
            cv_text(120-text_w(&AF_S,state)/2,99,&AF_S,state,T_TEXT);
            cv_text(120-text_w(&AF_S,"SCOPE WAIT")/2,116,&AF_S,"SCOPE WAIT",T_MID);
        }
        return;
    }
    if(uxl_chorus_frame_on==5u){
        const param_desc_t *const desc[4]={&ST_GRAIN_DESC[0],&ST_STR_DESC,&ST_MOTION_DESC,&ST_TONE_DESC};
        char values[4][24];
        const char *formatted[4];
        uint8_t arc[4];
        for(uint32_t k=0;k<4u;k++){
            const param_desc_t *d=desc[k];
            uint8_t raw=uxl_texture_frame.raw[k];
            int32_t span=d->max-d->min,rank=enum_rank(d,raw);
            arc[k]=(uint8_t)(span>0?clamp((rank-d->min)*127/span,0,127):0);
            param_format(d,raw,values[k],&unit);
            if(unit&&*unit){
                str_cpy(values[k]+str_len(values[k])," ",sizeof values[k]-str_len(values[k]));
                str_cpy(values[k]+str_len(values[k]),unit,sizeof values[k]-str_len(values[k]));
            }
            formatted[k]=values[k];
        }
        fmt_named=named;
        /* Pending/active readout belongs to the stable full-frame area,
         * not the scope core (which HOT TONE can replace). */
        const char *active=uxl_texture_frame.active_grain!=uxl_texture_frame.raw[0]?
                          N_STGRAIN[uxl_texture_frame.active_grain]:0;
        #if UXL_SPACE_PLAY_B
        if(UXL_B_STYLE)uxl_b_texture(&v,arc,formatted,uxl_texture_frame.source);
        else
#endif
        uxl_texture_tiles(&v,arc,formatted,active);
        if(stviz_has_last)stviz_paint(&stviz_frame,0,0);
        else {
            const char *state=uxl_stasis_state_name(uxl_texture_frame.source);
            cv_text(120-text_w(&AF_S,state)/2,99,&AF_S,state,T_TEXT);
            cv_text(120-text_w(&AF_S,"SCOPE WAIT")/2,116,&AF_S,"SCOPE WAIT",T_MID);
        }
        return;
    }
#endif
#if FXA_SHM_PAGES
    if(!CARAVEL_SHIMMER_OFF&&(uxl_chorus_frame_on==6u||uxl_chorus_frame_on==7u)){
        char values[4][24];
        const char *formatted[4]={0};
        uint8_t arc[4]={0};
        for(uint32_t k=0;k<4u;k++){
            unsigned id=255u;
            const param_desc_t *d=uxl_shm_binding(uxl_chorus_frame_on==7u,k,&id);
            if(!d)continue;
            uint8_t raw=uxl_shm_raw[k];
            int32_t span=d->max-d->min,rank=enum_rank(d,raw);
            arc[k]=(uint8_t)(span>0?clamp((rank-d->min)*127/span,0,127):0);
            param_format(d,raw,values[k],&unit);
            if(unit&&*unit){
                str_cpy(values[k]+str_len(values[k])," ",sizeof values[k]-str_len(values[k]));
                str_cpy(values[k]+str_len(values[k]),unit,sizeof values[k]-str_len(values[k]));
            }
            formatted[k]=values[k];
        }
        fmt_named=named;
        if(uxl_chorus_frame_on==7u)uxl_shimmer_route_paint(&v,arc,formatted);
        else uxl_shimmer_paint(&v,arc,formatted);
        return;
    }
    if(uxl_chorus_frame_on==8u){
#if !UXL_SPACE_PLAY_B
        char values[3][24];
        const char *formatted[3];
        for(uint32_t k=0;k<3u;k++){
            unsigned id=255u;
            const param_desc_t *d=uxl_reverb_binding(k,&id);
            param_format(d,uxl_reverb_raw[k],values[k],&unit);
            if(unit&&*unit){
                str_cpy(values[k]+str_len(values[k])," ",sizeof values[k]-str_len(values[k]));
                str_cpy(values[k]+str_len(values[k]),unit,sizeof values[k]-str_len(values[k]));
            }
            formatted[k]=values[k];
        }
#endif
        fmt_named=named;
#if UXL_SPACE_PLAY_B
        if(UXL_B_STYLE){uxl_b_reverb(&v,uxl_reverb_raw,uxl_reverb_legacy);return;}
#endif
#if !UXL_SPACE_PLAY_B
        uxl_reverb_paint(&v,uxl_reverb_raw,formatted,uxl_reverb_legacy);
#endif
        return;
    }
    if(uxl_chorus_frame_on==9u){
#if !UXL_SPACE_PLAY_B
        char feed[16],dry[16];
        param_format(&ST_FEED_DESC,v.feed,feed,&unit);
        if(unit&&*unit)str_cpy(feed+str_len(feed),unit,sizeof feed-str_len(feed));
        param_format(&TP[P_DRY],v.dry,dry,&unit);
        if(unit&&*unit)str_cpy(dry+str_len(dry),unit,sizeof dry-str_len(dry));
#endif
        fmt_named=named;
#if UXL_SPACE_PLAY_B
        if(UXL_B_STYLE){uxl_b_mode(&v);return;}
#endif
#if !UXL_SPACE_PLAY_B
        uxl_mode_paint(&v,feed,dry);
#endif
        return;
    }
#endif
    if(uxl_chorus_frame_on==3u){
        char values[4][24];
        const char *formatted[4];
        uint8_t arc[4];
        for(uint32_t k=0;k<4u;k++){
            const param_desc_t *d=&GP[UXL_DELAY_IDS[k]];
            uint8_t raw=uxl_delay_frame.raw[k];
            int32_t rank=enum_rank(d,raw);
            arc[k]=(uint8_t)clamp((rank-d->min)*127/(d->max-d->min),0,127);
            param_format(d,raw,values[k],&unit);
            if(unit&&*unit){
                str_cpy(values[k]+str_len(values[k])," ",sizeof values[k]-str_len(values[k]));
                str_cpy(values[k]+str_len(values[k]),unit,sizeof values[k]-str_len(values[k]));
            }
            formatted[k]=values[k];
        }
        fmt_named=named;
#if UXL_SPACE_PLAY_B
        if(UXL_B_STYLE){uxl_b_delay(&v,arc,formatted);return;}
#endif
        uxl_delay_paint(&v,arc,formatted);
        return;
    }
#endif
#if !UXL_SPACE_PLAY_B
    param_format(&GP[G_CRATE],v.rate,rate,&unit);
    if(unit && *unit) {
        str_cpy(rate+str_len(rate)," ",sizeof rate-str_len(rate));
        str_cpy(rate+str_len(rate),unit,sizeof rate-str_len(rate));
    }
    param_format(&GP[G_CDEPTH],v.depth,depth,&unit);
    if(unit && *unit) str_cpy(depth+str_len(depth),unit,sizeof depth-str_len(depth));
#endif
    fmt_named=named;
#if UXL_SPACE_PLAY_B
    if(UXL_B_STYLE){uxl_b_chorus(&v);return;}
#endif
#if !UXL_SPACE_PLAY_B
    uxl_chorus_paint(&v,rate,depth);
#endif
}
static uint32_t uxl_chorus_sig(int play)
{
    uxl_chorus_view_t v;
    if(uxl_chorus_frame_on==10u){
        uxl_env_snap_t env;
        uxl_env_snapshot(&env,play);
        memset(&v,0,sizeof v);
        memcpy(&v,&env,sizeof env);
    }else if(uxl_chorus_frame_on==19u||uxl_chorus_frame_on==20u){
        uxl_insert_snap_t insv;
        uxl_insert_snapshot(&insv,uxl_chorus_frame_on==20u);
        memset(&v,0,sizeof v);
        memcpy(&v,&insv,sizeof insv);
    }else if(uxl_chorus_frame_on==17u){
        uxl_filter_view_t filter;
        uxl_filter_snapshot(&filter);
#if UXL_SPACE_PLAY_B
        if(UXL_B_STYLE_FOR(play))uxl_b_filter_route=uxl_chorus_state(1);
#endif
        memset(&v,0,sizeof v);
        memcpy(&v,&filter,sizeof filter);
    }else if(uxl_chorus_frame_on==18u){
        uxl_mod_snap_t mod;
        uxl_mod_snapshot(&mod,play);
        memset(&v,0,sizeof v);
        memcpy(&v,&mod,sizeof mod);
    }else if(uxl_chorus_frame_on==16u){
        uxl_lfo_snap_t lfo;
        uxl_lfo_dest_snapshot(&lfo,play);
        memset(&v,0,sizeof v);
        memcpy(&v,&lfo,sizeof lfo);
    }else if(uxl_chorus_frame_on>=11u&&uxl_chorus_frame_on<=15u){
        uxl_lfo_snap_t lfo;
        if(uxl_chorus_frame_on==11u)uxl_lfo_snapshot(&lfo);
        else if(uxl_chorus_frame_on<=13u)uxl_lfo_build_snapshot(&lfo,play);
        else uxl_lfo2_build_snapshot(&lfo,play);
        memset(&v,0,sizeof v);
        memcpy(&v,&lfo,sizeof lfo);
    }else v=uxl_chorus_state(play);
    uxl_chorus_frame=v;
    uint32_t h=2166136261u;
    const uint8_t *p=(const uint8_t *)&v;
    for(uint32_t k=0;k<sizeof v;k++)h=(h^p[k])*16777619u;
#if UXL_SPACE_PLAY_B
    if(UXL_B_STYLE_FOR(play) && (uxl_chorus_frame_on<=5u || uxl_chorus_frame_on==8u ||
                uxl_chorus_frame_on==9u || uxl_chorus_frame_on==17u)){
        h=(h^uxl_b_throw)*16777619u;
        h=(h^uxl_b_dry_live)*16777619u;
        if(uxl_chorus_frame_on==17u){
            p=(const uint8_t *)&uxl_b_filter_route;
            for(uint32_t k=0;k<sizeof uxl_b_filter_route;k++)h=(h^p[k])*16777619u;
        }
    }
#endif
#if CARAVEL_FX_ARCH_V2 && CARAVEL_STASIS2 && !FELUCCA_FM4
    if(uxl_chorus_frame_on==2u){
        p=(const uint8_t*)&uxl_sends_frame;
        for(uint32_t k=0;k<sizeof uxl_sends_frame;k++)h=(h^p[k])*16777619u;
    }else if(uxl_chorus_frame_on==3u){
        p=(const uint8_t*)&uxl_delay_frame;
        for(uint32_t k=0;k<sizeof uxl_delay_frame;k++)h=(h^p[k])*16777619u;
    }
#if FXA_SHM_PAGES
    else if(uxl_chorus_frame_on==6u||uxl_chorus_frame_on==7u){
        for(uint32_t k=0;k<sizeof uxl_shm_raw;k++)h=(h^uxl_shm_raw[k])*16777619u;
    }else if(uxl_chorus_frame_on==8u){
        for(uint32_t k=0;k<sizeof uxl_reverb_raw;k++)h=(h^uxl_reverb_raw[k])*16777619u;
        h=(h^uxl_reverb_legacy)*16777619u;
    }
#endif
#if CARAVEL_UX_BUILD_FX_PLAY_STYLE && CARAVEL_STASIS_EXPAND && defined(CARAVEL_STASIS_SCOPE_V6) && CARAVEL_STASIS_SCOPE_V6
    else if(uxl_chorus_frame_on==4u){
        p=(const uint8_t*)&uxl_region_frame;
        for(uint32_t k=0;k<sizeof uxl_region_frame;k++)h=(h^p[k])*16777619u;
    }else if(uxl_chorus_frame_on==5u){
        p=(const uint8_t*)&uxl_texture_frame;
        for(uint32_t k=0;k<sizeof uxl_texture_frame;k++)h=(h^p[k])*16777619u;
    }else if(uxl_chorus_frame_on==21u){
        p=(const uint8_t*)&uxl_setup_frame;
        for(uint32_t k=0;k<sizeof uxl_setup_frame;k++)h=(h^p[k])*16777619u;
    }
#endif
#endif
    return h;
}
#endif

#if CARAVEL_UX_SHARED_PAGES && CARAVEL_UX_EVOLVE
/* CHORUS: the track name itself carries the states, no extra marks. Grey and struck through: silent (MUTE, or a performance
 * mute held / latched). In a filled box: this track records. Both: both. Shape as well as colour (MONO, where REC red is white).
 * Another track recording is not this page's business. */
static void uxl_chorus_track_name(const char *name)
{
    uint32_t t = song.sel;
    int silent = TSEL->p[P_MUTE] || (!perf_kill && ((perf_held | perf_latched) & PF_BIT(PF_M1 + t)));
    int rec = (song.rec >> t) & 1u;
    if (rec) {
        cv_rrect(57, 3, 24, 19, 4, T_REC, T_BG);
        cv_text_on(60, 5, &AF_M, name, T_INK, T_REC);
    } else
        cv_text(60, 5, &AF_M, name, silent ? T_MID : T_TEXT);
    if (silent)
        cv_rect(58, 12, 23, 2, rec ? T_INK : T_TEXT);
}
#endif
#if UXL_SPACE_PLAY_B
#if CARAVEL_UX_CAPTURE
#if !UXL_LOOP_PAGE
/* the capture chip text of track i: its loop length ("2 BARS"), "PAUSE" while the loop is paused, "FULL" when the ring is full.
 * wait = 1 for the framed states. Shared by the header and the capture strip. Returns the view of the track. */
static unsigned uxl_cap_chip_label(uint32_t i, cap_view_t *v, char chip[8], int *wait)
{
    uint32_t nb, len;
    cap_view(i, v);
    len = (uint32_t)v->bars << 12;
    nb = v->ln && len ? (uint32_t)v->bars : CAP_BARS[cap_li[i]];
    if (nb >= 10u) { chip[0] = (char)('0' + nb / 10u); chip[1] = (char)('0' + nb % 10u); str_cpy(chip + 2, " BARS", 6u); }
    else { chip[0] = (char)('0' + nb); str_cpy(chip + 1, nb == 1u ? " BAR" : " BARS", 7u); }
    *wait = v->full || v->st == 2u;
    if (v->full) str_cpy(chip, "FULL", 8u);
    else if (v->st == 2u) str_cpy(chip, "PAUSE", 8u);
    return nb;
}
#endif
#endif
/* The colour of each symbol is the colour of that engine's panel picture (uxl_pcp_eng_bg): ANALOG amber, SEM blue, HADES red, PHYS green, DRONE teal, ENSEMB violet,
 * NOISE ash lavender.
 * The sound of the selected track as a small symbol in its own colour (owner 2026-12-05: on every PLAY page, where the header has no room
 * for a name). One glyph and one colour per engine, 14 x 14 px; the colours keep clear of the global orange. Engines without a glyph: a dot. */
static uint8_t uxl_sym_set;
static uint16_t uxl_sym_bg;                 /* what the glyph sits on, and how much of its colour shows (the four tracks in the PLAY header) */
static uint8_t uxl_sym_pct = 100;
static void uxl_eng_sym(int32_t x, int32_t y, const char *name)
{
    uint16_t c;
    const uint16_t bg = uxl_sym_set ? uxl_sym_bg : T_BG;
    if (str_eq(name, "ANALOG")) {                    /* saw: ramp up, drop */
        c = ux_mix(bg, RGB(238, 184, 66), uxl_sym_pct);
        cv_line_t(x, y + 12, x + 6, y + 2, c, 2); cv_line_t(x + 6, y + 2, x + 6, y + 12, c, 2);
        cv_line_t(x + 6, y + 12, x + 12, y + 2, c, 2); cv_line_t(x + 12, y + 2, x + 12, y + 12, c, 2);
    } else if (str_eq(name, "SEM")) {                /* triangle wave */
        c = ux_mix(bg, RGB(112, 128, 255), uxl_sym_pct);
        cv_line_t(x, y + 8, x + 3, y + 2, c, 2); cv_line_t(x + 3, y + 2, x + 7, y + 11, c, 2);
        cv_line_t(x + 7, y + 11, x + 10, y + 5, c, 2); cv_line_t(x + 10, y + 5, x + 13, y + 8, c, 2);
    } else if (str_eq(name, "HADES")) {              /* a flame pointing down: the underworld */
        c = ux_mix(bg, RGB(224, 72, 90), uxl_sym_pct);
        for (int32_t r = 0; r < 11; r++) cv_rect(x + r / 2, y + 2 + r, 13 - r, 1, c);
        cv_rect(x + 5, y, 3, 2, c);
    } else if (str_eq(name, "PHYS")) {               /* a plucked string between two posts */
        c = ux_mix(bg, RGB(166, 218, 92), uxl_sym_pct);
        cv_rect(x, y + 2, 2, 11, c); cv_rect(x + 12, y + 2, 2, 11, c);
        cv_line_t(x + 2, y + 8, x + 7, y + 3, c, 2); cv_line_t(x + 7, y + 3, x + 12, y + 8, c, 2);
    } else if (str_eq(name, "DRONE")) {              /* a halo over the horizon */
        c = ux_mix(bg, RGB(110, 220, 200), uxl_sym_pct);
        cv_rrect(x + 3, y, 8, 8, 4, c, bg);
        cv_rect(x, y + 10, 14, 2, c); cv_rect(x + 3, y + 13, 8, 1, c);
    } else if (str_eq(name, "ENSEMB")) {             /* a swarm */
        c = ux_mix(bg, RGB(215, 123, 232), uxl_sym_pct);
        cv_rect(x + 1, y + 2, 3, 3, c); cv_rect(x + 9, y, 3, 3, c); cv_rect(x + 5, y + 5, 3, 3, c);
        cv_rect(x + 10, y + 8, 3, 3, c); cv_rect(x + 2, y + 10, 3, 3, c);
    } else if (str_eq(name, "NOISE")) {             /* wind: three slanted streaks, two grains of its dust */
        c = ux_mix(bg, RGB(176, 168, 236), uxl_sym_pct);
        cv_line_t(x, y + 1, x + 9, y + 4, c, 2); cv_line_t(x + 3, y + 6, x + 13, y + 9, c, 2);
        cv_line_t(x, y + 10, x + 6, y + 12, c, 2);
        cv_rect(x + 11, y + 1, 2, 2, c); cv_rect(x + 10, y + 12, 2, 2, c);
    } else {
        cv_rrect(x + 4, y + 4, 6, 6, 3, T_MID, bg);
    }
}
/* PLAY head: the sound of the selected track by name, engine over preset, as BUILD's head names it (owner 2026-12-06: a preset chosen in PLAY showed its name nowhere).
 * Between the four track symbols (to x116) and the tempo (from x183). Whole words, then letters: the head never ellipsises */
static uint8_t uxl_head_no_name;                        /* the PLAY layers' header: their name takes the slot */
static uint8_t uxl_head_no_track;                       /* BUILD: a message too wide for x106..174 takes the track's place */
static void uxl_head_play_name(void)
{                                                       /* (60 cm rule 2026-12-18: one row in M, the sound's name) */
    char pn[16];
    if (uxl_head_no_name || str_eq(cur_page()->title, "MIXER"))         /* its rows name every track's engine and preset: the lint rule against a name twice on one frame */
        return;
    sound_name(TSEL, pn);
    for (uint32_t k = str_len(pn); text_w(&AF_M, pn) > 57 && k; k--) {
        uint32_t c = k;
        while (c && pn[c - 1u] != ' ') c--;
        pn[c > 1u ? c - 1u : k - 1u] = 0;
        k = str_len(pn) + 1u;
    }
    cv_free_text(120, 4, &AF_M, pn, T_TEXT, T_BG, 57);
}
/* BUILD's cue for the track knob (UX 2026-12-17, novices turned SELECT for a track): the ALGO keycap right of the
 * header's track (x 83, uxl_set_head), where nothing else sits: the layers' headers and TRACKS, no message showing */
static void uxl_algo_cue(void)
{
    char track[3] = {'T', (char)('1' + song.sel), 0};
    cv_keycap(83 + text_w(&AF_M, track) + 5, 7, KC_ALGO, T_KEY, T_INK, T_BG);
}
static void uxl_set_head(int build)
{
    char track[3] = {'T', (char)('1' + song.sel), 0};
    int32_t x = build ? 83 : 60;
    int rec = (song.rec >> song.sel) & 1u;
    int mute = TSEL->p[P_MUTE] || (!perf_kill && ((perf_held | perf_latched) & PF_BIT(PF_M1 + song.sel)));
    uxl_pc_mode_tag(build);
    if (!build) {                                   /* PLAY: the four tracks as their engine symbols, the selected one on a light ground (owner 2026-12-06: replaces the track footer);
                                                     * muted = dim + underline, recording = red ground */
        for (unsigned k = 0; k < NTRK; k++) {
            const int32_t cx = 52 + (int32_t)k * 16;
            const int sel = k == song.sel;
            const int mu = trk[k].p[P_MUTE] || (!perf_kill && ((perf_held | perf_latched) & PF_BIT(PF_M1 + k)));
            const uint16_t ground = sel ? (rec ? T_REC : ux_mix(T_BG, T_TEXT, 26)) : T_BG;
            if (sel)
                cv_rrect(cx, 3, 15, 19, 4, ground, T_BG);
            uxl_sym_bg = ground; uxl_sym_set = 1;
            uxl_sym_pct = mu ? 28 : sel ? 100 : 62;
            uxl_eng_sym(cx + 1, 6, ENGINES[trk[k].eng_req % NENGINES]->name);
            uxl_sym_set = 0; uxl_sym_pct = 100;
            if (mu)
                cv_rect(cx + 2, 20, 11, 2, sel && rec ? T_INK : T_TEXT);
        }
    } else if (!uxl_head_no_track) {
        if (rec)
            cv_rrect(x - 3, 3, 24, 19, 4, T_REC, T_BG);
        cv_text_on(x, 5, &AF_M, track, rec ? T_INK : mute ? T_MID : T_TEXT, rec ? T_REC : T_BG);
        if (mute)
            cv_rect(x - 2, 12, 23, 2, rec ? T_INK : T_TEXT);
    }
#if CARAVEL_UX_CAPTURE && !UXL_LOOP_PAGE
    if (!build) {                                   /* rule 8: the capture chip with the loop length in every PLAY header (x104..) */
        char chip[8];
        int wait;
        cap_view_t cv;
        uxl_cap_chip_label(cap_selected(), &cv, chip, &wait);
        if (cv.ln || cv.st || cv.full || (fm1_in.buttons & (1u << panel.btn[B_REC])))   /* only while there is a capture to name (or REC is held to set its length) */
            uxl_pc_chip(122, 5, 44, chip, wait ? T_TEXT : T_ACCENT, wait ? T_BG : T_ACCENT, wait);
        else
            uxl_head_play_name();                   /* the chip and the name share the slot: the name while there is no capture */
    }
#else
    if (!build)
        uxl_head_play_name();
#endif
}
static void uxl_head_transport(void)
{
    char bpm[8];
    fmt_int(bpm, song.g[G_BPM]);
    uxl_text_r(207, 5, &AF_M, bpm, ui.bpm_t ? T_ACCENT : T_THEME);
    cv_icon_mid(224, H_HEAD / 2, 16, song.playing ? ICON_X_PLAY : ICON_X_STOP,
                song.playing ? T_THEME : T_MID, T_BG);
}
#endif
static void uxl_paint_head(void)
{
    char b[16];
    const char *u;
    int32_t x;
    const engine_t *e = ENGINES[TSEL->eng_req % NENGINES];
#if UXL_SPACE_PLAY_B
    uxl_set_head(0);
    if (uxl_chorus_frame_on && !uxl_strip_play_shown()) {
        char bpm[8];
        cv_free_text(178, 0, &AF_S, uxl_compact_name(uxl_chorus_frame_on), T_TEXT, T_BG, 58);
        fmt_int(bpm, song.g[G_BPM]);
        uxl_text_r(207, 13, &AF_S, bpm, T_THEME);
        cv_icon_mid(224, 18, 12, song.playing ? ICON_X_PLAY : ICON_X_STOP,
                    song.playing ? T_THEME : T_MID, T_BG);
    } else {
        uxl_head_transport();
    }
#if CARAVEL_UX_CAPTURE
    if (!uxl_chorus_frame_on) {
        cap_view_t cap;
        cap_view(cap_selected(), &cap);
        if (cap.st || cap.full)
            cv_icon_mid(94, H_HEAD / 2, 14, ICON_X_REC, T_TEXT, T_BG);
    }
#endif
    if (!uxl_chorus_frame_on)
        uxl_hc_paint_bar();
    return;
#endif
    cv_rrect(4, 3, 50, 19, 5, T_ACCENT, T_BG);
    cv_text_on(11, 4, &AF_M, "PLAY", T_INK, T_ACCENT);
    b[0] = 'T';
    b[1] = (char)('1' + song.sel);
    b[2] = 0;
#if CARAVEL_UX_SHARED_PAGES && CARAVEL_UX_EVOLVE
    if (uxl_chorus_frame_on)
        uxl_chorus_track_name(b);
    else
#endif
        cv_text(60, 5, &AF_M, b, T_TEXT);
    (void)e;
    (void)u;
#if CARAVEL_UX_SHARED_PAGES && CARAVEL_UX_EVOLVE
    if(uxl_chorus_frame_on) {
        char pos[12];
        fmt_int(pos,(int32_t)uxl_view_pos(uxl.area,uxl_group_now())+1);
        str_cpy(pos+str_len(pos),"/",sizeof pos-str_len(pos));
        fmt_int(pos+str_len(pos),(int32_t)uxl_view_ng(uxl.area));
        if(!uxl_strip_play_shown()) {            /* else the strip names the page and shows its place */
            cv_free_text(82,5,&AF_S,uxl_chorus_frame_on==12u?"LFO SRC":uxl_compact_name(uxl_chorus_frame_on),T_TEXT,T_BG,66);
            uxl_text_r(174,5,&AF_S,pos,T_MID);
        }
        fmt_int(b,song.g[G_BPM]);
        uxl_text_r(206,5,&AF_M,b,ui.bpm_t?T_ACCENT:T_THEME);
        cv_icon_mid(224,H_HEAD/2,16,song.playing?ICON_X_PLAY:ICON_X_STOP,song.playing?T_THEME:T_MID,T_BG);
        return;
    }
#endif
    /* State badges have fixed slots. Messages use their own strip below. */
    x = 80;
    if (TSEL->p[P_MUTE]) {
        cv_rect(x, 4, 38, 17, T_TEXT);
        cv_text_on(x + 4, 5, &AF_S, "MUTE", T_INK, T_TEXT);
    }
#if CARAVEL_UX_CAPTURE
    {
        cap_view_t cv;
        cap_view(cap_selected(), &cv);
        if (cv.st || cv.full) {
            const char *label = cv.full ? "FULL" : cv.st == 1u ? "LOOP" : "WAIT";
            cv_frame(122, 4, 38, 17, T_TEXT);
            uxl_text_c(141, 5, &AF_S, label, T_TEXT);
        }
    }
#endif
    if (song.rec)
        cv_icon_mid(162, H_HEAD / 2, 16, (song.rec >> song.sel) & 1u ? ICON_X_REC : ICON_X_REC_O, T_REC, T_BG);
    fmt_int(b, song.g[G_BPM]);
    uxl_text_r(206, 5, &AF_M, b, ui.bpm_t ? T_ACCENT : T_THEME);
    cv_icon_mid(224, H_HEAD / 2, 16, song.playing ? ICON_X_PLAY : ICON_X_STOP, song.playing ? T_THEME : T_MID, T_BG);
    uxl_hc_paint_bar();
}
/* Peek maps keep their layer and PLAY identity, messages have their own footer row. */
static int uxl_layer_head_draw(void)
{
    static const char *const LABEL[] = {"", "FX HOLD", "GLO SET", "SEL SET"};
    if (!uxl.play || !ui.layer || ui.layer > LAYER_SCL) return 0;
    cv_begin(240,24,T_BG); cv_bg=T_BG;
#if UXL_SPACE_PLAY_B
    uxl_head_no_name = 1;                               /* 60 cm rule 2026-12-18: the layer's name in M where the sound's
                                                         * name was; HOLD/LOCK went (the footer says RELEASE KEY or TAP KEY) */
    uxl_set_head(0);
    uxl_head_no_name = 0;
    uxl_text_r(236, 4, &AF_M, LABEL[ui.layer], T_TEXT);
#else
    cv_rrect(4,3,50,19,5,T_ACCENT,T_BG);
    cv_text_on(11,4,&AF_M,"PLAY",T_INK,T_ACCENT);
#if CARAVEL_STASIS2
    if(ui.layer==LAYER_FX&&song.g[G_RTYPE]==3u){
#if CARAVEL_UX_SHARED_PAGES && CARAVEL_UX_EVOLVE
        char track[]="T1";
        track[1]=(char)('1'+song.sel);
        uxl_chorus_track_name(track); /* actual mute and recording cues */
        cv_text(84,5,&AF_S,"FX HOLD",T_TEXT);
#else
        char hold[]="T1 FX HOLD";
        hold[1]=(char)('1'+song.sel);
        cv_text(64,5,&AF_S,hold,T_TEXT);
#endif
    }else
#endif
    cv_text(64,5,&AF_S,LABEL[ui.layer],T_TEXT);
    cv_text(184,5,&AF_S,layer_locked()?"LOCK":"HOLD",T_TEXT);
#endif
    cv_blit(0,0);
    return 1;
}
#if CARAVEL_UX_CAPTURE
/* CAPTURE in the middle of PLAY, always (E41, owner's wish): a small dim ring with the loop's notes as dots and its pointer
 * while there is a loop (none while LIVE); inside it the band of the notes played, up to 32 bars: a new note
 * enters at the right and moves left. The band is the LIVE window (what REC would take), also while a loop runs. */
static void uxl_paint_widget(void)
{
#if (CARAVEL_STASIS2 && defined(CARAVEL_STASIS_SCOPE_V6) && CARAVEL_STASIS_SCOPE_V6) || (CARAVEL_UX_SHARED_PAGES && CARAVEL_UX_EVOLVE)
    const int32_t CX = 120, CY = 116, RM = 44;
    /* Keep MIDI notes visible BELOW the central audio scope. The four
     * corner orbit controls and track footer remain in their old slots. */
#if CARAVEL_UX_SHARED_PAGES && CARAVEL_UX_EVOLVE
    const uint8_t chorus_compact=uxl_chorus_frame_on;
#else
    const uint8_t chorus_compact=0;
#endif
#if CARAVEL_STASIS2 && defined(CARAVEL_STASIS_SCOPE_V6) && CARAVEL_STASIS_SCOPE_V6
    const uint8_t midi_below_scope=chorus_compact || stviz_enabled();
#else
    const uint8_t midi_below_scope=chorus_compact;
#endif
    /* STASIS scope layout: thumb shadow <= y186, tag from y189, note band y190..200.
     * The message starts at y203 and the track footer at y219. */
#if CARAVEL_UX_SHARED_PAGES && CARAVEL_UX_EVOLVE
    const int32_t BX=chorus_compact?84:midi_below_scope?120:88, BY=chorus_compact?UXL_CHO_CAPTURE_Y:midi_below_scope?190:96;
#else
    const int32_t BX=chorus_compact?84:midi_below_scope?120:88, BY=chorus_compact?197:midi_below_scope?190:96;
#endif
    #if CARAVEL_UX_SHARED_PAGES && CARAVEL_UX_EVOLVE
    /* Compact footer: L2 y199..217, note band y218..227, notice y228..239. */
    const int32_t BW=chorus_compact?152:midi_below_scope?54:64, BH=chorus_compact?UXL_CHO_CAPTURE_H:midi_below_scope?11:40;
#else
    const int32_t BW=chorus_compact?152:midi_below_scope?54:64, BH=midi_below_scope?11:40;
#endif
#else
    /* A2: literal original constant declaration retained verbatim. */
    const int32_t CX = 120, CY = 116, BX = 88, BY = 96, BW = 64, BH = 40, RM = 44;
#endif
    uint32_t i = cap_selected(), now = perf_bars_q16, k, g0 = cap_gen[i];
    cap_view_t v;
    uint32_t len, nb, span, st;                           /* len, span: 1/4096 bar (the events' unit) */
    int32_t lo = 127, hi = 0, a;
    char b[16];
    cap_view(i, &v);
    st = v.st;
    len = (uint32_t)v.bars << 12;
    nb = v.ln && len ? (uint32_t)v.bars : CAP_BARS[cap_li[i]];
    span = nb << 12;
#if CARAVEL_UX_SHARED_PAGES && CARAVEL_UX_EVOLVE
    if(chorus_compact) {
        int live=0;
        if(song.playing)for(uint32_t j=0;j<v.rn;j++) {
            const cap_ev_t *e=cap_view_ring(&v,i,j);
            if(e->vel && cap_age(now,e->t)<=span){live=1;break;}
        }
        /* Preserve wait/full/pending even without playable notes. */
        if(!uxl_chorus_capture_visible(st,v.full,v.quant_pending,
                                      !!(song.rec&(1u<<song.sel)),live))return;
    }
#endif
#if (CARAVEL_STASIS2 && defined(CARAVEL_STASIS_SCOPE_V6) && CARAVEL_STASIS_SCOPE_V6) || (CARAVEL_UX_SHARED_PAGES && CARAVEL_UX_EVOLVE)
    if(!midi_below_scope)
#endif
        uxl_ring(CX, CY, 40, 48, 0, 359, 0, 359, T_LINE, T_LINE);
#if (CARAVEL_STASIS2 && defined(CARAVEL_STASIS_SCOPE_V6) && CARAVEL_STASIS_SCOPE_V6) || (CARAVEL_UX_SHARED_PAGES && CARAVEL_UX_EVOLVE)
    if (midi_below_scope) { int32_t tx=chorus_compact?4:66; cv_rect(tx, BY, BX - tx, BH, T_SURF); }   /* the tag zone of the band */
#endif
    cv_rect(BX, BY, BW, BH, T_SURF);
    for (k = 0; k < v.rn; k++) {                         /* the pitch range of what is in view */
        const cap_ev_t *e = cap_view_ring(&v, i, k);
        if (e->vel && cap_age(now, e->t) <= span) {
            if ((int32_t)e->note < lo) lo = e->note;
            if ((int32_t)e->note > hi) hi = e->note;
        }
    }
    if (st == 1u && len)                                 /* (a running loop's own notes are in the band too) */
        for (k = 0; k < v.ln; k++) {
            const cap_ev_t *e = &cap_loop[i][k];
            if (e->vel) {
                if ((int32_t)e->note < lo) lo = e->note;
                if ((int32_t)e->note > hi) hi = e->note;
            }
        }
    if (hi < lo) { lo = 48; hi = 72; }
    lo -= 2; hi += 2;
    if (hi - lo < 12) { hi = lo + 12; }
    {   /* the bar lines, as the bars move */
        uint32_t cur = now & ~0xFFFFu;
        for (k = 0; k <= nb; k += nb > 16u ? 4u : nb > 8u ? 2u : 1u) {
            uint32_t tb = cur - (k << 16);
            int32_t x = BX + BW - (int32_t)(((uint32_t)CAP_U(now - tb) * (uint32_t)BW) / span);
            if ((v.wrapped || cur >= (k << 16)) && x >= BX && x < BX + BW)
                cv_rect(x, BY, 1, BH, T_LINE);
        }
    }
    for (k = 0; k < v.rn; k++) {                         /* the notes: the newest at the right edge */
        const cap_ev_t *e = cap_view_ring(&v, i, k);
        uint32_t j, on = cap_age(now, e->t), off = 0, start;
        int32_t x0, x1, y;
        if (!e->vel)
            continue;
        for (j = k + 1u; j < v.rn; j++) {
            const cap_ev_t *o = cap_view_ring(&v, i, j);
            if (!o->vel && o->note == e->note) { off = cap_age(now, o->t); break; }
        }
        if (off > span)
            continue;
        start = on > span ? span : on;
        x0 = BX + BW - (int32_t)(((uint32_t)start * (uint32_t)BW) / span);
        x1 = BX + BW - (int32_t)(((uint32_t)off * (uint32_t)BW) / span);
        y = BY + BH - 3 - ((int32_t)e->note - lo) * (BH - 6) / (hi - lo);
        cv_rect(x0, y, x1 - x0 < 2 ? 2 : x1 - x0, 3, T_THEME);
    }
    if (st == 1u && len && !v.wla) {           /* the running loop's notes in the band, the other colour: this pass and the one before (the whole loop only) */
        uint32_t ph = cap_head(&v, now);
        for (k = 0; k < v.ln; k++) {
            const cap_ev_t *e = &cap_loop[i][k];
            uint32_t j, d = len, r, age0;
            if (!e->vel)
                continue;
            for (j = 1; j < v.ln; j++) {                 /* its end: the next end of that note, round the loop */
                const cap_ev_t *o = &cap_loop[i][(k + j) % v.ln];
                if (!o->vel && o->note == e->note) { d = (o->t + len - e->t) % len; break; }
            }
            age0 = (ph + len - e->t) % len;              /* how long ago its last pass began */
            for (r = 0; r < 2u; r++) {
                uint32_t age = age0 + r * len, end = age > d ? age - d : 0u, start = age > span ? span : age;
                int32_t x0, x1, y;
                if (end > span)
                    continue;
                x0 = BX + BW - (int32_t)(((uint32_t)start * (uint32_t)BW) / span);
                x1 = BX + BW - (int32_t)(((uint32_t)end * (uint32_t)BW) / span);
                y = BY + BH - 3 - ((int32_t)e->note - lo) * (BH - 6) / (hi - lo);
                /* A seven-row note stem must stay in its dedicated band. */
#if (CARAVEL_STASIS2 && defined(CARAVEL_STASIS_SCOPE_V6) && CARAVEL_STASIS_SCOPE_V6) || (CARAVEL_UX_SHARED_PAGES && CARAVEL_UX_EVOLVE)
                if (midi_below_scope) y=clamp(y,BY+2,BY+BH-5);
#endif
                cv_frame(x0, y - 1, x1 - x0 < 3 ? 3 : x1 - x0, 5, T_ACCENT);
                cv_rect(x0, y - 2, 1, 7, T_ACCENT);
            }
        }
    }
    if (st && len
#if (CARAVEL_STASIS2 && defined(CARAVEL_STASIS_SCOPE_V6) && CARAVEL_STASIS_SCOPE_V6) || (CARAVEL_UX_SHARED_PAGES && CARAVEL_UX_EVOLVE)
        && !midi_below_scope
#endif
       ) { /* Keep original MIDI ring only outside STASIS audio scope. */
        uint32_t ph = cap_head(&v, now);
        for (k = 0; k < v.ln; k++) {
            const cap_ev_t *e = &cap_loop[i][k];
            int32_t x, y, ang;
            if (!e->vel)
                continue;
            ang = (int32_t)(((uint32_t)e->t * 360u) / len);
            x = CX + (RM * uxl_sin(ang) + 128) / 256;
            y = CY - (RM * uxl_sin(ang + 90) + 128) / 256;
            cv_rect(x - 2, y - 2, 5, 5, st == 1u ? T_ACCENT : T_MID);
        }
        a = (int32_t)(((uint32_t)ph * 360u) / len);
        {
            int32_t x = CX + (RM * uxl_sin(a) + 128) / 256, y = CY - (RM * uxl_sin(a + 90) + 128) / 256;
            cv_rect(x - 4, y - 4, 9, 9, st == 1u ? T_TEXT : T_MID);
        }
    }
    if (nb >= 10u) {
        b[0] = (char)('0' + nb / 10u);
        b[1] = (char)('0' + nb % 10u);
        str_cpy(b + 2, " BARS", sizeof b - 2u);
    } else {
        b[0] = (char)('0' + nb);
        str_cpy(b + 1, nb == 1u ? " BAR" : " BARS", sizeof b - 1u);
    }
#if (CARAVEL_STASIS2 && defined(CARAVEL_STASIS_SCOPE_V6) && CARAVEL_STASIS_SCOPE_V6) || (CARAVEL_UX_SHARED_PAGES && CARAVEL_UX_EVOLVE)
    if(midi_below_scope){
        /* This is MIDI CAPTURE's own note band, not audio samples. */
        /* The Scope strips are unchanged; band y190..200, message y203,
         * track footer y219. Never overwrite MIDI notes or the tag when
         * a source PCM peak changes. */
#if CARAVEL_UX_SHARED_PAGES && CARAVEL_UX_EVOLVE
        if(chorus_compact) {
            char label[16];
            fmt_int(label,(int32_t)nb);
            const char *state=v.full?"B FULL":v.quant_pending?"B PEND":st==1u?"B LOOP":st?"B WAIT":"B CAP";
            str_cpy(label+str_len(label),state,sizeof label-str_len(label));
            /* Only glyph ink is painted; centre the uppercase/figure band in 10 px. */
            cv_free_text(7,BY+CAP_IN(S,UXL_CHO_CAPTURE_H),&AF_S,label,T_TEXT,T_SURF,75);
        } else
#endif
        {
            char tag[10];
            str_cpy(tag,"CAP ",sizeof tag);
            fmt_int(tag+4,(int32_t)nb);
            str_cpy(tag+str_len(tag),"B",sizeof tag-str_len(tag));
            cv_text(chorus_compact?7:69,BY-1,&AF_S,tag,T_MID);
        }
    } else {
#endif
        uxl_text_c(120, 77, &AF_S, b, uxl.cap_view ? T_ACCENT : T_MID);
        if (v.full) {
            cv_frame(102, 146, 36, 14, T_TEXT);
            cv_text_on(106, 146, &AF_S, "FULL", T_TEXT, T_BG);
        } else if (st == 2u) /* original MIDI CAPTURE pause */
            uxl_text_c(120, 139, &AF_S, "PAUSE", T_MID);
#if (CARAVEL_STASIS2 && defined(CARAVEL_STASIS_SCOPE_V6) && CARAVEL_STASIS_SCOPE_V6) || (CARAVEL_UX_SHARED_PAGES && CARAVEL_UX_EVOLVE)
    }
#endif
    if (cap_gen[i] != g0)                                /* a write fell inside the frame: draw it again */
        ui.force = 1;
}
#endif
/* a title as a graph, 46 x 28 px: the envelope drawn, the part this arc sets bright (kind 0..3: ATK DEC SUS REL), or a sine
 * (kind 4: LFO RATE) */
#define UXL_GW 46
static void uxl_glyph(uint32_t kind, int32_t x, int32_t y, int hot)
{
    static const int8_t P[5][2] = {{0, 26}, {12, 0}, {24, 10}, {34, 10}, {45, 26}};
    uint16_t dim = T_LINE, on = hot ? T_ACCENT : T_TEXT;
    uint32_t i;
    int32_t t;
    if (kind == 4u) {
        int32_t px = 0, py = 13;
        for (i = 1; i < (uint32_t)UXL_GW; i++) {
            int32_t cy = 13 - (11 * uxl_sin((int32_t)(i * 720u / (uint32_t)UXL_GW)) + 128) / 256;
            for (t = 0; t < 3; t++)
                cv_line(x + px, y + py + t, x + (int32_t)i, y + cy + t, on);
            px = (int32_t)i;
            py = cy;
        }
        return;
    }
    for (i = 0; i < 4u; i++) {
        uint16_t c = i == kind ? on : dim;
        int32_t n = i == kind ? 3 : 1;
        for (t = 0; t < n; t++)
            cv_line(x + P[i][0], y + P[i][1] + t, x + P[i + 1][0], y + P[i + 1][1] + t, c);
        if (i == kind)
            for (t = 1; t < 3; t++)
                cv_line(x + P[i][0] + t, y + P[i][1], x + P[i + 1][0] + t, y + P[i + 1][1], c);
    }
}
#if CARAVEL_UX_EVOLVE
/* the EVOLVE groups: the verb's setup on the four arcs, the four verbs in the circle, the state in the row below */
#if CARAVEL_UX_SHARED_PAGES
/* Shared EVOLVE view: values/geometry are derived from the same real
 * descriptors, target catalog and runtime engines as their handlers. */
typedef struct { uint8_t family[FAM_COUNT], total,rnd,snap; } uxl_ev_targets_t;
static uint32_t uxl_ev_family(hp_ref_t r)
{
    if(r.kind==HP_LFO2||r.kind==HP_PAIR)return FAM_LFO;
    if(r.kind==HP_MACRO)return FAM_ENV;
    if(r.kind==HP_TRACK){
        uint32_t id=hp_tid(r);
        if(id==P_REV)return FAM_FX;  /* canonical MOVE v8 family, regardless of mixer alias */
        if(id>=P_E0||id==P_PAN||id==P_LEVEL||id==P_MUTE)return FAM_EDIT;
        if(id>=P_M1SRC&&id<P_M1SRC+3u*NMSLOT)return FAM_LFO;
#if CARAVEL_STASIS2
        if(id==P_SSEND||id==P_DRY)return FAM_FX;
#endif
    }
    for(uint32_t i=0;i<NPAGES;i++){
        const page_t *p=&PAGES[i];
        if((r.kind==HP_TRACK&&p->scope==SC_TRACK)||(r.kind==HP_GLOBAL&&p->scope==SC_GLOBAL))
            for(uint32_t k=0;k<4u;k++)
                if(p->id[k]!=255u&&p->id[k]==(r.kind==HP_TRACK?hp_tid(r):r.id))return p->fam;
    }
    return r.kind==HP_GLOBAL?FAM_GLO:FAM_EDIT;
}
static void uxl_ev_target_add(uxl_ev_targets_t *v,hp_ref_t seen[HP_ROWS*4u],hp_ref_t r,int scoped)
{
    if(!r.kind)return;
    for(uint32_t i=0;i<v->total;i++)if(uxl_ref_same(seen[i],r))return;
    if(v->total>=HP_ROWS*4u)return;
    seen[v->total++]=r;v->family[uxl_ev_family(r)]++;
    const param_desc_t *d=hp_desc(r);
    if(!scoped||!hp_rm_safe(r,d)||hp_rm_fm6_patch(r))return;
    int32_t n=hp_get(r);
    if(n<d->min||n>d->max)return;
    if(hp_rm_random_allowed(r,d))v->rnd++;
    if(hp_rm_snapshot_packable(r)&&(!hp_snap_own_kind(r)||r.track==song.sel))v->snap++;
}
static uxl_ev_targets_t uxl_ev_targets(void)
{
    uxl_ev_targets_t v={0};
    hp_ref_t seen[HP_ROWS*4u];
    uint32_t t=song.sel;
    if(uxl.uset&(1u<<t)){
        const hp_track_t *h=&hp.track[t];
        /* Scoped refs first: duplicates in another row must not hide a
         * valid member of the selected ROW. */
        for(uint32_t pass=0;pass<2u;pass++)
            for(uint32_t i=0;i<h->count&&i<HP_ROWS;i++){
                int scoped=hp_rm.scope!=HP_RM_ROW||i==h->active;
                if(scoped!=(pass==0u))continue;
                for(uint32_t k=0;k<4u;k++){
                    hp_ref_t r=h->cell[i][k];if(r.track==255u)r.track=(uint8_t)t;
                    uxl_ev_target_add(&v,seen,r,scoped);
                }
            }
    }else{
        for(uint32_t pass=0;pass<2u;pass++)
        for(uint32_t a=0;a<UXL_N;a++)for(uint32_t g=0;g<uxl_default_target_ng(a);g++){
            int scoped=hp_rm.scope!=HP_RM_ROW||(a==uxl.ev_a&&g==uxl.ev_g);
            if(scoped!=(pass==0u))continue;
            uxl_tg_t tg[4];uxl_legacy_group(a,g,tg);
            for(uint32_t k=0;k<4u;k++){
                hp_ref_t r=uxl_catalog_ref(t,&tg[k]);if(r.track==255u)r.track=(uint8_t)t;
                uxl_ev_target_add(&v,seen,r,scoped);
            }
        }
    }
    return v;
}
static void uxl_ev_summary(int32_t y)
{
    static const uint8_t fam[]={FAM_EDIT,FAM_ENV,FAM_LFO,FAM_FX,FAM_ARP,FAM_SCL,FAM_GLO};
    static const char *const labels[]={"EDIT","ENV","LFO","FX","ARP","SEL","GLO"};
    uxl_ev_targets_t v=uxl_ev_targets();
    char b[40];
    {   /* rule 5: the three counts are short bars (a full bar = 40 targets), the words stay; the family tiles show ticks */
        static const char *const lab[3]={"","RND","SNAP"};
        const uint32_t val[3]={v.total,v.rnd,v.snap};
        int32_t x=4+UXL_RING_INSET;
        for(uint32_t i=0;i<3u;i++){
            uint32_t w=val[i]>40u?40u:val[i];
            const char *t=i?lab[i]:(uxl.uset&(1u<<song.sel))?"SET":"DEFAULT";
            cv_text(x,y,&AF_S,t,T_TEXT);
            x+=text_w(&AF_S,t)+5;
            cv_rect(x,y+4,26,5,T_LINE);
            if(w)cv_rect(x,y+4,(int32_t)(w*26u/40u)+1,5,T_ACCENT);
            x+=26+10;
        }
    }
    for(uint32_t i=0;i<NELEM(fam);i++){
        int32_t x=4+UXL_RING_INSET+(int32_t)i*32;uint32_t n=v.family[fam[i]];
        /* TRACKS/HOME/other legacy refs without a separate canonical family
         * are counted with EDIT, never silently dropped. */
        if(!i)n+=v.family[FAM_HOME]+v.family[FAM_TRK]+v.family[FAM_SEQ]+v.family[FAM_SAVE];
        if(n)uxl_dc_outline(x,y+14,30,26,T_LINE,T_BG);
        uxl_text_c(x+15,y+14,&AF_S,labels[i],n?T_TEXT:T_DIM);
        for(uint32_t j=0;j<n&&j<8u;j++)cv_rect(x+3+(int32_t)j*3,y+29,2,6,T_ACCENT);   /* one tick per target, at most 8 */
    }
}
static int32_t uxl_ev_pos(const param_desc_t *d,int32_t n,int32_t width)
{
    if(!d||d->max<=d->min)return 0;
    return (clamp(n,d->min,d->max)-d->min)*width/(d->max-d->min);
}
static uint32_t uxl_ev_owned(void)
{
    uint32_t n=0;
    for(uint32_t i=0;i<hp_rm.count&&i<HP_RM_MAX;i++){
        const hp_rm_cell_t *c=&hp_rm.cell[i];
        n+=!c->released&&hp_rm_safe(c->ref,hp_desc(c->ref));
    }
    return n;
}
static void uxl_ev_cell_rail(const hp_rm_cell_t *c,int32_t y)
{
    const param_desc_t *d=hp_desc(c->ref);
    if(!d)return;
    cv_free_text(4+UXL_RING_INSET,y-8,&AF_S,d->label,T_TEXT,T_BG,55);
    int32_t a=68+uxl_ev_pos(d,c->from,144),b=68+uxl_ev_pos(d,hp_get(c->ref),144),z=68+uxl_ev_pos(d,c->to,144);
    cv_rect(68,y,145,1,T_LINE);
    cv_frame(a-3,y-4,7,9,T_MID);cv_rect(z-2,y-5,5,11,T_THEME);cv_rect(b-2,y-3,5,7,T_ACCENT);
    if(c->released)cv_text(220,y-8,&AF_S,"M",T_TEXT);
}
static void uxl_ev_rnd_body(void)
{
    char b[40];
    uxl_ev_summary(88);
    if(hp_rm.state==HP_RM_IDLE||!hp_rm.count)return;      /* rule 4: no "READY: D5 RANDOM" */
    uint32_t n=hp_rm.count>HP_RM_MAX?HP_RM_MAX:hp_rm.count;
    perf_format(b,sizeof b,"%s %u/%u %u%% %u SHOWN",hp_rm.state==HP_RM_DONE?"ORIG":hp_rm.state==HP_RM_FROZEN?"HOLD":"OWN",uxl_ev_owned(),n,hp_rm.phase*100u/65536u,n>2u?2u:n);
    cv_free_text(4+UXL_RING_INSET,130,&AF_S,b,T_TEXT,T_BG,232-2*UXL_RING_INSET);
    cv_text(4+UXL_RING_INSET,143,&AF_S,"FROM [ ]  NOW |  GOAL",T_MID);
    for(uint32_t i=0;i<n&&i<2u;i++)uxl_ev_cell_rail(&hp_rm.cell[i],161+(int32_t)i*15);
}
static void uxl_ev_jny_body(void)
{
    uxl_ev_summary(88);
    int32_t prev=-1;
    for(uint32_t i=0;i<4u;i++){
        int32_t x=34+(int32_t)i*57;
        int ok=hp_rm_snapshot_check(song.sel,i);
        if(ok>0){if(prev>=0)cv_rect(prev,149,x-prev,1,T_LINE);prev=x;}
        char b[12];perf_format(b,sizeof b,"S%u",i+1u);
        uint16_t c=ok>0?T_THEME:T_MID;
        if(i==(hp_j.on?hp_j.tgt:action_snap_slot))uxl_dc_outline(x-19,138,38,23,T_ACCENT,T_BG);
        if(ok>0)cv_rrect(x-17,140,34,19,UXL_DC_R,T_SURF,T_BG);
        uxl_dc_outline(x-17,140,34,19,c,ok>0?T_SURF:T_BG);uxl_text_c(x,141,&AF_S,b,c);
        if(ok<0)cv_text(x+12,140,&AF_S,"!",T_ACCENT);
        if(hp_j.on&&hp_j.phase&&i==hp_j.cur)cv_rect(x-6,162,12,2,T_ACCENT);
        {uint32_t cnt=hp_rm_snapshot_count(song.sel,i);if(cnt>32u)cnt=32u;   /* rule 5: the number of entries as a bar under the scene */
            cv_rect(x-15,166,30,3,T_LINE);if(cnt)cv_rect(x-15,166,(int32_t)(cnt*30u/32u)+1,3,T_TEXT);}
    }
    char b[40];
    if(hp_j.on){
        const char *state=hp_j.paused?"PAUSED":hp_j.held?"HELD":hp_j.tp&&!song.playing?"WAIT PLAY":hp_j.phase?"REST":"LEG";
        uint32_t pending=hp_j.set[0]||hp_j.set[1]||hp_j.set[2]||hp_j.set[3];
        perf_format(b,sizeof b,"%s %s S%u%s",state,hp_j.rev?"<":">",hp_j.tgt+1u,pending?" NEXT SET":"");
        cv_free_text(4+UXL_RING_INSET,130,&AF_S,b,T_TEXT,T_BG,232-2*UXL_RING_INSET);
        if(!hp_j.phase&&!hp_j.held){cv_rect(4+UXL_RING_INSET,178,232-2*UXL_RING_INSET,2,T_LINE);cv_rect(4+UXL_RING_INSET,178,(int32_t)(hp_rm.phase*(232u-2u*UXL_RING_INSET)/65536u),2,T_ACCENT);}
        else if(hp_j.phase){
            uint32_t elapsed=hp_j.paused||hp_j.held?0u:hp_j_time(fm1_ms)-hp_j.t0;
            uint32_t left=elapsed<hp_j.left?hp_j.left-elapsed:0u;
            uint32_t bar=hp_j_bar();
            perf_format(b,sizeof b,"REST %u BAR LEFT",bar?(left+bar-1u)/bar:0u);
            cv_free_text(4+UXL_RING_INSET,178,&AF_S,b,T_TEXT,T_BG,232-2*UXL_RING_INSET);
        }
    }                                                       /* rule 4: no "NEED 2 PLAYABLE SCENES" / "READY: D5 START": the dim scene tiles say it */
}
#if CARAVEL_ELASTIC_P1
static void uxl_ev_spring_body(int play,int page2)
{
    char b[40];int cur=uxl_el_cur();
    const char *mode=hp_el1.on?(uxl.el_bg&(1u<<song.sel))?"BG: TURNS PLAIN":"ARMED":"OFF";
    if(pair_member(TSEL))mode="PAIR: ARM BLOCKED";
    perf_format(b,sizeof b,"%s",mode);                      /* the four cells below count the springs */
    cv_free_text(4+UXL_RING_INSET,88,&AF_S,b,T_TEXT,T_BG,232-2*UXL_RING_INSET);
    for(uint32_t i=0;i<HP_ER_MAX;i++){
        int32_t x=4+UXL_RING_INSET+(int32_t)i*56;
        int valid=hp_el1.on&&(hp_er.valid&(1u<<i));
        const param_desc_t *d=valid?track_desc(TSEL,hp_er.id[i]):0;
        const hp_elastic_t *e=&hp_er.spring[i];
        const char *state=!valid?"FREE":e->paused||hp_el_row_held?"HOLD":hp_el_row_time[i].phase==1u?"PULL":hp_el_row_time[i].phase==2u?"RETURN":hp_el_row_time[i].phase==3u?"WAIT":"REST";
        uxl_dc_outline(x,105,54,31,cur==(int)i?T_ACCENT:T_LINE,T_BG);
        cv_free_text(x+2,106,&AF_S,d?d->label:"--",valid?T_TEXT:T_MID,T_BG,50);
        cv_free_text(x+2,120,&AF_S,state,valid?T_ACCENT:T_MID,T_BG,50);
    }
    if(play&&!page2&&cur>=0){
        const hp_elastic_t *e=&hp_er.spring[cur];
        const param_desc_t *d=track_desc(TSEL,hp_er.id[cur]);
        if(d){
            int32_t a=12+uxl_ev_pos(d,e->anchor,216);
            int32_t now=12+uxl_ev_pos(d,hp_elastic_p13_row_value(song.sel,(uint32_t)cur),216);
            int32_t range=hp_elastic_limit(e,hp_el_scfg[song.sel][cur]);
            int32_t lo=12+uxl_ev_pos(d,e->anchor-range,216),hi=12+uxl_ev_pos(d,e->anchor+range,216);
            cv_text(4+UXL_RING_INSET,140,&AF_S,"ANCHOR / SPRING / RANGE",T_TEXT);
            cv_rect(12,160,217,1,T_LINE);cv_rect(lo,158,hi-lo+1,5,T_MID);
            cv_frame(a-3,155,7,11,T_TEXT);cv_rect(now-2,155,5,11,T_ACCENT);
            cv_text(4+UXL_RING_INSET,170,&AF_S,"LIVE + NEXT SPRING",T_TEXT);
        }
    }
    (void)page2;                                            /* rule 4: no "NEXT SPRING TEMPLATE" / "ALL SPRINGS / TRACK" */
}
#endif
static int uxl_has_slash(const char *s){for(;*s;s++)if(*s=='/')return 1;return 0;}
static void uxl_ev_compact_body(uint32_t ev,int play,int page2,const char nm[4][16],const char val[4][24])
{
    uint32_t bank=UXL_EVB[ev];uint8_t old=action_bank;
    (void)page2;
    action_bank=(uint8_t)bank;
    for(uint32_t k=0;k<4u;k++){
        if(nm[k][0]=='-')continue;
        int32_t x=4+UXL_RING_INSET+(int32_t)(k&1u)*114,y=44+(int32_t)(k>>1)*22;
        char key[3]={'K',(char)('1'+k),0};
        int hotk=play?uxl.hot_t&&uxl.hot_k==k:ui.hot_t&&ui.hot_col==k;
        uint16_t c=hotk?T_ACCENT:T_TEXT;
        int32_t f;
#if CARAVEL_ELASTIC_P1
        if(bank==ACT_BANK_ELASTIC)f=uxl_el_arc_frac(k,page2,!play);else
#endif
        f=uxl_ev_frac(bank,k);
        if(c==T_ACCENT){cv_rrect(x,y,18,14,UXL_DC_R,c,T_BG);cv_text_on(x+1,y,&AF_S,key,T_INK,c);}   /* K tag: outline at rest, filled while turned */
        else{uxl_dc_outline(x,y,18,14,T_MID,T_BG);cv_text_on(x+1,y,&AF_S,key,T_TEXT,T_BG);}
        if(bank==0u&&k==2u&&!str_eq(nm[k],"SCOPE")){
            /* On a locked scope, its ROW/TRACK/ALL value identifies K3.
             * Give the directional restriction the full card width. */
            char label[32];
            perf_format(label,sizeof label,"%s %s",val[k],nm[k]+6);
            cv_free_text(x+20,y,&AF_S,label,c,T_BG,88);
        }else{
            int32_t w=text_w(&AF_S,nm[k]);
            if(w>47)w=47;
            cv_free_text(x+20,y,&AF_S,nm[k],c,T_BG,w+1);
            /* rule 5: a number the bar beside it already shows appears only while its knob is turned; words, ON/OFF and
             * discrete rates (1/4) stay */
            if(hotk||f<0||!((val[k][0]>='0'&&val[k][0]<='9')||val[k][0]=='-'||val[k][0]=='+')||uxl_has_slash(val[k]))
                cv_free_text(x+23+w,y,&AF_S,val[k],c,T_BG,87-w);
        }
        if(f>=0){cv_rect(x+20,y+16,88,2,T_LINE);cv_rect(x+20,y+16,clamp(f,0,76)*88/76,2,c);}
    }
    action_bank=old;
    if(bank==0u)uxl_ev_rnd_body();
    else if(bank==ACT_BANK_JOURNEY)uxl_ev_jny_body();
#if CARAVEL_ELASTIC_P1
    else if(bank==ACT_BANK_ELASTIC)uxl_ev_spring_body(play,page2);
#endif
    else if(ep.on){
        char b[28];perf_format(b,sizeof b,"T%u (A)     T%u (B)",ep.a+1u,ep.b+1u);
        uxl_text_c(120,105,&AF_M,b,T_TEXT);
        cv_rect(26,140,188,2,T_LINE);cv_rect(26,138,ep.base*188/32767,6,T_THEME);
        cv_frame(22+ep.base*188/32767,134,8,14,T_ACCENT);
        cv_text(4+UXL_RING_INSET,162,&AF_S,ep.motion?"MOTION ON":"MOTION OFF",T_TEXT);
    }else uxl_text_c(120,130,&AF_M,"NO ACTIVE PAIR",T_TEXT);
}
static uint32_t uxl_ev_runtime_sig(uint32_t ev)
{
    uint32_t s=hp_rm.phase>>8;
    uint32_t bank=UXL_EVB[ev];
    s=s*33u+hp_rm.state;s=s*33u+hp_rm.count;s=s*33u+uxl_ev_owned();
    for(uint32_t i=0;i<hp_rm.count&&i<2u;i++){
        const hp_rm_cell_t *c=&hp_rm.cell[i];
        s=s*33u+(uint32_t)c->from;s=s*33u+(uint32_t)c->to;s=s*33u+(uint32_t)hp_get(c->ref);s=s*33u+c->released;
    }
    if(bank==0u||bank==ACT_BANK_JOURNEY){
        uxl_ev_targets_t v=uxl_ev_targets();
        for(uint32_t i=0;i<FAM_COUNT;i++)s=s*33u+v.family[i];
        s=s*33u+v.rnd;s=s*33u+v.snap;
        for(uint32_t i=0;i<4u;i++){s=s*33u+hp_rm_snapshot_count(song.sel,i);s=s*33u+(uint32_t)hp_rm_snapshot_check(song.sel,i);s=s*33u+hp_j.set[i];}
        s=s*33u+hp_j.on;s=s*33u+hp_j.tgt;s=s*33u+hp_j.cur;s=s*33u+hp_j.rev;s=s*33u+hp_j.tp;s=s*33u+hp_j.scope;s=s*33u+hp_j.paused;s=s*33u+hp_j.held;s=s*33u+hp_j.phase;
    }
#if CARAVEL_ELASTIC_P1
    if(bank==ACT_BANK_ELASTIC){
        s=s*33u+hp_er.valid;s=s*33u+hp_er.last;s=s*33u+hp_el1.on;s=s*33u+hp_el_row_held;s=s*33u+hp_el_couple_live[song.sel];
        for(uint32_t i=0;i<HP_ER_MAX;i++)if(hp_er.valid&(1u<<i)){s=s*33u+hp_er.id[i];s=s*33u+(uint32_t)hp_er.spring[i].anchor;s=s*33u+(uint32_t)hp_elastic_p13_row_value(song.sel,i);s=s*33u+hp_el_row_time[i].phase;}
    }
#endif
    uint8_t old=action_bank;
    for(uint32_t k=0;k<4u;k++){char nm[16],val[24];uxl_ev_cap(bank,k,nm,val);s=str_hash(s,nm);s=str_hash(s,val);}
    action_bank=old;
    if(bank==ACT_BANK_JOURNEY&&hp_j.on&&hp_j.phase){
        uint32_t elapsed=hp_j.paused||hp_j.held?0u:hp_j_time(fm1_ms)-hp_j.t0;
        uint32_t left=elapsed<hp_j.left?hp_j.left-elapsed:0u,bar=hp_j_bar();
        s=s*33u+(bar?(left+bar-1u)/bar:0u);
    }
    return s;
}
/* During INTERACT the page remains the source of the four physical targets.
 * The temporary view replaces only the body, not the page or its state. */
/* A target can remain selected after its writer has released it, or be
 * driven by a previous set. Never infer ownership from membership dots. */
static const char *uxl_inter_writer(hp_ref_t r)
{
    if(!hp_desc(r))return "--";
    if(uxl_slot_held(r))return "MOM";
    uint32_t t=hp_owner(r);
    const int16_t *vp=0;
    if(r.kind==HP_TRACK&&t<NTRK&&hp_tid(r)<P_COUNT)vp=&trk[t].p[hp_tid(r)];
    else if(r.kind==HP_GLOBAL&&r.id<G_COUNT)vp=&song.g[r.id];
    if(vp)for(uint32_t i=0;i<mom.n;i++)if(mom.vp[i]==vp)return "MOM";
    for(uint32_t u=0;u<NTRK;u++){
        uint32_t state=hp_eng[u].state,n=hp_eng[u].count;
        if(state!=HP_RM_RANDOM&&state!=HP_RM_RETURN&&state!=HP_RM_RECALL&&state!=HP_RM_FROZEN)continue;
        if(n>HP_RM_MAX)n=HP_RM_MAX;
        for(uint32_t i=0;i<n;i++){
            const hp_rm_cell_t *c=&hp_eng[u].cell[i];
            if(c->released||!uxl_ref_same(c->ref,r))continue;
            return state==HP_RM_FROZEN?"HOLD":state==HP_RM_RETURN?"BACK":state==HP_RM_RECALL?"SCENE":"RND";
        }
    }
#if CARAVEL_ELASTIC_P1 && CARAVEL_ELASTIC_PLAYABLE
    if(r.kind==HP_TRACK&&t<NTRK){
        /* Published nonzero audio delta is a real writer, not merely an
         * armed/at-rest spring. Include background and coupled springs. */
        for(uint32_t k=0;k<HP_ER_MAX;k++){
            uint32_t w=hp_er_audio[t][k];
            if((w&HP_EL1_VALID)&&(w&65535u)&&((w>>24)&127u)==trk[t].engine&&((w>>16)&255u)==hp_tid(r))return "SPR";
        }
        uint32_t w=hp_el1_audio[t];
        if((w&HP_EL1_VALID)&&(w&65535u)&&((w>>24)&127u)==trk[t].engine&&((w>>16)&255u)==hp_tid(r))return "SPR";
    }
#endif
    return "--";
}
/* The dots remain membership; a separate, bounded line reports only
 * actual persistent writer ownership, indexed by the physical knob. */
static int uxl_writer_line(int play,char out[32])
{
    uxl_tg_t tg[4];
    out[0]=0;
    if((play&&(uxl.pv||uxl.lvl||uxl.cap_view||uxl_ev_group()>=0))||(!play&&ui.home))return 0;
    uint32_t n=play?uxl_group(uxl.area,uxl_group_now(),tg):0u;
    int mod_selector=play&&uxl_effective_shared_id()==UXL_MOD_ID;
    for(uint32_t k=0;k<4u;k++){
        hp_ref_t r;
        if(play){
            if(k>=n||(mod_selector&&k==0u)||!tg[k].kind||UXL_KSPECIAL(tg[k].kind)||uxl_hm_key_global(&tg[k]))continue;
            r=uxl_ref(&tg[k]);
        }else if(!uxl_inter_ref(k,&r))continue;
        const char *w=uxl_inter_writer(r);
        if(w[0]=='-')continue;
        if(str_eq(w,"BACK"))w="BCK";
        if(str_eq(w,"SCENE"))w="SCN";
        uint32_t at=str_len(out);
        perf_format(out+at,32u-at,"%s%u%s",at?" ":"W ",k+1u,w);
    }
    return out[0]!=0;
}
static void uxl_inter_body(void)
{
    uxl_ev_summary(40);
    for(uint32_t k=0;k<4u;k++){
        hp_ref_t r;int ok=uxl_inter_ref(k,&r);
        const param_desc_t *d=ok?hp_desc(r):0;
        int32_t x=4+(int32_t)(k&1u)*118,y=90+(int32_t)(k>>1)*36;
        char key[3]={'K',(char)('1'+k),0};
        int in=ok&&(uxl.uset&(1u<<song.sel))&&uxl_set_find(song.sel,r,0,0);
        cv_frame(x,y,114,32,in?T_ACCENT:T_LINE);
        cv_text(x+3,y+1,&AF_S,key,T_TEXT);
        cv_free_text(x+25,y+1,&AF_S,d?d->label:"NO TARGET",ok?T_TEXT:T_DIM,T_BG,85);
        cv_text(x+3,y+16,&AF_S,ok?(in?"IN SET":"OUT"):"--",in?T_ACCENT:T_MID);
        if(ok){
            char writer[16];
            perf_format(writer,sizeof writer,"W:%s",uxl_inter_writer(r));
            uxl_text_r(x+111,y+16,&AF_S,writer,T_TEXT);
        }
    }
    cv_text(4,170,&AF_S,"TURN + ADD / - REMOVE",T_TEXT);
    cv_text(4,188,&AF_S,(uxl.uset&(1u<<song.sel))?"LAST REMOVAL: DEFAULT":"FIRST + STARTS CUSTOM SET",T_MID);
    cv_rect(4,206,232,14,T_ACCENT);cv_text_on(8,206,&AF_S,"HOLD ARP: EXIT",T_INK,T_ACCENT);
}
static void uxl_inter_draw(void)
{
    cv_begin(240,120,T_BG);cv_bg=T_BG;cv_oy=-28;uxl_y0=28;
    uxl_inter_body();cv_oy=0;cv_blit(0,28);
    cv_begin(240,92,T_BG);cv_bg=T_BG;cv_oy=-148;uxl_y0=148;
    uxl_inter_body();cv_oy=0;cv_blit(0,148);
}
#endif
static void uxl_paint_evolve(uint32_t ev)
{
#if CARAVEL_UX_SHARED_PAGES
    if(!uxl_lfo_down()){
        char nm[4][16],val[4][24];uint8_t old=action_bank;
        for(uint32_t k=0;k<4u;k++)uxl_ev_cap(UXL_EVB[ev],k,nm[k],val[k]);
        action_bank=old;
        int page2=0;
#if CARAVEL_ELASTIC_P1
        page2=uxl_el_page2();
#endif
        uxl_ev_compact_body(ev,1,page2,nm,val);
        return;
    }
#endif
    uint32_t b = UXL_EVB[ev], k;
    for (k = 0; k < 4u; k++) {
        char nm[16], val[24];
        int32_t cx = (k & 1u) == 0u ? 4 + UXL_RING_INSET : 236 - UXL_RING_INSET, cy = k < 2u ? 46 : 150, f;
        int hot = uxl.hot_t && uxl.hot_k == k;
        uxl_ev_cap(b, k, nm, val);
        if (nm[0] == '-')
            continue;
        f = uxl_ev_frac(b, k);
        if (f >= 0)
            uxl_orbit_arc_f(k, f, b == 2u && k > 0u ? 38 : 0, hot);
        else
            uxl_orbit_arc_f(k, 0, 0, 0);
        if (cx < 120) {
            cv_text(cx, cy, &AF_M, nm, hot ? T_ACCENT : T_TEXT);
            cv_text(cx, cy + 21, &AF_S, val, uxl_hot(k));
        } else {
            uxl_text_r(cx, cy, &AF_M, nm, hot ? T_ACCENT : T_TEXT);
            uxl_text_r(cx, cy + 21, &AF_S, val, uxl_hot(k));
        }
    }
}
static void uxl_paint_ev_legend(uint32_t ev)    /* in the circle: the four verbs, numbered like the four lit keys (D5 E5 F5 G5) while LFO is held */
{
    uint32_t b = UXL_EVB[ev], i, ev_k = ev;
    int held = uxl_lfo_down();
    for (i = 0; i < 4u; i++) {
        char ln[20];
        static const char *const BN[4] = {"1 ", "2 ", "3 ", "4 "};
        uint32_t o = str_len(BN[i]);
        str_cpy(ln, BN[i], sizeof ln);
        str_cpy(ln + o, action_labels[b][i], sizeof ln - o);
#if CARAVEL_ELASTIC_P1
        if (b == ACT_BANK_ELASTIC && i == 1u)
            str_cpy(ln + o, uxl.el_bg & (1u << song.sel) ? "SPRING: BG" : "SPRING: ON", sizeof ln - o);
#endif
        uxl_text_c(120, 84 + (int32_t)i * 15, &AF_S, ln, held && (fm1_in.notes & (1u << action_keys[i])) ? T_ACCENT : T_TEXT);
    }
    {   /* the foot: LFO held; else which group a ROW means (RANDOM scope ROW, ELASTIC), else the hint */
        char ft[24];
        int row = (b == 0u && hp_rm.scope == HP_RM_ROW);
        if (held) {
            str_cpy(ft, "LFO: ", sizeof ft);
            str_cpy(ft + 5, UXL_EVNAME[ev_k], sizeof ft - 5u);
#if CARAVEL_ELASTIC_P1
        } else if (b == ACT_BANK_ELASTIC && hp_el1.on) {
            int cs = uxl_el_cur();
            const param_desc_t *cd = cs >= 0 ? track_desc(&trk[song.sel], hp_er.id[cs]) : 0;
            if (cd && !uxl_el_page2()) {
                str_cpy(ft, "LIVE ON ", sizeof ft);
                str_cpy(ft + 8, cd->label, sizeof ft - 8u);
            } else {
                str_cpy(ft, uxl_el_page2() ? "ALL SPRINGS" : (uxl.el_bg & (1u << song.sel)) ? "TURNS ARE PLAIN" : "TURN ANY KNOB", sizeof ft);
            }
#endif
        } else if (row && (uxl.uset & (1u << song.sel))) {   /* a set made by hand: ROW is the four added last */
            str_cpy(ft, "SET ", sizeof ft);
            fmt_int(ft + 4, (int32_t)uxl_set_count(song.sel));
            str_cpy(ft + str_len(ft), " ROW:LAST 4", sizeof ft - str_len(ft));
        } else if (row) {
#if CARAVEL_UX_SHARED_PAGES
            str_cpy(ft, "ROW LAST ", sizeof ft);
#else
            str_cpy(ft, "ROW ", sizeof ft);
#endif
            str_cpy(ft + str_len(ft), UXL_AREA[uxl.ev_a].name, sizeof ft - str_len(ft));
            if (uxl_legacy_area_ng(uxl.ev_a) > 1u) {
                uint32_t n = str_len(ft);
                ft[n] = ' ';
                ft[n + 1u] = (char)('A' + uxl.ev_g);
                ft[n + 2u] = 0;
            }
        } else {
            str_cpy(ft, b == 0u || b == ACT_BANK_JOURNEY ? "DOT = IN THE SET" : "HOLD LFO", sizeof ft);
        }
        uxl_text_c(120, 146, &AF_S, ft, held ? T_ACCENT : T_DIM);
    }
}
static void uxl_ev_status(uint32_t ev, char *o, uint32_t n)
{
    uint32_t b = UXL_EVB[ev];
    if (b == 0u) {
        static const char *const W[] = {"READY", "MORPHING", "FROZEN", "RETURN", "READY", "GO SNAP"};
        str_cpy(o, "RANDOM ", n);
        str_cpy(o + 7, hp_rm.state < 6u ? W[hp_rm.state] : "", n - 7u);
    } else if (b == ACT_BANK_JOURNEY) {
        str_cpy(o, !hp_j.on ? "JOURNEY OFF" : hp_j.paused ? "JOURNEY PAUSED" : hp_j.phase ? "JOURNEY REST" : "JOURNEY LEG", n);
        if (hp_j.on && n > 20u)
            str_cpy(o + str_len(o), hp_j.rev ? " <" : " >", n - str_len(o));
#if CARAVEL_ELASTIC_P1
    } else if (b == ACT_BANK_ELASTIC) {
        if (!hp_el1.on)
            str_cpy(o, "ELASTIC OFF: A1 ARMS", n);
        else
            perf_format(o, n, "ELASTIC %u/4 SPRINGS%s%s", hp_er_count(&hp_er), (uxl.el_bg & (1u << song.sel)) ? " BG" : "", hp_el_row_held ? " HOLD" : "");
#endif
    } else {
        if (ep.on)
            perf_format(o, n, "PAIR T%u+T%u", ep.a + 1u, ep.b + 1u);
        else
            str_cpy(o, "NO PAIR", n);
    }
}
static void uxl_paint_ev_row(uint32_t ev, int32_t y)       /* the row under the circle: the state, and the four snapshots of RANDOM and JOURNEY */
{
    char st[32];
    uint32_t b = UXL_EVB[ev], i;
    uxl_ev_status(ev, st, sizeof st);
    if (b == 0u || b == ACT_BANK_JOURNEY || b == ACT_BANK_ELASTIC || ep.on)       /* (no pair: the page already says NO PAIR, once per view) */
        cv_free_text(4 + UXL_RING_INSET, y, &AF_S, st, T_TEXT, T_BG, b == 0u || b == ACT_BANK_JOURNEY ? 168 : 232 - 3 * UXL_RING_INSET);
#if CARAVEL_UX_SHARED_PAGES
    if(!uxl_lfo_down())return;   /* the status row only (the HOLD chip of the page names the gesture) */
#endif
    if (b == 0u || b == ACT_BANK_JOURNEY)
        for (i = 0; i < 4u; i++) {
            int32_t x = 178 - (UXL_RING_INSET * 3) / 2 + (int32_t)i * 15;
            uint32_t sel = b == 0u ? action_snap_slot : hp_j.cur;
            if (hp_rm_snapshot_count(song.sel, i))
                cv_rect(x, 199, 10, 10, T_TEXT);
            else
                cv_frame(x, 199, 10, 10, T_MID);
            if (i == sel)
                cv_frame(x - 2, 197, 14, 14, T_ACCENT);
        }
}
#endif
#if CARAVEL_UX_EVOLVE
/* ------------------------------------------------- the BUILD pages (LFO family) */
static uint32_t uxl_evp_idx(void)                 /* RANDOM 0, JOURNEY 1, SPRING 2, SPRINGS 3 */
{
    uint32_t i, n = 0;
    for (i = 0; i < NPAGES; i++)
        if (PAGES[i].graph == GR_EVOLVE) {
            if (&PAGES[i] == cur_page())
                return n;
            n++;
        }
    return 0;
}
static void uxl_evp_cap(uint32_t pg, uint32_t k, char *nm, char *val)
{
    str_cpy(nm, "--", 16);
    str_cpy(val, "--", 24);
    if (pg == 0u) {                                 /* BARS DEPTH SCOPE SHAPE */
        action_bank = 0;
        action_setup_caption(k, nm, val);
    } else if (pg == 1u) {                          /* SCOPE TRANSP WAIT */
        if (k < 2u) {
            action_bank = ACT_BANK_JOURNEY;
            action_setup_caption(k, nm, val);
        } else if (k == 2u) {
            str_cpy(nm, "WAIT", 16);
            perf_format(val, 24, "%u BAR", hp_j_waits[hp_j.wait]);
        }
    }
#if CARAVEL_ELASTIC_P1
    else if (pg == 2u) {                            /* what a new spring starts with: PULL RETURN RANGE BOUNCE */
        uxl_el_cap_ex(k, nm, val, 0, 1);
    } else {                                        /* the track's: COUPLE REFLECT SEED */
        uxl_el_cap_ex(k, nm, val, 1, 1);
    }
#endif
}
static void uxl_evp_knob(uint32_t slot, int32_t steps)
{
    uint32_t pg = uxl_evp_idx();
    if (!steps)
        return;
    if (pg == 0u) {
        action_bank = 0;
        action_setup_turn(slot, steps);
    } else if (pg == 1u) {
        if (slot < 2u) {
            action_bank = ACT_BANK_JOURNEY;
            action_setup_turn(slot, steps);
        } else if (slot == 2u) {
#if CARAVEL_UX_SHARED_PAGES
            uxl_ev_setup_turn(ACT_BANK_JOURNEY,slot,steps);
#else
            hp_j_set_wait((uint32_t)clamp((int32_t)hp_j.wait + (steps > 0 ? 1 : -1), 0, 5));
#endif
        }
    }
#if CARAVEL_ELASTIC_P1
    else {
        uxl_el_setup_turn_ex(slot, steps, pg == 3u, 1);
    }
#endif
    ui.force = 1;
}
/* RANDOM, JOURNEY, SPRING START, ALL SPRINGS in PLAY's manner: the page's four values at the corners of the ring, the state in the middle (and,
 * for RANDOM and JOURNEY, the track's four snapshot slots as dots: amber = a snapshot is there, a grey ring = empty, a ring round it = the
 * chosen one), the hints under it. The page's own data (uxl_evp_cap, uxl_ev_status): only the drawing is new; it draws when something changed. */
#if UXL_SPACE_PLAY_B
static void uxl_build_verb_columns(uint32_t pg, const char nm[4][16], const char val[4][24], const char *st);
#endif
static void uxl_ev_ring_paint(uint32_t pg, const char nm[4][16], const char val[4][24], const char *st)
{
#if CARAVEL_UX_SHARED_PAGES
    uint32_t ev=pg>2u?2u:pg;
    (void)st;
    uxl_ev_compact_body(ev,0,pg==3u,nm,val);
    if(pg<2u&&uxl.inter)cv_text(4+UXL_RING_INSET,192,&AF_S,"HOLD ARP: DONE",T_TEXT);   /* only the way out of target selection stays (rule 4) */
#else
    static const char *const H1[4] = {"LIVE IN PLAY: BARS, DEPTH", "LIVE IN PLAY: A1-A4, WAIT", "A NEW SPRING STARTS WITH THESE", "FOR EVERY SPRING OF THE TRACK"};
    static const char *const H2[4] = {"DOT ON A CARD = IN THE SET", "MOVE C: HOLD LFO + D5 E5 F5 G5", "EACH ONE HAS ITS OWN IN PLAY (MOVE D)", "COUPLE ALSO ON MOVE D, A4 HELD"};
    static const int16_t START[4] = {277, 7, 187, 97};
    uint32_t k, i;
    char f[32];
    cv_rect(0, 0, 240, 240, T_BG);
#if UXL_SPACE_PLAY_B
    uxl_build_verb_columns(pg, nm, val, st);
    return;
#endif
    for (k = 0; k < 4u; k++) {
        int32_t f = -1;
#if CARAVEL_ELASTIC_P1
        if (pg >= 2u)
            f = uxl_el_arc_frac(k, pg == 3u, 1);
#endif
        if (f >= 0)
            uxl_orbit_arc_f(k, f, 0, 0);
        else
            uxl_ring(120, 116, 58, 71, START[k], START[k] + 76, 0, 0, T_LINE, T_LINE);
    }
    for (k = 0; k < 4u; k++) {
        int32_t cx = (k & 1u) == 0u ? 4 + UXL_RING_INSET : 236 - UXL_RING_INSET, cy = k < 2u ? 46 : 150;
        if (nm[k][0] == '-')
            continue;
        if (cx < 120) {
            cv_text(cx, cy, &AF_M, nm[k], T_TEXT);
            cv_text(cx, cy + 21, &AF_M, val[k], T_TEXT);          /* (the value: as big and as bright as the name, owner 2026-12-05) */
        } else {
            uxl_text_r(cx, cy, &AF_M, nm[k], T_TEXT);
            uxl_text_r(cx, cy + 21, &AF_M, val[k], T_TEXT);
        }
    }
    {   /* the state in the middle: one line, or two when it has a colon ("ELASTIC OFF: A1 ARMS") */
        char l1[40];
        const char *c = st;
        uint32_t n = 0;
        while (c[n] && c[n] != ':')
            n++;
        if (c[n] == ':' && n < sizeof l1) {
            memcpy(l1, st, n);
            l1[n] = 0;
            text_fit(f, sizeof f, l1, &AF_M, 104);
            uxl_text_c(120, 92, &AF_M, f, T_TEXT);
            text_fit(f, sizeof f, st + n + 2u, &AF_S, 104);
            uxl_text_c(120, 114, &AF_S, f, T_TEXT);
        } else {
            text_fit(f, sizeof f, st, text_w(&AF_M, st) <= 104 ? &AF_M : &AF_S, 104);
            uxl_text_c(120, pg < 2u ? 98 : 108, text_w(&AF_M, st) <= 104 ? &AF_M : &AF_S, f, T_TEXT);
        }
    }
    if (pg < 2u) {
        uint32_t sel = pg == 0u ? action_snap_slot : hp_j.cur;
        for (i = 0; i < 4u; i++) {
            int32_t x = 120 + ((int32_t)i * 2 - 3) * 9, y = 130;
            if (i == sel)
                cv_rrect(x - 7, y - 7, 14, 14, 7, T_ACCENT, T_BG);
            if (hp_rm_snapshot_count(song.sel, i)) {
                cv_rrect(x - 5, y - 5, 10, 10, 5, T_THEME, T_BG);
            } else {
                cv_rrect(x - 5, y - 5, 10, 10, 5, T_MID, T_BG);
                cv_rrect(x - 3, y - 3, 6, 6, 3, T_BG, T_MID);
            }
        }
    }
    text_fit(f, sizeof f, H1[pg], &AF_S, 226);
    cv_text(8, 192, &AF_S, f, T_TEXT);
    if (pg < 2u) {
        cv_text(8, 206, &AF_S, uxl.inter ? "HOLD ARP: DONE" : "SELECT TARGETS: HOLD ARP", uxl.inter ? T_ACCENT : T_TEXT);
        text_fit(f, sizeof f, H2[pg], &AF_S, 226);
        cv_text(8, 220, &AF_S, f, T_TEXT);
    } else {
        text_fit(f, sizeof f, H2[pg], &AF_S, 226);
        cv_text(8, 206, &AF_S, f, T_TEXT);
    }
#endif
}
/* HELP ON, BUILD pages without a footer (draw_foot returns early for them): the page's hint over the bottom band
 * while help_t runs. Part of the page's own lower strip and signature, so no second LCD transfer. A status message
 * has priority. Gated: flag-OFF builds stay as they were. */
#if CARAVEL_UX_SHARED_PAGES
#define UXL_HELP_Y 218
static const char *uxl_help_line(void)
{
    int msg = ui.msg_t != 0;
#if CARAVEL_UX_BUILD_FX_PLAY_STYLE
    if (msg && !ui.home && cur_page()->fam == FAM_FX && str_eq(ui.msg, "HOLD [FX] QUICK") && !str_eq(cur_page()->title, "FX"))
        msg = 0;                                        /* (not shown here: uxl_build_mark) */
#endif
    return ui.help_t && !ui.ml.on && !msg ? help_page() : 0;
}
static void uxl_help_paint(void)                        /* into the lower strip (cv_oy set) */
{
    const char *h = uxl_help_line();
    if (h) {
        cv_rect(0, UXL_HELP_Y, 240, 240 - UXL_HELP_Y, T_BG);
        help_row(h, UXL_HELP_Y + 3);
    }
}
static uint32_t uxl_help_sig(void)
{
    const char *h = uxl_help_line();
    return h ? str_hash(0x4E1Bu, h) : 0u;
}
#endif
static void uxl_ev_cards(void)
{
    static char nm[4][16], val[4][24], st[40];
    static uint32_t last;
    uint32_t pg = uxl_evp_idx(), k, h = 2166136261u, i;
#if CARAVEL_UX_SHARED_PAGES
    uint8_t old=action_bank;
#endif
    for (k = 0; k < 4u; k++)
        uxl_evp_cap(pg, k, nm[k], val[k]);
#if CARAVEL_UX_SHARED_PAGES
    action_bank=old;
#endif
    uxl_ev_status(pg > 2u ? 2u : pg, st, sizeof st);
#if CARAVEL_UX_SHARED_PAGES
    for(k=0;k<4u;k++){
        h=str_hash(h,nm[k]);h=str_hash(h,val[k]);
    }
#else
    for (k = 0; k < 4u; k++)
        for (i = 0; nm[k][i] || val[k][i]; i++)
            h = (h ^ (uint8_t)(nm[k][i] ^ (val[k][i] << 3))) * 16777619u;
#endif
#if CARAVEL_UX_SHARED_PAGES
    h=h*33u+uxl_ev_runtime_sig(pg>2u?2u:pg)+(ui.hot_t?7u:0u)+ui.hot_col;
#endif
    for (i = 0; st[i]; i++)
        h = (h ^ (uint8_t)st[i]) * 16777619u;
    for (i = 0; i < 4u; i++)
        h = (h ^ (hp_rm_snapshot_count(song.sel, i) ? 1u : 0u)) * 16777619u;
    h = (h ^ (pg == 0u ? action_snap_slot : hp_j.cur) ^ ((uint32_t)uxl.inter << 4) ^ (pg << 8)) * 16777619u;
#if CARAVEL_UX_SHARED_PAGES
    h ^= uxl_help_sig();
#endif
    if (!ui.force && h == last)
        return;
    last = h;
    cv_begin(240, 120, T_BG);
    cv_bg = T_BG;
    cv_oy = -28;
    uxl_y0 = 28;
    uxl_ev_ring_paint(pg, (const char (*)[16])nm, (const char (*)[24])val, st);
    cv_oy = 0;
    cv_blit(0, 28);
    cv_begin(240, 92, T_BG);
    cv_bg = T_BG;
    cv_oy = -148;
    uxl_y0 = 148;
    uxl_ev_ring_paint(pg, (const char (*)[16])nm, (const char (*)[24])val, st);
#if CARAVEL_UX_SHARED_PAGES
    uxl_help_paint();
#endif
    cv_oy = 0;
    cv_blit(0, 148);
}
static void uxl_ev_graph(void)                       /* (the whole page is drawn by uxl_ev_cards) */
{
}
#endif
/* HOME's pill: the HOME keycap and what holding it does, on the theme colour (BUILD's overview and PLAY's LEVELS screen) */
static void uxl_hold_pill(int32_t y, int32_t h, const char *word)
{
    int32_t w = kc_w(KC_HOME) + 8 + text_w(&AF_M, word), x = 120 - w / 2;
    cv_rrect(4, y, 232, h, 10, T_THEME, T_BG);
    x = cv_keycap(x, y + (h - KC_H) / 2, KC_HOME, T_INK, T_THEME, T_THEME);
    cv_text_on(x + 8, y + (h - 16) / 2, &AF_M, word, T_INK, T_THEME);
}
/* PLAY, HOME tapped: the two levels and how to switch (any input closes it) */
#if UXL_SPACE_PLAY_B
/* The LEVELS screen with the sets of pages (the 2026-12 PLAY / BUILD redesign plan): PLAY and BUILD as flat cards,
 * the card "PAGES IN PLAY" below, K1-K4 pick the set. */
static void uxl_paint_levels(void)
{
    int32_t r;
    cv_rrect(4, 3, 50, 19, 5, T_ACCENT, T_BG);
    cv_text_on(11, 4, &AF_M, "PLAY", T_INK, T_ACCENT);
    cv_text(64, 5, &AF_M, "TWO LEVELS", T_TEXT);
    cv_rrect(4, 28, 232, 38, 8, T_SURF, T_BG);                       /* PLAY: here */
    cv_rrect(12, 32, 50, 19, 5, T_ACCENT, T_SURF);
    cv_text_on(19, 33, &AF_M, "PLAY", T_INK, T_ACCENT);
    cv_text(72, 33, &AF_M, "YOU ARE HERE", T_ACCENT);
    cv_text(12, 52, &AF_S, "PERFORM: ARCS, LOOPS, EFFECTS", T_MID);
    cv_rrect(4, 69, 232, 38, 8, T_SURF, T_BG);                       /* BUILD */
    cv_rrect(12, 73, 70, 19, 5, T_TEXT, T_SURF);
    for (r = 0; r < 12; r++) {
        int32_t hw = (r * 6) / 11;
        cv_rect(21 - hw, 75 + r, 2 * hw + 1, 1, T_THEME);
    }
    cv_rect(21, 79, 1, 4, T_INK);
    cv_rect(21, 84, 1, 1, T_INK);
    cv_text_on(30, 74, &AF_M, "BUILD", T_INK, T_TEXT);
    cv_text(92, 74, &AF_M, "MAKE AND SAVE", T_TEXT);
    cv_text(12, 93, &AF_S, "SOUNDS, PAGES, PROJECTS", T_MID);
    uxl_pc_levels_sets(108, (int)pls_active(&play_sets));
    if (pls_editable(pls_active(&play_sets)) && ((play_sets.custom >> pls_active(&play_sets)) & 1u)) uxl_pc_levels_reset(108);
    uxl_hold_pill(180, 28, "HOLD 1 SECOND");
    uxl_text_c(120, 212, &AF_S, "SWITCHES BUILD AND PLAY", T_TEXT);
    uxl_text_c(120, 223, &AF_S, "K1-K4 PICK A SET  ANY KEY CLOSES", T_DIM);
}
#else
static void uxl_paint_levels(void)
{
    int32_t r;
    cv_rrect(4, 3, 50, 19, 5, T_ACCENT, T_BG);
    cv_text_on(11, 4, &AF_M, "PLAY", T_INK, T_ACCENT);
    cv_text(64, 5, &AF_M, "TWO LEVELS", T_TEXT);
    cv_rrect(4, 34, 232, 52, 8, T_SURF, T_BG);                       /* PLAY: here */
    cv_rrect(12, 42, 50, 19, 5, T_ACCENT, T_SURF);
    cv_text_on(19, 43, &AF_M, "PLAY", T_INK, T_ACCENT);
    cv_text(72, 43, &AF_M, "YOU ARE HERE", T_ACCENT);
    cv_text(12, 66, &AF_S, "PERFORM: ARCS, LOOPS, EFFECTS", T_MID);
    cv_rrect(4, 92, 232, 52, 8, T_SURF, T_BG);                       /* BUILD */
    cv_rrect(12, 100, 70, 19, 5, T_TEXT, T_SURF);
    for (r = 0; r < 12; r++) {
        int32_t hw = (r * 6) / 11;
        cv_rect(21 - hw, 102 + r, 2 * hw + 1, 1, T_THEME);
    }
    cv_rect(21, 106, 1, 4, T_INK);
    cv_rect(21, 111, 1, 1, T_INK);
    cv_text_on(30, 101, &AF_M, "BUILD", T_INK, T_TEXT);
    cv_text(92, 101, &AF_M, "MAKE AND SAVE", T_TEXT);
    cv_text(12, 124, &AF_S, "SOUNDS, PAGES, PROJECTS", T_MID);
    uxl_hold_pill(154, 36, "HOLD 1 SECOND");
    uxl_text_c(120, 197, &AF_S, "SWITCHES BUILD AND PLAY", T_TEXT);
    uxl_text_c(120, 218, &AF_S, "ANY KEY CLOSES THIS", T_DIM);
}
#endif
/* the LEVELS screen: any button (but HOME, whose tap closes it again, and whose hold switches), key or knob closes it; the turn is not passed on */
#if UXL_SPACE_PLAY_B
/* LEVELS, an edited MY set shown: OCT+ gives it its factory pages back (the key is taken, no octave). 1 = done. */
static int uxl_lvl_reset_key(uint32_t *pressed)
{
    unsigned set = pls_active(&play_sets);
    if (!uxl.lvl || !uxl.play || !((*pressed >> panel.btn[B_OCTUP]) & 1u) || !pls_editable(set)) return 0;
    *pressed &= ~(1u << panel.btn[B_OCTUP]);
    if (!pls_reset(&play_sets, set)) return 0;
    settings_save();
    uxl.lvl_t = fm1_ms;
    ui.force = 1;
    return 1;
}
#else
static int uxl_lvl_reset_key(uint32_t *pressed) { (void)pressed; return 0; }
#endif
static void uxl_lvl_poll(uint32_t pressed, uint32_t notes)
{
    uint32_t i;
    if (!uxl.lvl)
        return;
    if (!uxl.play || fm1_ms - uxl.lvl_t > 30000u) {
        uxl.lvl = 0;
        ui.force = 1;
        return;
    }
    if ((pressed & ~(1u << panel.btn[B_HOME])) || notes) {
        uxl.lvl = 0;
        ui.force = 1;
    }
    for (i = 0; i < NE; i++) {
        int32_t t = panel_enc(i);
        if (!t)
            continue;
#if UXL_SPACE_PLAY_B
        if (i >= EN_K1 && i <= EN_K4) {   /* K1-K4 pick the set; the screen stays open and its time starts again */
            if (pls_select(&play_sets, i - EN_K1))
                settings_save();
            uxl.lvl_t = fm1_ms;
            ui.force = 1;
            continue;
        }
#endif
        uxl.lvl = 0;
        ui.force = 1;
    }
}
#if CARAVEL_UX_SHARED_PAGES && CARAVEL_UX_EVOLVE
/* CHORUS shell: no permanent performance or track list. The existing
 * LFO action bank is only shown during its actual momentary gesture; else its
 * row says which pages SELECT turns through. */
static void uxl_chorus_play_footer(void)
{
#if UXL_SPACE_PLAY_B
    uxl_strip_play(UXL_STRIP_Y);
    if (uxl_lfo_down()) {       /* LFO held: the action keys, where every page has them */
        uint32_t bank=UXL_EVB[uxl.ev<UXL_EVN?uxl.ev:0u];
        const char *vb[4];
        int pr=-1;
        for(uint32_t i=0;i<4u;i++) {
            vb[i]=uxl_pc_word(uxl_ev_label(bank,i));
            if(pr<0&&(fm1_in.notes&(1u<<action_keys[i])))pr=(int)i;
        }
        uxl_pc_lit=uxl_ev_lit(bank);
        uxl_pc_hold_kb(68,"LFO",4,vb,1,0,pr);
        uxl_pc_lit=0u;
    }
#else
    if (uxl_lfo_down()) {
        uint32_t bank=UXL_EVB[uxl.ev<UXL_EVN?uxl.ev:0u];
        for(uint32_t i=0;i<4u;i++)
            cv_free_text(4+(int32_t)i*59,UXL_CHO_ACTION_Y,&AF_S,uxl_ev_label(bank,i),
                         (fm1_in.notes&(1u<<action_keys[i]))?T_ACCENT:T_TEXT,T_BG,55);
    } else uxl_strip_play(UXL_STRIP_Y);
#endif
    /* Globals G_CRATE/G_CDEPTH are excluded by hp_rm_safe and by the
     * track-only ELASTIC path. Do not suggest they are being modulated. */
    if(ui.msg_t && uxl_chorus_notice(ui.msg))
        cv_free_text(4,UXL_CHO_MESSAGE_Y - 5,&AF_M,ui.msg,T_TEXT,T_BG,232);   /* (60 cm rule: M) */
    else if(!ui.msg_t && uxl_start_help())
        cv_free_text(4,UXL_CHO_MESSAGE_Y,&AF_S,uxl_start_help()==1u?"HOME 1s: BUILD / REC+K1: LEN":UXL_LOOP_PAGE ? "SEQ: LOOP / FX HOLD: STASIS" : "SEQ700: CLEAR / FX HOLD: STASIS",T_TEXT,T_BG,232);
    else if(!ui.msg_t){
        char writer[32];if(uxl_writer_line(1,writer))cv_free_text(4,UXL_CHO_MESSAGE_Y,&AF_S,writer,T_TEXT,T_BG,232);
    }
}
#endif
/* PLAY: the status row (HARM, REVERB) sits right under the K tags, where the NO EFFECT frame is: the frame takes the row while it is
 * shown, as a message does (set by uxl_pcp_foot, checked and cleared by the status line at the end of the frame) */
static uint8_t uxl_noeff_row;
static uint32_t uxl_build_family(uint32_t fam, uint8_t list[NPAGES]);   /* (ui_play_pages.h: the EDIT page's FILTER hint) */
#include "ui_play_pages.h"
#if CARAVEL_UX_SHARED_PAGES && CARAVEL_UX_EVOLVE
/* A PLAY page outside the shared bodies has the strip too, unless the STASIS
 * scope is up: its MIDI note band and lower status row leave no free height. */
static int uxl_strip_play_ring(void)
{
#if CARAVEL_STASIS2 && defined(CARAVEL_STASIS_SCOPE_V6) && CARAVEL_STASIS_SCOPE_V6
    if(stviz_enabled())return 0;
#endif
    return !uxl.lvl && !uxl_chorus_frame_on && uxl_strip_play_has_current();
}
#endif
static void uxl_paint(void)
{
    uxl_tg_t tg[4];
    uint32_t k, n = uxl_group(uxl.area, uxl_group_now(), tg), g = uxl_group_now();
    const uxl_area_t *ar = &UXL_AREA[uxl.area];
    char b[16];
    const char *u;
#if CARAVEL_UX_EVOLVE
    int ev;
    ev = uxl_ev_group();
    if (ev >= 0)
        uxl.ev = (uint8_t)ev;
#endif
    if (uxl.lvl) {
        uxl_paint_levels();
        return;
    }
#if UXL_PCP
    const int pcp = UXL_B_STYLE && uxl.play && uxl_pcp_page(uxl.area, g);   /* the calm column layout */
#else
    const int pcp = 0;
#endif
    (void)pcp;
    uxl_paint_head();
#if CARAVEL_UX_SHARED_PAGES && CARAVEL_UX_EVOLVE
    if (uxl_chorus_frame_on) {
        uxl_chorus_body();
#if CARAVEL_UX_CAPTURE
        uxl_paint_widget();
#endif
        uxl_chorus_play_footer();
        return;
    }
#endif
#if CARAVEL_STASIS2
    if(uxl.area==UXL_SPACE && (g==2u||g==3u) && song.g[G_RTYPE]!=3u)
        uxl_text_c(120,116,&AF_S,"TANK: SET TYPE STASIS",T_MID);
#endif
#if CARAVEL_UX_EVOLVE
    if (ev >= 0
#if CARAVEL_UX_CAPTURE
        && !uxl.cap_view
#endif
#if UXL_PCP
        && !pcp
#endif
        )
        uxl_paint_evolve((uint32_t)ev);
#endif
    for (k = 0; k < 4u; k++) {                          /* the four arcs and their corners */
        hp_ref_t r;
        const param_desc_t *d;
#if CARAVEL_UX_CAPTURE
        if (uxl.cap_view || pcp)                        /* REC held: only K1 is shown, as the CAPTURE length (below); a column page draws its own */
            break;
#endif
        int32_t v, cx = (k & 1u) == 0u ? 4 + UXL_RING_INSET : 236 - UXL_RING_INSET, cy = k < 2u ? 46 : 150;
        const char *lab;
        int hot = uxl.hot_t && uxl.hot_k == k;
        uint32_t pth = 0;                               /* the way this parameter is on a path page (UXP_*): its sample line above the label */
        if (k >= n || !tg[k].kind)                      /* (EVOLVE groups have no targets: n is 0) */
            continue;
#if CARAVEL_STASIS2 && !FELUCCA_FM4
        if (uxl_path_page())
            pth = uxl_path_of(&tg[k]);
#endif
#if CARAVEL_STASIS_EXPAND
        if (tg[k].kind == UXL_KTONE) {
            v = song.g[G_RTYPE] == 3u ? stasis_tone : 64;
            d = &UXL_STTONE_DESC;
            uxl_orbit_arc(k, d, v, (hot ? UXL_ARC_HOT : 0) | UXL_ARC_G);
            if (song.g[G_RTYPE] == 3u) fmt_int(b, v);
            else str_cpy(b, "N/A", sizeof b);
            u = "";
            r = (hp_ref_t){0};
        } else
#endif
#if CARAVEL_STASIS2
        if (tg[k].kind == UXL_KSTASIS) {
            v = uxl_stasis_get(tg[k].id);
            d = uxl_stasis_desc(tg[k].id);
#if CARAVEL_UX_BUILD_FX_PLAY_STYLE
            /* SOURCE is a read-only status, never a pseudo-editable arc. */
            if(tg[k].id!=UXL_ST_STATE)
#endif
            uxl_orbit_arc(k,d,v,(hot ? UXL_ARC_HOT : 0)|UXL_ARC_G);
            if(song.g[G_RTYPE]!=3u)
                str_cpy(b,"N/A",sizeof b);
            else if(tg[k].id==UXL_ST_STATE)
#if CARAVEL_UX_BUILD_FX_PLAY_STYLE
                str_cpy(b,uxl_stasis_source_label(),sizeof b);
            else if(tg[k].id==UXL_ST_FEED || tg[k].id==UXL_ST_HALL)
                uxl_stasis_gain_fmt(b,sizeof b,v);
#else
                str_cpy(b,st.region_status==STREG_FILL?"FILL":
                         st.region_status==STREG_WAIT?"WAIT":
                         st.region_status==STREG_LIMIT?"LIMIT":"FIT",sizeof b);
#endif
#if defined(CARAVEL_STASIS_SCOPE_V6) && CARAVEL_STASIS_SCOPE_V6
            else if(tg[k].id==UXL_ST_POS || tg[k].id==UXL_ST_LENGTH)
                stviz_fmt_region_sec(b,sizeof b,tg[k].id==UXL_ST_LENGTH);
#endif
            else param_format(d,v,b,&u);
            u="";
            r=(hp_ref_t){0};
        } else
#endif
        if (tg[k].kind == UXL_KCHORD || tg[k].kind == UXL_KLEFT) {   /* PLAY HARM: the chord selector and the countdown */
            uxl_hc_t hc;
            static const param_desc_t CH = {"CHORD", F_INT, 0, 3, 0, 0, ""}, LF = {"LEFT", F_INT, 0, 16, 0, 0, ""};
            uxl_hc_get(&hc);
            if (tg[k].kind == UXL_KCHORD) {
                v = (int32_t)uxl_hc_target();
                d = &CH;
                if (hc.ok) {
                    char nm[12];
                    fmt_int(b, v + 1);
                    str_cpy(b + str_len(b), " ", sizeof b - str_len(b));
                    uxl_hc_name(nm, (uint32_t)v, sizeof nm);
                    str_cpy(b + str_len(b), nm, sizeof b - str_len(b));
                } else str_cpy(b, "OFF", sizeof b);
            } else {
                d = &LF;
                v = hc.ok ? (hc.hold ? 16 : hc.left > 16 ? 16 : hc.left) : 0;
                if (!hc.ok) str_cpy(b, "OFF", sizeof b);
                else if (hc.hold) str_cpy(b, "INF", sizeof b);
                else fmt_int(b, hc.left);
            }
            uxl_orbit_arc(k, d, v, (hot ? UXL_ARC_HOT : 0) | UXL_ARC_G);
            u = "";
            r = (hp_ref_t){0};
        } else
#if CARAVEL_FX_ARCH_V2 && CARAVEL_UX_SHARED_PAGES
        if(tg[k].kind==UXL_KFXA){
            d=fx_arch_ui_id_desc(tg[k].id);
            if(!d)continue;
            v=fx_arch_get(tg[k].id,fx_arch_ui_owner(tg[k].id,song.sel));
            uxl_orbit_arc(k,d,v,(hot?UXL_ARC_HOT:0)|(fx_arch_ui_local(tg[k].id)?0:UXL_ARC_G));
            param_format(d,v,b,&u);r=(hp_ref_t){0};
        } else
#endif
        if (tg[k].kind == UXL_KFILT) {                  /* per-track FILTER or the other live FX macros */
            v = uxl_fx_get(tg[k].id);
            d = tg[k].id == 0u ? &UXL_FILT_DESC : &UXL_FX_DESC;
            uxl_orbit_arc(k, d, v, hot ? UXL_ARC_HOT : 0);
            uxl_fx_text(tg[k].id, b, sizeof b);
            u = "";
            r = (hp_ref_t){0};
        } else {
        r = uxl_ref(&tg[k]);
        d = hp_desc(r);
        if (!d)
            continue;
        v = hp_get(r);
        if (uxl_hm_key_global(&tg[k]))                  /* the HARMONY key, not the track's */
            v = tg[k].id == P_ROOT ? (int32_t)harmony_key_root_eff() : (int32_t)harmony_key_scale_eff();
        uxl_orbit_arc(k, d, v, (hot ? UXL_ARC_HOT : 0) | (tg[k].kind == HP_GLOBAL || uxl_hm_key_global(&tg[k]) ? UXL_ARC_G : 0));
        param_format(d, v, b, &u);
        }
#if CARAVEL_UX_EVOLVE && CARAVEL_ELASTIC_P1
        if (hp_el1.on && hp_el_free_track[song.sel] && r.kind == HP_TRACK) {   /* a spring on this arc: where it is now */
            int sl = uxl_el_slot_of(song.sel, hp_tid(r));
            if (sl >= 0 && d->max > d->min) {
                int32_t live = hp_elastic_p13_row_value(song.sel, (uint32_t)sl);
                uxl_orbit_spring(k, (hp_get(r) - d->min) * 76 / (d->max - d->min), (live - d->min) * 76 / (d->max - d->min));
            }
        }
#endif
        lab = tg[k].kind == UXL_KFILT ? uxl_fxm_label(tg[k].id) : tg[k].lab ? tg[k].lab : d->label;
        if (uxl_hm_key_global(&tg[k])) lab = tg[k].id == P_ROOT ? "H ROOT" : "H SCL";
        {
            /* PLAY intentionally mixes TRACK and GLOBAL targets in one area. */
            int global = tg[k].kind == HP_GLOBAL || tg[k].kind == UXL_KTONE ||
#if CARAVEL_STASIS2
                         tg[k].kind == UXL_KSTASIS ||
#endif
                         tg[k].kind == UXL_KCHORD || tg[k].kind == UXL_KLEFT || uxl_hm_key_global(&tg[k]);
            int gl = uxl.area == UXL_SHAPE && g == 0u ? (int)k : uxl.area == UXL_MOVE && g == 0u && k == 0u ? 4 : -1;
            int32_t vy = gl >= 0 ? cy + 32 : cy + 21;
#if CARAVEL_STASIS2 && !FELUCCA_FM4
            if (pth) uxl_path_swatch(k, cx, cy);
#endif
            const char *bt = b;
#if UXL_SPACE_PLAY_B
            /* calm pages (owner 2026-12-02): a number is shown while its knob is turned, a named choice always */
            if (UXL_B_STYLE && !hot && d && d->fmt != F_ENUM && (tg[k].kind == HP_TRACK || tg[k].kind == HP_GLOBAL))
                bt = "";
#endif
            if (cx < 120) {
                if (gl >= 0) uxl_glyph((uint32_t)gl, cx, cy, hot); else cv_text(cx, cy, &AF_M, lab, hot ? T_ACCENT : global ? T_THEME : T_TEXT);
                cv_text(cx, vy, &AF_S, bt, tg[k].kind == UXL_KFILT && !tg[k].id && !tf_eff(TSEL) ? T_DIM : pth ? uxl_path_col(k) : uxl_hot(k));           /* the value smaller than the title: the arc shows it too */
#if CARAVEL_UX_EVOLVE
                if (uxl_morph_has(r)) cv_rrect(cx + text_w(&AF_S, bt) + 5, vy + 3, 6, 6, 2, T_THEME, T_BG);
#endif
            } else {
                if (gl >= 0) uxl_glyph((uint32_t)gl, cx - UXL_GW, cy, hot); else uxl_text_r(cx, cy, &AF_M, lab, hot ? T_ACCENT : global ? T_THEME : T_TEXT);
                uxl_text_r(cx, vy, &AF_S, bt, tg[k].kind == UXL_KFILT && !tg[k].id && !tf_eff(TSEL) ? T_DIM : pth ? uxl_path_col(k) : uxl_hot(k));
#if CARAVEL_UX_EVOLVE
                if (uxl_morph_has(r)) cv_rrect(cx - text_w(&AF_S, bt) - 11, vy + 3, 6, 6, 2, T_THEME, T_BG);
#endif
            }
        }
    }
#if CARAVEL_UX_EVOLVE
#if UXL_PCP
    if (pcp) uxl_pcp_body(tg, n, uxl.area, g);
    else
#endif
    if (ev >= 0) {
#if CARAVEL_UX_SHARED_PAGES
        if (uxl_lfo_down())uxl_paint_ev_legend((uint32_t)ev);
#else
        uxl_paint_ev_legend((uint32_t)ev);
#endif
    }
    else if (uxl_lfo_down()) uxl_paint_ev_legend(uxl.ev);   /* LFO held in any area: the verbs of the verb shown last */
    else
#endif
#if CARAVEL_UX_CAPTURE
    uxl_paint_widget();
#if CARAVEL_STASIS2 && defined(CARAVEL_STASIS_SCOPE_V6) && CARAVEL_STASIS_SCOPE_V6
    if(stviz_enabled() && !pcp) {
        stviz_paint(&stviz_frame,0,0);
#if CARAVEL_UX_BUILD_FX_PLAY_STYLE
        if(uxl.area==UXL_SPACE && (uxl_group_now()==0u || uxl_group_now()==4u)) stviz_sides(&stviz_frame);   /* SENDS and TANK: the signal path beside the ring */
#endif
    }
#endif
    if (uxl.area == UXL_HARM && !uxl.cap_view && !pcp)
        uxl_hc_paint_play();
#else
    if (uxl.area == UXL_HARM)
        uxl_hc_paint_play();
#endif
    if (UXL_PV) {                                       /* SAFE PREVIEW: the sound chosen: its name above the circle */
        char en[10], nm[16];
        uint32_t pk, pe = preset_at(uxl.pv_idx, &pk);
        int32_t w, x;
        if (pe == NENGINES) {
            str_cpy(en, "USER", sizeof en);
            up_name(pk, nm);
        } else {
            str_cpy(en, ENGINES[pe]->name, sizeof en);
            str_cpy(nm, ENGINES[pe]->presets[pk].name, sizeof nm);
        }
        w = text_w(&AF_S, en) + 8 + text_w(&AF_M, nm);
        x = 120 - w / 2;
        cv_text(x, 31, &AF_S, en, T_MID);
        cv_text(x + text_w(&AF_S, en) + 8, 27, &AF_M, nm, T_ACCENT);
        cv_rect(76, 80, 88, 76, T_BG);                  /* the circle's inside: the way to answer */
        uxl_text_c(120, 94, &AF_S, "PREVIEW", T_ACCENT);
        uxl_text_c(120, 112, &AF_S, "OCT+ LOAD", T_THEME);
        uxl_text_c(120, 128, &AF_S, "OCT- CANCEL", T_MID);
    }
#if CARAVEL_UX_CAPTURE && !UXL_PCP      /* with the column layout REC held shows its cards (uxl_pcp_rec) */
    else if (uxl.cap_view && !pcp) {                  /* REC held: owner LENGTH + post-CAPTURE QUANT */
        static const char *const Q[6] = {"OFF", "1/16", "1/8", "1/4", "1/2", "1/1"};
        uint32_t i, track = cap_selected(), on = cap_li[track], mode;
        char label[] = "T1 LENGTH", qlab[] = "T1 QUANT";
        cap_view_t cv;
        label[1] = qlab[1] = (char)('1' + track);
        cap_view(track, &cv);
        mode = cv.ln ? (uint32_t)cv.requested : 0u;
        if (mode > 5u) mode = 0u;
        uxl_orbit_arc_f(0, (int32_t)on * 76 / 5, 0, 1);
        uxl_orbit_arc_f(1, (int32_t)mode * 76 / 5, 0, 1);
        cv_text(4, 46, &AF_M, label, T_ACCENT);
        cv_text(127, 46, &AF_M, qlab, T_THEME);
        for (i = 0; i < 6u; i++) {
            char sb[3];
            int32_t x = 4 + (int32_t)i * 19;
            uint32_t bars = CAP_BARS[i];
            if (bars >= 10u) {
                sb[0] = (char)('0' + bars / 10u);
                sb[1] = (char)('0' + bars % 10u);
                sb[2] = 0;
            } else {
                sb[0] = (char)('0' + bars);
                sb[1] = 0;
            }
            if (i == on) {
                cv_rrect(x - 1, 66, 19, 16, 3, T_ACCENT, T_BG);
                cv_text_on(x + 2, 67, &AF_S, sb, T_INK, T_ACCENT);
            } else {
                cv_text(x + 2, 67, &AF_S, sb, cv.ln ? T_DIM : T_MID);
            }
        }
        cv_rrect(143, 64, 64, 22, 6, T_SURF, T_BG);
        uxl_text_c(175, 67, &AF_M, Q[mode], cv.ln ? T_THEME : T_DIM);
        if (!cv.ln)
            cv_text(139, 93, &AF_S, "NO LOOP", T_DIM);
        else if (cv.quant_pending)
            cv_text(130, 93, &AF_S, "NEXT LOOP", T_ACCENT);
        else if (cv.st == 2u)
            cv_text(130, 93, &AF_S, "PAUSED", T_MID);
    }
#endif
#if CARAVEL_UX_EVOLVE
    else if (uxl.hot_t && ev >= 0 && uxl.hot_k < 4u) {   /* EVOLVE: the setup just turned: its name and value */
        char nm[16], val[24], ln[44];
        uxl_ev_cap(UXL_EVB[ev], uxl.hot_k, nm, val);
        str_cpy(ln, nm, sizeof ln);
        str_cpy(ln + str_len(ln), " ", sizeof ln - str_len(ln));
        str_cpy(ln + str_len(ln), val, sizeof ln - str_len(ln));
        uxl_text_c(120, 27, &AF_M, ln, T_ACCENT);
    }
#endif
#if CARAVEL_STASIS_EXPAND
    else if (uxl.hot_t && !pcp && uxl.hot_k < n && tg[uxl.hot_k].kind == UXL_KTONE) {
        char ln[24] = "STASIS TONE ";
        fmt_int(ln + str_len(ln), stasis_tone);
        uxl_text_c(120, 27, &AF_M, ln, T_ACCENT);
    }
#endif
    else if (uxl.hot_t && !pcp && uxl.hot_k < n && (tg[uxl.hot_k].kind == UXL_KCHORD || tg[uxl.hot_k].kind == UXL_KLEFT)) {
        uxl_hc_t hc;
        char ln[28], nm[12];
        uxl_hc_get(&hc);
        if (tg[uxl.hot_k].kind == UXL_KCHORD) {
            str_cpy(ln, "CHORD ", sizeof ln);
            fmt_int(ln + str_len(ln), (int32_t)uxl_hc_target() + 1);
            str_cpy(ln + str_len(ln), " ", sizeof ln - str_len(ln));
            uxl_hc_name(nm, uxl_hc_target(), sizeof nm);
            str_cpy(ln + str_len(ln), nm, sizeof ln - str_len(ln));
        } else {
            str_cpy(ln, "LEFT ", sizeof ln);
            if (hc.hold) str_cpy(ln + 5, "INF", sizeof ln - 5u);
            else fmt_int(ln + 5, (int32_t)hc.left);
            str_cpy(ln + str_len(ln), " BARS", sizeof ln - str_len(ln));
        }
        uxl_text_c(120, 27, &AF_M, ln, T_ACCENT);
    }
    else if (uxl.hot_t && uxl.hot_k < n && tg[uxl.hot_k].kind == UXL_KFILT) {
        char ln[28];
        str_cpy(ln, uxl_fxm_label(tg[uxl.hot_k].id), sizeof ln);
        str_cpy(ln + str_len(ln), " ", sizeof ln - str_len(ln));
        uxl_fx_text(tg[uxl.hot_k].id, ln + str_len(ln), sizeof ln - str_len(ln));
        uxl_text_c(120, 27, &AF_M, ln, T_ACCENT);
    }
    else if (uxl.hot_t && !pcp && uxl.hot_k < n && tg[uxl.hot_k].kind) {   /* above the circle: the arc just turned, as a line */
        hp_ref_t r = uxl_ref(&tg[uxl.hot_k]);
        const param_desc_t *d = hp_desc(r);
        if (d) {
            char ln[28];
            param_format(d, hp_get(r), b, &u);
            str_cpy(ln, tg[uxl.hot_k].lab ? tg[uxl.hot_k].lab : d->label, sizeof ln);
            str_cpy(ln + str_len(ln), " ", sizeof ln - str_len(ln));
            str_cpy(ln + str_len(ln), b, sizeof ln - str_len(ln));
            if (u && u[0]) {
                str_cpy(ln + str_len(ln), " ", sizeof ln - str_len(ln));
                str_cpy(ln + str_len(ln), u, sizeof ln - str_len(ln));
            }
            uxl_text_c(120, 27, &AF_M, ln, T_ACCENT);
        }
    } else {                                            /* otherwise: the area, its group and the groups as dots */
        const char *gname;
#if CARAVEL_UX_SHARED_PAGES
        const uxl_shared_t *shared = uxl_shared_for_group(uxl.area, g);
#endif
#if UXL_BUILD_PAGE_SETS
        if (g >= UXL_EXTRA_BASE) gname = uxl_extra_name(g);
        else
#endif
#if CARAVEL_UX_SHARED_PAGES
        if (shared) gname = shared->title;
        else
#endif
            gname = ar->g[g].name;
#if CARAVEL_UX_EVOLVE
        if (ev >= 0) {
#if CARAVEL_UX_SHARED_PAGES && CARAVEL_ELASTIC_P1
            gname = ev==2&&uxl_el_page2()?"SPRINGS":UXL_EVNAME[ev];
#else
            gname = UXL_EVNAME[ev];
#endif
        }
#endif
        /* rule 3/7: one page name per view, no page dots (the strip below names the page and shows its place). Only without
         * the strip (one page, STASIS scope) the page name stays here. */
#if CARAVEL_UX_SHARED_PAGES && CARAVEL_UX_EVOLVE
        int named = !uxl_strip_play_ring();
#else
        int named = 1;
#endif
        int32_t wn = text_w(&AF_M, ar->name), wg = named ? text_w(&AF_S, gname) : 0;
        int32_t x = 120 - (wn + (named ? 8 + wg : 0)) / 2;
        cv_text(x, 27, &AF_M, ar->name, T_TEXT);
        if (named)
            cv_text(x + wn + 8, 31, &AF_S, gname, T_MID);
    }
#if !FELUCCA_FM4
    track_role_glyph(8, 30, harm_role(TSEL), T_TEXT);
#endif
#if !CARAVEL_UX_CAPTURE
#if CARAVEL_UX_SHARED_PAGES && CARAVEL_UX_EVOLVE
    if (!uxl_chorus_frame_on)
#endif
    uxl_text_c(120, 108, &AF_S, "NO CAPTURE", T_DIM);
#endif
    int strip=0;
    int32_t sy=198;                                     /* the status row in S */
#if CARAVEL_UX_SHARED_PAGES && CARAVEL_UX_EVOLVE
    /* PLAY ring pages (owner): the strip between the status row and the track list, nothing dropped */
    strip=uxl_strip_play_ring();
    if(strip){uxl_strip_play(UXL_STRIP_PLAY_Y);cv_oy-=UXL_STRIP_STATUS_UP;sy=UXL_STRIP_STATUS_S;}
#endif
    /* F9: messages never paint over MUTE/LOOP/REC. Free text is bounded. */
    int32_t footer_shift=0;
#if CARAVEL_STASIS2 && defined(CARAVEL_STASIS_SCOPE_V6) && CARAVEL_STASIS_SCOPE_V6
    if (stviz_enabled()) footer_shift=5;
#endif
    sy += footer_shift;
    if (ui.msg_t)
        cv_free_text(4 + UXL_RING_INSET, (strip ? 192 : 196)+footer_shift, &AF_M, ui.msg, T_TEXT, T_BG, 232 - 2 * UXL_RING_INSET);   /* (60 cm rule: M;
                                                         * its 19 rows end over the page strip's row) */
    else if (uxl_noeff_row) uxl_noeff_row = 0;                  /* a NO EFFECT frame is drawn in this row (uxl_pcp_foot) */
    else if (uxl_start_help())
        cv_free_text(4,sy,&AF_S,uxl_start_help()==1u ? "HOME 1s: BUILD / REC+K1: LEN" :
            UXL_LOOP_PAGE ? "SEQ: LOOP / FX HOLD: STASIS" : "SEQ700: CLEAR / FX HOLD: STASIS",T_TEXT,T_BG,232);
#if CARAVEL_STASIS2 && !FELUCCA_FM4 && CARAVEL_UX_BUILD_FX_PLAY_STYLE && defined(CARAVEL_STASIS_SCOPE_V6) && CARAVEL_STASIS_SCOPE_V6
    else if (uxl_path_help())
        cv_free_text(4,sy,&AF_S,"MATCH LINE STYLES",T_TEXT,T_BG,232);
#endif
#if CARAVEL_UX_EVOLVE
    else if (ev >= 0)
        uxl_paint_ev_row((uint32_t)ev, sy - footer_shift);
#endif
    else {
        char hs[40];
        const char *pending = "";
#if CARAVEL_ACTION_BANKS
        static const char *const ACT[] = {"", " HOLD", " PREV", " NEXT", " RESET", " RESUME"};
        if (harmony_pending < NELEM(ACT)) pending = ACT[harmony_pending];
#endif
#if CARAVEL_ACTION_BANKS
        if (!pending[0] && harmony_hold) pending=" HOLD";
        if (!pending[0] && harmony_shift_pending) pending=" SHIFT";
#endif
        /* only what is happening (owner 2026-12-05: the grey "HARM OFF  REVERB DELAY" said nothing and was hard to read): the chord when
         * HARMONY runs, and RANDOM / JOURNEY / ELASTIC while one of them is on; nothing otherwise */
        hs[0] = 0;
        if (harmony_on) {
            char chord[12];harmony_card_name(harmony_chord_at(harmony_bar),chord,1);
            str_cpy(hs, "HARM ", sizeof hs);
            str_cpy(hs + str_len(hs), chord, sizeof hs - str_len(hs));
            str_cpy(hs + str_len(hs), pending, sizeof hs - str_len(hs));
        }
#if CARAVEL_UX_EVOLVE
        if (hp_rm.state == HP_RM_RANDOM || hp_rm.state == HP_RM_RETURN || hp_rm.state == HP_RM_RECALL)
            str_cpy(hs + str_len(hs), hs[0] ? "  RANDOM" : "RANDOM", sizeof hs - str_len(hs));
        else if (hp_j.on)
            str_cpy(hs + str_len(hs), hs[0] ? "  JOURNEY" : "JOURNEY", sizeof hs - str_len(hs));
#if CARAVEL_ELASTIC_P1
        else if (hp_el1.on)
            str_cpy(hs + str_len(hs), hs[0] ? "  ELASTIC" : "ELASTIC", sizeof hs - str_len(hs));
#endif
#endif
#if CARAVEL_UX_SHARED_PAGES && CARAVEL_UX_EVOLVE
        char writer[32];
        if(uxl_writer_line(1,writer))cv_free_text(4+UXL_RING_INSET,sy,&AF_S,writer,T_TEXT,T_BG,232-2*UXL_RING_INSET);
        else
#endif
        if (hs[0]) cv_free_text(4 + UXL_RING_INSET, sy, &AF_S, hs, T_TEXT, T_BG, 232 - 2 * UXL_RING_INSET);
    }
#if CARAVEL_UX_SHARED_PAGES && CARAVEL_UX_EVOLVE
    if(strip)cv_oy+=UXL_STRIP_STATUS_UP+UXL_STRIP_TRACKS_DOWN;
#endif
    /* (no track footer: the four tracks are the engine symbols in the PLAY header, uxl_set_head) */
#if CARAVEL_UX_SHARED_PAGES && CARAVEL_UX_EVOLVE
    if(strip)cv_oy-=UXL_STRIP_TRACKS_DOWN;
#endif
    /* (variant B, E53: no area chips - the lit key and the head already name the area; the two rows above stay) */
}
static uint32_t uxl_cap_sig(void)
{
#if CARAVEL_UX_CAPTURE
    cap_view_t v;
#if CARAVEL_STASIS2
    /* Keep the entire S0 tick change out of feature-off code generation.
     * A2 compares the complete legacy .bin byte-for-byte, not only size. */
    uint32_t phase_tick = perf_bars_q16 >> 11u;
    /* The STASIS SPACE pages do not need the MIDI capture ring repainted
     * every 1/32 bar: a 1/8-bar tick is <=8 Hz at the maximum 240 BPM.
     * Other PLAY pages and an open CAPTURE editor retain full resolution. */
    if (uxl.area == UXL_SPACE &&
#if defined(CARAVEL_STASIS_SCOPE_V6) && CARAVEL_STASIS_SCOPE_V6
        uxl_group_now() < 5u &&
#else
        uxl_group_now() >= 2u &&
#endif
        song.g[G_RTYPE] == 3u && !uxl.cap_view)
        phase_tick = perf_bars_q16 >> 13u;
#define UXL_CAP_PHASE_TICK phase_tick
#else
    /* Retain the exact legacy expression for A2 binary parity. */
#define UXL_CAP_PHASE_TICK (perf_bars_q16 >> 11)
#endif
    uint32_t i = cap_selected();
    cap_view(i, &v);
    /* The beat runs the note band. With nothing in it (no loop, no take, no recent note) it stands: else every PLAY page
     * went out whole 16 times a second while playing, and flickered. */
    const int moving = song.playing && (uxl.cap_view || v.st || v.ln ||
                                        (v.rn && cap_age(perf_bars_q16, cap_view_ring(&v, i, v.rn - 1u)->t) <= (uint32_t)CAP_BARS[cap_li[i]] << 12));
    return 7919u + (moving ? UXL_CAP_PHASE_TICK * 31u : 0u) +
           v.st * 17u + v.rn * 3u + v.ln * 13u + v.quant * 43u +
           v.requested * 79u + v.quant_pending * 97u +
           cap_li[cap_selected()] * 5u + (uint32_t)song.playing +
#if UXL_SPACE_PLAY_B
           v.full * 65537u +
#endif
           (uint32_t)uxl.cap_view * 977u;
#undef UXL_CAP_PHASE_TICK
#else
    return 0;
#endif
}
static uint32_t uxl_play_sig(void)
{
    uxl_tg_t tg[4];
    uint32_t k, s = uxl.area * 31u + uxl_group_now() * 7u + song.sel * 131u + (uxl.hot_t ? 17u : 0u) + uxl.hot_k + (uint32_t)song.playing * 3u +
                    (uint32_t)song.g[G_BPM] * 101u + (uint32_t)song.rec * 5u + (uint32_t)TSEL->p[P_MUTE] * 999u + (uint32_t)uxl.pv * 77u + (uint32_t)uxl.pv_idx * 3u + uxl_cap_sig() + (ui.msg_t ? str_hash(7u, ui.msg) : 0u);
    { char pn[16]; sound_name(TSEL, pn); s += str_hash(11u, pn) + TSEL->eng_req * 17u; }   /* (the sound named in the PLAY head) */
    s = s * 33u + uxl_start_help() + uxl.lvl * 977u;
#if UXL_PCP
    s = s * 33u + uxl_pcp_blink_sig() + (uint32_t)(ui.ly == LAYER_SCL) * 7u;
#endif
#if UXL_SPACE_PLAY_B
    s = s * 33u + pls_active(&play_sets);
#endif
#if CARAVEL_UX_SHARED_PAGES && CARAVEL_UX_EVOLVE
    {char writer[32];uxl_writer_line(1,writer);s=s*33u+str_hash(7u,writer);}
    uxl_chorus_frame_on=uxl_compact_play_body();
    {   /* what the page strip shows */
        uint8_t order[UXL_VIEW_CAP];
        for(uint32_t p=0,n=uxl_view_order(uxl.area,order);p<n;p++)s=s*33u+order[p];
    }
    if (uxl_chorus_frame_on) {
        s=s*33u+uxl_chorus_sig(1);
        s=s*33u+(uint32_t)perf_held+(uint32_t)perf_latched+(uint32_t)perf_kill;
        s=s*33u+!!uxl_lfo_down();
#if CARAVEL_ACTION_BANKS
        s=s*33u+harmony_shift_pending;
#endif
#if CARAVEL_UX_CAPTURE
        cap_view_t cap;
        cap_view(cap_selected(),&cap);
        s=s*33u+cap.full;
#endif
    }
#endif
#if !FELUCCA_FM4
    s = s * 33u + harm_role(TSEL);
#endif
#if CARAVEL_STASIS2 && !FELUCCA_FM4 && CARAVEL_UX_BUILD_FX_PLAY_STYLE && defined(CARAVEL_STASIS_SCOPE_V6) && CARAVEL_STASIS_SCOPE_V6
    s = s*33u+uxl_path_help();
#endif
    for(k=0;k<hcount();k++) s=s*33u+hroot_get(k)+hdur_get(k)*17u+hscale_get(k)*131u;
    s=s*33u+hcount();
    s = s * 33u + harmony_on + harmony_bar * 7u + (uint32_t)song.g[G_RTYPE] * 131u + uxl_hc_sig() * 977u;
#if CARAVEL_ACTION_BANKS
    s = s * 33u + harmony_pending + harmony_hold * 17u + (uint32_t)(int32_t)harmony_shift * 977u;
#endif
    for (k = 0; k < NTRK; k++) {
        s = s * 33u + trk[k].eng_req + trk[k].p[P_MUTE] * 17u;
#if CARAVEL_UX_CAPTURE
        s = s * 33u + uxl_cap_get(cap_owner(k), 0u) + uxl_cap_get(cap_owner(k), 1u) * 7u;
#endif
    }
#if CARAVEL_UX_EVOLVE
    {   /* EVOLVE: the buttons under LFO (the legend), the verbs' state, the snapshots */
#if CARAVEL_UX_SHARED_PAGES
        int ev=uxl_ev_group();
        if(ev>=0)s=s*33u+uxl_ev_runtime_sig((uint32_t)ev);
#endif
        s = s * 33u + uxl_lfo_down() + (fm1_in.notes & uxl_vk_mask());
        s = s * 33u + hp_rm.state * 7u + hp_j.on * 3u + hp_j.paused * 5u + hp_j.phase * 9u + hp_j.cur * 11u + hp_j.wait * 13u + action_snap_slot * 17u + uxl.el_bg * 19u + hp_rm.scope * 23u + hp_rm.shape * 29u + hp_rm.bars * 31u + hp_rm.depth * 37u;
        for (k = 0; k < HP_RM_SNAP_SLOTS; k++)
            s = s * 33u + hp_rm_snapshot_count(song.sel, k);
        s = s * 33u + (uint32_t)ep.on * 3u + (uint32_t)ep.base;
#if CARAVEL_ELASTIC_P1
        s = s * 33u + hp_el1.on * 3u + hp_er_count(&hp_er) * 5u + hp_el_row_held * 7u + hp_el_setup_page * 11u;
#endif
    }
#endif
    unsigned visible_targets = uxl_group(uxl.area, uxl_group_now(), tg);
    (void)visible_targets;
#if UXL_PCP && CARAVEL_ELASTIC_P1
    if (uxl.area == UXL_MOVE && (uxl_ev_group() == 2 || uxl_pcp_lfo()))
        s = s * 33u + uxl_pcp_spring_sig();
    if (uxl_pcp_page(uxl.area, uxl_group_now())) {
        for (k = 0; k < 4u; k++) {
            if (k >= visible_targets || !tg[k].kind) continue;
            hp_ref_t r = uxl_ref(&tg[k]);
            const param_desc_t *d = hp_desc(r);
            if (d) s = s * 33u + uxl_pcp_live(r, d);
        }
    }
#endif
    for (k = 0; k < 4u; k++)
        if (tg[k].kind == UXL_KTONE) {
            s = s * 16777619u + (uint32_t)stasis_tone + 7u;
#if CARAVEL_STASIS2
        } else if (tg[k].kind == UXL_KSTASIS) {
            /* Effective source length changes nearly every CTL while filling
             * and is not drawn on this PLAY page. Only the displayed REGION
             * state (FILL/WAIT/FIT/LIMIT) needs to invalidate a full frame.
             * V6 audio meters must have a separate bounded-update signature. */
            s = s * 16777619u + (uint32_t)uxl_stasis_get(tg[k].id)
                    + 17u * (uint32_t)tg[k].id + (uint32_t)st.region_status * 3u;
#if CARAVEL_UX_BUILD_FX_PLAY_STYLE
            if(tg[k].id==UXL_ST_STATE) s=s*33u+str_hash(7u,uxl_stasis_source_label());
#endif
#endif
#if CARAVEL_FX_ARCH_V2 && CARAVEL_UX_SHARED_PAGES
        } else if(tg[k].kind==UXL_KFXA){
            s=s*16777619u+(uint32_t)fx_arch_get(tg[k].id,fx_arch_ui_owner(tg[k].id,song.sel));
#endif
        } else if (tg[k].kind == UXL_KFILT) {
            s = s * 16777619u + (uint32_t)(tg[k].id ? (int32_t)perf_k[tg[k].id & 3u] : tf_eff(TSEL));
        } else if (tg[k].kind == UXL_KCHORD || tg[k].kind == UXL_KLEFT) {
            s = s * 16777619u + uxl_hc_sig() + uxl_hc_target() * 3u;
        } else if (tg[k].kind) {
            hp_ref_t r = uxl_ref(&tg[k]);
            s = s * 16777619u + (uint32_t)hp_get(r) + 7u * (uint32_t)(tg[k].id);
        }
#if CARAVEL_STASIS2 && !FELUCCA_FM4
    s = s * 33u + (uint32_t)TSEL->p[P_REV] * 3u + (uint32_t)TSEL->p[P_SSEND] * 5u + (uint32_t)mod_stasis.strength * 7u + (uint32_t)TSEL->p[P_CHOR] * 101u + song.sel;
#if CARAVEL_UX_BUILD_FX_PLAY_STYLE
    if (uxl_path_page()) {
        s = s*33u + uxl_stasis_source_state() + (uint32_t)st_hall_feed*11u + (uint32_t)st_hall_ret*13u + (uint32_t)TSEL->p[P_DRY]*17u;
        s = s*33u + uxl_path_gate_sig();
    }
#endif   /* the side columns' paths */
#endif
    return s;
}
static void uxl_paint_any(void)
{
    uxl_paint();
#if UXL_SPACE_PLAY_B && UXL_B_RAILS
    if(uxl_rails_page())uxl_b_rails_paint();
#endif
}
/* The header trembles while the master limiter works hard (owner 2026-12-06: the mix is too loud / overdriven). Read only: lim_env (fx.c) is
 * above its threshold by the limiter's own attack. Only the 28 header rows are painted again, about 16 times a second, shifted by up to 1 / 2 / 3 px
 * up or down (levels from 1.3x / 2x / 3x the threshold, which is 2.3 / 6 / 9.5 dB of gain reduction); the last frame after it is back in place.
 * Nothing runs while the limiter rests, and the page itself is never painted again for it. */
static uint8_t uxl_trem_lvl, uxl_trem_shown;
static uint32_t uxl_trem_ms, uxl_trem_seed;
static void uxl_tremor_tick(void)
{
    const uint32_t now = fm1_ms;
    unsigned lvl;
    int32_t env = lim_env;
    if ((uint32_t)(now - uxl_trem_ms) < 60u) return;
    uxl_trem_ms = now;
    lvl = env >= 3 * LIM_T ? 3u : env >= 2 * LIM_T ? 2u : env >= LIM_T + LIM_T / 3 ? 1u : 0u;
    if (lvl >= uxl_trem_lvl) uxl_trem_lvl = (uint8_t)lvl;
    else if (uxl_trem_lvl) uxl_trem_lvl--;                      /* three ticks to die away: the limiter's own release is about as long */
    if (!uxl_trem_lvl && !uxl_trem_shown) return;
    if (!uxl.play || uxl.lvl || uxl.pv || uxl.cap_view || ui.menu || ui.confirm || name_on() || ui.uboot || ui.layer) { uxl_trem_shown = 0; return; }
#if UXL_BUILD_PAGE_SETS
    const int extra = uxl_group_now() >= UXL_EXTRA_BASE;
    if (extra && (cur_page()->fam == FAM_SAVE || cur_page()->fam == FAM_SEQ)) { uxl_trem_shown = 0; return; }
#else
    const int extra = 0;
#endif
    uxl_trem_seed = uxl_trem_seed * 1664525u + 1013904223u;
    int32_t dy = uxl_trem_lvl ? (int32_t)((uxl_trem_seed >> 24) % (2u * uxl_trem_lvl + 1u)) - (int32_t)uxl_trem_lvl : 0;
    cv_begin(240, 28, T_BG); cv_bg = T_BG;
    cv_oy = dy; uxl_y0 = 0;
#if UXL_SPACE_PLAY_B
    if (extra) { uxl_set_head(0); uxl_head_transport(); }
    else
#endif
    uxl_paint_head();
    cv_oy = 0;
    cv_blit(0, 0);
    uxl_trem_shown = uxl_trem_lvl ? 1u : 0u;
}
#if UXL_LOOP_PAGE
#include "ui_loop_page.h"
#endif
/* the timers a drawn PLAY frame counts down */
static void uxl_play_timers(void)
{
    if (ui.msg_t && !--ui.msg_t && ui.msg2[0]) {
        str_cpy(ui.msg, ui.msg2, sizeof ui.msg);
        ui.msg2[0] = 0;
        ui.msg_t = 60;
    }
    if (uxl.cap_auto && !uxl.cap_view && --uxl.cap_auto == 0)
        ui.force = 1;
    if (uxl.hot_t) {
        uxl.hot_t--;
        if (!uxl.hot_t) ui.force = 1;
    }
    if (ui.bpm_t)
        ui.bpm_t--;
    ui.force = 0;           /* one forced repaint, not one per frame while the arc is hot (the K knobs lagged: 2 strips = ~80 ms of SPI per frame) */
}
static void uxl_draw_play(void)
{
    uxl_noeff_row = 0;
#if UXL_LOOP_PAGE
    {
        static uint8_t up;
        if (uxl_lp_here()) {
            if (!up) ui.force = 1;
            up = 1;
            uxl_chorus_frame_on = 0u;
            uxl_lp_draw();
            uxl_play_timers();
            return;
        }
        if (up) ui.force = 1;                           /* the page below paints all of itself again */
        up = 0;
    }
#endif
#if UXL_BUILD_PAGE_SETS
    if (!uxl.lvl && !uxl.pv && !uxl.cap_view && uxl_group_now() >= UXL_EXTRA_BASE) {
        uxl_extra_draw();
        return;
    }
#endif
#if CARAVEL_UX_SHARED_PAGES
    uxl_memo_begin();   /* everything up to the timers below only reads the projection's inputs */
#endif
#if CARAVEL_STASIS2 && !FELUCCA_FM4 && CARAVEL_UX_BUILD_FX_PLAY_STYLE && defined(CARAVEL_STASIS_SCOPE_V6) && CARAVEL_STASIS_SCOPE_V6
    uxl_path_hint_tick();
#endif
    uint32_t s = uxl_play_sig();
    const uint8_t rail_idle = !(ui.force || s != uxl.sig);
    (void)rail_idle;
    if (!rail_idle) {
        uxl.sig = s;
#if CARAVEL_STASIS2 && defined(CARAVEL_STASIS_SCOPE_V6) && CARAVEL_STASIS_SCOPE_V6
        if(stviz_enabled() && stviz_snapshot(&stviz_frame)){
            stviz_last=stviz_frame;
            stviz_has_last=1u;
        } else stviz_has_last=0u;
#endif
        cv_begin(240, 120, T_BG);
        cv_bg = T_BG;
        cv_oy = 0;
        uxl_y0 = 0;
        uxl_paint_any();
        cv_blit(0, 0);
        cv_begin(240, 120, T_BG);
        cv_bg = T_BG;
        cv_oy = -120;
        uxl_y0 = 120;
        uxl_paint_any();
        cv_oy = 0;
        cv_blit(0, 120);
#if CARAVEL_STASIS2 && defined(CARAVEL_STASIS_SCOPE_V6) && CARAVEL_STASIS_SCOPE_V6
        stviz_last_ms=fm1_ms;stviz_has_time=stviz_has_last;
#endif
    }
#if CARAVEL_STASIS2 && defined(CARAVEL_STASIS_SCOPE_V6) && CARAVEL_STASIS_SCOPE_V6
    else stviz_tick();
#endif
#if UXL_SPACE_PLAY_B && UXL_B_RAILS
    if(rail_idle)uxl_b_rails_tick();
#endif
#if CARAVEL_UX_SHARED_PAGES
    uxl_memo_end();
#endif
    uxl_play_timers();
}

/* BUILD's HOME: the four tracks, the selected one framed */
static void uxl_draw_overview(void)
{
    uint32_t t, sig = song.sel * 17u + (uint32_t)song.playing;
    char pn[16], nb[12];
    for (t = 0; t < NTRK; t++)
        sig = sig * 31u + (uint32_t)trk[t].p[P_MUTE] + (uint32_t)trk[t].eng_req * 7u + (uint32_t)trk[t].preset * 13u + (uint32_t)trk[t].p[P_LEVEL] * 3u;
#if CARAVEL_UX_EVOLVE
    for (t = 0; t < NTRK; t++) {
        sig = sig * 31u + hp_eng[t].state * 3u + hp_jn[t].on * 5u + (uint32_t)pair_member(&trk[t]) * 7u;
#if CARAVEL_ELASTIC_P1
        sig = sig * 31u + hp_el1_track[t].on * 11u;
#endif
#if CARAVEL_UX_CAPTURE
        sig = sig * 31u + uxl_cap_get(cap_owner(t), 0u) * 13u;
#endif
    }
#endif
    sig += ui.msg_t ? str_hash(7u, ui.msg) : 0u;
    draw_head();
    if (ui.force || sig != uxl.sig) {
        uxl.sig = sig;
        uint32_t half;
        for (half = 0; half < 2u; half++) {             /* two strips of two rows (the canvas is 124 rows high) */
            cv_begin(240, 84, T_BG);
            cv_bg = T_BG;
            for (t = half * 2u; t < half * 2u + 2u; t++) {
                const track_t *tr = &trk[t];
                const engine_t *e = ENGINES[tr->eng_req % NENGINES];
                int32_t y = (int32_t)(t - half * 2u) * 42;                 /* (the band starts at 28: the strip's rows 24..27 stay out of it; rows 42 apart: room for the HOME pill below) */
                int sel = t == song.sel;
                const uint16_t rb = sel ? T_SEL : T_SURF;       /* (the row's colour: its text blends against it) */
                cv_rrect(3, y, 234, 38, 6, rb, T_BG);
                nb[0] = 'T';
                nb[1] = (char)('1' + t);
                nb[2] = 0;
                cv_text_on(10, y + 10, &AF_M, nb, sel ? T_INK : T_THEME, rb);
                sound_name(tr, pn);
                cv_text_on(40, y + 2, &AF_M, e->name, sel ? T_INK : T_TEXT, rb);
                cv_text_on(40, y + 20, &AF_S, pn, sel ? T_INK : T_MID, rb);
                cv_rect(150, y + 28, 82, 5, sel ? T_MID : T_LINE);   /* (the selected card is orange: its bar needs a track of its own) */
                cv_rect(150, y + 28, 82 * tr->p[P_LEVEL] / 127, 5, tr->p[P_MUTE] ? T_DIM : sel ? T_INK : T_THEME);
                if (tr->p[P_MUTE]) {
                    cv_rrect(194, y + 3, 38, 17, 4, sel ? T_INK : T_TEXT, sel ? T_SEL : T_SURF);
                    cv_text_on(213 - text_w(&AF_S, "MUTE") / 2, y + 4, &AF_S, "MUTE", sel ? T_SEL : T_INK, sel ? T_INK : T_TEXT);
                }
#if CARAVEL_UX_EVOLVE
                {   /* what runs on the track: its loop, a morph, a journey, springs, a pair (E68) */
                    const char *tag[4];
                    uint32_t nt = 0, q;
#if CARAVEL_UX_CAPTURE
                    if (uxl_cap_get(cap_owner(t), 0u) == 1u) tag[nt++] = "LOOP";
#endif
                    if (hp_eng[t].state == HP_RM_RANDOM || hp_eng[t].state == HP_RM_RETURN || hp_eng[t].state == HP_RM_RECALL) tag[nt++] = "RND";
                    if (hp_jn[t].on) tag[nt++] = "JRN";
#if CARAVEL_ELASTIC_P1
                    if (hp_el1_track[t].on) tag[nt++] = "ELA";
#endif
                    if (pair_member(&trk[t])) tag[nt++] = "PAIR";
                    for (q = 0; q < nt && q < 3u; q++) {
                        int32_t tx = 150 + (int32_t)q * 29;
                        cv_rrect(tx, y + 5, 27, 13, 3, sel ? T_INK : T_THEME, sel ? T_SEL : T_SURF);
                        cv_text_on(tx + 13 - text_w(&AF_S, tag[q]) / 2, y + 4, &AF_S, tag[q], sel ? T_SEL : T_INK, sel ? T_INK : T_THEME);
                    }
                }
#endif
            }
            cv_blit(0, 28 + (int32_t)half * 84);
        }
        cv_begin(240, 44, T_BG);                          /* (from 196: the rows end there, no gap left to what a layer drew) */
        cv_bg = T_BG;
        uxl_hold_pill(4, 38, "HOLD 1 SECOND: PLAY");
        cv_blit(0, 196);
    }
    if (ui.msg_t && !--ui.msg_t && ui.msg2[0]) {
        str_cpy(ui.msg, ui.msg2, sizeof ui.msg);
        ui.msg2[0] = 0;
        ui.msg_t = 60;
    }
    if (ui.hot_t)
        ui.hot_t--;
    if (ui.bpm_t)
        ui.bpm_t--;
    ui.force = 0;
}

#if CARAVEL_UX_EVOLVE
/* ---------------------------------------------------------------------------------------------------- BUILD, layout C (E69) ---
 * The two-bank pages with plain cards (DK_PLAIN, DK_EDIT): the bank the knobs act on is four rounded cards in 2 x 2 (K1 K2 / K3 K4,
 * as the arcs of PLAY), the other bank one dim row below it with its four values (E51: both banks stay in view). The page name is
 * in the orange bubble in the header, the track, engine and sound in the header's second line (ui_uxl.c); no footer. */
static int uxl_c_page(void)
{
    uint32_t bottom = 0, r;
    const dual_t *dd;
    if (ui.home || ui.menu || ui.confirm || name_on() || ui.uboot || ui.layer || uxl.play)
        return 0;
    if (!dual_page(cur_page())) {                       /* one bank: a page of plain cards (no graph, no engine picture) */
        const page_t *pg = cur_page();
        if (pg->graph != GR_NONE || (pg->scope != SC_TRACK && pg->scope != SC_GLOBAL && pg->scope != SC_ENGINE))
            return 0;
        if (pg->scope == SC_ENGINE && edit_has_picture())
            return 0;
        return 2;
    }
    dd = dual_of(cur_page(), &bottom);
    if (!dd || (dd->kind != DK_PLAIN && dd->kind != DK_EDIT))
        return 0;
    for (r = 0; r < 2u; r++) {
        const page_t *rp = dual_row_page(dd, r);
        if (rp && (rp->graph == GR_MOD || rp->graph == GR_INS
#if CARAVEL_REVERB_MINIMAL
                   || rp->graph == GR_STLAYER
#endif
#if CARAVEL_STASIS_EXPAND
                   || rp->graph == GR_STGRAIN
#endif
                   ))
            return 0;                                   /* (their cards are pictures or actions: the old layout) */
    }
    return 1;
}
/* a small ring, 270 degrees open at the bottom, 4 px wide, smooth edges (coverage per pixel) and round ends: the value from its start,
 * or from the middle for a bipolar one (f, z in 0..1000); on the card colour bgc */
static uint32_t uxl_isqrt(uint32_t v)
{
    uint32_t r = 0, b = 1u << 30;
    while (b > v)
        b >>= 2;
    while (b) {
        if (v >= r + b) {
            v -= r + b;
            r = (r >> 1) + b;
        } else {
            r >>= 1;
        }
        b >>= 2;
    }
    return r;
}
static int32_t uxl_cap_cov(int32_t px, int32_t py, int32_t ccx, int32_t ccy)   /* a round end of radius 2: 0..2 (half pixels) */
{
    int32_t dx = px - ccx, dy = py - ccy, c;
    if (dx > 6 || dx < -6 || dy > 6 || dy < -6)
        return 0;
    c = 4 + 1 - (int32_t)uxl_isqrt((uint32_t)(dx * dx + dy * dy));
    return c < 0 ? 0 : c > 2 ? 2 : c;
}
static void uxl_ring_c(int32_t cx, int32_t cy, int32_t f, int32_t z, uint16_t cf, uint16_t bgc)
{
    int32_t x, y, sv = f * 270 / 1000, sz = z * 270 / 1000, lo = sv < sz ? sv : sz, hi = sv < sz ? sz : sv, k;
    int32_t ccx[3], ccy[3], ch[3] = {0, 270, 0};
    int fill = hi > lo;
    uint16_t tcol = ux_mix(bgc, T_MID, 32);                        /* the track: a lighter gray than the card */
    ch[0] = lo;
    ch[2] = hi;
    for (k = 0; k < 3; k++) {                                       /* the centres of the round ends (half pixels): track start, track end, fill start; the fill end below */
        int32_t a = 225 + (k == 1 ? 270 : k == 0 ? 0 : lo);
        ccx[k] = 2 * cx + 1 + (30 * uxl_sin(a) + 128) / 256;
        ccy[k] = 2 * cy + 1 - (30 * uxl_sin(a + 90) + 128) / 256;
    }
    for (y = cy - 19; y <= cy + 19; y++) {
        if (y < uxl_y0 || y > uxl_y0 + 123)
            continue;
        for (x = cx - 19; x <= cx + 19; x++) {
            int32_t px = 2 * x + 1, py = 2 * y + 1, dxh = px - (2 * cx + 1), dyh = (2 * cy + 1) - py, dh, rad, s, tc = 0, fc = 0, c, ea;
            uint16_t col;
            dh = (int32_t)uxl_isqrt((uint32_t)(dxh * dxh + dyh * dyh));
            rad = dh - 26 < 34 - dh ? dh - 26 : 34 - dh;
            rad = rad + 1 < 0 ? 0 : rad + 1 > 2 ? 2 : rad + 1;
            s = uxl_ang(dxh, dyh) - 225;
            if (s < 0)
                s += 360;
            if (rad && s <= 270) {
                tc = rad;
                if (fill && s >= lo && s <= hi)
                    fc = rad;
            }
            c = uxl_cap_cov(px, py, ccx[0], ccy[0]);
            tc = c > tc ? c : tc;
            c = uxl_cap_cov(px, py, ccx[1], ccy[1]);
            tc = c > tc ? c : tc;
            if (fill) {
                c = uxl_cap_cov(px, py, ccx[2], ccy[2]);
                fc = c > fc ? c : fc;
                ea = 225 + hi;
                c = uxl_cap_cov(px, py, 2 * cx + 1 + (30 * uxl_sin(ea) + 128) / 256, 2 * cy + 1 - (30 * uxl_sin(ea + 90) + 128) / 256);
                fc = c > fc ? c : fc;
            }
            if (!tc && !fc)
                continue;
            col = tc ? ux_mix(bgc, tcol, tc * 50) : bgc;
            if (fc)
                col = ux_mix(col, cf, fc * 50);
            cv_pset(x, y, col);
        }
    }
}
static const char *uxl_c_title(void)               /* the name of the bank the knobs act on (the header's bubble) */
{
    uint32_t bottom = 0;
    const dual_t *dd = dual_page(cur_page()) ? dual_of(cur_page(), &bottom) : 0;
    const char *nm = dd ? (bottom ? dd->hb : dd->ht) : cur_page()->title;
    return text_w(&AF_S, nm) > 84 ? cur_page()->title : nm;    /* (a long description: the page's own name; line 2 needs the room) */
}
static const param_desc_t *uxl_c_card(const dual_t *dd, const page_t *rp, uint32_t row, uint32_t col, int32_t *v)
{
    int16_t *vp = 0;
    const param_desc_t *d;
#if UXL_BUILD_PAGE_SETS
    if (dd && dd->kind == DK_LINK && !row && uxl_chords_view())
        return uxl_chords_card(col, v);
#endif
    if (dd)
        return dual_card(dd, rp, row, col, v);
#if CARAVEL_FX_ARCH_V2 && CARAVEL_UX_SHARED_PAGES
    {
        unsigned id=255u;
        const param_desc_t *typed=fx_arch_ui_desc(rp,col,&id);
        if(typed){*v=fx_arch_get(id,fx_arch_ui_owner(id,song.sel));return typed;}
    }
#endif
    d = rp ? page_desc(rp, col, &vp) : 0;
    *v = d && vp ? *vp : 0;
    return d;
}
/* A stored HOME source may open DLY outside the filtered FX view.
 * Keep the blocked cue truthful and redraw when its reason changes. */
#if CARAVEL_FX_ARCH_V2 && CARAVEL_UX_SHARED_PAGES
static const char *uxl_delay_off_label(void)
{
    return fx_mode_of(song.g[G_RTYPE])==FX_SHIMMER ? "OFF: SHIMMER" : "OFF: STASIS";
}
static uint32_t uxl_delay_off_sig(uint32_t sig,const page_t *pg)
{
    if(pg && str_eq(pg->title,"DLY"))
        return sig*33u+fx_mode_of(song.g[G_RTYPE]);
    return sig;
}
#else
#define uxl_delay_off_label() "OFF: STASIS"
#endif
static void uxl_cards_c_paint(const dual_t *dd, uint32_t act, const page_t *const rps[2])
{
    uint32_t col, other = 1u - act;
    char val[12], line[24];
    const char *unit;
    uint16_t cs = ux_mix(T_BG, T_MID, 15), cd = ux_mix(T_BG, T_MID, 9);   /* neutral grays of the palette (T_SURF is its tinted one) */
    cv_rect(0, 0, 240, 240, T_BG);
    for (col = 0; col < 4u; col++) {
        int32_t v, x = 6 + (int32_t)(col & 1u) * 118, y = 36 + (int32_t)(col >> 1) * 62;
        const param_desc_t *d = uxl_c_card(dd, rps[act], act, col, &v);
        int hot = ui.hot_t && ui.hot_col == col, ok = d && d->label && d->label[0] && d->label[0] != '-';
        cv_rrect(x, y, 110, 56, 9, cs, T_BG);
        cv_rect(x + 4, y + 14, 2, 28, ok ? (rps[act] && rps[act]->scope == SC_GLOBAL ? T_THEME : T_ACCENT) : T_LINE);
        if (!ok) {
            cv_text(x + 12, y + 18, &AF_M, "--", T_DIM);
            continue;
        }
        if (rps[act] && fx_delay_suspended(rps[act], col)
#if CARAVEL_FX_ARCH_V2 && CARAVEL_UX_SHARED_PAGES
            && !fx_arch_shm_slot(rps[act], col)
#endif
            ) {
            cv_text(x + 12, y + 10, &AF_M, d->label, T_DIM);
            cv_text(x + 12, y + 32, &AF_S, uxl_delay_off_label(), T_DIM);
            continue;
        }
        cv_text(x + 12, y + 10, &AF_M, d->label,
                hot ? T_ACCENT : rps[act] && rps[act]->scope == SC_GLOBAL ? T_THEME : T_TEXT);
        /* Corner is owned by INTERACT/morph; the small G stays below it. */
        if (rps[act] && rps[act]->scope == SC_GLOBAL)
            cv_text(x + 98, y + 43, &AF_S, "G", T_THEME);
        {
            uint8_t nm = fmt_named;
            hp_ref_t r;
            param_format(d, v, val, &unit);
            fmt_named = nm;
            str_cpy(line, val, sizeof line);
            if (unit && unit[0]) {
                str_cpy(line + str_len(line), " ", sizeof line - str_len(line));
                str_cpy(line + str_len(line), unit, sizeof line - str_len(line));
            }
            cv_text(x + 12, y + 32, &AF_S, line, hot ? T_ACCENT : T_MID);
            if (uxl_inter_ref(col, &r)) {                         /* the mark in the corner: INTERACT's set, or what a morph moves */
                if (uxl.inter) {
                    if (uxl_inter_in(col)) cv_rect(x + 96, y + 4, 9, 9, T_ACCENT);
                    else cv_frame(x + 96, y + 4, 9, 9, T_TEXT);
                } else if (uxl_morph_has(r)) {
                    cv_rrect(x + 100, y + 5, 5, 5, 2, T_THEME, cs);
                }
            } else if (uxl.inter) {
                cv_rect(x + 98, y + 8, 6, 1, T_MID);
            }
        }
        {
            int32_t span = d->max - d->min, f = span > 0 ? (v - d->min) * 1000 / span : 0, z = 0;
            if (d->min < 0 && d->max > 0)
                z = (0 - d->min) * 1000 / span;
            uxl_ring_c(x + 84, y + 28, f, z, hot ? T_ACCENT : T_THEME, cs);
        }
    }
    if (!dd)
        return;                                                    /* (one bank: nothing below the cards) */
    cv_rrect(6, 164, 228, 68, 9, cd, T_BG);                    /* the other bank: its name (blue, the next page), its four values */
    cv_text(16, 169, &AF_S, other ? dd->hb : dd->ht, T_ACCENT);
    cv_text(222, 169, &AF_S, ">", T_ACCENT);
    for (col = 0; col < 4u; col++) {
        int32_t v;
        const param_desc_t *d = uxl_c_card(dd, rps[other], other, col, &v);
        int32_t x = 16 + (int32_t)col * 54;
        if (!d || !d->label || !d->label[0] || d->label[0] == '-') {
            cv_text(x, 190, &AF_S, "--", T_DIM);
            continue;
        }
        if (rps[other] && fx_delay_suspended(rps[other], col)
#if CARAVEL_FX_ARCH_V2 && CARAVEL_UX_SHARED_PAGES
            && !fx_arch_shm_slot(rps[other], col)
#endif
            ) {
            cv_text(x, 188, &AF_S, d->label, T_DIM);
            cv_text(x, 205, &AF_S, "OFF", T_DIM);
            continue;
        }
        {
            uint8_t nm = fmt_named;
            param_format(d, v, val, &unit);
            fmt_named = nm;
        }
        cv_text(x, 188, &AF_S, d->label,
                rps[other] && rps[other]->scope == SC_GLOBAL ? T_THEME : T_MID);
        if (rps[other] && rps[other]->scope == SC_GLOBAL && text_w(&AF_S, d->label) < 37)
            cv_text(x + 40, 188, &AF_S, "G", T_THEME);
        cv_text(x, 205, text_w(&AF_M, val) <= 50 ? &AF_M : &AF_S, val, T_TEXT);
    }
}
static void uxl_cards_c(void)
{
    uint32_t bottom = 0, row, col, sig;
    const dual_t *dd = dual_page(cur_page()) ? dual_of(cur_page(), &bottom) : 0;
    const page_t *rps[2] = {dd ? dual_row_page(dd, 0) : cur_page(), dd ? dual_row_page(dd, 1) : 0};
    sig = 0xC0DE00u + bottom + (uint32_t)ui.page * 257u + song.sel * 31u + (uint32_t)uxl.inter * 7u + uxl.uset * 13u + (ui.hot_t ? 17u : 0u) + ui.hot_col +
          hp_rm.scope * 5u + (uint32_t)(uxl.uset & (1u << song.sel)) * 3u;
    for (row = 0; row < (dd ? 2u : 1u); row++)
        for (col = 0; col < 4u; col++) {
            int32_t v;
            const param_desc_t *d = uxl_c_card(dd, rps[row], row, col, &v);
            sig = sig * 33u + (d ? (uint32_t)v : 0x7FFFu);
        }
#if CARAVEL_FX_ARCH_V2 && CARAVEL_UX_SHARED_PAGES
    sig=uxl_delay_off_sig(sig,rps[bottom]);
#endif
#if CARAVEL_UX_SHARED_PAGES
    sig += uxl_help_sig();
#endif
    if (!ui.force && ui.graph_sig == sig)
        return;
    ui.graph_sig = sig;
    cv_begin(240, 120, T_BG);                                       /* two strips under the header (the canvas is 124 rows high) */
    cv_bg = T_BG;
    cv_oy = -28;
    uxl_y0 = 28;
    uxl_cards_c_paint(dd, bottom, rps);
    cv_oy = 0;
    cv_blit(0, 28);
    cv_begin(240, 92, T_BG);
    cv_bg = T_BG;
    cv_oy = -148;
    uxl_y0 = 148;
    uxl_cards_c_paint(dd, bottom, rps);
#if CARAVEL_UX_SHARED_PAGES
    uxl_help_paint();
#endif
    cv_oy = 0;
    cv_blit(0, 148);
}
#endif

/* ---- BUILD in PLAY's manner: the ENV and LFO pages (the owner: BUILD is to be rebuilt to match PLAY, the boxes gone) ----
 * The page's four parameters as PLAY shows an area: the four arcs on the ring (K1 K2 above, K3 K4 below), the name and the value at
 * each arc's corner, and in the middle the picture of the page: the envelope for ENV, the wave for LFO. The data and the knobs are the
 * page's own (uxl_c_card, the dual page's row that is current): only the drawing is new. The other row is the next page of the family
 * (ENV, ENV DEST; LFO, LFO SYNC), named at the foot. */
static int uxl_ring_page(void)
{
    const dual_t *dd;
    if (uxl.play || ui.home || ui.menu || ui.confirm || name_on() || ui.uboot || ui.layer)
        return 0;
#if CARAVEL_FX_ARCH_V2 && CARAVEL_STASIS2 && !FELUCCA_FM4 && CARAVEL_UX_SHARED_PAGES
    if(cur_page()->graph==GR_FX)return 1;
#if FXA_SHM_PAGES
    if(fx_arch_ui_page(cur_page()))return 1;
#endif
#endif
#if CARAVEL_UX_BUILD_FX_PLAY_STYLE && CARAVEL_STASIS2 && CARAVEL_STASIS_EXPAND
    /* GRAIN and REGION already have four native page_desc() targets.
     * Reuse BUILD's existing PLAY-style renderer, never a second drawing path. */
    if (cur_page()->graph == GR_STGRAIN)
        return 1;
#endif
#if UXL_PCP
    if (cur_page()->graph == GR_MACRO) return 1;
#endif
    if (uxl_c_page())                                   /* every page of plain cards (EDIT, FX, SCL, ARP, VOICE, CLOCK ...): the ring too */
        return 1;
    if (!dual_page(cur_page()))
        return 0;
    dd = dual_of(cur_page(), 0);
    if (!dd)
        return 0;
    if (dd->kind == DK_ENV || dd->kind == DK_LFO || dd->kind == DK_LFO2 || dd->kind == DK_INS || dd->kind == DK_LINK || dd->kind == DK_HARMONY || dd->kind == DK_CHEXT ||
        dd->kind == DK_GRAPH)                           /* (the SLICER: its pattern in the middle) */
        return 1;
    if (dd->kind == DK_PLAIN || dd->kind == DK_EDIT)           /* the pages the cards left out: MOD (a matrix slot's four values), STASIS' GRAIN and LAYER and the like */
        return 1;
    return 0;
}
/* "3/8": where this page is among its family's (the header's dots, as a number) */
static void uxl_page_pos(char *out, uint32_t cap)
{
    uint32_t i, n = 0, at = 0;
#if CARAVEL_STASIS_EXPAND
    /* The FX page counter must follow the real navigation sequence rather
     * than PAGES[] indices (AFTER and GRAV have append-only physical IDs). */
    if (cur_page()->fam == FAM_FX) {
        uint8_t pages[NPAGES];
        n = stasis_fx_pages(pages);
        for (i = 0; i < n; i++)
            if (pages[i] == ui.page) at = i + 1u;
        fmt_int(out, (int32_t)(at ? at : 1u));
        str_cpy(out + str_len(out), "/", cap - str_len(out));
        fmt_int(out + str_len(out), (int32_t)(n ? n : 1u));
        return;
    }
#endif
    const page_t *cp = dual_top_page(cur_page());
    if (!cp)
        cp = cur_page();
    for (i = 0; i < NPAGES; i++)
        if (PAGES[i].fam == cur_page()->fam && page_visible(i) && !dual_bottom(&PAGES[i])) {
            n++;
            if (&PAGES[i] == cp)
                at = n;
        }
    fmt_int(out, (int32_t)(at ? at : 1));
    str_cpy(out + str_len(out), "/", cap - str_len(out));
    fmt_int(out + str_len(out), (int32_t)(n ? n : 1));
}
/* Harmony map in BUILD's existing orbit center.  These are NOTE/KEY relationships,
 * not audio routing.  A line style describes the role; its brightness describes
 * whether that configured relationship is presently usable.  Never store UI state. */
#if !FELUCCA_FM4
enum { UXL_HM_NONE, UXL_HM_FOLLOW, UXL_HM_CHORD, UXL_HM_EXT, UXL_HM_KEY };
static const int16_t uxl_hm_x[5] = {88, 152, 88, 152, 120}; /* 4 tracks, then HARM bus */
static const int16_t uxl_hm_y[5] = {86, 86, 146, 146, 116};

static uint32_t uxl_hm_view(const dual_t *dd, uint32_t row)
{
    if (dd && dd->kind == DK_PLAIN && str_eq(dd->top, "KEY"))
        return row ? UXL_HM_CHORD : UXL_HM_KEY;
    if (dd && (dd->kind == DK_LINK || dd->kind == DK_HARMONY || dd->kind == DK_CHEXT))
        return UXL_HM_CHORD;
    return UXL_HM_NONE;
}
static int uxl_hm_key_ready(uint32_t track, uint32_t source)
{
    const track_t *t = &trk[track];
    if (source >= NTRK || source == track || link_src[source])
        return 0;                                      /* no self-link or key chain */
    if (harmony_key_mode && (t->p[P_CSRC] ||
        (harmony_follow[track] && (t->p[P_CHRD] == CH_OFF || t->p[P_CHRD] == CH_BUS))))
        return 0;                                      /* stored but suspended */
    return 1;
}
static uint32_t uxl_hm_sig(uint32_t view)
{
    uint32_t i, sig = harmony_on + harmony_key_mode * 7u + song.sel * 31u + view * 131u + uxl_hc_sig() * 977u;
    for (i = 0; i < NTRK; i++) {
        const track_t *t = &trk[i];
        int32_t src = t->p[P_CSRC];
        sig = sig * 33u + harm_role(t) * 17u + harmony_follow[i] * 3u +
              (uint32_t)t->p[P_CHRD] * 7u + (uint32_t)(src + 1) * 13u + link_src[i];
        if (src >= 1 && src <= 5)
            sig = sig * 33u + ext_state(t, src, 0);     /* WAIT/READY changes are visible */
    }
    return sig;
}
static int32_t uxl_hm_sign(int32_t v) { return v > 0 ? 1 : v < 0 ? -1 : 0; }
/* Dashes are reserved for KEY inheritance, never used merely for an inactive route. */
static void uxl_hm_stroke(int32_t x0, int32_t y0, int32_t x1, int32_t y1,
                           uint32_t style, uint16_t c)
{
    int32_t dx = x1 - x0, dy = y1 - y0, n = dx < 0 ? -dx : dx, t = dy < 0 ? -dy : dy;
    if (t > n) n = t;
    if (style == UXL_HM_KEY && n) {
        int32_t j;
        for (j = 0; j < n; j += 7) {
            int32_t z = j + 4 < n ? j + 4 : n;
            cv_line(x0 + dx * j / n, y0 + dy * j / n,
                    x0 + dx * z / n, y0 + dy * z / n, c);
        }
    } else {
        cv_line(x0, y0, x1, y1, c);
        if (style == UXL_HM_FOLLOW) {                   /* single line + arrow */
            int32_t sx = uxl_hm_sign(dx), sy = uxl_hm_sign(dy);
            int32_t ax = dx < 0 ? -dx : dx, ay = dy < 0 ? -dy : dy;
            if (ax * 2 > ay && ay * 2 > ax) {           /* diagonal (bus to a track): a right-angle head along it */
                cv_line(x1 - 5 * sx, y1, x1, y1, c);
                cv_line(x1, y1 - 5 * sy, x1, y1, c);
            } else if (ax >= ay) {
                cv_line(x1 - 6 * sx, y1 - 4, x1, y1, c);
                cv_line(x1 - 6 * sx, y1 + 4, x1, y1, c);
            } else {
                cv_line(x1 - 4, y1 - 6 * sy, x1, y1, c);
                cv_line(x1 + 4, y1 - 6 * sy, x1, y1, c);
            }
        }
    }
}
/* One line, 2 px when it touches the selected track. Roles: FOLLOW = arrow, CHORD = orange "C", EXT = violet "E" on the line;
 * KEY = dashes. Track-to-track diagonals bend around the centre (bus mark or KEY label) instead of crossing it. */
/* One fixed colour per role (the same on every theme, so the legend is learnable): FOLLOW green, CHORD orange, EXT violet, KEY yellow.
 * Not ready: the colour at 62 %; ready but not on the selected track: 90 %; on the selected track: full colour and 2 px. */
static uint16_t uxl_hm_ink(uint32_t style, int ready, int hl)
{
    uint16_t ink = style == UXL_HM_FOLLOW ? 0x5F30u : style == UXL_HM_CHORD ? 0xFD05u : style == UXL_HM_EXT ? 0xDB7Fu : 0xFEE8u;
    return ux_mix(T_BG, ink, !ready ? 62 : hl ? 100 : 90);
}
/* Orthogonal routes only, 2 px (3 px on the selected track): no diagonal crosses the middle. From the bus node a route leaves its
 * top corner (T1, T2) or bottom corner (T3, T4) sideways, then goes up or down into the track. Between tracks: straight when they share a
 * row or column, else a Z through a lane beside the middle. */
static void uxl_hm_line(int32_t x0, int32_t y0, int32_t x1, int32_t y1, uint32_t style, uint16_t c, int32_t thick)
{
    int32_t t, vert = x0 == x1;
    for (t = 0; t <= thick; t++) {
        if (vert) uxl_hm_stroke(x0 + t, y0, x1 + t, y1, style == UXL_HM_FOLLOW && t ? UXL_HM_NONE : style, c);
        else uxl_hm_stroke(x0, y0 + t, x1, y1 + t, style == UXL_HM_FOLLOW && t ? UXL_HM_NONE : style, c);
    }
}
static void uxl_hm_badge(int32_t mx, int32_t my, uint32_t style, uint16_t ink)
{
    const char *l = style == UXL_HM_EXT ? "E" : style == UXL_HM_CHORD ? "C" : 0;
    if (!l) return;
    cv_rect(mx - 6, my - 7, 13, 15, T_BG);
    uxl_text_c(mx, my - 7, &AF_M, l, ink);
}
static void uxl_hm_edge(uint32_t source, uint32_t dest, uint32_t style, uint16_t c, uint16_t ink, int thick)
{
    int32_t x1 = uxl_hm_x[dest], y1 = uxl_hm_y[dest], bx, by, ex, ey;
    uint32_t last = style == UXL_HM_KEY ? UXL_HM_KEY : UXL_HM_NONE;
    if (source == dest || source > NTRK || dest >= NTRK)
        return;
    if (source == NTRK) {                                     /* the bus node */
        int32_t side = (dest & 1u) ? 1 : -1, ly = dest < 2u ? 108 : 124;
        bx = 120 + side * 9;
        ey = dest < 2u ? y1 + 9 : y1 - 9;
        uxl_hm_line(bx, ly, x1, ly, UXL_HM_NONE, c, thick);
        uxl_hm_line(x1, ly, x1, ey, style, c, thick);
        uxl_hm_badge((bx + x1) / 2, ly, style, ink);
        return;
    }
    {
        int32_t x0 = uxl_hm_x[source], y0 = uxl_hm_y[source];
        if (x0 == x1) {                                       /* same column */
            uxl_hm_line(x0, y0 + (y1 > y0 ? 9 : -9), x1, y1 + (y1 > y0 ? -9 : 9), style, c, thick);
            uxl_hm_badge(x0, (y0 + y1) / 2, style, ink);
        } else if (y0 == y1) {                                /* same row */
            uxl_hm_line(x0 + (x1 > x0 ? 11 : -11), y0, x1 + (x1 > x0 ? -11 : 11), y1, style, c, thick);
            uxl_hm_badge((x0 + x1) / 2, y0, style, ink);
        } else {                                              /* diagonal: Z through the lane beside the middle */
            int32_t lane = ((source ^ dest) == 3u && (source == 0u || dest == 0u)) ? 134 : 106;
            by = y0 + (y0 < 116 ? 5 : -5);
            ey = y1 + (y1 < 116 ? 5 : -5);
            bx = x0 + (lane > x0 ? 11 : -11);
            ex = x1 + (lane > x1 ? 11 : -11);
            uxl_hm_line(bx, by, lane, by, last, c, thick);
            uxl_hm_line(lane, by, lane, ey, last, c, thick);
            uxl_hm_line(lane, ey, ex, ey, style, c, thick);
            uxl_hm_badge((bx + lane) / 2, by, style, ink);
        }
    }
}
static void uxl_hm_paint(const dual_t *dd, uint32_t row, uint32_t view)
{
    uint32_t pass, i;
    if (!view) return;
    /* Other tracks first, selected track last. Nodes are always at fixed locations. */
    for (pass = 0; pass < 2u; pass++)
        for (i = 0; i < NTRK; i++) {
            const track_t *t = &trk[i];
            uint32_t role = harm_role(t), source = NTRK, style = UXL_HM_NONE;
            int ready = 0;
            int32_t src = t->p[P_CSRC];
            if ((i == song.sel) != (pass == 1u)) continue;
            if (view == UXL_HM_KEY) {
                if (link_src[i] >= 1 && link_src[i] <= NTRK) {
                    source = link_src[i] - 1u;
                    style = UXL_HM_KEY;
                    ready = uxl_hm_key_ready(i, source);
                }
            } else if (role == HROLE_FOLLOW) {
                style = UXL_HM_FOLLOW; ready = harmony_on;
            } else if (role == HROLE_CHORD && t->p[P_CHRD] == CH_BUS) {
                style = UXL_HM_CHORD; ready = harmony_on;
            } else if (role == HROLE_EXT && src >= 1 && src <= 5) {
                style = UXL_HM_EXT;
                source = src == 1 ? NTRK : (uint32_t)src - 2u;
                ready = ext_state(t, src, 0) == EXT_ST_OK;
            }
            if (style != UXL_HM_NONE)
            {
                int hl = i == song.sel || source == song.sel;       /* every route of the selected track: its colour (the accent), 3 px */
                uxl_hm_edge(source, i, style,
                    hl ? ux_mix(T_BG, T_ACCENT, ready ? 100 : 62) : uxl_hm_ink(style, ready, 0),
                    uxl_hm_ink(style, ready, hl), hl ? 2 : 1);
            }
        }
    if (view != UXL_HM_KEY) {
        uxl_hc_t hc;
        char hn[8];
        uxl_hc_get(&hc);
        if (hc.ok) uxl_hc_short(hn, hc.cur, 0u); else str_cpy(hn, "H", sizeof hn);
        cv_rrect(111, 108, 18, 16, 4, harmony_on ? T_THEME : T_DIM, T_BG);
        uxl_text_c(120, 109, &AF_S, hn, harmony_on ? T_THEME : T_DIM);
    } else
        uxl_text_c(120, 110, &AF_S, "KEY", T_MID);
    for (i = 0; i < NTRK; i++) {
        int32_t x = uxl_hm_x[i], y = uxl_hm_y[i], selected = i == song.sel;
        char name[3] = {'T', (char)('1' + i), 0};
        if (selected) cv_rrect(x - 13, y - 11, 26, 22, 10, ux_mix(T_BG, T_ACCENT, 14), T_BG);   /* a faint glow on the selected track */
        cv_rrect(x - 11, y - 9, 22, 18, 8, selected ? T_ACCENT : T_MID, T_BG);
        if (!selected) cv_rrect(x - 10, y - 8, 20, 16, 7, T_SURF, T_MID);
        uxl_text_c(x, y - 6, &AF_S, name, selected ? T_INK : T_TEXT);
    }
    /* Retain the EXT detail's source-chord readout, only move it below the map. */
    if (dd && dd->kind == DK_CHEXT && row) {
        ext_info_t ei;
        char b[20] = "SRC --";
        ext_info(song.sel, &ei);
        if (ei.have_chord && ei.state != EXT_ST_OFF) {
            b[0] = 'S'; b[1] = 'R'; b[2] = 'C'; b[3] = ' '; b[4] = 0;
            chord_name(b + 4, ei.root, ei.mask);
        }
        uxl_text_c(120, 158, &AF_S, b, ei.have_chord ? T_TEXT : T_DIM);
    } else if (dd && dd->kind == DK_LINK && row && harm_retrig_bits(TSEL))
        uxl_text_c(120, 158, &AF_S, "K4: RETRIG", T_MID);
    else
    {
        uxl_hc_t hc;
        char nb[16], nn[8];
        uxl_hc_get(&hc);
        if (view != UXL_HM_KEY && hc.ok) {              /* the next chord and in how many bars */
            uxl_hc_short(nn, hc.nxt, 1u);
            str_cpy(nb, ">", sizeof nb);
            str_cpy(nb + 1, nn, sizeof nb - 1u);
            str_cpy(nb + str_len(nb), " ", sizeof nb - str_len(nb));
            fmt_int(nb + str_len(nb), (int32_t)hc.left);
            uxl_text_c(120, 160, &AF_S, nb, T_TEXT);
        } else
            if (view != UXL_HM_KEY) uxl_text_c(120, 160, &AF_S, "ROUTE", T_MID);
    }
}
#endif /* !FELUCCA_FM4 */

#if CARAVEL_UX_SHARED_PAGES && CARAVEL_UX_EVOLVE
/* BUILD: what SELECT turns through, in its own order (ui.c page_turn). The
 * HARM family steps through logical views, not page indices (scl_page_turn). */
static uint32_t uxl_strip_scl(uint8_t step[8],uint32_t *at)
{
    const page_t *pg=cur_page();
    uint32_t n=0, mode=harm_role(TSEL);
#if UXL_BUILD_PAGE_SETS
    if(!uxl.play)step[n++]=6;   /* BUILD: CHORDS first (PLAY's is its own group A, not an extra) */
#endif
    step[n++]=0;
    if(harm_has_key(TSEL))step[n++]=1;
    if(mode==HROLE_CHORD && TSEL->p[P_CHRD]!=CH_BUS)step[n++]=2;
    if(mode==HROLE_EXT)step[n++]=3;
    if(harm_retrig_bits(TSEL))step[n++]=7;
    step[n++]=4;step[n++]=5;
    uint32_t now=pg->graph==GR_LINK?(link_setup_row?7u:link_chords_row?6u:0u):pg->graph==GR_SCALE?1u:
        pg->graph==GR_CHORD?(chord_ext_row?3u:2u):
        pg->graph==GR_HARMONY?4u+(uint32_t)clamp(harmony_edit_dur,0,1):0u;
    *at=n;                 /* not a step of this role: no strip, the title stays */
    for(uint32_t i=0;i<n;i++)if(step[i]==now)*at=i;
    return n;
}
#if UXL_SPACE_PLAY_B
/* A BUILD page's PLAY group for display. Keep the exact-binding lookup used
 * for mode switches separate from the views that share an area or action. */
static uint32_t uxl_build_group(uint32_t area, uint32_t i)
{
    const page_t *pg = &PAGES[i];
    uint32_t group;
    const uxl_shared_t *shared = uxl_shared_for_page(pg, &group);
    if (shared) return group;
    if (area == UXL_SPACE || area == UXL_SHAPE || area == UXL_ARP || area == UXL_MIX) {   /* (MIX: CLOCK) */
        for (group = 0; group < uxl_legacy_area_ng(area); group++)
            if (uxl_play_page_at(area, group) == i) return group;
    }
    switch (area) {
    case UXL_MOVE:
    case UXL_MIX:
    case UXL_ARP:
        break; /* their remaining BUILD setups have additional or different bindings */
    case UXL_SOUND:
        if (pg->scope != SC_ENGINE) break;
        /* Match the engine's active slot sequence, which varies by engine. */
        for (group = 0; group < uxl_legacy_area_ng(area); group++) {
            uxl_tg_t slots[4];
            unsigned count = uxl_legacy_group(area, group, slots), slot = 0;
            while (slot < count) {
                unsigned k = 0;
                while (k < 4u && slots[slot].id != pg->id[k]) k++;
                if (k == 4u) break;
                slot++;
            }
            if (count && slot == count) {
                unsigned build_count = 0;
                for (unsigned k = 0; k < 4u; k++) if (page_desc(pg, k, 0)) build_count++;
                if (build_count == count) return group;
            }
        }
        break;
    }
    return UXL_VIEW_EMPTY;
}
static uint32_t uxl_build_area(uint32_t fam)
{
    for (uint32_t area = 0; area < UXL_N; area++)
        if (UXL_FAM[area] == fam) return area;
    return UXL_N;
}
static int uxl_build_member(uint32_t area, uint32_t i)
{
    if (area >= UXL_N || area == UXL_SEQ) return 0;     /* PLAY has no key to the step pages (SEQ there pauses the loop) */
    uint32_t group = uxl_build_group(area, i);
    if (group == UXL_VIEW_EMPTY) {
        if (area == UXL_MOVE) return 0;                 /* (the setup pages: BUILD only, uxl_extra_order) */
        if (area >= UXL_SEQ && pls_active(&play_sets) == 1u)
            return i == page_first(UXL_FAM[area]);
        return pls_active(&play_sets) != 1u && page_visible(i);
    }
    return uxl_set_shown(area, group);
}
#if UXL_SPACE_PLAY_B
/* BUILD, an editable set (MY 1, MY 2): OCT+ puts the page shown into the set or takes it out. Only pages that have a set bit can be
 * switched (the first page of an area is always in; the BUILD-only pages of SOUND and the like follow their set's rule). 1 = it took the key. */
static unsigned uxl_pin_bit(void)
{
    uint32_t area, g;
    if (uxl.play || ui.home || !pls_editable(pls_active(&play_sets))) return 255u;
    area = uxl_build_area(cur_page()->fam);
    if (area >= UXL_N) return 255u;
    g = uxl_build_group(area, ui.page);
    return g == UXL_VIEW_EMPTY ? 255u : uxl_set_bit(area, g);
}
static int uxl_pin_key(uint32_t oct)
{
    unsigned bit = uxl_pin_bit(), set = pls_active(&play_sets);
    int on;
    if (!(oct & 2u) || bit == 255u) return 0;
    on = !pls_member(&play_sets, set, bit);
    pls_pin(&play_sets, set, bit, on);
    settings_save();
    ui_message(on ? "ADDED" : "REMOVED");
    ui.force = 1;
    return 1;
}
#else
static unsigned uxl_pin_bit(void) { return 255u; }
static int uxl_pin_key(uint32_t oct) { (void)oct; return 0; }
#endif
static uint32_t uxl_build_rank(uint32_t area, uint32_t i)
{
    uint32_t group = uxl_build_group(area, i);
    if (area == UXL_MOVE) {                    /* after the LFO's and MOD's pages the verbs in PLAY's order, the setup of one
                                                 * right behind its page (owner 2026-12-19): RANDOM, JOURNEY, SPRINGS and
                                                 * SPRING, PAIR. Tapping LFO again and SELECT reach them alike */
        if (str_eq(PAGES[i].title, "RANDOM")) return 250u;
        if (str_eq(PAGES[i].title, "JOURNEY")) return 251u;
        if (str_eq(PAGES[i].title, "SPRINGS")) return 252u;
        if (str_eq(PAGES[i].title, "SPRING")) return 253u;
        if (PAGES[i].graph == GR_PAIR) return 254u;
    }
    if (group != UXL_VIEW_EMPTY) return uxl_group_rank(area, group);
    return UXL_VIEW_EMPTY;
}
/* All available BUILD pages, ordered by the PLAY catalog before BUILD-only
 * pages. Membership is read only when drawing the badges. */
static uint32_t uxl_build_family(uint32_t fam, uint8_t list[NPAGES])
{
    uint32_t n = 0, area = uxl_build_area(fam);
#if CARAVEL_STASIS_EXPAND
    if (fam == FAM_FX) return stasis_fx_pages(list);
#endif
    uint8_t ranks[NPAGES];
    for (uint32_t i = 0; i < NPAGES; i++) {
        if (PAGES[i].fam != fam || !page_visible(i)) continue;
        uint32_t at = n;
        uint8_t rank = area < UXL_N ? (uint8_t)uxl_build_rank(area, i) : UINT8_MAX;
        while (at && rank < ranks[at - 1u]) {
            list[at] = list[at - 1u];
            ranks[at] = ranks[at - 1u];
            at--;
        }
        list[at] = (uint8_t)i;
        ranks[at] = rank;
        n++;
    }
    return n;
}
/* a BUILD engine page (EDIT 1, EDIT 2) whose every knob PLAY's own SOUND groups (KNOBS, EDIT, EDIT 2) have already, on one of them or
 * on several: PLAY leaves it out (owner 2026-12-19: no control twice) */
static int uxl_sound_covered(const page_t *pg)
{
    if (pg->scope != SC_ENGINE) return 0;
    for (unsigned k = 0; k < 4u; k++) {
        int found = !page_desc(pg, k, 0);
        for (uint32_t g = 0; !found && g < uxl_legacy_area_ng(UXL_SOUND); g++) {
            uxl_tg_t tg[4];
            uxl_legacy_group(UXL_SOUND, g, tg);
            for (unsigned j = 0; j < 4u; j++)
                if (tg[j].kind == HP_TRACK && tg[j].id == pg->id[k]) found = 1;
        }
        if (!found) return 0;
    }
    return 1;
}
static unsigned uxl_extra_order(unsigned area, uint8_t *out)
{
    if (area >= UXL_N || area == UXL_MOVE) return 0;   /* (the setups of RANDOM, JOURNEY, SPRING, PAIR: BUILD only, owner 2026-12-19) */
    int compact = uxl.play && pls_active(&play_sets) == 1u;
    /* LEAN keeps every engine-specific page of SOUND (owner 2026-12-05) and every harmony page: without them harmony cannot be
     * switched on in PLAY (owner 2026-12-07) */
    int lean_all = area == UXL_SOUND || area == UXL_HARM;
    if (compact && area < UXL_SEQ && !lean_all) return 0;
    if (area == UXL_HARM) {
        uint8_t steps[8]; unsigned at;
        unsigned n = uxl_strip_scl(steps, &at), count = 0;
        for (unsigned i = 0; i < n; i++)
            if (steps[i] != 6u) out[count++] = (uint8_t)(UXL_EXTRA_HARM + steps[i]);   /* (CHORDS: PLAY's group A) */
        return count;
    }
    uint8_t pages[NPAGES];
    unsigned n = uxl_build_family(UXL_FAM[area], pages), count = 0;
    for (unsigned i = 0; i < n; i++) {
        if (uxl_build_group(area, pages[i]) != UXL_VIEW_EMPTY || uxl_sound_covered(&PAGES[pages[i]])) continue;
        out[count++] = (uint8_t)(UXL_EXTRA_BASE + pages[i]);
    }
    return compact && !lean_all && count ? 1u : count;
}
static int uxl_extra_available(unsigned area, unsigned group)
{
    uint8_t pages[NPAGES];
    unsigned n = uxl_extra_order(area, pages);
    for (unsigned i = 0; i < n; i++) if (pages[i] == group) return 1;
    return 0;
}
static unsigned uxl_extra_page(unsigned group)
{
    if (group >= UXL_EXTRA_HARM && group < UXL_EXTRA_HARM + 8u) {
        unsigned step = group - UXL_EXTRA_HARM;
        unsigned graph = step == 0u || step == 6u || step == 7u ? GR_LINK : step == 1u ? GR_SCALE :
                         step == 2u || step == 3u ? GR_CHORD : GR_HARMONY;
        for (unsigned i = 0; i < NPAGES; i++)
            if (PAGES[i].fam == FAM_SCL && PAGES[i].graph == graph) return i;
        return NPAGES;
    }
    return group - UXL_EXTRA_BASE;
}
static const char *uxl_extra_name(unsigned group)
{
    static const char *const harm[] = {"HARM", "KEY", "CHORD SHAPE", "EXT DETAILS",
        "GLOBAL HARMONY", "PROGRESSION", "CHORDS", "RETRIG"};
    if (group >= UXL_EXTRA_HARM && group < UXL_EXTRA_HARM + 8u) return harm[group - UXL_EXTRA_HARM];
    unsigned page = uxl_extra_page(group);
    if (page >= NPAGES) return "";
    if (PAGES[page].fam == FAM_EDIT && str_eq(PAGES[page].title, "EDIT 2")) return "ENGINE 2";
    return PAGES[page].title;
}
static void uxl_extra_enter(unsigned group)
{
    unsigned page = uxl_extra_page(group);
    if (page >= NPAGES) return;
    if (ui.home || ui.page != page) {
        ui.home = 0;
        ui.page = (uint8_t)page;
        ui.fam_last[PAGES[page].fam] = (uint8_t)page;
        page_entered();
    }
    if (group >= UXL_EXTRA_HARM && group < UXL_EXTRA_HARM + 8u) {
        unsigned step = group - UXL_EXTRA_HARM;
        link_setup_row = step == 7u;
        link_chords_row = step == 6u;
        chord_ext_row = step == 3u;
        if (harmony_edit_dur != (step == 5u)) harmony_del = 0;   /* (every knob turn in PLAY comes through here) */
        harmony_edit_dur = step == 5u;
    }
}
static int uxl_build_order_turn(uint32_t fam, int32_t dir, int wrap)
{
    if (uxl.play || ui.home || (fam != FAM_ENV && fam != FAM_LFO && fam != FAM_EDIT && fam != FAM_ARP))
        return 0;
    uint8_t list[NPAGES];
    uint32_t n = uxl_build_family(fam, list);
    for (uint32_t i = 0; i < n; i++) {
        if (list[i] != ui.page) continue;
        int32_t next = (int32_t)i + (dir > 0 ? 1 : -1);
        if (wrap && next == (int32_t)n) next = 0;
        if (next >= 0 && next < (int32_t)n) {
            ui.page = list[next];
            ui.fam_last[fam] = ui.page;
            page_entered();
        }
        return 1;
    }
    return 0;
}
#endif
static uint32_t uxl_strip_family(uint8_t list[NPAGES],uint32_t *at)
{
    uint32_t n=0;
#if CARAVEL_STASIS_EXPAND
    if(cur_page()->fam==FAM_FX)n=stasis_fx_pages(list);
    else
#endif
#if FELUCCA_HOME_PERF
    if(cur_page()->fam==FAM_GLO){
        uint32_t p=ui.page;
        for(uint32_t i=0;i<4u&&hp_global_page(p,-1)!=p;i++)p=hp_global_page(p,-1);
        list[n++]=(uint8_t)p;
        while(n<4u&&hp_global_page(p,1)!=p){p=hp_global_page(p,1);list[n++]=(uint8_t)p;}
    } else
#endif
#if UXL_SPACE_PLAY_B
    n=uxl_build_family(cur_page()->fam,list);
#else
    for(uint32_t i=0;i<NPAGES;i++)
        if(PAGES[i].fam==cur_page()->fam&&page_visible(i))list[n++]=(uint8_t)i;
#endif
    *at=n;                 /* a page SELECT's list does not have (DLY in STASIS): no strip */
    for(uint32_t i=0;i<n;i++)if(list[i]==ui.page)*at=i;
    return n;
}
static const char *uxl_strip_page_name(uint32_t i,int full)
{
    static const char *const T[][2]={{"SHM ROUTE","ROUTE"},{"SHIMMER","SHIM"},{"FX MODE","MODE"},
        {"LFO SYNC","SYNC"},{"LFO2 SYNC","SYNC2"},{"LFO DEST","DEST"},{"ENV DEST","DEST"},
        {"MACRO MAP","MAP"},{"MACRO 1-4","MAC 1-4"},{"AUTOMATION","AUTO"},{"INSERT 2","INS 2"},{"EDIT 1","EDIT1"},{"EDIT 2","EDIT2"},
        {"VOICE 2","VOICE2"},{"LANES 2","LANE2"},{"OPERATOR","OPER"},{"OPERATOR 2","OPER 2"},{"SEM MODE","SEM"}};
    uint8_t body=uxl_compact_page(&PAGES[i]);
    const char *s=body?uxl_compact_name(body):PAGES[i].title;
    if(!full)for(uint32_t k=0;k<NELEM(T);k++)if(str_eq(s,T[k][0]))return T[k][1];
    return s;
}
/* Names around the current position; returns the count, *at the current place. */
#if UXL_SPACE_PLAY_B
static uint32_t uxl_strip_build_names_marked(const char *name[UXL_STRIP_NAMES],uint32_t *at,uint32_t *badges)
#else
static uint32_t uxl_strip_build_names(const char *name[UXL_STRIP_NAMES],uint32_t *at)
#endif
{
    static const char *const SCL[8][2]={{"HARM","HARM"},{"KEY","KEY"},{"CHORD SHAPE","SHAPE"},{"EXT DETAILS","EXT"},
        {"GLOBAL HARMONY","GLOBAL"},{"PROGRESSION","PROG"},{"CHORDS","CHORDS"},{"RETRIG","RETRIG"}};
    uint8_t list[NPAGES], step[8];
    int scl=cur_page()->fam==FAM_SCL;
    uint32_t n=scl?uxl_strip_scl(step,at):uxl_strip_family(list,at);
#if UXL_SPACE_PLAY_B
    uint32_t area=uxl_build_area(cur_page()->fam);
    if(badges) *badges=0;
#endif
    for(int32_t i=0;i<UXL_STRIP_NAMES;i++){
        int32_t p=(int32_t)*at+i-UXL_STRIP_AT, full=i==UXL_STRIP_AT;
        name[i]=p<0||p>=(int32_t)n?"":scl?SCL[step[p]][full?0:1]:uxl_strip_page_name(list[p],full);
#if UXL_SPACE_PLAY_B
        if (badges && p >= 0 && p < (int32_t)n &&
            (scl || uxl_build_member(area, list[p])))                    /* every harmony page is in every set */
            *badges |= 1u << i;
#endif
    }
    return n;
}
#if UXL_SPACE_PLAY_B
static __attribute__((unused)) uint32_t uxl_strip_build_names(const char *name[UXL_STRIP_NAMES],uint32_t *at)
{
    return uxl_strip_build_names_marked(name, at, 0);
}
#endif
/* Where the current BUILD page has its strip, 0: none (not a ring-built page,
 * or nothing else for SELECT to reach). Pages whose bottom rows hold other
 * content (SAVE, MIXER, EVOLVE, the flat pages) are not ring-built. */
static int32_t uxl_strip_build_y(void)
{
    uint8_t list[NPAGES], step[8];
    uint32_t at=0;
    if(!uxl_ring_page() || sel_mode()!=SEL_PAGE)return 0;
    /* count and place only: the header asks every frame. A title is dropped
     * only where the highlighted tab is the shown page. */
    uint32_t n=cur_page()->fam==FAM_SCL?uxl_strip_scl(step,&at):uxl_strip_family(list,&at);
#if UXL_SPACE_PLAY_B
    if(at>=n)return 0;
#else
    if(n<2u || at>=n)return 0;
#endif
#if UXL_SPACE_PLAY_B
    return uxl_compact_page(cur_page()) ? UXL_STRIP_Y : UXL_STRIP_PLAY_Y;
#else
    return uxl_compact_page(cur_page())?UXL_STRIP_Y:UXL_STRIP_RING_Y;
#endif
}
/* A ring page's HELP lies over its strip row: the header then names the page. */
static int uxl_strip_build_names_page(void)
{
    int32_t y=uxl_strip_build_y();
    return y && (y==UXL_STRIP_Y || !uxl_help_line());
}
static __attribute__((noinline)) void uxl_strip_build(int32_t y)
{
    const char *name[UXL_STRIP_NAMES];
    uint32_t at=0;
    if(uxl_strip_build_y()!=y)return;
#if UXL_SPACE_PLAY_B
    uint32_t badges, n=uxl_strip_build_names_marked(name,&at,&badges);
    uxl_strip_paint_badges(y,name,n,at,badges,1);
#else
    uint32_t n=uxl_strip_build_names(name,&at);
    uxl_strip_paint(y,name,n,at);
#endif
}
#endif
#if CARAVEL_UX_SHARED_PAGES && CARAVEL_UX_EVOLVE
/* Configured pattern, not an audio meter or a promise of recorded repeats.
 * Hollow full-height bars preserve the pattern in bypass/zero depth. */
enum { UXL_SL_SOLID, UXL_SL_OUTLINE, UXL_SL_GATE, UXL_SL_REPEAT };
static uint32_t uxl_slicer_step_style(uint32_t mode, uint32_t depth, uint32_t bit)
{
    if (bit) return UXL_SL_SOLID;
    if (mode == SL_OFF || !depth) return UXL_SL_OUTLINE;
    return mode == SL_STUT ? UXL_SL_REPEAT : UXL_SL_GATE;
}
static int32_t uxl_slicer_gate_height(uint32_t depth)
{
    const int32_t h = 16 - (int32_t)(depth * 16u / 127u);
    return depth && h == 16 ? 15 : h; /* keep configured closed steps distinct at low DEPTH */
}
static void uxl_slicer_pattern_paint(uint32_t pat, uint32_t mode, uint32_t depth, uint32_t cur)
{
    for (uint32_t i = 0; i < 16u; i++) {
        const int32_t x = 24 + (int32_t)i * 12, y = 108, hb = 16;
        const uint32_t style = uxl_slicer_step_style(mode, depth, (pat >> i) & 1u);
        const uint32_t active = mode != SL_OFF && i == cur;
        const uint16_t col = mode == SL_OFF ? T_DIM : active ? T_ACCENT : T_THEME;
        if (style == UXL_SL_OUTLINE)
            cv_frame(x, y, 9, hb, col);
        else if (style == UXL_SL_REPEAT) {
            for (int32_t yy = y; yy < y + hb; yy += 3)
                cv_rect(x, yy, 9, 1, col);
        } else if (style == UXL_SL_GATE) {
            const int32_t h = uxl_slicer_gate_height(depth);
            if (h) cv_rect(x, y + hb - h, 9, h, col);
            else cv_rect(x, y + hb, 9, 1, col); /* zero reference, not residual gain */
        } else
            cv_rect(x, y, 9, hb, col);
        if (active) cv_rect(x, y - 4, 9, 2, T_ACCENT); /* shape cue also in MONO */
    }
    /* Mode is already a discrete choice above the pattern. Only distinguish
     * an enabled but depth-zero dry pattern; no repeated GATE/STUT caption. */
    if(mode!=SL_OFF&&!depth)uxl_text_c(120,128,&AF_S,"DRY PAT",T_TEXT);
}
#endif

#if UXL_PCP
static void uxl_build_columns(const dual_t *dd, unsigned act, const page_t *const rps[2])
{
    uxl_pcp_t o;
    memset(&o, 0, sizeof o);
    memset(o.live, 255, sizeof o.live);
    unsigned hot = ui.hot_t ? ui.hot_col : 255u;
    if (cur_page()->graph == GR_MACRO) {
        uxl_tg_t tg[4];
        uxl_group(UXL_SHAPE, 1, tg);
        uxl_pcp_get(&o, tg, 4);
        for (unsigned k = 0; k < 4u; k++) o.noeff[k] = (uint8_t)hp_macro_noeffect(song.sel, k);   /* routes set, none that moves anything */
    }
    for (unsigned k = 0; cur_page()->graph != GR_MACRO && k < 4u; k++) {
        int32_t value;
        const param_desc_t *d = uxl_c_card(dd, rps[act], act, k, &value);
        if (!d || !d->label || !d->label[0] || d->label[0] == '-') continue;
        const char *unit;
        param_format(d, value, o.t[k], &unit);
        if (d->fmt == F_ENUM && d->names)                  /* param_format keeps 5 letters (the knob cards of the old pages): a chip names the choice whole (FOLLOW, CUSTOM) */
            str_cpy(o.t[k], d->names[value < d->min ? d->min : value > d->max ? d->max : value], sizeof o.t[k]);
        if (unit && *unit && str_len(o.t[k]) + 2u < sizeof o.t[k]) {
            str_cpy(o.t[k] + str_len(o.t[k]), " ", sizeof o.t[k] - str_len(o.t[k]));
            str_cpy(o.t[k] + str_len(o.t[k]), unit, sizeof o.t[k] - str_len(o.t[k]));
        }
        str_cpy(o.l[k], d->label, sizeof o.l[k]);
        o.norm[k] = uxl_slot_pos(d, value);
        int32_t span = d->max - d->min;
        o.neutral[k] = d->min < 0 && span > 0 ? (int8_t)((-d->min) * 127 / span) : -1;
        o.en[k] = d->fmt == F_ENUM;
        if (fx_delay_suspended(rps[act], k)) {
            o.blocked[k] = 1;
            o.en[k] = 1;
            str_cpy(o.t[k], "OFF", sizeof o.t[k]);
        }
#if CARAVEL_UX_BUILD_FX_PLAY_STYLE && CARAVEL_STASIS2
        if (uxl_stasis_build_page(rps[act]) && d->names == N_STWINDOW && uxl_stasis_history_locked()) {
            o.blocked[k] = 1;
            o.en[k] = 1;
            str_cpy(o.t[k], "LOCK", sizeof o.t[k]);
        }
#endif
        if (dd && dd->kind == DK_CHEXT && act) {
            chext_view_t detail;
            chext_view(k, &detail);
            str_cpy(o.t[k], detail.value, sizeof o.t[k]);
            o.en[k] = 1;
            o.blocked[k] = detail.disabled;
        }
        o.glob[k] = rps[act] && rps[act]->scope == SC_GLOBAL;
        if (rps[act] && rps[act]->scope == SC_TRACK) o.noeff[k] = (uint8_t)uxl_envdest_noeffect_id(TSEL, rps[act]->id[k]);   /* ENV DEST: no consumer in this engine */
        if (rps[act] && (rps[act]->scope == SC_TRACK || rps[act]->scope == SC_ENGINE))
            o.noeff[k] |= (uint8_t)uxl_sound_noeffect_id(TSEL, rps[act]->id[k]);   /* SOUND: SEM STATE under BP / HP, SEM SHP without PWM, HADES PW outside PULSE */
        hp_ref_t r;
        if (uxl_inter_ref(k, &r)) { o.live[k] = (uint8_t)uxl_pcp_live(r, d); o.orig[k] = (uint8_t)(uxl_orig_pos(r, d) + 1); }
        o.n = k + 1u;
    }
    if (!uxl_strip_build_names_page())      /* rule 3: one page name per view; the strip names this page */
        cv_free_text(12, 30, &AF_M, cur_page()->title, T_TEXT, T_BG, 216);
#if FXA_SHM_PAGES && CARAVEL_STASIS2 && CARAVEL_STASIS_EXPAND
    if (stasis_build_kind(rps[act]) == SB_SETUP) {
        char status[40];
        unsigned actual = (unsigned)clamp(st.active_quality, 0, 2);
        perf_format(status, sizeof status, "ACTIVE %s%s", N_STWINDOW[actual],
                    actual != (unsigned)clamp(st_expand.quality, 0, 2) ? " / PENDING" : "");
        cv_text(12, 49, &AF_S, status, T_MID);
    }
#endif
    unsigned kind = UXL_PCP_BARS;
    if (cur_page()->fam == FAM_ARP) kind = cur_page()->graph == GR_ARP ? UXL_PCP_ARP : UXL_PCP_ARP2;
    if (cur_page()->fam == FAM_GLO) kind = UXL_PCP_TEMPO;
    uxl_pcp_t visible = o;
    for (unsigned k = 0; k < 4u; k++)
        if (o.live[k] <= 127u) visible.norm[k] = o.live[k];
    int engine_graphic = 0;
    if (cur_page()->fam == FAM_EDIT && uxl_build_group(UXL_SOUND, ui.page) == 0u) {
        uxl_tg_t knobs[4];
        uxl_legacy_group(UXL_SOUND, 0, knobs);
        engine_graphic = 1;
        for (unsigned k = 0; k < 4u; k++)
            if (knobs[k].id != cur_page()->id[k]) engine_graphic = 0;
    }
    uxl_eng_style = (uint8_t)uxl_eng_style_of(TSEL->engine);   /* every BUILD page's panel (owner 2026-12-05), not only EDIT's */
#if UXL_BUILD_PAGE_SETS
    if (uxl_chords_view()) {                           /* CHORDS: PLAY's page, its painter (no D-G verbs: hold SEL is SEL SET here) */
        uxl_tg_t tg[4];
        uxl_legacy_group(UXL_HARM, 0, tg);
        uxl_pcp_harm(tg, 4, hot);
    } else
#endif
    {
    if (engine_graphic && uxl_pcp_engine_case(TSEL->engine) >= 0)
        uxl_pcp_engine(uxl_pcp_engine_case(TSEL->engine), &visible, hot);
    else
        uxl_pcp_graphics(kind, &visible, hot);
    uxl_pcp_foot(&o, hot, ui.hot_t != 0);
    }
    for (unsigned k = 0; k < 4u; k++) {
        hp_ref_t r;
        if (!uxl_inter_ref(k, &r)) continue;
        int x = 36 + (int)k * 56;
        if (uxl.inter) {
            if (uxl_inter_in(k)) cv_rect(x - 3, 184, 7, 7, T_ACCENT);
            else cv_frame(x - 3, 184, 7, 7, T_TEXT);
        } else if (uxl_morph_has(r)) cv_rect(x - 2, 185, 5, 5, T_THEME);
    }
    if (ui.msg_t) {                                    /* (60 cm rule 2026-12-18: in M, over the marks' row while it shows) */
        cv_rect(4, 184, 232, 14, T_BG);                /* (below the K tags' lower edge) */
        cv_free_text(8, 184 - AF_M_CAP_Y + 1, &AF_M, ui.msg, T_TEXT, T_BG, 224);   /* capitals y185..195, a bracket to 198: whole above the strip (y199) */
    }
    if (uxl_in_extra) uxl_strip_play(UXL_STRIP_PLAY_Y);   /* a BUILD body inside PLAY: PLAY's strip in the same blit (the BUILD strip, put right over by PLAY's, flickered rows 218-219) */
    else uxl_strip_build(UXL_STRIP_PLAY_Y);
#if UXL_B_RAILS
    if (uxl_rails_page()) uxl_b_rails_paint();
#endif
}
static void uxl_build_verb_columns(uint32_t pg, const char nm[4][16], const char val[4][24], const char *st)
{
    uxl_pcp_t o;
    memset(&o, 0, sizeof o);
    memset(o.live, 255, sizeof o.live);
    if (!uxl_strip_build_names_page())      /* rule 3: one page name per view; the strip names this page */
        cv_free_text(12, 30, &AF_M, cur_page()->title, T_TEXT, T_BG, 216);
    for (unsigned k = 0; k < 4u; k++) {
        if (!nm[k][0] || nm[k][0] == '-') continue;
        str_cpy(o.l[k], nm[k], sizeof o.l[k]);
        str_cpy(o.t[k], val[k], sizeof o.t[k]);
        int frac = -1;
        if (pg == 0u) frac = uxl_ev_frac(0, k);
        if (pg == 1u && k == 2u) frac = hp_j.wait * 76 / 5;
#if CARAVEL_ELASTIC_P1
        if (pg >= 2u) frac = uxl_el_arc_frac(k, pg == 3u, 1);
#endif
        o.norm[k] = frac < 0 ? 0 : (uint8_t)(frac * 127 / 76);
        o.en[k] = frac < 0 || (pg == 0u && k >= 2u);
        o.neutral[k] = -1;
    }
    uxl_pcp_graphics(UXL_PCP_BARS, &o, ui.hot_t ? ui.hot_col : 255u);
    uxl_pcp_foot(&o, ui.hot_t ? ui.hot_col : 255u, ui.hot_t != 0);
    cv_free_text(8, 186, &AF_S, st, T_TEXT, T_BG, 224);
}
#endif
static void uxl_ring_build_paint(const dual_t *dd, uint32_t act, const page_t *const rps[2])
{
    int pic = dd && (dd->kind == DK_ENV || dd->kind == DK_LFO || (dd->kind == DK_INS && !act) || dd->kind == DK_GRAPH);   /* (INSERT: the type's curve; SLICER: the pattern) */
    uint32_t k;
    char val[12], line[24], pn[16];
    const char *unit;
    const engine_t *e = ENGINES[TSEL->eng_req % NENGINES];
    cv_rect(0, 0, 240, 240, T_BG);
#if CARAVEL_UX_SHARED_PAGES && CARAVEL_UX_EVOLVE
    if (uxl_chorus_frame_on) {
        uxl_chorus_body();
        uxl_strip_build(UXL_STRIP_Y);
#if UXL_SPACE_PLAY_B && UXL_B_RAILS
        if(uxl_rails_page())uxl_b_rails_paint();      /* BUILD draws the same lanes as PLAY on the shared bodies */
#endif
        if(ui.msg_t && uxl_chorus_notice(ui.msg))cv_free_text(4,UXL_CHO_MESSAGE_Y - 5,&AF_M,ui.msg,T_TEXT,T_BG,232);
        else if(!ui.msg_t){char writer[32];if(uxl_writer_line(0,writer))cv_free_text(4,UXL_CHO_MESSAGE_Y,&AF_S,writer,T_TEXT,T_BG,232);}
        return; /* the compact BUILD header owns page title and position */
    }
#endif
#if UXL_PCP
    uxl_build_columns(dd, act, rps);
    return;
#endif
#if CARAVEL_UX_BUILD_FX_PLAY_STYLE && CARAVEL_STASIS2 && CARAVEL_STASIS_EXPAND
    if (uxl_stasis_build_page(rps[act])) {
        /* REVERB (TYPE/CAPT/STR/MOTN) and the source pages share the scope. */
#if FXA_SHM_PAGES && !FELUCCA_FM4 && CARAVEL_UX_SHARED_PAGES && CARAVEL_UX_EVOLVE
        if (stasis_build_kind(rps[act]) == SB_SETUP) {
            /* Read the actual history tier, not the requested encoder value.
             * This status is outside the PCM DMA strips and is not a K1 card.
             * The existing HISTORY card still shows the requested tier. */
            uint32_t irq=perf_irq_save();
            uint32_t actual=(uint32_t)clamp(st.active_quality,0,2);
            int pending=actual!=(uint32_t)clamp(st_expand.quality,0,2);
            int locked=uxl_stasis_history_locked();
            perf_irq_restore(irq);
            char status[40];
            str_cpy(status,"ACT ",sizeof status);
            str_cpy(status+str_len(status),N_STWINDOW[actual],sizeof status-str_len(status));
            if(pending)str_cpy(status+str_len(status)," PEND",sizeof status-str_len(status));
            uxl_text_c(120,29,&AF_S,status,pending?T_TEXT:T_MID);
            cv_text(4,44,&AF_S,locked?"RELEASE HOLD":"K3 NEW CAPTURE",T_TEXT);
        }
#endif
#if defined(CARAVEL_STASIS_SCOPE_V6) && CARAVEL_STASIS_SCOPE_V6
        if (stviz_enabled())
        {
            stviz_paint(&stviz_frame, 0, 0);
#if CARAVEL_UX_BUILD_FX_PLAY_STYLE
            if (stasis_build_kind(rps[act]) == SB_TANK || rps[act]->graph == GR_FX) stviz_sides(&stviz_frame);
#endif
        }
        else
#endif
        {
            const char *reg = uxl_stasis_source_label();
            uxl_ring(120, 116, 40, 48, 0, 359, 0, 359, T_LINE, T_LINE);
            uxl_text_c(120, 101, &AF_S, rps[act]->title, T_TEXT);
            uxl_text_c(120, 122, &AF_S, reg, T_MID);
        }
    } else
#endif
    if (pic) {
        if (dd->kind != DK_INS && dd->kind != DK_GRAPH)
            cv_rect(88, 96, 64, 40, T_SURF);                          /* the middle: PLAY's capture band here, the page's picture in BUILD */
#if CARAVEL_UX_SHARED_PAGES && CARAVEL_UX_EVOLVE
        if(dd->kind!=DK_GRAPH)
#endif
        uxl_ring(120, 116, 40, 48, 0, 359, 0, 359, T_LINE, T_LINE);
        if (dd->kind == DK_GRAPH) {                                    /* SLICER: the 16 steps (an open step a lit bar, a closed one what DEPTH leaves, STUT dashes) */
#if CARAVEL_UX_SHARED_PAGES && CARAVEL_UX_EVOLVE
            uint32_t pat = sl_pattern(TSEL), mode = (uint32_t)TSEL->p[P_SLCR], cur = sl[TSEL - trk].idx;
            uxl_slicer_pattern_paint(pat, mode, (uint32_t)TSEL->p[P_SLDEPTH], cur);
#else
            uint32_t i, pat = sl_pattern(TSEL), mode = (uint32_t)TSEL->p[P_SLCR], cur = sl[TSEL - trk].idx;
            int32_t hb = 16, open = hb - TSEL->p[P_SLDEPTH] * hb / 127;
            for (i = 0; i < 16u; i++) {
                int32_t x = 88 + (int32_t)i * 4, y = 108;
                uint16_t col = mode != SL_OFF && i == cur ? T_ACCENT : mode == SL_OFF ? T_DIM : T_THEME;
                if ((pat >> i) & 1u)
                    cv_rect(x, y, 3, hb, col);
                else if (mode == SL_STUT) {
                    int32_t yy;
                    for (yy = y; yy < y + hb; yy += 3)
                        cv_rect(x, yy, 3, 1, col);
                } else {
                    cv_rect(x, y + hb - 2, 3, 2, i == cur && mode != SL_OFF ? T_ACCENT : T_RAISE);
                    if (open > 2)
                        cv_rect(x, y + hb - open, 3, open, i == cur && mode != SL_OFF ? T_ACCENT : T_RAISE);
                }
            }
            {
                static const char *const MD[3] = {"OFF", "GATE", "STUT"};
                uxl_text_c(120, 128, &AF_S, MD[mode % 3u], mode == SL_OFF ? T_DIM : T_MID);
            }
#endif
        } else if (dd->kind == DK_INS)
            insert_curve(TSEL, T_THEME, 95, 50, 116, 14);
        else if (dd->kind == DK_ENV)
            env_icon(92, 101, 56, 30, TSEL->p[rps[0]->id[0]], TSEL->p[rps[0]->id[1]], TSEL->p[rps[0]->id[2]], TSEL->p[rps[0]->id[3]], T_THEME);
        else
            lfo2_wave_icon(94, 101, 52, 30, TSEL->p[P_LWAVE], T_THEME);
    } else {
#if !FELUCCA_FM4
        /* A compact relationship map replaces only the previously free center
         * of KEY/CHORD/HARMONY/HARM/EXT. Orbit arcs, labels and tabs stay put. */
        uxl_hm_paint(dd, act, uxl_hm_view(dd, act));
#endif
    }
#if CARAVEL_UX_BUILD_FX_PLAY_STYLE
    if (rps[act] && str_eq(rps[act]->title, "DLY") &&
        fx_delay_suspended(rps[act], 0u))
        uxl_text_c(120, 110, &AF_S, uxl_delay_off_label(), T_DIM);
#endif
    for (k = 0; k < 4u; k++) {
        int32_t v, cx = (k & 1u) == 0u ? 4 + UXL_RING_INSET : 236 - UXL_RING_INSET, cy = k < 2u ? 46 : 150;
        const param_desc_t *d = uxl_c_card(dd, rps[act], act, k, &v);
        int hot = ui.hot_t && ui.hot_col == k, ok = d && d->label && d->label[0] && d->label[0] != '-';
        hp_ref_t r;
        int off = 0, chx;
        uint32_t bpth = 0;                                             /* BUILD's TANK: the way of this parameter (UXP_*) */
        chext_view_t cv;
#if CARAVEL_REVERB_MINIMAL && !CARAVEL_STASIS2
        if (rps[act] && rps[act]->graph == GR_STLAYER) {
            if (k == 3u) {                                             /* LAYER's fourth card: the action (ADD, BLEND, CANCEL), the state, what OCT+ does */
                const char *an = stasis_layer_can_cancel() ? "CANCEL" : song.g[G_STMODE] == 1 ? "BLEND" : "ADD";
                if (cx < 120) {
                    cv_text(cx, cy, &AF_M, an, T_TEXT);
                    cv_text(cx, cy + 21, &AF_S, stasis_layer_status(), T_ACCENT);
                } else {
                    uxl_text_r(cx, cy, &AF_M, an, T_TEXT);
                    uxl_text_r(cx, cy + 21, &AF_S, stasis_layer_status(), T_ACCENT);
                }
                continue;
            }
            off = (k == 1u && song.g[G_STMODE] == 1) || (k == 2u && song.g[G_STMODE] != 1);
        }
#endif
        if (!ok && dd && dd->kind == DK_LINK && !act && k == 2u) {      /* LINK's KEY with no source track: named, dim */
            cv_text(cx, cy, &AF_M, "KEY", T_DIM);
            cv_text(cx, cy + 21, &AF_S, "--", T_DIM);
            continue;
        }
        chx = dd && dd->kind == DK_CHEXT && act;
        if (chx) {
            chext_view(k, &cv);
            off = cv.disabled;
        }
        if (!ok)
            continue;
        if (rps[act] && fx_delay_suspended(rps[act], k)
#if CARAVEL_FX_ARCH_V2 && CARAVEL_UX_SHARED_PAGES
            && !fx_arch_shm_slot(rps[act], k)
#endif
            ) {
#if CARAVEL_UX_BUILD_FX_PLAY_STYLE
            /* Delay cannot operate with STASIS's shared source ring. Keep
             * the rail in place but show disabled controls, no false value. */
            if (str_eq(rps[act]->title, "DLY")) {
                /* Disabled rail only: no thumb implying an editable value. */
                uxl_orbit_disabled(k);
                if (cx < 120) {
                    cv_text(cx, cy, &AF_M, d->label, T_DIM);
                    cv_text(cx, cy + 21, &AF_S, "--", T_DIM);
                } else {
                    uxl_text_r(cx, cy, &AF_M, d->label, T_DIM);
                    uxl_text_r(cx, cy + 21, &AF_S, "--", T_DIM);
                }
                continue;
            }
#endif
            if (cx < 120) {
                cv_text(cx, cy, &AF_M, d->label, T_DIM);
                cv_text(cx, cy + 21, &AF_S, uxl_delay_off_label(), T_DIM);
            } else {
                uxl_text_r(cx, cy, &AF_M, d->label, T_DIM);
                uxl_text_r(cx, cy + 21, &AF_S, uxl_delay_off_label(), T_DIM);
            }
            continue;
        }
#if CARAVEL_UX_BUILD_FX_PLAY_STYLE && CARAVEL_STASIS2
        if(uxl_stasis_build_page(rps[act]) && d->names==N_STWINDOW && uxl_stasis_history_locked()) {
            /* The selected history is visible, but not editable during HOLD. */
            uxl_orbit_disabled(k);
            off=1;
        }
#endif
#if CARAVEL_STASIS2 && CARAVEL_STASIS_EXPAND && !FELUCCA_FM4
        if (rps[act] && stasis_build_kind(rps[act]) == SB_TANK)        /* BUILD's TANK is a path page: the sample line above the label */
            bpth = k == 1u ? UXP_FEED : k == 2u ? UXP_DRY : k == 3u ? UXP_HALL : UXP_NONE;
        else if (rps[act] && rps[act]->graph == GR_FX && song.g[G_RTYPE] == 3u)
            bpth = k == 1u ? UXP_CHO : k == 2u ? UXP_STS : k == 3u ? UXP_REV : UXP_NONE;
#endif
        if (!off && !(chx && k == 3u)
#if CARAVEL_UX_SHARED_PAGES && CARAVEL_UX_EVOLVE
            && !(dd && dd->kind==DK_GRAPH)
#endif
            )                                  /* (NOTES is a display: no arc) */
            uxl_orbit_arc(k, d, v, (hot ? UXL_ARC_HOT : 0) | (rps[act] && rps[act]->scope == SC_GLOBAL ? UXL_ARC_G : 0));
        {
            uint8_t nm = fmt_named;
            param_format(d, v, val, &unit);
#if !FELUCCA_FM4
            /* MODE alone needs its full role name; other named values keep
             * param_format's existing five-character presentation. */
            if (dd && dd->kind == DK_LINK && !act && k == 0u)
                str_cpy(val, d->names[harm_role(TSEL)], sizeof val);
#endif
            fmt_named = nm;
        }
        if (dd && dd->kind == DK_CHEXT && act)                          /* CHORD EXT: its own text (K4: the notes the follower takes) */
            str_cpy(val, cv.value, sizeof val), unit = "";
        str_cpy(line, val, sizeof line);
#if CARAVEL_UX_BUILD_FX_PLAY_STYLE && CARAVEL_STASIS2
        if(off && uxl_stasis_build_page(rps[act]) && d->names==N_STWINDOW)
            str_cpy(line+str_len(line)," LOCK",sizeof line-str_len(line));
#endif
        if (unit && unit[0]) {
            str_cpy(line + str_len(line), " ", sizeof line - str_len(line));
            str_cpy(line + str_len(line), unit, sizeof line - str_len(line));
        }
        {   /* Scope is per visible page row: HARMONY, REVERB and tempo
             * are global, whereas HARM/LINK, sends and engines are not. */
            int global = rps[act] && rps[act]->scope == SC_GLOBAL;
            uint16_t lc = off ? T_DIM : hot ? T_ACCENT : global ? T_THEME : T_TEXT;
            uint16_t vc = off ? T_DIM : bpth ? uxl_path_col(k) : hot ? T_ACCENT : T_MID;
            if (cx < 120) {
                cv_text(cx, cy, &AF_M, d->label, lc);
                cv_text(cx, cy + 21, &AF_S, line, vc);
            } else {
                uxl_text_r(cx, cy, &AF_M, d->label, lc);
#if CARAVEL_UX_SHARED_PAGES && CARAVEL_UX_EVOLVE
                if(dd&&dd->kind==DK_GRAPH&&k==3u){
                    /* The shortened closed steps own DEPTH in GATE.
                     * Only retain a setting mark when the pattern cannot
                     * encode the configured value (OFF/STUT/all-open). */
                    if(TSEL->p[P_SLCR]!=SL_GATE||(sl_pattern(TSEL)&65535u)==65535u){
                        int32_t n=(int32_t)(((uint32_t)clamp(v,0,127)*80u+63u)/127u);
                        cv_line(155,cy+29,234,cy+29,T_MID);
                        if(n)cv_rect(155,cy+28,n,3,hot?T_TEXT:T_THEME);
                        int32_t end=155+(n?n-1:0);
                        if(v)cv_rect(end-1,cy+27,3,5,T_TEXT);
                        else{cv_line(154,cy+27,156,cy+31,T_TEXT);cv_line(154,cy+31,156,cy+27,T_TEXT);}
                    }
                }else
#endif
                uxl_text_r(cx, cy + 21, &AF_S, line, vc);
            }
#if CARAVEL_STASIS2 && CARAVEL_STASIS_EXPAND && !FELUCCA_FM4
            if (bpth) uxl_path_swatch(k, cx, cy);
#endif
            /* global = orange arc and orange label (no G mark any more) */
        }
        if (chx && cv.detail[0]) {                                      /* the second small line: the source's chord, why a status, n of m */
            if (cx < 120)
                cv_text(cx, cy + 33, &AF_S, cv.detail, off ? T_DIM : T_MID);
            else
                uxl_text_r(cx, cy + 33, &AF_S, cv.detail, off ? T_DIM : T_MID);
        }
#if !FELUCCA_FM4
        if (dd && dd->kind == DK_LINK && !act && k == 0u)
            track_role_glyph(8, 89, harm_role(TSEL), T_TEXT);
#endif
        if (uxl_inter_ref(k, &r)) {                                    /* the mark by the name: INTERACT's set, or what a morph moves */
            int32_t mx = cx < 120 ? cx + text_w(&AF_M, d->label) + 6 : cx - text_w(&AF_M, d->label) - 14;
            if (uxl.inter) {
                if (uxl_inter_in(k)) cv_rect(mx, cy + 4, 8, 8, T_ACCENT);
                else cv_frame(mx, cy + 4, 8, 8, T_TEXT);
            } else if (uxl_morph_has(r)) {
                cv_rrect(mx + 1, cy + 5, 5, 5, 2, T_THEME, T_BG);
            }
        }
    }
    {                                                                  /* the foot line on every ring page: the sound at the left, the page's place in its family at the right */
        char pos[12];
        sound_name(TSEL, pn);
        str_cpy(line, "T", sizeof line);
        line[1] = (char)('1' + song.sel);
        line[2] = ' ';
        line[3] = 0;
        str_cpy(line + 3, eng_abbr(e->name), sizeof line - 3u);
        cv_text(8, 198, &AF_S, line, T_MID);
        cv_text(8 + text_w(&AF_S, line) + 8, 198, &AF_S, pn, T_TEXT);
        uxl_page_pos(pos, sizeof pos);
#if CARAVEL_UX_SHARED_PAGES && CARAVEL_UX_EVOLVE
        if (!uxl_strip_build_y())                       /* the strip shows the place (HELP leaves this row alone) */
#endif
        uxl_text_r(232, 198, &AF_S, pos, T_MID);
    }
#if CARAVEL_REVERB_MINIMAL && !CARAVEL_STASIS2
    if (dd && rps[act] && rps[act]->graph == GR_STLAYER) {              /* LAYER: what OCT+ and OCT- do */
        const char *aw = song.g[G_STMODE] == 1 ? "BLEND" : "ADD";                /* (in the free middle of the ring) */
        cv_key_hint(120 - kh_w(KC_OCTUP, aw) / 2, 96, KC_OCTUP, aw, 1, T_BG);
        if (stasis_layer_can_cancel())
            cv_key_hint(120 - kh_w(KC_OCTDN, "CANCEL") / 2, 118, KC_OCTDN, "CANCEL", 1, T_BG);
    }
#endif
#if UXL_SPACE_PLAY_B && UXL_B_RAILS
    if (uxl_rails_page()) uxl_b_rails_paint();         /* the same lanes as PLAY, on every BUILD ring page that keeps the columns free */
#endif
#if CARAVEL_UX_SHARED_PAGES && CARAVEL_UX_EVOLVE
    if (uxl_strip_build_y()) {                         /* the strip in the tabs' row: it has both pages of a pair */
        uxl_strip_build(UXL_STRIP_RING_Y);
        return;
    }
#endif
    {
        int32_t x = 8;
        uint32_t row;
        for (row = 0; row < (dd ? 2u : 1u); row++) {
            const char *nm = dd ? (row ? dd->bot : dd->top) : cur_page()->title;
            if (dd && row && dd->kind == DK_LINK)
                nm = "RETRIG";
            else if (dd && row && dd->kind == DK_HARMONY)
                nm = "DURATION";
            else if (dd && row && dd->kind == DK_CHEXT)
                nm = "EXT";
            if (!nm[0])
                continue;
            cv_text(x, 219, &AF_M, nm, row == act ? T_ACCENT : T_MID);
            if (row == act)
                cv_rect(x, 236, text_w(&AF_M, nm), 2, T_ACCENT);
            x += text_w(&AF_M, nm) + 18;
        }
    }
}
static void uxl_ring_build(void)
{
    uint32_t bottom = 0, row, col, sig;
    const dual_t *dd = dual_page(cur_page()) ? dual_of(cur_page(), &bottom) : 0;
    if (dd && dd->kind == DK_HARMONY && harmony_edit_dur) { /* PROGRESSION: its own body, one painter for PLAY and BUILD */
        sig = harm_prog_sig() + (uint32_t)ui.page * 257u + (ui.msg_t ? str_hash(7u, ui.msg) : 0u);
#if UXL_BUILD_PAGE_SETS
        sig = sig * 33u + pls_active(&play_sets);
#endif
        if (!ui.force && ui.graph_sig == sig)
            return;
        ui.graph_sig = sig;
        for (row = 0; row < 2u; row++) {
            uint32_t y0 = row ? 148u : 28u;
            cv_begin(240, row ? 92 : 120, T_BG); cv_bg = T_BG; cv_oy = -(int32_t)y0; uxl_y0 = (int32_t)y0;
            harm_prog_paint();
#if CARAVEL_UX_SHARED_PAGES && CARAVEL_UX_EVOLVE
#if UXL_BUILD_PAGE_SETS
            if (!uxl_in_extra)                         /* inside PLAY the strip is PLAY's own (uxl_extra_draw) */
#endif
                uxl_strip_build(uxl_strip_build_y() ? uxl_strip_build_y() : UXL_STRIP_Y);
#endif
            cv_oy = 0; cv_blit(0, (int32_t)y0);
        }
        return;
    }
#if FXA_SHM_PAGES
    if(fx_arch_ui_page(cur_page())){dd=0;bottom=0;}
#endif
    const page_t *rps[2] = {dd ? dual_row_page(dd, 0) : cur_page(), dd ? dual_row_page(dd, 1) : 0};
    if (dd && dd->kind == DK_LINK)
        bottom = link_setup_row ? 1u : 0u;
    if (dd && dd->kind == DK_HARMONY)
        bottom = 0u;
    sig = 0xB11D00u + bottom + (uint32_t)ui.page * 257u + song.sel * 31u + (uint32_t)uxl.inter * 7u + uxl.uset * 13u + (ui.hot_t ? 17u : 0u) + ui.hot_col +
          hp_rm.scope * 5u + (uint32_t)(uxl.uset & (1u << song.sel)) * 3u + (uint32_t)TSEL->eng_req * 101u;
    for (row = 0; row < (dd ? 2u : 1u); row++)
        for (col = 0; col < 4u; col++) {
            int32_t v;
            const param_desc_t *d = uxl_c_card(dd, rps[row], row, col, &v);
            sig = sig * 33u + (d ? (uint32_t)v : 0x7FFFu);
        }
#if !FELUCCA_FM4
    {   /* Redraw on mode/source/key changes or when an EXT chord becomes ready. */
        uint32_t hm = uxl_hm_view(dd, bottom);
        if (hm) sig = sig * 33u + uxl_hm_sig(hm);
    }
#endif
    sig = sig * 33u + (uint32_t)(uintptr_t)cur_page();
#if UXL_SPACE_PLAY_B
    unsigned set = pls_active(&play_sets);
    sig = sig * 33u + set + ((play_sets.custom >> set) & 1u) * 4u;
    for (unsigned i = 0; i < PLS_MASK_BYTES; i++)
        sig = sig * 33u + play_sets.mask[set][i];
#if UXL_PCP
    for (unsigned k = 0; k < 4u; k++) {
        hp_ref_t r;
        int32_t value;
        const param_desc_t *d = uxl_c_card(dd, rps[bottom], bottom, k, &value);
        if (d && uxl_inter_ref(k, &r)) sig = sig * 33u + uxl_pcp_live(r, d);
    }
#endif
    if (cur_page()->graph == GR_MACRO) {
        for (unsigned k = 0; k < 4u; k++) {
            hp_ref_t macro = {.kind=HP_MACRO, .track=song.sel, .id=k};
            sig = sig * 33u + (uint32_t)hp_get(macro);
            sig = sig * 33u + (uint32_t)hp_macro_noeffect(song.sel, k);
        }
    }
    sig = sig * 33u + TSEL->engine;                      /* the ENV DEST marker follows the engine that renders, not the requested one */
    sig = sig * 33u + (ui.msg_t ? str_hash(7u, ui.msg) : 0u);   /* the message line y193: it appears and, when its time is up, goes (it stayed on the screen) */
    sig = sig * 33u + sel_mode();
    if (cur_page()->fam == FAM_FX)
        sig = sig * 33u + (uint32_t)song.g[G_RTYPE];
#endif
#if CARAVEL_UX_SHARED_PAGES && CARAVEL_UX_EVOLVE
    uxl_chorus_frame_on=uxl_compact_page(rps[bottom]);
    if (uxl_chorus_frame_on) {
        char writer[32];uxl_writer_line(0,writer);sig=sig*33u+str_hash(7u,writer);
        sig=sig*33u+uxl_chorus_sig(0);
        sig=sig*33u+(ui.msg_t?str_hash(7u,ui.msg):0u);
    }
#endif
#if CARAVEL_UX_BUILD_FX_PLAY_STYLE && CARAVEL_STASIS2
    if (uxl_stasis_build_page(rps[bottom]))
        sig = sig * 33u + str_hash(7u,uxl_stasis_source_label()) +
              (uint32_t)uxl_stasis_history_locked()*97u;
#if FXA_SHM_PAGES && !FELUCCA_FM4 && CARAVEL_STASIS_EXPAND && CARAVEL_UX_SHARED_PAGES && CARAVEL_UX_EVOLVE
    /* A pending HISTORY can become active without another encoder turn.
     * Requested tier and lock are already part of the signature above. */
    if (uxl_stasis_build_page(rps[bottom]) && stasis_build_kind(rps[bottom]) == SB_SETUP)
        sig = sig * 33u + (uint32_t)clamp(st.active_quality,0,2);
#endif
#if !FELUCCA_FM4
    if (uxl_stasis_build_page(rps[bottom])) {
        sig = sig*33u + (uint32_t)TSEL->p[P_REV]*3u + (uint32_t)TSEL->p[P_SSEND]*5u + (uint32_t)TSEL->p[P_DRY]*7u + (uint32_t)st_hall_feed*11u + (uint32_t)st_hall_ret*13u + (uint32_t)mod_stasis.strength*17u + (uint32_t)TSEL->p[P_CHOR]*101u;
        if (rps[bottom]->graph == GR_FX || stasis_build_kind(rps[bottom]) == SB_TANK)
            sig = sig*33u + uxl_path_gate_sig();
    }
#endif
#endif
#if CARAVEL_REVERB_MINIMAL && !CARAVEL_STASIS2
    if (rps[bottom] && rps[bottom]->graph == GR_STLAYER) {                       /* the action and its state move by themselves */
        const char *ss = stasis_layer_status();
        sig = sig * 33u + (uint32_t)stasis_layer_can_cancel() + (uint32_t)song.g[G_STMODE] * 5u;
        while (*ss)
            sig = sig * 31u + (uint8_t)*ss++;
    }
#endif
    if (dd && dd->kind == DK_LFO)
        sig = sig * 33u + (uint32_t)TSEL->p[P_LWAVE];
    if (dd && dd->kind == DK_CHEXT) {                                                 /* CHORD EXT: the source chord and the notes move by themselves */
        ext_info_t ei;
        ext_info(song.sel, &ei);
        sig = sig * 33u + ei.state * 3u + ei.why * 5u + ei.have_chord * 7u + ei.root * 11u + ei.mask * 13u + ei.npc * 17u + ei.pc[0] * 19u + ei.pc[1] * 23u + ei.pc[2] * 29u + ei.mono * 31u + ei.want * 37u;
    }
    if (dd && dd->kind == DK_GRAPH)                                                   /* the SLICER's playing step and pattern (the step is drawn only with the slicer on: it runs by itself) */
        sig = sig * 33u + (TSEL->p[P_SLCR] != SL_OFF ? sl[TSEL - trk].idx * 7u : 0u) + sl_pattern(TSEL) * 131u;
#if CARAVEL_FX_ARCH_V2 && CARAVEL_UX_SHARED_PAGES
    sig=uxl_delay_off_sig(sig,rps[bottom]);
#endif
#if CARAVEL_UX_SHARED_PAGES
    sig += uxl_help_sig();
#endif
#if CARAVEL_UX_BUILD_FX_PLAY_STYLE && CARAVEL_STASIS2 && defined(CARAVEL_STASIS_SCOPE_V6) && CARAVEL_STASIS_SCOPE_V6
    if (!ui.force && ui.graph_sig == sig) {
        if (stviz_enabled()) stviz_tick();
#if UXL_SPACE_PLAY_B && UXL_B_RAILS
        uxl_b_rails_tick();
#endif
        return;
    }
#else
    if (!ui.force && ui.graph_sig == sig) {
#if UXL_SPACE_PLAY_B && UXL_B_RAILS
        uxl_b_rails_tick();
#endif
        return;
    }
#endif
    ui.graph_sig = sig;
#if CARAVEL_UX_BUILD_FX_PLAY_STYLE && CARAVEL_STASIS2 && defined(CARAVEL_STASIS_SCOPE_V6) && CARAVEL_STASIS_SCOPE_V6
    if (stviz_enabled() && stviz_snapshot(&stviz_frame)) {
        stviz_last=stviz_frame;
        stviz_has_last=1u;
    } else stviz_has_last=0u;
#endif
    cv_begin(240, 120, T_BG);
    cv_bg = T_BG;
    cv_oy = -28;
    uxl_y0 = 28;
    uxl_ring_build_paint(dd, bottom, rps);
    cv_oy = 0;
    cv_blit(0, 28);
    cv_begin(240, 92, T_BG);
    cv_bg = T_BG;
    cv_oy = -148;
    uxl_y0 = 148;
    uxl_ring_build_paint(dd, bottom, rps);
#if CARAVEL_UX_SHARED_PAGES
    uxl_help_paint();
#endif
    cv_oy = 0;
    cv_blit(0, 148);
#if CARAVEL_UX_BUILD_FX_PLAY_STYLE && CARAVEL_STASIS2 && defined(CARAVEL_STASIS_SCOPE_V6) && CARAVEL_STASIS_SCOPE_V6
    if (stviz_enabled()) {
        stviz_last_ms=fm1_ms;
        stviz_has_time=stviz_has_last;
    }
#endif
}
/* ---- BUILD in PLAY's manner: the SAVE family (USER, PRESETS, PHRASES, PROJECT, TOOLS) ----
 * The ring is the chooser: for a list (PRESETS, USER, PHRASES) its pointer is the place in the list, for PROJECT the four arcs are the
 * slots A..D, for TOOLS the four arcs are the four actions. The four corners are the four knobs (name and value, as PLAY's arcs), the
 * middle names what is chosen, a strip under the ring has the chosen entry between its neighbours, then the keys' hints and the family's
 * five pages. Data and knobs are the pages' own (the old pages' helpers): only the drawing is new. */
/* The SAVE family and the MIXER, in the manner of the HOME screen: rows as cards, the chosen one in the theme colour (E111).
 *   top      the family's pages as tabs (where you are among them)
 *   middle   four rows: USER and PHRASES and PRESETS a window of four of their list, the chosen one the second; PROJECT the four slots A..D;
 *            TOOLS the four actions; MIXER the four tracks (level, pan, send, mute)
 *   chosen row  the actions (K2..K4) as pills at its right end, the picked one filled; TOOLS: the action's word
 *   below    what K1 turns and the place in the list; the keys (OCT+ what it does, EDIT NAME, OCT- back) as keycaps
 * Data and keys are the old pages' own (foot_hint, act_col, act_ready ...): only the drawing is new. */
typedef struct { char tag[8], name[16], st[14]; uint8_t used, sel, noeff;
#if PHYS_PICS
    uint16_t pic;                                       /* PRESETS: the sound's picture + 1 (UXL_BG) */
#endif
} uxl_sv_row_t;
typedef struct {
    uint8_t kind;                                       /* 0 a list or the slots, 1 TOOLS, 2 the MIXER */
    uint8_t picked, ready;                              /* the picked action (1..4 = K1..K4), would OCT+ do something */
    uxl_sv_row_t r[4];
    char cl[4][2][12];                                  /* the bar under the rows: K1..K4 as label and value */
    uint8_t ck[4];                                      /* .. 0 empty, 1 a value (label over value), 2 an action (its word) */
    char pos[12];                                       /* the place in the list, "5/67" */
    uint8_t smalltag;                                   /* PRESETS: the tags are engine names */
    char what[28];                                      /* what the page saves or loads, in words */
    char ha[16], hb[16];
    uint8_t edit;
    char mx[4][3][14];                                  /* the MIXER: level, pan and send, per track */
    uint8_t mlv[4], mmute[4], mrev[4];
    int8_t mpan[4];
    uint8_t hot;                                        /* the knob just turned, 1..4 (0: none) */
} uxl_save_t;
static int uxl_save_page(void)
{
    if (uxl.play || ui.home || ui.menu || ui.confirm || name_on() || ui.uboot || ui.layer)
        return 0;
#if UXL_SPACE_PLAY_B
    if (cur_page()->graph == GR_MACROMAP)                 /* MACRO MAP: the same rows-and-legend body (design language C) */
        return 1;
#endif
    return cur_page()->fam == FAM_SAVE || cur_page()->graph == GR_TRK;
}
/* the SAVE pages' foot: OCT+ left, EDIT NAME in the middle, OCT- right (no: 0, none). "SAVE NAME CANCEL" is as wide as
 * the row: it goes out to x 2..237 and the middle one sits between the others (2.3.0 drew OCT- over NAME); a longer
 * action leaves no room and NAME gives way */
static void uxl_sv_keys(const char *act, const char *no, int edit, int ready)
{
    const int32_t wl = act[0] && act[0] != '-' ? kh_w(KC_OCTUP, act) : 0, wr = no ? kh_w(KC_OCTDN, no) : 0;
    const int32_t we = edit ? kh_w(KC_EDIT, "NAME") : 0, in = we && wl + we + wr > 216 ? 2 : 6;
    const int32_t lo = in + wl, hi = 240 - in - wr;
    if (wl) cv_key_hint(in, 222, KC_OCTUP, act, ready ? 1 : 0, T_BG);         /* (dim while the picked action would do nothing) */
    if (we && hi - lo - we >= 4)
        cv_key_hint(in == 6 && lo + 6 <= 120 - we / 2 && 120 + we - we / 2 + 6 <= hi ? 120 - we / 2 : (lo + hi - we) / 2,
                    222, KC_EDIT, "NAME", 1, T_BG);
    if (wr) cv_key_hint(hi, 222, KC_OCTDN, no, 1, T_BG);
}
static void uxl_sv_win(uint32_t cur, uint32_t n, uint32_t *first)
{
    uint32_t f = cur > 0u ? cur - 1u : 0u;
    if (n > 4u && f + 4u > n)
        f = n - 4u;
    if (n <= 4u)
        f = 0u;
    *first = f;
}
static void uxl_sv_cell(uxl_save_t *m, uint32_t c, uint32_t kind, const char *label, const char *val)
{
    m->ck[c] = (uint8_t)kind;
    str_cpy(m->cl[c][0], label, sizeof m->cl[c][0]);
    str_cpy(m->cl[c][1], val ? val : "", sizeof m->cl[c][1]);
}
static void uxl_save_model(uxl_save_t *m)
{
    uint32_t g = cur_page()->graph, i, first, n;
    char tag[8], nm[16];
    memset(m, 0, sizeof *m);
    m->hot = (uint8_t)(ui.hot_t ? ui.hot_col + 1u : 0u);
#if UXL_SPACE_PLAY_B
    if (g == GR_MACROMAP) {                             /* MACRO MAP: the four slots of one macro (HOME performance model) */
        const hp_macro_t *mc = &hp.macro[song.sel][hp_macro_sel];
        hp_macro_view_t mv;
        char nb[4];
        m->kind = 3;
        hp_macro_view(song.sel, hp_macro_sel, &mv);
        for (i = 0; i < 4u; i++) {
            const hp_route_t *rt = &mc->route[i];
            const param_desc_t *pd = hp_desc(rt->ref);
            m->r[i].tag[0] = (char)('1' + i);
            str_cpy(m->r[i].name, pd ? pd->label : rt->ref.kind ? "UNAVAIL" : "EMPTY", sizeof m->r[i].name);
            m->r[i].used = pd != 0;
            m->r[i].noeff = mv.cls[i] == HP_RT_INERT || mv.cls[i] == HP_RT_CANCEL;   /* set, but hp_begin moves nothing */
            m->r[i].sel = i == hp_route_sel;
            m->mpan[i] = (int8_t)clamp(rt->amount, -64, 63);
        }
        {
            const hp_route_t *rt = &mc->route[hp_route_sel & 3u];
            const param_desc_t *pd = hp_desc(rt->ref);
            char am[8];
            str_cpy(m->what, "MACRO 1 ON T1", sizeof m->what);
            m->what[6] = (char)('1' + hp_macro_sel);
            m->what[12] = (char)('1' + song.sel);
            fmt_int(nb, (int32_t)hp_macro_sel + 1);
            uxl_sv_cell(m, 0, 1, "MACRO", nb);
            fmt_int(nb, (int32_t)hp_route_sel + 1);
            uxl_sv_cell(m, 1, 1, "SLOT", nb);
            uxl_sv_cell(m, 2, 1, "PARAM", pd ? pd->label : rt->ref.kind ? "UNAVAIL" : "NONE");
            fmt_int(am, rt->amount);
            uxl_sv_cell(m, 3, 1, "AMOUNT", am);
        }
        return;
    }
#endif
    if (g == GR_TRK) {                                  /* the MIXER */
        char sn[16];
        const char *un;
        m->kind = 2;
        for (i = 0; i < NTRK; i++) {
            const track_t *tk = &trk[i];
            m->r[i].tag[0] = 'T';
            m->r[i].tag[1] = (char)('1' + i);
            str_cpy(m->r[i].name, ENGINES[tk->eng_req % NENGINES]->name, sizeof m->r[i].name);
            sound_name(tk, sn);
            str_cpy(m->r[i].st, sn, sizeof m->r[i].st);
            m->r[i].sel = i == song.sel;
            {
                static const uint8_t ID[3] = {P_LEVEL, P_PAN, P_REV};
                uint32_t j;
                for (j = 0; j < 3u; j++) {
                    param_format(&TP[ID[j]], tk->p[ID[j]], m->mx[i][j], &un);
                    if (un && un[0]) {
                        str_cpy(m->mx[i][j] + str_len(m->mx[i][j]), " ", sizeof m->mx[i][j] - str_len(m->mx[i][j]));
                        str_cpy(m->mx[i][j] + str_len(m->mx[i][j]), un, sizeof m->mx[i][j] - str_len(m->mx[i][j]));
                    }
                }
            }
            m->mlv[i] = (uint8_t)clamp(tk->p[P_LEVEL], 0, 127);
            m->mrev[i] = (uint8_t)clamp(tk->p[P_REV], 0, 127);
            m->mpan[i] = (int8_t)clamp(tk->p[P_PAN], -64, 63);
            m->mmute[i] = tk->p[P_MUTE] != 0;
        }
        uxl_sv_cell(m, 0, 1, "LEVEL", m->mx[song.sel % NTRK][0]);
        uxl_sv_cell(m, 1, 1, "PAN", m->mx[song.sel % NTRK][1]);
        uxl_sv_cell(m, 2, 1, "REV", m->mx[song.sel % NTRK][2]);
        uxl_sv_cell(m, 3, 1, "MUTE", m->mmute[song.sel % NTRK] ? "ON" : "OFF");
        return;
    }
    if (g == GR_BROWSE) {
        uint32_t total, cur = preset_pos(&total), e, k;
        m->kind = 0;
        m->smalltag = 1;
        fmt_int(m->pos, (int32_t)cur + 1);
        str_cpy(m->pos + str_len(m->pos), "/", sizeof m->pos - str_len(m->pos));
        fmt_int(m->pos + str_len(m->pos), (int32_t)total);
        if (cur >= total)
            str_cpy(m->pos, "--", sizeof m->pos);
        uxl_sv_cell(m, 0, 1, "No.", m->pos);
        uxl_sv_cell(m, 1, 1, "ENGINE", ENGINES[TSEL->eng_req % NENGINES]->name);   /* the knobs' names over K1-K4 (guess test 2026-12-18): */
        uxl_sv_cell(m, 2, 1, "FAV", preset_favorite() ? "ON" : "OFF");                /* the values were drawn alone (ANALOG OFF ALL) */
        uxl_sv_cell(m, 3, 1, "LIST", list_name(list_mode()));
        if (!total) {
            str_cpy(m->r[1].name, list_mode() == 1u ? "NO FAVORITES" : "NO SOUNDS", sizeof m->r[1].name);
            m->r[1].sel = 1;
        } else {
            uxl_sv_win(cur, total, &first);
            for (i = 0; i < 4u && first + i < total; i++) {
                e = preset_at(first + i, &k);
                if (e == NENGINES) {
                    up_slot_label(tag, k);
                    up_name(k, nm);
                } else {
#if PHYS_PICS
                    str_cpy(tag, eng_abbr(snd_kind(snd_pic(e, k))), sizeof tag);
#else
                    str_cpy(tag, eng_abbr(ENGINES[e]->name), sizeof tag);
#endif
                    str_cpy(nm, ENGINES[e]->presets[k].name, sizeof nm);
                }
#if PHYS_PICS
                m->r[i].pic = (uint16_t)(snd_pic(e, k) + 1u);
#endif
                str_cpy(m->r[i].tag, tag, sizeof m->r[i].tag);
                str_cpy(m->r[i].name, nm, sizeof m->r[i].name);
                m->r[i].used = 1;
                m->r[i].sel = first + i == cur;
            }
        }
    } else if (g == GR_USER) {
        uint32_t cur = ui.uslot;
        n = UP_SLOTS;
        fmt_int(m->pos, (int32_t)cur + 1);
        str_cpy(m->pos + str_len(m->pos), "/", sizeof m->pos - str_len(m->pos));
        fmt_int(m->pos + str_len(m->pos), (int32_t)n);
        uxl_sv_cell(m, 0, 1, "SLOT", m->pos);
        uxl_sv_win(cur, n, &first);
        for (i = 0; i < 4u && first + i < n; i++) {
            up_slot_label(tag, first + i);
            str_cpy(m->r[i].tag, tag, sizeof m->r[i].tag);
            m->r[i].used = (uint8_t)up_used(first + i);
            if (m->r[i].used) up_name(first + i, nm); else str_cpy(nm, "EMPTY", sizeof nm);
            str_cpy(m->r[i].name, nm, sizeof m->r[i].name);
            m->r[i].sel = first + i == cur;
        }
        uxl_sv_cell(m, 1, 2, "LOAD", 0);
        uxl_sv_cell(m, 2, 2, "ERASE", 0);
        uxl_sv_cell(m, 3, 2, "SAVE", 0);
    } else if (g == GR_PATS) {
        uint32_t cur = pat_pick();
        n = pat_count();
        fmt_int(m->pos, (int32_t)cur + 1);
        str_cpy(m->pos + str_len(m->pos), "/", sizeof m->pos - str_len(m->pos));
        fmt_int(m->pos + str_len(m->pos), (int32_t)n);
        uxl_sv_cell(m, 0, 1, "PAT", m->pos);
        uxl_sv_win(cur, n, &first);
        for (i = 0; i < 4u && first + i < n; i++) {
            pat_label(first + i, tag, nm);
            str_cpy(m->r[i].tag, tag, sizeof m->r[i].tag);
            str_cpy(m->r[i].name, nm, sizeof m->r[i].name);
            m->r[i].used = 1;
            m->r[i].sel = first + i == cur;
        }
        uxl_sv_cell(m, 1, 2, "LOAD", 0);
    } else if (g == GR_SLOTS) {
        uint32_t sel = (uint32_t)song.g[G_SLOT] - 1u;
        m->pos[0] = (char)('A' + sel % 4u);
        m->pos[1] = 0;
        uxl_sv_cell(m, 0, 1, "SLOT", m->pos);
        for (i = 0; i < 4u; i++) {
            int used = graph_project_used(i);
            const char *pn = graph_project_name(i);
            m->r[i].tag[0] = (char)('A' + i);
            m->r[i].tag[1] = 0;
            m->r[i].used = (uint8_t)(used != 0);
            str_cpy(m->r[i].name, !used ? "EMPTY" : pn[0] ? pn : "USED", sizeof m->r[i].name);
            m->r[i].sel = i == sel % 4u;
        }
#if CARAVEL_UX_LAYERS
        if (!play_project_save_only) {
            uxl_sv_cell(m, 1, 2, ui.proj_erase ? "ERASE" : "NEW", 0);   /* NEW: an empty project (guess test 2026-12-18: INIT read as a sound's) */
            uxl_sv_cell(m, 2, 2, "LOAD", 0);
        }
#else
        uxl_sv_cell(m, 1, 2, ui.proj_erase ? "ERASE" : "NEW", 0);
        uxl_sv_cell(m, 2, 2, "LOAD", 0);
#endif
        uxl_sv_cell(m, 3, 2, "SAVE", 0);
    } else {                                           /* TOOLS */
        static const char *const NAMES[4] = {"PAT", "SOUND", "SEC", "SONG"};
        static const char *const DO[4] = {"CLEAR", "INIT", "DELETE", "CLEAR"};
        m->kind = 1;
        for (i = 0; i < 4u; i++) {
            m->r[i].tag[0] = 'K';
            m->r[i].tag[1] = (char)('1' + i);
            str_cpy(m->r[i].name, NAMES[i], sizeof m->r[i].name);
            str_cpy(m->r[i].st, i == 1u && ui.tl_clean && act_col() == 2u ? "CLEAN" : DO[i], sizeof m->r[i].st);
            m->r[i].used = 1;
            m->r[i].sel = act_col() == i + 1u;
        }
    }
    /* rule 4: no "SAVES EVERYTHING" / "LOADS A SOUND TO T1" / "SAVES NOTHING" lines; only the scope restriction of PLAY stays */
#if CARAVEL_UX_LAYERS
    if (g == GR_SLOTS && play_project_save_only)
        str_cpy(m->what, "SAVE PROJECT ONLY", sizeof m->what);
#endif
    if (m->kind != 2) {
        char a[16], b[16];
        foot_hint(a, b);
        str_cpy(m->ha, a, sizeof m->ha);
        str_cpy(m->hb, b, sizeof m->hb);
#if CARAVEL_UX_LAYERS
        m->edit = !play_project_save_only && foot_rename() != 0u;
#else
        m->edit = foot_rename() != 0u;
#endif
        m->picked = (uint8_t)act_col();
        m->ready = (uint8_t)(act_ready() != 0);
    }
}
static void uxl_sv_tab_name(const char *title, char *o, uint32_t n)   /* "PRESETS" -> "PRESET": the five names must fit one line */
{
    uint32_t l;
    str_cpy(o, title, n);
    l = str_len(o);
    if (l >= 7u && o[l - 1u] == 'S')
        o[l - 1u] = 0;
}
#if CARAVEL_UX_SHARED_PAGES && CARAVEL_UX_EVOLVE
/* SAVE and MIXER: the top tabs count as the page strip (owner), so the header
 * title goes, but only where one of the tabs as drawn is the shown page. */
static int uxl_save_tab_names_page(void)
{
    if(!uxl_save_page())return 0;
    if(cur_page()->graph==GR_MACROMAP)return 0;
#if CARAVEL_UX_LAYERS
    if(play_project_save_only)return cur_page()->graph==GR_SLOTS;   /* the one PROJECT pill */
#endif
    for(uint32_t k=0;k<NPAGES;k++)
        if(PAGES[k].fam==cur_page()->fam&&page_visible(k)&&!dual_bottom(&PAGES[k])&&&PAGES[k]==cur_page())return 1;
    return 0;
}
#endif
static void uxl_sv_tabs(void)                          /* the family's pages as tabs: the current one a filled pill */
{
#if CARAVEL_UX_LAYERS
    if (play_project_save_only) {
        cv_rrect(7, 30, 79, 19, 9, T_ACCENT, T_BG);
        cv_text_on(16, 33, &AF_S, "PROJECT", T_INK, T_ACCENT);
        cv_text(157, 33, &AF_S, "FROM PLAY", T_THEME);
        return; /* no USER / PRESETS / PHRASES / TOOLS shortcut */
    }
#endif
    uint32_t k, i, cnt = 0, no = 0;
    int32_t sum = 0, gap, x = 9;
    char nm[12];
    uint8_t ord[NPAGES];
#if FELUCCA_HOME_PERF
    if (cur_page()->fam == FAM_GLO) {                   /* (GLO: the order [GLO] and SELECT go, CLOCK MIXER SONG) */
        k = hp_global_page(ui.page, -8);
        ord[no++] = (uint8_t)k;
        while (no < 4u && hp_global_page(k, 1) != k)
            ord[no++] = (uint8_t)(k = hp_global_page(k, 1));
    } else
#endif
        for (k = 0; k < NPAGES; k++)
            ord[no++] = (uint8_t)k;
    for (i = 0; i < no; i++)
        if (k = ord[i], PAGES[k].fam == cur_page()->fam && page_visible(k) && !dual_bottom(&PAGES[k])) {
            uxl_sv_tab_name(PAGES[k].title, nm, sizeof nm);
            sum += text_w(&AF_S, nm);
            cnt++;
        }
    gap = cnt > 1u ? (240 - 18 - sum - 2) / (int32_t)(cnt - 1u) : 8;
    if (gap > 14) gap = 14;
    for (i = 0; i < no; i++) {
        int32_t w;
        k = ord[i];
        if (PAGES[k].fam != cur_page()->fam || !page_visible(k) || dual_bottom(&PAGES[k]))
            continue;
        uxl_sv_tab_name(PAGES[k].title, nm, sizeof nm);
        w = text_w(&AF_S, nm);
        if (&PAGES[k] == cur_page()) {
            cv_rrect(x - 3, 30, w + 6, 19, 9, T_ACCENT, T_BG);
            cv_text_on(x, 33, &AF_S, nm, T_INK, T_ACCENT);
        } else {
            cv_text(x, 33, &AF_S, nm, T_MID);
        }
        x += w + gap;
    }
}
#if UXL_SPACE_PLAY_B
/* ---- design language C on the SAVE family and the MIXER (owner 2026-12-05): rows in the colour of what they affect
 * (PROJECT, TOOLS: global, orange; USER, PRESETS, PHRASES, MIXER: this track, cyan), one corner radius, the legend under the
 * rows is K tag + name (a choice as a chip), the number of a knob only while it is turned. MIXER: three tracks (guide 1 px,
 * data 2 px, a pearl on the value; PAN from its centre) per row in the order of the legend. Rows stay in x8..231. ---- */
#define UXL_SV_LY 185                                    /* the legend: chip / name, K tag at +18 */
static int uxl_sv_danger(const char *w){return !strcmp(w,"INIT")||!strcmp(w,"NEW")||!strcmp(w,"ERASE")||!strcmp(w,"CLEAR")||!strcmp(w,"DELETE")||!strcmp(w,"CLEAN");}  /* guarded: muted frame, not equal to SAVE */
static int uxl_sv_choice(const char *label){return !strcmp(label,"MUTE")||!strcmp(label,"PARAM");}
static void uxl_sv_num(const char *src,char *o,uint32_t n)   /* "-4.0 dB" -> "-4.0": the unit goes, the legend names it */
{
    uint32_t i=0;
    while(src[i]&&src[i]!=' '&&i+1<n){o[i]=src[i];i++;}
    o[i]=0;
}
static void uxl_sv_bar(int x,int cy,int w,int a,int b,int centre,uint16_t c,int hot,uint16_t under)
{
    int lo=a<b?a:b,hi=a<b?b:a;
    cv_rect(x,cy,w,1,T_LINE);
    if(centre)cv_rect(x+w/2,cy-2,1,5,T_MID);
    if(hi>lo)cv_rect(x+lo,cy-1,hi-lo,2,c);
    if(hot){uxl_disc(x+b,cy,5,c);uxl_disc(x+b,cy,3,under);uxl_disc(x+b,cy,2,T_TEXT);}
    else{uxl_disc(x+b,cy,3,c);uxl_disc(x+b,cy,2,ux_mix(T_BG,T_TEXT,92));}
}
static void uxl_save_paint_c(const uxl_save_t *m)
{
    const uint32_t g=cur_page()->graph;
    const int mix=m->kind==2,map=m->kind==3,glob=g==GR_SLOTS||g==GR_TOOLS;
    /* PLAY's MIXER has the page strip below (UI rule 3: no second row of page tabs on top), so its rows start under the header and its
     * legend rises above the strip (it lay under it before) */
    const int pl=uxl_in_extra;                                        /* every page of the family inside PLAY: the strip below, no tab row on top, the legend above the strip (the MACRO MAP's and the SAVE pages' lay under it, K tags unreadable) */
    const int32_t Y0=mix?(pl?33:53):map?(pl?50:58):(pl?33:67),PITCH=mix?(pl?30:33):map?(pl?25:30):30,H=mix?(pl?29:30):map?(pl?23:27):27,ly=pl?157:UXL_SV_LY,DX=UXL_RING_INSET?5:0,RX=UXL_RING_INSET?5:0;
    const int32_t TY=(H-16)/2,X0=3+DX,RW=234-DX-RX,xr=230-RX;
    const uint16_t vc=uxl_dc_col(glob||g==GR_TOOLS);
    uint32_t i,c;
    char f[24],nb[12];
    cv_rect(0,0,240,240,T_BG);
    if(m->kind!=3&&!pl)uxl_sv_tabs();
    if(m->what[0]&&(!pl||map))cv_text(8,m->kind==3?32:50,&AF_M,m->what,T_TEXT);
    for(i=0;i<4u;i++){
        const uxl_sv_row_t *r=&m->r[i];
        int32_t y=Y0+(int32_t)i*PITCH;
        uint16_t bg=T_SURF,ink=r->sel?T_INK:T_TEXT;
        if(!r->tag[0]&&!r->name[0])continue;
        if(mix){
            const int mu=m->mmute[i],hotrow=r->sel&&m->hot>=1u&&m->hot<=3u;
            const int bx=124+DX,bw=66,cy0=y+6;
            const int val[3]={(int)m->mlv[i]*bw/127,(int)(m->mpan[i]+64)*bw/127,(int)m->mrev[i]*bw/127};
            uint16_t bc=mu?T_DIM:T_ACCENT;
            if(r->sel)uxl_dc_outline(X0,y,RW,H,T_ACCENT,T_SURF);
            else cv_rrect(X0,y,RW,H,UXL_DC_R,T_SURF,T_BG);
            uxl_pcp_eng_bg(UXL_BG(&trk[i]),X0+r->sel,y+r->sel,RW-2*r->sel,H-2*r->sel);   /* each row its own engine (owner 2026-12-07); inside the frame */
            cv_text(11+DX,y+TY,&AF_M,r->tag,mu?T_DIM:r->sel?T_ACCENT:T_MID);
            text_fit(f,sizeof f,r->name,&AF_M,76);
            cv_text(40+DX,y+1,&AF_M,f,mu?T_DIM:T_TEXT);
            if(mu){
                uxl_dc_outline(40+DX,y+17,44,12,T_MID,T_SURF);
                cv_text_on(40+DX+(44-text_w(&AF_S,"MUTED"))/2,y+17+CAP_IN(S,12),&AF_S,"MUTED",T_MID,T_SURF);
            }else{
                text_fit(f,sizeof f,r->st,&AF_S,76);
                cv_text(40+DX,y+16,&AF_S,f,T_MID);
            }
            for(c=0;c<3u;c++){
                const int hot=hotrow&&m->hot==c+1u;
                uxl_sv_bar(bx,cy0+(int)c*9,bw,c==1u?bw/2:0,val[c],c==1u,hot&&!mu?T_ACCENT:bc,hot,T_SURF);
                if(hot){
                    uxl_sv_num(m->mx[i][c],nb,sizeof nb);
                    uxl_text_r(xr,cy0+(int)c*9-5,&AF_S,nb,T_TEXT);
                }
            }
            continue;
        }
        if(map){                                                      /* MACRO MAP: slot, parameter, amount from its centre */
            const int hotrow=r->sel&&m->hot==4u,bx=128+DX,bw=72;
            if(r->sel)uxl_dc_outline(X0,y,RW,H,T_ACCENT,T_SURF);
            else{cv_rrect(X0,y,RW,H,UXL_DC_R,T_SURF,T_BG);uxl_pcp_eng_bg(UXL_BG(TSEL),X0,y,RW,H);}
            cv_text(11+DX,y+TY,&AF_M,r->tag,r->sel?T_ACCENT:T_MID);
            text_fit(f,sizeof f,r->name,&AF_M,82);
            cv_text(30+DX,y+TY,&AF_M,f,r->used?T_TEXT:T_DIM);
            if(r->noeff){                                                 /* set, but nothing moves: a muted frame, not the track colour */
                const char *w=text_w(&AF_S,"NO EFFECT")<=bw-6?"NO EFFECT":"NO FX";
                uxl_dc_outline(bx,y+H/2-8,bw,16,T_MID,T_SURF);
                cv_text_on(bx+(bw-text_w(&AF_S,w))/2,y+H/2-8+CAP_IN(S,16),&AF_S,w,T_MID,T_SURF);
                if(hotrow){fmt_int(nb,m->mpan[i]);uxl_text_r(xr,y+H/2-12,&AF_S,nb,T_TEXT);}
            }else if(r->used){
                uxl_sv_bar(bx,y+H/2,bw,bw/2,(int)(m->mpan[i]+64)*bw/127,1,T_ACCENT,hotrow,T_SURF);
                if(hotrow){fmt_int(nb,m->mpan[i]);uxl_text_r(xr,y+H/2-12,&AF_S,nb,T_TEXT);}
            }else cv_rect(bx,y+H/2,bw,1,T_LINE);
            continue;
        }
#if PHYS_PICS
        if(r->pic){                                                   /* PRESETS: each row with the picture of its sound, the chosen one framed (MIXER's way) */
            if(r->sel)uxl_dc_outline(X0,y,RW,H,T_ACCENT,T_SURF);else cv_rrect(X0,y,RW,H,UXL_DC_R,T_SURF,T_BG);
            uxl_pcp_eng_bg(r->pic-1u,X0+r->sel,y+r->sel,RW-2*r->sel,H-2*r->sel);
            cv_text(11+DX,y+TY+2,&AF_S,r->tag,vc);
            cv_text(57+DX,y+TY,&AF_M,r->name,r->sel?T_ACCENT:T_TEXT);
            continue;
        }
#endif
        const uint16_t rb=r->sel?vc:bg;                               /* the row's colour: its text blends against it */
        cv_rrect(X0,y,RW,H,UXL_DC_R,rb,T_BG);
        if(m->kind==1){                                               /* TOOLS: K tag, the action's name, its word at the right */
            const int32_t kx=X0+8+14,w=text_w(&AF_S,r->st)+14;
            char kt[3]={'K',(char)('1'+i),0};
            uxl_dc_outline(kx-14,y+5,28,17,r->sel?T_INK:ux_mix(T_BG,vc,70),r->sel?vc:bg);
            cv_text_on(kx-text_w(&AF_M,kt)/2,y+5+CAP_IN(M,17),&AF_M,kt,r->sel?T_INK:vc,r->sel?vc:bg);
            cv_text_on(X0+48,y+TY,&AF_M,r->name,ink,rb);
            if(r->sel){
                cv_rrect(xr-w,y+TY-2,w,19,UXL_DC_R,m->ready?T_INK:ux_mix(vc,T_INK,35),vc);
                cv_text_on(xr-w+7,y+TY+1,&AF_S,r->st,m->ready?vc:ux_mix(vc,T_INK,70),m->ready?T_INK:ux_mix(vc,T_INK,35));
            }else{                                                    /* guarded action: its word in a muted frame */
                uxl_dc_outline(xr-w,y+TY-2,w,19,T_LINE,bg);
                uxl_text_r(xr-7,y+TY+2,&AF_S,r->st,T_MID);
            }
            continue;
        }
#if !PHYS_PICS
        if(m->smalltag)cv_text_on(11+DX,y+TY+2,&AF_S,r->tag,r->sel?T_INK:vc,rb);
        else
#endif
        cv_text_on(11+DX,y+TY,&AF_M,r->tag,r->sel?T_INK:r->used?vc:T_DIM,rb);
        text_fit(f,sizeof f,r->name,&AF_M,xr-58-DX);
        cv_text_on((m->smalltag?54:52)+DX,y+TY,&AF_M,f,r->sel?T_INK:r->used?T_TEXT:T_DIM,rb);
    }
    if(m->kind==1)uxl_text_c(120,pl?186:200,&AF_S,"ERASES AND RESETS - OCT+ DOES IT",T_MID);
    if(m->kind!=1){                                                   /* K tag + name; a choice as a chip, the number while turned */
        for(c=0;c<4u;c++){
            const int cx=36+(int)c*UXL_B_W,hot=m->hot==c+1u;
            const uint16_t kc=uxl_dc_col(glob);
            if(!m->ck[c])continue;
            if(m->ck[c]==2){                                          /* an action: its word, filled when picked */
                const int pk=m->picked==c+1u;
                if(pk)uxl_dc_choice(cx,ly,52,15,m->cl[c][0],1,m->ready?kc:T_LINE);
                else if(uxl_sv_danger(m->cl[c][0]))uxl_dc_choice(cx,ly,52,15,m->cl[c][0],0,T_MID);
                else uxl_b_text(cx,ly-1,m->cl[c][0],T_TEXT);
            }else if(!strcmp(m->cl[c][0],"FAV"))                     /* PRESETS: the name in a chip, filled: a favourite */
                uxl_dc_choice(cx,ly,52,15,"FAV",!strcmp(m->cl[c][1],"ON"),kc);
            else if(!strcmp(m->cl[c][0],"LIST")&&strcmp(m->cl[c][1],"ALL")){   /* a list other than ALL: its name in the filled chip */
                char ls[16];
                str_cpy(ls,"LIST ",sizeof ls);
                str_cpy(ls+5,m->cl[c][1],sizeof ls-5u);
                uxl_dc_choice(cx,ly,52,15,ls,1,kc);
            }else if(uxl_sv_choice(m->cl[c][0]))
                uxl_dc_choice(cx,ly,52,15,m->cl[c][1],!strcmp(m->cl[c][0],"MUTE")?!strcmp(m->cl[c][1],"ON"):1,kc);
            else{
                const char *s=hot?m->cl[c][1]:m->cl[c][0];
                if(hot&&m->kind>=2){uxl_sv_num(m->cl[c][1],nb,sizeof nb);s=nb;}
                if(text_w(&AF_M,s)>54)cv_text(cx-text_w(&AF_S,s)/2,ly+3,&AF_S,s,hot?T_TEXT:kc);
                else uxl_b_text(cx,ly-1,s,hot?T_TEXT:kc);
            }
            uxl_dc_ktag(cx,ly+18,c,glob,hot);
        }
    }
    if(m->kind>=2)return;
    {
        const char *wa=m->ha+5,*wb=m->hb+5;
        uxl_sv_keys(wa,!pl||wb[0]=='C'?wb:0,m->edit,m->ready);                /* (PLAY has no page to go BACK to) */
    }
}
#endif
static void uxl_save_paint(const uxl_save_t *m)
{
#if UXL_SPACE_PLAY_B
    if(m)return uxl_save_paint_c(m);
#endif
    const int32_t Y0 = m->kind == 2 ? 53 : 67, PITCH = m->kind == 2 ? 35 : 31, H = m->kind == 2 ? 32 : 28, BY = 195, BH = 25;
    const int32_t TY = (H - 16) / 2;
    uint32_t i, c;
    char f[24];
    /* the track rails own x0..7 and x232..239: rows and the K bar keep x8..231 (DX = 5 shifts left-anchored items, the right edge moves by 5) */
    const int32_t DX = UXL_RING_INSET ? 5 : 0, RX = UXL_RING_INSET ? 5 : 0;
    uint16_t half = ux_mix(T_THEME, T_INK, 35);
    cv_rect(0, 0, 240, 240, T_BG);
    uxl_sv_tabs();
    if (m->what[0])                                                   /* what the page saves or loads, in the larger face under the tabs */
        cv_text(8, 50, &AF_M, m->what, T_TEXT);
    for (i = 0; i < 4u; i++) {
        const uxl_sv_row_t *r = &m->r[i];
        int32_t y = Y0 + (int32_t)i * PITCH, xr = 230 - RX;
        uint16_t bg = r->sel ? T_THEME : T_SURF, ink = r->sel ? T_INK : T_TEXT, dim = r->sel ? half : T_MID;
        if (!r->tag[0] && !r->name[0])
            continue;
        cv_rrect(3 + DX, y, 234 - DX - RX, H, 5, bg, T_BG);
        if (m->kind == 2) {                                           /* the MIXER: a track */
            int32_t bw = 56, fill = (int32_t)m->mlv[i] * bw / 127;
            uint16_t on = m->mmute[i] ? (r->sel ? half : T_DIM) : r->sel ? T_INK : T_ACCENT;
            cv_text(11 + DX, y + 8, &AF_M, r->tag, m->mmute[i] ? dim : r->sel ? T_INK : T_THEME);
            text_fit(f, sizeof f, r->name, &AF_M, 80);
            cv_text(40 + DX, y + 1, &AF_M, f, m->mmute[i] ? dim : ink);
            text_fit(f, sizeof f, r->st, &AF_S, 80);
            cv_text(40 + DX, y + 17, &AF_S, f, dim);
            cv_rrect(126 + DX, y + 6, bw, 7, 3, r->sel ? half : T_RAISE, bg);
            if (fill > 2)
                cv_rrect(126 + DX, y + 6, fill, 7, 3, on, r->sel ? half : T_RAISE);
            uxl_text_r(xr, y + 2, &AF_S, m->mx[i][0], m->mmute[i] ? dim : ink);
            if (m->mmute[i]) {
                cv_rrect(126 + DX, y + 17, 40, 11, 3, r->sel ? T_INK : T_KEY, bg);
                cv_text_on(131 + DX, y + 17, &AF_S, "MUTED", r->sel ? T_THEME : T_INK, r->sel ? T_INK : T_KEY);
            } else {
                cv_text(126 + DX, y + 17, &AF_S, "PAN", dim);
                cv_text(126 + DX + text_w(&AF_S, "PAN "), y + 17, &AF_S, m->mx[i][1], ink);
            }
            cv_text(178 - RX + (UXL_RING_INSET ? 2 : 0), y + 17, &AF_S, "REV", dim);   /* (left of the value, which moved in by RX) */
            uxl_text_r(xr, y + 17, &AF_S, m->mx[i][2], ink);
            continue;
        }
        if (m->smalltag)
            cv_text(11 + DX, y + TY + 2, &AF_S, r->tag, r->sel ? T_INK : T_THEME);
        else
            cv_text(11 + DX, y + TY, &AF_M, r->tag, r->sel ? T_INK : r->used || m->kind == 1 ? T_THEME : T_DIM);
        if (m->kind == 1) {                                           /* TOOLS: the action's word at the right, the picked one filled */
            int32_t w = text_w(&AF_S, r->st) + 14;
            cv_text(48 + DX, y + TY, &AF_M, r->name, ink);
            if (r->sel) {
                cv_rrect(xr - w, y + TY - 2, w, 19, 9, m->ready ? T_INK : half, bg);
                cv_text_on(xr - w + 7, y + TY + 1, &AF_S, r->st, m->ready ? T_THEME : ux_mix(T_THEME, T_INK, 70), m->ready ? T_INK : half);
            } else {
                uxl_text_r(xr - 7, y + TY + 2, &AF_S, r->st, T_MID);
            }
            continue;
        }
        text_fit(f, sizeof f, r->name, &AF_M, xr - 58 - DX);
        cv_text((m->smalltag ? 54 : 52) + DX, y + TY, &AF_M, f, r->sel ? T_INK : r->used ? T_TEXT : T_DIM);
    }
    if (m->kind == 1)
        uxl_text_c(120, 200, &AF_S, "TURN K1-K4 TO PICK, OCT+ DOES IT", T_DIM);
    if (m->kind != 1) {                                               /* the bar under the rows: K1 .. K4, what each turns or does */
        for (c = 0; c < 4u; c++) {
            int32_t x = UXL_RING_INSET ? 8 + (int32_t)c * 56 : 4 + (int32_t)c * 58, cw = UXL_RING_INSET ? 52 : 54;
            uint16_t fill = T_SURF;
            if (!m->ck[c])
                continue;
            if (m->ck[c] == 2) {                                      /* an action: filled when picked */
                int pk = m->picked == c + 1u;
                fill = pk ? (m->ready ? T_ACCENT : T_LINE) : T_RAISE;
                cv_rrect(x, BY, cw, BH, 6, fill, T_BG);
                cv_text_on(x + cw / 2 - text_w(&AF_S, m->cl[c][0]) / 2, BY + 7, &AF_S, m->cl[c][0], pk ? (m->ready ? T_INK : T_DIM) : T_TEXT, fill);
            } else {
                cv_rrect(x, BY, cw, BH, 6, fill, T_BG);
                cv_text_on(x + 5, BY + 1, &AF_S, m->cl[c][0], T_DIM, fill);
                text_fit(f, sizeof f, m->cl[c][1], &AF_S, 46);
                cv_text_on(x + 5, BY + 12, &AF_S, f, T_TEXT, fill);
            }
        }
    }
    if (m->kind == 2)
        return;
    {                                                                 /* the keys as keycaps: OCT+ (when it does something), EDIT NAME, OCT- */
        const char *wa = m->ha + 5, *wb = m->hb + 5;
        uxl_sv_keys(wa, wb, m->edit, m->ready);
    }
}
static void uxl_save_build(void)
{
    static uxl_save_t m;
    static uint32_t last;
    uint32_t h = 2166136261u, i;
    const uint8_t *b;
    uxl_save_model(&m);
    b = (const uint8_t *)&m;
    for (i = 0; i < sizeof m; i++)
        h = (h ^ b[i]) * 16777619u;
    h ^= (uint32_t)(uintptr_t)cur_page() * 31u + (ui.hot_t ? 1u : 0u);
#if CARAVEL_UX_SHARED_PAGES
    h ^= uxl_help_sig();
#endif
    if (!ui.force && h == last) {
#if UXL_SPACE_PLAY_B && UXL_B_RAILS
        uxl_b_rails_tick();
#endif
        return;
    }
    last = h;
    cv_begin(240, 120, T_BG);
    cv_bg = T_BG;
    cv_oy = -28;
    uxl_y0 = 28;
    uxl_save_paint(&m);
#if UXL_SPACE_PLAY_B && UXL_B_RAILS
    if (uxl_rails_page()) uxl_b_rails_paint();      /* SAVE family and MIXER keep x8..231 and carry the lanes */
#endif
    cv_oy = 0;
    cv_blit(0, 28);
    cv_begin(240, 92, T_BG);
    cv_bg = T_BG;
    cv_oy = -148;
    uxl_y0 = 148;
    uxl_save_paint(&m);
#if UXL_SPACE_PLAY_B && UXL_B_RAILS
    if (uxl_rails_page()) uxl_b_rails_paint();
#endif
#if CARAVEL_UX_SHARED_PAGES
    uxl_help_paint();
#endif
    cv_oy = 0;
    cv_blit(0, 148);
}
/* ---- BUILD's layers, held: PLAY's key cells in both modes since round 3 (2026-12-18, ui_layer.c draw_layer); here only the
 * header (BUILD band, its name). UXL_LY_SCL: SCL SET's four knobs (ROOT SCL CHRD VOIC), kept for the host tests ---- */
static __attribute__((unused)) const page_t UXL_LY_SCL = {"SCL", FAM_SCL, SC_TRACK, GR_SCALE, {P_ROOT, P_SCALE, P_CHRD, P_VOIC} UXL_PAGE_TAG(UXL_PAGE_NONE)};
static int uxl_eu_on(void);
static int uxl_layer_page(void)
{
    if (uxl.play || ui.menu || ui.confirm || name_on() || ui.uboot || !ui.layer)
        return 0;
    if (ui.layer == LAYER_SEQ)                          /* TOOLS: the map, but not with EUCLID open (its cells keep the old drawing) */
        return !uxl_eu_on();
    return ui.layer == LAYER_SCL || ui.layer == LAYER_GLO || ui.layer == LAYER_FX || ui.layer == LAYER_EDIT || ui.layer == LAYER_REC;
}
/* BUILD's header pieces, shared by the layers' header and the menu's: the chip (white, BUILD, with the roadworks sign) on the band, and the
 * hazard strip (the first four rows of the canvas being drawn) */
static int32_t uxl_chip(uint16_t band)                   /* returns the chip's width */
{
    int32_t cw = text_w(&AF_M, "BUILD") + 28, r;
    cv_rrect(2, 3, cw, 18, 4, T_TEXT, band);
    for (r = 0; r < 12; r++) {                              /* the roadworks sign: an amber triangle, an ink exclamation mark */
        int32_t hw = (r * 6) / 11;
        cv_rect(11 - hw, 5 + r, 2 * hw + 1, 1, T_THEME);
    }
    cv_rect(11, 9, 1, 4, T_INK);
    cv_rect(11, 14, 1, 1, T_INK);
    cv_text_on(22, 4, &AF_M, "BUILD", T_INK, T_TEXT);
    return cw;
}
/* The BUILD header is one 240x28 LCD region.
 * In particular, no intermediate "old title" or cleared stripe may be sent
 * before restoring the BUILD image: the FM-1 exposes each LCD transfer. */
static uint32_t uxl_build_head_hash;
static uint8_t uxl_build_head_owner;              /* 0: other screen, 1: BUILD page, 2: BUILD key layer */
static void uxl_hazard_at(uint32_t row)               /* the hazard rule: canvas rows row .. row + 3 */
{
    uint32_t px, py;
    for (py = 0; py < 4u; py++)
        for (px = 0; px < 240u; px++)
            cv_px[(row + py) * 240u + px] = ((px + py) / 6u) & 1u ? swap16(T_BG) : swap16(T_THEME);
}
static void uxl_hazard_rows(void) { uxl_hazard_at(24u); }
/* a page name that does not fit the header row: a short form ("MACRO MAP" -> "MAC MAP"), else the first word */
static const char *uxl_head_short(const char *title, char *buf, uint32_t n, int w)
{
    static const char *const LONG[][2] = { {"AUTOMATION", "AUTO"}, {"HARMONY", "HARM"},
                                            {"MACRO MAP", "MAC MAP"} };   /* (not "MACRO": that is MACRO 1-4) */
    uint32_t i, k;
    if (text_w(&AF_M, title) <= w) return title;
    for (i = 0; i < NELEM(LONG); i++)
        if (str_eq(title, LONG[i][0])) return LONG[i][1];
    for (k = 0; title[k] && title[k] != ' ' && k + 1u < n; k++) buf[k] = title[k];
    buf[k] = 0;
    return buf;
}
/* A message or a name in BUILD's header, readable whole (2.1 viewer report: "SEQUEN..." after SEQ + F3): at px as before
 * while it fits up to x1, else moved left as far as x0 (x0..x1 is free while it shows); a message still too long breaks
 * at a space into two rows (y 1, 13), as the sound's two rows. Only a single word wider than x0..x1 is ellipsised. */
static int32_t uxl_head_x(int32_t px, int32_t x0, int32_t x1, int32_t w)
{
    return px + w <= x1 ? px : x1 - w >= x0 ? x1 - w : x0;
}
static void uxl_head_rows(int32_t px, int32_t x0, int32_t x1, const char *a, uint16_t ia, const char *b, uint16_t ib)
{                                                       /* (60 cm rule 2026-12-18: one row in M; b, the longer name, */
    const char *t = b[0] ? b : a;                       /* says a too: FX HOLD, SEQ TOOLS) */
    int32_t w = text_w(&AF_M, t), x = uxl_head_x(px, x0, x1, w);
    (void)ib;
    cv_free_text(x, 4, &AF_M, t, b[0] ? T_TEXT : ia, T_BG, x1 - x);
}
/* a message in the header (60 cm rule 2026-12-18): one row in M where its slot x0..x1 holds it whole; else it takes the
 * whole header row for its time (uxl_head_msg_over, before the header is sent): never cut, never two rows */
static uint8_t uxl_msg_over;
static void uxl_head_msg_over(void)
{
    if (!uxl_msg_over || !ui.msg_t) { uxl_msg_over = 0; return; }
    uxl_msg_over = 0;
    cv_begin(240, 28, cv_bg);                           /* (a new canvas: what the header held is gone, for the probe too) */
    cv_free_text(120 - text_w(&AF_M, ui.msg) / 2, 4, &AF_M, ui.msg, T_TEXT, cv_bg, 236);
}
static void uxl_head_msg(int32_t px, int32_t x0, int32_t x1, const char *m)
{
    int32_t w = text_w(&AF_M, m);
    if (w <= x1 - x0) {
        int32_t x = uxl_head_x(px, x0, x1, w);
        cv_free_text(x, 4, &AF_M, m, T_TEXT, T_BG, x1 - x);
        return;
    }
    uxl_msg_over = 1;                                   /* (too wide for the slot: the whole row, uxl_head_msg_over) */
}
/* BUILD pages without the classic foot (the ring, C, SAVE and EVOLVE pages) showed no engine and no preset anywhere (owner 2026-12-05):
 * the header's free slot x106..174 carries them: two rows where the page's name is in the strip (engine, sound), else one row under the title */
static int uxl_head_sound_wanted(void)
{
    return !ui.home && !uxl.inter && !ui.msg_t && !str_eq(cur_page()->title, "MIXER") && (uxl_c_page() || uxl_ring_page() || uxl_save_page() || cur_page()->graph == GR_EVOLVE);
}
static int uxl_head_names_sound(void)                    /* the header names the sound (PLAY: always; BUILD: on these pages) whatever the message line holds */
{
    return uxl.play || (!ui.home && !uxl.inter && !str_eq(cur_page()->title, "MIXER") && (uxl_c_page() || uxl_ring_page() || uxl_save_page() || cur_page()->graph == GR_EVOLVE));
}
static void uxl_head_sound(int two_rows)
{                                                       /* (60 cm rule 2026-12-18: one row in M, the sound's name; the */
    char pn[16];                                        /* engine is on the EDIT and SOUND pages) */
    (void)two_rows;
    sound_name(TSEL, pn);
    for (uint32_t k = str_len(pn); text_w(&AF_M, pn) > 68 && k; k--) {   /* the header never ellipsises: whole words, then letters */
        uint32_t c = k;
        while (c && pn[c - 1u] != ' ') c--;
        pn[c > 1u ? c - 1u : k - 1u] = 0;
        k = str_len(pn) + 1u;
    }
    cv_free_text(106, 4, &AF_M, pn, T_TEXT, T_BG, 68);
}
static void uxl_build_head_flush(uint8_t owner)
{
    uint32_t k, hash = 2166136261u;
#if !UXL_SPACE_PLAY_B
    uxl_hazard_rows();
#endif
    uxl_head_msg_over();
    for (k = 0; k < 240u * 28u; k++)
        hash = (hash ^ cv_px[k]) * 16777619u;
    /* Redraw on content or screen ownership changes, not every 15-ms frame. */
    if (uxl_build_head_owner != owner || uxl_build_head_hash != hash || ui.force) {
        cv_blit(0, 0);
        uxl_build_head_hash = hash;
        uxl_build_head_owner = owner;
    }
}
static int uxl_menu_style(void) { return !uxl.play; }
static int uxl_build_now(void) { return !uxl.play; }
static void uxl_layer_header(void)
{
    static const char *const FAM[LAYER_N] = {"", "FX", "GLO", "SEL", "EDIT", "SEQ", "REC"}, *const TITLE[LAYER_N] = {"", "FX HOLD", "GLO SET", "SEL SET", "EDIT SET", "SEQ TOOLS", "REC SET"};
    const char *fam = FAM[ui.layer % LAYER_N], *title = TITLE[ui.layer % LAYER_N];
#if UXL_SPACE_PLAY_B
    cv_begin(240, 28, T_BG);
    cv_bg = T_BG;
    uxl_set_head(1);
    if (ui.msg_t)                                       /* x108..236 free right of the track (uxl_set_head) */
        uxl_head_msg(179, 108, 236, ui.msg);
    else {
        if (ui.layer % LAYER_N != LAYER_EDIT)          /* (EDIT SET: ALGO next to the engines read as "the engine knob") */
            uxl_algo_cue();
        uxl_head_rows(179, 144, 236, fam, T_TEXT, title, T_MID);
    }
#else
    uint16_t band = ux_mix(T_SURF, T_ACCENT, 20);
    int32_t cw;
    cv_begin(240, 28, band);
    cv_bg = band;
    cw = uxl_chip(band);
    if (ui.msg_t) {                                         /* a message takes the place of both names */
        cv_free_text(cw + 8, 4, &AF_M, ui.msg, T_TEXT, band, 238 - cw - 8);
    } else {
        cv_text(cw + 8, 4, &AF_M, fam, T_TEXT);
        uxl_text_r(236, 4, &AF_M, title, T_ACCENT);
    }
#endif
    uxl_build_head_flush(2u);
}
/* a BUILD page that is not rebuilt yet (STEP, DETAIL, AUTOMATION, MIXER, INSERT, SLICER, HARMONY, LINK ...): drawn flat, its boxes' fill gone */
static int uxl_flat_page(void)
{
    if (uxl.play || ui.home || ui.menu || ui.confirm || name_on() || ui.uboot || ui.layer)
        return 0;
    return !uxl_ring_page() && !uxl_save_page() && cur_page()->graph != GR_EVOLVE && !uxl_c_page();
}
/* The BUILD frame and header cover only the old header and outermost pixels.
 * Parameter banks, engine graphics and the existing EDIT/VIEW selection stay. */
static void uxl_build_mark(void)
{
    int cpg = 0;
#if !UXL_SPACE_PLAY_B
    char count[12], line[40]; uint32_t i, n = 0, at = 0;
    const page_t *count_page=dual_top_page(cur_page());
    if(!count_page)count_page=cur_page();
#endif
    if (uxl.play || ui.menu || ui.confirm || name_on() || ui.uboot) {
        uxl_build_head_owner = 0;                 /* screen may have replaced these rows */
        return;
    }
    if (ui.layer) {
#if CARAVEL_UX_EVOLVE
        if (!uxl_layer_page())
#endif
            uxl_build_head_owner = 0;             /* a legacy layer owns the LCD */
        return;
    }
#if UXL_SPACE_PLAY_B
    cpg = uxl_ring_page() ? 0 : uxl_c_page();
    {
        const page_t *pg = cur_page();
        int member = !ui.home && (pg->fam == FAM_SCL || uxl_build_member(uxl_build_area(pg->fam), ui.page));
        const char *title = ui.home ? "TRACKS" : pg->title;
        cv_begin(240, 28, T_BG);
        cv_bg = T_BG;
        const int pin = uxl_pin_bit() != 255u;          /* an editable set: the chip is the button (OCT+) */
        /* 60 cm rule 2026-12-18: a message in M wider than x106..174 (left of the chip) takes the track's place too */
        const int wide = ui.msg_t && !uxl.inter && (member || pin) && text_w(&AF_M, ui.msg) > 68;
        const int32_t mx0 = wide ? 82 : 106;
        uxl_head_no_track = (uint8_t)wide;
        uxl_set_head(1);
        uxl_head_no_track = 0;
        if (ui.home && !ui.msg_t && !uxl.inter)
            uxl_algo_cue();
        /* the setup of a verb (RANDOM, JOURNEY, SPRING, PAIR: no PLAY page of their own): the whole right side names it */
        const int setup = !ui.home && !ui.msg_t && !uxl.inter && pg->fam == FAM_LFO && uxl_build_group(UXL_MOVE, ui.page) == UXL_VIEW_EMPTY;
        const int sym = !setup && !uxl_head_sound_wanted() && !ui.home && !ui.msg_t && !uxl.inter && !str_eq(pg->title, "MIXER");   /* no preset text in this header: the engine's symbol takes the left of the title slot */
        const int32_t tx = sym ? 124 : 106, tw = sym ? 50 : 68;
        if (member) {
            if (!uxl.inter && !ui.msg_t && (uxl_strip_build_names_page() || uxl_save_tab_names_page())) {      /* rule 3: the strip names the page, the header only says IN PLAY */
                if (pin) uxl_pc_in_play_btn(175, 5, 1); else uxl_pc_in_play(175, 5);
                if (uxl_head_sound_wanted()) uxl_head_sound(1);
            } else {
                /* one row (UI-18): the name left of the chip, x104..174 is free now that the set pills are gone */
                char hb[20];
                const int sw = uxl_head_sound_wanted();
                (void)sw;                               /* (60 cm rule 2026-12-18: one row in M; the strip does not name */
                if (ui.msg_t && !uxl.inter)             /* the page here, so the row is the page's name, not the sound) */
                    uxl_head_msg(mx0, mx0, 174, ui.msg);
                else cv_free_text(tx, 4, &AF_M, uxl.inter ? "INTERACT" : uxl_head_short(title, hb, sizeof hb, (int)tw), T_TEXT, T_BG, tw);
                if (pin) uxl_pc_in_play_btn(175, 5, 1); else uxl_pc_in_play(175, 5);
            }
        } else if (pin && !uxl.inter) {                 /* not in this set: the muted frame says so and that OCT+ adds it */
            const int sw = uxl_head_sound_wanted();
            if (!ui.msg_t && !(uxl_strip_build_names_page() || uxl_save_tab_names_page())) {
                char hb[20];                            /* (the page's name: the strip does not say it) */
                cv_free_text(tx, 4, &AF_M, uxl_head_short(title, hb, sizeof hb, (int)tw), T_TEXT, T_BG, tw);
            } else if (ui.msg_t) {
                uxl_head_msg(mx0, mx0, 174, ui.msg);
            } else if (sw) {
                uxl_head_sound(1);
            }
            uxl_pc_in_play_btn(175, 5, 0);
        } else if (setup) {
            char sb[16];
            str_cpy(sb, title, 9);
            str_cpy(sb + str_len(sb), " SETUP", 7);
            cv_free_text(106, 4, &AF_M, sb, T_TEXT, T_BG, 132);
        } else if (uxl.inter || ui.msg_t || !(uxl_strip_build_names_page() || uxl_save_tab_names_page())) {
            {
                char hb[20];
                if (ui.msg_t && !uxl.inter)             /* (no sound rows with a message: x106..236 free) */
                    uxl_head_msg(178, 106, 236, ui.msg);
                else
                    cv_free_text(178, 4, &AF_M, uxl.inter ? "INTERACT" : uxl_head_short(title, hb, sizeof hb, 62), T_TEXT, T_BG, 62);
            }
            if (uxl_head_sound_wanted()) uxl_head_sound(1);
        } else {
            uxl_head_transport();
            if (uxl_head_sound_wanted()) uxl_head_sound(1);
        }
        if (sym) uxl_eng_sym(106, 7, ENGINES[TSEL->eng_req % NENGINES]->name);
        uxl_build_head_flush(1u);
    }
#else
#if CARAVEL_UX_EVOLVE
    cpg = uxl_ring_page() ? 0 : uxl_c_page();
#endif
    if (!ui.home)
        for (i = 0; i < NPAGES; i++)
            if (PAGES[i].fam == cur_page()->fam && page_visible(i) && !dual_bottom(&PAGES[i])) {
                n++; if (&PAGES[i] == count_page) at = n;
            }
    fmt_int(count, (int32_t)(at ? at : 1));
    str_cpy(count + str_len(count), "/", sizeof count - str_len(count));
    fmt_int(count + str_len(count), (int32_t)(n ? n : 1));
#if CARAVEL_FX_ARCH_V2 && CARAVEL_UX_SHARED_PAGES && CARAVEL_STASIS_EXPAND
    if(!ui.home && cur_page()->fam==FAM_FX)uxl_page_pos(count,sizeof count);
#endif
    uint16_t band = ux_mix(T_SURF, T_ACCENT, 20);       /* BUILD's header band: the surface tinted with the accent (a cool slate on AMBER, grey on GREY) */
    cv_begin(240, 28, band); cv_bg = band;
    {   /* one row in the larger face: the chip, the block (named like its PLAY area), the screen's name at the right; a message takes the place of both
         * names while it shows. (The pages' own foot lines and tabs say where in the block a page is; the second small line is gone.) */
        static const char *const BLK[FAM_COUNT] = {"TRACKS", "SHAPE", "MOVE", "SPACE", "HARM", "SOUND", "MIX", "SAVE", "ARP", "SEQ", "TRK"};
        const char *blk = ui.home ? "TRACKS" : BLK[cur_page()->fam < FAM_COUNT ? cur_page()->fam : 0u];
        int32_t cw = uxl_chip(band), x0 = cw + 8;
#if CARAVEL_UX_SHARED_PAGES
        /* Positive membership only on exact mapped pages.
         * Dedicated 5x9 slot between BUILD chip and text, shape works in MONO. */
        if (!ui.home) {
            int32_t x;
            int member = uxl_play_page_find(cur_page(),0,0);
            for (x = 0; x < 5; x++) {
                if (member || x == 0 || x == 4)
                    cv_rect(cw + 3 + x, 8 + x, 1, 9 - 2*x, T_TEXT);
                else {
                    cv_rect(cw + 3 + x, 8 + x, 1, 1, T_TEXT);
                    cv_rect(cw + 3 + x, 16 - x, 1, 1, T_TEXT);
                }
            }
            x0 += 3;
        }
#endif
        char tt[28];
        const char *ttl = ui.home ? "OVERVIEW" : cur_page()->title;
        str_cpy(tt, ttl, sizeof tt);
#if CARAVEL_UX_SHARED_PAGES && CARAVEL_UX_EVOLVE
        if(!ui.home&&!uxl.inter&&uxl_compact_page(cur_page())) {
            char pos[12],track[3]={'T',(char)('1'+song.sel),0};
            uxl_page_pos(pos,sizeof pos);
            cv_text(x0,5,&AF_S,track,T_ACCENT);
            if(!uxl_strip_build_y()) {            /* else the strip names the page and shows its place */
                cv_free_text(x0+text_w(&AF_S,track)+8,4,&AF_M,uxl_compact_name(uxl_compact_page(cur_page())),T_TEXT,band,
                             236-x0-text_w(&AF_S,track)-text_w(&AF_S,pos)-16);
                uxl_text_r(236,5,&AF_S,pos,T_MID);
            }
            uxl_build_head_flush(1u);
            return;
        }
#endif
        if (!ui.home && cur_page()->graph == GR_EVOLVE) {     /* (these pages have no foot line: the place in the family goes after the title) */
            char ps[12];
            uxl_page_pos(ps, sizeof ps);
            str_cpy(tt + str_len(tt), " ", sizeof tt - str_len(tt));
            str_cpy(tt + str_len(tt), ps, sizeof tt - str_len(tt));
        }
#if CARAVEL_UX_EVOLVE
        if (uxl.inter) {                                    /* INTERACT: the count, and the four columns: in the set (filled), not (open) or no target (dash) */
            char hd[24];
            uint32_t c;
            str_cpy(hd, "INTERACT ", sizeof hd);
            fmt_int(hd + str_len(hd), (int32_t)(uxl.uset & (1u << song.sel) ? uxl_set_count(song.sel) : 0u));
            str_cpy(hd + str_len(hd), "/32", sizeof hd - str_len(hd));
#if CARAVEL_UX_SHARED_PAGES
            cv_free_text(x0, 6, &AF_S, hd, T_TEXT, band, (!ui.home && !cpg ? 162 : 238) - x0);
#else
            cv_text(x0, 4, &AF_M, hd, T_TEXT);
#endif
            if (!ui.home && !cpg)
                for (c = 0; c < 4u; c++) {
                    hp_ref_t r;
#if CARAVEL_UX_SHARED_PAGES
                    int32_t x = 166 + (int32_t)c * 18;
#else
                    int32_t x = x0 + text_w(&AF_M, hd) + 10 + (int32_t)c * 22;
                    if (x + 14 > 238)
                        break;
#endif
                    if (!uxl_inter_ref(c, &r))
                        cv_rect(x + 2, 12, 10, 1, T_MID);
                    else if (uxl_inter_in(c))
                        cv_rect(x, 6, 14, 12, T_ACCENT);
                    else
                        cv_frame(x, 6, 14, 12, T_TEXT);
                }
        } else
#endif
#if CARAVEL_UX_BUILD_FX_PLAY_STYLE
        /* A first-use FX quick-layer tip is only meaningful on the FX
         * entry page. Every other message and the timer stay untouched. */
        if (ui.msg_t && !(cur_page()->fam == FAM_FX &&
                          str_eq(ui.msg, "HOLD [FX] QUICK") &&
                          !str_eq(cur_page()->title, "FX"))) {
#else
        if (ui.msg_t) {
#endif
            cv_free_text(x0, 4, &AF_M, ui.msg, T_TEXT, band, 238 - x0);
        } else {
#if CARAVEL_UX_SHARED_PAGES && CARAVEL_UX_EVOLVE
            char writer[32];
            if(uxl_writer_line(0,writer)){
                cv_free_text(x0,1,&AF_S,tt,T_TEXT,band,238-x0);
                cv_free_text(x0,12,&AF_S,writer,T_TEXT,band,238-x0);
            }else
#endif
            {
            int32_t tw = text_w(&AF_M, tt), bw = text_w(&AF_M, blk);
#if !FELUCCA_FM4
            const page_t *pg = cur_page();
            /* HARM's second row edits the global bus despite sharing the
             * track page. Never trade either existing name for the glyph. */
            if (!ui.home && !ui.msg_t && pg->fam != FAM_SAVE && pg->fam != FAM_GLO &&
                (pg->scope == SC_TRACK || pg->scope == SC_ENGINE) &&
                !(pg->graph == GR_LINK && link_setup_row) &&
                x0 + 18 + bw + 10 + tw <= 238) {
                track_role_glyph(x0, 6, harm_role(TSEL), T_TEXT);
                x0 += 18;
            }
#endif
#if CARAVEL_UX_SHARED_PAGES && CARAVEL_UX_EVOLVE
            if (uxl_strip_build_names_page() || uxl_save_tab_names_page())   /* a strip or tab names the page: the block alone */
                cv_text(x0, 4, &AF_M, blk, T_TEXT);
            else
#endif
            if (x0 + bw + 10 + tw > 238)                    /* too long for both: the title alone, at the left */
                cv_free_text(x0, 4, &AF_M, tt, T_TEXT, band, 238 - x0);
            else {
                cv_text(x0, 4, &AF_M, blk, T_TEXT);
                uxl_text_r(236, 4, &AF_M, tt, T_ACCENT);
            }
            }
        }
    }
    uxl_build_head_flush(1u);
#if CARAVEL_UX_SHARED_PAGES && CARAVEL_UX_EVOLVE
    if(uxl.inter)return; /* INTERACT owns its body, including membership marks. */
#endif
#endif /* UXL_SPACE_PLAY_B else-branch (closed here in the PLAY/BUILD line) */
#if CARAVEL_UX_EVOLVE
    if (!ui.home && cur_page()->graph != GR_EVOLVE && !cpg && !uxl_ring_page() && !uxl_save_page()) {   /* a dot on each card whose parameter RANDOM and JOURNEY move (the ring pages mark their own) */
        uint32_t c, bottom = 0;
        int32_t y = 31, dx = 48;
        if (dual_page(cur_page())) {                    /* two banks: the dot on the one the knobs act on (its label row) */
            (void)dual_of(cur_page(), &bottom);
            y = bottom ? 108 : 58;
            dx = 46;
        }
        for (c = 0; c < 4u; c++) {
            hp_ref_t r;
            if (uxl_inter_ref(c, &r) && uxl_morph_has(r))
                lcd_fill(3 + 59 * (int32_t)c + dx, y, 6, 6, T_THEME);
        }
    }
#endif
    /* (no outer frame any more: every page block that was blitted full width over it, each frame, made it flicker on a panel,
     * 67 times a second, and the owner does not want it; BUILD is told apart by its header, and is to be rebuilt as a whole, see
     * docs/BUILD_NEUE_UI_PLAN) */
}
#if UXL_BUILD_PAGE_SETS
static void ui_draw_page(uint32_t counting);
static void uxl_extra_draw(void)
{
    uxl_extra_enter(uxl_group_now());
    uint32_t sig = uxl_play_sig(), graph = ui.graph_sig, foot = ui.foot_sig;
    int forced = ui.force;
    uint32_t lower = cv_lower_blits;
    uxl.play = 0;
    uxl_in_extra = 1u;
    const int own = cur_page()->fam == FAM_SAVE || cur_page()->fam == FAM_SEQ;   /* these have no PLAY strip: their lower rows (key hints, notes) are the body's */
    cv_clip_y0 = 28u; cv_clip_y1 = own ? 240u : UXL_STRIP_Y;   /* the body reaches neither PLAY's head nor its strip and widget: they are never wiped, so nothing flashes */
    ui_draw_page((uint32_t)seq_counting());
    cv_clip_y0 = 0u; cv_clip_y1 = 240u;
    uxl_in_extra = 0u;
    uxl.play = 1;
    /* a body that was painted (a HOT frame, a message) wiped the rows of PLAY's page strip: the strip and the widget come back with it */
    if (!forced && sig == uxl.sig && graph == ui.graph_sig && foot == ui.foot_sig && lower == cv_lower_blits) return;
    uxl.sig = sig;
    if (ui.menu || ui.confirm || name_on() || ui.uboot || ui.layer) return;
    cv_begin(240, 28, T_BG); cv_bg = T_BG;
    /* 60 cm rule 2026-12-18: a page name wider than x178..236 in M takes the sound's place (it is never cut) */
    const int wide_t = own && !ui.msg_t && text_w(&AF_M, cur_page()->title) > 58;
    uxl_head_no_name = (uint8_t)wide_t;
    uxl_set_head(0);
    uxl_head_no_name = 0;
    if (own) {
        if (ui.msg_t) {                                  /* a message takes the place of the sound's and the page's names, as in BUILD */
            if (text_w(&AF_M, ui.msg) <= 118) {       /* (60 cm rule 2026-12-18: in M; too wide: the whole row) */
                cv_rect(120, 0, 120, 28, T_BG);
                cv_free_text(120, 4, &AF_M, ui.msg, T_TEXT, T_BG, 118);
            } else {
                cv_begin(240, 28, T_BG);
                cv_free_text(120 - text_w(&AF_M, ui.msg) / 2, 4, &AF_M, ui.msg, T_TEXT, T_BG, 236);
            }
        } else if (wide_t)
            uxl_text_r(236, 4, &AF_M, cur_page()->title, T_TEXT);
        else
            cv_free_text(178, 4, &AF_M, cur_page()->title, T_TEXT, T_BG, 58);
        cv_blit(0, 0);
        return;
    }
    uxl_head_transport(); cv_blit(0, 0);
    /* Remove the complete BUILD tab row before placing PLAY's higher row. Strip and widget in ONE canvas and blit: two blits left the strip's
     * position bar (rows 217-219) over the widget's top rows for the time between them (the flicker of the page strip). */
    cv_begin(240, 240 - UXL_STRIP_Y, T_BG); cv_bg = T_BG;
    cv_oy = -UXL_STRIP_Y;
    uxl_strip_play(UXL_STRIP_Y);
    cv_rect(0, 218, 240, 22, T_BG);                    /* the widget's rows start clean, as in its own canvas */
    {
        unsigned frame = uxl_chorus_frame_on;
        uxl_chorus_frame_on = 1u;
        uxl_paint_widget();
        uxl_chorus_frame_on = (uint8_t)frame;
    }
    cv_oy = 0; cv_blit(0, UXL_STRIP_Y);
    /* a capture write fell inside the widget: the strip again next frame, not the whole page */
    if (ui.force) { ui.force = 0; uxl.sig = ~sig; }
}
#endif

#endif
