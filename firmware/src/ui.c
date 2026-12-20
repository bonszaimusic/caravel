/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Leo Kuroshita (@kurogedelic), Hügelton Instruments */
/* FELUCCA user interface.
 * Flat: SURF cards and panels on the palette's background, no rules, one type family (Inter Tight, three sizes), tracks
 * named by their numbers 1..4 on a cushion (icons.c trk_icon). Four columns <-> KNOB 1..4. Rendering is lazy:
 * every element remembers what it last drew and is redrawn only on change. */
static int project_save(uint32_t slot);
static void panel_setup(void);
static void project_load(uint32_t slot);
static int autosave_boot(int allowed);
static uint32_t project_compat_warning(void);
static int project_compat_save_blocked(uint32_t slot);
static void project_compat_confirm(void);
static void project_compat_cancel(void);
#if FELUCCA_OTA
static void usb_update_yes(void);
#endif
static void project_init_runtime(void);
static uint32_t project_pattern_queue(uint32_t slot);
static int project_used(uint32_t slot);
static int up_used(uint32_t k);              /* user presets: upreset.c */
static int up_load(uint32_t k);
static uint32_t up_count(void);
static uint32_t up_nth(uint32_t n);
static uint32_t up_rank(uint32_t slot);
static uint32_t up_engine(uint32_t k);
#if CARAVEL_PHYS_BBD
static uint32_t up_model(uint32_t k);
#endif
static void up_name(uint32_t k, char *b);
static void up_slot_label(char *b, uint32_t k);
static void up_ui(uint32_t op, uint32_t k);
static int up_has_pat(uint32_t k);               /* user presets that hold a pattern */
static uint32_t up_pat_count(void);
static uint32_t up_pat_nth(uint32_t n);
static uint32_t up_pat_rank(uint32_t slot);
static void up_pat_load(track_t *t, uint32_t k);
static void up_auto_name(char *b, uint32_t e, uint32_t k);   /* naming (ui_name.c) */
static void up_ui_named(uint32_t op, uint32_t k, const char *name, uint32_t cat);
static uint32_t up_cat(uint32_t k);
static int project_save_as(uint32_t slot, const char *name);
static int project_name(uint32_t slot, char *b);
static int project_info(uint32_t slot, char *b, uint16_t *len48, uint32_t *den, uint8_t *n);
static int project_rename(uint32_t slot, const char *name);
static int project_erase(uint32_t slot);
static void project_cur_name(char *b);
static uint32_t user_of(const track_t *t)    /* user preset slot its sound came from, UP_SLOTS = none */
{
    return t->user && up_used(t->user - 1u) ? t->user - 1u : UP_SLOTS;
}
static uint32_t up_gen;                      /* bumped on every user bank change (redraws) */
#include "favorites.c"
#include "category.c"                   /* sound categories (Discussion #90): PRESETS > LIST */
/* MENU's two-valued settings (ui_menu.c MENU_FLAGS), a bit each in a byte no engine uses (as ui_layer.c layer_seen):
 * saved with the settings; 0 in older ones = every setting's default (append-only: a new setting takes a new bit,
 * its default is 0) */
#define ui_prefs (favorites.factory[15][30])
#define PREF_LATCH 1u                          /* MENU > FX LATCH ON (#40) */
#define PREF_ANIM_OFF 2u                       /* MENU > ANIM OFF (#46): values snap (no rolling digits, no glide) */
#define PREF_ACCEL 4u                          /* MENU > KNOB ACCEL ON (#52): fast turns of wide values x2..x8 */
#define PREF_USB_FIXED 8u                      /* MENU > USB LEVEL FIXED: USB audio at the full level, MASTER after */
#define PREF_BPM_LOCK 16u                      /* MENU > BPM LOCK ON (#58): SELECT sets the tempo only with GLO held */
#define PREF_LARGE 32u                         /* MENU > LARGE ON (#15, Discussion #80): big knob labels and values
                                                * (ui_draw.c large_kind); clear in every older setting = OFF */
#define PREF_SERIAL_OFF 64u                    /* MENU > USB SERIAL OFF (#67): no serial console, the device enumerates as
                                                * audio + MIDI only (usb.c usb_cdc_switch); clear in every older setting = ON */
#define PREF_RESTORE_OFF 128u                  /* MENU > RESTORE LAST OFF (1.2, Discussion #130): no autosave written, none
                                                * restored at power-on (project.c); clear in every older setting = ON */
#define fx_latch ui_prefs
/* MENU > AUDIO CLICK, CLICK LEVEL, COUNT-IN (1.1, Discussion #131; click.c, seq.c): two bits each in another byte no
 * engine uses, saved with the settings: bits 0-1 CLICK (OFF REC ON), 2-3 CLICK LEVEL (stored 0 MID, 1 LOW, 2 HIGH),
 * 4-5 COUNT-IN (OFF, 1 BAR, 2 BARS); 0 in older settings = OFF / MID / OFF, so nothing clicks or counts in that did
 * not; 3 (unknown) reads as 0 (settings_persist.c puts it back). Bit 6 (1.2): MENU > SCALE LEDS ON (Discussion #127,
 * ui_input.c scale_leds; 0 in older settings = OFF). Bit 7 (1.5.5, #208): MENU > MIDI > AUTO SELECT ON */
#define ui_rec_prefs (favorites.factory[15][28])
#define PREF_REC 0xFF00u                       /* (menu_items.c MENU_FLAGS: a bit of ui_rec_prefs, << 8) */
#define PREF_SCALE_LEDS (0x40u << 8)
#define PREF_MIDI_FOLLOW (0x80u << 8)          /* 1.5.5 (#208): MENU > MIDI > AUTO SELECT ON, bit 7 of ui_rec_prefs (0 in
                                                * every older setting = OFF; ui_input.c midi_follow) */
/* 1.2: three more two-valued MENU settings, bits of another byte no engine uses, saved with the settings; 0 in older
 * settings = today's behaviour (append-only, as ui_prefs): bit 0 DISPLAY > SCOPE MIX (Discussion #165, fx.c scope_mix),
 * bit 1 CONTROL > STEP PREVIEW ON (Discussion #169, ui_input.c step_preview), bit 2 CONTROL > CHORD ENTRY ADD (#155,
 * ui_input.c seq_entry). 1.5: bit 3 SYSTEM > HELP ON (Discussion #156, ui_help.c). 1.5.5: bit 4 CONTROL > SELECT PAGE
 * (Discussion #188, ui_input.c: SELECT steps the pages; 0 = BPM, as before); bit 5 MIDI > SCREEN WAKE PANEL (scr_input:
 * only the panel wakes SCREEN OFF, as up to 1.5.1; 0, every older setting, = +MIDI, the default: a note-on too).
 * 1.5.6: bit 6 SELECT's second bit (#84: sel_mode). Custom: bit 7 LIVE LOAD FULL */
#define ui_prefs2 (favorites.factory[15][24])
#define PREF_X 0xFF0000u                       /* (menu_items.c MENU_FLAGS: a bit of ui_prefs2, << 16) */
#define PREF_SCOPE_MIX (0x01u << 16)
#define PREF_PREVIEW (0x02u << 16)
#define PREF_CHORD_ADD (0x04u << 16)
#define PREF_HELP (0x08u << 16)
#define PREF_SEL_PAGE (0x10u << 16)
#define PREF_WAKE_PANEL (0x20u << 16)
#define PREF_SEL_HI (0x40u << 16)
#define ui_prefs3 (favorites.factory[15][13]) /* Custom settings: CPU2 and external PLAY mode; default zero. */
#define PREF_Y 0xFF000000u
#define PREF_CPU2_ON (0x01u << 24)
#define PREF_START_BAR (0x02u << 24)
#define PREF_FX_HOLD (0x04u << 24)               /* MENU > VOICES > FX HOLD ON: a factory preset load keeps the track's sends
                                                  * (ui.c load_kept); clear in every older setting = OFF, the preset's sends */
#define PREF_FULL_LOAD (0x80u << 16)             /* LIVE LOAD: PATTERN (default) / FULL; settings, not a project value */
/* MENU > CONTROL > SELECT: 0 BPM, 1 PAGE (1.5.5, #188), 2 MODW, 3 VEL (1.5.6, #84: ui_input.c sel_play), bit 4 and bit 6 of
 * ui_prefs2 (0 in every older setting = BPM; 1.5.5's PAGE keeps its bit; firmware before 1.5.6 reads MODW as BPM and
 * VEL as PAGE (its bit 4), before 1.5.5 both as BPM). Bit 7: Custom LIVE LOAD FULL. */
enum { SEL_BPM, SEL_PAGE, SEL_MODW, SEL_VEL, SEL_N };
static uint32_t sel_mode(void) {
#if FELUCCA_HOME_PERF
    return SEL_PAGE; /* Fixed navigation; preserve legacy preference bits for older builds. */
#else
    return ((ui_prefs2 >> 4) & 1u) | ((ui_prefs2 >> 5) & 2u);
#endif
}
/* Settings that were never saved start on SELECT PAGE (Custom); saved settings keep their bits, so an older 0 stays BPM
 * and a BPM chosen in the menu survives a reboot (no format change). */
static void ui_prefs_fresh(void) { ui_prefs2 = (uint8_t)(ui_prefs2 | (PREF_SEL_PAGE >> 16)); }
static void ui_message(const char *s);
static int f2_active(void);                     /* ui_f2.c: the first-start notice about an older version's data */
static int f2_input(uint32_t pressed);
static void f2_draw(void);
#ifndef CARAVEL_UX_LAYERS
#define CARAVEL_UX_LAYERS 0
#endif
/* The painters from before 2.0 that nothing reaches in the current UI; comparison builds without it keep them.
 * SAVE and MIXER: in BUILD uxl_save_page() draws those pages (draw_columns returns at once, draw_graph is not called), PLAY, HOME,
 * the menu, the dialogs and NAME branch off before, and the layers' cards are HOME's, SEL's and SEQ's only.
 * STASIS GRAIN / REGION: the ring page owns the whole screen. */
#define UI_OLD_SAVE_PAINT (!(CARAVEL_UX_LAYERS && CARAVEL_UX_EVOLVE))
#define UI_STGRAIN_RING (CARAVEL_UX_LAYERS && CARAVEL_UX_EVOLVE && CARAVEL_UX_BUILD_FX_PLAY_STYLE && CARAVEL_STASIS2 && CARAVEL_STASIS_EXPAND)
#if CARAVEL_UX_EVOLVE
static void uxl_ev_graph(void);
static void uxl_ev_cards(void);
static void uxl_evp_knob(uint32_t slot, int32_t steps);
static int uxl_c_page(void);
static const char *uxl_c_title(void);
static void uxl_cards_c(void);
static int uxl_ring_page(void);
static void uxl_ring_build(void);
#if UXL_BUILD_PAGE_SETS
static int uxl_build_order_turn(uint32_t fam, int32_t dir, int wrap);
static int uxl_build_now(void);
#endif
/* SYSTEM > PLAY LAYOUT (profile ESSENTIAL/AMBIENT/FULL/CUSTOM, ui_layout_profile.h): only where the profile decides which pages PLAY shows.
 * With the four PLAY sets (UXL_BUILD_PAGE_SETS) it does not (#59, owner 2026-12-05): no row, no menu code; the bytes of the profile stay
 * reserved in the settings (favorites.factory[14]) and are kept as they are. */
#if CARAVEL_UX_SHARED_PAGES && CARAVEL_UX_LAYERS && !UXL_BUILD_PAGE_SETS
#define CARAVEL_PROFILE_MENU 1
#else
#define CARAVEL_PROFILE_MENU 0
#endif
static int uxl_save_page(void);
static void uxl_save_build(void);
static int uxl_flat_page(void);
static int uxl_build_now(void);
static void uxl_page_pos(char *out, uint32_t cap);
static int uxl_layer_page(void);
static void uxl_layer_header(void);
#endif
#if !CARAVEL_UX_LAYERS
#define UXL_ON 0
#define UXL_PLAY 0
#define uxl_layer_blocked(l) 0
#define uxl_pv_on() 0
#define uxl_panic_poll() ((void)0)
#define uxl_harm_keys(k) (k)
#define uxl_fx_label(p) ((const char *)0)
#define uxl_fx_map_filter() ((void)0)
#define uxl_play_enter() ((void)0)
#else
static void uxl_play_enter(void);               /* ui_uxl.c: uxl is defined after this file */
#if CARAVEL_UX_SHARED_PAGES
static void uxl_mom_back(void);
static void uxl_build_page_changed(void);
#endif
#endif

/* 1.3 (Discussions #112, #134): MENU > DISPLAY > HOME, what the HOME page shows under its four cards: 0 SCOPE (the
 * oscilloscope, as before), 1 TRACKS (the four tracks as rows: ui_graph.c draw_home_tracks), 2 LEVELS (1.5, #134: the
 * rows of TRACKS, and KNOB 1..4 the LEVEL of T1..T4 in place of the engine's four: home_param). A byte of its own no
 * engine uses, saved with the settings; 0 in older settings = SCOPE; an unknown value (a later firmware's view) reads as
 * SCOPE and is kept as saved (1.3 / 1.4 read LEVELS so) */
#define ui_home_view (favorites.factory[15][26])
/* 1.5.6 (#212): MENU > DISPLAY > LEDS INV LO / INV HI: INV with the idle LEDs at the steady mid level (ui_input.c
 * ui_leds) instead of lit. The mode stays INV (settings_leds, panel.c: so firmware before 1.5.6 reads plain INV) and
 * this byte no engine uses holds the level: 1 LO, 2 HI; 0 (every older setting) or another value = INV as before.
 * Saved with the settings; read only while LEDS is INV (menu_items.c leds_row) */
#define ui_leds_inv (favorites.factory[15][25])
static uint32_t leds_inv(void) { return settings_leds == LEDS_INV && ui_leds_inv - 1u < 2u ? ui_leds_inv : 0u; }
enum { HV_SCOPE, HV_TRACKS, HV_LEVELS, HV_COUNT };
static int home_tracks(void) { return ui_home_view == HV_TRACKS || ui_home_view == HV_LEVELS; }
static int home_levels(void) { return ui_home_view == HV_LEVELS; }
enum { RP_CLICK, RP_LEVEL, RP_COUNTIN };
static uint32_t rp_get(uint32_t f)                     /* a field as the MENU steps it: 0..2 */
{
    uint32_t v = (ui_rec_prefs >> (2u * f)) & 3u;
    v = v == 3u ? 0u : v;
    return f == RP_LEVEL ? (v == 0u ? 1u : v == 1u ? 0u : 2u) : v;   /* (LEVEL: LOW MID HIGH, MID stored as 0) */
}
static void rp_apply(void)                             /* the settings into click.c / seq.c (every frame: ui_input) */
{
    click_mode = (uint8_t)rp_get(RP_CLICK);
    click_lvl = (uint8_t)rp_get(RP_LEVEL);
    cin_bars = (uint8_t)rp_get(RP_COUNTIN);
}
static void rp_put(uint32_t f, uint32_t v)
{
    uint32_t st = f == RP_LEVEL ? (v == 1u ? 0u : v == 0u ? 1u : 2u) : v % 3u;
    ui_rec_prefs = (uint8_t)((ui_rec_prefs & ~(3u << (2u * f))) | st << (2u * f));
    rp_apply();
}
/* MENU > STYLE (ui_menu.c): ST_FLAT ST_LINE (gfx.c) in another byte no engine uses, saved with the settings;
 * 0 in older ones = FLAT; 2, the retired PIXEL (1.0.1), reads as LINE; anything else unknown as FLAT (settings_persist.c). gfx.c draws from its copy, ux.style
 * (ui_draw.c style_apply) */
#define ui_style (favorites.factory[15][29])
static void draw_gaps(uint32_t y, uint32_t h);        /* (ui_draw.c) */

static uint8_t sync_reload;                  /* engine / preset / project / user preset loaded: editor RELOAD push */

#define ACC T_THEME                /* values, curves */
#define VAL(c) ((c) == ui.hot_col && ui.hot_t ? T_ACCENT : T_THEME)   /* the knob just turned: accent */
#define RATIO(d, v) ((d)->max > (d)->min ? ((int32_t)(v) - (d)->min) * 1000 / ((d)->max - (d)->min) : -1)
/* layout: header 0..24, four cards 28..72 (57 px at x 3 + 59 c),
 * the panel 76..198 (a SURF area; the graphs live in it), footer 202..240; BG between them */
#define Y_HEAD 0
#define H_HEAD 24
#define Y_LABEL 28                    /* the cards */
#define Y_SEP_END 72
#define CARD_W 57
#define CARD_H 44
#define CARD_X(c) (3 + 59 * (int32_t)(c))
#define Y_GRAPH 76                    /* the panel */
#define H_GRAPH 122
#define Y_FOOT 202
#define H_FOOT 38
/* MENU > LARGE (large_kind below): on the value pages the cards are tall (28..132) and the panel a strip
 * (136..198); elsewhere (lists, rolls, layers) the layout above, its card labels in M */
