/* SPDX-License-Identifier: GPL-3.0-only
 * Adapted from MIDI control contribution by ChanceTheMaker (2026).
 * Copyright (C) 2026 Leo Kuroshita (@kurogedelic), Hügelton Instruments */
/* Shared USB/TRS channel controls. Included by seq.c after its input helpers.
 * USB and TRS intentionally share channel state, matching the existing routing.
 * A synth part has one live bend/wheel state; channels assigned to the same part
 * share it (last controller wins). Drum hits ignore bend and sustain. CC1 keeps the existing matrix routing. */
typedef struct {
    int16_t bend;                           /* signed 14-bit value, zero = centre */
    uint8_t wheel, pedal, targets;
    uint8_t owned[NTRK];                    /* held/pedal notes per track, at most 128 per channel */
    uint8_t ready, semis, cents;
    uint8_t rpn_msb, rpn_lsb;
} midi_channel_t;
static midi_channel_t midi_ch[16];
/* Per channel and note, four bits (half the RAM of a byte each): track + 1 in bits 0..2 (1..4), and bit 3: key
 * released, held by its channel's pedal. midi_note_get / midi_note_set speak the old byte form: the id in the low
 * seven bits, MIDI_PEDAL_NOTE for the pedal flag. */
static uint8_t midi_sel_on[16][64];
#define midi_notes midi_sel_on                /* (tests clear it whole) */
static uint16_t midi_owners[NTRK];           /* avoids rescanning all 2048 entries for CC123 */
#define MIDI_PEDAL_NOTE 0x80u
_Static_assert(NTRK <= 7u, "a track id (track + 1) must fit three bits");
static uint32_t midi_note_get(uint32_t ch, uint32_t note)
{
    uint32_t v = (uint32_t)(midi_sel_on[ch][note >> 1] >> ((note & 1u) * 4u)) & 15u;
    return (v & 7u) | ((v & 8u) << 4);
}
static void midi_note_set(uint32_t ch, uint32_t note, uint32_t v)
{
    uint32_t sh = (note & 1u) * 4u, n = (v & 7u) | ((v & MIDI_PEDAL_NOTE) >> 4);
    midi_sel_on[ch][note >> 1] = (uint8_t)((midi_sel_on[ch][note >> 1] & ~(15u << sh)) | (n << sh));
}

static midi_channel_t *midi_channel(uint32_t ch)
{
    midi_channel_t *c = &midi_ch[ch];
    if (!c->ready) {
        c->semis = 2;
        c->rpn_msb = c->rpn_lsb = 127;
        c->ready = 1;
    }
    return c;
}

static uint32_t midi_targets(uint32_t ch)
{
    return midi_channel(ch)->targets | (1u << trk_index(midi_track(ch)));
}

static void midi_expression(track_t *t, const midi_channel_t *c)
{
    int32_t range = ((int32_t)c->semis * 100 + c->cents) * 256 / 100;
    if (drum_track(t))
        return;
    midi_bend_target[trk_index(t)] = (int32_t)c->bend * range / (c->bend < 0 ? 8192 : 8191);
}

static void midi_expression_channel(uint32_t ch)
{
    uint32_t i, mask = midi_targets(ch);
    for (i = 0; i < NPART; i++)
        if (mask & (1u << i))
            midi_expression(&trk[i], midi_channel(ch));
}

/* a MIDI note of track t sounds note: one played as itself, or a tone of one played as a chord (chord.c) */
static int midi_note_held(const track_t *t, uint32_t note)
{
    uint32_t ch, id = trk_index(t) + 1u;
    for (ch = 0; ch < 16u; ch++)
        if ((midi_note_get(ch, note) & 0x7Fu) == id && !mchord_of(ch, note, id))
            return 1;
    return mchord_held(id, note);
}

/* a key held on track t sounds note (the key's own note, or a tone of its chord) */
static int midi_local_held(const track_t *t, uint32_t note)
{
    uint32_t k, i;
    for (k = 0; k < 27u; k++)
        if (kb_chn[k] && kb_live[k] && kb_trk[k] == trk_index(t))
            for (i = 0; i < kb_chn[k]; i++)
                if (kb_chord[k][i] == note)
                    return 1;
    return 0;
}

