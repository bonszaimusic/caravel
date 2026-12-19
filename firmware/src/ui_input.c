/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Leo Kuroshita (@kurogedelic), Hügelton Instruments */
/* Felucca UI input: LEDs, knobs and buttons, SEQ step entry, panel setup. */
#include "ui_name.c"                                    /* NAME: naming user presets and projects */
uint8_t link_setup_row;                              /* LINK page: 0 LINK, 1 HARMONY SETUP */
uint8_t link_chords_row;                             /* LINK page in BUILD: 1 CHORDS, PLAY's first SEL page (K1 ROOT K2 CHORD K3 LEFT
                                                      * K4 LATCH; guess test 2026-12-18), before HARM */
uint8_t chord_ext_row;                               /* CHORD page: 0 CHORD KEYS, 1 CHORD EXT (a virtual row: no page of its own) */
#define CHORD_EXT_UI 1                               /* (tests: the row exists) */
/* ----------------------------------------------------------- LEDs --- */
/* The LED picture is built off-line and copied one byte per column: clearing
 * and relighting would let the 10 kHz scan catch the dark gap and flicker. */
static int harm_prog_open(void);                    /* PROGRESSION page: below */
static int harmony_chord_add(void);
static int harmony_chord_del(uint32_t i);
static void harm_prog_turn(uint32_t slot, int32_t steps);
static uint32_t harm_prog_oct(uint32_t pressed);
static void harm_learn_sync(void);
static void harm_learn_keys(uint32_t keys);
static uint8_t harm_learn_press, harm_learn_end;      /* rev as this SEL press began; SEL was let go in this pass */
static uint8_t led_pos[41];                        /* (col << 3) | row bit, 0xFF = none */

static void led_pos_init(void)
{
    uint32_t id, p, r;
    for (id = 0; id < 41u; id++) {
        led_pos[id] = 0xFF;
        for (p = 0; p < FM1_NCOL; p++)
            for (r = 1; r < 5u; r++)
                if (FM1_KEYMAP[r][p] == (int8_t)id)
                    led_pos[id] = (uint8_t)((p << 3) | r);
    }
}

static void led_put(uint8_t *nl, uint32_t id, int on)
{
    uint8_t q = led_pos[id];
    if (q != 0xFF && on)
        nl[q >> 3] |= (uint8_t)(1u << (q & 7u));
}

/* PLAY's second, green LED: not in the key matrix (no key there), found on the hardware at column 8, row PA9 (bit 1) */
#define LED_PLAY_GREEN ((8u << 3) | 1u)
static void led_clear(uint8_t *nl, uint32_t id)
{
    uint8_t q = led_pos[id];
    if (q != 0xFF)
        nl[q >> 3] &= (uint8_t)~(1u << (q & 7u));
}

static const uint8_t FAM_BTN[FAM_COUNT] = {B_HOME, B_ENV, B_LFO, B_FX, B_SCL, B_EDIT, B_GLO, B_SAVE,
                                           B_ARP, B_SEQ, B_HOME};   /* MIXER: HOME's (1.2); REC is transport */

static uint32_t cur_fam(void) { return ui.home ? FAM_HOME : cur_page()->fam; }

static int layer_set_open(void);                       /* (ui_layer.c) */
/* the OCT LEDs, bit 0 OCT- lit, bit 1 OCT+ lit, OCT_BREATH OCT+ breathing (can be pressed: dark .. ~60 %,
 * hal/fm1_input.h fm1_led_breath, #119). In the dialogs and on action pages OCT- (back) is lit and OCT+ breathes
 * while it would do something; the menu: on a value row OCT- and OCT+ both breathe while that way has a value to go to,
 * on CALIBRATION / ABOUT OCT+ breathing alone (opens), in ABOUT OCT- lit (back); elsewhere the octave shift */
#define OCT_BREATH 4u
#define OCT_BREATH_DN 8u                                /* OCT- breathing (the menu: the previous value) */
/* MOMENTARY (1.2, Discussions #72 / #73): LFO held, the knobs' changes are temporary. KNOB 1..4 on HOME and on the
 * sound and FX pages (a value of the selected track or a global sound / FX one, as edit_param sets it; MIXER's LEVEL
 * PAN REV MUTE too, #195; not on the action pages, the lists, STEP, AUTOMATION or SONG, where the knobs pick) change
 * their value as ever, and each value turned is put back as it was when LFO is let go: hold LFO, sweep the filter,
 * let go, it snaps back. OCT+ while
 * LFO is still held KEEPS them (the changes stay, nothing is put back; OCT+ breathes while something would go back;
 * LFO has no LED). LFO's tap (its page) is dropped once any knob turned with it; LFO alone still opens LFO. Temporary
 * turns are not recorded as automation (motion_capture) and take no undo; a sound or project load meanwhile (the
 * PRESETS knob, the editor, a song's section) puts that track's values (and the global ones) back first (mom_back: the
 * undo copy holds the sound as it was, the load's sound stays after). The menu, a dialog, NAME or a layer opening put
 * them back too. Up to MOM_N values at a time ("MOMENTARY FULL" past them: the turn does nothing). LFO held did
 * nothing (it is no layer; OCT- is the octave and a layer's UNDO, so not it), so no gesture changes: LFO + a knob
 * turned opened LFO's page on release before, and edited the page under it for good. The values: ui.c mom */
static int mom_down(void)                              /* LFO held where its turns are momentary */
{
    return ((fm1_in.buttons >> panel.btn[B_LFO]) & 1u) && !ui.menu && !ui.confirm && !name_on() && !ui.layer && !ui.uboot;
}
/* KNOB k turned s with LFO held: 1 = taken (a momentary value, or refused full), 0 = not a momentary value (the turn
 * goes as ever: the column picks, steps, acts) */
static int mom_turn(uint32_t k, int32_t s)
{
#if FELUCCA_PAIR_MORPH
    if (ui.home && ep.on) return 0;  /* HOME now controls pair state, never a hidden engine parameter. */
#endif
    const page_t *pg = cur_page();
    const param_desc_t *d;
    int16_t *vp = 0;
    uint32_t i, g;
    const track_t *t = ui.home ? home_trk(k) : TSEL;     /* (HOME LEVELS: KNOB k is track k's) */
    if (ui.home) {
#if FELUCCA_HOME_PERF
        hp_turn(k,s,1); return 1;
#endif
        d = home_param(k, &vp);
    } else if (pg->scope == SC_TRK && !lock_held()) {  /* MIXER (#195): the selected track's LEVEL PAN REV MUTE */
        static const uint8_t MIX_ID[4] = {P_LEVEL, P_PAN, P_REV, P_MUTE};   /* (tracks_edit's knobs) */
        vp = &TSEL->p[MIX_ID[k & 3u]];
        d = &TP[MIX_ID[k & 3u]];
    } else {
        if (act_cols() || lock_held() || !(pg->scope == SC_TRACK || pg->scope == SC_ENGINE || pg->scope == SC_GLOBAL) ||
            pg->graph == GR_EVENTS || pg->graph == GR_SONG || pg->graph == GR_BROWSE || pg->graph == GR_USER ||
            pg->graph == GR_PATS || (pg->graph == GR_SLICES && k < 2u) || (pg->graph == GR_MOD && k == 0u) ||
            (pg->graph == GR_CHORD && chord_ext_row))   /* (CHORD EXT's knobs are no CHRD / VOIC / LATCH) */
            return 0;
#if CARAVEL_FX_ARCH_V2 && CARAVEL_UX_SHARED_PAGES
        {
            unsigned id=255u;
            const param_desc_t *typed=fx_arch_ui_desc(pg,k,&id);
            if(typed){
#if FXA_SHM_PAGES
                if(fx_arch_ui_legacy_lock(id,fx_arch_legacy_hall)){
                    ui_message("AUTO DAMP: NORMAL TURN");return 1;
                }
#endif
                unsigned owner=fx_arch_ui_owner(id,song.sel);
                for(i=0;i<mom.n;i++)if(!mom.vp[i]&&mom.fx_id[i]==id&&mom.fx_track[i]==owner)break;
                if(i==mom.n){
                    if(i>=MOM_N){ui_message("MOMENTARY FULL");return 1;}
                    mom.vp[i]=0;mom.fx_id[i]=(uint8_t)id;mom.fx_track[i]=(uint8_t)owner;
                    mom.v[i]=(int16_t)fx_arch_get(id,owner);mom.n++;
                    if(!i)ui_message("MOMENTARY  [OCT+] KEEP");
                }
                fx_arch_ui_turn(id,owner,typed,accel(EN_K1+k,s,typed->fmt==F_ENUM?0:typed->max-typed->min));
                return 1;
            }
            if(fx_arch_ui_page(pg)&&!fx_arch_ui_raw_slot(pg,k))return 1;
        }
#endif
        if (fx_delay_suspended(pg, k)) return 1; /* inactive delay cannot be momentarily edited */
        d = page_desc(pg, k, &vp);
    }
#if CARAVEL_AFTERBURNER
    /* MOMENTARY addresses track/song globals only, not virtual AFTER fields. */
    if (!ui.home && str_eq(pg->title, "AFTER")) return 0;
#endif
    g = vp && vp >= song.g && vp < song.g + G_COUNT ? (uint32_t)(vp - song.g) : G_COUNT;
    if (!d || !vp || d->max == d->min ||
        !((vp >= t->p && vp < t->p + P_COUNT) || (g <= G_CDEPTH && g != G_CLOCK) || g == G_RTYPE))
        return 0;                                      /* (only the values a sound and the FX are: no CLK, no actions) */
    for (i = 0; i < mom.n && mom.vp[i] != vp; i++)
        ;
    if (i == mom.n) {                                  /* the first turn of this value: what it was */
        if (mom.n >= MOM_N) {
            ui_message("MOMENTARY FULL");
            return 1;
        }
        mom.vp[i] = vp;
        mom.v[i] = *vp;
        mom.n++;
        if (i == 0u)
            ui_message("MOMENTARY  [OCT+] KEEP");
    }
#if CARAVEL_UX_SHARED_PAGES && CARAVEL_UX_EVOLVE
    if(g>=G_COUNT){
        uint32_t owner=ui.home?(uint32_t)(t-trk):song.sel;
        if(owner<NTRK){
            uint32_t id=(uint32_t)(vp-trk[owner].p);
            if(id<P_COUNT){
                hp_rm_disengage(hp_track_ref(owner,id,ui.page));
#if CARAVEL_ELASTIC_P1
                hp_elastic_p1_manual(owner,id);
#endif
            }
        }
    }
#endif
    *vp = (int16_t)param_turn(d, *vp, accel(EN_K1 + k, s, d->fmt == F_ENUM ? 0 : d->max - d->min));
    return 1;
}

/* 1.5.6 (#84): MENU > SELECT MODW / VEL: SELECT plays. MODW: the selected track's mod wheel 0..127, as MIDI CC1 sets it (the
 * matrix's MODW source; sent as CC1 on the track's channel, where the keys' notes go); VEL: the panel keys'
 * velocity 1..127 (100 from power-on, as before; MIDI OUT and live recording take it). Performance state, not saved, as
 * a keyboard's wheel. The value shows in the header. GLO + SELECT is the tempo, as with PAGE */
static void sel_play(uint32_t m, int32_t s)
{
    char b[8];
    if (m == SEL_MODW) {
        track_t *t = TSEL;
        t->mw = (uint8_t)clamp((int32_t)t->mw + accel(EN_SELECT, s, 127), 0, 127);   /* (a byte: the ISR sees one or the
                                                                                  * other) */
        fm1_irq_off();                                 /* (the out ring is the audio ISR's: it must not run now) */
        midi_out_event(0x0Bu | (0xB0u | trk_midi_ch(song.sel)) << 8 | 1u << 16 | (uint32_t)t->mw << 24);
        fm1_irq_on();
        fmt_int(b, t->mw);
        ui_say("MODW ", b);
    } else {
        kb_vel = (uint8_t)clamp((int32_t)kb_vel + accel(EN_SELECT, s, 126), 1, 127);
        fmt_int(b, kb_vel);
        ui_say("VEL ", b);
    }
}

static uint32_t oct_leds(void)
{
    if (name_on() && !ui.confirm && !ui.menu)           /* NAME: OCT- cancels, OCT+ (breathing) writes */
        return 1u | OCT_BREATH;
    if (layer_set_open())                               /* a SET layer: OCT- puts back (UNDO), OCT+ nothing */
        return 1u;
#if CARAVEL_PROFILE_MENU
    if(ui.menu==4u&&!ui.confirm){
        if(pl_menu_row==PL_MENU_PROFILE)
            return (pl_draft.profile?OCT_BREATH_DN:0u)|
                   (pl_draft.profile+1u<PL_PROFILE_COUNT?OCT_BREATH:0u);
        if(pl_menu_row<PL_MENU_APPLY)
            return pl_member(&pl_draft,pl_menu_row-PL_MENU_FIRST)?OCT_BREATH_DN:OCT_BREATH;
        return pl_menu_row==PL_MENU_APPLY?(pl_equal(&pl_draft,&pl_committed)?0u:OCT_BREATH):1u|OCT_BREATH;
    }
#endif
    if (ui.menu && !ui.confirm)
        return ui.menu >= 2u ? 1u :                    /* (INFO, ABOUT: OCT- back, lit) */
               ui.menu_sel == MI_LCLEAR ? (ml_count() ? OCT_BREATH : 0u) :   /* LEARN CLEAR: while CCs are learned */
               ui.menu_sel >= MI_VALUES ? OCT_BREATH :  /* CALIBRATION / INFO / ABOUT: OCT+ opens */
               (menu_step(ui.menu_sel, -1) != menu_get(ui.menu_sel) ? OCT_BREATH_DN : 0u) |   /* a value: each */
               (menu_step(ui.menu_sel, 1) != menu_get(ui.menu_sel) ? OCT_BREATH : 0u);         /* way it can go */
    if (harmony_del && harm_prog_open())
        return 1u | OCT_BREATH;
    if (ui.confirm || act_cols())
        return 1u | (ui.confirm || act_ready() ? OCT_BREATH : 0u);
    if (mom.n && mom_down())                            /* MOMENTARY: OCT+ keeps the changes */
        return (KB_OCTAVE(song.sel) < 0 ? 1u : 0u) | OCT_BREATH;
    return (KB_OCTAVE(song.sel) < 0 ? 1u : 0u) | (KB_OCTAVE(song.sel) > 0 ? 2u : 0u);
}

/* the key LEDs on the grid, bit k = key k: the white keys show where the selected lane hits on the page
 * shown (its accents while ACC is held), the step playing inverted (a light walks over them); the black keys
 * the lane selected, ACC while held, the page keys while there is more than one page */
static uint32_t grid_leds(void)
{
    const track_t *t = TSEL;
    uint32_t k, m = 0, len = (uint32_t)t->p[P_SLEN], b = detail_on() ? 0xFFu : 1u << ui.lane;   /* (DETAIL: any hit) */
    uint32_t acc = !detail_on() && black_held(GK_ACC);
    uint32_t ph = song.playing && t->seq_idx < len && t->seq_idx / 16u == ui.bank ? t->seq_idx % 16u : 0xFFu;
    for (k = 0; k < 27u; k++) {
        uint32_t p = key_place(k), on;
        if (!key_black(k)) {
            uint32_t i = ui.bank * 16u + p;
            on = i < len && ((acc ? step_accents(&seq_steps(t)[i]) : step_lanes(&seq_steps(t)[i])) & b) != 0u;
            on ^= (uint32_t)(p == ph);
        } else {
            on = p < NLANE ? p == ui.lane : p == GK_ACC ? acc : len > 16u;
        }
        m |= on << k;
    }
    return m;
}

/* the DRUM grid's beats, bit k = key k (ui_leds: a steady brighter glow than the other steps', hal/fm1_input.h
 * fm1_led_mid): the first step of each group of four on the page shown, steps 1 5 9 13 of 16 ("5111 5111 5111 5111"),
 * within LEN, where grid_leds shows no hit (the lane's, its accents while ACC is held) and not the playhead. Always
 * groups of four from the pattern's first step, whatever LEN or DIV (a 3/4 or a DIV 1/8 pattern too): the steps are
 * counted, not the time */
static uint32_t grid_beats(void)
{
    const track_t *t = TSEL;
    uint32_t k, m = 0, len = (uint32_t)t->p[P_SLEN], b = detail_on() ? 0xFFu : 1u << ui.lane;
    uint32_t acc = !detail_on() && black_held(GK_ACC);
    uint32_t ph = song.playing && t->seq_idx < len && t->seq_idx / 16u == ui.bank ? t->seq_idx % 16u : 0xFFu;
    for (k = 0; k < 27u; k++) {
        uint32_t p = key_place(k), i = ui.bank * 16u + p;
        if (key_black(k) || p % 4u || i >= len || p == ph)
            continue;
        m |= (uint32_t)(((acc ? step_accents(&seq_steps(t)[i]) : step_lanes(&seq_steps(t)[i])) & b) == 0u) << k;
    }
    return m;
}

/* the DRUM grid's keys that do something, bit k = key k (they glow with the idle LEDs, ui_leds): the page's steps
 * within LEN, the lane keys, ACC, the page keys while there is more than one page */
static uint32_t grid_glow(void)
{
    uint32_t k, m = 0, len = (uint32_t)TSEL->p[P_SLEN];
    for (k = 0; k < 27u; k++) {
        uint32_t p = key_place(k);
        m |= (uint32_t)(!key_black(k) ? ui.bank * 16u + p < len : p < NLANE || p == GK_ACC || len > 16u) << k;
    }
    return m;
}

/* an ARP playing on any part flashes the ARP button on the beat, the bar's first beat longer: 1 lit, 0 dark,
 * 2 no ARP playing */
static uint32_t arp_led(void)
{
    uint32_t k, on = 0, b = beat_samples();
    for (k = 0; k < NPART; k++)
        on |= trk[k].p[P_AMODE] && trk[k].nheld;
    return !on ? 2u : beat_pos < (beat_n ? b / 6u : b / 2u);
}

/* Discussion #81: the keys of the notes MIDI IN (USB and TRS, routed by ROUT) holds on track t, bit k = key k: as
 * play_leds, where the keys play that note at the octave now, the lowest key that gives it; a note no key plays is
 * not shown. Read from midi_control.c's own state (midi_note_held: the notes each channel holds for the track, the
 * pedal's too, and the tones of MIDI chords): no state here; nothing to do while MIDI holds none of the track's */
static uint32_t midi_leds(const track_t *t)
{
    uint32_t k, note, m = 0, seen[4] = {0, 0, 0, 0};
    if (!midi_owners[trk_index(t)])
        return 0;
    for (k = 0; k < 27u; k++) {
        note = kb_map(t, k);
        if (note > 127u || ((seen[note >> 5] >> (note & 31u)) & 1u))
            continue;                                   /* (silent, or a lower key gives it) */
        seen[note >> 5] |= 1u << (note & 31u);
        m |= (uint32_t)midi_note_held(t, note) << k;
    }
    return m;
}

/* LATCH (seq.c): the keys of the notes the selected track keeps sounding after their keys were let go, bit k = key k, the
 * lowest key that gives a note as in midi_leds. Without ARP the notes in lat_stay; with ARP the arp's held list (t->held,
 * which LATCH keeps). The keys still down are lit as ever (fm1_in.notes). Nothing to do with LATCH OFF */