#define LG_CARD_H 104
#define LG_Y_GRAPH 136
#define LG_H_GRAPH 62

static struct {
    uint8_t home;
    uint8_t page;                /* index into PAGES */
    uint8_t fam_last[FAM_COUNT]; /* last page used per family */
    uint8_t bank;                /* SEQ: 16-step bank (follows the cursor) */
    uint8_t cursor;              /* SEQ: step being edited (STEP page KNOB 1 moves it) */
    uint8_t entry_open;          /* SEQ: keys held since the first press of this entry */
    uint8_t lane;                /* SEQ > STEP on a DRUM track (the grid): the lane the keys and KNOB 3 / 4 edit */
    uint8_t plk_src;             /* parameter locks (ui_input.c lock_*): the sound page whose KNOB 1..4 a step held
                                  * locks, PAGES index + 1; 0 = HOME's four */
    uint8_t plk_lane, plk_trk;   /* .. the grid: the lane and the track of the hits plk_rm takes away */
    uint64_t plk_rm, plk_acc;    /* .. the grid's step keys pressed on a hit (bit = step): it goes when the key is let
                                  * go, unless the key was held for a lock (its accent: plk_acc) */
    uint8_t hot_col, hot_t;      /* column whose knob was just turned (drawn white) */
    uint8_t menu;                /* 0 off, 1 list, 2 about + credits, 3 info (1.2) (HOME held) */
    uint8_t menu_sel;            /* MENU: the row (menu_items.c MI_*; its tab MI_TAB), kept while the device runs */
    uint8_t menu_row[6
#if FELUCCA_HOME_PERF
+1
#endif
];         /* MENU: the row last picked in each tab, from its first (ALGORITHM comes back to it) */
    uint16_t menu_scroll;        /* continuous ABOUT + CREDITS position, pixels */
    uint32_t menu_sig, home_t0;  /* HOME press time (btn_hold) */
    uint8_t force;               /* full redraw pending */
    uint8_t msg_t;               /* transient message frames */
    uint8_t help_t;              /* 1.5, MENU > HELP ON: frames the page's hint stays in the footer (ui_help.c) */
    uint8_t bpm_t;               /* frames the BPM stays highlighted after a SELECT turn */
    uint8_t act;                 /* action pages: the column whose action OCT+ does, + 1; 0 = none (act_col) */
    uint8_t proj_erase;          /* PROJECT KNOB 2: INIT, then ERASE */
    uint8_t tl_clean;            /* SAVE > TOOLS: KNOB 2 turned on past INIT, CLEAN INIT picked (1.5.5, #190) */
    uint32_t rec_t0;             /* REC press time: a tap arms (btn_hold, no hold: held, REC opens its layer) */
    uint32_t save_t0;           /* SAVE press time (btn_hold: held = UNDO) */
    uint8_t confirm;             /* the OCT- / OCT+ dialog: CF_*, 0 = none */
    uint8_t confirm_trk;         /* the track it clears, the slot it overwrites */
    uint8_t uslot;               /* SAVE > USER: the selected user preset slot */
    uint8_t ppick;               /* SAVE > PHRASES: the pattern picked (pat_count list index) */
    uint8_t song_row;            /* SONG: the section selected, count selects + ADD */
    uint8_t song_trk;            /* SONG: the lane (track) selected, 0..NTRK-1 */
    uint16_t ev_row;             /* SEQ > AUTOMATION (ui_events.c ev_*): the row selected (0 PLAY / CLEAR, 1 QUANTIZE, the
                                  * last + ADD; 1.2: up to EV_ROWS, past 255) */
    uint8_t ev_step, ev_id;      /* .. + ADD: the step and the parameter (or EV_CHANCE, EV_RATCH, EV_NUDGE, EV_VEL) it
                                  * adds on */
    uint16_t ev_keep;            /* .. the CHANCE / RATCH / NUDGE row being edited (its EVC code, 0 none): listed at its default */
    uint8_t ev_vel;              /* .. 1.5: the VEL rows shown (+ ADD VEL's SHOW / HIDE; off when the page is entered) */
    uint8_t uboot;               /* main.c: seconds left before UPDATE MODE (OCT- + OCT+ held), 0 = none */
    uint32_t ly_t0;              /* the layer button's press time | 1, LY_* bits (ui_layer.c layer_gesture) */
    uint8_t ly;                  /* the layer whose button is down (LAYER_*), 0 = none */
    uint8_t layer;               /* the layer whose map is shown (LAYER_*), 0 = none */
    uint8_t lock;                /* #83: the layer locked open by a double tap (LAYER_*), 0 = none (ui_layer.c) */
    uint16_t pg_down;            /* page buttons down (panel ids) that act when let go */
    uint32_t layer_sig;          /* drawn-state cache of the map */
    char msg[24];
    char msg2[24];               /* a second message, shown when the first is over */
    uint32_t enc_t[NE];
    /* drawn-state cache */
    char col[4][32];
    uint32_t graph_sig, head_sig, foot_sig, frame;
    /* rolling digits (ui_draw.c roll_*): the four card values and the header BPM */
    struct {
        char from[7];            /* the value rolling out; "" = idle */
        uint8_t t0;              /* (ui.frame) of the value's last change */
        int8_t dir;              /* +1: it went up (the old digit leaves upward), -1: down */
        uint8_t sig;             /* a card: what its value is of (label, unit, track, engine, palette) */
    } roll[5];
    int16_t roll_bpm;            /* the BPM last drawn */
    struct {                     /* MIDI LEARN (midi_learn.c; here, not loose globals: the audio ISR's data keeps its
                                  * layout and its cost, tests/target_budget.py) */
        uint8_t on;              /* MIDI LEARN is on */
        uint8_t pick, trk;
        uint16_t id;   /* a parameter picked (1): its track and P_* id */
        volatile uint8_t io[2];  /* midi_control.c ml_arm, ml_heard */
    } ml;
    volatile uint8_t mpc[NTRK];  /* MIDI Program Change per track, 0x80 | program, 0 none (midi_control.c mpc_io: here
                                  * for the same reason as ml.io; midi_pc_poll) */
} ui;

/* KEY LINK (FUN11, per track): link_src[i] 0 = off, 1..4 = follow T1..T4. A follower copies ROOT / SCL / QNT from
 * its source's own values; a linked source is not followed (no chains). RETRIG's LINK bit asks for held notes to be
 * retriggered when the source's key changes. The poll runs in the main loop; a change is visible next frame. */
static int key_link_on(void)
{
    uint32_t i;
    for (i = 0; i < NTRK; i++)
        if (link_src[i])
            return 1;
    return 0;
}
static void key_link_sync(void)
{
    uint32_t i;
    for (i = 0; i < NTRK; i++) {
        uint32_t src = link_src[i];
        track_t *t = &trk[i];
        const track_t *s;
        if (!src || src > NTRK || src == i + 1u)
            continue;
        /* KEY FROM is suspended while the track plays from HARMONY or EXT;
         * keep stored links for the next NOTES / CHORD KEY selection. Old
         * mixed combinations retain their original behavior as CUSTOM. */
        if (harmony_key_mode && (t->p[P_CSRC] || (harmony_follow[i] &&
            (t->p[P_CHRD] == CH_OFF || t->p[P_CHRD] == CH_BUS))))
            continue;
        if (link_src[src - 1u])
            continue;                                 /* no chains: only an unlinked track is a source */
        s = &trk[src - 1u];
        if (t->p[P_ROOT] != s->p[P_ROOT] || t->p[P_SCALE] != s->p[P_SCALE] || t->p[P_QUANT] != s->p[P_QUANT]) {
            t->p[P_ROOT] = s->p[P_ROOT];
            t->p[P_SCALE] = s->p[P_SCALE];
            t->p[P_QUANT] = s->p[P_QUANT];
            if (link_retrig[i] & 2u)
                link_retrig_req |= (uint8_t)(1u << i);   /* (the audio side retriggers: events_block) */
            ui.force = 1;
        }
    }
}

enum { CF_NONE, CF_CLEAR_SEQ, CF_CLEAR_TRK, CF_OVR_PROJ, CF_OVR_USER, CF_LOAD_PAT,
       CF_DEL_ROW, CF_CLEAR_SONG, CF_INIT_SOUND, CF_CLEAR_MOTION, CF_ERASE_USER, CF_ERASE_PROJ, CF_CLEAN_SOUND, CF_INIT_PROJECT, CF_COMPAT_PROJECT,
       CF_USB_UPDATE };            /* the Classic-protocol USB update asks first (usb_update.c) */
                                  /* ui.confirm: TOOLS' clears; SAVE over a used slot; a pattern over the user's steps;
                                   * USER ERASE; PROJECT ERASE (1.5.5, #199); CLEAN INIT (1.5.5, #190) */

/* MENU > DISPLAY > SCREEN OFF (1.1.5): after a while with no input on the panel the screen goes dark (the backlight
 * stays on: lcd.c lcd_power)
 * (a picture held for hours can stay faintly on the panel); the sound, the sequencer, MIDI and USB go on, the LEDs
 * stay as they are. NEVER (the default since 1.1.5.1), 5, 15, 30, 60 minutes, kept in a byte no engine uses, saved
 * with the settings (SCR_CODE). 1.1.5 stored value ^ 3, 0 (its default and every older setting) being 30 MIN; 1.1.5.1
 * reads that 0 as NEVER (the new default: the panel went dark for good on 1.1.5, see lcd.c lcd_power) and keeps the
 * other codes, 30 MIN now 4. Unknown codes read as NEVER.
 * Input is the panel's: a button or key held or pressed, a knob turned (not the editor or MASTER, an analogue pot);
 * 1.5.5: with MENU > MIDI > SCREEN WAKE +MIDI (the default; PANEL: the panel only, as before) a MIDI IN note-on too,
 * USB or TRS, on any channel that plays a track (seq.c midi_seen: the ISR only sets its bit), not clock, CC or SysEx.
 * The press, key or turn that wakes it is swallowed: no note (seq.c kb_asleep), no button, no value, until everything
 * is let go and the knobs rest for SCR_EAT_MS; a MIDI note that wakes it is not: it plays, as every MIDI note does.
 * A dialog, the count-in and the UPDATE MODE countdown keep it on (and wake it); the crash screen, UPDATE and UBOOT wake it at once (lcd_wake_now).
 * Off: lcd_power(0) (DISPOFF, SLPIN) and nothing is drawn. Waking, a frame at a time (never a wait in
 * the loop): 120 ms after the SLPIN, SLPOUT (lcd_power(1)); 120 ms after that one frame redraws everything
 * (ui.force), then DISPON (lcd_power(2)) */
#define ui_scr (favorites.factory[15][27])
/* MENU > ANIM IDLE (1.2, Discussion #135; menu_items.c, ui_input.c idle_leds): bit 0, the LEDs' idle animation, in a
 * byte no engine uses, kept with the settings; 0 in every older setting = off. The other bits: 0 (room for a delay) */
#define ui_idle (favorites.factory[15][10])
#define SCR_DEF 0u                                     /* NEVER (1.1.5.1; 1.1.5: 30 MIN) */
static const uint8_t SCR_CODE[5] = {0, 2, 1, 4, 7};    /* the stored byte of NEVER 5 15 30 60 MIN (1.1.5: 3 2 1 0 7) */
static const uint8_t SCR_DEC[8] = {0, 2, 1, 0, 3, 0, 0, 4};   /* .. and back (3: 1.1.5's NEVER; 5, 6 unknown) */
#define SCR_EAT_MS 300u
static const uint8_t SCR_MIN[5] = {0, 5, 15, 30, 60};  /* NEVER, minutes */
enum { SCR_ON, SCR_OFF, SCR_WAKE, SCR_SLPOUT, SCR_SHOW };
static struct {
    uint8_t st;                  /* SCR_*: SCR_WAKE asked, SCR_SLPOUT sent, SCR_SHOW the frame that redraws */
    uint8_t eat;                 /* the wake gesture: panel input swallowed (ui_input) */
    uint32_t idle;               /* fm1_ms of the last panel input (or blocker) */
    uint32_t t;                  /* fm1_ms of the last panel command (SLPIN, SLPOUT) */
    uint32_t eat_t;              /* fm1_ms of the last swallowed knob detent */
} scrn;
static uint32_t scr_get(void)                          /* the MENU's value: 0 NEVER .. 4 60 MIN */
{
    return ui_scr < NELEM(SCR_DEC) ? SCR_DEC[ui_scr] : SCR_DEF;
}
static void scr_put(uint32_t v)                        /* (the time counts from the change: the editor's too) */
{
    ui_scr = SCR_CODE[v < NELEM(SCR_MIN) ? v : SCR_DEF];
    scrn.idle = fm1_ms;
}
static void scr_wake(void)
{
    if (scrn.st == SCR_OFF)
        scrn.st = SCR_WAKE;
    scrn.eat = 1;
}
static void scr_wake_now(void)                         /* main.c: the crash screen, UPDATE, UBOOT */
{
    if (scrn.st != SCR_ON)
        lcd_wake_now();
    scrn.st = SCR_ON;
    scrn.idle = fm1_ms;
}
static uint8_t mf_seen;          /* 1.5.5 (#208): the MIDI IN notes of this pass (seq.c midi_seen, taken at every pass's
                                  * start: ui_input.c midi_take), bit per track; AUTO SELECT's (midi_follow) */
/* ui_input, every pass: 1 = the pass is swallowed (the screen dark or waking, or the wake gesture going on) */
static int scr_input(uint32_t pressed, uint32_t notes)
{
    uint32_t held = fm1_in.buttons | fm1_in.notes, k;
    int32_t moved = 0;
    if (pressed | notes | held | panel_moved)
        scrn.idle = fm1_ms;
    panel_moved = 0;
    if (mf_seen && !(ui_prefs2 & (PREF_WAKE_PANEL >> 16))) {     /* +MIDI: a note-on since the last pass keeps it on,
                                                                 * wakes it; nothing swallowed (the note has played) */
        scrn.idle = fm1_ms;
        if (scrn.st == SCR_OFF)
            scrn.st = SCR_WAKE;
    }
    if (scrn.st == SCR_ON && !scrn.eat)
        return 0;
    for (k = 0; k < NE; k++)                           /* (every knob's turns go) */
        moved |= panel_enc(k);
    panel_moved = 0;
    if (moved)
        scrn.eat_t = scrn.idle = fm1_ms;
    if (pressed | notes | held | (uint32_t)moved)
        scr_wake();
    if (scrn.st != SCR_ON || held || (int32_t)(fm1_ms - scrn.eat_t) < (int32_t)SCR_EAT_MS)
        return 1;
    scrn.eat = 0;                                       /* all let go, the knobs at rest: input again */
    kb_asleep = 0;
    return 0;
}
/* ui_draw, every frame: 1 = draw it */
static int scr_frame(void)
{
    uint32_t lim = SCR_MIN[scr_get()] * 60000u;
    if (ui.confirm || ui.uboot || seq_counting()
        || f2_active()
        ) {                                            /* (never dark under these) */
        scrn.idle = fm1_ms;
        if (scrn.st == SCR_OFF)
            scr_wake();
    }
    switch (scrn.st) {
    case SCR_ON:
        if (!lim || (int32_t)(fm1_ms - scrn.idle) < (int32_t)lim)   /* (signed: robust to a wrap) */
            return 1;
        lcd_power(0);
        scrn.st = SCR_OFF;
        scrn.t = fm1_ms;
        scrn.eat = 1;
        kb_asleep = 1;
        break;
    case SCR_WAKE:
        if (fm1_ms - scrn.t >= 120u) {
            lcd_power(1);
            scrn.st = SCR_SLPOUT;
            scrn.t = fm1_ms;
        }
        break;
    case SCR_SLPOUT:
        if (fm1_ms - scrn.t >= 120u) {
            scrn.st = SCR_SHOW;
            ui.force = 1;
            return 1;
        }
        break;
    case SCR_SHOW:
        return 1;
    }
    ui.msg_t = 0;                                      /* (dark: what would have shown is over; a clean page back) */
    ui.msg2[0] = 0;
    ui.hot_t = ui.bpm_t = 0;
    return 0;
}
static void scr_shown(void)                            /* after the frame: the redrawn page on */
{
    if (scrn.st != SCR_SHOW)
        return;
    lcd_power(2);
    scrn.st = SCR_ON;
    scrn.idle = fm1_ms;
}

static const page_t *page_over;   /* a quick layer's own four knobs (ui_layer.c), while it edits or draws them */
static const page_t *cur_page(void) { return page_over ? page_over : &PAGES[ui.page]; }

