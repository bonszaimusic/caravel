/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Leo Kuroshita (@kurogedelic), Hügelton Instruments */
#define FELUCCA_FAVORITES 1
#include "engine_storage.h"
/* Stable engine/preset references; fixed capacity independent of optional engines. */
typedef struct {
    uint8_t factory[16][32]; /* engine 0..15, preset 0..255 */
    uint32_t user, filter;
} favorites_t;
static favorites_t favorites __attribute__((section(".pool")));
static uint32_t engine_favorites[ENGINE_FAV_N]; /* PER7, independent of reserved legacy rows */
#if CARAVEL_UX_SHARED_PAGES
#include "ui_layout_profile.h"
#include "ui_play_sets.h"
/* The four sets of pages shown in PLAY: saved in the settings (PER9), zero = the factory content. .pool is zero at boot. */
static pls_t play_sets __attribute__((section(".pool")));
/* PER8 migrated Learn to learn_base. Keep its old row as opaque versioned
 * layout bytes; no size/magic change and no extra flash object. */
#define PL_RAW (favorites.factory[14])
_Static_assert(sizeof PL_RAW == PL_WIRE_SIZE, "pilot layout fits reserved PER8 row");
/* Main loop only, and in .pool: .data/.bss has no room for it (4 KiB spare).
 * .pool is zero at boot, so the FULL default is set on first use. */
static pl_profile_t pl_committed_mem __attribute__((section(".pool")));
static uint8_t pl_committed_ready __attribute__((section(".pool")));
static uint32_t pl_epoch __attribute__((section(".pool")));
static uint8_t pl_load_status __attribute__((section(".pool")));
static __attribute__((noinline, unused)) pl_profile_t *pl_committed_ref(void)
{
    if (!pl_committed_ready) {
        pl_committed_mem.profile = PL_FULL;
        pl_committed_ready = 1;
    }
    return &pl_committed_mem;
}
#define pl_committed (*pl_committed_ref())
enum { PL_SAVE_RAM, PL_SAVE_PENDING, PL_SAVE_RETRY, PL_SAVE_STORED };
static inline void pl_settings_import(void)
{
    pl_load_status = (uint8_t)pl_load(&pl_committed, PL_RAW);
    pl_epoch++;
}
static inline int pl_settings_apply(const pl_profile_t *draft)
{
    if (!pl_apply(&pl_committed, PL_RAW, draft)) return 0;
    pl_load_status = PL_VALID;
    pl_epoch++;
    return 1;
}
#endif
static int favorite_has(uint32_t engine, uint32_t preset)
{
    if (engine == NENGINES)
        return preset < UP_SLOTS && ((favorites.user >> preset) & 1u);
    if (engine >= ENGINE_FAV_FIRST)
        return engine < NENGINES && engine - ENGINE_FAV_FIRST < ENGINE_FAV_N && preset < ENGINE_FAV_PRESETS &&
               ((engine_favorites[engine - ENGINE_FAV_FIRST] >> preset) & 1u);
    return engine < NENGINES && engine < 14u && preset < 256u &&
        ((favorites.factory[engine][preset / 8u] >> (preset % 8u)) & 1u);
}
static int favorite_set(uint32_t engine, uint32_t preset, int on)
{
    if (engine > NENGINES || (engine == NENGINES ? preset >= UP_SLOTS :
        engine >= ENGINE_FAV_FIRST ? engine - ENGINE_FAV_FIRST >= ENGINE_FAV_N || preset >= ENGINE_FAV_PRESETS : preset >= 256u))
        return 0;
    if (favorite_has(engine, preset) == !!on) return 0;
    if (engine == NENGINES) {
        if (on) favorites.user |= 1u << preset;
        else favorites.user &= ~(1u << preset);
    } else if (engine >= ENGINE_FAV_FIRST) {
        uint32_t *f = &engine_favorites[engine - ENGINE_FAV_FIRST];
        if (on) *f |= 1u << preset;
        else *f &= ~(1u << preset);
    } else {
        uint8_t *b = &favorites.factory[engine][preset / 8u];
        if (on) *b |= (uint8_t)(1u << (preset % 8u));
        else *b &= (uint8_t)~(1u << (preset % 8u));
    }
    return 1;
}

/* MENU > DISPLAY > COLOR's 11th value, CUSTOM (1.6, #244, Discussion #239): a palette of the user's, five RGB565 colours (BG
 * SURF TEXT THEME ACCENT, 16 bits little endian) in favorites.factory[15][0..9], flags in [12] (bit 0: one is stored, bit 1:
 * it is the palette in use), set from the editor (PALETTE_SET, editor_palette.c) and saved with the settings. settings.palette
 * stays a built-in palette (the one in use before, or after): firmware before 1.6 shows that and keeps the bytes. The value
 * is in COLOR only while one is stored. Zero (every older setting) = none */
#define ui_cpal (&favorites.factory[15][0])
#define ui_cpal_flags (favorites.factory[15][12])
#define CPAL_STORED 1u
#define CPAL_ACTIVE 2u
static uint32_t cpal_on(void) { return (ui_cpal_flags & (CPAL_STORED | CPAL_ACTIVE)) == (CPAL_STORED | CPAL_ACTIVE); }
static uint32_t palette_n(void) { return NPALETTES + ((ui_cpal_flags & CPAL_STORED) ? 1u : 0u); }     /* COLOR's values */
static uint32_t palette_cur(void) { return cpal_on() ? NPALETTES : settings.palette % NPALETTES; }
static const char *palette_name(uint32_t v) { return v == NPALETTES ? "CUSTOM" : UI_PALETTES[v % NPALETTES].name; }
/* the palette in use into gfx.c (the settings changed under it: a start, an import, a restore, a STYLE change) */
static void palette_apply(void)
{
    if (cpal_on()) {
        palette_custom_load(ui_cpal);
        palette_set(NPALETTES);
    } else {
        palette_set(settings.palette % NPALETTES);
    }
}

/* the five colours into the settings' bytes (stored; not yet the palette in use: palette_choose / palette_apply) */
static void cpal_store(const uint16_t *c)
{
    uint32_t i;
    for (i = 0; i < 5u; i++) {
        ui_cpal[2u * i] = (uint8_t)c[i];
        ui_cpal[2u * i + 1u] = (uint8_t)(c[i] >> 8);
    }
    ui_cpal_flags |= CPAL_STORED;
}
