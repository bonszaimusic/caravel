/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 bonszaimusic */
/* DIST loudness: turning DST up must not make the track quieter first and much louder later.
 * Every engine plays a bass note, a mid note and a chord through track 1 (default patch, velocity 100); the RMS of the
 * mix block output is compared with DST 0 (bypass). Reported by the owner 2026-12-05: DST 2..16 took 1.5 .. 2.5 dB away,
 * DST 64..96 added 2 .. 4 dB (the straight make-up line, a 55 Hz low cut that threw the bass away, the clipper's RMS). */
#include <math.h>
#define main hostsim_main
#include "hostsim.c"
#undef main

static int bad;
#include <unistd.h>
#include <sys/wait.h>
/* every measurement in its own forked child of a process that never rendered: noise, random and unison seeds start as at boot
 * (as tests/regress.c does), so the same input gives the same RMS in every order and run */
static double in_child(double (*fn)(const void *), const void *arg)
{
    int fd[2];
    double r = 0;
    if (pipe(fd)) return 0;
    pid_t pid = fork();
    if (pid == 0) {
        double v = fn(arg);
        if (write(fd[1], &v, sizeof v) != (ssize_t)sizeof v) _exit(1);
        _exit(0);
    }
    close(fd[1]);
    if (read(fd[0], &r, sizeof r) != (ssize_t)sizeof r) r = 0;
    close(fd[0]);
    waitpid(pid, 0, 0);
    return r;
}
static void fresh(void)
{
    memset(trk, 0, sizeof trk);
    memset(&song, 0, sizeof song);
    host_tracks_init();
    for (uint32_t p = 0; p < NPART; p++) host_preset(&trk[p], 0, 0);
}
typedef struct { uint32_t eng; const uint8_t *notes; uint32_t nn; int32_t dst; } dist_job_t;
static double dist_run(const void *a)
{
    const dist_job_t *j = a;
    uint32_t eng = j->eng, nn = j->nn;
    const uint8_t *notes = j->notes;
    int32_t dst = j->dst;
    int32_t out[2 * CTL];
    double s = 0;
    uint32_t cnt = 0;
    fresh();
    host_preset(&trk[0], eng, 0);
    trk[0].p[P_DIST] = (uint8_t)dst;
    for (uint32_t i = 0; i < nn; i++) trk_note_on(&trk[0], notes[i], 100);
    for (int b = 0; b < 300; b++) {
        mix_block(out, CTL);
        if (b < 60) continue;                           /* the attack and the first block's states settle */
        for (uint32_t i = 0; i < 2u * CTL; i++) { s += (double)out[i] * out[i]; cnt++; }
    }
    return 20.0 * log10(sqrt(s / cnt) + 1e-9);
}
static double level_db(uint32_t eng, const uint8_t *notes, uint32_t nn, int32_t dst)
{
    dist_job_t j = {eng, notes, nn, dst};
    return in_child(dist_run, &j);
}
int main(void)
{
    static const uint8_t bass[] = {36}, mid[] = {60}, chord[] = {48, 60, 64, 67};
    static const int32_t dst[] = {1, 2, 4, 8, 16, 32, 48, 64, 96, 127};
    double worst_mean = 0, worst_case = 0, step1 = 0;
    for (unsigned q = 0; q < sizeof dst / sizeof *dst; q++) {
        double sum = 0;
        unsigned n = 0;
        for (uint32_t e = 0; e < 6u; e++)
            for (unsigned m = 0; m < 3u; m++) {
                const uint8_t *nt = m == 0 ? bass : m == 1 ? mid : chord;
                uint32_t nn = m == 2 ? 4u : 1u;
                double d = level_db(e, nt, nn, dst[q]) - level_db(e, nt, nn, 0);
                sum += d; n++;
                if (fabs(d) > worst_case) worst_case = fabs(d);
                if (dst[q] == 1 && fabs(d) > step1) step1 = fabs(d);
            }
        if (fabs(sum / n) > worst_mean) worst_mean = fabs(sum / n);
        printf("dist level: DST %3d: mean %+.2f dB over 6 engines x bass / mid / chord\n", (int)dst[q], sum / n);
    }
    printf("dist level: worst mean %.2f dB (limit 1.0), worst single case %.2f dB (limit 3.5), step DST 0 -> 1 up to %.2f dB (limit 2.5)\n",
           worst_mean, worst_case, step1);
    bad = worst_mean > 1.0 || worst_case > 3.5 || step1 > 2.5;
    printf("dist level: %s\n", bad ? "FAIL" : "ok");
    return bad;
}