/* MENU > LARGE (#15, Discussion #80: what KNOB 1..4 do, in bigger type). Per page type:
 *   LK_TALL  HOME and the value pages (EDIT ENV LFO MOD FX SLICER SCL CHORD ARP VOICE, MIXER, CLOCK,
 *            TOOLS): tall cards (a K1..K4 keycap, the icon, the label in M, the value in L,
 *            in M or S when L is too wide or lacks a glyph for any value of the knob (#251: one size per knob,
 *            ui_draw.c span_face), the unit under it, the gauge), the panel a strip: HOME's
 *            scope, ENV's ADSR, LFO's wave, MIXER's four tracks (name, state, meter) small; the
 *            page's title and number in L on the others (their charts cannot be read that small);
 *   LK_LABEL the list and graph pages (PRESETS, USER, PROJECT, PHRASES, SONG, the piano roll and the drum grid,
 *            AUTOMATION, SLICES), HOME with MENU > HOME TRACKS (1.3) and the quick layers' maps: the layout as it
 *            is, the card labels in M;
 *   LK_OFF   LARGE off; the menu (its own LARGE: ui_menu.c), the dialogs and NAME keep their own layout in every case. */
enum { LK_OFF, LK_LABEL, LK_TALL };
static uint32_t large_kind(void)
{
    uint32_t g;
    if (ui.layer)                                       /* (60 cm rule 2026-12-18: a quick layer's card labels in M,
                                                         * LARGE or not) */
        return LK_LABEL;
    if (!(ui_prefs & PREF_LARGE))
        return LK_OFF;
#if FELUCCA_PAIR_MORPH
    if (ui.home && ep.on) return LK_LABEL;
#endif
    if (ui.home)                                        /* (HOME > TRACKS: its rows need the panel, the cards as on */
        return home_tracks() ? LK_LABEL : LK_TALL;      /* a list page; the rows' names in M: draw_home_tracks) */
    g = cur_page()->graph;
#if FELUCCA_HOME_PERF
    if (g == GR_MACRO || g == GR_MACROMAP || g == GR_HOMEEDIT) return LK_LABEL;
#endif
#if FELUCCA_PAIR_MORPH
    if (g == GR_PAIR) return LK_LABEL;
#endif
#if CARAVEL_UX_EVOLVE
    if (g == GR_EVOLVE) return LK_LABEL;
#endif
    return g == GR_BROWSE || g == GR_SLOTS || g == GR_USER || g == GR_PATS || g == GR_SONG || g == GR_ROLL ||
           g == GR_SLICES || g == GR_EVENTS ? LK_LABEL : LK_TALL;
}
/* the geometry of the page shown: the cards' height, the panel's top and height */
static uint32_t card_h(void) { return large_kind() == LK_TALL ? LG_CARD_H : CARD_H; }
static uint32_t graph_y(void) { return large_kind() == LK_TALL ? LG_Y_GRAPH : Y_GRAPH; }
static uint32_t graph_h(void) { return large_kind() == LK_TALL ? LG_H_GRAPH : H_GRAPH; }
static int large_face_has(const char *s)                /* every glyph of s in the sparse L face */
{
    for (; *s; s++)
        if (glyph_at(&AF_L, fold(&AF_L, (uint8_t)*s)) < 0)
            return 0;
    return 1;
}
static int32_t ink_w(const aafont_t *f, const char *s)
{
    int32_t b[4];
    text_ink(f, s, b);
    return b[2] > b[0] ? b[2] - b[0] : 0;
}

/* the quick layers (ui_layer.c): a button held, the keys and KNOB 1..4 are its shortcuts, its map over the page */
enum { LAYER_NONE, LAYER_FX, LAYER_GLO, LAYER_SCL, LAYER_EDIT, LAYER_SEQ, LAYER_REC, LAYER_N };
static void draw_layer(void);
static const char *layer_head(void);
static int layer_locked(void);
static uint32_t layer_leds(uint32_t *br);
static uint32_t layer_btn(void);

/* FM operator pages belong to DIGITAL; they never appear on other instruments (without FELUCCA_FM4: never). SLICES:
 * a SLICE track's (ui_slice.c); LANES / LANES 2 a DRUM track's (its lane levels); FILTER an ANALOG track's; OPERATOR, OP ENV, OPERATOR 2 an FM6
 * track's (its patch's operators, ui_fm6op.c) */
/* MORE's slots: SPREAD every engine has; MORPH ANALOG, PHASE, LOFI and the DRUM-X kit; PHS FB PHASE only */
static int more_slot_ok(uint32_t id)
{
    if (id == P_MORPH)
        return FELUCCA_MORPH && (TSEL->eng_req == 0u || TSEL->eng_req == 2u || TSEL->eng_req == 3u);
    if (id == P_PD_FB)
        return FELUCCA_PHASE_FB && TSEL->eng_req == 2u;
    if (id == P_FTYPE)                                /* the filter TYPE: ANALOG's (SEM has its own on SEM MODE) */
        return ENGINES[TSEL->eng_req % NENGINES] == &ENG_ANALOG;
    return 1;
}
/* One effective HARM role, derived from existing persistent note controls.
 * Mixed historical modes remain CUSTOM until the user explicitly chooses a role. */
enum { HROLE_NOTES, HROLE_FOLLOW, HROLE_CHORD, HROLE_EXT, HROLE_CUSTOM };
static uint32_t harm_role(const track_t *t)
{
    uint32_t k = trk_index(t);
    if (t->p[P_CSRC]) return HROLE_EXT;
    if (t->p[P_CHRD] == CH_OFF)
        return harmony_follow[k] ? HROLE_FOLLOW : HROLE_NOTES;
    if (t->p[P_CHRD] == CH_BUS)
        return harmony_follow[k] ? HROLE_CHORD : HROLE_CUSTOM;
    return harmony_follow[k] ? HROLE_CUSTOM : HROLE_CHORD;
}
static int harm_has_key(const track_t *t)
{
    uint32_t role = harm_role(t);
    return role == HROLE_NOTES || (role == HROLE_CHORD && t->p[P_CHRD] != CH_BUS)
        || role == HROLE_CUSTOM;  /* legacy is always inspectable */
}
/* The RETRIG page (K4 of the second HARM row): the one bit of link_retrig that does something for this track, 0 no page.
 * 1 (HARM, the bar's chord): EXT and a chord from HARMONY; 2 (SCALE): a key from another track. FOLLOW has bit 1 on HARM. */
static uint32_t harm_retrig_bits(const track_t *t)
{
    uint32_t role = harm_role(t);
    if (role == HROLE_EXT || (role == HROLE_CHORD && t->p[P_CHRD] == CH_BUS)) return 1u;
    return harm_has_key(t) && link_src[trk_index(t)] ? 2u : 0u;
}
/* A bus / chord-from-HARM / EXT track has no key of its own: SEL's ROOT and SCALE are the HARMONY key, in PLAY and BUILD */
static int sel_key_shared(void) { return CARAVEL_UX_LAYERS && !harm_has_key(TSEL); }
static uint32_t sel_key_root(void) { return sel_key_shared() ? harmony_key_root_eff() : (uint32_t)TSEL->p[P_ROOT]; }
static uint32_t sel_key_scale(void) { return sel_key_shared() ? harmony_key_scale_eff() : (uint32_t)TSEL->p[P_SCALE]; }
static void harm_choose_role(track_t *t, uint32_t mode)
{
    uint32_t k = trk_index(t);
    if (t->p[P_CHRD] >= CH_DIA3 && t->p[P_CHRD] <= CH_POW)
        harmony_local_shape[k] = (uint8_t)t->p[P_CHRD];
    if (mode == HROLE_EXT) {
        if (!t->p[P_CSRC]) t->p[P_CSRC] = 1; /* global HARMONY by default */
        return;
    }
    t->p[P_CSRC] = 0;
    if (mode == HROLE_NOTES || mode == HROLE_FOLLOW) {
        t->p[P_CHRD] = CH_OFF;
        harmony_follow[k] = mode == HROLE_FOLLOW;
    } else if (mode == HROLE_CHORD) {
        if (t->p[P_CHRD] == CH_OFF || t->p[P_CHRD] > CH_BUS)
            t->p[P_CHRD] = (int16_t)(harmony_local_shape[k] >= CH_DIA3 &&
                harmony_local_shape[k] <= CH_POW ? harmony_local_shape[k] : CH_DIA3);
        harmony_follow[k] = t->p[P_CHRD] == CH_BUS;
    }
}
/* STASIS reuses the regular delay's sample ring: keep the stored delay
 * parameters for returning to HALL, but show their controls as unavailable. */
#if CARAVEL_FX_ARCH_V2 && CARAVEL_UX_SHARED_PAGES
static const param_desc_t FXA_SHM_SEND_DESC={"SHM",F_PCT,0,127,0,0,0};
static int fx_arch_shm_slot(const page_t *pg,uint32_t slot)
{
    return pg && pg->graph==GR_FX && slot==2u && fx_mode_of(song.g[G_RTYPE])==FX_SHIMMER;
}
#include "ui_fx_typed.h"
static void fx_arch_ui_turn(unsigned id,unsigned owner,const param_desc_t *d,int32_t steps)
{
    if(!d||owner>=NTRK)return;
    int32_t old=fx_arch_get(id,owner),next=param_turn(d,old,steps);
    if(next!=old)fx_arch_set(id,owner,next);
    ui.force=1;
}
#endif
static int fx_delay_suspended(const page_t *pg, uint32_t slot)
{
#if CARAVEL_REVERB_MINIMAL
#if CARAVEL_FX_ARCH_V2
    if(pg&&fx_mode_of(song.g[G_RTYPE])==FX_SHIMMER)
        return str_eq(pg->title,"DLY") || (pg->graph==GR_FX&&slot==2u&&pg->id[0]!=P_DIST);   /* (the SENDS page's K3 is WET) */
#endif
    return pg && song.g[G_RTYPE] == 3u &&
        (str_eq(pg->title, "DLY")
#if !(CARAVEL_STASIS2 && !FELUCCA_FM4)
         || (pg->graph == GR_FX && slot == 2u)   /* (with the STASIS send that slot is live: params.c page_desc) */
#endif
        );
#else
    (void)pg; (void)slot;
    return 0;
#endif
}

static int page_visible(uint32_t i)
{
#if FXA_SHM_PAGES
    unsigned typed_page=fx_arch_ui_page(&PAGES[i]);
    if(typed_page)return typed_page>=3u||fx_mode_of(song.g[G_RTYPE])==FX_SHIMMER;
#endif
    if (PAGES[i].graph == GR_SCALE) return harm_has_key(TSEL);
    if (PAGES[i].graph == GR_CHORD) {
        uint32_t m = harm_role(TSEL);
        return m == HROLE_CHORD || m == HROLE_EXT || m == HROLE_CUSTOM;
    }
    /* HARMONY's progression can be edited even while the bus is OFF. */
#if CARAVEL_REVERB_MINIMAL
    if (PAGES[i].graph == GR_STLAYER) return !CARAVEL_STASIS2 && song.g[G_RTYPE] == 3u;
#endif
#if CARAVEL_STASIS_EXPAND
    if (PAGES[i].graph == GR_STGRAIN) return song.g[G_RTYPE] == 3u;
#endif
    if (str_eq(PAGES[i].title, "SEM MODE")) return TSEL->eng_req == ENGI_SEM;
    if (str_eq(PAGES[i].title, "MORE")) return TSEL->eng_req != ENGI_SEM;          /* SEM MODE has its SPREAD: nothing else is left */
    if (PAGES[i].graph >= GR_DXKIT && PAGES[i].graph <= GR_DXLAYER) return 0;
    if (PAGES[i].scope == SC_TRACK && PAGES[i].id[0] >= P_LN0 && PAGES[i].id[0] <= P_LN7)
        return TSEL->eng_req % NENGINES == ENGI_DRUM;
    if (PAGES[i].id[0] == P_FTYPE)                    /* FILTER (1.5, #104): ANALOG's; with the page sets its TYPE is on MORE */
#if UXL_BUILD_PAGE_SETS
        return 0;
#else
        return ENGINES[TSEL->eng_req % NENGINES] == &ENG_ANALOG;
#endif
    if (PAGES[i].graph >= GR_FMOP && PAGES[i].graph <= GR_FMENV)
        return TSEL->eng_req % NENGINES == ENGI_FM6;
    if (PAGES[i].graph == GR_SLICES)
        return 0;
    return !(PAGES[i].fam == FAM_EDIT && PAGES[i].id[0] >= P_FM1_ATK &&
             PAGES[i].id[0] <= P_FM4_LEVEL) || (FELUCCA_FM4 && TSEL->eng_req % NENGINES == ENGI_DIGITAL);
}

static uint32_t page_first(uint32_t fam)
{
    uint32_t i;
    for (i = 0; i < NPAGES; i++)
        if (PAGES[i].fam == fam)
            return i;
    return 0;
}

#if CARAVEL_STASIS_EXPAND
/* Logical FX order only: persistent HOME references retain their page IDs. */
static uint32_t stasis_fx_pages(uint8_t *pages)
{
    /* STASIS is one coherent sound-design block: the primary page,
     * its grain settings and LAYER, without the rejected GRAV stage.
     * AFTER remains the downstream optional ambience stage. Page IDs stay
     * append-only/unchanged for project and HOME compatibility. */
#if CARAVEL_FX_ARCH_V2 && CARAVEL_UX_SHARED_PAGES && CARAVEL_STASIS2
    static const struct { uint8_t key; const char *title; } order[] = {
        {UXL_PAGE_NONE, "FX"},
#if FXA_SHM_PAGES
        {UXL_PAGE_NONE, "FX MODE"},
#else
        {UXL_PAGE_CHORUS, 0},
#endif
        {UXL_PAGE_NONE, "REGION"}, {UXL_PAGE_NONE, "TEXTURE"},
        {UXL_PAGE_DELAY, 0},
#if FXA_SHM_PAGES
        {UXL_PAGE_SHIMMER, 0}, {UXL_PAGE_SHM_ROUTE, 0},
        {UXL_PAGE_HALL, 0}, {UXL_PAGE_CHORUS, 0},
#else
        {UXL_PAGE_NONE, "REVERB"},
#endif
        {UXL_PAGE_NONE, "SETUP"}, {UXL_PAGE_NONE, "INSERT"},
        {UXL_PAGE_NONE, "INSERT 2"}, {UXL_PAGE_NONE, "SLICER"}
    };
    uint32_t n = 0;
    for (uint32_t j = 0; j < sizeof order / sizeof order[0]; j++) {
        if (order[j].key != UXL_PAGE_NONE) {
            if (order[j].key == UXL_PAGE_DELAY && fx_mode_of(song.g[G_RTYPE]) != FX_DELAY) continue;
            uint32_t i = page_shared_index(order[j].key, FAM_FX);
            if (i < NPAGES && page_visible(i)) pages[n++] = (uint8_t)i;
        } else {
            for (uint32_t i = 0; i < NPAGES; i++)
                if (PAGES[i].shared_key == UXL_PAGE_NONE && PAGES[i].fam == FAM_FX &&
                    page_visible(i) && str_eq(PAGES[i].title, order[j].title))
                    pages[n++] = (uint8_t)i;
        }
    }
    return n;
#else
    static const char *const names[]={"FX","DLY","CHORUS","REVERB",
#if CARAVEL_STASIS2
        "TEXTURE",
        "REGION",
        "SETUP",
#else
        "GRAIN",
#endif
#if !CARAVEL_STASIS2
        "LAYER",
#endif
#if CARAVEL_AFTERBURNER
        "AFTER",
#endif
        "INSERT","INSERT 2","SLICER"};
    uint32_t n=0;
    for(uint32_t j=0;j<sizeof names/sizeof names[0];j++)
        for(uint32_t i=0;i<NPAGES;i++)
            if(PAGES[i].fam==FAM_FX && page_visible(i) && str_eq(PAGES[i].title,names[j])
            )
                pages[n++]=(uint8_t)i;
    return n;
#endif
}
static uint32_t stasis_fx_page(uint32_t at,int32_t dir,int wrap)
{
    uint8_t pages[NPAGES];uint32_t n=stasis_fx_pages(pages),pos=0;
    if(!n)return page_first(FAM_FX);
    for(uint32_t i=0;i<n;i++)if(pages[i]==at)pos=i;
    int32_t next=(int32_t)pos+dir;
    if(wrap)next=next<0?(int32_t)n-1:next>=(int32_t)n?0:next;
    else next=clamp(next,0,(int32_t)n-1);
    return pages[next];
}
#endif

/* UX 2026-12-17: after a change SAVE held takes back, "HOLD [SAVE] UNDO" (undo_cue); a message the change says
 * itself after it (the preset's name, the tool's result) comes first, the hint second. ui_draw ends the window */
