/* SPDX-License-Identifier: GPL-3.0-only */
/* PHYS MODAL / MEMB block-coefficient cache: the cached and the uncached render are the same samples.
 * A tool (not part of the gate), run twice and the two lines compared:
 *   sed 's/^int main(int argc, char \*\*argv)/int regress_main(int argc, char **argv)/' tests/regress.c > build/pd/regress_nomain.inc
 *   cc -std=gnu11 -O2 -w -ffp-contract=off -Ibuild/gen -Ifirmware/src -Itests -Ibuild/pd tests/phys_cache_equal.c -lm -o build/pd/ce_a
 *   cc ... -DPHYS_NO_CACHE ... -o build/pd/ce_b ;  build/pd/ce_a ; build/pd/ce_b   (the hashes must be equal)
 * Held notes, retriggers, BRIT / DAMP / POS changes under the notes, MEMB BEND, model switches. */
#include "regress_nomain.inc"

int main(void)
{
    uint32_t e, p, b, ei = 0, h = 2166136261u, nb = 6 * FS / CTL;
    static const uint8_t NOTES[3] = {48, 55, 64};
    for (e = 0; e < NENGINES; e++)
        if (!strcmp(ENGINES[e]->name, "PHYS"))
            ei = e;
    for (p = 0; p < ENGINES[ei]->npresets; p++) {
        host_tracks_init();
        host_preset(&trk[0], ei, p);
        trk[0].p[P_VOICE] = V_POLY;
        trk[0].p[P_SUS] = 127;
        trk[0].p[P_AMODE] = 0;
        for (b = 0; b < nb; b++) {
            if (b == 0)
                for (uint32_t i = 0; i < 3; i++)
                    trk_note_on(&trk[0], NOTES[i], 100);
            if (b % (FS / CTL) == 0 && b)
                trk_note_on(&trk[0], NOTES[(b / (FS / CTL)) % 3u] + 12u, 90);            /* a retrigger a second */
            if (b == nb / 3) trk[0].p[P_E2] = (int16_t)(trk[0].p[P_E2] ^ 21);          /* BRIT under the notes */
            if (b == nb / 2) { trk[0].p[P_E3] = (int16_t)(trk[0].p[P_E3] ^ 17); trk[0].p[P_E4] = (int16_t)(trk[0].p[P_E4] ^ 9); }
            if (b == 2 * nb / 3) trk[0].p[P_E0] = (int16_t)((trk[0].p[P_E0] + 2) % 4);   /* the model, under the notes */
            mix_block(last_out, CTL);
            for (uint32_t i = 0; i < 2 * CTL; i++)
                h = (h ^ (uint32_t)last_out[i]) * 16777619u;
        }
    }
    printf("phys cache hash %08x\n", h);
    return 0;
}