static uint32_t latch_leds(const track_t *t)
{
    uint32_t k, i, note, m = 0, seen[4] = {0, 0, 0, 0}, idx = trk_index(t);
    if (latch_mode(t) == LT_OFF)
        return 0;
    for (k = 0; k < 27u; k++) {
        note = kb_map(t, k);
        if (note > 127u || ((seen[note >> 5] >> (note & 31u)) & 1u))
            continue;                                   /* (silent, or a lower key gives it) */
        seen[note >> 5] |= 1u << (note & 31u);
        if (lat_get(lat_stay[idx], note)) {
            m |= 1u << k;
        } else if (t->p[P_AMODE]) {
            for (i = 0; i < t->nheld; i++)
                if (t->held[i] == note) {
                    m |= 1u << k;
                    break;
                }
        }
    }
    return m;
}

/* the keys of the notes the selected track's sequencer and ARP sound now (#38), bit k = key k: where the keys
 * play that note (kb_map: the octave, TRN, QNT, an engine's own map), the lowest key that gives it (QNT SNAP
 * rounds the keys above down onto it); a note no key plays is not shown. A snapshot of the ISR's seq_notes /
 * arp_note (arp_ch): no state of its own, nothing to do while nothing sounds */
static uint32_t play_leds(void)
{
    const track_t *t = TSEL;
    uint8_t s[4 + NLANE + 4];
    uint32_t n = t->seq_n < 4u + NLANE ? t->seq_n : 4u + NLANE, i, k, note, used = 0, m = 0, hit;
    for (i = 0; i < n; i++)
        s[i] = t->seq_notes[i];
    if (t->arp_gate & 1u)
        s[n++] = t->arp_note;
    for (i = 0; i < 3u; i++)                            /* (the ARP's CHORD) */
        if (t->arp_gate & (2u << i))
            s[n++] = t->arp_ch[i];
    for (k = 0; n && k < 27u; k++) {
        note = kb_map(t, k);
        for (i = 0, hit = 0; i < n; i++)
            if (s[i] == note && !((used >> i) & 1u)) {
                used |= 1u << i;
                hit = 1;
            }
        m |= hit << k;
    }
    return m | midi_leds(t) | latch_leds(t);
}

/* Discussion #89: on SEQ > STEP (the piano roll; the DRUM grid has its own map) while stopped, the keys of the
 * notes stored in the cursor step, bit k = key k: as play_leds, where the keys play that note now (kb_map: the
 * octave, TRN, QNT), the lowest key that gives it; a note no key plays is not shown, nor a REST step's. Playing,
 * the keys show what plays (play_leds) instead. Read from the step: no state of its own */
static uint32_t step_leds(void)
{
    const track_t *t = TSEL;
    const step_t *st;
    uint32_t i, k, note, used = 0, m = 0;
    if (ui.home || ui.menu || ui.confirm || !song.seq_mode || cur_page()->graph != GR_ROLL || song.playing ||
        0 || ui.cursor >= NSTEP)
        return 0;
    st = &t->step[ui.cursor];
    if (!st->n || st->time == ST_REST)
        return 0;
    for (k = 0; k < 27u; k++) {
        note = kb_map(t, k);
        for (i = 0; i < st->n && i < 4u; i++)
            if (st->note[i] == note && !((used >> i) & 1u)) {
                used |= 1u << i;
                m |= 1u << k;
            }
    }
    return m;
}

/* 1: the keys show a map of their own (NAME, a layer's map: SCL's scale, FX; the DRUM grid, SLICES), lit or
 * dark; 0: the keys held and the notes playing, over the idle glow */
static int keys_own(void)
{
    return (name_on() && !ui.menu) || ui.layer || grid_on()
        ;
}

/* Discussion #127 (1.2): MENU > SCALE LEDS ON, the keys of the selected track's scale (ROOT, SCALE), bit k = key k, as
 * the keys play now: the note a key gives with TRN (QNT SNAP / SEQ: the key's own note; the others round down onto
 * the scale); QNT WHITE every white key (they walk the scale; the black ones are silent). *root: the keys of the
 * scale's root. None where the engine maps the keys itself (DRUM's GM map, the slices): 0 there, and OFF */
static uint32_t scale_leds(uint32_t *root)
{
    const track_t *t = TSEL;
    const engine_t *e = ENGINES[eng_idx(t->eng_req)];
    uint32_t k, m = 0, r = 0, mask = scale_mask(t), note;
    int32_t pc, key = t->p[P_ROOT];
    const int shared = harmony_on && !harm_has_key(t);  /* the HARMONY key is in force, not the track's */
    *root = 0;
    if (!(ui_rec_prefs & (PREF_SCALE_LEDS >> 8)))
        return 0;
    if (shared) {                                       /* .. of the chord now: its own scale, else the main key */
        uint32_t slot = harmony_chord_at(harmony_bar), own = hscale_get(slot), abs = harmony_slot_abs(slot), i;
        key = (int32_t)(own && own < sizeof SCALE_MASK / sizeof SCALE_MASK[0] ? hroot_get(slot) : harmony_key_root_eff());
        for (i = 0, mask = 0; i < 12u; i++)
            mask |= ((abs >> (((uint32_t)key + i) % 12u)) & 1u) << i;
    }
    for (k = 0; k < 27u; k++) {
        if (e->keys && e->keys(t, k) >= 0)
            continue;
        pc = 53 + (int32_t)k + t->p[P_TRANS];
        if (t->p[P_QUANT] == QN_WHITE) {
            if ((note = kb_map(t, k)) > 127u)
                continue;                               /* (a black key: silent) */
            if (!shared)
                pc = (int32_t)note - t->p[P_TRANS];     /* (WHITE walks the scale before TRN) */
        }
        pc = ((pc - key) % 12 + 12) % 12;
        m |= ((mask >> pc) & 1u) << k;
        r |= (uint32_t)(pc == 0) << k;
    }
    *root = r & m;
    return m;
}

static uint32_t song_leds(void);
/* MENU > ANIM IDLE (1.2, Discussion #135): after IDLE_LEDS_MS without panel input (ui.c scrn.idle: a button or key
 * pressed or held, a knob turned; what SCREEN OFF counts) the LEDs play the idle animation (hal/fm1_led_anim.h
 * fm1_idle_level: a soft light drifting over the keys and back, the buttons breathing with it; the scan draws it,
 * hal/fm1_input.h fm1_led_idle_start). Only with nothing going on: stopped (no count-in, no song, nothing armed or
 * waiting to start), no layer (held or locked), menu, dialog, NAME or UPDATE countdown, no key held or lit by the
 * selected track (MIDI IN notes), not with ANIM OFF. Any input ends it at once and is not swallowed (as SCREEN OFF's
 * wake would be): a key or a button down ends it in the scan before its next frame (the press acts as ever), a knob
 * here (the turn acts as ever); so does the transport starting (MIDI Start, the editor) or anything above. 1 = it has
 * the LEDs (ui_leds writes none). A dialog or the count-in count as input, as for SCREEN OFF (ui.c scr_frame) */
#define IDLE_LEDS_MS 60000u
static int idle_leds(void)
{
    int due = (ui_idle & 1u) && !(ui_prefs & PREF_ANIM_OFF) && !song.playing && !seq_counting() && !0 &&
              !song.rec && !transport_req && !ui.layer && !ui.lock && !ui.menu && !ui.confirm && !ui.uboot && !name_on() &&
              !(fm1_in.notes | fm1_in.buttons) && !panel_moved && !play_leds() && fm1_ms - scrn.idle >= IDLE_LEDS_MS;
    if (!due) {
        if (fm1_led_idle_on())
            fm1_led_anim_stop();
        return 0;
    }
    if (!fm1_led_anim_on())                            /* (not over the power-on sweep) */
        fm1_led_idle_start(settings_leds == LEDS_DIM || settings_leds == LEDS_DIM_LO);
    return fm1_led_idle_on();
}
/* the key LEDs, bit k = key k: NAME's keys, the layer's map, the DRUM grid, else the keys held and the notes
 * the selected track's sequencer, ARP and MIDI IN play, on STEP while stopped the cursor step's notes (#89; and
 * on SLICES the keys of the selected slice; on SONG the key of the cell's slot, 1.2) */
static uint32_t key_leds(uint32_t *br)                 /* (*br: a layer's keys that breathe, layer_leds) */
{
    uint32_t c;
    if (br)
        *br = 0;
    c = name_on() && !ui.menu ? name_leds() : ui.layer ? layer_leds(br) : grid_on() ? grid_leds() :
                 (fm1_in.notes & ~kb_layer) | play_leds() | step_leds() | (song_keys_on() ? song_leds() : 0u);
#if CARAVEL_UX_EVOLVE
    if (UXL_PLAY && uxl_lfo_down())                              /* LFO held: the four verb keys light (the EVOLVE verbs) */
        c |= uxl_vk_mask();
#if UXL_LOOP_PAGE
    if (uxl.loop_card)                                           /* SEQ held: its three action keys light */
        c |= 1u << action_keys[0] | 1u << action_keys[1] | 1u << action_keys[3];
#endif
#if CARAVEL_STASIS2
    if (uxl_sts_keys())                                          /* PLAY SENDS, FX held: the STASIS keys light */
        c |= 1u << UXL_SK_KEY[0] | 1u << UXL_SK_KEY[1] | 1u << UXL_SK_KEY[2];
#endif
#endif
#if CARAVEL_ACTION_BANKS
    /* The five reserved physical keys breathe, including BANK. */
    if(action_capture_mask && br)*br |= ACT_KEY_MASK;
#endif
    return c;
}

/* The LEDs: lit = active (the page's family, PLAY / REC running, the keys held or playing, a map's keys), the ARP
 * beat flashes, the ones that can be pressed breathe (#119: the open layer's button, OCT+ when it would act, a
 * layer's keys; dark .. ~60 % of lit and back, hal/fm1_input.h fm1_led_breath, in every mode: never a hard blink in
 * a dark room; DIM LO up to ~30 %, DIM HI OFF INV ~60 %; with LEDS OFF it is the only glow; INV leaves it as it is,
 * between the dark active ones and the lit idle ones), every other button and key glows dim (#35: the
 * buttons of the black FM-1 can be found in the dark; hal/fm1_input.h fm1_led_dim, a short pulse each frame).
 * MENU > LEDS: DIM HI (default) that glow, DIM LO a darker one (fm1_led_dim_level), OFF no glow (as 1.0); INV
 * turns it around, as the stock firmware: the idle ones fully lit, the active ones dark, no glow (the ARP beat:
 * lit / dark). The keys' own maps (keys_own) stay lit or dark in every mode: their dark keys read as dark; only the
 * DRUM grid's keys that do something (grid_glow) glow under it, so STEP on a DRUM track is never a dark
 * keyboard (the steps of an empty pattern); on it the first step of each four (grid_beats: 1 5 9 13 of a page, where
 * no hit shows) glows steadier and brighter, so a bar's beats can be counted: DIM HI / DIM LO the mid level
 * (hal/fm1_input.h fm1_led_mid: lit 1 frame in 8, DIM LO in 12, over the glow), OFF and INV the glow alone (no
 * other key glows there). 1.2, MENU > SCALE LEDS ON (scale_leds; not over a map of the keys' own, nor on a DRUM or
 * SLICE track): the keys of the selected track's scale glow and the others are dark, the root's at the mid level, in
 * DIM HI, DIM LO and OFF alike (asked for: OFF only takes the other glow away); INV turns it around as it does the
 * rest: the root's keys lit, the scale's at the mid level, the others glowing; the keys held and playing as ever
 * (lit, INV dark). Each picture is built off-line and copied one byte per column, the
 * glow first: an LED going from lit to dim never has a dark frame */
static void ui_leds(void)
{
    uint8_t nl[FM1_NCOL] = {0}, nd[FM1_NCOL] = {0}, own[FM1_NCOL] = {0}, og[FM1_NCOL] = {0}, nb[FM1_NCOL] = {0};
    uint8_t nm[FM1_NCOL] = {0}, sg[FM1_NCOL] = {0}, sm[FM1_NCOL] = {0}, iv[FM1_NCOL] = {0};
    uint32_t k, c, g, br, beat, sc, sr = 0;
    uint32_t fam = cur_fam(), mode = settings_leds, inv = leds_inv();   /* (1.5.6: INV LO 1, INV HI 2) */
    int keys_map = keys_own();
    static uint8_t ready;
    if (idle_leds() || fm1_led_anim_on())              /* the idle animation, the power-on sweep have them (main.c */
        return;                                         /* boot_leds) */
    if (!ready) {
        led_pos_init();
        ready = 1;
    }
    if (!UXL_PLAY && (!ui.layer || FAM_BTN[fam] != layer_btn()))
        led_put(nl, panel.btn[FAM_BTN[fam]], 1);
#if CARAVEL_UX_LAYERS
    if (UXL_PLAY) {                                    /* PLAY: the area's button lit, HOME (the way back) breathes */
        led_put(nl, panel.btn[UXL_LOOP_PAGE && uxl.loop ? B_SEQ : uxl_area_btn()], 1);
        led_put(nb, panel.btn[B_HOME], 1);
    }
#endif
    if ((k = arp_led()) != 2u && (!ui.layer || layer_btn() != B_ARP))
        led_put(nl, panel.btn[B_ARP], FAM_BTN[fam] == B_ARP ? !k : (int)k);   /* (on ARP's page: dark flashes) */
    if (!ui.layer && (perf_latched || perf_k[1] || perf_k[2] || perf_k[3]))
        led_put(nl, panel.btn[B_FX], 1);                /* FX LATCH: lit while an effect or a macro is on */
    if (ui.layer)                                       /* the layer's button breathes while its map is up */
        led_put(nb, panel.btn[layer_btn()], 1);
    led_put(nl, panel.btn[B_REC], song.rec != 0u && ui.layer != LAYER_REC);   /* (its layer: it breathes) */
    k = oct_leds();
    led_put(nl, panel.btn[B_OCTDN], (int)(k & 1u));
    led_put(nl, panel.btn[B_OCTUP], (int)((k >> 1) & 1u));
    led_put(nb, panel.btn[B_OCTUP], (int)(k & OCT_BREATH));
    led_put(nb, panel.btn[B_OCTDN], (k & OCT_BREATH_DN) != 0u);
    c = key_leds(&br);
    g = !keys_map ? 0u : grid_on() && !ui.layer && !name_on() ? grid_glow() : 0u;   /* (key_leds: the grid's map) */
    beat = g ? grid_beats() & ~c : 0u;                  /* (the grid's empty beat starts: brighter than the glow) */
    sc = keys_map ? 0u : scale_leds(&sr);               /* SCALE LEDS: the scale's keys glow, the root's brighter */
    for (k = 0; k < 27u; k++) {
        uint32_t in = (sc >> k) & 1u, rt = (sr >> k) & 1u, idle = !((c >> k) & 1u);
        led_put(nm, 14u + k, (int)((beat >> k) & 1u));
        led_put(keys_map ? own : nl, 14u + k, (int)((c >> k) & 1u));
        led_put(keys_map ? og : nd, 14u + k, keys_map ? (int)((g >> k) & 1u) : !sc || (mode == LEDS_INV && rt));
        led_put(nb, 14u + k, (int)((br >> k) & 1u));
        if (!sc)
            continue;
        led_put(sg, 14u + k, mode == LEDS_INV ? !in && idle : (int)in);   /* (INV: the active ones dark) */
        led_put(sm, 14u + k, mode == LEDS_INV ? in && !rt && idle : (int)rt);
    }
    for (k = 0; k < NB; k++)
        led_put(nd, panel.btn[k], 1);
    if (song.playing || seq_counting())                 /* playing: PLAY's green, its own LED dark in every mode */
        led_clear(nd, panel.btn[B_PLAY]);
    for (c = 0; c < FM1_NCOL; c++) {
        if (mode == LEDS_INV) {                         /* INV: the active ones dark, the rest lit (1.5.6, #212: */
            iv[c] = (uint8_t)(nd[c] & ~nl[c]);          /* INV LO / HI: at the steady mid level, below) */
            nl[c] = inv ? 0u : iv[c];
        }
        nd[c] = mode == LEDS_DIM || mode == LEDS_DIM_LO ? (uint8_t)(nd[c] | og[c]) : nm[c];   /* OFF, INV: no glow but */
        if (mode != LEDS_DIM && mode != LEDS_DIM_LO)    /* the grid's beats (the one level above dark there); DIM HI */
            nm[c] = inv ? iv[c] : 0u;                   /* / LO: the beats at the mid level over the glow; INV LO / HI:
                                                         * INV's lit ones there */
        nd[c] |= sg[c];                                 /* SCALE LEDS: in every mode (INV: inverted above) */
        nm[c] |= sm[c];
        nm[c] &= (uint8_t)~(nb[c] | own[c]);
        nl[c] |= own[c];
        nl[c] &= (uint8_t)~nb[c];                       /* breathing: neither lit (INV's idle) nor the glow */
        nd[c] &= (uint8_t)~nb[c];
    }
    if (song.playing || (seq_counting() && cin_pos < click_beat_len() / 4u))   /* counting in: green on each beat */
        nl[LED_PLAY_GREEN >> 3] |= (uint8_t)(1u << (LED_PLAY_GREEN & 7u));
    fm1_led_dim_level(mode == LEDS_DIM_LO || inv == 1u);   /* (INV LO: the darker mid level, ~8 %; HI ~12.5 %) */
    for (c = 0; c < FM1_NCOL; c++) {
        fm1_led_dim[c] = nd[c];
        fm1_led_breath[c] = nb[c];
        fm1_led_mid[c] = nm[c];
    }
    for (c = 0; c < FM1_NCOL; c++)
        fm1_led[c] = nl[c];
}

/* ---------------------------------------------------------- input --- */
/* Predictable hardware response (#23): each decoded detent is one value step; a fast turn keeps its full signed
 * detent count. MENU > KNOB ACCEL ON (#52, OFF by default) multiplies a fast turn of a wide value (range > 32, not a
 * list of names; the FX and GLO layers' knobs too, #126) by 2..4, by up to 8 over a range above 64. The main loop
 * reads the knobs many times a frame (main.c), so a read holds one detent as a rule: the speed is the time per
 * detent, ACC_RATE / ms -> 25 ms x2, 16 ms x3, 12 ms x4, 10 ms x5 .. 6 ms or less x8 (a flick: 12 detents in 120 ms
 * move a -100..100 FX macro ~50). Only the longer of this read's and the previous read's time counts, and only while
 * the turn goes on (both under ACC_GAP ms) in one direction: a slow turn, the first two detents of a turn, a single
 * quick detent (a bounce) and a reversal are one step per detent, and the sign is always the detents'.
 * ui.enc_t[role]: bits 0..23 the ms of its last read, bit 24 its direction (+1), 25..31 its ms per detent (127 slow) */
#define ACC_GAP 40u
#define ACC_RATE 50u
static int32_t accel(uint32_t role, int32_t s, int32_t range)
{
    uint32_t now = fm1_ms & 0xFFFFFFu, st = ui.enc_t[role], up = s > 0, pi = st >> 25, a, i, m = 1;
    if (!(ui_prefs & PREF_ACCEL) || range <= 32 || !s)
        return s;
    a = (uint32_t)(s < 0 ? -s : s);
    i = ((now - st) & 0xFFFFFFu) / a;                   /* ms per detent of this read */
    if (!st || ((st >> 24) & 1u) != up || i >= ACC_GAP)
        i = 127u;                                       /* a new turn, or reversed */
    else if (pi < ACC_GAP) {
        m = ACC_RATE / (i > pi ? i : pi ? pi : 1u);
        a = range > 64 ? 8u : 4u;                       /* (the cap) */
        m = m < 1u ? 1u : m > a ? a : m;
    }
    ui.enc_t[role] = now | up << 24 | (i ? i : 1u) << 25;
    return s * (int32_t)m;
}

/* MIXER page: KNOB 1 LEVEL, 2 PAN, 3 REV send, 4 MUTE of the selected track (right = ON, left = OFF: the
 * track itself is ALGORITHM's, on every page). Pattern length stays on SEQ. */