static uint8_t undo_cue_on __attribute__((section(".pool")));
#define UNDO_CUE "HOLD [SAVE] UNDO"
/* transient message in the top bar, right of the transport and the BPM: a + b */
static void ui_say(const char *a, const char *b)
{
    uint32_t n;
    str_cpy(ui.msg, a, sizeof ui.msg);
    n = str_len(ui.msg);
    str_cpy(ui.msg + n, b, sizeof ui.msg - n);
    ui.msg_t = 40;
    ui.msg2[0] = 0;
    if (undo_cue_on) {
        undo_cue_on = 0;
        str_cpy(ui.msg2, UNDO_CUE, sizeof ui.msg2);
    }
}

static void ui_message(const char *s) { ui_say(s, ""); }
static void undo_cue(void)
{
    ui_message(UNDO_CUE);
    undo_cue_on = 1;
}
/* a message led by an icon: its first byte (ui_draw.c draw_head draws the icon, then the words) */
#define MSG_NOFILE "\x01"                      /* the no-file icon (ICON_X_NOFILE) */
/* a missing sample (ui_input.c sample_notice): NO SAMPLE (SAMPLE NOT FOUND, the SLICES page's, is 4 px too wide
 * for the header's 130 px after the icon) */
#define MSG_NO_SAMPLE MSG_NOFILE "NO SAMPLE"

static uint32_t project_ram_mask(void);          /* A-D changed in RAM, not yet committed to flash */
/* Main loop only, with interrupts enabled. PLAY may be consumed between reads;
 * take one coherent snapshot before a flash operation or song preparation. */
static int transport_busy(void)
{
    int busy;
    fm1_irq_off();
    busy = song.playing || 0 || transport_req == 1u || seq_counting();   /* (a count-in: as playing) */
    fm1_irq_on();
    return busy;
}


/* parameter locks: a page whose KNOB 1..4 can lock (a track's sound: one of its parameters can be motion; not MOD's
 * slots), the parameter KNOB k locks (ui.plk_src's page, HOME's four), 0xFF = none */
static int lock_page_ok(uint32_t i)
{
    uint32_t k;
    if (i >= NPAGES || (PAGES[i].scope != SC_TRACK && PAGES[i].scope != SC_ENGINE) || PAGES[i].graph == GR_MOD)
        return 0;
    for (k = 0; k < 4u; k++)
        if (PAGES[i].id[k] != 0xFFu && motion_param(PAGES[i].id[k]))
            return 1;
    return 0;
}
static uint32_t lock_id(uint32_t k)
{
#if FELUCCA_HOME_PERF
    if (!ui.plk_src) return hp_lock_id(k);
#endif

    uint32_t id = ui.plk_src && lock_page_ok(ui.plk_src - 1u) ? PAGES[ui.plk_src - 1u].id[k & 3u]
                                                               : ENGINES[TSEL->eng_req % NENGINES]->knob[k & 3u];
    return id < P_COUNT && motion_param(id) ? id : 0xFFu;
}

static void ev_enter(void);
/* 1.5 (Discussion #156): MENU > HELP ON: a page entered (here, go_home) shows its hint in the footer for ~2 s
 * (ui_help.c, ui_draw.c draw_foot) */
#define HELP_FRAMES 120u                       /* (~2 s at the UI's ~60 frames a second) */
static int help_on(void) { return (ui_prefs2 & (PREF_HELP >> 16)) != 0u; }
/* 1.5.5 (#208): a MIDI IN note into track k lights its number cushion for MLIT_MS (the header's for the selected track,
 * HOME TRACKS / LEVELS, the MIXER); midi_lit_ms[k]: fm1_ms | 1 of the last (ui_input.c midi_take), 0 none */
#define MLIT_MS 90u
static uint32_t midi_lit_ms[NTRK];
static int midi_lit(uint32_t k) { return midi_lit_ms[k % NTRK] && (fm1_ms | 1u) - midi_lit_ms[k % NTRK] < MLIT_MS; }
static void help_start(void) { ui.help_t = (uint8_t)(help_on() ? HELP_FRAMES : 0u); }
extern uint8_t link_setup_row;
extern uint8_t link_chords_row;
extern uint8_t chord_ext_row;
extern uint8_t harmony_edit_dur;
static void page_entered(void)
{
#if CARAVEL_UX_LAYERS && CARAVEL_UX_SHARED_PAGES
    uxl_build_page_changed();
#endif
    const page_t *pg = cur_page();
#if UXL_BUILD_PAGE_SETS
    if (!ui.home && pg->graph == GR_LINK) link_setup_row = 0, link_chords_row = (uint8_t)uxl_build_now();   /* BUILD: CHORDS, the
                                                                                    * first view (PLAY: its HARM extra sets it) */
#else
    if (!ui.home && pg->graph == GR_LINK) link_setup_row = 0;
#endif
    if (!ui.home && pg->graph == GR_CHORD) chord_ext_row = 0;        /* the CHORD KEYS row first */
    if (!ui.home && str_eq(pg->title, "HARMONY")) harmony_edit_dur = 0;   /* first SCL tap opens the global setup */
    harmony_del = 0;
    if (!ui.home && pg->graph == GR_EVENTS)      /* AUTOMATION: + ADD on the SEQ cursor's step */
        ev_enter();
    if (!ui.home && lock_page_ok(ui.page))
        ui.plk_src = (uint8_t)(ui.page + 1u);
    song.seq_mode = !ui.home && pg->fam == FAM_SEQ;
    ui.entry_open = 0;
    ui.hot_t = 0;                                /* clear the previous page's emphasis */
    ui.act = pg->graph == GR_USER ? 4u : pg->graph == GR_PATS ? 2u : 0u;   /* the save screen (PHRASES: LOAD) is ready for OCT+ */
#if CARAVEL_REVERB_MINIMAL && !CARAVEL_STASIS2
    if (!ui.home && pg->graph == GR_STLAYER) ui.act = 4u;
#endif
    ui.tl_clean = 0;
    help_start();
    ui.force = 1;
}

static int step_on(const step_t *st) { return st->time == ST_NOTE && (st->n || st->hit); }
/* 1.5.1 (#199): a step whose CHANCE, RATCH or NUDGE is off its default: marked on the roll and the grid (ui_graph.c).
 * Not VEL: every recorded step has one */
static int step_detailed(const step_t *st)
{
    return step_chance_v(st) != 100u || step_ratchet(st) > 1u || step_nudge(st) != 0;
}

static void step_clear(step_t *st)
{
    st->n = 0;
    st->time = ST_REST;
    st->flags = 0;
    st->vel = 0;
    st->hit = st->acc = 0;
    st->probability = 0;
}

/* LEN (1.5, Discussions #178, #173): a NOTE step's length on the piano roll is the step and the TIE steps after it
 * (inside LEN, no wrap); SEQ > STEP's KNOB 3 on a note sets it (ui_input.c step_edit). Longer: the steps after it
 * become clean TIEs (a REST or an empty step; it stops at the next step holding notes or hits, a REST's kept ones too,
 * which stays, and at LEN);
 * shorter: its last TIEs become RESTs (step_clear). The steps' locks stay. Returns the length it got */
static uint32_t note_len(const track_t *t, uint32_t i)
{
    uint32_t len = (uint32_t)clamp(t->p[P_SLEN], 1, NSTEP), n = 1;
    while (i + n < len && t->step[i + n].time == ST_TIE)
        n++;
    return n;
}
static uint32_t note_set_len(track_t *t, uint32_t i, uint32_t want)
{
    uint32_t len = (uint32_t)clamp(t->p[P_SLEN], 1, NSTEP), n = note_len(t, i);
    for (; n > want && n > 1u; n--)
        step_clear(&t->step[i + n - 1u]);
    for (; n < want && i + n < len && !t->step[i + n].n && !t->step[i + n].hit; n++) {
        step_clear(&t->step[i + n]);
        t->step[i + n].time = ST_TIE;
    }
    return n;
}

/* ------------------------------------------------------- the DRUM grid --- */
/* SEQ > STEP on a DRUM track is the grid: 8 lanes x the 16 steps of a page. The white keys are the
 * steps of the page shown (a tap toggles the selected lane there), black keys 1..8 select the lane (and play
 * it), black key 9 held is ACC (white keys toggle accents, their LEDs show them), black keys 10 / 11 the page
 * down / up. KNOB 1 STEP, 2 LANE, 3 HIT, 4 ACC edit the cursor step. A sound load never converts the
 * steps: the grid shows a step's notes on their lanes (eng_drum.c step_lanes) and an edit makes the lane its
 * own (grid_own). Live recording on a DRUM track writes hits (seq.c rec_note) */
static int grid_on(void) { return !ui.home && !ui.menu && !ui.confirm && cur_page()->graph == GR_ROLL && drum_track(TSEL); }
/* SEQ > DETAIL (1.5.1, Discussion #199; params.c, between STEP and AUTOMATION): a step page as STEP (the cursor, the
 * roll's keys, the grid's lane and page keys), its knobs the cursor step's CHANCE RATCH NUDGE VEL (ui_input.c sd_turn),
 * its panel their lanes (ui_graph.c graph_detail). No state of its own: the page is what says so */
static int detail_on(void)
{
    return !ui.home && !ui.menu && !ui.confirm && cur_page()->scope == SC_STEP && str_eq(cur_page()->title, "DETAIL");
}
/* GLO > SONG (1.2): the white keys A B C D (A3 B3 C4 D4, white places 2..5: seq.c song_key) set the selected cell's slot;
 * they do not sound there, the other keys play as anywhere (seq.c keyboard_block: song.grid 3) */
static int song_keys_on(void) { return !ui.home && !ui.menu && !ui.confirm && !ui.layer && cur_page()->graph == GR_SONG; }

/* black key place p (seq.c key_place) held, 0 = not */
static int black_held(uint32_t p)
{
    uint32_t k;
    for (k = 0; k < 27u; k++)
        if (key_black(k) && key_place(k) == p)
            return (int)(((fm1_in.notes & ~kb_layer) >> k) & 1u);
    return 0;
}

/* lane l of step s from now on is its hit alone: the step's lane notes become hits (nothing sounds different),
 * a note of another pitch on the lane (a low tom 41) becomes the lane's own */
static void grid_own(step_t *s, uint32_t l)
{
    uint32_t k, j = 0;
    step_to_grid(s);
    for (k = 0; k < s->n; k++)
        if (drum_lane(s->note[k]) == l)
            s->hit |= (uint8_t)(1u << l);
        else
            s->note[j++] = s->note[k];
    for (k = j; k < 4u; k++)
        s->note[k] = 0;
    s->n = (uint8_t)j;
}

/* lane l of step i: on 1, off 0, toggled 2 */
static void grid_hit(track_t *t, uint32_t i, uint32_t l, uint32_t on)
{
    step_t *s = &t->step[i % NSTEP];
    uint32_t b = 1u << (l % NLANE);
    if (on == 2u)
        on = !(step_lanes(s) & b);
    if (s->time != ST_NOTE) {                    /* a REST or a TIE: an empty step (nothing to turn off) */
        if (!on)
            return;
        step_clear(s);
        s->time = ST_NOTE;
    }
    grid_own(s, l % NLANE);
    if (on) {
        s->hit |= (uint8_t)b;
    } else {
        s->hit &= (uint8_t)~b;
        s->acc &= (uint8_t)~b;
        if (!s->n && !s->hit)
            step_clear(s);
    }
}

/* the accent of lane l at step i (on 1, off 0, toggled 2); an accent on an empty lane adds the hit */
static void grid_acc(track_t *t, uint32_t i, uint32_t l, uint32_t on)
{
    step_t *s = &t->step[i % NSTEP];
    uint32_t b = 1u << (l % NLANE);
    if (on == 2u)
        on = !(step_accents(s) & b);
    if (on)
        grid_hit(t, i, l, 1);
    if (!(step_lanes(s) & b))
        return;
    grid_own(s, l % NLANE);
    if (s->flags & SF_ACCENT) {                  /* a step accent: each hit's own from now on */
        s->acc |= s->hit;
        s->flags &= (uint8_t)~SF_ACCENT;
    }
    s->acc = (uint8_t)(on ? s->acc | b : s->acc & ~b);
}

/* SEQ cursor: wraps inside the pattern length, the bank follows, a step entry ends */
static void cursor_set(int32_t c)
{
    int32_t len = TSEL->p[P_SLEN] > 0 ? TSEL->p[P_SLEN] : 1;
    ui.cursor = (uint8_t)((c % len + len) % len);
    ui.bank = (uint8_t)(ui.cursor / 16u);
    ui.entry_open = 0;
}

static void cursor_fix(void)                           /* LEN got shorter: onto the last step */
{
    if (ui.cursor >= (uint32_t)TSEL->p[P_SLEN])
        cursor_set(TSEL->p[P_SLEN] - 1);
}

/* COLOR's value v (the menu, the editor): a built-in palette, or CUSTOM when one is stored */
static void palette_choose(uint32_t v)
{
    if (v >= palette_n())                              /* (CUSTOM with none stored: nothing changes) */
        return;
    if (v >= NPALETTES) {
        ui_cpal_flags |= CPAL_ACTIVE;
    } else {
        ui_cpal_flags &= (uint8_t)~CPAL_ACTIVE;
        settings.palette = v;
    }
    palette_apply();
    ui.force = 1;
}

/* SEQ > STEP / DETAIL follows the play position (1.6, #242, Discussion #238): a melodic pattern longer than the 16
 * steps on the screen shows the bank the playhead is in while the transport plays (ui.bank only: the cursor, the
 * pattern and the saved project are untouched; DRUM's grid keeps its bank, its keys edit what the grid shows). The
 * roll is left alone ("held") from the moment a knob moves the cursor or edits the cursor's step, or step entry has the
 * keys: the bank goes back to the cursor's, so what is being edited stays on the screen. Following starts again after
 * FOLLOW_MS without that, or once the playhead has gone one pass round the pattern, whichever is first. The transport
 * stopped, another track, or the roll left: nothing held any more */
#define FOLLOW_MS 3000u
static struct {
    uint32_t t;                                        /* fm1_ms of the last touch of the cursor's step */
    uint16_t prev, steps;                              /* the playhead at the last poll, the steps it has gone since */
    uint8_t hold;
} follow;

static void follow_hold(void)
{
    follow.hold = 1;
    follow.t = fm1_ms;
    follow.prev = TSEL->seq_idx;
    follow.steps = 0;
    ui.bank = (uint8_t)(ui.cursor / 16u);
}

/* every pass of ui_input() */
static void follow_poll(void)
{
    uint32_t len = (uint32_t)TSEL->p[P_SLEN], want;
    if (!song.playing || ui.home || ui.menu || ui.confirm || cur_page()->graph != GR_ROLL || drum_track(TSEL)) {
        follow.hold = 0;
        return;
    }
    if (len <= 16u)
        return;
    if (ui.entry_open)                                 /* step entry has the keys: stay at the cursor */
        follow_hold();
    if (follow.hold) {
        uint32_t idx = TSEL->seq_idx;
        follow.steps = (uint16_t)(follow.steps + (idx + len - follow.prev) % len);
        follow.prev = (uint16_t)idx;
        if (fm1_ms - follow.t < FOLLOW_MS && follow.steps < len)
            return;
        follow.hold = 0;
    }
    want = TSEL->seq_idx / 16u;
    if (want * 16u < len && want != ui.bank)
        ui.bank = (uint8_t)want;
}

static void note_name(char *b, uint32_t n)
{
    str_cpy(b, N_NOTE[n % 12u], 4);
    fmt_int(b + str_len(b), (int32_t)(n / 12u) - 1);
}

/* a page button tapped (1.2, Discussion #153: SEQ STEP <-> AUTOMATION, GLO SONG (its only page: GLOBAL became HOME's
 * CLOCK, SYSTEM went to the MENU), SAVE USER -> PRESETS -> PHRASES -> PROJECT -> TOOLS (1.5, #173: PRESETS second; up
 * to 1.4.1 the last); HOME: home_tap). From another
 * family the family's page shown last (SAVE: USER); one that is not the family's any more (a page that moved, as GLOBAL
 * and SYSTEM in 1.2), or not shown for this track, gives the family's first */
#if FELUCCA_HOME_PERF
/* Logical order without renumbering saved PAGES references from V1..V3. */
static uint32_t hp_global_page(uint32_t at,int32_t dir) {
    uint8_t pages[3];uint32_t n=0,pos=0;
    static const char*const names[]={"CLOCK","MIXER","SONG"};   /* (CLOCK first: the tempo page, as PLAY's [GLO]) */
    for(uint32_t j=0;j<3;j++)for(uint32_t i=0;i<NPAGES;i++)if(PAGES[i].fam==FAM_GLO&&str_eq(PAGES[i].title,names[j]))pages[n++]=i;
    for(uint32_t i=0;i<n;i++)if(pages[i]==at)pos=i;
    return pages[clamp((int32_t)pos+dir,0,(int32_t)n-1)];
}
#endif
static void scl_page_turn(int32_t dir);
#if CARAVEL_UX_LAYERS
/* SAVE requested from PLAY is deliberately PROJECT ONLY. Reuse the existing
 * project slot / name / overwrite-confirmation controls, never expose USER,
 * PRESETS, PHRASES, TOOLS, INIT, ERASE or LOAD as quick-save actions. */
