/* SPDX-License-Identifier: GPL-3.0-only
 * STASIS: the grains asleep (silent ring, or stopped) give the same samples and leave the same state as the sample
 * loop. One script, run twice: with the sleep gate shut (the reference) and open. */
#if !CARAVEL_STASIS2 || !CARAVEL_STASIS_EXPAND || !CARAVEL_REVERB_MINIMAL
#error "needs STASIS2, expanded capture and minimal reverb"
#endif
#include <stdint.h>
static uint32_t sleep_on;
static unsigned long slept;
#define CARAVEL_STASIS_SLEEP_GATE (sleep_on && ++slept)
#include <assert.h>
#include <sys/mman.h>
#include <sys/wait.h>
#include <unistd.h>
#include "../web/emu/felucca_web.c"

#define MAXB 700000u
static uint64_t *ref_hash;                       /* shared with the reference run */
static uint32_t block, rnd, comparing;
static unsigned long first_bad = ~0ul;

/* ring = what the STASIS sends carry, rev = the REV bus, both as noise of the given size */
static void render(uint32_t ms, int32_t ring_amp, int32_t rev_amp)
{
    static int32_t zero[CTL], ring[CTL], rev[CTL], dly[CTL], wet[CTL];
    for (uint32_t b = 0; b < ms * 44100u / 1000u / CTL; b++) {
        for (uint32_t j = 0; j < CTL; j++) {
            rnd = rnd * 1664525u + 1013904223u;
            ring[j] = ring_amp ? (int32_t)(rnd >> 16) % ring_amp - ring_amp / 2 : 0;
            rev[j] = rev_amp ? (int32_t)(rnd >> 8 & 0xFFFF) % rev_amp - rev_amp / 2 : 0;
            dly[j] = song.g[G_RTYPE] == 3 ? 0 : rev[j];
            wet[j] = 0;
        }
        st_ring_src = ring;
        fx_buses(zero, dly, rev, wet, CTL);
        st_ring_src = 0;
        uint64_t h = 1469598103934665603ull;
        for (uint32_t j = 0; j < CTL; j++) {
            h = (h ^ (uint32_t)wet[j]) * 1099511628211ull;
            h = (h ^ (uint32_t)(hl.side ? rev_side[j] : 0)) * 1099511628211ull;
        }
        assert(block < MAXB);
        if (!comparing)
            ref_hash[block] = h;
        else if (ref_hash[block] != h && first_bad == ~0ul)
            first_bad = block;
        block++;
    }
}
static unsigned long mark;
/* in the open run: did the sleep take (want 1) or stay away (want 0) since the last call? */
static void expect(int want, const char *where)
{
    if (comparing && (slept != mark) != want) {
        printf("%s: %s\n", where, want ? "never slept" : "slept");
        assert(0);
    }
    mark = slept;
}
/* after sound in the ring: only the full capture rate comes to exact silence again (fx.c) */
static void expect_ring(uint32_t quality, const char *where)
{
    if (!quality)
        expect(1, where);
    mark = slept;
}
static void script(uint32_t quality, uint32_t grain, uint32_t reverse)
{
    project_init_runtime();
    st_new_source_request = 0; memset(cho_buf, 0, sizeof cho_buf);
    memset(&fx, 0, sizeof fx); memset(&hl, 0, sizeof hl); memset(&st, 0, sizeof st);
    memset(dly_buf, 0, sizeof dly_buf); memset((void *)st_scope_peak, 0, sizeof st_scope_peak); rev_clear();
    st_expand.grain = (int16_t)grain; st_expand.quality = (int16_t)quality; st_expand.scan = 40;
    st_expand.reverse = (int16_t)reverse; st_expand.length = 64;
    stasis_tone = 64; stasis_tone_sm = 64 << 8;
    song.g[G_RTYPE] = 3; song.g[G_DRLVL] = 0; song.g[G_RSIZE] = 96; song.g[G_RDAMP] = 50; song.g[G_DRREV] = 87;
    block = 0; rnd = 1; mark = slept;
    uint32_t t = 1u << quality;                 /* a ring written at half or quarter rate takes that much longer */

    render(1200u * t, 0, 9000);                 /* the ring not yet silent all round */
    expect(0, "filling");
    render(2000u * t, 0, 9000);
    expect(1, "silent sends, REV playing");
    render(1500u * t, 20000, 9000);             /* a send arrives: awake at once */
    mark = slept;
    render(200u, 20000, 9000);
    expect(0, "sound in the sends");
    render(1000u * t, 0, 0);
    expect(0, "old sound still in the ring");
    render(3000u * t, 0, 0);
    expect_ring(quality, "ring silent again");
    render(700u, 12000, 0);                     /* a short note after sleep */
    render(2500u * t, 0, 0);
    song.g[G_DRLVL] = 1;                        /* HOLD on a ring with that note in it */
    render(1500u, 0, 5000);
    song.g[G_DRLVL] = 0;
    render(5000u * t, 0, 0);
    expect_ring(quality, "after HOLD");
    for (uint32_t i = 0; i < 40u; i++) {       /* HOLD taken and left while asleep, at many grain phases */
        song.g[G_DRLVL] = 1;
        render(53u + i, 0, 2000);
        song.g[G_DRLVL] = 0;
        render(2500u, 0, 2000);
    }
    song.g[G_DRLVL] = 1;                        /* HOLD on silence */
    render(800u, 15000, 0);
    song.g[G_DRLVL] = 0;
    render(3000u * t, 15000, 0);
    stasis_transport_stop();
    render(100u, 15000, 0);
    mark = slept;
    render(300u, 0, 0);
    render(3000u, 15000, 8000);                 /* stopped: the sends are not recorded */
    expect(1, "stopped");
    st_expand.grain = (int16_t)((grain + 1u) % 3u);
    render(1500u, 0, 8000);
    stasis_transport_stop();                    /* STOP again */
    render(1500u, 0, 8000);
    stasis_transport_start();
    render(2000u * t, 15000, 8000);
    render(5000u * t, 0, 0);
    stasis_new_source_request();
    render(1000u, 0, 0);
    render(2000u * t, 14000, 0);
    render(4000u * t, 0, 0);
    st_expand.quality = (int16_t)((quality + 1u) % 3u);
    render(1000u, 0, 3000);
    st_expand.quality = (int16_t)quality;
    render(5000u * t, 0, 3000);
    st_expand.scan = 100; song.g[G_DRREV] = 10;
    render(1500u, 0, 3000);
    song.g[G_RTYPE] = 0;                        /* DELAY takes the ring's memory */
    render(2000u, 0, 9000);
    song.g[G_RTYPE] = 3;
    render(600u * t, 0, 0);
    mark = slept;
    render(600u * t, 0, 0);
    expect(0, "back from DELAY: ring not yet silent");
    render(3000u * t, 0, 0);
    expect(1, "back from DELAY");
    render(1500u, 16000, 4000);
}

