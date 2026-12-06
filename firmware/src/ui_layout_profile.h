/* SPDX-License-Identifier: GPL-3.0-only */
/* Versioned device-wide pilot membership. No raw page indices or parameter refs. */
#ifndef CARAVEL_UI_LAYOUT_PROFILE_H
#define CARAVEL_UI_LAYOUT_PROFILE_H
#include <stdint.h>
#include <stddef.h>
#define PL_WIRE_SIZE 32u
#define PL_MASK_SIZE 24u
#define PL_SLOT_COUNT (PL_MASK_SIZE * 8u)
enum { PL_ESSENTIAL, PL_AMBIENT, PL_FULL, PL_CUSTOM, PL_PROFILE_COUNT };
enum { PL_ABSENT, PL_VALID, PL_INVALID, PL_UNSUPPORTED };
/* Append-only semantic slots; independent of backend key, registry order and feature flags. */
enum { PL_CHORUS = 0, PL_DELAY = 1, PL_SHIMMER = 2, PL_SHM_ROUTE = 3,
       PL_HALL = 4, PL_LFO_DEST = 5, PL_ENV = 6,
       PL_LFO_SOURCE = 7, PL_LFO_SYNC = 8, PL_LFO2_SOURCE = 9,
       PL_LFO2_SYNC = 10, PL_MOD = 11,
#if CARAVEL_UX_SHARED_PAGES && CARAVEL_UX_EVOLVE && CARAVEL_ELASTIC_P1
       PL_SPRINGS = 12, PL_PILOT_N = 13
#else
       PL_PILOT_N = 12
#endif
};
typedef struct { uint8_t profile; uint8_t mask[PL_MASK_SIZE]; } pl_profile_t;
static inline void pl_copy(uint8_t *dst, const uint8_t *src, size_t n)
{
    while (n--) *dst++ = *src++;
}
static inline int pl_bytes_equal(const uint8_t *a, const uint8_t *b, size_t n)
{
    while (n--) if (*a++ != *b++) return 0;
    return 1;
}
static inline uint16_t pl_crc16(const uint8_t *p, size_t n)
{
    uint16_t c = 0xffffu;
    while (n--) {
        c ^= (uint16_t)((uint16_t)*p++ << 8);
        for (unsigned b = 0; b < 8u; b++)
            c = (uint16_t)((c & 0x8000u) ? ((uint32_t)c << 1) ^ 0x1021u : (uint32_t)c << 1);
    }
    return c;
}
static inline int pl_encode(uint8_t out[PL_WIRE_SIZE], const pl_profile_t *p)
{
    if (p->profile >= PL_PROFILE_COUNT) return 0;
    uint8_t tmp[PL_WIRE_SIZE] = {'P','L','Y','L',1u,p->profile};
    pl_copy(tmp + 6, p->mask, PL_MASK_SIZE);
    uint16_t crc = pl_crc16(tmp, 30u);
    tmp[30] = (uint8_t)crc; tmp[31] = (uint8_t)(crc >> 8);
    pl_copy(out, tmp, sizeof tmp);
    return 1;
}
/* Failure or absence leaves output and raw bytes intact. */
static inline int pl_decode(pl_profile_t *out, const uint8_t *raw, size_t n)
{
    if (n != PL_WIRE_SIZE) return PL_INVALID;
    unsigned nonzero = 0;
    for (unsigned i = 0; i < PL_WIRE_SIZE; i++) nonzero |= raw[i];
    if (!nonzero) return PL_ABSENT;
    if (!pl_bytes_equal(raw, (const uint8_t *)"PLYL", 4u)) return PL_INVALID;
    if (pl_crc16(raw, 30u) != (uint16_t)(raw[30] | (uint16_t)raw[31] << 8)) return PL_INVALID;
    if (raw[4] != 1u || raw[5] >= PL_PROFILE_COUNT) return PL_UNSUPPORTED;
    pl_profile_t tmp;
    tmp.profile = raw[5]; pl_copy(tmp.mask, raw + 6, PL_MASK_SIZE);
    *out = tmp;
    return PL_VALID;
}
static inline int pl_set_slot(pl_profile_t *p, unsigned slot, int on)
{
    if (slot >= PL_SLOT_COUNT) return 0;
    const uint8_t bit = (uint8_t)(1u << (slot & 7u));
    if (on) p->mask[slot >> 3] |= bit; else p->mask[slot >> 3] &= (uint8_t)~bit;
    return 1;
}
/* Provisional pilot memberships only; final factory profiles belong to P02b-FINAL.
 * Legacy performance/action pages are outside this pilot filter. */
static inline int pl_member(const pl_profile_t *p, unsigned slot)
{
    if (slot >= PL_PILOT_N) return 0;
    if (p->profile == PL_CUSTOM) return (p->mask[slot >> 3] >> (slot & 7u)) & 1u;
    if (p->profile == PL_ESSENTIAL) return slot == PL_CHORUS || slot == PL_ENV || slot == PL_LFO_DEST;
    if (p->profile == PL_AMBIENT) return slot != PL_DELAY;
    return 1; /* FULL; safe legacy-compatible default for invalid/absent wire */
}
static inline void pl_choose(pl_profile_t *p, unsigned profile)
{
    if (profile >= PL_PROFILE_COUNT || profile == p->profile) return;
    if (profile == PL_CUSTOM) {
        /* Copy effective factory membership; preserve unknown future bits. */
        for (unsigned i = 0; i < PL_PILOT_N; i++) pl_set_slot(p, i, pl_member(p, i));
    }
    p->profile = (uint8_t)profile;
}
static inline int pl_pin(pl_profile_t *p, unsigned slot, int on)
{
    if (slot >= PL_PILOT_N || pl_member(p, slot) == !!on) return 0;
    pl_choose(p, PL_CUSTOM);
    return pl_set_slot(p, slot, on);
}
static inline int pl_equal(const pl_profile_t *a, const pl_profile_t *b)
{
    if (a->profile != b->profile) return 0;
    if (a->profile == PL_CUSTOM) return pl_bytes_equal(a->mask,b->mask,PL_MASK_SIZE);
    /* Known bits are derived, not configuration, in immutable factory profiles.
     * A cancelled CUSTOM edit followed by the same factory is a true no-op.
     * All unknown bits still survive and participate in comparison. */
    for (unsigned i=0;i<PL_MASK_SIZE;i++) {
        uint8_t diff=(uint8_t)(a->mask[i]^b->mask[i]);
        for (unsigned bit=0;bit<8u;bit++)
            if (8u*i+bit<PL_PILOT_N) diff&=(uint8_t)~(1u<<bit);
        if(diff)return 0;
    }
    return 1;
}
static inline int pl_apply(pl_profile_t *committed, uint8_t raw[PL_WIRE_SIZE], const pl_profile_t *draft)
{
    if (draft->profile >= PL_PROFILE_COUNT || pl_equal(committed, draft)) return 0;
    if (!pl_encode(raw, draft)) return 0;
    *committed = *draft;
    return 1;
}
static inline int pl_load(pl_profile_t *committed, const uint8_t raw[PL_WIRE_SIZE])
{
    pl_profile_t p = {PL_FULL, {0}};
    int rc = pl_decode(&p, raw, PL_WIRE_SIZE);
    *committed = p; /* Safe default without changing raw data. */
    return rc;
}
#endif
