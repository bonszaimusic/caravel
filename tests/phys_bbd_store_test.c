/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 bonszaimusic */
/* BBD (PHYS MODEL 4) through the stores: a project pack / import, and (BBD_STORE_UP) a user preset through
 * its flash bank and UP_PUT's migration. Every E value must come back. */
#define main hostsim_main
#include "hostsim.c"
#undef main
#ifdef BBD_STORE_UP
#define UP_HOST 1
static uint8_t nor[0x100000];
static int st_read(uint32_t off, void *dst, uint32_t n) { memcpy(dst, nor + off, n); return 0; }
static int st_erase(uint32_t off) { memset(nor + off, 0xFF, 4096); return 0; }
static int st_prog(uint32_t off, const void *src, uint32_t n)
{
    for (uint32_t i = 0; i < n; i++) nor[off + i] &= ((const uint8_t *)src)[i];
    return 0;
}
#include "../firmware/src/storage.c"
#include "../firmware/src/upreset.c"
int main(void)
{
    static const int16_t E[8] = {4, 85, 127, 100, 122, 84, 127, 60};
    up_rec_t r;
    uint32_t k;
    int ok;
    memset(&r, 0, sizeof r);
    r.used = UP_USED; r.ver = UP_VER; r.engine = ENGI_PHYS; r.np = P_COUNT; strcpy((char *)r.name, "BBD");
    for (k = 0; k < P_COUNT; k++) up_set_value(&r, k, 0);
    for (k = 0; k < 8u; k++) up_set_value(&r, P_E0 + k, E[k]);
    up_bank[0].magic = UP_BANK_MAGIC; up_bank[0].rsize = sizeof(up_rec_t); up_bank[0].nslot = UP_PER_BANK;
    *up_rec(3) = r;
    up_bank_save(OBJ_UPRESET0, &up_bank[0]);
    memset(up_bank, 0, sizeof up_bank);
    up_bank_check(0, st_load(OBJ_UPRESET0, &up_bank[0], sizeof up_bank[0]));
    ok = up_used(3) && up_rec(3)->engine == ENGI_PHYS;
    for (k = 0; k < 8u; k++) ok &= up_value(up_rec(3), P_E0 + k) == E[k];
    ok &= up_model(3) == (uint32_t)E[0];                     /* (the lists' picture and name) */
    printf("%-46s %s\n", "BBD: user preset bank round trip", ok ? "ok" : "FAIL");
    return !ok;
}
#else
#define PROJ_HOST 1
#include "../firmware/src/project.c"
int main(void)
{
    static project_t p, q;
    static project_store_t w;
    static const int16_t E[8] = {4, 85, 127, 100, 122, 84, 127, 60};
    uint32_t t, k;
    int ok;
    p.magic = PROJ_MAGIC_WIRE; p.size = sizeof p; p.parts = NPART; p.phys = PROJ_PHYS;
    proj_harmony_off();
    for (t = 0; t < NTRK; t++) {
        p.t[t].engine = ENGI_PHYS;
        for (k = 0; k < P_COUNT; k++) p.t[t].p[k] = param_desc_of(ENGI_PHYS, k)->def;
        for (k = 0; k < 8u; k++) p.t[t].p[P_E0 + k] = E[k];
        for (k = 0; k < NSTEP; k++) { step_t *s = &p.t[t].step[k]; s->note[0] = 48; s->n = 1; s->vel = 87; s->probability = 100; step_set_ratchet(s, 1); }
        p.lfo2[t].p[L2_RATE] = 17;
    }
    ok = proj_pack(&w, &p) && proj_import(&q, w.raw, sizeof w);
    for (t = 0; t < NTRK; t++) { ok &= q.t[t].engine == ENGI_PHYS; for (k = 0; k < 8u; k++) ok &= q.t[t].p[P_E0 + k] == E[k]; }
    printf("%-46s %s\n", "BBD: project round trip", ok ? "ok" : "FAIL");
    return !ok;
}
#endif
