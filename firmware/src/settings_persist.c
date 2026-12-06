/* SPDX-License-Identifier: GPL-3.0-only */
/* Shared PER4 layout: each feature updates only its own fields, preserving
 * the other feature's saved preferences when either is built independently.
 * PER1/PER2 are upstream; PER3 added bold; PER4 added favorites.
 * palette: UI_PAL_TAG + index; an old id (below 20, earlier firmware) is migrated on import.
 * bold: no longer used (one font weight); kept as it was saved, unless it holds the HOLD setting (panel.c).
 * zoom: no longer used (the large readout); kept as it was saved, unless it holds the LEDS setting (panel.c).
 * favorites.factory[15][28..31]: CLICK / CLICK LEVEL / COUNT-IN (1.1), STYLE, MENU's flags, the layers seen (bytes no
 * engine uses; 0 in older settings = every one's default); [15][27]: SCREEN OFF (1.1.5; 0 = 30 MIN, the default);
 * [15][26]: MENU > DISPLAY > HOME (1.3; 0 = SCOPE, 1 TRACKS, 2 LEVELS (1.5), ui.c ui_home_view);
 * [15][24]: MENU's 1.2 flags SCOPE MIX, STEP PREVIEW ON, CHORD ENTRY ADD (bits 0-2, ui.c ui_prefs2; 0 = the defaults),
 *   1.5 HELP ON (bit 3), 1.5.5 SELECT PAGE (bit 4; 0 = BPM, as before), 1.5.5 SCREEN WAKE PANEL (bit 5; 0 = +MIDI);
 *   1.6.1 2ND CORE ON (bit 7; 0 = OFF, one core, as before);
 * [15][13]: Custom flags: bit 0 CPU2 ON (default OFF), bit 1 EXT START BAR (default PULSE), bit 2 FX HOLD ON (default OFF: a factory
 *   preset load keeps the track's sends, ui.c load_kept);
 *   Custom keeps LIVE LOAD FULL in [15][24] bit 7, independently of upstream 1.6.1 CPU2 storage.
 * [15][10]: MENU > ANIM IDLE (1.2, Discussion #135, ui.c ui_idle: bit 0; 0 = off, ANIM as its bit in MENU's flags says);
 * [15][11]: PRESETS > LIST's category (1.2, Discussion #90, ui.c ui_lcat: 0 none = ALL / FAV as favorites.filter says);
 * [15][0..9], [12] (1.6, #244: CUSTOM, a palette of the user's: five RGB565 colours little endian, flags: ui.c ui_cpal); older
 * firmware keeps the bytes as saved and shows the built-in palette in persist_t.palette.
 * [15][14..23]: the FX layer's key map (1.2, ui_layer.c fx_keys: 16 white keys x 5 bits, perform.c perf_map_of; 0 = the
 * key's default, an unknown code too: kept as saved, a later firmware's effect survives a round trip here).
 * MENU's flags (ui.c PREF_*) are append-only bits whose 0 is the default: BPM LOCK (16) is clear in every older setting
 * = unlocked, LARGE (32) = OFF, RESTORE LAST OFF (128, 1.2) = ON, read as saved (nothing to migrate, so importing twice changes nothing). */
#include "voice_policy.h"
#include "engine_storage.h"
typedef struct {
    uint32_t magic, palette, lowcut, zoom;
    panel_t panel;
    uint32_t bold;
    struct { uint8_t factory[16][32]; uint32_t user, filter; } favorites;
#if FELUCCA_DRUMX
    uint32_t learn_extra[ML_EXTRA_N];
    uint16_t learn_virtual[16];
#endif
    uint32_t voice_allocation;                       /* PER6: device-wide AUTO / FIXED track caps */
    uint32_t engine_favorites[ENGINE_FAV_N];          /* PER7: engines 14..21, outside Learn/preferences */
    uint8_t learn_base[32];                         /* PER8: explicit legacy Learn entries */
#if CARAVEL_UX_SHARED_PAGES
    uint8_t play_sets[44];                          /* PER9: the four sets of PLAY pages (ui_play_sets.h pls_t); zero = factory */
#endif
} persist_t;
#if CARAVEL_UX_SHARED_PAGES
#define PERSIST_MAGIC 0x50455239u
#define PERSIST_OLD8_SIZE (sizeof(persist_t)-44u)    /* PER8: the same settings without the sets */
#define PERSIST_OLD7_SIZE (PERSIST_OLD8_SIZE-32u)
#else
#define PERSIST_MAGIC 0x50455238u
#define PERSIST_OLD7_SIZE (sizeof(persist_t)-32u)
#endif
#define PERSIST_PREENGINE_SIZE (PERSIST_OLD7_SIZE - ENGINE_FAV_N * sizeof(uint32_t))
#define PERSIST_PREVOICE_SIZE (PERSIST_PREENGINE_SIZE - sizeof(uint32_t))
#if FELUCCA_DRUMX
#define PERSIST_BASE_SIZE (PERSIST_PREVOICE_SIZE - ML_EXTRA_N * sizeof(uint32_t) - 16u * sizeof(uint16_t))
#else
#define PERSIST_BASE_SIZE PERSIST_PREVOICE_SIZE
#endif

