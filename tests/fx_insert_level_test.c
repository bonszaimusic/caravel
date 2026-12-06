/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 bonszaimusic */
/* INSERT loudness: the wet sound at MIX 100 % is as loud as the dry one (INS_MK in fx.c), and the way there has no deep dip.
 * Eight patches play a mid note and a chord through track 1; the RMS of the mix block output is compared with TYPE OFF.
 * Before (owner report 2026-12-05, effects not level-matched): FOLD -5 dB, FUZZ -4, PHASR / CHOR -3, FLANG -2.6, HARD -2, SOFT -1. */
#include <math.h>
#define main hostsim_main
#include "hostsim.c"
#undef main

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
typedef struct { uint32_t pre, ty; int32_t mix; const uint8_t *notes; uint32_t nn; } ins_job_t;
static double ins_run(const void *a)
{
    const ins_job_t *j = a;
    uint32_t pre = j->pre, ty = j->ty, nn = j->nn;
    int32_t mix = j->mix;
    const uint8_t *notes = j->notes;
    int32_t out[2 * CTL];
    double s = 0;
    uint32_t cnt = 0;
    fresh();
    host_preset(&trk[0], 0, pre);
    trk[0].p[P_ITYPE] = (uint8_t)ty;
    trk[0].p[P_IMIX] = (uint8_t)mix;
    for (uint32_t i = 0; i < nn; i++) trk_note_on(&trk[0], notes[i], 100);
    for (int b = 0; b < 400; b++) {
        mix_block(out, CTL);
        if (b < 80) continue;
        for (uint32_t i = 0; i < 2u * CTL; i++) { s += (double)out[i] * out[i]; cnt++; }
    }
    return 20.0 * log10(sqrt(s / cnt) + 1e-9);
}
static double level_db(uint32_t pre, uint32_t ty, int32_t mix, const uint8_t *notes, uint32_t nn)
{
    ins_job_t j = {pre, ty, mix, notes, nn};
    return in_child(ins_run, &j);
}
int main(void)
{
    static const uint8_t mid[] = {60}, chord[] = {48, 60, 64, 67};
    static const uint32_t pres[] = {0, 1, 2, 3, 4, 5, 6, 7};
    static const char *const nm[] = {"OFF", "SOFT", "HARD", "FOLD", "FUZZ", "CRUSH", "PHASR", "FLANG", "CHOR"};
    double worst_full = 0, worst_mid = 0;
    int bad;
    for (uint32_t ty = 1; ty < 9u; ty++) {
        double full = 0, half = 0;
        for (unsigned p = 0; p < 8u; p++)
            for (unsigned m = 0; m < 2u; m++) {
                const uint8_t *nt = m ? chord : mid;
                uint32_t nn = m ? 4u : 1u;
                double dry = level_db(pres[p], 0, 0, nt, nn);
                full += level_db(pres[p], ty, 127, nt, nn) - dry;
                half += level_db(pres[p], ty, 64, nt, nn) - dry;
            }
        full /= 16.0; half /= 16.0;
        printf("insert level: %-5s MIX 127 %+.2f dB, MIX 64 %+.2f dB (mean of 8 patches x mid / chord)\n", nm[ty], full, half);
        if (fabs(full) > worst_full) worst_full = fabs(full);
        if (fabs(half) > worst_mid) worst_mid = fabs(half);
    }
    printf("insert level: worst MIX 127 %.2f dB (limit 1.2), worst MIX 64 %.2f dB (limit 3.0)\n", worst_full, worst_mid);
    bad = worst_full > 1.2 || worst_mid > 3.0;
    printf("insert level: %s\n", bad ? "FAIL" : "ok");
    return bad;
}
