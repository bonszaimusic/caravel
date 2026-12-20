/* SPDX-License-Identifier: GPL-3.0-only */
/* ENV DEST (FLT, PIT, SHP): what the active engine does with each signed amount. A pure read model for the UI: it changes no
 * stored value and sits outside the audio path (voice.c track_render passes m.envq15 * amount to pitch, cutoff and shape).
 * Source basis (the 2026-11 ENV destination notes): FLT and PIT reach every engine; SHP only some.
 *   NONE    no consumer for this destination in the active engine/wave: a configured amount has no effect
 *   COND    a consumer exists but needs a setting of its own (an active MORPH, a pulse wave, rough component ...)
 *   ACTIVE  a consumer that always reads it
 * The engine is the active renderer (t->engine); a pending switch (eng_req) changes nothing here until it has happened. */
#ifndef UI_ENV_DEST_H
#define UI_ENV_DEST_H
enum { UXL_ED_FLT, UXL_ED_PIT, UXL_ED_SHP };
enum { UXL_EDS_NONE, UXL_EDS_COND, UXL_EDS_ACTIVE };
static unsigned uxl_envdest_support(const track_t *t, unsigned dest)
{
    const uint32_t e = eng_idx(t->engine);
    if (ENGINES[e]->ownenv)                              /* the engine's own envelopes: the host envelope is 0 for every destination */
        return UXL_EDS_NONE;
    if (dest != UXL_ED_SHP)
        return UXL_EDS_ACTIVE;                           /* FLT (cutoff, BRIT, TONE) and PIT (pitch increments) have a consumer everywhere */
    if (e == ENGI_PHYS)
        return CARAVEL_PHYS_BBD && t->p[P_E0] >= 4 ? UXL_EDS_ACTIVE : /* BBD: the line against the oscillator, or FDBK */
               UXL_EDS_NONE;                             /* no m->shape read in phys_render or its sympathetic pitches */
    if (e == ENGI_SEM)                                   /* the shape is a pulse width, only for wave 3 (PWM) of either oscillator */
        return t->p[P_E0] == 3 || t->p[P_E1] == 3 ? UXL_EDS_ACTIVE : UXL_EDS_NONE;
    if (e == ENGI_HADES || e == ENGI_ENSEMBLE)
        return UXL_EDS_COND;                             /* pulse branch / rough component only */
    if (e == ENGI_DRONE)
        return UXL_EDS_ACTIVE;                           /* COUPLE */
    if (e == ENGI_NOISE)
        return UXL_EDS_ACTIVE;                           /* COLR (eng_noise_cv.c: SHP moves COLR, in every MODE) */
    switch (t->p[P_E0]) {                                /* ANALOG (and the retired ids that alias it): by wave */
    case 4: case 5: return UXL_EDS_ACTIVE;               /* PWM width, SYNC sweep */
    case 3: case 6: return UXL_EDS_NONE;                 /* SIN clamps the morph, SUB ignores the shape */
    default: return UXL_EDS_COND;                        /* SAW SQR TRI: only through an active MORPH */
    }
}
/* The marker: an amount is set but the engine cannot use it. Zero is neutral, never marked. */
static int uxl_envdest_noeffect(const track_t *t, unsigned dest)
{
    static const uint8_t ID[3] = {P_ED_FLT, P_ED_PIT, P_ED_SHP};
    return dest < 3u && t->p[ID[dest]] != 0 && uxl_envdest_support(t, dest) == UXL_EDS_NONE;
}
/* the same, by parameter id (the ENV DEST page's K1..K3); 0 for any other id */
static int uxl_envdest_noeffect_id(const track_t *t, unsigned id)
{
    return id == P_ED_FLT ? uxl_envdest_noeffect(t, UXL_ED_FLT) : id == P_ED_PIT ? uxl_envdest_noeffect(t, UXL_ED_PIT) :
           id == P_ED_SHP ? uxl_envdest_noeffect(t, UXL_ED_SHP) : 0;
}
/* SOUND (#56): a slot of the requested engine whose value is set but cannot be heard in the setting the engine is in. The same rule
 * as ENV DEST: the neutral value is never marked. Source: sem_render (a single-output filter TYPE ignores STATE, sem_osc takes the
 * shape only for wave PWM), hades_render (the pulse width only while the wave is PULSE); tests/sound56_native_test.c renders both.
 *   SEM STATE   (E6 above 0) while the filter TYPE is BP or HP        HADES PW (E1 off 64, the square) while the wave is OFF or SAW
 *   SEM SHP     (P_LD_SHP off 0) while neither oscillator is PWM
 * and the VOICE slots below */
static int uxl_sound_noeffect_id(const track_t *t, unsigned id)
{
    /* VOICE pages (every engine; voice.c voice_alloc, mono_play, mono stack): the amount is changed from its default, and the
     * setting leaves it nothing to act on. ALLOC picks a free voice for a POLY note without a glide (voice_alloc; with a glide the nearest voice is taken whatever ALLOC says), which
     * only sounds with an engine that carries state from one note to the next (engine_t.keep): PHYS and DRONE carry none, NOISE starts every note
     * afresh (noise_note_on seeds the voice from the note; its keep is for a retrigger of a sounding voice); DETUNE spreads the UNISON voices only, DRONE has one
     * voice; GLIDE MODE needs a glide; PRIORITY chooses among the held notes of a MONO, LEGATO or UNISON line (POLY plays them all). */
    if (id == P_ALLOC) return t->p[id] != 0 && (t->p[P_VOICE] != V_POLY || t->p[P_GLIDE] != 0 || !ENGINES[eng_idx(t->eng_req)]->keep || t->eng_req == ENGI_NOISE);
    if (id == P_DETUNE) return t->p[id] != 40 && (t->p[P_VOICE] != V_UNISON || t->eng_req == ENGI_DRONE);
    if (id == P_GLMODE) return t->p[id] != 0 && t->p[P_GLIDE] == 0;
    if (id == P_PRIO) return t->p[id] != 0 && t->p[P_VOICE] == V_POLY;
    if (t->eng_req == ENGI_SEM) {
        if (id == P_E0 + 6u) return t->p[id] != 0 && t->p[P_FTYPE] != 0;
        if (id == P_LD_SHP) return t->p[id] != 0 && t->p[P_E0] != 3 && t->p[P_E1] != 3;
    } else if (t->eng_req == ENGI_HADES && id == P_E0 + 1u) {
        return t->p[id] != 64 && t->p[P_E0] != 2;
    }
    return 0;
}
#endif