int main(void)
{
    web_nor_erase();
    web_boot();
    for (uint32_t i = 0; i < 550u; i++)
        web_render(44);
    static const uint32_t C[][3] = {{0, 1, 0}, {0, 0, 1}, {1, 2, 0}, {2, 1, 1}};
    /* what the reference run leaves for the open one: its block hashes, block count, end state and ring */
    typedef struct {
        uint64_t hash[MAXB];
        uint32_t blocks;
        __typeof__(st) end_st;
        int16_t ring[DLY_LEN];
        uint8_t scope[sizeof st_scope_peak];
    } ref_t;
    ref_t *ref = mmap(0, sizeof *ref, PROT_READ | PROT_WRITE, MAP_SHARED | MAP_ANON, -1, 0);
    assert(ref != MAP_FAILED);
    ref_hash = ref->hash;
    for (uint32_t c = 0; c < sizeof C / sizeof C[0]; c++) {
        fflush(stdout);
        pid_t child = fork();                    /* both runs start from the same memory */
        assert(child >= 0);
        if (!child) {
            sleep_on = 0; comparing = 0;
            script(C[c][0], C[c][1], C[c][2]);
            ref->blocks = block; ref->end_st = st; memcpy(ref->ring, dly_buf, sizeof ref->ring);
            memcpy(ref->scope, (const void *)st_scope_peak, sizeof ref->scope);
            _exit(0);
        }
        int status = 0;
        assert(waitpid(child, &status, 0) == child && WIFEXITED(status) && !WEXITSTATUS(status));
        sleep_on = 1; comparing = 1; first_bad = ~0ul;
        unsigned long before = slept;
        script(C[c][0], C[c][1], C[c][2]);
        printf("quality %u grain %u reverse %u: %u blocks, %lu asleep, first difference %ld\n", C[c][0], C[c][1],
               C[c][2], block, slept - before, first_bad == ~0ul ? -1l : (long)first_bad);
        assert(block == ref->blocks && first_bad == ~0ul);
        assert(!memcmp(&ref->end_st, &st, sizeof st));
        assert(!memcmp(ref->ring, dly_buf, sizeof ref->ring));
        assert(!memcmp(ref->scope, (const void *)st_scope_peak, sizeof ref->scope));
    }
    puts("stasis_sleep: ok");
    return 0;
}