static uint8_t play_project_save_only;
static uint8_t play_project_old_page, play_project_old_home;
static void play_project_save_leave(void)
{
    if (!play_project_save_only) return;
    play_project_save_only = 0u;
    uxl_play_enter();
    ui.page = play_project_old_page;
    ui.home = play_project_old_home;
    ui.act = 0u;
    ui.hot_t = 0u;
    ui.force = 1u;
}
#endif
static void open_family(uint32_t fam)
{
#if CARAVEL_UX_LAYERS
    if (play_project_save_only) {
        if (fam == FAM_SAVE) {
            ui.page = (uint8_t)page_first(FAM_SAVE);
            ui.fam_last[FAM_SAVE] = ui.page;
            ui.home = 0u;
            page_entered();
            return; /* SAVE again must NOT navigate into USER/PRESETS */
        }
        play_project_save_only = 0u; /* explicit switch to BUILD area */
    }
#endif
#if CARAVEL_STASIS_EXPAND
    if(fam==FAM_FX){
        ui.page=(uint8_t)stasis_fx_page(!ui.home && cur_page()->fam==fam?ui.page:ui.fam_last[fam],
            !ui.home && cur_page()->fam==fam?1:0,1);
        ui.fam_last[fam]=ui.page;ui.home=0;page_entered();return;
    }
#endif
#if FELUCCA_HOME_PERF
    if(fam==FAM_GLO){                                  /* GLO again: next page, as every other button (PLAY too) */
        uint32_t p=hp_global_page(ui.fam_last[FAM_GLO],0);
        if(!ui.home&&cur_page()->fam==FAM_GLO){p=hp_global_page(ui.page,1);if(p==ui.page)p=hp_global_page(ui.page,-8);}
        ui.page=(uint8_t)p;ui.fam_last[FAM_GLO]=ui.page;ui.home=0;page_entered();return;}
#endif
    if (fam == FAM_SCL) {
        if (!ui.home && cur_page()->fam == fam) {
            scl_page_turn(0);  /* same button moves through visible HARM workflow */
        } else {
            for (uint32_t i = 0; i < NPAGES; i++)
                if (PAGES[i].fam == fam && PAGES[i].graph == GR_LINK) {
                    ui.page = (uint8_t)i;
                    ui.fam_last[fam] = ui.page;
                    ui.home = 0;
                    page_entered();
                    link_setup_row = 0;
#if UXL_BUILD_PAGE_SETS
                    link_chords_row = 1;                /* CHORDS first, as PLAY */
#endif
                    break;
                }
        }
        return;
    }
#if UXL_BUILD_PAGE_SETS
    if (cur_page()->fam == fam && uxl_build_order_turn(fam, 1, 1)) return;
#endif
    if (!ui.home && cur_page()->fam == fam) {          /* same button again: next page */
        uint32_t n, i = ui.page;
        for (n = 0; n < NPAGES; n++) {
            i = (i + 1u) % NPAGES;
            if (PAGES[i].fam == fam && page_visible(i)) break;
        }
        ui.page = (uint8_t)i;
    } else if (fam == FAM_SAVE) {
        uint32_t i;
        for (i = 0; i < NPAGES; i++)
            if (PAGES[i].graph == GR_SLOTS) break;
        ui.page = (uint8_t)i;                         /* SAVE enters the PROJECT screen: what is saved first is everything (nothing picked: OCT+ does nothing until
                                                       * an action is; the sound save of 1.5's quick save is USER, one tap on) */
    } else {
        uint32_t i = ui.fam_last[fam], first = page_first(fam);
#if UXL_BUILD_PAGE_SETS
        uint32_t j;                                     /* BUILD opens [LFO] as PLAY does: on the LFO's amounts (PLAY's LFO LIVE: */
        for (j = 0; fam == FAM_LFO && uxl_build_now() && j < NPAGES; j++)   /* RATE PIT FLT AMP; LFO DEST: PIT FLT SHP AMP) */
            if (PAGES[j].fam == FAM_LFO && PAGES[j].id[0] == P_LD_PIT && page_visible(j)) {
                first = j;
                break;
            }
#endif
        ui.page = (uint8_t)(i && i < NPAGES && PAGES[i].fam == fam && page_visible(i) ? i : first);
    }
    ui.fam_last[fam] = ui.page;
    ui.home = 0;
    page_entered();
}

static void go_home(void)
{
    ui.home = 1;
#if CARAVEL_UX_LAYERS && CARAVEL_UX_SHARED_PAGES
    uxl_build_page_changed();
#endif
    ui.plk_src = 0;                              /* (parameter locks: HOME's four) */
    ui.entry_open = 0;
    ui.hot_t = 0;
    song.seq_mode = 0;
    ui.force = 1;
    help_start();
}

/* HOME tapped (1.2): HOME -> MIXER (up to 1.1.5 GLO's first page) -> CLOCK (up to 1.1.5 GLO > GLOBAL) -> HOME; from any
 * other page HOME. HOME's pages are FAM_TRK's, in PAGES order, always from the first (none remembered). Held: the menu
 * (ui_input) */
static void home_tap(void)
{
#if FELUCCA_HOME_PERF
    go_home();
#else
    uint32_t i = ui.page + 1u;
    if (ui.home) {
        ui.fam_last[FAM_TRK] = 0;                     /* (open_family: the family's first, the MIXER) */
        open_family(FAM_TRK);
    } else if (cur_page()->fam == FAM_TRK && i < NPAGES && PAGES[i].fam == FAM_TRK) {
        open_family(FAM_TRK);                         /* (on HOME's page again: the next one) */
    } else {
        go_home();
    }
#endif
}

/* HARM-first navigation. KEY and shape pages appear only for relevant
 * effective roles; old mixed projects remain inspectable via CUSTOM. */
static void scl_page_turn(int32_t dir)   /* +1 / -1: SELECT, stops at the ends; 0: SEL tapped, the next one, round */
{
    const page_t *pg = cur_page();
    uint8_t steps[8], count = 0;
    uint32_t mode = harm_role(TSEL);
    int32_t at, pos = 0;
#if UXL_BUILD_PAGE_SETS
    steps[count++] = 6; /* CHORDS: PLAY's first SEL page, the same knobs (guess test 2026-12-18) */
#endif
    steps[count++] = 0; /* HARM */
    if (harm_has_key(TSEL)) steps[count++] = 1; /* KEY */
    if (mode == HROLE_CHORD && TSEL->p[P_CHRD] != CH_BUS) steps[count++] = 2; /* SHAPE */
    if (mode == HROLE_EXT) steps[count++] = 3; /* EXT details */
    if (harm_retrig_bits(TSEL)) steps[count++] = 7; /* RETRIG: spare K4 on the second HARM row */
    steps[count++] = 4; /* GLOBAL HARMONY ON/ROOT/SCALE on its own screen */
    steps[count++] = 5; /* PROGRESSION */
    at = pg->graph == GR_LINK ? (link_setup_row ? 7 : link_chords_row ? 6 : 0) :
         pg->graph == GR_SCALE ? 1 :
         pg->graph == GR_CHORD ? (chord_ext_row ? 3 : 2) :
         pg->graph == GR_HARMONY ? 4 + clamp(harmony_edit_dur, 0, 1) : 0;
    for (uint32_t i = 0; i < count; i++)
        if (steps[i] == at) pos = (int32_t)i;
    uint32_t next = steps[!dir ? (uint32_t)(pos + 1) % count : (uint32_t)clamp(pos + (dir > 0 ? 1 : -1), 0, (int32_t)count - 1)];
    uint32_t graph = next == 0 || next == 6 || next == 7 ? GR_LINK :
                     next == 1 ? GR_SCALE : (next == 2 || next == 3) ? GR_CHORD : GR_HARMONY;
    if (at == (int32_t)next) return;
    for (uint32_t i = 0; i < NPAGES; i++) {
        if (PAGES[i].fam != FAM_SCL || PAGES[i].graph != graph) continue;
        if (ui.page != i) {
            ui.page = (uint8_t)i;
            ui.fam_last[FAM_SCL] = ui.page;
            page_entered();
        }
        link_setup_row = next == 7;
        link_chords_row = next == 6;
        chord_ext_row = next == 3;
        harmony_edit_dur = next == 5u;
        harmony_del = 0;
        ui_message(next == 6 ? "CHORDS" : next == 0 ? "HARM" : next == 1 ? "KEY" :
                   next == 2 ? "CHORD SHAPE" : next == 3 ? "EXT DETAILS" : next == 7 ? "RETRIG" :
                   next == 4 ? "GLOBAL HARMONY" : "PROGRESSION");
        ui.force = 1;
        return;
    }
}

/* MENU > CONTROL > SELECT PAGE (1.5.5, Discussion #188): the SELECT knob steps the pages of the family shown, a detent
 * each: right as a tap of the family's button does, left back, round (the pages that show for the track's engine);
 * HOME, MIXER and CLOCK are one round, as HOME's taps go. A family of one page (GLO's SONG) stays */
static void page_turn(int32_t dir)
{
#if CARAVEL_UX_LAYERS
    if (play_project_save_only) return; /* project-only quick SAVE */
#endif
    if (!ui.home && cur_page()->fam == FAM_SCL) {
        scl_page_turn(dir);
        return;
    }
#if CARAVEL_STASIS_EXPAND
    if(!ui.home && cur_page()->fam==FAM_FX){
        ui.page=(uint8_t)stasis_fx_page(ui.page,dir>0?1:-1,0);
        ui.fam_last[FAM_FX]=ui.page;page_entered();return;
    }
#endif
#if FELUCCA_HOME_PERF
    if(!ui.home&&cur_page()->fam==FAM_GLO){ui.page=hp_global_page(ui.page,dir);ui.fam_last[FAM_GLO]=ui.page;page_entered();return;}
#endif
    uint32_t fam = ui.home ? (uint32_t)FAM_TRK : cur_page()->fam, i, m = 0, at = 0;
#if UXL_BUILD_PAGE_SETS
    if (uxl_build_order_turn(fam, dir, 0)) return;
#endif
    uint8_t ring[NPAGES + 1u];                          /* the round: page indices, 0xFF HOME */
#if !FELUCCA_HOME_PERF
    if (fam == FAM_TRK)ring[m++] = 0xFFu;
#endif
    for (i = 0; i < NPAGES; i++)
        if (PAGES[i].fam == fam && page_visible(i)) {
            if (!ui.home && i == ui.page)
                at = m;
            ring[m++] = (uint8_t)i;
        }
    if (m < 2u)
        return;
#if FELUCCA_HOME_PERF
    i = ring[clamp((int32_t)at+(dir>0?1:-1),0,(int32_t)m-1)];
#else
    i = ring[(at + (dir > 0 ? 1u : m - 1u)) % m];
#endif
    if (i == 0xFFu) {
        go_home();
        return;
    }
    if (!ui.home && i == ui.page) return;                          /* the clamped endpoint is no page entry */
    ui.page = (uint8_t)i;
    ui.fam_last[fam] = ui.page;
    ui.home = 0;
    page_entered();
}

/* ------------------------------------------------------- track setup --- */
static int seq_is_empty(const track_t *t)
{
    uint32_t i;
    for (i = 0; i < NSTEP; i++)
        if (t->step[i].n || t->step[i].hit)
            return 0;
    return 1;
}

/* One-step UNDO of a load. A sound load (a factory or user preset, an engine jump, TOOLS INIT, the
 * editor's PRESET / G_ENGSEL / UP_LOAD) changes the sound only; a pattern load (SAVE > PHRASES) changes
 * the steps and the pattern parameters only. Each first copies the track as it was; SAVE held 0.7 s
 * swaps back what the loads changed (held again: the loads again), so steps recorded after a sound
 * load, or a sound edited after a pattern load, stay as they are. One copy for all tracks: the last
 * load wins. Loads in a row on one track with nothing changed in between (the PRESETS knob through the
 * list, one pattern after the other, an editor audition) keep the copy from before the first, so the
 * undo goes back past the whole browse. Not snapshotted: power-on, projects.
 * 1.1.5: a lock or automation edit by hand (a step held and a knob turned, a step's locks cleared, SEQ > AUTOMATION)
 * takes the copy too (UNDO_MOT: SAVE held puts the track's motion back, the sound and the steps stay; motion_undo_take).
 * A sound load keeps the track's motion on the parameters every engine has (load_end, motion.c motion_sound_loaded);
 * a pattern load drops it all (the steps it was on are gone) */
enum { UNDO_SOUND = 1, UNDO_PAT = 2, UNDO_MOT = 4, UNDO_PERF = 8 };
static struct {
    uint8_t trk;                 /* track + 1, 0 = nothing to undo */
    uint8_t keep;                /* the track is as the last load left it (undo.after): a next load keeps the copy */
    uint8_t what;                /* UNDO_SOUND | UNDO_PAT: what the loads since the copy changed (undo_swap) */
    uint8_t eng, preset, user, patn;
    lfo2_config_t lfo2;
    int16_t p[P_COUNT];
    step_t step[NSTEP];
    motion_store_t motion_backup; /* one track only, swaps with the shared event pool on undo */
    uint32_t after;              /* track_sig right after the last load */
    uint32_t pat;                /* pat_sig[] of the copy */
    uint32_t from_h;             /* pat_from_h[], pat_from[] of the copy (the header's slot letter) */
    uint8_t from;
    uint32_t t_ms;               /* time of the last load (the editor's SETs after it belong to it) */
} undo __attribute__((section(".pool")));   /* (main loop only: off the audio code's .bss) */
static uint8_t undo_loop;        /* track + 1 of a cleared CAPTURE loop that is newer than this copy: SAVE held takes that first */
static uint8_t undo_depth;       /* loads nest (an engine jump loads its first preset): the outer one counts;
                                  * felucca_init / project_load raise it to take no copy at all */
static uint32_t pat_sig[NTRK];   /* steps_sig of the pattern the last pattern load put into each track: such
                                  * steps, untouched, are replaced by the next pattern without asking */
static uint8_t pat_last[NTRK];   /* that pattern's list index + 1, 0 = none */
/* the header's slot letter (ui_draw.c head_slot): the PROJECT slot each track's working pattern came from (the last
 * PROJECT load or save: 1..4 = A..D; 0 none: power-on, a PHRASES pattern, the editor's restore) and pat_from_sig() of
 * it then: an edit since shows the letter with a mark */
static uint8_t pat_from[NTRK];
static uint32_t pat_from_h[NTRK];
static uint8_t load_from;        /* a sound load (the outer one): the engine before it (load_end) */
static uint8_t load_mo;          /* .. the track's motion paused while the sound changes: bit 0 set, bit 1 it was ON */

static uint32_t fnv(uint32_t h, const void *p, uint32_t n)
{
    const uint8_t *b = (const uint8_t *)p;
    while (n--)
        h = (h ^ *b++) * 16777619u;
    return h;
}
static uint32_t steps_sig(const track_t *t) { return fnv(2166136261u, t->step, sizeof t->step); }
static uint32_t track_sig(const track_t *t)      /* the sound (an FM6 track's patch too), the steps */
{
    uint8_t id[3] = {t->eng_req, t->preset, t->user};
    uint32_t h = fnv(fnv(steps_sig(t), t->p, sizeof t->p), id, 3), k = trk_index(t);
    h = fnv(h, &lfo2_config[k], sizeof lfo2_config[k]);
    for (uint32_t j = 0; j < motion.count; j++)
        if ((motion.event[j].place >> 6) == k) h = fnv(h, &motion.event[j], sizeof motion.event[j]);
    return h ^ ((motion.on >> k) & 1u);
}
static uint32_t motion_sig(const track_t *t)     /* the track's motion only (the sound moves while it plays) */
{
    uint32_t h = 2166136261u, k = trk_index(t);
    for (uint32_t j = 0; j < motion.count; j++)
        if ((motion.event[j].place >> 6) == k) h = fnv(h, &motion.event[j], sizeof motion.event[j]);
    return h ^ ((motion.on >> k) & 1u);
}
/* the track's pattern as a song plays it from a slot: the steps, LEN DIV SWING GATE, QUANTIZE, the automation (the
 * editable ones: while a song plays the header shows the section's slot instead) */
static uint32_t pat_from_sig(const track_t *t)
{
    int16_t q = t->p[P_SQNT];
    uint32_t h = fnv(fnv(steps_sig(t), &t->p[P_SLEN], 4u * sizeof t->p[0]), &q, sizeof q);
    return h ^ motion_sig(t);
}
static void pat_from_set(uint32_t slot)             /* every track's pattern is slot's now (1..4), 0 none */
{
    for (uint32_t k = 0; k < NTRK; k++) {
        pat_from[k] = (uint8_t)slot;
        pat_from_h[k] = pat_from_sig(&trk[k]);
    }
}