static void tracks_edit(uint32_t slot, int32_t steps)
{
#if FELUCCA_HOME_PERF
 hp_touch(slot);
#endif
    track_t *t = TSEL;
    int16_t *vp;
    const param_desc_t *d;
    switch (slot) {
    case 3:
        t->p[P_MUTE] = (int16_t)(steps > 0);
        ml_knob(t, P_MUTE);                             /* (MIDI LEARN: picked) */
        return;
    case 0:
        vp = &t->p[P_LEVEL];
        d = &TP[P_LEVEL];
        break;
    case 2:
        vp = &t->p[P_REV];
        d = &TP[P_REV];
        break;
    default:
        vp = &t->p[P_PAN];
        d = &TP[P_PAN];
        break;
    }
    *vp = (int16_t)clamp(*vp + accel(EN_K1 + slot, steps, d->max - d->min), d->min, d->max);
    motion_capture(t, (uint32_t)(vp - t->p), *vp);
    ml_knob(t, (uint32_t)(vp - t->p));
}

/* SEQ > STEP's piano roll (not the DRUM grid, whose white keys stay its steps): where step recording writes */
static int roll_on(void)
{
    return !ui.home && !ui.menu && !ui.confirm && song.seq_mode && cur_page()->graph == GR_ROLL && !drum_track(TSEL);
}

/* SONG: + ADD selected (song_row == count < CHAIN_ROWS): a section there, copying the one before it (the first: every
 * track on A, x1) */
/* SONG's keys (song.grid 3): a press of A3 B3 C4 D4 (seq.c song_key) sets the selected cell's slot A..D (on + ADD it
 * adds the section first: a copy of the one before, the first with every track on that slot) */
#define song_keys(notes) ((void)0)
/* the key LEDs of SONG: the key of the selected cell's slot (none for "-" and on + ADD) */
static uint32_t song_leds(void) { return 0; }

/* REC tap on every page: arm / disarm recording on the selected track without navigating; arming while stopped
 * starts the transport too (live recording), except on STEP's piano roll (1.2, Discussion #133): there it arms step
 * recording and the transport stays stopped: the keys write the cursor step (seq_entry), PLAY then records live.
 * Armed and playing, STEP's keys record live (at the play head) instead of writing the cursor step */
static int rec_tap(void)                                /* 1: the arming changed */
{
    uint8_t bit = (uint8_t)(1u << song.sel);
    uint32_t f;
    if (0) {
        ui_message("STOP TO RECORD");
        return 0;
    }
    if (!ui.home && cur_page()->graph == GR_SONG && !(song.rec & bit)) {
        ui_message("[SEQ] TO RECORD");
        return 0;
    }
    f = motion_guard();
    step_record_mask &= (uint8_t)~bit;
    song.rec ^= bit;
    TSEL->rh_n = TSEL->rskip_n = 0;
    ui.entry_open = 0;
    motion_unguard(f);
    ui.force = 1;                                     /* also refresh the status on MENU / ABOUT */
    if ((song.rec & bit) && !song.playing && !seq_counting() && roll_on()) {
        ui_message(ui_prefs2 & (PREF_CHORD_ADD >> 16) ? "KEYS ADD TO STEP" : "KEYS WRITE STEPS");   /* step recording:
                                                         * stopped, at the cursor (CHORD ENTRY ADD: adding) */
        return 1;
    }
    if ((song.rec & bit) && !song.playing && !seq_counting())
        transport_req = 1;
    if ((song.rec & bit) && grid_on())
        ui_message("LANE KEYS RECORD");               /* (the white keys stay the steps) */
    else if ((song.rec & bit) && !ui.home && cur_page()->graph == GR_ROLL)
        ui_message("KEYS RECORD LIVE");               /* (seq_entry pauses while armed and playing) */
    return 1;
}

/* live recording into the selected track now: the STEP page's key entry pauses meanwhile */
static int live_rec_sel(void)
{
    return (((song.rec & ~step_record_mask) >> song.sel) & 1u) && (song.playing || transport_req == 1u || seq_counting());
}

/* SEQ held + REC tapped on the piano roll: choose cursor entry independently
 * of transport. Changing mode with held input notes would split their recording. */
static void step_rec_toggle(void)
{
    uint32_t bit = 1u << song.sel, f;
    track_t *t = TSEL;
    if (!roll_on()) { ui_message("OPEN SEQ STEP"); return; }
    if (0) { ui_message("STOP SONG FIRST"); return; }
    if (fm1_in.notes || t->nheld) { ui_message("RELEASE KEYS"); return; }
    f = motion_guard();
    step_record_mask ^= (uint8_t)bit;
    song.rec |= (uint8_t)bit;
    t->rh_n = t->rskip_n = 0;
    ui.entry_open = 0;
    motion_unguard(f);
    ui.force = 1;
    ui_message(step_record_mask & bit ? "STEP REC" : "LIVE REC");
}

/* the OCT- / OCT+ dialog (ui_draw.c draws it); trk: the track or the slot it is about */
static void confirm_open(uint32_t kind, uint32_t trk)
{
    ui.confirm = (uint8_t)kind;
    ui.confirm_trk = (uint8_t)trk;
    ui.act = 0;
    ui.force = 1;
}

/* MENU > CONTROL > STEP PREVIEW ON (1.2, Discussion #169): on SEQ > STEP (the roll and the DRUM grid) with the transport
 * stopped, a move of the cursor by a knob (KNOB 1, PRESETS) or the grid's page keys sounds the step it lands on once,
 * on the selected track (seq.c seq_audition). Not while playing, counting in or in a song; step recording moving on
 * after its keys (seq_entry) does not; a grid key on a step neither (it edits the step, a lane key plays the lane).
 * OFF (the default): the cursor moves silently, as before */
static void cursor_move(int32_t c)
{
    cursor_set(c);
    follow_hold();                                      /* (1.6, #242: the roll stays where the cursor is) */
    if ((ui_prefs2 & (PREF_PREVIEW >> 16)) && !song.playing && !seq_counting() && transport_req != 1u && !0 &&
        !ui.home && song.seq_mode && cur_page()->graph == GR_ROLL)
        aud_req = (uint16_t)((uint32_t)ui.cursor << 8 | (song.sel + 1u));
}

/* the grid's page down (-1) / up (+1): the cursor to the same place on it (at most the last step) */
static void page_go(int32_t d)
{
    uint32_t len = (uint32_t)TSEL->p[P_SLEN], pages = (len + 15u) / 16u, b;
    if (pages < 2u)
        return;
    b = (ui.bank + pages + (uint32_t)d) % pages;
    cursor_move((int32_t)(b * 16u + ui.cursor % 16u < len ? b * 16u + ui.cursor % 16u : len - 1u));
}

/* the grid's knobs: 1 STEP (the cursor), 2 LANE, 3 HIT and 4 ACC of the lane at the cursor (right on, left off) */
static void grid_edit(uint32_t slot, int32_t steps)
{
    if (slot == 0u)
        cursor_move(ui.cursor + steps);
    else if (slot == 1u)
        ui.lane = (uint8_t)clamp((int32_t)ui.lane + (steps > 0 ? 1 : -1), 0, NLANE - 1);
    else if (slot == 2u)
        grid_hit(TSEL, ui.cursor, ui.lane, steps > 0);
    else
        grid_acc(TSEL, ui.cursor, ui.lane, steps > 0);
}

/* the keys on the grid (presses): a white key toggles the selected lane at its step of the page (its accent
 * while ACC is held) and puts the cursor there; a lane key selects the lane (seq.c plays it); the page keys */
static void grid_keys(uint32_t pressed)
{
    uint32_t k, len = (uint32_t)TSEL->p[P_SLEN];
    for (k = 0; k < 27u; k++) {
        uint32_t p = key_place(k);
        if (!((pressed >> k) & 1u))
            continue;
        if (!key_black(k)) {
            uint32_t i = ui.bank * 16u + p;
            if (0) { ui_message("STOP TO EDIT"); continue; }
            if (i >= len)
                continue;                               /* past LEN: no step there */
            if (detail_on()) {                          /* DETAIL (1.5.1): the key picks the step, no hit toggled */
                cursor_set((int32_t)i);
                continue;
            }
            {   /* a hit (an accent) there goes when the key is let go, unless it was held for a lock (lock_keys) */
                const step_t *st = &TSEL->step[i];
                uint64_t b = (uint64_t)1 << i;
                uint32_t acc = (uint32_t)black_held(GK_ACC);
                if (((acc ? step_accents(st) : step_lanes(st)) >> ui.lane) & 1u) {
                    ui.plk_rm |= b;
                    ui.plk_acc = acc ? ui.plk_acc | b : ui.plk_acc & ~b;
                    ui.plk_lane = ui.lane;
                    ui.plk_trk = song.sel;
                } else if (acc) {
                    grid_acc(TSEL, i, ui.lane, 1);
                } else {
                    grid_hit(TSEL, i, ui.lane, 1);
                }
            }
            cursor_set((int32_t)i);
        } else if (p < NLANE) {
            ui.lane = (uint8_t)p;
        } else if (p != GK_ACC) {
            page_go(p == GK_PGUP ? 1 : -1);
        }
    }
}

/* ------------------------------------------------- parameter locks --- */
/* 1.1 (Discussions #75, #53): on SEQ > STEP, hold a step and turn KNOB 1..4: the step gets a lock of the parameter
 * that knob edits on the sound page shown last (ui.plk_src: HOME's four, ENV, LFO, FX, EDIT 1 / 2, OP ENV, ..; the
 * cards show those four while a step is held, a locked value bright, the sound's own DIM). The step held: on the
 * DRUM grid its white keys (several at once: each gets the lock; a press on a hit takes it away only when let go,
 * and not at all when it was held for a lock), on the roll the step being entered (its note keys held). [EDIT]
 * tapped meanwhile clears the held steps' locks (EDIT alone opens the EDIT pages; the step is cleared by SEQ held + F5, ui_tools.c). Not while a
 * song plays (STOP TO EDIT). A lock is a motion record (motion.c): AUTOMATION's PLAY plays it, CLEAR clears it */
static uint64_t lock_held(void)
{
    const track_t *t = TSEL;
    uint32_t k, len = (uint32_t)t->p[P_SLEN], keys = fm1_in.notes & ~kb_layer;
    uint64_t m = 0;
    if (ui.home || ui.menu || ui.confirm || ui.layer || name_on() || !song.seq_mode || cur_page()->graph != GR_ROLL ||
        !keys || detail_on())                           /* (DETAIL: its knobs are the step's own fields, sd_turn) */
        return 0;
    if (!grid_on())                                     /* the roll: the step being entered */
        return ui.entry_open && !live_rec_sel() && ui.cursor < len ? (uint64_t)1 << ui.cursor : 0u;
    for (k = 0; k < 27u; k++)
        if (((keys >> k) & 1u) && !key_black(k) && ui.bank * 16u + key_place(k) < len)
            m |= (uint64_t)1 << (ui.bank * 16u + key_place(k));
    return m;
}

/* each pass, before the grid's keys: a hit pressed on goes once its key is let go (plk_rm, grid_keys) */
static void lock_keys(void)
{
    uint64_t gone = ui.plk_rm & ~lock_held();
    uint32_t i;
    for (i = 0; gone && i < NSTEP; i++)
        if ((gone >> i) & 1u) {
            if ((ui.plk_acc >> i) & 1u)
                grid_acc(&trk[ui.plk_trk % NTRK], i, ui.plk_lane, 0);
            else
                grid_hit(&trk[ui.plk_trk % NTRK], i, ui.plk_lane, 0);
        }
    ui.plk_rm &= ~gone;
}

/* KNOB k turned s with the steps `held` held: each gets (or changes) its lock of lock_id(k), from its lock or the
 * sound's own value */
static void lock_turn(uint32_t k, int32_t s, uint64_t held)
{
    track_t *t = TSEL;
    uint32_t id = lock_id(k), i;
#if FELUCCA_HOME_PERF
    if (!ui.plk_src) { hp_lock_turn(k,s,held); return; }
#endif

    const param_desc_t *d;
    if (0) {
        ui_message("STOP TO EDIT");
        return;
    }
    if (id == 0xFFu)
        return;                                         /* (an empty card: nothing to lock) */
    ui.plk_rm &= ~held;                                 /* (held for a lock: its hit stays) */
    d = track_desc(t, id);
    s = accel(EN_K1 + k, s, d->fmt == F_ENUM ? 0 : d->max - d->min);
    motion_undo_take(t, 0x100u | k);                    /* (1.1.5: SAVE held takes the locks back) */
    for (i = 0; i < NSTEP; i++) {
        int16_t v;
        if (!((held >> i) & 1u))
            continue;
        if (!motion_lock_get(t, i, id, &v))
            v = motion_base_value(t, id);
        if (motion_set_lock(t, i, id, (int16_t)param_turn(d, v, s)) == 2)
            break;                                      /* (full: ui_notices says so) */
    }
    motion_undo_done(t);
}

/* [EDIT] with the steps `held` held: their locks go */
static void lock_clear(uint64_t held)
{
    uint32_t i, n = 0;
    ui.plk_rm &= ~held;
    if (!(motion_lock_steps(song.sel) & held)) {
        ui_message("NO LOCKS");
        return;
    }
    motion_undo_take(TSEL, 0);                          /* (1.1.5: SAVE held brings them back) */
    for (i = 0; i < NSTEP; i++)
        if ((held >> i) & 1u)
            n += motion_clear_locks(TSEL, i);
    motion_undo_done(TSEL);
    ui_message(n ? "LOCKS CLEARED" : "NO LOCKS");
}

/* NUDGE (1.2, #162; core.h step_nudge): the steps `held` move by one sixteenth of a step (-8..+7) a detent: SEQ > STEP
 * with steps held (as for a lock: the grid's step keys, the roll's step being entered) and the PRESETS knob; let go,
 * PRESETS moves the cursor again (MENU > STEP PREVIEW: it sounds). SEQ > AUTOMATION's NUDGE rows (ui_events.c) are the
 * other way. They play with the track's QUANTIZE OFF (AUTOMATION's QUANTIZE row; ON, the default, plays every step on
 * its start: the message says so). One undo per turn (SAVE held), as AUTOMATION's */
static void nudge_turn(uint64_t held, int32_t steps)
{
    uint32_t i;
    int32_t v = 0;
    char b[16] = "NUDGE ";
    if (0) {
        ui_message("STOP TO EDIT");
        return;
    }
    ui.plk_rm &= ~held;                                 /* (a grid key held for it: its hit stays) */
    step_undo_take(TSEL, 0x800u);                       /* (a knob turned on: one) */
    for (i = 0; i < NSTEP; i++)
        if ((held >> i) & 1u) {
            v = clamp(step_nudge(&TSEL->step[i]) + (steps > 0 ? 1 : -1), -8, 7);
            step_set_nudge(&TSEL->step[i], v);
        }
    motion_undo_done(TSEL);
    if (TSEL->p[P_SQNT]) {
        ui_message("QUANTIZE IS ON");
        return;
    }
    ev_nudge_fmt(b + 6, v);
    ui_message(b);
}

/* SEQ > DETAIL (1.5.1, Discussion #199; ui.c detail_on): KNOB 1 CHANCE (0..100 %, 1.5.5: then the conditions 1:2 ..
 * 4:4, FILL, !FILL, ui_events.c ev_chance_turn), 2 RATCH (x1..x4), 3 NUDGE (-8..+7
 * sixteenths), 4 VEL (1..127) of the cursor step, the fields SEQ > AUTOMATION lists as rows (ui_events.c ev_sval,
 * ev_sput: one storage, nothing new stored; back at its default a field is no row there). On the DRUM grid the white
 * keys held pick several steps: each moves by the turn. A step that plays nothing takes none (sd_takes: NO NOTE).
 * One undo per knob gesture on a step (SAVE held): walking to the next step starts another */
static uint64_t sd_held(void)                           /* the grid's step keys held on DETAIL (bit = step), 0 none */
{
    uint32_t k, len = (uint32_t)TSEL->p[P_SLEN], keys = fm1_in.notes & ~kb_layer;
    uint64_t m = 0;
    if (!keys || !detail_on() || !grid_on() || ui.layer || name_on())
        return 0;
    for (k = 0; k < 27u; k++)
        if (((keys >> k) & 1u) && !key_black(k) && ui.bank * 16u + key_place(k) < len)
            m |= (uint64_t)1 << (ui.bank * 16u + key_place(k));
    return m;
}
static uint64_t sd_steps(void)
{
    uint64_t m = sd_held();
    return m ? m : (uint64_t)1 << ui.cursor;
}
static void sd_turn(uint32_t slot, int32_t steps)
{
    track_t *t = TSEL;
    uint32_t k = SD_KIND[slot & 3u], i, n = 0;
    uint64_t m = sd_steps();
    int32_t d = k == EVK_CHANCE ? accel(EN_K1 + slot, steps, 100) : k == EVK_VEL ? accel(EN_K1 + slot, steps, 126) : steps;
    for (i = 0; i < NSTEP; i++)
        n += ((m >> i) & 1u) && sd_takes(&t->step[i], k);
    if (!n) {
        ui_message("NO NOTE");
        return;
    }
    step_undo_take(t, 0x4000u | slot << 6 | ui.cursor);   /* (this knob on this step: one undo) */
    for (i = 0; i < NSTEP; i++) {
        int32_t v;
        if (!((m >> i) & 1u) || !sd_takes(&t->step[i], k))
            continue;
        v = ev_sval(&t->step[i], k);
        v = k == EVK_CHANCE ? ev_chance_turn(v, steps, d) : k == EVK_RATCH ? clamp(v + d, 1, 4) :
            k == EVK_VEL ? clamp(v + d, 1, 127) : clamp(v + d, -8, 7);
        ev_sput(&t->step[i], k, v);
    }
    motion_undo_done(t);
    if (k == EVK_NUDGE && t->p[P_SQNT])
        ui_message("QUANTIZE IS ON");                   /* (kept: it plays once QUANTIZE is OFF) */
    else if (k == EVK_VEL && (t->step[ui.cursor].flags & SF_ACCENT))
        ui_message("ACC PLAYS 127");                    /* (kept: it plays once the ACC goes) */
}
/* DETAIL's EDIT: the steps' four back to 100 % / x1 / 0 / 96 (their notes stay); one undo */
static void sd_reset(void)
{
    track_t *t = TSEL;
    uint64_t m = sd_steps();
    uint32_t i, k, n = 0;
    for (i = 0; i < NSTEP; i++)
        for (k = 0; k < 4u; k++)
            n += ((m >> i) & 1u) && ev_sval(&t->step[i], SD_KIND[k]) != ev_sdefv(SD_KIND[k]);
    if (!n) {
        ui_message("NOTHING TO RESET");
        return;
    }
    step_undo_take(t, 0);
    for (i = 0; i < NSTEP; i++)
        for (k = 0; (m >> i) & 1u && k < 4u; k++)
            ev_sput(&t->step[i], SD_KIND[k], ev_sdefv(SD_KIND[k]));
    motion_undo_done(t);
    ui_message("STEP RESET");
}