/* a MIDI note or a key holds something on track t (LATCH NEW: a press with none starts a new set) */
static int midi_any_held(const track_t *t)
{
    uint32_t k;
    if (midi_owners[trk_index(t)])
        return 1;
    for (k = 0; k < 27u; k++)
        if (kb_chn[k] && kb_live[k] && kb_trk[k] == trk_index(t))
            return 1;
    return 0;
}

static void midi_release(uint32_t ch, uint32_t note)
{
    uint32_t id = midi_note_get(ch, note) & 0x7Fu;
    midi_note_set(ch, note, 0);
    if (id) {
        midi_owners[id - 1u]--;
        if (!--midi_ch[ch].owned[id - 1u])
            midi_ch[ch].targets &= (uint8_t)~(1u << (id - 1u));
    }
    if (id) {
        cap_put(id-1u,note,0);            /* raw release, before mapped pitches; also repeated notes/CC cleanup */
        mchord_t *m = mchord_of(ch, note, id);
        uint8_t nn[CHORD_MAX];
        uint32_t n = 1, i;
        nn[0] = (uint8_t)note;
        if (m) {                                  /* a chord: exactly the notes it started */
            n = m->n;
            for (i = 0; i < n; i++)
                nn[i] = m->note[i];
            m->id = 0;
        }
        latch_bus_release(&trk[id - 1u], nn, n);
        for (i = 0; i < n; i++)
            if (!midi_local_held(&trk[id - 1u], nn[i]))
                input_off(&trk[id - 1u], nn[i]);  /* input_off also checks other MIDI owners */
    }
    if (id)
        chord_live_sync(id - 1u);
}

/* a MIDI note-on (ch, note) of track t: its chord (chord.c) or the note alone. A note another key or MIDI
 * note holds already sounds: not started again */
static void midi_play(track_t *t, uint32_t ch, uint32_t note, uint32_t vel)
{
    uint8_t nn[CHORD_MAX];
    uint32_t src = note;                           /* the MIDI key: release identity, never the snapped note */
    if (!harm_raw() && harmony_on && harmony_follow[trk_index(t)] && t->p[P_CHRD] != CH_BUS && !chord_kit(t))
        note = harmony_snap(t, note);              /* live MIDI notes follow HARMONY */
    ext_cfg_t ec = ext_cfg(t);                     /* SOURCE / EXT / OCT once: the build and 'mapped' agree */
    ext_from_midi = 1;
    uint32_t n = chord_build_c(t, &ec, note, nn), i, f = 0, eat;
    ext_from_midi = 0;
    uint8_t mapped = (uint8_t)(n > 1u || (n && nn[0] != src) || ext_is_on(t, &ec));   /* (CHORD EXT: always: with no note (WAIT, empty) the release must not fall back to the raw key and cut a same-pitch voice another source holds) */
    if (mapped)
        for (f = 0; f < MCHORD_N && mchord[f].id; f++)
            ;
    if (mapped && f == MCHORD_N) {                 /* no mapping room: fall back to the original single key, so the
                                                    * sounded note and its release identity agree (never write mchord[24]) */
        n = 1;
        nn[0] = (uint8_t)src;
        mapped = 0;
    }
    eat = (uint32_t)latch_press(t, nn, n);        /* LATCH STACK: the note again ends its latched notes */
    for (i = 0; i < n; i++)
        if (!eat && !midi_note_held(t, nn[i]) && !midi_local_held(t, nn[i]))
            input_on(t, nn[i], vel);
    if (mapped) {
        mchord_t *m = &mchord[f];
        m->ch = (uint8_t)ch;
        m->src = (uint8_t)src;
        m->n = (uint8_t)n;
        for (i = 0; i < n; i++)
            m->note[i] = nn[i];
        m->id = (uint8_t)(trk_index(t) + 1u);
    }
}

static void midi_note_event(uint32_t ch, uint32_t note, uint32_t vel)
{
    midi_channel_t *c = midi_channel(ch);
    uint32_t id = midi_note_get(ch, note) & 0x7Fu;
    if (vel) {
        track_t *t = midi_track(ch);
        /* Repeated notes replace the previous press, including a pedal-held one. */
        if (id)
            midi_release(ch, note);
        midi_expression(t, c);
        if (t != TSEL)
            midi_hint = (uint8_t)(trk_index(t) + 1u);
        midi_seen |= (uint8_t)(1u << trk_index(t));   /* (1.5.5: only noted; the UI does the rest) */
        c->targets |= (uint8_t)(1u << trk_index(t));
        cap_put(trk_index(t),note,vel); /* raw MIDI key, before HARMONY/CHRD */
        midi_play(t, ch, note, vel);
        midi_note_set(ch, note, trk_index(t) + 1u);
        midi_owners[trk_index(t)]++;
        c->owned[trk_index(t)]++;
    } else if (id) {
        cap_put(id-1u,note,0);            /* physical note-off, even while the pedal sustains */
        if (c->pedal && !drum_track(&trk[id - 1u]))
            midi_note_set(ch, note, midi_note_get(ch, note) | MIDI_PEDAL_NOTE);
        else
            midi_release(ch, note);
    }
}

