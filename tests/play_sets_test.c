/* SPDX-License-Identifier: GPL-3.0-only */
/* The four sets of PLAY pages (ui_play_sets.h) and their PER9 settings field. Build with -DCARAVEL_UX_SHARED_PAGES=1. */
#include <stdint.h>
#define CARAVEL_FORMAT2 1
static uint8_t ml_base[32];
#include "settings_harness.h"
int main(void)
{
#if !CARAVEL_UX_SHARED_PAGES
    puts("play_sets: skipped (needs CARAVEL_UX_SHARED_PAGES)");
    return 0;
#else
    /* --- the rules --- */
    pls_t s;
    memset(&s, 0, sizeof s);
    assert(sizeof s == PLS_SIZE && sizeof(((persist_t *)0)->play_sets) == sizeof s);
    const unsigned B1 = pls_bit_legacy(3u, 2u), B2 = pls_bit_shared(6u);      /* MOVE JOURNEY, shared ENV: not in LEAN */
    assert(B1 == 26u && B2 == 62u && !pls_lean(B1) && !pls_lean(B2));
    assert(pls_bit_legacy(3u, 8u) == 255u && pls_bit_legacy(7u, 1u) == 255u && pls_bit_shared(24u) == 255u);
    for (unsigned set = 0; set < PLS_SETS; set++)          /* factory: every set shows every page but set 2 (LEAN) */
        for (unsigned b = 0; b < PLS_BITS; b++)
            assert(pls_member(&s, set, b) == (set != 1u || pls_lean(b)));
    {   /* LEAN: SPACE FILTER, SHAPE MACRO, MOVE RANDOM, SOUND 3, MIX TEMPO, ARP MORE, shared LFO DEST / SOURCE / SYNC (+ ELASTIC when built) */
        unsigned n = 0;
        for (unsigned b = 0; b < PLS_BITS; b++) n += (unsigned)pls_lean(b);
        assert(n == 11u + (PLS_LEAN_ELASTIC_BIT != 255u) + (PLS_LEAN_SPRINGS_BIT != 255u));
        assert(pls_lean(pls_bit_legacy(4u, 2u)) && pls_lean(pls_bit_shared(5u)) && pls_lean(pls_bit_shared(7u)) && pls_lean(pls_bit_shared(8u)));
        assert(!pls_lean(pls_bit_shared(9u)) && !pls_lean(pls_bit_shared(10u)) && !pls_lean(pls_bit_shared(11u)));   /* LFO2, LFO2 SYNC, MOD */
    }
    assert(pls_member(&s, 1u, 255u) && pls_member(&s, 9u, 3u));   /* no bit / no set: shown */
    assert(pls_active(&s) == 0u && !pls_select(&s, 0u) && pls_select(&s, 2u) && pls_active(&s) == 2u);
    assert(!pls_select(&s, 4u) && pls_active(&s) == 2u);
    s.active = 9u;
    assert(pls_active(&s) == 0u);                           /* damaged: set 1 */
    s.active = 0u;
    assert(pls_pin(&s, 1u, B1, 1) && pls_member(&s, 1u, B1) && !pls_member(&s, 1u, B2));
    assert((s.custom & 15u) == 2u);                         /* only set 2 became its own */
    for (unsigned set = 0; set < PLS_SETS; set += 2u) assert(pls_member(&s, set, B1) && pls_member(&s, set, B2));
    assert(!pls_pin(&s, 1u, B1, 1));                        /* already in */
    assert(pls_pin(&s, 0u, B2, 0) && !pls_member(&s, 0u, B2) && pls_member(&s, 0u, B1) && pls_member(&s, 2u, B2));
    assert(pls_pin(&s, 1u, B1, 0) && !pls_member(&s, 1u, B1));
    assert(!pls_pin(&s, 4u, B1, 1) && !pls_pin(&s, 0u, 200u, 1));
    {   /* MY 1, MY 2 are the editable sets; a reset gives the factory pages back */
        pls_t t;
        memset(&t, 0, sizeof t);
        assert(!pls_editable(0u) && !pls_editable(1u) && pls_editable(2u) && pls_editable(3u) && !pls_editable(4u));
        assert(!pls_reset(&t, 2u) && pls_pin(&t, 2u, B1, 0) && t.custom == 4u && !pls_member(&t, 2u, B1));
        assert(pls_reset(&t, 2u) && t.custom == 0u && pls_member(&t, 2u, B1) && !pls_reset(&t, 2u) && !pls_reset(&t, 9u));
        for (unsigned b = 0; b < PLS_MASK_BYTES; b++) assert(!t.mask[2][b]);
    }
    /* --- the settings field --- */
    persist_t p, q;
    memset(&p, 0, sizeof p);
    p.magic = 0x50455238u;                                  /* PER8: the same settings without the sets */
    p.panel = PANEL_DEFAULT;
    memset(p.play_sets, 0xAA, sizeof p.play_sets);          /* whatever follows an older object */
    assert(settings_import(&p, PERSIST_OLD8_SIZE) == 1 && p.magic == PERSIST_MAGIC);
    assert(play_sets.active == 0 && play_sets.custom == 0 && !play_sets.mask[0][0] && !play_sets.pad[0]);
    for (unsigned set = 0; set < PLS_SETS; set++) assert(pls_member(&play_sets, set, B1) == (set != 1u));            /* (B1 is not in LEAN) */
    /* edit, save, forget, load */
    assert(pls_pin(&play_sets, 1u, B1, 1) && pls_select(&play_sets, 1u));
    q = p;
    settings_export(&q);
    assert(q.magic == PERSIST_MAGIC && q.play_sets[0] == 1u && q.play_sets[1] == 2u);
    memset(&play_sets, 0, sizeof play_sets);
    assert(settings_import(&q, sizeof q) == 1);
    assert(pls_active(&play_sets) == 1u && pls_member(&play_sets, 1u, B1) && !pls_member(&play_sets, 1u, B2));
    /* damaged values are repaired, not trusted */
    q.play_sets[0] = 9u;
    q.play_sets[1] = 0xF3u;
    assert(settings_import(&q, sizeof q) == 1 && play_sets.active == 0u && play_sets.custom == 3u);
    /* a settings object of an older firmware (PER7: no sets, a row 14 that is the Learn base) resets the sets */
    memset(&q, 0, sizeof q);
    q.magic = 0x50455237u;
    q.panel = PANEL_DEFAULT;
    memset(q.play_sets, 0x55, sizeof q.play_sets);
    assert(settings_import(&q, PERSIST_OLD7_SIZE) == 1);
    assert(play_sets.active == 0 && play_sets.custom == 0);
    puts("play_sets: rules, PER8 -> PER9 migration, round trip and repair passed");
    return 0;
#endif
}
