/* SPDX-License-Identifier: GPL-3.0-only */
/* Host CPU bench of the PHYS and DRONE engines (not part of the gate; a tool for the CPU work).
 *   sed 's/^int main(int argc, char \*\*argv)/int regress_main(int argc, char **argv)/' tests/regress.c > build/pd/regress_nomain.inc
 *   cc -std=gnu11 -O2 -w -ffp-contract=off -Ibuild/gen -Ifirmware/src -Itests -Ibuild/pd tests/phys_cpu_bench.c -lm -o build/pd/bench
 *   build/pd/bench [PHYS|DRONE ...]           instructions per 44.1 kHz sample, one part, 8 notes held (as regress.c)
 *   build/pd/bench comp                       PHYS stage by stage (SYMP / STRNG / MODAL / MEMB, 3 voices ringing)
 * Counts are kernel instructions (the same within ~1 % from run to run), the host's, NOT FM-1 cycles. */
#include "regress_nomain.inc"      /* tests/regress.c with its main renamed (the build line below makes it) */


/* regress.c's job_cpu with a settable warm-up (WARM seconds, default 0.5): a held DRONE needs ~30 s to settle */
static void bench_cpu(const job_t *j)
{
    static const uint8_t NOTES[8] = {48, 52, 55, 59, 60, 64, 67, 71};
    const uint8_t (*parts)[3] = j->parts;
    uint32_t p, i, k, nb = FS / CTL, warm = (uint32_t)((getenv("WARM") ? atof(getenv("WARM")) : 0.5) * FS / CTL);
    uint64_t i0 = 0;
    host_tracks_init();
    for (p = 0; p < NPART; p++) {
        host_preset(&trk[p], parts[p][0], parts[p][1]);
        if (!parts[p][2])
            continue;
        trk[p].p[P_VOICE] = V_POLY;
        trk[p].p[P_SUS] = 127;
        trk[p].p[P_AMODE] = 0;
        for (i = 0; i < parts[p][2]; i++)
            trk_note_on(&trk[p], NOTES[i] + 12u * p, 100);
    }
    for (k = 0; k < warm + nb; k++) {
        if (k == warm)
            i0 = instr_now();
        mix_block(last_out, CTL);
    }
    R.ipc = i0 ? (double)(instr_now() - i0) / (nb * CTL) : 0;
}

static void bench_presets(const char *name)
{
    uint32_t e, pi;
    for (e = 0; e < NENGINES; e++) {
        if (name && strcmp(ENGINES[e]->name, name))
            continue;
        if (!eng_ok(e))
            continue;
        for (pi = 0; pi < ENGINES[e]->npresets; pi++) {
            static uint8_t parts[NPART][3];
            job_t j;
            int fd[2];
            pid_t pid;
            memset(parts, 0, sizeof parts);
            parts[0][0] = (uint8_t)e;
            parts[0][1] = (uint8_t)pi;
            parts[0][2] = 8;
            memset(&j, 0, sizeof j);
            j.kind = J_CPU;
            j.parts = (const uint8_t (*)[3])parts;
            j.e = (uint8_t)e;
            j.pi = (uint8_t)pi;
            if (pipe(fd))
                exit(2);
            fflush(stdout);
            if (!(pid = fork())) {
                memset(&R, 0, sizeof R);
                bench_cpu(&j);
                if (write(fd[1], &R.ipc, sizeof R.ipc) != sizeof R.ipc)
                    _exit(1);
                _exit(0);
            }
            {
                double ipc = 0;
                if (read(fd[0], &ipc, sizeof ipc) != sizeof ipc)
                    ipc = -1;
                waitpid(pid, 0, 0);
                printf("%-6s %02u %-14s %7.0f\n", ENGINES[e]->name, pi, ENGINES[e]->presets[pi].name, ipc);
            }
            close(fd[0]);
            close(fd[1]);
        }
    }
}

/* PHYS stage by stage: a voice plucked every 0.4 s (as a sequence would), 3 voices, instructions per sample */
static uint64_t cnt[8], ovh;
#define STAGE(k, call) do { uint64_t a_ = instr_now(); call; cnt[k] += instr_now() - a_ - ovh; } while (0)
/* the counter's own cost between two readings (a system call): the smallest of many empty ones */
static uint64_t calibrate(void)
{
    uint64_t best = ~0ull, a, d;
    int i;
    for (i = 0; i < 2000; i++) {
        a = instr_now();
        d = instr_now() - a;
        if (d < best)
            best = d;
    }
    return best;
}