static void step_edit(uint32_t slot, int32_t steps)
{
    step_t *st = &TSEL->step[ui.cursor];
    uint32_t i;
    if (detail_on()) {                                    /* DETAIL (1.5.1): CHANCE RATCH NUDGE VEL */
        follow_hold();
        sd_turn(slot, steps);
        return;
    }
    if (drum_track(TSEL)) {
        grid_edit(slot, steps);
        return;
    }
    if (slot)
        follow_hold();                                    /* (1.6, #242: editing the cursor's step: it stays on the screen) */
    switch (slot) {
    case 0:                                               /* STEP: the cursor */
        cursor_move(ui.cursor + steps);
        break;
    case 1:                                               /* NOTE: transpose the step */
        if (!st->n) {
            st->note[0] = last_note;
            st->n = 1;
            st->time = ST_NOTE;
            break;
        }
        for (i = 0; i < st->n; i++)
            st->note[i] = (uint8_t)clamp(st->note[i] + steps, 1, 127);
        st->time = ST_NOTE;
        last_note = st->note[0];
        break;
    case 2:                                               /* TIME; a note's LEN (1.5: ui.c note_set_len) */
        if (step_on(st)) {
            uint32_t was = note_len(TSEL, ui.cursor), n;
            step_undo_take(TSEL, 0x2000u);                /* (a knob turned on: one undo, SAVE held) */
            n = note_set_len(TSEL, ui.cursor, (uint32_t)clamp((int32_t)was + steps, 1, NSTEP));
            motion_undo_done(TSEL);
            if (steps > 0 && n == was) {
                if (ui.cursor + n < (uint32_t)clamp(TSEL->p[P_SLEN], 1, NSTEP)) {   /* the step that stops it, by its number:
                                                          * every ARP note recorded is a note of its own (seq.c rec_note) */
                    char b[8] = "STEP ";
                    fmt_int(b + 5, (int32_t)(ui.cursor + n + 1u));
                    ui_say(b, " HAS A NOTE");
                } else
                    ui_message("END OF PATTERN");
            }
            break;
        }
        st->time = (uint8_t)clamp((int32_t)st->time + (steps > 0 ? 1 : -1), ST_NOTE, ST_REST);
        break;
    default: {                                            /* FLAG: - / ACC / SLD / A+S */
        uint32_t f = (st->flags & SF_ACCENT ? 1u : 0u) | (st->flags & SF_SLIDE ? 2u : 0u);
        f = (uint32_t)clamp((int32_t)f + (steps > 0 ? 1 : -1), 0, 3);
        st->flags = (uint8_t)((st->flags & ~(SF_ACCENT | SF_SLIDE)) | (f & 1u ? SF_ACCENT : 0u) | (f & 2u ? SF_SLIDE : 0u));
        break;
    }
    }
}

#if CARAVEL_STASIS2 && CARAVEL_STASIS_EXPAND && !FELUCCA_FM4
/* the turns of BUILD's STASIS pages (params.c stasis_build_desc: TEXTURE, REGION, TANK = the REVERB page under STASIS, SETUP); 1 when handled.
 * The rules of the source (hold, grain length, history lock) stay in stasis_exp_turn, as in PLAY */
static int stasis_build_turn(const page_t *pg, uint32_t slot, int32_t steps)
{
    uint32_t kind = stasis_build_kind(pg);
    int16_t *vp = 0;
    const param_desc_t *d;
    const char *msg = 0;
    if (!kind) return 0;
    slot &= 3u;
    d = stasis_build_desc(kind, slot, &vp);
    if (song.g[G_RTYPE] != 3u) { ui_message("SET TYPE STASIS"); return 1; }
    if (kind == SB_TEXTURE && slot == 0u) msg = stasis_exp_turn(0u, steps);
    else if (kind == SB_REGION && slot == 0u) msg = stasis_exp_turn(1u, steps);
    else if (kind == SB_REGION && slot == 2u) msg = stasis_exp_turn(3u, steps);
    else if (kind == SB_SETUP && slot == 2u) msg = stasis_exp_turn(2u, steps);
    else if (kind == SB_REGION && slot == 1u) st_expand.length = (int16_t)clamp((int32_t)st_expand.length + steps, 0, 127);
    else if (kind == SB_REGION && slot == 3u) msg = "HOLD FX: B4 C5 D5";             /* SOURCE is a status */
    else if (kind == SB_TANK && slot == 1u) st_hall_feed = (uint8_t)clamp((int32_t)st_hall_feed + accel(EN_K1 + slot, steps, 127), 0, 127);
    else if (kind == SB_TANK && slot == 3u) st_hall_ret = (uint8_t)clamp((int32_t)st_hall_ret + accel(EN_K1 + slot, steps, 127), 0, 127);
    else if (d && vp && d->max != d->min) {                                                /* a plain variable: the generic turn */
        int32_t v = param_turn(d, *vp, accel(EN_K1 + slot, steps, d->fmt == F_ENUM ? 0 : d->max - d->min));
        *vp = (int16_t)v;
        if (kind == SB_TANK && slot == 2u) {
            motion_capture(TSEL,P_DRY,*vp);
            ml_knob(TSEL,P_DRY);
        }
    }
    if (msg) ui_message(msg);
    ui.force = 1;
    return 1;
}
#endif
static void edit_param(uint32_t slot, int32_t steps)
{
#if CARAVEL_FX_ARCH_V2 && CARAVEL_UX_SHARED_PAGES
    {
        unsigned id=255u;
        const param_desc_t *typed=fx_arch_ui_desc(cur_page(),slot,&id);
        if(typed||(fx_arch_ui_page(cur_page())&&!fx_arch_ui_raw_slot(cur_page(),slot))){
#if FELUCCA_HOME_PERF
            hp_last_valid=0;
#endif
            if(typed)fx_arch_ui_turn(id,fx_arch_ui_owner(id,song.sel),typed,
                         accel(EN_K1+slot,steps,typed->fmt==F_ENUM?0:typed->max-typed->min));
            return;
        }
    }
#if FXA_SHM_PAGES
    if(fx_arch_ui_page(cur_page())==4u&&slot==2u&&!FX_MODE_NO_DRY){
#if FELUCCA_HOME_PERF
        hp_touch(slot);
#endif
        TSEL->p[P_DRY]=(int16_t)param_turn(&TP[P_DRY],TSEL->p[P_DRY],accel(EN_K1+slot,steps,127));
        motion_capture(TSEL,P_DRY,TSEL->p[P_DRY]);ml_knob(TSEL,P_DRY);
        ui.force=1;return;
    }
#endif
#endif
#if CARAVEL_STASIS2 && CARAVEL_STASIS_EXPAND && !FELUCCA_FM4
    if (stasis_build_kind(cur_page())) {
#if FELUCCA_HOME_PERF
        hp_touch(slot);
#endif
        if (stasis_build_turn(cur_page(), slot, steps)) return;
    }
#endif
    if (fx_delay_suspended(cur_page(), slot)) {
#if CARAVEL_FX_ARCH_V2
        ui_message(fx_mode_of(song.g[G_RTYPE])==FX_SHIMMER?"DELAY OFF: SHIMMER":"DELAY OFF: STASIS");
#else
        ui_message("DELAY OFF: STASIS");
#endif
        return; /* keep the preset's DELAY values for HALL */
    }
#if CARAVEL_STASIS_EXPAND
    if(cur_page()->graph==GR_STGRAIN){
#if CARAVEL_STASIS2
        if(str_eq(cur_page()->title,"REGION")) {
            if(song.g[G_RTYPE]!=3u){ui_message("SET TYPE STASIS");return;}
            if(slot==1u) {
                st_expand.length=(int16_t)clamp((int32_t)st_expand.length+steps,0,127);
            } else {
                const uint8_t src[4]={1u,0u,3u,2u};
                const char *msg=stasis_exp_turn(src[slot&3u],steps);
                if(msg)ui_message(msg);
            }
            ui.force=1;
            return;
        }
#endif
        const char *msg=stasis_exp_turn(slot,steps);if(msg)ui_message(msg);ui.force=1;return;
    }
#endif
#if CARAVEL_UX_EVOLVE
    if(cur_page()->graph==GR_EVOLVE) { uxl_evp_knob(slot,steps); return; }
#endif
#if FELUCCA_HOME_PERF
    if(cur_page()->graph==GR_MACRO || cur_page()->graph==GR_MACROMAP || cur_page()->graph==GR_HOMEEDIT) { hp_page_knob(slot,steps); return; }
    hp_touch(slot);
#endif
#if CARAVEL_STASIS2 && !FELUCCA_FM4
    if (cur_page()->graph == GR_FX && cur_page()->id[0] == P_DIST && wd_slot(slot) && steps)
        wd_convert(TSEL);                               /* the first turn of WET or MIX takes the track to BALANCE (core.h P_FXM) */
#endif

#if FELUCCA_PAIR_MORPH
    if (cur_page()->graph == GR_PAIR) {
#if FELUCCA_HOME_PERF
 if(slot>=2 && pair_member(TSEL)){hp_ref_t r={.kind=HP_PAIR,.track=song.sel,.id=slot,.engine=255};hp_set(r,param_turn(hp_desc(r),hp_get(r),steps),1);ml_knob(TSEL,HP_VFIRST+4+slot);return;}
#endif
 pair_ui_knob(slot, steps); return; }
#endif
    int16_t *vp;
    const page_t *pg = cur_page();
    const param_desc_t *d;
    int32_t v;
    if (lfo2_page(pg->graph)) { lfo2_knob(pg, slot, steps); return; }
    if (pg->graph == GR_EVENTS) {                         /* AUTOMATION (ui_events.c) */
        ev_knob(slot, steps);
        return;
    }
    if (pg->graph == GR_CHORD && chord_ext_row) {     /* CHORD EXT: K1 SOURCE, K2 EXT, K3 OCT; K4 NOTES is a display */
        int16_t *cp = slot < 3u ? chext_vp(slot) : 0;
        ext_info_t ei;
        if (!cp)
            return;
        ext_info(song.sel, &ei);
        if (slot && ei.state == EXT_ST_NA)            /* N/A (a kit follower): EXT and OCT have nothing to say; K1 still leaves it */
            return;
        if (slot == 1u)                               /* shown 7 / 7+9 / 7+9+13, stored 7+9 / 7 / 7+9+13 */
            v = (int32_t)chext_stored((uint32_t)clamp((int32_t)chext_disp((uint32_t)chext_p(1u)) + steps, 0, 2));
        else                                          /* (SOURCE stops before OFF: the page would vanish under the knob */
            v = clamp(chext_p(slot) + steps,          /* and the next detent edit another one. N/A: K1 still leaves it) */
                      slot == 0u && chext_p(0u) > 0 && ei.state != EXT_ST_NA ? 1 : chext_desc(slot)->min, chext_desc(slot)->max);
        *cp = (int16_t)v;
        ml_knob(TSEL, (uint32_t)(cp - TSEL->p));      /* (MIDI LEARN: picked) */
        ui.force = 1;
        return;
    }
#if CARAVEL_UX_LAYERS
    if (page_over && pg->graph == GR_SCALE && slot < 2u && sel_key_shared()) {
        /* the SCL layer on a track that plays from the HARMONY bus / EXT: ROOT and SCL are the HARMONY key (as PLAY's HARM area) */
        uxl_hm_key_turn(slot == 0u ? P_ROOT : P_SCALE, steps);
        ui.force = 1;
        return;
    }
#endif
    if (pg->graph == GR_SCALE) { /* conditional KEY screen: K1 KEY FROM (the SCL layer's K1 is ROOT, not KEY FROM) */
        if (slot == 0u && !page_over) {
            uint32_t cur = link_src[song.sel], n = 0, is_src = 0, x;
            for (x = 0; x < NTRK; x++)
                is_src |= link_src[x] == song.sel + 1u;
            do {
                cur = (cur + (steps > 0 ? 1u : 4u)) % 5u;
                n++;
                if (!cur || (!is_src && cur != song.sel + 1u && !link_src[cur - 1u]))
                    break;
            } while (n < 5u);
            link_src[song.sel] = (uint8_t)(cur <= NTRK ? cur : 0u);
            ui.force = 1;
            return;
        }
        if (link_src[song.sel]) { /* inherited ROOT/SCALE/QNT are read only */
            ui_message("KEY FROM TRACK");
            return;
        }
    }
#if UXL_BUILD_PAGE_SETS
    if (pg->graph == GR_LINK && link_chords_row && !link_setup_row) {   /* BUILD's CHORDS: PLAY's knobs */
        uxl_chords_turn(slot, steps);
        return;
    }
#endif
    if (pg->graph == GR_LINK) { /* HARM: one effective role per track */
        uint32_t role = harm_role(TSEL), bit = link_setup_row ? harm_retrig_bits(TSEL) : role == HROLE_FOLLOW;
        if (slot == 3u && bit) {     /* RETRIG off / on; the other bit is kept for the track's other modes */
            link_retrig[song.sel] = (uint8_t)(steps > 0 ? link_retrig[song.sel] | bit : link_retrig[song.sel] & ~bit);
            ui.force = 1;
            return;
        }
        if (link_setup_row)
            return;
        if (slot == 0u) {
            int32_t from = role == HROLE_CUSTOM ? 0 : (int32_t)role;
            uint32_t mode = (uint32_t)clamp(from + steps, HROLE_NOTES, HROLE_EXT);
            harm_choose_role(TSEL, mode);
            ui_message(mode == HROLE_NOTES ? "NOTES" : mode == HROLE_FOLLOW ? "FOLLOW" :
                       mode == HROLE_CHORD ? "CHORD" : "EXT");
            ui.force = 1;
        } else if (role == HROLE_CHORD) {
            if (slot == 1u) { /* K2: CHORD FROM KEY (left) / HARMONY (right) */
                if ((steps > 0) == (TSEL->p[P_CHRD] == CH_BUS)) {
                    return;
                } else if (TSEL->p[P_CHRD] == CH_BUS) {
                    uint32_t shape = harmony_local_shape[song.sel];
                    TSEL->p[P_CHRD] = (int16_t)(shape >= CH_DIA3 && shape <= CH_POW ? shape : CH_DIA3);
                    harmony_follow[song.sel] = 0;
                } else {
                    /* K2 does not discard the local chord, even on project save. */
                    harmony_local_shape[song.sel] = (uint8_t)clamp(TSEL->p[P_CHRD], CH_DIA3, CH_POW);
                    TSEL->p[P_CHRD] = CH_BUS;
                    harmony_follow[song.sel] = 1;
                }
                ui.force = 1;
            } else if (slot == 2u && TSEL->p[P_CHRD] != CH_BUS) {
                TSEL->p[P_CHRD] = (int16_t)clamp((int32_t)TSEL->p[P_CHRD] + steps, CH_DIA3, CH_POW);
                harmony_local_shape[song.sel] = (uint8_t)TSEL->p[P_CHRD];
                ui.force = 1;
            } else if (slot == 3u) {
                TSEL->p[P_VOIC] = (int16_t)clamp((int32_t)TSEL->p[P_VOIC] + steps, 0, 4);
                ui.force = 1;
            }
        } else if (role == HROLE_EXT) {
            if (slot == 1u) {
                int32_t src = clamp((int32_t)TSEL->p[P_CSRC] + steps, 1, 5);
                int32_t self = (int32_t)song.sel + 2;
                if (src == self) /* skip self; do not get stuck on its value */
                    src = clamp(src + (steps > 0 ? 1 : -1), 1, 5);
                if (src != self) TSEL->p[P_CSRC] = (int16_t)src;
                ui.force = 1;
            } else if (slot == 2u) {
                TSEL->p[P_CEXT] = (int16_t)chext_stored((uint32_t)clamp(
                    (int32_t)chext_disp((uint32_t)chext_p(1)) + steps, 0, 2));
                ui.force = 1;
            } else if (slot == 3u) {
                TSEL->p[P_COCT] = (int16_t)clamp((int32_t)TSEL->p[P_COCT] + steps, -2, 2);
                ui.force = 1;
            }
        }
        return;
    }
    if (pg->graph == GR_HARMONY) { /* global setup, chord roots or durations */
        if (harmony_edit_dur == 0u) {
            if (slot == 0u) {
                uint8_t on = steps > 0;
                if (on != harmony_on) {
                    harmony_perf_clear();
                    harmony_on = on;
                    harmony_base_bar = HARM_BAR();
                    harmony_bar = 0;
                    ui_message(on ? "HARMONY ON" : "HARMONY OFF");
                    ui.force = 1;
                }
            } else if (slot == 1u || slot == 2u) {
                uint32_t root = harmony_key_root_eff(), scale = harmony_key_scale_eff();
                if (slot == 1u) root = (uint32_t)((((int32_t)root + steps) % 12 + 12) % 12);
                else scale = (uint32_t)clamp((int32_t)scale + steps, 0,
                    (int32_t)(sizeof N_SCALE / sizeof N_SCALE[0]) - 1);
                harmony_key_root = (uint8_t)root;
                harmony_key_scale = (uint8_t)scale;
                harmony_key_mode = 1u; /* explicit edit decouples T1 */
                ui.force = 1;
            }
        } else {
            harm_prog_turn(slot, steps);
        }
        return;
    }
    if (0 && (pg->scope == SC_STEP || pg->graph == GR_STEPS ||
        0)) {
        ui_message("STOP TO EDIT"); return;
    }
    if (pg->scope == SC_STEP) {
        step_edit(slot, steps);
        return;
    }
    if (pg->scope == SC_TRK) {
        tracks_edit(slot, steps);
        return;
    }
    if (pg->graph == GR_BROWSE) {                         /* KNOB 1: one preset, KNOB 2: the next / previous engine */
        if (slot == 0u) {
            preset_step(steps);
        } else if (slot == 1u) {
            select_engine(eng_step(TSEL->eng_req, steps));
        } else if (slot == 2u) {
            preset_mark(steps > 0);
        } else if (slot == 3u) {                          /* LIST: ALL FAV BASS .. OTHER (ui.c list_mode), no wrap */
            uint32_t m = (uint32_t)clamp((int32_t)list_mode() + steps, 0, (int32_t)LIST_N - 1);
            if (m != list_mode()) {
                list_set(m);
                ui.force = 1;
                settings_later();                         /* (#197: not on every detent; ui.c) */
            }
        }
        return;
    }
    if (pg->graph == GR_SLOTS && slot == 1u) {
        if (steps > 0) { ui.proj_erase = ui.act == 2u; ui.act = 2; }
        else if (ui.act == 2u && ui.proj_erase) ui.proj_erase = 0;
        else if (ui.act == 2u) ui.act = 0;
        return;
    }
    if (pg->graph == GR_TOOLS && slot == 1u) {           /* TOOLS' KNOB 2 (1.5.5, #190): right INIT, on CLEAN INIT; */
        if (steps > 0) {                                  /* left back, then none */
            ui.tl_clean = ui.act == 2u;
            ui.act = 2;
        } else if (ui.act == 2u && ui.tl_clean) {
            ui.tl_clean = 0;
        } else if (ui.act == 2u) {
            ui.act = 0;
        }
        return;
    }
    if ((act_cols() >> slot) & 1u) {                      /* an action's knob picks it (right) or drops it (left); */
        ui.act = steps > 0 ? (uint8_t)(slot + 1u) : ui.act == slot + 1u ? 0u : ui.act;   /* OCT+ does it (act_do); PHRASES' */
        return;                                           /* LOAD too (guess test 2026-12-18: K2 LOAD did nothing) */
    }
    if (pg->graph == GR_USER) {                           /* KNOB 1 the slot */
        if (slot == 0u)
            ui.uslot = (uint8_t)clamp((int32_t)ui.uslot + steps, 0, UP_SLOTS - 1);
        return;
    }
    if (pg->graph == GR_PATS) {                          /* KNOB 1 the pattern */
        if (slot == 0u)
            ui.ppick = (uint8_t)clamp((int32_t)pat_pick() + steps, 0, (int32_t)pat_count() - 1);
        return;
    }

    if (pg->graph == GR_INS && slot == 2u && pg->id[0] == P_ITYPE) {   /* INSERT: KNOB 3 is FX HOLD, a device setting (ui.c load_kept) */
        menu_put(MI_FXHOLD, steps > 0 ? 1u : 0u);
#if CARAVEL_UX_SHARED_PAGES && CARAVEL_UX_EVOLVE
        /* FX HOLD is a real device control, not a page_desc() parameter. */
        ui.hot_col = (uint8_t)slot;
        ui.hot_t = 40u;
#endif
        settings_later();                                /* (saved when the page is left or after a pause) */
        return;
    }
    if (pg->graph == GR_MOD && slot == 0u) {             /* MOD: KNOB 1 the slot, 2..4 its SRC DST AMT */
        mod_ui_slot = (uint8_t)clamp((int32_t)mod_ui_slot + (steps > 0 ? 1 : -1), 0, 3);
        return;
    }
    d = page_desc(pg, slot, &vp);
    if (!d || !vp || d->max == d->min)
        return;
#if CARAVEL_UX_LAYERS && CARAVEL_UX_SHARED_PAGES
    if (!page_over && uxl_shared_for_page(pg, 0))
        v = uxl_shared_turn_value(d, *vp, slot, steps);
    else
#endif
    v = param_turn(d, *vp, accel(EN_K1 + slot, steps, d->fmt == F_ENUM ? 0 : d->max - d->min));
    if (!page_over && pg->graph == GR_CHORD && slot == 0u && !TSEL->p[P_CSRC] && *vp != CH_OFF && v < CH_DIA3)
        v = CH_DIA3;                                    /* CHORD SHAPE: OFF is HARM's choice (the page would vanish) */
    *vp = (int16_t)v;
    if (dual_page(pg))
        ui.force = 1;                               /* the two-group cards have no rolling digits: redraw them */
    if (pg->scope != SC_GLOBAL) {
        motion_capture(TSEL, (uint32_t)(vp - TSEL->p), *vp);
        ml_knob(TSEL, (uint32_t)(vp - TSEL->p));        /* (MIDI LEARN: picked) */
    }
}