static void midi_pedal_up(uint32_t ch)
{
    uint32_t note;
    midi_channel(ch)->pedal = 0;
    for (note = 0; note < 128u; note++)
        if (midi_note_get(ch, note) & MIDI_PEDAL_NOTE)
            midi_release(ch, note);
}

/* Preset/project panic and CC120 must discard ownership so a later pedal-up
 * or note-off cannot release notes subsequently started on another patch. */
static void __attribute__((noinline)) midi_forget_track(uint32_t track)
{
    uint32_t ch, note;
    for (ch = 0; ch < 16u; ch++) {
        if (!(midi_ch[ch].targets & (1u << track)))
            continue;
        for (note = 0; note < 128u; note++)
            if ((midi_note_get(ch, note) & 0x7Fu) == track + 1u)
                midi_note_set(ch, note, 0);
        midi_ch[ch].targets &= (uint8_t)~(1u << track);
        midi_ch[ch].owned[track] = 0;
    }
    midi_owners[track] = 0;
    ext_midi_forget_track(track);
    mchord_forget(track);
    chord_live_sync(track);
    midi_bend_q8[track] = midi_bend_target[track] = 0;
}

static void midi_silence_track(uint32_t track)
{
    track_t *t = &trk[track];
    uint32_t i;
    trk_all_off(t);
    latch_forget(track);
    t->nheld = t->arp_phys = t->rh_n = 0;
    arp_forget(t);
    t->seq_n = t->seq_hold = t->slide_glide = 0;
    for (i = 0; i < NVOICE; i++)
        if (t->v[i].active)
            voice_kill(&t->v[i]);             /* one-block fade, regardless of RELEASE */
    sl[track].rec = sl[track].loop = 0;       /* do not keep replaying captured sound */
    midi_forget_track(track);
    chord_panic(track);
    chord_live_sync(track);
}

static int midi_track_held(uint32_t track)
{
    uint32_t k;
    if (midi_owners[track])
        return 1;
    for (k = 0; k < 27u; k++)
        if ((fm1_in.notes & (1u << k)) && kb_trk[k] == track)
            return 1;
    return 0;
}

/* The standard CC map (#103): always on, these CCs only, on the track the channel plays (ROUT as notes). A CC
 * sets its parameter as a knob would, 0..127 over the parameter's range (64: the middle of a bipolar one), and
 * AUTOMATION records it as a knob move (motion_capture: the selected track, armed and playing). CC74 / CC71 are
 * the engine's own brightness / resonance (MIDI_CC_ENG); an engine without one ignores them. CC121 resets none
 * of them (RP-015: they are the sound's) */
