/* SPDX-License-Identifier: GPL-3.0-only */
/* Four global sets of pages shown in PLAY (the 2026-12 PLAY / BUILD redesign plan, package 3).
 * Pure data and rules, no firmware state: the page painters and the settings code share it.
 * A page is one bit. Bits 0..55 are the legacy groups (area * 8 + group, group < 8), 56.. the appended
 * shared pages by their stable slot (PL_*). The first group of every area is not part of a set: PLAY always
 * keeps one page per area. Zero bytes are the factory content, so older settings and a fresh device need no
 * migration: set 1 ALL and sets 3, 4 show every page; set 2 LEAN shows the pages of pls_lean().
 * A set that was edited ("custom") keeps its own mask. */
#ifndef CARAVEL_UI_PLAY_SETS_H
#define CARAVEL_UI_PLAY_SETS_H
#include <stdint.h>
#define PLS_SETS 4u
#define PLS_MASK_BYTES 10u
#define PLS_BITS (PLS_MASK_BYTES * 8u)
#define PLS_SHARED_BASE 56u
#define PLS_SIZE 44u
typedef struct {
    uint8_t active;                          /* 0..3: the set PLAY shows */
    uint8_t custom;                          /* bit i: set i has its own mask */
    uint8_t mask[PLS_SETS][PLS_MASK_BYTES];  /* 1 = the page is in the set */
    uint8_t pad[2];
} pls_t;
_Static_assert(sizeof(pls_t) == PLS_SIZE, "settings field size");
/* the bit of a legacy group, or 255 when it has none (a group index of 8 or more) */
static inline unsigned pls_bit_legacy(unsigned area, unsigned group)
{
    return group < 8u && area < 7u ? area * 8u + group : 255u;
}
static inline unsigned pls_bit_shared(unsigned slot)
{
    return PLS_SHARED_BASE + slot < PLS_BITS ? PLS_SHARED_BASE + slot : 255u;
}
/* factory content of a set (the first group of an area is never asked: it is always shown) */
/* Set 2 (LEAN, owner 2026-12-05): the two most important pages of each area; SOUND all of the engine's pages, MOVE LFO 1 complete
 * plus RANDOM and ELASTIC with its spring page (the production build has ELASTIC: tools/build.py). Group order of ui_uxl.c UXL_AREA: SPACE SENDS FILTER ..., SHAPE ENV MACRO, MOVE LFO RANDOM JOURNEY ELASTIC PAIR,
 * SOUND KNOBS EDIT EDIT 2, MIX LEVEL TEMPO, ARP ARP MORE; shared slots 5 LFO DEST, 7 LFO SOURCE, 8 LFO SYNC (ui_layout_profile.h;
 * ui_uxl.c asserts them). The first group of an area is always shown and not asked. */
#if defined(CARAVEL_ELASTIC_P1) && CARAVEL_ELASTIC_P1
#define PLS_LEAN_ELASTIC_BIT 27u            /* MOVE group 3 */
#define PLS_LEAN_SPRINGS_BIT (PLS_SHARED_BASE + 12u)   /* the spring page of ELASTIC (shared slot 12) */
#else
#define PLS_LEAN_ELASTIC_BIT 255u
#define PLS_LEAN_SPRINGS_BIT 255u
#endif
static inline int pls_lean(unsigned bit)
{
    switch (bit) {
    case 1u:                                /* SPACE FILTER */
    case 17u:                               /* SHAPE MACRO */
    case 25u:                               /* MOVE RANDOM */
    case 32u: case 33u: case 34u:           /* SOUND: every engine page */
    case 41u:                               /* MIX TEMPO */
    case 49u:                               /* ARP MORE */
    case PLS_SHARED_BASE + 5u:              /* LFO DEST */
    case PLS_SHARED_BASE + 7u:              /* LFO SOURCE */
    case PLS_SHARED_BASE + 8u:              /* LFO SYNC */
        return 1;
    default:
        return bit == PLS_LEAN_ELASTIC_BIT || bit == PLS_LEAN_SPRINGS_BIT;
    }
}
static inline int pls_factory(unsigned set, unsigned bit)
{
    return set == 1u ? pls_lean(bit) : 1;
}
static inline int pls_member(const pls_t *p, unsigned set, unsigned bit)
{
    if (set >= PLS_SETS || bit >= PLS_BITS) return 1;
    if (!((p->custom >> set) & 1u)) return pls_factory(set, bit);
    return (p->mask[set][bit >> 3] >> (bit & 7u)) & 1u;
}
/* the set PLAY shows is the active one; a value outside 0..3 (damaged settings) is set 1 */
static inline unsigned pls_active(const pls_t *p) { return p->active < PLS_SETS ? p->active : 0u; }
/* The short fixed name of each set, the ONE place to change them (owner 2026-12-05, names not yet approved: issue #107).
 * Shown as the bare NAME in the page strip; a "*" follows the name when the set was edited (custom). No colour per set. */
static const char *const PLS_NAME[PLS_SETS] = { "ALL", "LEAN", "MY 1", "MY 2" };
/* the chip text: "LEAN", "MY 1*" (b needs 10 bytes) */
static inline void pls_chip_text(const pls_t *p, char *b)
{
    unsigned s = pls_active(p), i = 0, k = 0;
    /* the name only (60 cm rule: the chip shows it in M; the number did not fit) */
    while (PLS_NAME[s][k] && i < 8u) b[i++] = PLS_NAME[s][k++];
    if ((p->custom >> s) & 1u) b[i++] = '*';
    b[i] = 0;
}
/* pin (on=1) or unpin a page in a set; returns 1 when something changed */
static inline int pls_pin(pls_t *p, unsigned set, unsigned bit, int on)
{
    if (set >= PLS_SETS || bit >= PLS_BITS || pls_member(p, set, bit) == !!on) return 0;
    if (!((p->custom >> set) & 1u)) {            /* first edit: the factory content becomes the set's own */
        for (unsigned b = 0; b < PLS_BITS; b++) {
            if (pls_factory(set, b)) p->mask[set][b >> 3] |= (uint8_t)(1u << (b & 7u));
            else p->mask[set][b >> 3] &= (uint8_t)~(1u << (b & 7u));
        }
        p->custom |= (uint8_t)(1u << set);
    }
    if (on) p->mask[set][bit >> 3] |= (uint8_t)(1u << (bit & 7u));
    else p->mask[set][bit >> 3] &= (uint8_t)~(1u << (bit & 7u));
    return 1;
}
/* give a set its factory content back (the edits are forgotten); 1 when it had its own mask */
static inline int pls_reset(pls_t *p, unsigned set)
{
    if (set >= PLS_SETS || !((p->custom >> set) & 1u)) return 0;
    p->custom &= (uint8_t)~(1u << set);
    for (unsigned b = 0; b < PLS_MASK_BYTES; b++) p->mask[set][b] = 0;
    return 1;
}
/* MY 1 and MY 2 (sets 3, 4) are the sets the owner edits; ALL and LEAN are fixed */
static inline int pls_editable(unsigned set) { return set >= 2u && set < PLS_SETS; }
/* make set n the shown one; 1 when it changed */
static inline int pls_select(pls_t *p, unsigned n)
{
    if (n >= PLS_SETS || n == pls_active(p)) return 0;
    p->active = (uint8_t)n;
    return 1;
}
#endif