/* OCT+ on an action page: the picked action. A load stays picked (browse and load again); the others
 * are dropped once done. Flash writes only while stopped; over the user's data: the dialog */
static void act_do(void)
{
    uint32_t c = act_col(), id, k = (uint32_t)song.g[G_SLOT] - 1u;
    if (!c--)
        return;
#if CARAVEL_UX_LAYERS
    if (play_project_save_only &&
        (cur_page()->graph != GR_SLOTS || c != 3u)) {
        ui_message("PROJECT SAVE ONLY");
        return; /* never invoke LOAD / INIT / ERASE from the PLAY shortcut */
    }
#endif
#if CARAVEL_REVERB_MINIMAL && !CARAVEL_STASIS2
    if (cur_page()->graph == GR_STLAYER) {
        uint32_t cancel = stasis_layer_can_cancel();
        fm1_irq_off();
        int ok = stasis_layer_command(cancel);
        fm1_irq_on();
        if (!ok) ui_message(st_layer.phase == STL_MERGE ? "STORING TEXTURE" : "CAPT HOLD FIRST");
        ui.force = 1;
        return;
    }
#endif
    if (cur_page()->graph == GR_SLOTS && c == 1u && !ui.proj_erase) {
        confirm_open(CF_INIT_PROJECT, 0);
        return;
    }
    if (cur_page()->graph == GR_EVENTS) {
        ev_oct();
        return;
    }
    if (cur_page()->graph == GR_TOOLS) {
        if (0) { ui_message("STOP TO EDIT"); return; }
        if (!act_ready()) {                               /* nothing there to clear or delete */
            ui_message(c == 2u ? "NOTHING TO DELETE" : "NOTHING TO CLEAR");
            return;
        }
        confirm_open(c == 0u ? CF_CLEAR_SEQ : c == 1u ? (ui.tl_clean ? CF_CLEAN_SOUND : CF_INIT_SOUND) :
                     c == 2u ? CF_DEL_ROW : CF_CLEAR_SONG, c == 2u ? ui.song_row : song.sel);
        return;
    }
    if (cur_page()->graph == GR_SONG) {
        if (song.playing || 0 || seq_counting()) transport_req = 2;
        else ((void)0);
        return;
    }
    if (cur_page()->graph == GR_PATS) {
        if (0) { ui_message("STOP TO EDIT"); return; }
        if (pat_needs_confirm(TSEL))                      /* the user's steps: the dialog */
            confirm_open(CF_LOAD_PAT, song.sel);
        else                                              /* empty, or a pattern loaded and untouched */
            pat_load_ui(TSEL, pat_pick());
        return;
    }
    if (cur_page()->graph == GR_USER) {                   /* 1 LOAD, 2 ERASE, 3 SAVE (the NAME screen first) */
        if (c > 1u)
            ui.act = 0;
        if (c == 2u && up_used(ui.uslot) && !transport_busy())
            confirm_open(CF_ERASE_USER, ui.uslot);        /* ERASE: the dialog first */
        else if (c != 3u)
            up_ui(c - 1u, ui.uslot);
        else if (transport_busy())
            ui_message("STOP TO SAVE");
        else if (up_used(ui.uslot))
            confirm_open(CF_OVR_USER, ui.uslot);
        else
            name_open(NK_USER_SAVE, ui.uslot);
        return;
    }
    if (cur_page()->graph == GR_SLOTS && c == 1u) {     /* PROJECT ERASE (1.5.5, #199): the dialog first */
        ui.act = 0;
        if (transport_busy())
            ui_message("STOP TO ERASE");
        else if (!project_used(k))
            ui_message("EMPTY SLOT");
        else
            confirm_open(CF_ERASE_PROJ, k);
        return;
    }
    id = cur_page()->id[c & 3u];
    if (id != G_LOAD)
        ui.act = 0;
    switch (id) {
    case G_LOAD:
        if (song.playing) {
            uint32_t rc = project_pattern_queue(k);
            char msg[] = "QUEUED A";
            msg[7] = (char)('A' + k);
            ui_message(rc == 1u ? "EMPTY SLOT" : rc == 2u ? "STOP SONG FIRST" :
                       rc == 3u ? "ENGINE MISMATCH" : rc == 4u ? "STOPPED" : rc == 5u ? "STOP TO TEST LOAD" : msg);
        } else
            project_load(k);
        break;
    case G_SAVE:                                          /* the NAME screen writes it */
        if (project_compat_save_blocked(k)) break;
        if (0)
            ui_message("STOP SONG FIRST");
        else if (project_used(k))
            confirm_open(CF_OVR_PROJ, k);
        else
            name_open(NK_PROJ_SAVE, k);
        break;
    case G_CLRSEQ:
        if (0) { ui_message("STOP TO EDIT"); break; }
        confirm_open(CF_CLEAR_SEQ, song.sel);
        break;
    default:                                              /* G_INITSND */
        sound_init();                                     /* engine defaults + its first preset (the steps stay) */
        ui_message("SOUND INIT");
        ui.force = 1;
        break;
    }
}

/* BUILD in an editable page set (MY 1, MY 2) on a page that has a set bit: OCT+ puts the page in or out of the set (uxl_pin_key) */
#if CARAVEL_UX_LAYERS && CARAVEL_UX_SHARED_PAGES && CARAVEL_UX_EVOLVE && UXL_SPACE_PLAY_B
#define UXL_PIN_HERE (!ui.menu && !ui.layer && !ui.confirm && !name_on() && !ui.ml.on && uxl_pin_bit() != 255u)
#else
#define UXL_PIN_HERE 0
#endif
/* OCT- / OCT+ where they answer (the dialogs, the menu, action pages): on release, and only a press
 * that began there; both down together (UPDATE MODE, main.c) is no tap. Bit 0 OCT-, bit 1 OCT+ */
static uint32_t oct_taps(uint32_t pressed, int here)
{
    static uint8_t down, chord;
    uint32_t dn = panel.btn[B_OCTDN], up = panel.btn[B_OCTUP];
    uint32_t now = ((fm1_in.buttons >> dn) & 1u) | ((fm1_in.buttons >> up) & 1u) << 1, tap;
    if (here)
        down |= (uint8_t)(((pressed >> dn) & 1u) | ((pressed >> up) & 1u) << 1);
    if (now == 3u)
        chord = 1;
    tap = down & ~now;
    down &= (uint8_t)now;
    if (chord) {
        tap = 0;
        chord = now != 0u;
    }
    return tap;
}

/* MENU > CONTROL > CHORD ENTRY ADD (1.2, #155: chords with one hand): a key's notes go into the cursor step beside what
 * is there (up to 4), or out of it when its note is there already (a key that adds a chord takes all of it out); MONO
 * keeps one note (another key replaces it). A TIE or REST step becomes a note step; one with no note left a REST, as
 * EDIT leaves it */
static void step_toggle(const track_t *t, step_t *st, const uint8_t *ch, uint32_t n)
{
    uint32_t i, j, k;
    if (st->time != ST_NOTE) {
        st->n = 0;
        st->time = ST_NOTE;
    }
    for (j = 0; j < st->n && st->note[j] != ch[0]; j++)
        ;
    if (j < st->n) {                                   /* there: its notes out */
        for (i = 0; i < n; i++)
            for (j = 0; j < st->n; j++)
                if (st->note[j] == ch[i]) {
                    for (k = j; k + 1u < st->n; k++)
                        st->note[k] = st->note[k + 1u];
                    st->n--;
                    break;
                }
        if (!st->n)
            st->time = ST_REST;
        return;
    }
    if (t->p[P_VOICE] && !ENGINES[t->engine]->oneshot) {   /* MONO / LEG / UNI: one note */
        st->note[0] = ch[0];
        st->n = 1;
        return;
    }
    for (i = 0; i < n && st->n < 4u; i++) {
        for (j = 0; j < st->n && st->note[j] != ch[i]; j++)
            ;
        if (j == st->n)
            st->note[st->n++] = ch[i];
    }
}

/* SEQ step entry = step recording (armed and stopped, or explicitly STEP REC while playing), acid
 * style: the keys pressed together (POLY: up to 4 notes, MONO: the last one) become the cursor step; releasing all
 * keys moves on one step (wrapping inside LEN). With CHRD on a key writes what it sounds, as live recording does:
 * POLY its chord, MONO the chord's root. MENU > CONTROL > CHORD ENTRY ADD (1.2, #155): each key adds its notes to
 * the cursor step or takes them out (step_toggle), one after another with one hand, and letting go moves nothing: the
 * cursor moves by KNOB 1 (STEP) or PRESETS only, as it always could (EDIT opens the EDIT pages; SEQ held + F5 clears the step and moves on) */
/* A key pressed a few ms BEFORE a layer button (SEQ + F5 "together") reaches the main loop as a plain note, and step entry has already
 * written it into the cursor step; then the layer opens. The write is taken back here, the key becomes the layer's (silenced, and a combo
 * key: the tool fires), so SEQ + F5 never leaves an F in the step. Only for a key still HELD when the button comes (a step written and its key
 * let go stays); ENT_RACE_MS: how long after its write a layer button still counts. */
#define ENT_RACE_MS 100u
static struct { step_t step; uint32_t cursor, ms, keys; uint8_t valid; } ent_prev;   /* the cursor step as it was before the last key press wrote */
static void entry_rollback(void)
{
    track_t *t = TSEL;
    uint32_t k, f, keys = ent_prev.keys;
    ent_prev.valid = 0;
    f = motion_guard();
    t->step[ent_prev.cursor] = ent_prev.step;
    motion_unguard(f);
    ui.entry_open = 0;
    fm1_irq_off();
    for (k = 0; k < 27u; k++)
        if (((keys >> k) & 1u) && ((fm1_in.notes >> k) & 1u) && !((kb_layer >> k) & 1u)) {
            if (kb_note[k] != KB_SILENT)
                key_off(k, &trk[kb_trk[k] % NTRK]);
            kb_note[k] = KB_SILENT;
            kb_layer |= 1u << k;                        /* held: its release is the layer's, silent */
        }
    fm1_irq_on();
}
static void seq_entry(uint32_t pressed)
{
    track_t *t = TSEL;
    uint32_t cursor = ui.cursor, f;
    step_t next = t->step[cursor], *st = &next;     /* prepare off-line, publish one coherent step */
    uint32_t k, add = (ui_prefs2 & (PREF_CHORD_ADD >> 16)) != 0u;
    for (k = 0; k < 27u; k++) {
        uint8_t ch[CHORD_MAX];
        int32_t r;
        uint16_t mask;
        uint32_t note, n, i, j;
        if (!((pressed >> k) & 1u))
            continue;
        note = kb_map(t, k);
        if (note == KB_SILENT)
            continue;
        n = chord_make(t, note, ch, &r, &mask);        /* (CHRD OFF, a kit: the note alone; MONO: the root) */
        if (!n)                                        /* a chord from HARMONY with none yet: nothing sounds, nothing */
            continue;                                  /* is written (ch is not filled) */
        if (!ui.entry_open) {
            ui.entry_open = 1;
            follow_hold();                                /* (1.6, #242) */
            if (!add) {
                st->n = 0;
                st->time = ST_NOTE;
            }
        }
        if (add)
            step_toggle(t, st, ch, n);
        else if (t->p[P_VOICE] && !ENGINES[t->engine]->oneshot) {   /* (drums: hits stack as a chord) */
            st->note[0] = ch[0];
            st->n = 1;
        } else {
            for (i = 0; i < n && st->n < 4u; i++) {
                for (j = 0; j < st->n && st->note[j] != ch[i]; j++)
                    ;
                if (j == st->n)
                    st->note[st->n++] = ch[i];
            }
        }
        last_note = (uint8_t)note;
    }
    f = motion_guard();
    if (!((song.rec >> trk_index(t)) & 1u) || 0) {
        ui.entry_open = 0;
        motion_unguard(f);
        return;
    }
    if (pressed) {
        ent_prev.step = t->step[cursor];
        ent_prev.cursor = cursor;
        ent_prev.ms = fm1_ms;
        ent_prev.keys = pressed;
        ent_prev.valid = 1;
        memcpy(&t->step[cursor], &next, sizeof next);
    }
    motion_unguard(f);
    if (ui.entry_open && !(fm1_in.notes & ~kb_layer)) {
        if (add)
            ui.entry_open = 0;                          /* (ADD: the cursor stays) */
        else
            cursor_set(ui.cursor + 1);
    }
}

/* Discussions #92 / #94: the PRESETS knob by page (the menu, a dialog, NAME and the layers: ui_input before this).
 *   the SEQ pages (STEP and the DRUM grid: the step cursor; AUTOMATION: the row) and the list / action pages USER,
 *     PHRASES, PROJECT, SONG: as their KNOB 1 (the SEQ pages: a sound load there would drop the track's motion: never).
 *     1.2: with PATTERN, CHANCE and the old AUTOMATION gone, KNOB 1 is the cursor or the row on every SEQ page, so
 *     the PRESETS knob is no longer a second cursor where KNOB 1 was something else; TOOLS and SLICES: nothing
 *   HOME, PRESETS and every other page (EDIT, ENV, LFO, FX, SCL, ARP, MIXER, CLOCK, ...): the selected track's
 *     sound, one list over every engine, then the used user presets (preset_step). A sound load keeps the steps
 *     (SAVE held undoes it). Up to 1.0.3 it did that on HOME and PRESETS only */
static void presets_turn(int32_t s)
{
    const page_t *pg = cur_page();
    uint32_t g = pg->graph;
    uint64_t held = lock_held();
    if (detail_on()) {                                    /* DETAIL (1.5.1): the cursor (its KNOB 1 is CHANCE) */
        if (0)
            ui_message("STOP TO EDIT");
        else
            cursor_move(ui.cursor + s);
        return;
    }
    if (held) {                                           /* STEP with steps held: their NUDGE (1.2) */
        nudge_turn(held, s);
        return;
    }
    if (ui.home || g == GR_BROWSE) {
        preset_step(s);
        if (ui.home)
            strip_show();
    } else if (g == GR_ROLL || g == GR_USER || g == GR_SLOTS || g == GR_PATS || g == GR_SONG || g == GR_EVENTS) {
        edit_param(0, s);                                 /* KNOB 1's (STEP: STOP TO EDIT while a song plays) */
        ui.hot_col = 0;
        ui.hot_t = 40;
    } else if (g != GR_TOOLS && g != GR_SLICES) {
        preset_step(s);
        strip_show();
    }
}

/* HOME / REC / SAVE: tap on release, the per-button hold threshold fires once. t0 = press time | 1,
 * bit 1 = fired (or swallowed: then the release is no tap either) */
enum { BT_NONE, BT_TAP, BT_HOLD };
#if CARAVEL_UX_LAYERS
#define BTN_HOLD_MS(label) ((label)==B_HOME?1000u:700u)
#else
#define BTN_HOLD_MS(label) 700u
#endif
static uint32_t btn_hold(uint32_t *t0, uint32_t label, uint32_t now, int hold_ok)
{
    uint32_t tap;
    if ((fm1_in.buttons >> panel.btn[label]) & 1u) {
        if (!*t0)
            *t0 = (now | 1u) & ~2u;
        else if (hold_ok && !(*t0 & 2u) && now - (*t0 & ~3u) > BTN_HOLD_MS(label) * 1000u * FM1_TICKS_PER_US) {
            *t0 |= 2u;
            return BT_HOLD;
        }
        return BT_NONE;
    }
    tap = *t0 && !(*t0 & 2u);
    *t0 = 0;
    return tap ? BT_TAP : BT_NONE;
}

/* the quick layers: ui_layer.c (included after this file) */
static void layer_masks(void);
static void layer_arm(uint32_t pressed, uint32_t now);
static uint32_t layer_held(void);
static int layer_knobs_quiet(void);
static uint32_t layer_gesture(uint32_t now, uint32_t combo);
static void layer_show(void);
static void layer_tap(uint32_t l);
static void layer_keys(uint32_t keys);
static uint32_t layer_bits(void);                   /* ui_layer.c: the layer buttons' bits */
static void layer_knob(uint32_t k, int32_t s);
static void fx_map_sync(void);
static void fx_assign(int32_t s);
static void fx_default(void);
static int layer_play(void);
static int layer_set_open(void);
/* A change of the chord list keeps the sounding chord and the place in it: the bar count is anchored again (the total
 * length changed, so the old bar number would land elsewhere). Both run with interrupts off. */
static uint32_t harmony_chord_begin(uint32_t idx)
{
    uint32_t i, bar = 0;
    for (i = 0; i < idx; i++)
        bar += 1u << hdur_get(i);
    return bar;
}
static void harmony_reanchor(uint32_t idx, uint32_t off)
{
    uint32_t d = 1u << hdur_get(idx);
    harmony_bar = harmony_chord_begin(idx) + (off < d ? off : d - 1u);
    harmony_base_bar = (HARM_BAR() - harmony_bar) & 0xFFFFu;
}
/* A new chord at the end: a copy of the last one, one bar long. */
static int harmony_chord_add(void)
{
    uint32_t n = hcount(), at, off;
    if (n >= HARM_MAX)
        return 0;
    fm1_irq_off();
    at = harmony_chord_at(harmony_bar);
    off = harmony_bar % harmony_total() - harmony_chord_begin(at);
    harmony_root[n] = harmony_root[n - 1u];
    harmony_scale[n] = harmony_scale[n - 1u];
    harmony_dur[n] = 0;
    harmony_count = (uint8_t)(n + 1u);
    harmony_reanchor(at, off);
    fm1_irq_on();
    return 1;
}
/* Delete chord i, the later ones move up. The only chord stays. A queued jump or hold extension belonged to the old
 * numbering and is dropped. */