#define MCC_CUT 0xFEu
#define MCC_RES 0xFFu
static const uint8_t MIDI_CC_MAP[][2] = {
    {5, P_GLIDE}, {7, P_LEVEL}, {10, P_PAN}, {71, MCC_RES}, {72, P_REL}, {73, P_ATK}, {74, MCC_CUT}, {75, P_DEC},
    {91, P_REV}, {93, P_CHOR}, {94, P_DLY},
};
/* per engine (ENGINES[] order): CC74's E index + 1 in the high nibble, CC71's in the low one, 0 = none */
static const uint8_t MIDI_CC_ENG[NENGINES] = {
    0x56, 0x00, 0x30, 0x80, 0x50, 0x07, 0x67, 0x00,   /* ANALOG CUT RES, -, PHASE DCW, LOFI TONE, SAMPLE CUT, VOICE Q,
                                                       * TRIO CUT RES, WHEEL - */
    0x80, 0x30, 0x30, 0x34, 0x30,                     /* GRAIN TONE, PHYS BRIT, DRUM TONE, NOISE FREQ RES, FM6 MLVL */
    FELUCCA_SLICE ? 0x80 : 0,                         /* reserved SLICE TONE slot */
    0x56, 0x56,                                      /* SEM and HADES CUT/RES */
    0x00,                                            /* DRONE: none (as before) */
    0x30,                                            /* ENSEMBLE: CC74 TONE (E2) */
};
/* a CC sets parameter id of track t as a knob would: 0..127 over its range */
static void midi_cc_set(track_t *t, uint32_t id, uint32_t value)
{
    const param_desc_t *d = track_desc(t, id);
    d = drone_automated_desc(eng_idx(t->eng_req), id, t->p[id], d);
    int32_t v = d->min + ((int32_t)value * (d->max - d->min) + 63) / 127;
#if FELUCCA_HOME_PERF
    hp_midi_touch(HP_TRACK, (uint32_t)(t - trk), id);   /* the controller owns it until a running morph ends */
#endif
    if (d->max <= d->min || t->p[id] == v)
        return;
    t->p[id] = (int16_t)v;
    (void)motion_capture(t, id, (int16_t)v);
}
/* MIDI LEARN (1.5, Discussion #170): up to ML_N CCs, each set to one parameter of one track, whatever channel it
 * comes on (a channel ROUT ignores stays ignored) and whichever track that channel plays. Kept with the settings in
 * the 32 bytes of ml_base (PER8; older PER7 data migrates from favorites row 14),
 * an entry two bytes, as a 16-bit value LSB first: bits 0..6 the CC, 7..8 the track, 9..15 the parameter's code, 0 =
 * an empty entry: a common parameter its P_* id + 1 (1 .. ML_E0 - 1: their ids never move, new ones go before P_E0),
 * an engine parameter ML_E0 + k for P_E0 + k (P_E0 moves when common ones are added). A learned CC no longer reaches
 * the standard map (#103) on any channel: the controller is the user's now. The CCs with a meaning of their own
 * (midi_control's cases, CC0 / 32 bank select, CC11 EXPR, CC96 / 97 data increment, CC120..127) are never learned. The UI
 * (midi_learn.c) writes the entries with the interrupts off; ml_arm / ml_heard hand a CC heard while learning to it */
#define ML_LEGACY_N 16u
#define ML_N (ML_LEGACY_N + ML_EXTRA_N)
#define ML_E0 120u
typedef char ml_ids_fit[P_E0 < ML_E0 && P_COUNT - P_E0 == 8 ? 1 : -1];
static uint8_t *const ml_tab;               /* ml_base (midi_learn.c: a build without the UI, none) */
static volatile uint8_t *const ml_io;       /* ui.ml.io (midi_learn.c; not globals here: the ISR's data keeps its layout) */
#define ml_arm (ml_io[0])                   /* the UI waits for a CC (MIDI LEARN with a parameter picked) */
#define ml_heard (ml_io[1])                 /* .. the CC that came meanwhile, + 1 (0 none) */
static uint32_t ml_id(uint32_t code)        /* an entry's code -> P_* id, P_COUNT: none this firmware knows */
{
    if (virtual_target(code)) return code;
    return code >= ML_E0 && code < 128u ? P_E0 + code - ML_E0 : code && code <= P_E0 ? code - 1u : P_COUNT;
}
static int ml_free_cc(uint32_t cc)          /* (CC1 6 38 64 98..101 120..127: midi_control's own) */
{
    return cc && cc < 120u && cc != 1u && cc != 6u && cc != 11u && cc != 32u && cc != 38u && cc != 64u &&
           (cc < 96u || cc > 101u);
}
/* 1: cc is learned (set here) or taken by MIDI LEARN waiting for one */
static int __attribute__((noinline)) midi_learned(uint32_t cc, uint32_t value)
{
    uint32_t i, e, id, hit = 0;
    if (!ml_tab || !ml_free_cc(cc))
        return 0;
    if (ml_arm) {
        if (!ml_heard)
            ml_heard = (uint8_t)(cc + 1u);
        return 1;
    }
    for (i = 0; i < ML_N; i++) {
        e = i < ML_LEGACY_N ? ml_tab[2u * i] | (uint32_t)ml_tab[2u * i + 1u] << 8 : ml_extra[i - ML_LEGACY_N];
        if (i < ML_LEGACY_N && e >> 9 == 119u && virtual_target(ml_virtual[i])) e = (e & 511u) | (uint32_t)ml_virtual[i] << 9;
        if ((e >> 9) && (e & 127u) == cc) {
            id = ml_id(e >> 9);
#if FELUCCA_HOME_PERF
            if (hp_virtual(id)) hp_midi(&trk[(e >> 7) & 3u],id,value);
            else
#endif
            if (lfo2_target(id)) {
                uint32_t k = (e >> 7) & 3u;
                const param_desc_t *d = lfo2_desc(id);
#if FELUCCA_HOME_PERF
                hp_midi_touch(HP_LFO2, k, id);
#endif
                lfo2_set(k, id, d->min + ((int32_t)value * (d->max - d->min) + 63) / 127);
            } else if (id < P_COUNT) midi_cc_set(&trk[(e >> 7) & 3u], id, value);
            hit = 1;
        }
    }
    return hit;
}