/* Normalize in place; 1 = current, 2 = migrated, 0 = invalid. */
static int settings_import(persist_t *p, int n)
{
    int current = n == (int)sizeof *p && p->magic == PERSIST_MAGIC;
#if CARAVEL_UX_SHARED_PAGES
    if (n == (int)PERSIST_OLD8_SIZE && p->magic == 0x50455238u) {   /* PER8: the sets did not exist, zero is their factory content */
        memset(p->play_sets, 0, sizeof p->play_sets);
        p->magic = PERSIST_MAGIC; current = 1; n = (int)sizeof *p;
    }
#endif
    int old7 = n == (int)PERSIST_OLD7_SIZE && p->magic == 0x50455237u;
    if (old7) {
        memcpy(p->learn_base, p->favorites.factory[14], sizeof p->learn_base);
        /* E73: clear favorites once, retain the device preferences in row 15. */
        memset(p->favorites.factory,0,15u*32u);p->favorites.user=p->favorites.filter=0;
        memset(p->engine_favorites,0,sizeof p->engine_favorites);
        p->magic=PERSIST_MAGIC;current=1;
#if CARAVEL_UX_SHARED_PAGES
        memset(p->play_sets, 0, sizeof p->play_sets);
#endif
    }
    if (!current) return 0; /* no older settings migration in FORMAT 2 */
    memcpy(ml_base,p->learn_base,sizeof ml_base);
    int old6 = n == (int)PERSIST_PREENGINE_SIZE && p->magic == 0x50455236u;
    int old3 = (n == (int)(PERSIST_BASE_SIZE - sizeof p->favorites) || n == (int)(sizeof *p - sizeof p->favorites)) && p->magic == 0x50455233u;
    int old2 = (n == (int)(PERSIST_BASE_SIZE - sizeof p->favorites - sizeof p->bold) || n == (int)(sizeof *p - sizeof p->favorites - sizeof p->bold)) && p->magic == 0x50455232u;
    int old1 = n == (int)(8u + sizeof(panel_t)) && p->magic == 0x50455231u;
    int old4 = n == (int)PERSIST_BASE_SIZE && p->magic == 0x50455234u;
#if FELUCCA_DRUMX
    int old5 = n == (int)PERSIST_PREVOICE_SIZE && p->magic == 0x50455235u;
    if (!(current || old6 || old5 || old4 || old3 || old2 || old1)) return 0;
    if (!(current || old6 || old5)) { memset(p->learn_extra, 0, sizeof p->learn_extra); memset(p->learn_virtual, 0, sizeof p->learn_virtual); }
    memcpy(ml_virtual, p->learn_virtual, sizeof ml_virtual);
    for (uint32_t i = 0; i < 16u; i++) if (!virtual_target(ml_virtual[i])) ml_virtual[i] = p->learn_virtual[i] = 0;
    memcpy(ml_extra, p->learn_extra, sizeof ml_extra);
    for (uint32_t i = 0; i < ML_EXTRA_N; i++) {
        uint32_t e = ml_extra[i], code = e >> 9;
        if (e && (!ml_free_cc(e & 127u) || !(code > 0u && (ml_id(code) < P_COUNT || virtual_target(code)))))
            ml_extra[i] = p->learn_extra[i] = 0;
    }
#else
    if (!(current || old6 || old4 || old3 || old2 || old1)) return 0;
#endif
    if (!current) {
        memset(p->engine_favorites, 0, sizeof p->engine_favorites);
        if (old6) {
            /* Custom20 put SEM favorites in the idle-animation byte. Preserve
             * all favorite bits and the existing idle bit; bit 0 is ambiguous.
             * Older PER1..5 predate SEM and must not invent a favorite. */
            p->engine_favorites[0] = p->favorites.factory[15][10];
            p->favorites.factory[15][10] &= 1u;
        }
    }
    p->voice_allocation = (current || old6) ? voice_policy_normalize(p->voice_allocation) : 0u;
    voice_policy = p->voice_allocation;
    if (old1) {
        panel_t old;
        memcpy(&old, (uint8_t *)p + 8, sizeof old);
        p->panel = old;
        p->lowcut = p->zoom = 0;
    }
    if (old1 || old2) p->bold = 0;
#if FELUCCA_DRUMX
    if (!(current || old6 || old5 || old4)) memset(&p->favorites, 0, sizeof p->favorites);
#else
    if (!(current || old6 || old4)) memset(&p->favorites, 0, sizeof p->favorites);
#endif
    if (p->favorites.factory[15][29] > 1u)        /* STYLE (ui.c ui_style): 2, the retired PIXEL = LINE; unknown = FLAT */
        p->favorites.factory[15][29] = p->favorites.factory[15][29] == 2u ? 1u : 0u;
    {   /* CLICK, CLICK LEVEL, COUNT-IN (ui.c ui_rec_prefs): two bits each, 3 is no value: the default (0) */
        uint32_t b = p->favorites.factory[15][28], f;
        for (f = 0; f < 3u; f++)
            if (((b >> (2u * f)) & 3u) == 3u)
                b &= ~(3u << (2u * f));
        p->favorites.factory[15][28] = (uint8_t)b;
    }
    if (p->favorites.factory[15][27] > 7u)         /* SCREEN OFF (1.1.5, ui.c SCR_CODE): unknown = 0 (NEVER since 1.1.5.1) */
        p->favorites.factory[15][27] = 0;
    if (p->favorites.factory[15][11] > 8u)         /* PRESETS LIST's category (1.2, ui.c ui_lcat, CAT_*): unknown = none */
        p->favorites.factory[15][11] = 0;
    /* [15][26] HOME (1.3, ui.c ui_home_view): kept as saved; a value this firmware does not know draws SCOPE */
    {   /* CUSTOM (1.6, #244, favorites.c ui_cpal): [15][0..9] five RGB565 colours, [12] bit 0 stored, bit 1 in use. Anything else
         * in [12], or colours without the stored flag: none (zero). The colours themselves are whatever the user chose */
        uint8_t *f = p->favorites.factory[15];
        f[12] &= 3u;
        if (!(f[12] & 1u)) {
            memset(f, 0, 10);
            f[12] = 0;
        }
    }
    p->magic = PERSIST_MAGIC;
    p->palette = palette_to_stored(palette_from_stored(p->palette));
    settings.magic = SETTINGS_MAGIC;
    settings.palette = palette_from_stored(p->palette);
    settings.lowcut = p->lowcut;
    settings.zoom = p->zoom;
    settings_hold = (uint8_t)hold_from_stored(p->bold);
    settings_leds = (uint8_t)leds_from_stored(p->zoom);
#ifdef FELUCCA_FAVORITES
    memcpy(&favorites, &p->favorites, sizeof favorites);
    memcpy(engine_favorites, p->engine_favorites, sizeof engine_favorites);
    favorites.filter = favorites.filter == 1u;
#if CARAVEL_UX_SHARED_PAGES
    pl_settings_import(); /* Also used after validated USB settings restore. */
    if (!current) memset(p->play_sets, 0, sizeof p->play_sets);   /* older settings: the sets did not exist */
    memcpy(&play_sets, p->play_sets, sizeof play_sets);
    if (play_sets.active >= PLS_SETS) play_sets.active = 0;       /* damaged: set 1 */
    play_sets.custom &= (uint8_t)((1u << PLS_SETS) - 1u);
    play_sets.pad[0] = play_sets.pad[1] = 0;
#endif
#if defined(FM4_NPRESETS) && !FELUCCA_FM4
    {   /* DIGITAL's starred presets (engine 1, retired) -> the FM6 presets that cover them (fm4_convert.c) */
        uint32_t k;
        for (k = 0; k < FM4_NPRESETS; k++)
            if ((favorites.factory[ENGI_DIGITAL][0] >> k) & 1u)
                favorites.factory[ENGI_FM6][FM4_TO_FM6[k] / 8u] |= (uint8_t)(1u << (FM4_TO_FM6[k] % 8u));
        memset(favorites.factory[ENGI_DIGITAL], 0, sizeof favorites.factory[ENGI_DIGITAL]);
    }
#endif
#ifdef SMP_SET_PERC
    if ((favorites.factory[ENGI_SAMPLE][0] >> SMP_SET_PERC) & 1u) {   /* SAMPLE's PERC (preset 4, retired): DRUM's */
        favorites.factory[ENGI_DRUM][0] |= 1u;                         /* kit (core.h drum_from_perc) */
        favorites.factory[ENGI_SAMPLE][0] &= (uint8_t)~(1u << SMP_SET_PERC);
    }
#endif
#endif
    if (p->panel.magic == PANEL_MAGIC) panel = p->panel;
    return current ? 1 : 2;
}

/* Start with the last imported/saved object, including fields owned by a
 * feature absent from this build. No save-on-boot or extra flash writes. */
static void settings_export(persist_t *p)
{
    p->voice_allocation = voice_policy_normalize(voice_policy);
#if FELUCCA_DRUMX
    memcpy(p->learn_extra, ml_extra, sizeof ml_extra);
    memcpy(p->learn_virtual, ml_virtual, sizeof ml_virtual);
#endif
    memcpy(p->learn_base,ml_base,sizeof ml_base);
    p->magic = PERSIST_MAGIC;
    p->palette = palette_to_stored(settings.palette);
    p->lowcut = settings.lowcut;
    p->zoom = settings.zoom = leds_to_stored(settings.zoom, settings_leds);
    p->panel = panel;
    p->bold = hold_to_stored(p->bold, settings_hold);
#ifdef FELUCCA_FAVORITES
    memcpy(&p->favorites, &favorites, sizeof favorites);
    memcpy(p->engine_favorites, engine_favorites, sizeof engine_favorites);
#if CARAVEL_UX_SHARED_PAGES
    memcpy(p->play_sets, &play_sets, sizeof play_sets);
#endif
#endif
}