static int harmony_chord_del(uint32_t i)
{
    uint32_t n = hcount(), at, off;
    if (n <= 1u || i >= n)
        return 0;
    fm1_irq_off();
    at = harmony_chord_at(harmony_bar);
    off = harmony_bar % harmony_total() - harmony_chord_begin(at);
    if (i < at)
        at--;
    else if (i == at) {                                 /* the sounding one goes: the next one starts */
        off = 0;
        if (at == n - 1u)
            at = 0;
    }
    for (; i + 1u < n; i++) {
        harmony_root[i] = harmony_root[i + 1u];
        harmony_scale[i] = harmony_scale[i + 1u];
        harmony_dur[i] = harmony_dur[i + 1u];
    }
    harmony_root[n - 1u] = harmony_scale[n - 1u] = harmony_dur[n - 1u] = 0;
    harmony_count = (uint8_t)(n - 1u);
    harmony_reanchor(at, off);
#if CARAVEL_ACTION_BANKS
    harmony_command = harmony_pending = H_NONE;
    harmony_extra = harmony_rep = 0;
#endif
    fm1_irq_on();
    return 1;
}
/* PROGRESSION is on the screen (PLAY keeps its last BUILD page while another area is shown) */
static int harm_prog_open(void)
{
    if (ui.menu || ui.confirm || ui.layer || name_on() || ui.uboot || ui.home || !harmony_edit_dur || cur_page()->graph != GR_HARMONY)
        return 0;
#if CARAVEL_UX_LAYERS && UXL_BUILD_PAGE_SETS
    if (uxl.play && (uxl.area != UXL_HARM || uxl_group_now() != UXL_EXTRA_HARM + 5u))
        return 0;
#endif
    return 1;
}
static void harm_prog_turn(uint32_t slot, int32_t steps)
{
    uint32_t n = hcount(), pos = harm_prog_pos(), last = n < HARM_MAX ? n : n - 1u;
    ui.force = 1;
    if (slot == 0u) {
        harmony_pos = (uint8_t)clamp((int32_t)pos + steps, 0, (int32_t)last);
        harmony_del = 0;
        return;
    }
    harmony_pos = (uint8_t)pos;
    if (pos >= n) {                                     /* the free place: only K4 acts, to the right */
        if (slot == 3u && steps > 0 && harmony_chord_add())
            ui_message("CHORD ADDED");
        return;
    }
    if (slot == 1u) {                                   /* KEY: along the global scale; an own scale: any note */
        hroot_set(pos, hscale_get(pos) ? (uint8_t)((((int32_t)hroot_get(pos) + steps) % 12 + 12) % 12)
                                       : (uint8_t)harmony_root_step(hroot_get(pos), steps));
        harmony_del = 0;
    } else if (slot == 2u) {
        int32_t sc = clamp((int32_t)hscale_get(pos) + steps, 0, (int32_t)(sizeof N_SCALE / sizeof N_SCALE[0]) - 1);
        if (sc != (int32_t)hscale_get(pos)) {           /* (at either end nothing is rewritten) */
            hroot_set(pos, (uint8_t)harmony_root_in(harmony_slot_abs(pos), hroot_get(pos)));   /* keep what is shown */
            hscale_set(pos, (uint8_t)sc);
        }
        harmony_del = 0;
    } else if (slot == 3u) {
        if (harmony_del) {
            if (steps > 0)
                harmony_del = 0;
        } else {
            int32_t d = (int32_t)hdur_get(pos) + steps;
            if (d < 0 && n > 1u)
                harmony_del = 1;
            else
                hdur_set(pos, (uint8_t)clamp(d, 0, 3));
        }
    }
}
/* ---- chord recognition: SEL held on PROGRESSION, play the chord on the keys or over MIDI ---- */
static uint32_t harm_learn_panel;                       /* the panel keys read and still down */
static uint8_t harm_learn_seen;
/* the played chord as ROOT + SCALE of the chord in focus (on the free place: a new one). SCALE stays KEY where the key
 * already gives this chord and holds every note played. */
static void harm_learn_apply(uint32_t pcs, uint32_t bass)
{
#if !FELUCCA_FM4
    static const uint8_t TRIAD[3] = {0x91u, 0x89u, 0x49u};   /* XK_MAJ MIN DIM; no scale gives aug, sus or a bare fifth */
    uint32_t root, kind, rel, scale, key, pos;
    uint16_t key_rel;
    ui.force = 1;
    harm_learn_bad = 1;
    if (!ext_recognise(pcs, bass, &root, &kind) || kind > XK_DIM)
        return;
    harm_learn_bad = 0;
    rel = ext_relative(pcs, root);
    scale = kind == XK_MAJ ? (rel & 0x400u ? 4u : 1u)                              /* MIX : MAJ */
          : kind == XK_MIN ? (rel & 0x800u ? 7u : (rel & 0x600u) == 0x200u ? 3u : 2u)  /* HARM, DOR : MIN */
          : (rel & 0xE00u) == 0x200u ? 15u : 10u;                                   /* dim: DIMWH : LOC */
    key = harmony_scale_abs();
    if (!(pcs & ~key)) {
        harmony_chord_desc(key, root, &key_rel);
        if (key_rel == TRIAD[kind])
            scale = 0;
    }
    pos = harm_prog_pos();
    if (pos >= hcount() && !harmony_chord_add())
        return;
    hroot_set(pos, (uint8_t)root);
    hscale_set(pos, (uint8_t)scale);
    harmony_pos = (uint8_t)pos;
    harmony_del = 0;
#else
    (void)pcs; (void)bass;
#endif
}
/* keys: the panel keys pressed this pass (k: 0 = F3) */
static void harm_learn_keys(uint32_t keys)
{
    uint32_t k, i, pcs = 0, bass = 128u, count = 0, acc[4];
    uint8_t rev;
    for (k = 0; k < 27u; k++) {
        uint32_t bit = 1u << k;
        if (keys & bit) {
            fm1_irq_off(); harm_learn_note(53u + k, 1); fm1_irq_on();
            harm_learn_panel |= bit;
        }
    }
    fm1_irq_off();
    rev = harm_learn_rev;
    for (i = 0; i < 4u; i++)
        acc[i] = harm_learn_acc[i];
    for (k = 0; k < 27u; k++)                            /* let go: gone from the next chord, still part of this one */
        if (((harm_learn_panel & ~fm1_in.notes) >> k) & 1u)
            harm_learn_note(53u + k, 0);
    fm1_irq_on();
    harm_learn_panel &= fm1_in.notes;
    if (rev == harm_learn_seen)
        return;
    harm_learn_seen = rev;
    for (k = 0; k < 128u; k++)
        if ((acc[k >> 5] >> (k & 31u)) & 1u) {
            if (bass > 127u)
                bass = k;
            if (!((pcs >> (k % 12u)) & 1u))
                count++;
            pcs |= 1u << (k % 12u);
        }
    if (count >= 3u)
        harm_learn_apply(pcs, bass);
}
/* DEL waits for OCT+ (OCT- cancels); both edges are taken before the octave and the page-set pin see them */
static uint32_t harm_prog_oct(uint32_t pressed)
{
    uint32_t up = 1u << panel.btn[B_OCTUP], dn = 1u << panel.btn[B_OCTDN];
    if (!harmony_del || !(pressed & (up | dn)) || !harm_prog_open())
        return pressed;
    if (pressed & up) {
        if (harmony_chord_del(harm_prog_pos()))
            ui_message("CHORD DELETED");
    }
    harmony_del = 0;
    ui.force = 1;
    return pressed & ~(up | dn);
}
static uint32_t oct_cancel_set_chord(uint32_t pressed);
static int oct_chord_arming(uint32_t pressed);
static uint32_t layer_oct(uint32_t pressed, uint32_t oct);
static void layer_oct_open(uint32_t pressed);
static uint32_t layer_oct_deferred(void);
static int layer_allowed(void);
static uint32_t ly_bit(uint32_t l);
static void layer_lock_input(uint32_t pressed);

/* a page button let go (they act on release; a layer's own button: layer_gesture). 1: it acted (EDIT on STEP, USER,
 * PROJECT, AUTOMATION) instead of opening a page */
static int page_tap(uint32_t b)
{
    uint32_t f;
#if CARAVEL_UX_LAYERS
    if (play_project_save_only && b == B_EDIT) {
        /* EDIT means switch workspace, not rename a project from PLAY. */
        open_family(FAM_EDIT);
        return 1;
    }
#endif
    if (b == B_EDIT && detail_on()) {                    /* DETAIL (1.5.1): the step's CHANCE RATCH NUDGE VEL back */
        if (0)
            ui_message("STOP TO EDIT");
        else
            sd_reset();
        return 1;
    }
    if (b == B_EDIT && song.seq_mode && !ui.home && cur_page()->graph == GR_ROLL) {   /* STEP: EDIT opens EDIT (Custom) */
        uint64_t held = lock_held();
        if (held) {                                     /* a key held, the step being entered: EDIT clears its locks */
            if (0) { ui_message("STOP TO EDIT"); return 1; }
            lock_clear(held);
            return 1;
        }
        /* (up to 1.6 EDIT cleared the cursor's step here: that is SEQ held + F5 now, ui_tools.c TL_STEPCLR) */
    }
    if (b == B_EDIT && !ui.home && cur_page()->graph == GR_EVENTS) {   /* AUTOMATION: EDIT deletes the row's record */
        ev_delete();
        return 1;
    }
    if (b == B_EDIT && !ui.home && (cur_page()->graph == GR_USER || cur_page()->graph == GR_SLOTS)) {
        name_rename();                                  /* SAVE > USER / PROJECT: EDIT renames the slot */
        return 1;
    }
    if (b == B_SCL && !ui.home && cur_page()->fam == FAM_SCL) {
        scl_page_turn(0); /* same physical button and SELECT share HARM-first sequence */
        return 1;
    }
    for (f = FAM_HOME + 1u; f < FAM_COUNT; f++)        /* (GLO SEQ SAVE ..: HOME is ui_input's, home_tap) */
        if (FAM_BTN[f] == b && b != B_HOME) {
            open_family(f);
            return 0;
        }
    return 0;
}

/* a track whose sound's sample is missing (engines.c snd_missing: an empty user slot, a built-in set this build lacks;
 * it plays a sine): the no-file icon and NO SAMPLE (ui.c MSG_NO_SAMPLE). Once per track and source: at power-on, a sound
 * or project load, SRC / SET turned, a slot erased; again after another source or a project load. One a frame; after
 * a message already showing (LOADED) as the second message. Not on notes: nothing in the audio path */
static void sample_notice(void)
{
    uint32_t k, code;
    for (k = 0; k < NTRK; k++) {
        code = 0;
        if (!snd_missing(&trk[k], &code)) {
            snd_said[k] = 0;
            continue;
        }
        if (snd_said[k] == code)
            continue;
        snd_said[k] = (uint8_t)code;
        if (ui.msg_t)
            str_cpy(ui.msg2, MSG_NO_SAMPLE, sizeof ui.msg2);
        else
            ui_message(MSG_NO_SAMPLE);
        return;
    }
}

/* 1.5.5 (#208): MIDI IN notes since the last frame (seq.c midi_seen): their tracks light (midi_lit), and with MENU > MIDI >
 * AUTO SELECT ON a track that is not selected becomes the selected one, but not while the selected track has had notes
 * within MF_HOLD_MS (two tracks played together, a chord across tracks: the selection stays) nor within MF_HOLD_MS of the
 * last such switch (no flicker), nor with MIDI IN SEL (every note is the selected track's), the menu or a layer up, nor
 * while the selected track is being edited (mf_busy). The lowest such track if several. 1: it switched */
#define MF_HOLD_MS 250u
/* every pass's start (the menu, NAME, SCREEN OFF too): the notes since the last pass light their tracks and are this
 * pass's (mf_seen: SCREEN WAKE +MIDI, AUTO SELECT); a pass that returns before midi_follow drops them (no AUTO SELECT
 * later from a note played in the menu, NAME or the dark) */
static void midi_take(void)
{
    uint32_t k, now = fm1_ms | 1u;
    fm1_irq_off();
    mf_seen = midi_seen;
    midi_seen = 0;
    fm1_irq_on();
    for (k = 0; k < NTRK; k++)
        if ((mf_seen >> k) & 1u)
            midi_lit_ms[k] = now;
}
/* an edit of the selected track in progress: a step held for a lock (STEP, the DRUM grid), a step being entered on the
 * roll, a grid hit waiting for its key's release, a dialog */
static int mf_busy(void)
{
    return lock_held() || (ui.entry_open && (fm1_in.notes & ~kb_layer)) || ui.plk_rm || ui.confirm;
}
static int midi_follow(void)
{
    static uint32_t sw_ms;                              /* the last switch, fm1_ms | 1 (0 none) */
    uint32_t seen = mf_seen, k, now = fm1_ms | 1u, cand, lit;
    mf_seen = 0;
    if (!seen)
        return 0;
    lit = midi_lit_ms[song.sel];                        /* (the selected track's last note: midi_take lit it now if */
                                                        /* this pass has one, and then nothing switches) */
    cand = seen & ~(1u << song.sel);
    k = 0;
    if (cand && !((seen >> song.sel) & 1u) && (ui_rec_prefs & (PREF_MIDI_FOLLOW >> 8)) && song.g[G_ROUTE] != ROUTE_SEL &&
        !ui.menu && !ui.layer && !mf_busy() && (!lit || now - lit >= MF_HOLD_MS) &&
        (!sw_ms || now - sw_ms >= MF_HOLD_MS)) {
        while (!((cand >> k) & 1u))
            k++;
        track_select(k);
        sw_ms = now;
        k = 1;
    } else
        k = 0;
    return (int)k;
}

/* messages of things that happened elsewhere (a load, the editor, MIDI in): after this frame's own */
static void ui_notices(void)
{
    static uint32_t midi_t, midi_last;
    sample_notice();
    ml_poll();                                          /* (MIDI LEARN: a CC came for the picked parameter) */
    if (midi_resync_notice) {
        uint32_t notice;
        fm1_irq_off();
        notice = midi_resync_notice;
        midi_resync_notice = 0;
        fm1_irq_on();
        ui_message(notice == RS_START_BAR ? "START: NEXT BAR" : notice == RS_START_PULSE ? "START: NEXT PULSE" :
                   notice == RS_BAR ? "RESYNC: NEXT BAR" : notice == RS_PULSE ? "RESYNC: NEXT PULSE" :
                   notice == RS_CANCEL ? "RESYNC CANCELLED" : notice == RS_WAIT ? "WAIT MIDI START" :
                   notice == RS_STOP ? "RESYNC: NEED CLOCK" : notice == RS_REC ? "STOP REC TO RESYNC" :
                   notice == RS_SONG ? "STOP SONG TO RESYNC" : "RESYNC DONE");
        ui.force = 1;
    }
    if (motion_full) { motion_full = 0; ui_message("AUTOMATION FULL"); }
    if (midi_follow())                                  /* (AUTO SELECT took the track: no "MIDI IN -> Tn") */
        midi_hint = 0;
    if (midi_hint) {                                    /* MIDI notes into a track that is not selected */
        uint32_t h = midi_hint;
        midi_hint = 0;
        if (!ui.msg_t && (h != midi_last || fm1_ms - midi_t > 4000u)) {
            char b[4] = {'T', (char)('0' + h), 0, 0};
            ui_say("MIDI IN -> ", b);
            midi_last = h;
            midi_t = fm1_ms;
        }
    }
}