static void __attribute__((noinline)) midi_cc_map(track_t *t, uint32_t cc, uint32_t value)
{
    uint32_t i, id = 0xFFFFu, e;
    if (midi_learned(cc, value))                /* (a learned CC is the user's: not the map's) */
        return;
    for (i = 0; i < NELEM(MIDI_CC_MAP); i++)
        if (MIDI_CC_MAP[i][0] == cc)
            id = MIDI_CC_MAP[i][1];
    if (id >= MCC_CUT) {
        if (id == 0xFFFFu)
            return;
        e = MIDI_CC_ENG[eng_idx(t->eng_req)] >> (id == MCC_CUT ? 4 : 0) & 15u;
        if (!e)
            return;
        id = P_E0 + e - 1u;
    }
#if CARAVEL_STASIS2 && !FELUCCA_FM4
    id = wd_remap(t->p, id);                            /* a track in BALANCE (core.h P_FXM): CC 94 (DLY) moves WET, CC 91 (REV) moves MIX */
#endif
    midi_cc_set(t, id, value);
}

static void midi_control(uint32_t ch, uint32_t cc, uint32_t value)
{
    midi_channel_t *c = midi_channel(ch);
    uint32_t i, mask;
    switch (cc) {
    case 1:
        c->wheel = (uint8_t)value;
        break;
    case 120:                                      /* All Sound Off: ignores the pedal */
        mask = midi_targets(ch);
        for (i = 0; i < NTRK; i++)
            if (mask & (1u << i))
                midi_silence_track(i);
        break;
    case 123:                                      /* All Notes Off: normal releases, honours pedal */
        ext_midi_forget_channel(ch);
        mask = midi_targets(ch);
        for (i = 0; i < 128u; i++)
            if (midi_note_get(ch, i))
                midi_note_event(ch, i, 0);
        for (i = 0; i < NTRK; i++)
            if ((mask & (1u << i)) && !midi_track_held(i)) {
                trk_all_off(&trk[i]);
                latch_forget(i);
                chord_panic(i);
                chord_live_sync(i);
                trk[i].nheld = trk[i].arp_phys = trk[i].rh_n = 0;
                arp_forget(&trk[i]);
            }
        break;
    case 121:                                      /* Reset All Controllers, keep bend sensitivity */
        c->bend = 0;
        c->wheel = 0;
        c->rpn_msb = c->rpn_lsb = 127;
        midi_expression_channel(ch);
        midi_pedal_up(ch);
        break;
    case 64:
        if (value >= 64u)
            c->pedal = 1;
        else
            midi_pedal_up(ch);
        break;
    case 101: c->rpn_msb = (uint8_t)value; break;
    case 100: c->rpn_lsb = (uint8_t)value; break;
    case 99: case 98:                              /* NRPN selection cancels RPN data entry */
        c->rpn_msb = c->rpn_lsb = 127;
        break;
    case 6: case 38:
        if (!c->rpn_msb && !c->rpn_lsb) {           /* RPN 0: +/-0..24 semitones, 0..99 cents */
            if (cc == 6u)
                c->semis = (uint8_t)(value > 24u ? 24u : value);
            else
                c->cents = (uint8_t)(value > 99u ? 99u : value);
            midi_expression_channel(ch);
        }
        break;
    default:
        midi_cc_map(midi_track(ch), cc, value);
        break;
    }
}

/* ROUT CH1-4 listens to channels 1..4 only (1.2: CH5-8, CH9-12, CH13-16 to their four). A switch to a block from
 * SEL or another block (events_block, before the queue) lets go of what the other channels hold: their notes
 * released (also pedal-held ones), their pedal, bend, wheel and RPN selection reset, so no note can hang on a
 * channel that is no longer heard. Each part's bend then follows its own channel of the block. */