/* load_begin, the copy taken: a pattern load drops the track's motion (its steps go); a sound load pauses it (PLAY
 * OFF while the sound changes under it) and load_end keeps what still means the same (motion_sound_loaded) */
static void load_motion_hold(track_t *t, uint32_t what)
{
    if (what & UNDO_PAT) {
        seq_extend_end[trk_index(t)] = seq_extend_target[trk_index(t)] = 0;
        motion_reset(t);
        load_mo = 0;
        return;
    }
    load_from = t->eng_req;
    load_mo = (uint8_t)(1u | (motion_enabled(t) ? 2u : 0u));
    motion_set_enabled(t, 0);
}

/* MOMENTARY (ui_input.c mom_turn: LFO held, the knobs' changes go back when it is let go): the values turned, where
 * they are (a track's p[], song.g[]) and what they were. In the main loop's pool (no .bss) */
#define MOM_N 8u
static struct {
    uint8_t n;                                    /* values held, 0 = none */
    int16_t *vp[MOM_N];
    int16_t v[MOM_N];
#if CARAVEL_FX_ARCH_V2 && CARAVEL_UX_SHARED_PAGES
    uint8_t fx_track[MOM_N], fx_id[MOM_N]; /* NULL vp: typed FX target, never a fake pointer */
#endif
} mom __attribute__((section(".pool")));
static void mom_restore(void)                     /* LFO let go: every value back */
{
    while (mom.n) {
        mom.n--;
#if CARAVEL_FX_ARCH_V2 && CARAVEL_UX_SHARED_PAGES
        if(!mom.vp[mom.n]){fx_arch_set(mom.fx_id[mom.n],mom.fx_track[mom.n],mom.v[mom.n]);continue;}
#endif
        *mom.vp[mom.n] = mom.v[mom.n];
    }
}
static void mom_back(const track_t *t)            /* a sound load into t (0: a project): its values back first */
{
    uint32_t i, k = 0;
#if CARAVEL_UX_LAYERS && CARAVEL_UX_SHARED_PAGES
    uxl_mom_back(); /* settle PLAY before any synchronous sound/project load */
#endif
    for (i = 0; i < mom.n; i++) {
#if CARAVEL_FX_ARCH_V2 && CARAVEL_UX_SHARED_PAGES
        if(!mom.vp[i]){
            if(!t||fx_arch_ui_restore_for(mom.fx_id[i],mom.fx_track[i],(unsigned)(t-trk)))
                fx_arch_set(mom.fx_id[i],mom.fx_track[i],mom.v[i]);
            else{mom.vp[k]=0;mom.fx_id[k]=mom.fx_id[i];mom.fx_track[k]=mom.fx_track[i];mom.v[k++]=mom.v[i];}
            continue;
        }
#endif
        if (!t || (mom.vp[i] >= t->p && mom.vp[i] < t->p + P_COUNT) || (mom.vp[i] >= song.g && mom.vp[i] < song.g + G_COUNT)) {
            *mom.vp[i] = mom.v[i];                /* (a global: back too, before the load's undo copy) */
        } else {
            mom.vp[k] = mom.vp[i];
            mom.v[k++] = mom.v[i];
        }
    }
    mom.n = (uint8_t)k;
}
static void load_begin(track_t *t, uint32_t what)
{
    uint32_t i = trk_index(t);
    if (what & UNDO_SOUND) {
#if CARAVEL_ELASTIC_P1 && FELUCCA_HOME_PERF
#if CARAVEL_ELASTIC_PLAYABLE
        if(hp_elastic_p1_targets_track(i))hp_elastic_p1_clear_track(i);
#else
        if(hp_elastic_p1_targets_track(i))hp_elastic_p1_clear();
#endif
#endif
        mom_back(t);                              /* (MOMENTARY: the sound as it was, then the load) */
        drum_mute[i] = 0;                         /* (1.4.1: the lanes' mutes go with the sound) */
    }
    if (undo_depth++)
        return;
    undo_cue();                                   /* (UX 2026-12-17: say how to take it back) */
    undo_loop = 0;
    motion_restore(t);
    if (undo.keep && undo.trk == i + 1u && !(undo.what & UNDO_MOT) && track_sig(t) == undo.after) {
        undo.what |= (uint8_t)what;               /* browsing on: the copy from before the first load stays */
        load_motion_hold(t, what);
        return;
    }
    undo.trk = (uint8_t)(i + 1u);
    undo.what = (uint8_t)what;
    undo.eng = t->eng_req;
    undo.preset = t->preset;
    undo.user = t->user;
    memcpy(undo.p, t->p, sizeof undo.p);
    memcpy(undo.step, t->step, sizeof undo.step);
    undo.lfo2 = lfo2_config[i];
    undo.pat = pat_sig[i];
    undo.from = pat_from[i];
    undo.from_h = pat_from_h[i];
    undo.patn = pat_last[i];
    motion_snapshot_track(t, &undo.motion_backup);
    load_motion_hold(t, what);
}

static void load_end(track_t *t)
{
    if (--undo_depth)
        return;
    if (load_mo & 1u) {                           /* a sound load: the motion on the common parameters stays */
        (void)motion_sound_loaded(t, load_from, t->eng_req);
        if ((load_mo & 2u) && motion_count(t))
            motion_set_enabled(t, 1);
        load_mo = 0;
    }
    motion_rebase(t);
    undo.after = track_sig(t);
    undo.keep = 1;
    undo.t_ms = fm1_ms;
}

/* the editor's SET right after a load on the selected track (an audition: G_ENGSEL, then the patch's
 * values): part of that load, the copy from before it stays */
static void load_extend(track_t *t)
{
    if (undo.keep && undo.trk == trk_index(t) + 1u && !(undo.what & UNDO_MOT) && fm1_ms - undo.t_ms < 1500u) {
        undo.after = track_sig(t);
        undo.t_ms = fm1_ms;
    }
}

/* 1.1.5: a lock / automation edit by hand on track t is about to happen: the undo copy of the track as it is (as
 * ui_tools.c tl_undo_take, UNDO_MOT: the swap puts back its motion only). A knob turned on (the same tag, not 0:
 * the same knob of the same gesture), on the same track, nothing else changed and less than 1.5 s apart, shares the
 * copy from before its first detent; tag 0 (an add, a delete, a clear, a kind) always takes its own.
 * motion_undo_done after each */
static uint32_t undo_mot_tag;
/* what an edit's copy compares (undo.after): the motion; with the steps (UNDO_PAT: step_undo_take) the steps too */
static uint32_t edit_sig(const track_t *t) {
 uint32_t h=undo.what&UNDO_PAT?motion_sig(t)^steps_sig(t):motion_sig(t);
#if FELUCCA_HOME_PERF
 if(undo.what&UNDO_PERF)h^=hp_auto_sig(t);
#endif
 return h;
}
static void edit_undo_take(track_t *t, uint32_t tag, uint32_t what)
{
    uint32_t i = trk_index(t);
    undo_loop = 0;
    undo_cue();
    if (tag && tag == undo_mot_tag && undo.keep && undo.trk == i + 1u && undo.what == what &&
        edit_sig(t) == undo.after && fm1_ms - undo.t_ms < 1500u)
        return;
    undo_mot_tag = tag;
    undo.trk = (uint8_t)(i + 1u);
    undo.what = (uint8_t)what;
    undo.eng = t->eng_req;
    undo.preset = t->preset;
    undo.user = t->user;
    memcpy(undo.p, t->p, sizeof undo.p);
    memcpy(undo.step, t->step, sizeof undo.step);
    undo.lfo2 = lfo2_config[i];
    undo.pat = pat_sig[i];
    undo.from = pat_from[i];
    undo.from_h = pat_from_h[i];
    undo.patn = pat_last[i];
    motion_snapshot_track(t, &undo.motion_backup);
#if FELUCCA_HOME_PERF
    if(what&UNDO_PERF)hp_auto_undo_take(t);
#endif
    undo.keep = 0;
}
static void motion_undo_take(track_t *t, uint32_t tag) { edit_undo_take(t, tag, UNDO_MOT); }
#if FELUCCA_HOME_PERF
static void perf_undo_take(track_t*t,uint32_t tag){edit_undo_take(t,tag,UNDO_MOT|UNDO_PERF);}
#endif
/* 1.2: a step's CHANCE / RATCH edited on SEQ > AUTOMATION (ui_events.c): the swap puts back the steps (and LEN DIV
 * SWING GATE, as copied) and the motion, the sound stays. motion_undo_done after each, as for a lock */
static void step_undo_take(track_t *t, uint32_t tag) { edit_undo_take(t, tag, UNDO_MOT | UNDO_PAT); }
static void motion_undo_done(track_t *t)
{
    undo.after = edit_sig(t);
    undo.keep = 1;
    undo.t_ms = fm1_ms;
}

static int param_kept(uint32_t i);
static int load_kept(uint32_t i);

/* SAVE held: what the loads changed (undo.what) and the copy change places, so held again = the loads
 * again. The sound: engine, preset and its parameters (not param_kept); the pattern: the steps and LEN
 * DIV SWING GATE. The mix (LEVEL PAN MUTE) stays: no load changes it */
static void undo_swap(void)
{
    track_t *t;
    uint32_t i;
    char b[4] = {'T', 0, 0, 0};
    if (!undo.trk) {
        ui_message("NOTHING TO UNDO");
        return;
    }
    t = &trk[(undo.trk - 1u) % NTRK];
#if FELUCCA_HOME_PERF
    if((undo.what&UNDO_PERF)&&!hp_auto_undo_ready(t)){ui_message("PERF UNDO UNAVAILABLE");return;}
#endif
    motion_restore(t);
    motion_store_t current_motion;
    motion_snapshot_track(t, &current_motion);
    if (motion_replace_native(t, &undo.motion_backup) != 0) {
        ui_message("AUTOMATION FULL");
        return;
    }
#if FELUCCA_HOME_PERF
    if((undo.what&UNDO_PERF)&&!hp_auto_undo_swap(t)){
        (void)motion_replace_native(t,&current_motion);ui_message("PERF UNDO UNAVAILABLE");return;
    }
#endif
    undo.motion_backup = current_motion;
    if ((undo.what & ~UNDO_PERF) == UNDO_MOT) motion_fx_refresh(t);
    fm1_irq_off();                                /* the audio ISR must not see half a sound */
    if (undo.what & UNDO_SOUND) {
        uint8_t e = t->eng_req, pr = t->preset, u = t->user;
        panic_req |= (uint8_t)(1u << trk_index(t));
        t->eng_req = undo.eng;
        t->preset = undo.preset;
        t->user = undo.user;
        undo.eng = e;
        undo.preset = pr;
        undo.user = u;
        for (i = 0; i < P_COUNT; i++)
            if (!param_kept(i)) {
                int16_t v = t->p[i];
                t->p[i] = undo.p[i];
                undo.p[i] = v;
            }
    }
    if (undo.what & UNDO_PAT) {
        seq_extend_end[trk_index(t)] = seq_extend_target[trk_index(t)] = 0;
        uint32_t ps = pat_sig[trk_index(t)];
        uint8_t pn = pat_last[trk_index(t)];
        pat_sig[trk_index(t)] = undo.pat;
        undo.pat = ps;
        pat_last[trk_index(t)] = undo.patn;
        undo.patn = pn;
        pn = pat_from[trk_index(t)];
        ps = pat_from_h[trk_index(t)];
        pat_from[trk_index(t)] = undo.from;
        pat_from_h[trk_index(t)] = undo.from_h;
        undo.from = pn;
        undo.from_h = ps;
        for (i = P_SLEN; i <= P_SGATE; i++) {
            int16_t v = t->p[i];
            t->p[i] = undo.p[i];
            undo.p[i] = v;
        }
        for (i = 0; i < NSTEP; i++) {
            step_t s = t->step[i];
            t->step[i] = undo.step[i];
            undo.step[i] = s;
        }
    }
    fm1_irq_on();
    if (undo.what & UNDO_SOUND) {
        uint32_t tr=trk_index(t);lfo2_config_t c=lfo2_config[tr];lfo2_load(tr,&undo.lfo2);undo.lfo2=c;
    }
    undo.keep = 0;                                /* the next load copies the track as it is now */
    if (t == TSEL)
        sync_reload = 1;
    b[1] = (char)('1' + trk_index(t));
    ui_say("UNDO/REDO ", b);
    ui.force = 1;
}

/* a 16-step pattern (PATTERNS[] format, user presets too) into steps 1..16, the rest empty, LEN 16 */
static void load_pat16(track_t *t, const uint8_t *note, const uint8_t *flags)
{
    uint32_t i;
    for (i = 0; i < NSTEP; i++) {
        step_t *s = &t->step[i];
        uint8_t n = i < 16u ? note[i] : 0, fl = i < 16u ? flags[i] : 0;
        s->note[0] = n;
        s->n = n ? 1 : 0;
        s->time = (fl & 4u) ? ST_TIE : n ? ST_NOTE : ST_REST;
        s->flags = n ? (fl & (SF_ACCENT | SF_SLIDE | SF_RATCH)) : 0;
        s->vel = n ? 96 : 0;
        s->hit = s->acc = 0;
        s->probability = 0;
        if (drum_track(t))                           /* a DRUM track: the lanes' notes as its grid */
            step_to_grid(s);
    }
    t->p[P_SLEN] = 16;
}

/* a 16-step drum grid (user presets of version 3: lane hits, their accents) into steps 1..16, the rest empty,
 * LEN 16 */
static void load_grid16(track_t *t, const uint8_t *hit, const uint8_t *acc)
{
    uint32_t i;
    for (i = 0; i < NSTEP; i++) {
        step_t *s = &t->step[i];
        step_clear(s);
        if (i < 16u && hit[i]) {
            s->time = ST_NOTE;
            s->hit = hit[i];
            s->acc = acc[i] & hit[i];
        }
    }
    t->p[P_SLEN] = 16;
}

static void track_defaults_steps(track_t *t)
{
    uint32_t i;
    motion_reset(t);
    for (i = 0; i < NSTEP; i++)
        step_clear(&t->step[i]);
}

/* SAVE > PHRASES: the factory patterns (PATTERNS[], "01".."13"), then the used user presets that hold
 * one ("U07"): list index n. Loading one replaces the track's steps 1..16 (the rest cleared) and LEN;
 * a user preset's pattern brings its stored LEN (at most 16), DIV, SWING and GATE too. The notes are
 * loaded as they are: the patterns are written for the register of their kind of sound, DRUM and
 * SLICE patterns are drum and slice numbers, and SCL TRANS / OCT transpose what plays */
static uint32_t pat_count(void) { return NPATTERNS + up_pat_count(); }

static void pat_label(uint32_t n, char *tag, char *name)   /* tag: 4 bytes ("01", "U07"), name: 13 */
{
    if (n < NPATTERNS) {
        tag[0] = (char)('0' + (n + 1u) / 10u);
        tag[1] = (char)('0' + (n + 1u) % 10u);
        tag[2] = 0;
        str_cpy(name, PATTERNS[n].name, 13);
    } else {
        uint32_t k = up_pat_nth(n - NPATTERNS);
        up_slot_label(tag, k);
        up_name(k, name);
    }
}

static void pat_load(track_t *t, uint32_t n)
{
    load_begin(t, UNDO_PAT);
    if (n < NPATTERNS)
        load_pat16(t, PATTERNS[n].note, PATTERNS[n].flags);
    else
        up_pat_load(t, up_pat_nth(n - NPATTERNS));
    pat_sig[trk_index(t)] = steps_sig(t);
    pat_last[trk_index(t)] = (uint8_t)(n + 1u);
    pat_from[trk_index(t)] = 0;                     /* (a phrase: no PROJECT slot) */
    load_end(t);
    ui.force = 1;
}

/* a pattern load would throw away steps of the user's (recorded, edited, from a project): ask first */
static int pat_needs_confirm(const track_t *t)
{
    return !seq_is_empty(t) && steps_sig(t) != pat_sig[trk_index(t)];
}

static uint32_t pat_pick(void)                   /* ui.ppick inside the list (user presets may be gone) */
{
    uint32_t n = pat_count();
    return ui.ppick < n ? ui.ppick : n - 1u;
}

/* SAVE > PHRASES LOAD: pattern n into track t, "LOADED 03 MELODY" */
static void pat_load_ui(track_t *t, uint32_t n)
{
    char tag[4], nm[13], b[20];
    pat_label(n, tag, nm);
    pat_load(t, n);
    str_cpy(b, tag, sizeof b);
    str_cpy(b + str_len(b), " ", 2);
    str_cpy(b + str_len(b), nm, sizeof b - str_len(b));
    ui_say("LOADED ", b);
}

