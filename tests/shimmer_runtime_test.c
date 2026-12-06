/* SPDX-License-Identifier: GPL-3.0-only */
/* Exercise the real emulator/project path and post-mix sends. */
#include <assert.h>
#include "../web/emu/felucca_web.c"

static void blocks(unsigned count)
{
    int32_t pcm[2 * CTL];
    while (count--) mix_block(pcm, CTL);
}
static int energy(const int32_t *bus)
{
    int total = 0;
    for (unsigned i = 0; i < CTL; i++) total += abs(bus[i]);
    return total;
}
static void setup(void)
{
    song.g[G_RTYPE] = 2;
    host_preset(&trk[0], ENGI_ENSEMBLE, 0);
    trk[0].p[P_LEVEL] = 100;
    trk[0].p[P_SPRD] = 90;
    trk[0].p[P_DLY] = trk[0].p[P_CHOR] = trk[0].p[P_REV] = 0;
    trk[0].p[P_SSEND] = 0;
    trk[0].p[P_DRY] = 127;
    web_shimmer_set(0, 1);
    web_shimmer_set(4, 104);
    web_shimmer_set(5, 110);
    trk_note_on(&trk[0], 48, 100);
}
#ifndef SHIMMER_RUNTIME_HELPERS_ONLY
static void reset_check(void)
{
    assert(shm_reset_pending);
    blocks(1);
    assert(!shm_reset_pending);
    assert(shm_live.bank.wp <= CTL / 2);
}

int main(void)
{
    web_nor_erase();
    web_boot();
    for (unsigned i = 0; i < 550; i++) web_render(44);
    project_init_runtime();
    blocks(2);  /* consume project panic before playing a fresh note */
    setup();
    blocks(1000);
    assert(shm_live.configured && web_shimmer_state() == 1 && energy(send_s) > 0);

    for (unsigned i = 0; i < 128; i++) {
        unsigned previous = shm_live.bank.wp;
        web_shimmer_set(3, i);
        blocks(1);
        assert(shm_live.configured && shm_live.bank.wp == (previous + CTL / 2) % SHM_RING);
    }
    for (unsigned shift = 0; shift < 3; shift++) {
        web_shimmer_set(1, shift);
        blocks(72);
        assert(shm_live.bank.shift == shift && web_shimmer_state() == 1);
    }
    for (unsigned bloom = 0; bloom <= 100; bloom += 25) {
        web_shimmer_set(2, bloom);
        blocks(52);
        assert(fabsf(shm_live.bloom - bloom * .0078f) < .0001f);
    }

    trk[0].p[P_MUTE]=1;
    blocks(64);
    assert(energy(send_s) == 0 && shm_live.configured);
    trk[0].p[P_MUTE]=0;
    perf_solo=2;
    blocks(64);
    assert(energy(send_s) == 0);
    perf_solo=0;
    perf_latched=PF_BIT(PF_RTHR)|PF_BIT(PF_ETHR);
    blocks(64);
    assert(energy(send_s) > 0 && energy(send_r) > 0 && energy(send_d) > 0);
    perf_latched=0;

    assert(!project_save_as(0, "SHM TEST"));
    assert(hp_project_load(0));
    reset_check();
    setup();
    blocks(70);
    assert(shm_live.configured && shm_live.bank.wp > CTL / 2);
    project_init_runtime();
    reset_check();

    setup();
    blocks(60);
    song.g[G_RTYPE]=3;
    blocks(80);
    assert(!shm_live.configured && web_shimmer_state() == 2);
    song.g[G_RTYPE]=2;
    blocks(80);
    assert(web_shimmer_state() == 1);
    web_shimmer_set(4, 0);
    blocks(100);
    assert(!shm_live.configured && shm_delay_w == 32768 && web_shimmer_state() == 4);
    web_shimmer_set(0, 0);
    assert(web_shimmer_state() == 0);
    assert(!shm_live.source_over && !shm_live.ring_clips);
    puts("SHIMMER runtime: SPREAD, TONE history, SHIFT, BLOOM, MUTE/SOLO, THROW, LOAD, INIT, STASIS and FEED=0 pass");
}
#endif