static void ui_input(void)
{
    uint32_t pressed = fm1_input_edges(0), notes = fm1_input_note_edges(), now = fm1_ticks(), id, b, k;
    uint32_t home, rec, save;
    uint32_t oct;
    if (link_setup_row && !harm_retrig_bits(TSEL))      /* (another track, another mode: this one has no RETRIG page) */
        link_setup_row = 0, ui.force = 1;
    uint32_t lay, combo = 0, lytap, lkeys, glo, kq = 0;
    int32_t s, sel = 0, ks[4] = {0, 0, 0, 0};
    if (kb_oct_mask || kb_oct_edges) {
        /* Also cover a UI pass before the audio ISR has consumed the key.
         * Edges that ended between UI passes still must not reach a command. */
        fm1_irq_off();
        uint32_t raw = notes;
        notes &= ~kb_oct_edges;
        kb_oct_edges &= ~raw;
        if (!(fm1_in.buttons & kb_mask) && !kb_lock && (fm1_in.buttons & kb_oct_mask))
            notes = 0;
        fm1_irq_on();
    }
    {   /* a move recorded into the armed track's automation (motion.c motion_capture: a knob, a MIDI CC, an FX key while REC
         * is armed and the music plays) is said, in PLAY too, where REC is the capture and the arming is BUILD's */
        static uint8_t mc_seen;
        if (motion.count > mc_seen && rec_on(TSEL))
            ui_message("AUTOMATION RECORDED");
        mc_seen = motion.count;
    }
    strip_poll(pressed);                                       /* the PRESETS strip ends (ui.c) */
#if CARAVEL_ACTION_BANKS
    action_refresh();
#if FELUCCA_RANDOM_MORPH
    hp_rm_poll(fm1_ms);
    hp_journey_poll(fm1_ms);
#endif
#if CARAVEL_ELASTIC_P1
    hp_elastic_p1_poll(fm1_ms);
#endif
#endif
#if FELUCCA_HOME_PERF
    if(hp_combo_pending){
        if(fm1_in.buttons & ((1u<<panel.btn[B_GLO])|(1u<<panel.btn[B_HOME])))return;
        hp_combo_pending=0;ui.home_t0=0;ui.pg_down&=~(1u<<panel.btn[B_GLO]);ui.ly=ui.layer=ui.lock=0;ui.ly_t0=0;
    }
#endif
    static uint32_t lock_ms;                            /* BPM LOCK: the last locked SELECT turn (fm1_ms | 1; 0 none) */
    if (LAUNCH_STATE.live_notice) {
        uint32_t launched;
        fm1_irq_off();
        launched = LAUNCH_STATE.live_notice;
        LAUNCH_STATE.live_notice = 0;
        fm1_irq_on();
        if (launched <= 4u) {
            pat_from_set(launched);
            launch_springs();
            sync_reload = 1;             /* FULL may have replaced engines/patches; refresh the editor too */
            if (LAUNCH_STATE.live_full) {
                mom.n = 0;              /* releasing a temporary edit must not restore the previous sound */
#if CARAVEL_UX_LAYERS && CARAVEL_UX_SHARED_PAGES
                uxl.mom = 0;            /* FULL has already applied; never restore pre-launch values */
#endif
                memset(drum_mute, 0, sizeof drum_mute);
            }
        }
        undo.keep = 0;                 /* an undo from the previous pattern must not replace this one */
        ui.force = 1;
        { char msg[] = "PLAYING A"; msg[8] = (char)('A' + launched - 1u); ui_message(launched == 5u ? "ENGINE CHANGED" : msg); }
    }
    midi_take();                                        /* (MIDI IN notes: lights, SCREEN WAKE, AUTO SELECT's) */
    midi_pc_poll();                                     /* MIDI Program Change (before fm6_poll: a bank voice) */
    key_link_sync();                                    /* KEY LINK (SCL + PLAY): the master's notes to all */
    perf_latch_on = fx_latch & 1u;                      /* (MENU > FX LATCH; a settings load sets it too) */
    fx_map_sync();                                      /* (the FX layer's key map: ui_layer.c, a settings load too) */
    fx_usb_fixed = (ui_prefs & PREF_USB_FIXED) != 0u;   /* (MENU > USB LEVEL: fx.c, audio.c) */
    scope_mix = (ui_prefs2 & (PREF_SCOPE_MIX >> 16)) != 0u;   /* (MENU > SCOPE: fx.c, audio.c) */
    rp_apply();                                         /* (MENU > CLICK, CLICK LEVEL, COUNT-IN: click.c, seq.c) */
    {   uint32_t lt;                                    /* LATCH STACK is not for chords (voices): a chord track keeps NEW */
        for (lt = 0; lt < NTRK; lt++)
            if (trk[lt].p[P_LATCH] == 2 && latch_chords(&trk[lt])) {
                trk[lt].p[P_LATCH] = 1;
                if (lt == song.sel) ui_message("STACK: NOT FOR CHORDS");
            }
    }
    if (!ui.menu)
        usb_serial_apply();                             /* (MENU > USB SERIAL: when the menu has closed) */
    settings_later_poll();                              /* (#197: LIST / FAV written once the view is left or idle) */
    follow_poll();                                      /* (1.6, #242: SEQ's roll follows the play position) */
    if (scr_input(pressed, notes))                      /* MENU > SCREEN OFF: dark, or the wake gesture: swallowed */
        return;                                         /* (before the buttons' timers: no tap or hold after it) */
    if (f2_input(pressed))                              /* FORMAT 2: the notice about an older version's data takes everything */
        return;
    pressed = harm_prog_oct(pressed);
    pressed = oct_cancel_set_chord(pressed);
    const int set_chord = oct_chord_arming(pressed);    /* (before KEEP: the layer is not open yet) */
    if (mom.n && !mom_down()) {                         /* MOMENTARY: LFO let go (or the menu, a layer ..): back */
        mom_restore();
        ui_message("BACK");
    }
#if CARAVEL_UX_LAYERS
#if CARAVEL_UX_SHARED_PAGES
    /* Release/context loss wins over a simultaneous KEEP edge. */
    uxl_mom_poll();
#endif
    if (uxl.mom && !set_chord && ((pressed >> panel.btn[B_OCTUP]) & 1u)) {   /* PLAY: the same for the arcs */
        uxl.mom = 0;
        pressed &= ~(1u << panel.btn[B_OCTUP]);
        ui_message("KEPT");
    }
#endif
    if (mom.n && !set_chord && ((pressed >> panel.btn[B_OCTUP]) & 1u)) {   /* .. OCT+ with LFO held: kept (no octave) */
        mom.n = 0;
        pressed &= ~(1u << panel.btn[B_OCTUP]);
        ui_message("KEPT");
    }

#if FELUCCA_HOME_PERF
    if (!ui.menu && !ui.confirm && !name_on() && !UXL_ON &&
        (fm1_in.buttons & (1u << panel.btn[B_GLO])) && (pressed & (1u << panel.btn[B_HOME]))) {
        hp_add_last(); hp_combo_pending=1; ui.home_t0=0; ui.pg_down &= ~(1u<<panel.btn[B_GLO]);
        ui.ly=ui.layer=ui.lock=0; ui.ly_t0=0;
        return;
    }
#endif
    {   /* a project, a user preset or a message may name an engine that is gone: that track plays as ANALOG (the fade does the switch) */
        uint32_t sk;
        for (sk = 0; sk < NTRK; sk++)
            if (!eng_ok(trk[sk].eng_req % NENGINES) && trk[sk].eng_req == trk[sk].engine)
                trk[sk].eng_req = (uint8_t)ENG_FALLBACK;
    }
#if CARAVEL_UX_LAYERS
    if(uxl.play && (pressed || notes))uxl.hint_until=0;
    uxl_lvl_reset_key(&pressed);                        /* LEVELS: OCT+ resets an edited MY set (no octave) */
    uxl_lvl_poll(pressed, notes);
#endif
    uxl_panic_poll();
    home = btn_hold(&ui.home_t0, B_HOME, now, 1);
    rec = btn_hold(&ui.rec_t0, B_REC, now, 0);          /* (a tap; held, the REC layer: ui_layer.c) */
    save = btn_hold(&ui.save_t0, B_SAVE, now, !ui.menu && !ui.confirm);   /* held: UNDO (ui.c undo_swap) */
    layer_lock_input(pressed);                          /* (#83: a button closes a locked layer) */
    {   /* Competing SET layer presses wait for a fresh gesture after the old
         * OCT command. In particular they cannot roll back step entry or tap REC. */
        uint32_t deferred = layer_held() ? 0u : layer_oct_deferred();
        if ((fm1_in.buttons & deferred & (1u << panel.btn[B_REC])) && ui.rec_t0)
            ui.rec_t0 |= 2u;
        pressed &= ~deferred;
    }
    layer_arm(pressed, now);
    harm_learn_sync();
    if (ent_prev.valid && ui.ly && (pressed & layer_bits()) && (ent_prev.keys & fm1_in.notes) && fm1_ms - ent_prev.ms <= ENT_RACE_MS)
        entry_rollback();                               /* (a key just before the button: the button's combo, not a note) */
    if (((pressed >> panel.btn[B_REC]) & 1u) && ui.ly == LAYER_REC)
        ui.rec_t0 |= 2u;                                /* (REC is its layer's button now: its tap is layer_tap's) */
    layer_oct_open(pressed);                            /* (OCT± with a SET layer's button down: it opens now) */
    oct = oct_taps(pressed, ui.menu || ui.confirm || act_cols() || name_on() || layer_set_open() || ui.ml.on || uxl_pv_on() ||
                          (cur_page()->graph == GR_HARMONY && !layer_held())
#if FELUCCA_HOME_PERF
        || hp_oct_button(B_OCTDN) || hp_oct_button(B_OCTUP)
#endif
        || UXL_PIN_HERE
    );
    oct = layer_oct(pressed, oct);
#if CARAVEL_UX_LAYERS
    if (uxl_pv_on() && oct) {                           /* SAFE PREVIEW: OCT+ loads the sound chosen, OCT- cancels */
        uxl_pv_resolve((oct & 2u) != 0u);
        oct = 0;
    }
#endif
#if CARAVEL_UX_LAYERS && CARAVEL_UX_SHARED_PAGES && CARAVEL_UX_EVOLVE && UXL_SPACE_PLAY_B
    if (oct && !ui.menu && !ui.layer && !ui.confirm && !name_on() && !ui.ml.on && uxl_pin_key(oct))   /* BUILD, MY set: OCT+ puts the page in or out */
        oct = 0;
#endif
#if FELUCCA_HOME_PERF
    if(!ui.home && !ui.menu && !ui.layer && !ui.confirm && !name_on() && !ui.ml.on && oct) {
        uint32_t g=cur_page()->graph;
        if(g==GR_HOMEEDIT){if(oct&1u)go_home();else if(oct&2u)hp_editor_apply();oct=0;}
        else if(g==GR_MACRO&&(oct&2u)){hp_open_graph(GR_MACROMAP);oct=0;}
        else if(g==GR_MACROMAP&&(oct&1u)){hp_open_graph(GR_MACRO);oct=0;}
    }
#endif

                      /* (a SET layer's OCT-: put back) */
    layer_masks();                                      /* seq.c: keys pressed with a layer's button are its own */
    lay = layer_held();
    glo = lay && ui.ly == LAYER_GLO;                    /* GLO held: SELECT is the tempo, BPM LOCK or not (#58) */
    if (!layer_allowed()) {
        perf_kill = 1;                                  /* (effects off until their keys are let go) */
        perf_latched = 0;                               /* (FX LATCH: the latched ones and the macros off) */
        perf_k[1] = perf_k[2] = perf_k[3] = 0;
    }
    else if (!(kb_layer & ~kb_oct_silent))
        perf_kill = 0;
    {   /* a key pressed with the button: a combo (its edge, or the ISR already took it); then not the grid's or a step's */
        static uint32_t kb_seen;
        lkeys = kb_layer & ~kb_seen & ~kb_oct_silent;
        combo = lay && (notes || lkeys);
        kb_seen = kb_layer;
    }
    if (lay)
        lkeys |= notes & ~fm1_in.notes;                 /* (tapped and let go already) */
    notes &= ~kb_layer;
    if (harm_learn_mask)
        lkeys |= notes;                                 /* PROGRESSION: those keys play and are read */
    if (lay) {                                          /* a layer's button held: keys, knobs and buttons are combos */
        combo |= (pressed & ~ly_bit(ui.ly) &            /* (REC + PLAY: PLAY plays and REC let go soon is still */
                  ~(ui.ly == LAYER_REC ? 1u << panel.btn[B_PLAY] : 0u)) != 0u;   /* a tap, it arms: as before) */
        notes = 0;                                      /* (the keys are the layer's, not the grid's or a step's) */
        if (pressed & (1u << panel.btn[B_SAVE]))       /* no UNDO, no page */
            ui.save_t0 |= 2u;
        if (pressed & (1u << panel.btn[B_HOME]))       /* no menu, no HOME */
            ui.home_t0 |= 2u;
        for (k = 0; k < 4u; k++)                        /* KNOB 1..4: the layer's (ui_layer.c layer_knob) */
            if ((ks[k] = panel_enc(EN_K1 + k)) != 0)
                combo = 1;
        if ((s = panel_enc(EN_PRESET)) != 0 && ui.ly == LAYER_FX && !UXL_PLAY) {   /* (a stray turn would load another sound; PLAY: the key map is BUILD's) */
            fx_assign(s);                               /* FX: the white key held takes the next effect */
            combo = 1;
        }
        if (ui.ly == LAYER_FX && !UXL_PLAY && ((pressed >> panel.btn[B_EDIT]) & 1u))
            fx_default();                               /* .. EDIT: its default back */
        panel_enc(EN_ALGO);                             /* (another track: OCT- puts back the layer's track only) */
        if (glo && (sel = panel_enc(EN_SELECT)) != 0)   /* GLO + SELECT: the tempo, a combo (OCT- puts it back) */
            combo = 1;
    } else if ((kq = (uint32_t)layer_knobs_quiet()) != 0) {   /* a layer letting go: KNOB 1..4 are nobody's (#39) */
        for (k = 0; k < 4u; k++)
            if (panel_enc(EN_K1 + k) != 0)
                combo = 1;                              /* (with the button let go this frame: no tap) */
    }
    /* A page button pressed alone is a page tap. A stale/leftover knob or key edge must not turn that short
     * press into a layer combo; holding the button and then turning a knob or pressing a key still opens it. */
    if (ui.ly && (pressed & ly_bit(ui.ly)) && !fm1_in.notes && !lkeys && !(pressed & ~ly_bit(ui.ly)))
        combo = 0;
    if (harm_learn_mask && harm_learn_rev != harm_learn_press)
        combo = 1;                                      /* (a chord played, MIDI too: no tap) */
    lytap = layer_gesture(now, combo);
    layer_show();
    if (harm_learn_mask) {                              /* PROGRESSION: SEL + keys play a chord, no key command */
        harm_learn_keys(lkeys);
        lkeys = 0;
        if (harm_learn_end)
            harm_learn_mask = 0;
    }
    layer_keys(uxl_harm_keys(lkeys));
#if CARAVEL_ACTION_BANKS
    action_dispatch(notes);
    notes &= ~action_capture_mask;
#endif
    for (k = 0; k < 4u; k++)
        if (ks[k]) {
            layer_knob(k, ks[k]);
            ui.hot_col = (uint8_t)k;
            ui.hot_t = 40;
        }
    song.grid = (uint8_t)keys_mode();                 /* (the menu, a dialog: the keys play again; NAME: silent) */
    if (home == BT_TAP && ui.menu) {                    /* HOME (pressed, or held) closes the menu, from ABOUT too; */
        menu_close();                                   /* the release of the hold that opened it is no tap */
        home = BT_NONE;                                 /* (menu_close went HOME already) */
    } else if (home == BT_HOLD) {                       /* HOME held: open the menu, or leave it */
#if CARAVEL_UX_LAYERS
        if (play_project_save_only) play_project_save_leave();
        else if (ui.menu) menu_close(); else uxl_toggle();
        if (1) {} else
#endif
        if (ui.menu) {
            menu_close();
        } else {
            ui.menu = 1;                                /* (at the tab and row it was left at) */
            if (ui.confirm == CF_COMPAT_PROJECT) project_compat_cancel();
            ui.confirm = 0;                             /* (a clear dialog is cancelled, NAME too) */
            name_close();
            ui.force = 1;
            song.seq_mode = 0;
        }
    }
    if (rec == BT_TAP && !ui.menu && !ui.confirm && !name_on() && !UXL_PLAY) {
        if (fm1_in.buttons & (1u << panel.btn[B_SEQ])) step_rec_toggle();
        else rec_tap();
    }
    if (ui.menu) {
        /* SYSTEM is a modal EDITOR for encoders / OCT, not a navigation
         * trap. An area button exits directly to that area on its PRESS.
         * Never forward the edge to layer/transport or play a CAPTURE/REC
         * action. SAVE enters its real BUILD pages; PLAY/REC never jump. */
        uint32_t dest = FAM_COUNT;
        uint32_t target = B_HOME;
        for (uint32_t f = FAM_ENV; f <= FAM_SEQ; f++) {
            uint32_t button = FAM_BTN[f];
            if (pressed & (1u << panel.btn[button])) {
                dest = f; target = button; break;
            }
        }
        if (dest != FAM_COUNT) {
#if CARAVEL_UX_LAYERS
            if (uxl.play && dest == FAM_SAVE) {
                play_project_old_page = ui.page;
                play_project_old_home = ui.home;
                play_project_save_only = 1u;
            }
#endif
            if (target == B_SAVE && ui.save_t0) ui.save_t0 |= 2u;
            ui.pg_down = 0;
            ui.ly = ui.layer = ui.lock = 0;
            ui.ly_t0 = 0;
            menu_close(); /* commits edited SYSTEM settings before exit */
#if CARAVEL_UX_LAYERS
            if (uxl.play && dest != FAM_SAVE && dest != FAM_SEQ) {
                uint32_t area = dest == FAM_FX ? UXL_SPACE :
                                dest == FAM_SCL ? UXL_HARM :
                                dest == FAM_ENV ? UXL_SHAPE :
                                dest == FAM_LFO ? UXL_MOVE :
                                dest == FAM_EDIT ? UXL_SOUND :
                                dest == FAM_GLO ? UXL_MIX : UXL_ARP;
                uxl.area = (uint8_t)area; /* no re-tap/group cycling */
                uxl.start = 0;
                uxl.lvl = 0;
                uxl.hot_t = 0;
                uxl.pv = 0;
                ui.force = 1;
            } else {
                if (uxl.play) uxl.play = 0;
                open_family(dest);
            }
#else
            open_family(dest);
#endif
            return; /* also prevents the release becoming a second action */
        }
        if (ui.save_t0)
            ui.save_t0 |= 2u;
        ui.pg_down = 0;
        if (!ui.home_t0)
            menu_input(oct);
        return;
    }
    if (name_on() && !ui.confirm) {                     /* NAME: the keys type, KNOB 1 / 2, OCT+ / OCT- (ui_name.c); */
        if (ui.save_t0)                                 /* SAVE does nothing */
            ui.save_t0 |= 2u;
        if (((pressed >> panel.btn[B_PLAY]) & 1u) && (song.playing || 0 || seq_counting()))
            transport_req = 2;                          /* PLAY stops a transport started meanwhile (MIDI Start, the
                                                         * editor) so the name can be saved; it never starts one */
        ui.pg_down = 0;
        name_input(notes, oct);
        return;
    }
#if CARAVEL_UX_LAYERS
#if CARAVEL_UX_CAPTURE
#if UXL_LOOP_PAGE
    if (save == BT_HOLD && uxl.play && vy_undo()) {                 /* SAVE held in PLAY: a VARY of the loop first */
    } else
#endif
    if (save == BT_HOLD && undo_loop && cap_un[undo_loop - 1u]) {   /* SAVE held: the cleared loop first (PLAY and BUILD) */
        if (!cap_post(CAP_OP_UNDO, undo_loop - 1u, 0u))
            ui_message("CAPTURE BUSY");
    } else
#endif
    if (uxl.play && save == BT_TAP && !ui.confirm) {
#if UXL_LOOP_PAGE
        uxl.loop = 0;
#endif
#if UXL_BUILD_PAGE_SETS
        play_project_save_only = 0;
        uxl_area_tap(UXL_SAVE);
        uxl.lvl = uxl.pv = uxl.inter = 0;
#else
        /* PROJECT-only quick-save entry. The normal SAVE family remains
         * available from BUILD; no hidden preset/pattern actions in PLAY. */
        play_project_old_page = ui.page;
        play_project_old_home = ui.home;
        play_project_save_only = 1u;
        uxl.play = 0;
        uxl.lvl = 0;
        uxl.inter = 0;
        uxl.pv = 0;
        uxl.hot_t = 0;
        open_family(FAM_SAVE);
#endif
    } else
#endif
    if (save == BT_HOLD && 0)
        ui_message("STOP TO UNDO");
    else if (save == BT_HOLD)                                /* SAVE held: undo the last sound load */
        undo_swap();
    else if (save == BT_TAP && !ui.confirm)             /* SAVE acts on release (a hold is the undo) */
        open_family(FAM_SAVE);
    if (ui.confirm) {                                   /* OCT- cancels, OCT+ does it; nothing else reacts */
        if (oct & 2u) {
            uint32_t kind = ui.confirm;
            ui.confirm = 0;
            ui.force = 1;
            if (kind == CF_COMPAT_PROJECT) {
                project_compat_confirm();
#if FELUCCA_OTA
            } else if (kind == CF_USB_UPDATE) {
                usb_update_yes();                              /* (starts the update, or waits for the host to ask again) */
#endif
            } else if (kind == CF_OVR_PROJ) {                  /* overwrite: the NAME screen writes it */
                name_open(NK_PROJ_SAVE, ui.confirm_trk & 3u);
            } else if (kind == CF_OVR_USER) {
                name_open(NK_USER_SAVE, ui.confirm_trk);
            } else if (kind == CF_ERASE_USER) {
                up_ui(1u, ui.confirm_trk);
            } else if (kind == CF_ERASE_PROJ) {
                (void)project_erase(ui.confirm_trk & 3u);
            } else if (kind == CF_LOAD_PAT) {
                pat_load_ui(&trk[ui.confirm_trk % NTRK], pat_pick());
                str_cpy(ui.msg2, UNDO_CUE, sizeof ui.msg2);
            } else if (kind == CF_CLEAR_MOTION) {
                track_t *t = &trk[ui.confirm_trk % NTRK];
                if (!0) {
#if FELUCCA_HOME_PERF
                    if(hp_auto_count(t,0)){perf_undo_take(t,0);motion_clear(t);motion_undo_done(t);}
                    else
#endif
                    {load_begin(t,UNDO_PAT);motion_clear(t);load_end(t);}ui_message("AUTOMATION CLEARED");
                }

            } else if (kind == CF_INIT_PROJECT) {
                project_init_runtime();
            } else if (kind == CF_INIT_SOUND) {
                if (!0) { sound_init(); ui_message("SOUND INIT"); }
            } else if (kind == CF_CLEAN_SOUND) {
                if (!0) { clean_engine(); ui_message("CLEAN INIT"); }
            } else {
                track_t *t = &trk[ui.confirm_trk % NTRK];
                load_begin(t, UNDO_PAT);
                track_defaults_steps(t);
                load_end(t);
                t->nheld = 0;                           /* and the latched arp chord */
                t->arp_phys = 0;
                if (kind == CF_CLEAR_TRK) {
                    char b[12] = "1 CLEARED";
                    b[0] = (char)('1' + ui.confirm_trk);
                    ui_say("TRACK ", b);
                } else {
                    ui_message("PATTERN CLEARED");
                }
            }
        } else if (oct & 1u) {
            if (ui.confirm == CF_COMPAT_PROJECT) project_compat_cancel();
            ui.confirm = 0;
            ui.force = 1;
        }
        ui.pg_down = 0;
        enc_drop();
        return;
    }
    if (lytap)                                          /* a layer's button acts on release (held: the layer; SEQ's */
#if CARAVEL_UX_LAYERS
        uxl_layer_tap(lytap);
#else
        layer_tap(lytap);
#endif                               /* on every page since 1.2, its tap the SEQ pages) */
    if (home == BT_TAP) {                                /* HOME retains its ordinary single-tap action */
#if CARAVEL_UX_LAYERS
        if (play_project_save_only)
            play_project_save_leave();  /* back to PLAY after quick PROJECT */
        else
            uxl_home_tap();
#else
#if CARAVEL_ACTION_BANKS
        if(!action_home_double_tap())
#endif
            home_tap();
#endif
    }
#if CARAVEL_ACTION_BANKS
    action_refresh();
#endif
    cursor_fix();                                       /* LEN may have changed (knob, editor, load) */
    for (id = 0; id < 14u; id++) {
        if (!((pressed >> id) & 1u))
            continue;
        b = panel_btn_of(id);
        switch (b) {
        case B_PLAY:
            if (layer_play())                           /* (GLO held: RESTART) */
                break;
#if CARAVEL_REVERB_MINIMAL
            /* Even with the sequencer already stopped, PLAY/STOP must not
             * start a new sequence just to release a held STASIS texture. */
            if (song.g[G_RTYPE] == 3 && song.g[G_DRLVL] &&
                !song.playing && !0 && !seq_counting()) {
                transport_req = 2u;
                break;
            }
#endif
            if (midi_clock.resync_start || (!song.playing && transport_req >= 4u))
                transport_req = 6;                    /* PLAY again cancels an armed external start. */
            else if (song.playing || 0 || seq_counting())   /* (a count-in: PLAY stops it) */
                transport_req = 2;
            else if (!ui.home && cur_page()->graph == GR_SONG)
                ((void)0);
            else if (song.g[G_CLOCK] && !(song.rec & ~step_record_mask) && !motion_fx_recording)
                transport_req = (ui_prefs3 & (PREF_START_BAR >> 24)) ? 4u : 5u;
            else
                transport_req = 1;
            break;
        case B_SEQ:
        case B_REC:                                     /* tap: above; held, its layer (ui_layer.c) */
        case B_SAVE:
        case B_FX:                                      /* the layers' buttons: ui_layer.c */
        case B_GLO:
        case B_SCL:
        case B_EDIT:
        case B_HOME:
            break;
        case B_OCTDN:
        case B_OCTUP: {
            uint32_t both = (1u << panel.btn[B_OCTDN]) | (1u << panel.btn[B_OCTUP]);
            if (act_cols() || layer_set_open() || ui.ml.on || harm_learn_mask
#if FELUCCA_HOME_PERF
                || hp_oct_button(b)
#endif
                || (b == B_OCTUP && UXL_PIN_HERE)
               )   /* action pages: enter / back (below); SET layers: OCT-; */
                break;                                  /* MIDI LEARN: clear / done (below) */
            if ((fm1_in.buttons & both) == both) {
                KB_OCTAVE(song.sel) = 0;
                if (TSEL->p[P_LATCH] || TSEL->p[P_AHOLD]) {   /* LATCH / ARP HOLD: let go of what they keep */
                    latch_req |= (uint8_t)(1u << trk_index(TSEL));
                    ui_message("LATCH RELEASED");
                }
            } else
                KB_OCTAVE(song.sel) += b == B_OCTDN ? (KB_OCTAVE(song.sel) > -3 ? -1 : 0) : (KB_OCTAVE(song.sel) < 3 ? 1 : 0);
            break;
        }
        default:                                        /* page buttons (GLO SCL ENV LFO EDIT ARP): when let go */
            if (!lay)                                   /* (with FX held: swallowed) */
                ui.pg_down |= (uint16_t)(1u << id);
            break;
        }
    }
    b = ui.pg_down & ~fm1_in.buttons;
    ui.pg_down &= (uint16_t)~b;
    for (id = 0; b; id++, b >>= 1)
        if (b & 1u) {
#if CARAVEL_UX_LAYERS
            if (uxl.play) uxl_page_tap(panel_btn_of(id)); else
#endif
            page_tap(panel_btn_of(id));
        }
    if (act_cols() && (oct & 2u)) {                     /* action pages: OCT+ does the picked action, */
        act_do();
    } else if (act_cols() && (oct & 1u)) {              /* OCT- drops it, or (none picked) goes HOME */
        if (ui.act)
            ui.act = 0;
        else
            go_home();
    } else if (ui.ml.on && oct) {                          /* MIDI LEARN: OCT- clears the picked CC, OCT+ done */
        ml_oct(oct);
    }
    song.grid = (uint8_t)keys_mode();                 /* (seq.c: the keys are the grid's) */
    lock_keys();                                        /* (a grid key on a hit let go: the hit goes) */
    if (song.grid == 3u) {
        song_keys(notes);
    } else if (song.grid) {
        grid_keys(notes);
    } else if (song.seq_mode && cur_page()->graph == GR_ROLL) {   /* STEP */
        if (seq_counting() || live_rec_sel() || !((song.rec >> song.sel) & 1u)) /* LIVE REC uses the playhead;
                                                         * unarmed keys only play */
            ui.entry_open = 0;
        else if (!0)
            seq_entry(notes);                           /* STEP REC uses the cursor even during playback */
        else if (notes)
            ui_message("STOP TO EDIT");
    }

    /* #102: the knobs a layer took above are not read again here. The TIMER5 scan (10 kHz) counts detents while this
     * pass runs, so one landing after the layer's read went to the page as well: KNOB 1..4 edited the layer's control
     * and the page under it (HOME's sound, motion recorded), PRESETS could load a sound. They stay for the next pass */
    kq |= lay;
    if (!lay && (s = panel_enc(EN_PRESET)) != 0) {
#if CARAVEL_UX_LAYERS
        if (uxl.play) uxl_presets(s); else
#endif
        presets_turn(s);
    }
    if (!lay && (s = panel_enc(EN_ALGO)) != 0) {   /* ALGORITHM: the selected track, on every page */
#if CARAVEL_UX_LAYERS
        uxl.hint_until=0;
#endif
        track_select((uint32_t)clamp((int32_t)song.sel + (s > 0 ? 1 : -1), 0, NTRK - 1));
    }
    if ((s = glo ? sel : panel_enc(EN_SELECT)) != 0) {   /* SELECT knob = global tempo; */
#if CARAVEL_UX_LAYERS
        if (uxl.play && !glo && !lay) {                 /* PLAY: the group of the area */
#if CARAVEL_UX_SHARED_PAGES
            /* Consume blocked PAGE gestures here; never fall through to a performance edit. */
            if (!kq && !mom_down() && !lock_held() && !uxl_pv_on() && !ui.ml.on)
#endif
                uxl_select(s);
        } else if (ui.home && !glo && !lay) {           /* BUILD's overview: no row to turn */
        } else
#endif
#if FELUCCA_HOME_PERF
        if (!glo && !lay && ui.home) {
#if CARAVEL_ACTION_BANKS && CARAVEL_STASIS_EXPAND
            if(action_enabled && action_setup && action_bank==1u && action_capture_mask){
                /* SELECT switches two STASIS SETUP pages rather than editing
                 * HOME ROW; old FX values remain in song.g, new DSP values
                 * remain in the single opt-in expansion state. */
                if(s&1)action_stasis_grain_page^=1u;
                ui.force=1;
                ui_message(action_stasis_grain_page?"STASIS GRAIN SETUP":"STASIS FX SETUP");
            }else
#endif
            hp_row_turn(s);
        }
        else if(!glo&&!lay&&!kq&&!mom_down()&&!lock_held()&&cur_page()->graph==GR_HOMEEDIT){hp_editor_sync();hp_edit_row=clamp((int32_t)hp_edit_row+s,0,hp.track[song.sel].count-1);ui.force=1;}
        else
#endif
        if (!glo && sel_mode() >= SEL_MODW) {  /* MENU > SELECT MODW / VEL (1.5.6, #84): it plays */
            sel_play(sel_mode(), s);
        } else if (!glo && sel_mode() == SEL_PAGE) {   /* MENU > SELECT PAGE (1.5.5, #188): the pages, a detent
                                                         * each (ui.c page_turn); the tempo is GLO + SELECT, CLOCK's
                                                         * KNOB 1 and TAP. Not while a layer's button is down or
                                                         * letting go, LFO is held (MOMENTARY) or steps are held */
            for (k = (uint32_t)(s > 0 ? s : -s); k && !lay && !kq && !mom_down() && !lock_held(); k--)
                page_turn(s);
        } else if (glo || !(ui_prefs & PREF_BPM_LOCK)) {
            song.g[G_BPM] = (int16_t)clamp(song.g[G_BPM] + accel(EN_SELECT, s, 200), GP[G_BPM].min, GP[G_BPM].max);
            ui.bpm_t = 40;                              /* the header's BPM lights up; no message over the header */
        } else {                                        /* MENU > BPM LOCK ON (#58): only with GLO held (and on HOME >
                                                         * CLOCK, GLO's F4 TAP); a turn burst says so once */
            if (!lock_ms || fm1_ms - lock_ms > 1000u)
                ui_message("BPM LOCKED");
            lock_ms = fm1_ms | 1u;
        }
    }
    for (k = 0; k < 4u && !kq; k++) {
        const page_t *pg = cur_page();
        int16_t *hv;
        uint64_t held;
        if ((s = panel_enc(EN_K1 + k)) == 0)
            continue;
#if UXL_LOOP_PAGE
        if (uxl_lp_here() && uxl_free()) {              /* the LOOP page's own four knobs */
            if (fm1_in.buttons & (1u << panel.btn[B_LFO]))
                ui.pg_down &= (uint16_t)~(1u << panel.btn[B_LFO]);
            uxl_cap_knob(k, s);
            continue;
        }
#endif
#if FXA_SHM_PAGES
        /* No raw lock, edit or momentary side effect from ROUTE K4. */
        if(!UXL_PLAY&&!ui.home){
            unsigned id=255u;
            const param_desc_t *typed=fx_arch_ui_desc(pg,k,&id);
            if(fx_arch_ui_page(pg)&&!typed&&!fx_arch_ui_raw_slot(pg,k))continue;
            if(typed){
                if(lock_held()){ui_message("NO LOCK FOR THIS KNOB");continue;}
                ui.hot_col=(uint8_t)k;ui.hot_t=40u;
            }
        }
        if(UXL_PLAY&&uxl.area==UXL_SPACE&&uxl_group_now()==4u){
            if(!fx_mode_slot(fx_mode_of(song.g[G_RTYPE]),k))continue;
            if(k==1u&&lock_held()){ui_message("NO LOCK FOR THIS KNOB");continue;}
        }
        if(UXL_PLAY&&uxl.area==UXL_SPACE&&
           (uxl_effective_shared_id()==UXL_SHARED_SHIMMER||uxl_effective_shared_id()==UXL_SHARED_SHM_ROUTE||uxl_effective_shared_id()==UXL_SHARED_HALL)){
            if(uxl_effective_shared_id()!=UXL_SHARED_SHIMMER&&k==3u)continue;
            if(lock_held()){ui_message("NO LOCK FOR THIS KNOB");continue;}
        }
#endif
#if CARAVEL_UX_LAYERS && CARAVEL_UX_SHARED_PAGES
        /* PLAY can retain a BUILD STEP page. New MOVE adapters do not
         * inherit its lock target, especially a selector or blank slot. */
        if(UXL_PLAY&&(uxl_move_shared_body(uxl_effective_shared_id())
#if CARAVEL_UX_EVOLVE
            ||uxl_ev_group()>=0
#endif
            )&&lock_held()){
            ui_message("NO LOCK FOR THIS KNOB");continue;
        }
#endif
        if (!UXL_PLAY && (fm1_in.buttons & (1u << panel.btn[B_ENV])))
            ui.pg_down &= (uint16_t)~(1u << panel.btn[B_ENV]); /* ENV + turn: release keeps this page */
        if (mom_down() || (UXL_PLAY && (fm1_in.buttons & (1u << panel.btn[B_LFO]))))   /* (LFO + a knob, MOMENTARY or not: LFO's release opens no page) */
            ui.pg_down &= (uint16_t)~(1u << panel.btn[B_LFO]);
#if CARAVEL_UX_LAYERS && CARAVEL_UX_SHARED_PAGES && CARAVEL_UX_EVOLVE
        if(!uxl.play&&uxl.inter){uxl_inter_knob(k,s);continue;}
#endif
        if ((held = lock_held()) != 0u) {               /* a step held on STEP: KNOB k locks (parameter locks) */
            lock_turn(k, s, held);
            ui.hot_col = (uint8_t)k;
            ui.hot_t = 40;
            continue;
        }
        if (!UXL_PLAY && mom_down() && mom_turn(k, s)) {   /* MOMENTARY: LFO held (no automation, no undo) */
            ui.hot_col = (uint8_t)k;
            ui.hot_t = 40;
            continue;
        }
#if CARAVEL_UX_LAYERS
#if CARAVEL_UX_EVOLVE
        if (!uxl.play && uxl.inter) {                   /* BUILD, INTERACT: a knob puts its parameter into the set or out of it */
            uxl_inter_knob(k, s);
            continue;
        }
#endif
        if (uxl.play) {                                 /* PLAY: the four arcs of the area shown */
            uxl_knob(k, s);
            continue;
        }
        if (!ui.home && uxl_env_reset_held()) {         /* BUILD: ENV held + knob resets the parameter */
            hp_ref_t rr;
            if (uxl_inter_ref(k, &rr)) uxl_env_reset(k, rr);
            else if (!(uxl_rst_done & (1u << k))) { uxl_rst_done |= (uint8_t)(1u << k); ui.pg_down &= (uint16_t)~(1u << panel.btn[B_ENV]); ui_message("NO RESET HERE"); }
            continue;
        }
        if (ui.home) {                                  /* BUILD's overview: K1..K4 are the levels of T1..T4 */
            uxl_overview_knob(k, s);
            continue;
        }
#endif
        if (ui.home || pg->scope == SC_STEP || pg->scope == SC_TRK || page_desc(pg, k, &hv) ||
#if CARAVEL_UX_LAYERS && CARAVEL_UX_SHARED_PAGES && CARAVEL_UX_EVOLVE
            (lfo2_page(pg->graph) && lfo2_desc(lfo2_page_target(pg->graph, k))) ||
#endif
            ((pg->graph == GR_USER || pg->graph == GR_MOD || pg->graph == GR_PATS) && k == 0u)
            || pg->graph == GR_SONG || (pg->graph == GR_SLICES && k < 2u)) {   /* (not an empty
                                                                                                          * column) */
            ui.hot_col = (uint8_t)k;
            ui.hot_t = 40;
        }
        if (ui.home) {
#if CARAVEL_ACTION_BANKS
            if(action_enabled && action_setup && action_capture_mask){
                action_setup_turn(k,s);
                continue;
            }
#endif
#if FELUCCA_HOME_PERF
            hp_turn(k,s,0); continue;
#endif
#if FELUCCA_PAIR_MORPH
#if !FELUCCA_HOME_PERF
            if (ep.on) { pair_ui_home_knob(k,s); continue; }
#endif
#endif
            int16_t *vp;
            const param_desc_t *d = home_param(k, &vp);
            *vp = (int16_t)param_turn(d, *vp, accel(EN_K1 + k, s, d->fmt == F_ENUM ? 0 : d->max - d->min));
            motion_capture(home_trk(k), (uint32_t)(vp - home_trk(k)->p), *vp);   /* (LEVELS: that track's, as MIXER) */
            ml_knob(home_trk(k), (uint32_t)(vp - home_trk(k)->p));
        } else {
            edit_param(k, s);
        }
    }
    ui_notices();
}