/* the track's settings, not the sound's: what a sound load (factory or user preset, an engine jump,
 * TOOLS INIT) leaves alone. The mix (LEVEL, PAN, MUTE: the TRACKS faders), the arpeggiator (ARP, ARP 2),
 * the scale and key map (SCL, with the chord keys and LATCH), the pattern parameters (LEN, DIV, SWING, GATE; 1.2: QUANTIZE) and the SLICER
 * insert, which chops whatever the track plays in time with its sequencer. Caravel: CHORD SOURCE / EXT / OCT
 * (core.h CHORDSET_ID) are the track's too */
static int param_kept(uint32_t i)
{
#if CARAVEL_STASIS2
    if (DRY_ID(i) || i == P_SSEND) return 1;                  /* the track's DRY is part of its channel strip: a sound load leaves it */
#if !FELUCCA_FM4
    if (WD_ID(i)) return 1;                                   /* so are the FX balance (core.h P_FXM, P_WET, P_WMIX): the sound's own DLY and REV are inert in BALANCE */
#endif
#endif
    return i == P_LEVEL || i == P_PAN || i == P_MUTE || (i >= P_AMODE && i <= P_SGATE) ||
           (i >= P_SLCR && i <= P_SLDEPTH) || i == P_CHRD || i == P_VOIC || i == P_LATCH || i == P_SQNT ||
           CHORDSET_ID(i);
}

/* What a factory preset load (and an engine jump, MIDI program change, the editor) leaves of the track's own FX. The INSERT
 * (TYPE, A B C, MIX) is not part of any factory preset, so it stays: the track's channel strip, as the SLICER. The four
 * sends (DST CHO DLY REV) are the preset's (preset_t.fx) unless FX HOLD (MENU > VOICES, PREF_FX_HOLD) is on: then the
 * track's own stay. A user preset is a whole sound with its own sends and INSERT (upreset.c up_store): loading it sets
 * them, FX HOLD or not. The global DLY / REVERB / CHORUS (song.g) are no sound value and no load touches them. A load
 * that starts a sound from scratch (power-on, project INIT, SOUND INIT) takes the sends and the INSERT whatever the
 * setting says: fx_fresh counts those. (undo and CLEAN INIT keep to param_kept: SAVE held gives back what the load
 * changed; CLEAN INIT clears the FX) */
static uint8_t fx_fresh;
static int param_send(uint32_t i) { return i >= P_DIST && i <= P_REV; }
static int param_insert(uint32_t i) { return (i >= P_ITYPE && i <= P_IMIX) || i == P_FILT; }   /* (0.3.0: the track's FILTER is part of it) */
static int fx_hold(void) { return (ui_prefs3 & (PREF_FX_HOLD >> 24)) != 0u && !fx_fresh; }
static int load_kept(uint32_t i)
{
#if CARAVEL_STASIS2 && !FELUCCA_FM4
    if (i == P_SSEND && fx_fresh) return 0;         /* INIT resets the ring send; ordinary sound loads preserve it */
#endif
    return param_kept(i) || (fx_hold() && (param_send(i) || param_insert(i)));
}

/* a retired preset kept as an alias, so stored preset numbers stay valid: SAMPLE 1, once TRANH, is PIANO
 * (tools/gen_samples.py SMP_SET_ORIG). It loads as the original; browsing skips it. -> the preset k stands for.
 * (SAMPLE 4, once PERC, is past SMP_NPRESETS: apply_preset_to loads it as DRUM) */
static uint32_t preset_orig(const engine_t*e,uint32_t k){(void)e;return k;}

/* the presets of engine e that browsing shows before preset k (k = npresets: all of them) */
static uint32_t preset_rank(const engine_t*e,uint32_t k){(void)e;return k;}

#define preset_shown(e) (ENGINES[e]->npresets)

/* DIGITAL (engine 1, retired): t's sound = p, values as DIGITAL has them, converted to FM6 with a patch of its own
 * (fm4_convert.c). Every path that brings a DIGITAL sound into a track ends here: a track never keeps engine 1 */


/* DIGITAL preset k (a stored preset number of engine 1: the editor's PRESET, SET G_ENGSEL, an old project's
 * power-on sound): its sound as a preset load sets it, converted. The sound only (not the steps, not param_kept) */


static void set_engine_of(track_t *t, uint32_t ei);
/* preset pi of the engine the track asked for: the sound only (not the steps, not param_kept) */
/* Caravel 0.3.2: the eleven DRONE cell presets (5..15) come with a slow movement, two LFOs that run free (TRIG FREE, a note
 * does not restart them) on two engine values through the matrix: LFO on engine value d1 by a1 %, LFO2 on d2 by a2 %. The
 * rates (LFO_HZ_X100 steps) are 0.05 .. 0.20 Hz, periods of 5 to 20 s, and unrelated within a preset, so the movement does
 * not repeat soon. The values are a first set chosen against each preset's character (docs/engines/drone-cells.md); the
 * legacy presets 0..4 and every other engine load without any. d1, d2: 0 SPREAD, 1 DETUNE, 2 COUPLE, 4 CHAR, 5 DRIFT, 7 TONE */
typedef struct { uint8_t lrate, l2rate, d1, d2; int8_t a1, a2; } drone_motion_t;
static const drone_motion_t DRONE_MOTION[11] = {
    { 2, 11, 2, 7,  12,  14},   /*  5 CELL AIR     coupling and tone breathe slowly */
    { 0,  5, 7, 1,  10,  10},   /*  6 CELL CHN     tone opens and closes, the beating changes pace */
    { 8, 15, 2, 7,  10,  12},   /*  7 CELL RNG     the ring's roughness swells */
    { 5, 16, 7, 2,  10,   8},   /*  8 GLASS CHOIR  the shimmer moves */
    { 0,  2, 1, 2,  12,   8},   /*  9 TIDE         the tide: detune and coupling */
    { 5, 13, 0, 7,   8,  10},   /* 10 IRON BELLS   the bells' spacing and brightness */
    { 0,  8, 7, 2,  14,   8},   /* 11 SUB FOG      the fog lifts and settles */
    {16, 23, 2, 5,  10, -10},   /* 12 SWARM        restless, a little faster */
    {11, 19, 7, 4,  10,  10},   /* 13 STATIC       the wire's brightness and character */
    { 5, 13, 4, 2,  10,  10},   /* 14 RUST         grit and ring */
    {26, 16, 2, 7,  12,  10},   /* 15 MOON PULSE   the pulse itself */
};
static __attribute__((noinline)) void drone_motion_values(int16_t *p, lfo2_config_t *c, uint32_t pi)
{
    const drone_motion_t *m;
    if (pi < 5u || pi >= 5u + NELEM(DRONE_MOTION))
        return;
    m = &DRONE_MOTION[pi - 5u];
    p[P_LRATE] = m->lrate;
    p[P_LWAVE] = 0;                                /* SIN */
    p[P_LTRIG] = 1;                                /* FREE */
    p[P_M1SRC] = MS_LFO;  p[P_M1DST] = (int16_t)(MD_E1 + m->d1); p[P_M1AMT] = m->a1;
    p[P_M2SRC] = MS_LFO2; p[P_M2DST] = (int16_t)(MD_E1 + m->d2); p[P_M2AMT] = m->a2;
    c->p[L2_RATE] = m->l2rate;            /* (lfo2_load has just cleared it: the other values stay default) */
    c->p[L2_WAVE] = 0;
    c->p[L2_TRIG] = 1;
}

/* NOISE (eng_noise_cv.c): SLOW SWEEP (2) and BROWN TIDE (3) move the filter with the track LFO through the matrix (LFO -> CUT,
 * per voice and smooth: AMT 12 = +-12 filter steps, ~+-10 semitones), the LFO a free-running sine at 0.13 / 0.06 Hz (periods
 * of ~8 and ~17 s, LFO_HZ_X100 steps 18 and 2). Every other NOISE preset loads without any */
static __attribute__((noinline)) void noise_motion_values(int16_t *p, uint32_t pi)
{
    if (pi != 2u && pi != 3u)
        return;
    p[P_LRATE] = pi == 2u ? 18 : 2;
    p[P_LWAVE] = 0;                                /* SIN */
    p[P_LTRIG] = 1;                                /* FREE */
    p[P_M1SRC] = MS_LFO; p[P_M1DST] = MD_CUT; p[P_M1AMT] = pi == 2u ? 12 : 7;
}

static __attribute__((noinline)) void preset_sound_values(uint32_t eng,uint32_t pi,int16_t*p,lfo2_config_t*l2)
{
 const engine_t*e=ENGINES[eng%NENGINES];const preset_t*v=&e->presets[pi%e->npresets];
 for(uint32_t i=0;i<P_E0;i++)p[i]=TP[i].def;
 for(uint32_t i=0;i<8;i++)p[P_E0+i]=v->e[i];
 p[P_ATK]=v->env[0];p[P_DEC]=v->env[1];p[P_SUS]=v->env[2];p[P_REL]=v->env[3];
 p[P_ED_FLT]=v->fenv;p[P_VOICE]=v->mono?V_LEGATO:V_POLY;
 static const uint8_t fx[]={0,24,28,36};
 for(uint32_t i=0;i<4;i++)p[P_DIST+i]=v->fx[i]?v->fx[i]-1:fx[i];
 memset(l2,0,sizeof*l2);if(eng==ENGI_DRONE)drone_motion_values(p,l2,pi);
 if(eng==ENGI_NOISE)noise_motion_values(p,pi%e->npresets);
 if(eng==ENGI_ENSEMBLE)p[P_SPRD]=ens_width(pi);          /* the preset's width (eng_ensemble.c ENS_WIDTH): a factory load has always set SPRD, to 0; a user preset and a project store theirs */
}

static void apply_preset_to(track_t *t, uint32_t pi)
{
    const engine_t *e = ENGINES[t->eng_req % NENGINES];
    uint32_t i;

    load_begin(t, UNDO_SOUND);
    panic_req |= (uint8_t)(1u << trk_index(t));       /* MONO/POLY may change: release what sounds */
    t->user = 0;
    if (t == TSEL)
        sync_reload = 1;
    if (!e->npresets) {
        load_end(t);
        return;
    }
    pi = preset_orig(e, pi % e->npresets);
    t->preset = (uint8_t)pi;
    int16_t values[P_COUNT];lfo2_config_t l2;
    preset_sound_values(t->eng_req,pi,values,&l2);
    for(i=0;i<P_COUNT;i++)if(!load_kept(i))t->p[i]=values[i];
    lfo2_load(trk_index(t),&l2);
    load_end(t);
}

/* the engine's defaults and its first preset. With the audio IRQ off: the ISR sees the old engine with
 * its values or the new one with its own (voice.c engine_block), never one with the other's */
static void set_engine_of(track_t *t, uint32_t ei)
{
    const engine_t *e = ENGINES[ei % NENGINES];
    uint32_t i;

    load_begin(t, UNDO_SOUND);
    fm1_irq_off();
    t->eng_req = (uint8_t)(ei % NENGINES);
    for (i = 0; i < 8u; i++)
        t->p[P_E0 + i] = e->edit[i].def;
    apply_preset_to(t, 0);
    fm1_irq_on();
    load_end(t);
}

static void apply_preset(uint32_t pi) { apply_preset_to(TSEL, pi); }
static void set_engine(uint32_t ei) { set_engine_of(TSEL, ei); }
/* SOUND INIT: the engine's defaults and its first preset with its sends, FX HOLD or not (the steps stay) */
static void sound_init(void)
{
    fx_fresh++;
    set_engine(TSEL->eng_req);
    fx_fresh--;
}

/* CLEAN INIT (1.5.5, #190): the engine's basic sound, nothing added: E1..E8 at the engine's own defaults (not its first
 * preset's), every other sound value at its default (TP: no FX sends DIST CHO DLY REV, INSERT OFF, no LFO or ENV DEST
 * amounts, the MOD slots off, no GLIDE, POLY), the ENV neutral (ATK 0, SUS 100 %, a short REL; DRUM: its kit's own, so
 * the hits ring as they should); FM6 the init voice (one sine carrier, ALGORITHM 1; SLOT OWN). What INIT keeps stays
 * (param_kept: LEVEL PAN MUTE, ARP, SCL, the sequence, SLICER, the chord keys); the steps stay. One undo, as INIT
 * (SAVE held). INIT itself is unchanged (the engine's defaults and its first preset) */
#define CLEAN_REL 40                                   /* ~18 ms */
static void clean_engine_of(track_t *t)
{
    uint32_t ei = t->eng_req % NENGINES, i;
    const engine_t *e = ENGINES[ei];

    load_begin(t, UNDO_SOUND);
    set_engine_of(t, ei);                             /* (nested in this load: one undo copy, from before) */
    fm1_irq_off();
    for (i = 0; i < P_E0; i++)
        if (!param_kept(i)
#if CARAVEL_STASIS2 && !FELUCCA_FM4
            || i == P_SSEND
#endif
        )
            t->p[i] = TP[i].def;
    for (i = 0; i < 8u; i++)
        t->p[P_E0 + i] = e->edit[i].def;
    if (ei == ENGI_DRUM && e->npresets) {
        t->p[P_ATK] = e->presets[0].env[0];
        t->p[P_DEC] = e->presets[0].env[1];
        t->p[P_SUS] = e->presets[0].env[2];
        t->p[P_REL] = e->presets[0].env[3];
    } else {
        t->p[P_ATK] = 0;
        t->p[P_SUS] = TP[P_SUS].max;
        t->p[P_REL] = CLEAN_REL;
    }
    fm1_irq_on();

    load_end(t);
}
static void clean_engine(void) { clean_engine_of(TSEL); }

/* MIDI Program Change (1.5.1, #179 by renebohne): program n on track t, as the PRESETS list numbers the engine's sounds
 * from 0: its n-th preset, the aliases skipped (preset_orig), loaded as from there (the track's own settings kept, one
 * undo for a run of them). DRUM: its n-th KIT, the retired variants skipped (enum_orig); FM6: its presets (F1..F8),
 * then the voice bank's B1..B32 through SLOT as the knob loads them (fm6_poll; the rest of the sound stays), an empty
 * one ignored. A program past the last is ignored, not wrapped: a number is always the same sound */
static volatile uint8_t *const mpc_io = ui.mpc;
static void midi_pc_load(track_t *t, uint32_t n)
{
    uint32_t e = t->eng_req % NENGINES, k;
    if (e == ENGI_DRUM) {
        const param_desc_t *d = param_desc_of(e, P_E0);
        for (k = (uint32_t)d->min; k <= (uint32_t)d->max && (enum_orig(d, (int32_t)k) != (int32_t)k || n--); k++)
            ;
        if (k <= (uint32_t)d->max)
            t->p[P_E0] = (int16_t)k;
        return;
    }
    if (n >= preset_shown(e)) return;
    for (k = 0; preset_orig(ENGINES[e], k) != k || n--; k++)   /* the n-th shown preset */
        ;
    apply_preset_to(t, k);
}
static void midi_pc_poll(void)                       /* main loop (ui_input) */
{
    uint32_t k, v;
    for (k = 0; k < NTRK; k++) {
        if (!ui.mpc[k])
            continue;
        fm1_irq_off();                               /* (the ISR may note another meanwhile) */
        v = ui.mpc[k];
        ui.mpc[k] = 0;
        fm1_irq_on();
        midi_pc_load(&trk[k], v & 127u);
        ui.force = 1;
    }
}

static void track_defaults(track_t *t)
{
    uint32_t i;
    for (i = 0; i < P_E0; i++)
        t->p[i] = TP[i].def;
    track_defaults_steps(t);
}

#if CARAVEL_UX_LAYERS
static int uxl_head_names_sound(void);               /* ui_uxl.c: the header already names engine and preset */
#endif
/* switch engine (its defaults + first preset) and say so (not where the header names the sound: the message covered it for its time) */
static void select_engine(uint32_t e)
{
    set_engine(e);
#if CARAVEL_UX_LAYERS
    if (!uxl_head_names_sound())
#endif
    ui_say("ENGINE ", ENGINES[TSEL->eng_req]->name);
    ui.force = 1;
}

/* the presets of every engine (in ENGINE_ORDER), then the used user presets, as one list (the PRESETS knob and the
 * PRESETS page browse it) */
static uint32_t preset_all_pos(uint32_t *total)          /* list index of the selected track's preset */
{
    uint32_t n = 0, cur = 0, e, r;
    for (r = 0; r < NENG_SHOWN; r++) {                  /* (engines.c ENGINE_ORDER) */
        const engine_t *en = ENGINES[e = eng_vis(r)];
        if (e == TSEL->eng_req)
            cur = n + preset_rank(en, preset_orig(en, TSEL->preset % (en->npresets ? en->npresets : 1u)));
        n += preset_shown(e);
    }
    if (user_of(TSEL) < UP_SLOTS)
        cur = n + up_rank(user_of(TSEL));
    *total = n + up_count();
    return cur;
}