static void bench_comp(void)
{
    static const char *const NM[4] = {"MODAL", "STRNG", "MEMB", "SYMP"};
    uint32_t md, v, blk, nblk = 2 * FS / CTL;
    ovh = calibrate();
    printf("counter overhead per reading pair: %llu instr (subtracted)\n", (unsigned long long)ovh);
    for (md = 0; md < PM_COUNT; md++) {
        static phys_slot_t S[3];
        int32_t y[CTL], ax[CTL];
        uint32_t f0[3] = {0x01000000u, 0x01800000u, 0x02000000u}, fs[PX_NSYMP] = {0x03000000u, 0x04000000u, 0x06000000u};
        uint64_t total;
        memset(cnt, 0, sizeof cnt);
        for (v = 0; v < 3; v++)
            phys_reset(&S[v], md, 0x13579BDFu + v);
        for (blk = 0; blk < nblk; blk++) {
            for (v = 0; v < 3; v++) {
                phys_slot_t *s = &S[v];
                if (!(blk % (FS * 4 / 10 / CTL)))
                    (md == PM_MODAL || md == PM_MEMB ? (void)(s->u.m.trig = 1) : (void)(s->u.s.trig = 1));
                switch (md) {
                case PM_MODAL: {
                    px_modal_blk_t B;
                    STAGE(0, px_modal_block(&B, &s->u.m, f0[v], 40000, 52000, 56000, 60000, 3000, 0));
                    STAGE(1, px_modal_run(&B, &s->u.m, y, ax, CTL));
                    break;
                }
                case PM_MEMB: {
                    px_modal_blk_t B;
                    STAGE(0, px_memb_block(&B, &s->u.m, f0[v], 8000, 52000, 40000, 60000, 20000, 6192 * 40));
                    STAGE(1, px_modal_run(&B, &s->u.m, y, ax, CTL));
                    break;
                }
                case PM_STRING: {
                    px_string_blk_t B;
                    STAGE(0, px_string_block(&B, &s->u.s, f0[v], 28000, 40000, 45000, 60000, 0, 20000));
                    STAGE(1, px_string_excite(&B, &s->u.s, ax, CTL));
                    STAGE(2, px_string_run(&B, &s->u.s, ax, y, CTL));
                    break;
                }
                default: {
                    px_string_blk_t B;
                    STAGE(0, px_string_block(&B, &s->u.y.s, f0[v], 16384 - 92 * 129, 41000, 45400, 60000, 0, 0));
                    STAGE(1, px_string_excite(&B, &s->u.y.s, ax, CTL));
                    STAGE(2, px_string_run(&B, &s->u.y.s, ax, y, CTL));
                    STAGE(3, px_symp_block(&s->u.y, fs, 41000, 45400, 33000));
                    STAGE(4, px_symp_run(&s->u.y, y, y, CTL));
                    break;
                }
                }
            }
        }
        total = 0;
        for (v = 0; v < 8; v++)
            total += cnt[v];
        printf("%-6s per sample, 3 voices: block %.1f  excite|modal-run %.1f  string-run %.1f  symp-block %.1f  symp-run %.1f  | total %.1f\n",
               NM[md], (double)cnt[0] / (nblk * CTL), (double)cnt[1] / (nblk * CTL), (double)cnt[2] / (nblk * CTL),
               (double)cnt[3] / (nblk * CTL), (double)cnt[4] / (nblk * CTL), (double)total / (nblk * CTL));
    }
}

/* "hash": a long scenario per preset, FNV-1a 64 of every output sample: the same hash before and after a change means
 * the same sound, including what the 8 s goldens never reach (a held DRONE settles in ~30 s). Held notes; at 25 s another
 * key and a COUPLE / TOPO move; at 40 s everything released; at 50 s one key again; 70 s in all. */
static void bench_hash(const char *name)
{
    uint32_t e, pi;
    for (e = 0; e < NENGINES; e++) {
        if (!eng_ok(e) || (name && strcmp(ENGINES[e]->name, name)))
            continue;
        for (pi = 0; pi < ENGINES[e]->npresets; pi++) {
            static const uint8_t NOTES[8] = {48, 52, 55, 59, 60, 64, 67, 71};
            uint64_t h = 1469598103934665603ull;
            uint32_t k, i, nb = 70u * FS / CTL;
            int fd[2];
            pid_t pid;
            if (pipe(fd))
                exit(2);
            fflush(stdout);
            if (!(pid = fork())) {
                host_tracks_init();
                host_preset(&trk[0], e, pi);
                trk[0].p[P_VOICE] = V_POLY;
                trk[0].p[P_SUS] = 127;
                trk[0].p[P_AMODE] = 0;
                for (i = 0; i < 8; i++)
                    trk_note_on(&trk[0], NOTES[i], 100);
                for (k = 0; k < nb; k++) {
                    uint32_t t = k * CTL / FS;
                    if (k * CTL == 25u * FS) {
                        trk_note_on(&trk[0], 40, 90);
                        trk[0].p[P_E2] = (int16_t)(trk[0].p[P_E2] > 64 ? 30 : 100);
                        trk[0].p[P_E3] = (int16_t)(trk[0].p[P_E3] == 3 ? 4 : trk[0].p[P_E3]);
                    }
                    if (k * CTL == 40u * FS)
                        for (i = 0; i < 128; i++)
                            trk_note_off(&trk[0], i);
                    if (k * CTL == 50u * FS)
                        trk_note_on(&trk[0], 57, 100);
                    (void)t;
                    mix_block(last_out, CTL);
                    for (i = 0; i < 2 * CTL; i++) {
                        h ^= (uint32_t)last_out[i];
                        h *= 1099511628211ull;
                    }
                }
                if (write(fd[1], &h, sizeof h) != sizeof h)
                    _exit(1);
                _exit(0);
            }
            if (read(fd[0], &h, sizeof h) != sizeof h)
                h = 0;
            waitpid(pid, 0, 0);
            printf("hash %-6s %02u %-14s %016llx\n", ENGINES[e]->name, pi, ENGINES[e]->presets[pi].name, (unsigned long long)h);
            close(fd[0]);
            close(fd[1]);
        }
    }
}

int main(int argc, char **argv)
{
    int i;
    if (argc > 1 && !strcmp(argv[1], "hash")) {
        bench_hash(argc > 2 ? argv[2] : NULL);
        return 0;
    }
    if (argc > 1 && !strcmp(argv[1], "comp")) {
        bench_comp();
        return 0;
    }
    if (argc < 2)
        bench_presets(NULL);
    for (i = 1; i < argc; i++)
        bench_presets(argv[i]);
    return 0;
}