/* ---------------------------------------------------- panel setup --- */
/* 30 s without input: give up and keep the old table (a stuck key cannot hang the boot). A piano key cancels at
 * any time: the keys are not part of what is taught, so one works whatever the buttons' table says */
#define SETUP_IDLE_MS 30000u
#define SETUP_GIVE_UP(t0) (fm1_ms - (t0) > SETUP_IDLE_MS || fm1_in.notes != 0u)
static void setup_title(void)
{
    lcd_fill(0, 0, 240, 240, T_BG);
    {   /* the title with its icon (the menu row's), centred together; M from y 8 as before */
        const char *t = "HARDWARE CALIBRATION";
        int32_t x = (240 - (16 + 6 + text_w(&AF_M, t))) / 2;
        cv_begin(240, 24, T_BG);
        GFX_HOOK_ALIGN(0, 0, 240, 0, AL_H | AL_N(2), "calibration title centred");
        GFX_HOOK_ALIGN(0, HEAD_MY + AF_M_CAP_Y, 0, HEAD_MY + AF_M_CAP_Y + AF_M_CAP_H, AL_V | AL_PASS,
                       "header icon on its title's line");
        cv_icon_mid(x, 12, 16, ICON_X_DOCTOR, T_THEME, T_BG);
        cv_text(x + 22, HEAD_MY, &AF_M, t, T_TEXT);
        cv_blit(0, 5);
    }
    draw_text_box(0, 32, 240, &AF_S, "TEACH EACH BUTTON AND KNOB", T_MID, 1);
    lcd_fill(16, 56, 208, 1, T_LINE);
    draw_text_box(0, 206, 240, &AF_S, "ANY KEY: CANCEL", T_DIM, 1);
}
static void setup_show(const char *what, const char *name)     /* "PRESS" / "TURN RIGHT", the control */
{
    draw_text_box(0, 80, 240, &AF_S, what, T_MID, 1);
    draw_text_box(0, 100, 240, &AF_L, name, T_THEME, 1);
}
static void panel_setup(void)
{
    uint32_t i, used = 0, t0 = fm1_ms;
    const panel_t old = panel;
    setup_title();
    while (fm1_in.buttons) {                             /* wait for OCT-/OCT+ release */
        fm1_wdt_feed();
        if (SETUP_GIVE_UP(t0))
            goto timeout;
    }
    fm1_input_edges(0);
    for (i = 0; i < NB; i++) {
        uint32_t p = 0, id;
        setup_show("PRESS", B_NAME[i]);
        t0 = fm1_ms;
        while (!(p & ~used)) {
            fm1_wdt_feed();
            p |= fm1_input_edges(0);
            if (SETUP_GIVE_UP(t0))
                goto timeout;
        }
        for (id = 0; id < 14u; id++)
            if (((p & ~used) >> id) & 1u)
                break;
        panel.btn[i] = (uint8_t)id;
        used |= 1u << id;
    }
    used = 0;
    for (i = 0; i < NE; i++) {
        uint32_t e;
        int32_t st = 0;
        setup_show("TURN RIGHT", E_NAME[i]);
        for (e = 0; e < 7u; e++)
            fm1_enc_take(e);
        t0 = fm1_ms;
        for (;;) {
            fm1_wdt_feed();
            if (SETUP_GIVE_UP(t0))
                goto timeout;
            for (e = 0; e < 7u; e++)
                if (!((used >> e) & 1u) && (st = fm1_enc_take(e)) != 0)
                    break;
            if (e < 7u)
                break;
        }
        panel.enc[i] = (uint8_t)e;
        panel.dir[i] = (int8_t)(st > 0 ? 1 : -1);
        used |= 1u << e;
        fm1_delay_ms(300);
        fm1_enc_take(e);
    }
    panel.magic = PANEL_MAGIC;
    lcd_fill(0, 0, 240, 240, T_BG);
    ui.force = 1;
    return;
timeout:
    panel = old;
    lcd_fill(0, 0, 240, 240, T_BG);
    ui.force = 1;
    ui_message("SETUP CANCELLED");
}