/* list index n (< total) -> engine, *k its preset; NENGINES = user preset, *k its slot */
static uint32_t preset_all_at(uint32_t n, uint32_t *k)
{
    uint32_t e = 0, i, r;
    for (r = 0; r < NENG_SHOWN && n >= preset_shown(eng_vis(r)); r++)
        n -= preset_shown(eng_vis(r));
    if (r == NENG_SHOWN) {
        *k = up_nth(n);
        return NENGINES;
    }
    e = eng_vis(r);
    for (i = 0; preset_orig(ENGINES[e], i) != i || n--; i++)    /* the n-th shown preset */
        ;
    *k = i;
    return e;
}

/* PRESETS > LIST (KNOB 4): ALL, FAV (favorites.filter, as up to 1.1.5), or one category (1.2, Discussion #90: BASS ..
 * OTHER, category.c): the list mode 0 ALL, 1 FAV, 1 + CAT_* a category. The category is kept with the settings in a
 * byte no engine uses (ui_lcat: 0 = none; firmware before reads ALL there, and favorites.filter stays 0 / 1 for it, the
 * editor and backups); the PRESETS knob and page browse that list */
#define ui_lcat (favorites.factory[15][11])
#define LIST_N (1u + CAT_N)                              /* ALL FAV BASS LEAD PAD PLUCK KEYS DRUM FX OTHER */
static uint32_t list_mode(void) { return favorites.filter ? 1u : ui_lcat && ui_lcat < CAT_N ? 1u + ui_lcat : 0u; }
static void list_set(uint32_t m)
{
    favorites.filter = m == 1u;
    ui_lcat = (uint8_t)(m >= 2u && m < LIST_N ? m - 1u : 0u);
}
static const char *list_name(uint32_t m) { return m == 0u ? "ALL" : m == 1u ? "FAV" : CAT_NAME[(m - 1u) % CAT_N]; }
/* the category of list entry e, k (preset_all_at: NENGINES = user preset k) */
static uint32_t sound_cat(uint32_t e, uint32_t k) { return e == NENGINES ? up_cat(k) : preset_cat(e, k); }
static int list_keep(uint32_t e, uint32_t k)
{
    uint32_t m = list_mode();
    return m == 1u ? favorite_has(e, k) : m ? sound_cat(e, k) == m - 1u : 1;
}
/* the category of the sound track t plays: its user preset's, else its factory preset's (the NAME screen's default) */
static uint32_t track_cat(const track_t *t)
{
    uint32_t u = user_of(t);
    return u < UP_SLOTS ? up_cat(u) : preset_cat(t->eng_req % NENGINES, t->preset);
}

static uint32_t preset_pos(uint32_t *total)
{
    uint32_t all, current = preset_all_pos(&all), n = 0, pos = 0xFFFFFFFFu;
    if (!list_mode()) { *total = all; return current; }
    for (uint32_t i = 0; i < all; i++) {
        uint32_t k, e = preset_all_at(i, &k);
        if (!list_keep(e, k)) continue;
        if (i == current) pos = n;
        n++;
    }
    *total = n;
    return pos == 0xFFFFFFFFu ? n : pos; /* current sound need not be in the list */
}
static uint32_t preset_at(uint32_t n, uint32_t *k)
{
    uint32_t all;
    if (!list_mode()) return preset_all_at(n, k);
    preset_all_pos(&all);
    for (uint32_t i = 0; i < all; i++) {
        uint32_t e = preset_all_at(i, k);
        if (list_keep(e, *k) && !n--) return e;
    }
    *k = UP_SLOTS;
    return NENGINES;
}
static int preset_favorite(void)
{
    uint32_t k = user_of(TSEL);
    return favorite_has(k < UP_SLOTS ? NENGINES : TSEL->eng_req,
                                        k < UP_SLOTS ? k : TSEL->preset);
}
/* #197: a settings change made by a knob (PRESETS > LIST, the FAV mark on PRESETS and in the EDIT layer) is written
 * later, as MENU's are when it closes: a write erases a flash sector with the interrupts off (~40 ms), which stops the
 * LED scan (every LED but one column's goes dark: a flash of the whole panel) and the audio. Written once the view it
 * was made in is left (another page, HOME, a layer opened or let go, the MENU) or after SET_LATER_MS without panel
 * input (ui.c scrn.idle; the autosave's wait), never on every detent; settings_poll still waits for the transport */
#define SET_LATER_MS 10000u
static struct { uint8_t on, page, home, layer; } set_later __attribute__((section(".pool")));   /* (.bss as before) */
static void settings_later(void)
{
    set_later.on = 1;
    set_later.page = ui.page;
    set_later.home = ui.home;
    set_later.layer = ui.layer;
}
static void settings_later_poll(void)                  /* ui_input, every pass */
{
    if (set_later.on && (set_later.page != ui.page || set_later.home != ui.home || set_later.layer != ui.layer ||
                         ui.menu || fm1_ms - scrn.idle >= SET_LATER_MS)) {
        set_later.on = 0;
        settings_save();
    }
}
static void preset_mark(int on)
{
    uint32_t k = user_of(TSEL);
    if (favorite_set(k < UP_SLOTS ? NENGINES : TSEL->eng_req, k < UP_SLOTS ? k : TSEL->preset, on)) {
        ui.force = 1;
        settings_later();
    }
}

/* the pattern the selected track's sound suggests: its index in the SAVE > PHRASES list, or -1. A factory
 * preset's PAT(n); a user preset that holds a pattern: that one ("U07") */
static int32_t preset_pat_hint(void)
{
    const engine_t *e = ENGINES[TSEL->eng_req % NENGINES];
    uint32_t u = user_of(TSEL);
    if (u < UP_SLOTS)
        return up_has_pat(u) ? (int32_t)(NPATTERNS + up_pat_rank(u)) : -1;
    if (!e->npresets)
        return -1;
    u = e->presets[TSEL->preset % e->npresets].pat;
    return u && u <= NPATTERNS ? (int32_t)u - 1 : -1;
}

static void preset_hinted(void)                     /* after a sound load: SAVE > PHRASES starts at the suggested pattern */
{
    int32_t h;
    if ((h = preset_pat_hint()) >= 0)
        ui.ppick = (uint8_t)h;
    ui.force = 1;
}

static void preset_go(uint32_t n)                    /* load list index n into the selected track (the sound only) */
{
    uint32_t k, e = preset_at(n, &k);
    if (e == NENGINES) {
        up_load(k);
    } else {
        if (e != TSEL->eng_req)
            select_engine(e);
        apply_preset(k);
    }
    preset_hinted();
}

/* the EDIT layer's KNOB 2 (ui_layer.c): the selected track's engine only: its factory presets, then the used user presets
 * made with it (slot order). List index of the current sound; *total the length */
static uint32_t eng_list_pos(uint32_t *total)
{
    const engine_t *en = ENGINES[TSEL->eng_req % NENGINES];
    uint32_t e = TSEL->eng_req % NENGINES, np = preset_shown(e), u = user_of(TSEL), k, n = 0;
    uint32_t cur = np ? preset_rank(en, preset_orig(en, TSEL->preset % en->npresets)) : 0u;   /* (#124: the aliases
                                        * skipped, as on PRESETS: SAMPLE 1 loads as 0, so counting it stuck KNOB 2) */
    for (k = 0; k < UP_SLOTS; k++)
        if (up_used(k) && up_engine(k) == e) {
            if (k == u)
                cur = np + n;
            n++;
        }
    *total = np + n;
    return cur;
}

static void eng_list_step(int32_t direction)         /* the next / previous sound of the engine (wraps) */
{
    uint32_t total, cur = eng_list_pos(&total), e = TSEL->eng_req % NENGINES, np = preset_shown(e), k, n;
    if (total < 2u)
        return;
    n = (cur + (direction > 0 ? 1u : total - 1u)) % total;
    if (n < np) {
        for (k = 0; preset_orig(ENGINES[e], k) != k || n--; k++)   /* the n-th shown preset */
            ;
        apply_preset(k);
    } else {
        n -= np;
        for (k = 0; k < UP_SLOTS; k++)
            if (up_used(k) && up_engine(k) == e && !n--) {
                up_load(k);
                break;
            }
    }
    preset_hinted();
}

static void preset_step(int32_t direction)
{
    uint32_t total, cur = preset_pos(&total);
    if (!total) { ui_message(list_mode() == 1u ? "NO FAVORITES" : "NO SOUNDS IN LIST"); return; }
    preset_go(cur >= total ? (direction > 0 ? 0 : total - 1) :
              (cur + (direction > 0 ? 1u : total - 1u)) % total);
}

/* The PRESETS strip (owner 2026-12-19): turning PRESETS shows, on the lower half of the screen, the sound now loaded with its
 * engine, and the ones before and after it in the list the knob walks (LIST: ALL, FAV, a category); the page above goes on
 * (ui_draw.c draw_strip). It stays STRIP_MS after the last detent; a button or another knob takes it away at once. Not on the
 * PRESETS page: that is the list */
#define STRIP_MS 2500u
static struct { uint32_t ms; uint8_t on; } strip __attribute__((section(".pool")));
static void strip_show(void) { strip.ms = fm1_ms; strip.on = 1; }
static void strip_poll(uint32_t pressed)         /* ui_input, every pass */
{
    if (strip.on && (pressed || panel_role != EN_PRESET || fm1_ms - strip.ms >= STRIP_MS))
        strip.on = 0, ui.force = 1;
}

/* Seven display rows. FAV and a category use a bounded window, not a repeating carousel.
 * Return total for an empty row; a current sound not in the list shows the start. */
static uint32_t preset_visible(uint32_t cur, uint32_t total, uint32_t row)
{
    uint32_t first, last;
    if (!total || row >= 7u) return total;
    if (!list_mode())
        return (cur + total * 4u + row - 3u) % total;
    first = cur < total && cur > 3u ? cur - 3u : 0u;
    last = total > 7u ? total - 7u : 0u;
    if (first > last) first = last;
    return first + row < total ? first + row : total;
}

/* HOME: the track KNOB k edits (MENU > HOME LEVELS, 1.5: track k; else the selected one) and what: the engine's four
 * main parameters, or (LEVELS) the track's LEVEL, as the GLO layer's knobs */
static track_t *home_trk(uint32_t k) { return home_levels() ? &trk[k & 3u] : TSEL; }
static const param_desc_t *home_param(uint32_t k, int16_t **vp)
{
    uint32_t id = home_levels() ? (uint32_t)P_LEVEL : ENGINES[TSEL->eng_req % NENGINES]->knob[k & 3u];
    *vp = &home_trk(k)->p[id];
    return track_desc(home_trk(k), id);
}

/* select track i (KNOB 1 on TRACKS, the editor): its sound, pages and pattern from now on */
static void track_select(uint32_t i)
{
    if (i >= NTRK || i == song.sel)
        return;
    song.sel = (uint8_t)i;
#if FELUCCA_HOME_PERF
    hp_editor_sync();
#endif
    ui.entry_open = 0;
    ui.hot_t = 0;
    ui.ev_keep = 0;                              /* (AUTOMATION: a row kept at its default was the other track's) */
    ui.cursor = 0;
    ui.bank = 0;
    follow.hold = 0;                             /* (1.6, #242: the roll follows the new track's playhead) */
    sync_reload = 1;
    ui.force = 1;
}

#include "ui_slice.c"                             /* EDIT > SLICES: SLICE's slices by hand (an action page too) */
#include "ui_events.c"                            /* SEQ > AUTOMATION: locks, events, CHANCE, RATCH as a list (an action page) */
#include "midi_learn.c"                           /* MIDI LEARN (1.5): GLO + D4, a knob, a CC */

/* ---------------------------------------------------- action pages --- */
/* Pages whose purpose is an action (SAVE > USER, PHRASES, PROJECT, TOOLS, EDIT > SLICES, SEQ > AUTOMATION): the knobs pick,
 * OCT+ does it, OCT- cancels the picked action or goes HOME (ui_input.c). There OCT- / OCT+ do not
 * shift the octave */
static int go_id(uint32_t id) { return id == G_LOAD || id == G_SAVE || id == G_CLRSEQ || id == G_INITSND; }

static uint32_t act_cols(void)                   /* the columns that are actions, a bit each; 0 = not such a page */
{
    const page_t *pg = cur_page();
    uint32_t c, m = 0;
    if (ui.home)
        return 0;
#if CARAVEL_REVERB_MINIMAL && !CARAVEL_STASIS2
    if (pg->graph == GR_STLAYER) return 8u;
#endif
    if (pg->graph == GR_EVENTS) return 16u;     /* AUTOMATION: no knob is an action; OCT+ by the row (ev_oct) */
    if (pg->graph == GR_TOOLS) return 15u;
    if (pg->graph == GR_SLOTS) return 14u;
    if (pg->graph == GR_SONG)
        return 1u;                               /* PLAY / STOP (also the PLAY button) */
    if (pg->graph == GR_PATS)
        return 2u;                               /* LOAD */
    if (pg->graph == GR_USER)
        return 14u;                              /* LOAD ERASE SAVE */
    if (pg->graph == GR_SLICES)
        return slice_page_ok() ? 12u : 0u;       /* SPLIT JOIN (a SLICE track only) */
    if (pg->graph == GR_SLOTS)
        return 14u;                              /* PROJECT: ERASE (1.5.5, #199) LOAD SAVE */
    if (pg->scope == SC_GLOBAL)
        for (c = 0; c < 4u; c++)
            if (go_id(pg->id[c]))
                m |= 1u << c;
    return m;
}

/* the action OCT+ does: its column + 1, 0 = none picked yet */
static uint32_t act_col(void)
{
    if (!ui.home && cur_page()->graph == GR_SONG) return 1u;
    if (!ui.home && cur_page()->graph == GR_EVENTS) return 5u;
    return ui.act;                               /* (PHRASES: LOAD picked on entry, its knob picks or drops it as on USER) */
}

static const char *act_name(uint32_t c)          /* column c's action (the footer hint) */
{
    static const char *const UP_GO[3] = {"LOAD", "ERASE", "SAVE"};
    uint32_t id = cur_page()->id[c & 3u];
#if CARAVEL_REVERB_MINIMAL && !CARAVEL_STASIS2
    if (cur_page()->graph == GR_STLAYER)
        return stasis_layer_can_cancel() ? "CANCEL" : song.g[G_STMODE] == 1 ? "BLEND" : "ADD";
#endif
    if (cur_page()->graph == GR_EVENTS) return ev_act_name();
    if (cur_page()->graph == GR_SLOTS && c == 1u) return ui.proj_erase ? "ERASE" : "NEW";
    if (cur_page()->graph == GR_TOOLS) {
        static const char *const actions[] = {"CLEAR", "INIT", "DELETE", "CLEAR"};
        return (c & 3u) == 1u && ui.tl_clean ? "CLEAN" : actions[c & 3u];   /* (1.5.5: KNOB 2 on: CLEAN INIT) */
    }
    if (cur_page()->graph == GR_SONG)
        return song.playing || 0 ? "STOP" : "PLAY";
    if (cur_page()->graph == GR_PATS)
        return "LOAD";
    if (cur_page()->graph == GR_USER)
        return UP_GO[(c + 2u) % 3u];
    if (cur_page()->graph == GR_SLICES)
        return c == 3u ? "JOIN" : "SPLIT";
    if (cur_page()->graph == GR_SLOTS && (c & 3u) == 1u)
        return "ERASE";
    return id == G_CLRSEQ ? "CLEAR" : id == G_INITSND ? "INIT" : id == G_LOAD ? "LOAD" : "SAVE";
}

/* the picked action would do something now (OCT+ breathes): another pattern, a used slot, stopped for
 * a flash write, steps to clear */
static int act_ready(void)
{
    uint32_t c = act_col(), s = song.sel, id;
    if (!c--)
        return 0;
#if CARAVEL_REVERB_MINIMAL && !CARAVEL_STASIS2
    if (cur_page()->graph == GR_STLAYER)
        return stasis_layer_can_start() || stasis_layer_can_cancel();
#endif
    if (cur_page()->graph == GR_EVENTS) return ev_act_ready();
    if (cur_page()->graph == GR_TOOLS) return c == 0u ? !seq_is_empty(TSEL) || motion_count(TSEL) : c == 1u;
    if (cur_page()->graph == GR_PATS)
        return pat_last[s] != pat_pick() + 1u || steps_sig(TSEL) != pat_sig[s];
    if (cur_page()->graph == GR_USER)
        return c == 3u ? !song.playing : up_used(ui.uslot) && (c == 1u || !song.playing);
    if (cur_page()->graph == GR_SLOTS && c == 1u)       /* PROJECT ERASE: a used slot, stopped */
        return !ui.proj_erase || (!song.playing && project_used((uint32_t)song.g[G_SLOT] - 1u));
    id = cur_page()->id[c & 3u];
    if (id == G_LOAD)
        return project_used((uint32_t)song.g[G_SLOT] - 1u);
    if (id == G_SAVE)
        return !song.playing;
    if (id == G_CLRSEQ)
        return !seq_is_empty(TSEL);
    return 1;
}