static void __attribute__((noinline)) midi_route_block(void)
{
    uint32_t ch, note;
    for (ch = 0; ch < 16u; ch++) {
        midi_channel_t *c = midi_channel(ch);
        if (midi_in_block(ch)) {
            midi_expression(midi_track(ch), c);
            continue;
        }
        ext_midi_forget_channel(ch);
        for (note = 0; note < 128u; note++)
            if (midi_note_get(ch, note))
                midi_release(ch, note);
        c->pedal = c->wheel = 0;
        c->bend = 0;
        c->rpn_msb = c->rpn_lsb = 127;
    }
}

/* Program Change (1.5.1, #179 by renebohne): the track the channel plays (ROUT as for notes) takes program d1. Only
 * noted here, 0x80 | d1 per track (a later one before the main loop wins): a sound load is the main loop's work
 * (undo, motion, FM6's patch), never the audio ISR's. ui.mpc (ui.c; a build without the UI: none) */
static volatile uint8_t *const mpc_io;

/* Keep the occasional controller/panic dispatch outside the hot rendering loop. Channel voice messages only
 * (realtime and clock are handled in events_block, SysEx never reaches here). With ROUT CH1-4 channels
 * 5..16 are ignored entirely (with CH5-8 .. CH13-16 every channel outside the block): notes, bend, CCs (CC1/11/64, RPN, and the CC120/121/123 panic and reset),
 * channel aftertouch, Program Change, so they stay free for other instruments. */
static void __attribute__((noinline)) midi_event_source(uint32_t st, uint32_t ch, uint32_t d1, uint32_t d2, uint32_t source)
{
    if (song.g[G_ROUTE] != 1 && !midi_in_block(ch))
        return;
#if FELUCCA_PAIR_MORPH
    if (st == 0xB0u && d1 == 119u && pair_member(midi_track(ch))) {
#if FELUCCA_HOME_PERF
        if(midi_learned(d1,d2))return;
#endif
        ep.base = (int32_t)d2 * 32767 / 127;
        return;
    }
#endif
    if (st == 0x90u || st == 0x80u) {
        uint32_t vel = st == 0x90u ? d2 : 0u;
        if (!vel)
            harm_learn_note(d1, 0);
        else if (fm1_in.buttons & harm_learn_mask)      /* PROGRESSION, SEL held: the note is read and plays */
            harm_learn_note(d1, 1);
        if (source >= 1u && source <= EXT_PORTS) {
            uint32_t before = ext_phys_any(ch, d1);
            uint32_t same = ext_phys_get(source - 1u, ch, d1);
            if (vel) {
                uint32_t owner = trk_index(midi_track(ch)) + 1u;
                ext_midi_note(source, ch, d1, same ? owner : before ? before : owner);
                if (before && !same) return; /* another port already owns the sounding key */
            } else {
                ext_midi_note(source, ch, d1, 0u); /* NOTE ON velocity zero is a true physical release */
                /* STOP clears recognition inventory but can intentionally
                 * leave physical keys sounding; their later NoteOff still
                 * has to reach the pre-existing MIDI voice owner. */
                if (ext_phys_any(ch, d1) || (!same && before)) return;
                /* Release the sounding key only when its last physical owner ends. */
            }
        }
        midi_note_event(ch, d1, vel);
    }
    else if (st == 0xE0u) {
        midi_channel(ch)->bend = (int16_t)((int32_t)(d1 | (d2 << 7)) - 8192);
        midi_expression_channel(ch);
    } else if (st == 0xB0u) {
        mod_midi(midi_track(ch), st, d1, d2);
        midi_control(ch, d1, d2);
    } else if (st == 0xD0u)
        mod_midi(midi_track(ch), st, d1, d2);
    else if (st == 0xC0u && mpc_io)                /* Program Change: the main loop loads it (ui.c midi_pc_poll) */
        mpc_io[trk_index(midi_track(ch))] = (uint8_t)(0x80u | d1);
}


/* Retain the four-argument host/test API. The live queue calls the source-
 * aware variant with its actual USB/TRS ingress ID. */
static __attribute__((unused)) void midi_event(uint32_t st, uint32_t ch, uint32_t d1, uint32_t d2)
{
    midi_event_source(st, ch, d1, d2, 1u);
}
