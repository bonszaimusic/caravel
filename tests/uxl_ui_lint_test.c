/* SPDX-License-Identifier: GPL-3.0-only */
/* UI rules lint (the UI rules), over every frame of tests/uxl_design_c_frames_test.c.
 * Reads the ink box of every text the firmware draws (gfx.c GFX_HOOK_TEXT) and reports, per frame and palette:
 *   CUT       a text cut by its canvas or ellipsised (rule 14); a free text (messages, names) may be ellipsised, except in the header
 *   OVERLAP   two texts whose ink boxes overlap by 2 px or more in both directions (rule 14)
 *   PHRASE    a rest frame (amber) with a text of three or more words, or two words with : , / (rule 4, explanatory text)
 *   NUMBER    a rest frame text that is a number with or without a unit (rule 5, graphic instead of number)
 *   DUPLICATE the same text of 4 or more characters twice in one rest frame (rule 3, one statement per view)
 * Texts listed in tests/ui_text_allowlist.txt (TEXT|CLASS|reason; CLASS O P W S G dup) are not reported as PHRASE, NUMBER
 * or DUPLICATE.
 *   SETPILLS  a row of single-digit set pills in the header (rule 7a), every frame
 * CUT, OVERLAP, SETPILLS, PHRASE, NUMBER and DUPLICATE are all errors (exit 1; since 2026-12-05 the allowlist is the only way out). UI_LINT_STRICT=0 turns the last three back into warnings for exploration. Rule 7 (page position) is not machine-checked yet.
 * Usage: uxl_ui_lint [REPORT_FILE]   (default build/ui_lint_report.txt; run from the checkout root) */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>
static void lint_text(int x0, int y0, int x1, int y1, const char *s, unsigned fl);
static void lint_frame(const char *name);
#define GFX_HOOK_TEXT(x0, y0, x1, y1, s, f) lint_text(x0, y0, x1, y1, s, f)
static void lint_blit(int x, int y, int r0, int w, int h);
#define GFX_HOOK_BLIT(x, y, r) lint_blit(x, y, r, cv_w, cv_h)
static void lint_begin(void);
#define GFX_HOOK_BEGIN() lint_begin()
#define GFX_HOOK_PIXELS(n) ((void)0)
#define UXL_FRAME_HOOK(name) lint_frame(name)
#define UXL_FRAMES_MAIN uxl_frames_main
#include "uxl_design_c_frames_test.c"

typedef struct { int x0, y0, x1, y1; unsigned fl; char s[40]; } lev_t;
static lev_t lev[600], scr[1200];
static unsigned nlev, nscr;
typedef struct { char kind[10]; char key[96]; unsigned frames; char first[48]; } lfind_t;
static lfind_t lfind[3000];
static unsigned nlfind, lframes;
static unsigned lcount[6];
static char allow[400][48];
static unsigned nallow;
static unsigned allow_dup[400];

static void lint_begin(void) { nlev = 0; }
static void lint_blit(int x, int y, int r0, int w, int h)
{
    unsigned k = 0;
    for (unsigned i = 0; i < nscr; i++)                 /* what this blit covers is gone */
        if (!(scr[i].x0 >= x && scr[i].x1 <= x + w && scr[i].y0 >= y + r0 && scr[i].y1 <= y + h)) scr[k++] = scr[i];
    nscr = k;
    for (unsigned i = 0; i < nlev && nscr < sizeof scr / sizeof scr[0]; i++) {
        lev_t b = lev[i];
        if (b.y1 <= r0) continue;
        if (b.y0 < r0) b.fl |= 2u;
        b.x0 += x; b.x1 += x; b.y0 += y; b.y1 += y;
        scr[nscr++] = b;
    }
    nlev = 0;
}
static void lint_text(int x0, int y0, int x1, int y1, const char *s, unsigned fl)
{
    if ((fl & 4u) || !s || !s[0] || !strcmp(s, "icon") || nlev >= sizeof lev / sizeof lev[0]) return;
    for (unsigned i = 0; i < nlev; i++)                 /* a frame is drawn twice: the same text in the same place once */
        if (lev[i].x0 == x0 && lev[i].y0 == y0 && !strncmp(lev[i].s, s, sizeof lev[i].s - 1u)) return;
    lev[nlev].x0 = x0; lev[nlev].y0 = y0; lev[nlev].x1 = x1; lev[nlev].y1 = y1; lev[nlev].fl = fl;
    snprintf(lev[nlev].s, sizeof lev[nlev].s, "%s", s);
    nlev++;
}
static int allowed(const char *s, int dup)
{
    for (unsigned i = 0; i < nallow; i++)
        if (!strcmp(allow[i], s) && (dup ? 1 : !allow_dup[i])) return 1;
    return 0;
}
static void add(const char *kind, const char *key, const char *frame)
{
    unsigned k = !strcmp(kind, "CUT") ? 0 : !strcmp(kind, "OVERLAP") ? 1 : !strcmp(kind, "SETPILLS") ? 2 : !strcmp(kind, "PHRASE") ? 3 : !strcmp(kind, "NUMBER") ? 4 : 5;
    lcount[k]++;
    for (unsigned i = 0; i < nlfind; i++)
        if (!strcmp(lfind[i].kind, kind) && !strcmp(lfind[i].key, key)) { lfind[i].frames++; return; }
    if (nlfind >= sizeof lfind / sizeof lfind[0]) return;
    snprintf(lfind[nlfind].kind, sizeof lfind[nlfind].kind, "%s", kind);
    snprintf(lfind[nlfind].key, sizeof lfind[nlfind].key, "%s", key);
    snprintf(lfind[nlfind].first, sizeof lfind[nlfind].first, "%s", frame);
    lfind[nlfind++].frames = 1;
}
static unsigned words(const char *s)
{
    unsigned n = 0, in = 0;
    for (; *s; s++) { if (*s == ' ') in = 0; else if (!in) { in = 1; n++; } }
    return n;
}
static int is_number(const char *s)
{
    const char *p = s;
    if (*p == 'x' && isdigit((unsigned char)p[1])) p++;
    if (*p == '-' || *p == '+') p++;
    if (!isdigit((unsigned char)*p)) return 0;
    while (isdigit((unsigned char)*p) || *p == '.') p++;
    if (*p == '/') { p++; while (isdigit((unsigned char)*p)) p++; }
    while (*p == ' ') p++;
    return !*p || !strcmp(p, "%") || !strcmp(p, "ms") || !strcmp(p, "s") || !strcmp(p, "dB") || !strcmp(p, "Hz") ||
           !strcmp(p, "BAR") || !strcmp(p, "BARS") || !strcmp(p, "st") || !strcmp(p, "ST");
}
static int is_ktag(const char *s) { return s[0] == 'K' && s[1] >= '1' && s[1] <= '4' && !s[2]; }
static void lint_frame(const char *name)
{
    int rest = strlen(name) > 3 && !strcmp(name + strlen(name) - 3, "_h0") && !strncmp(name, "amber", 5);
    lframes++;
    if (getenv("UI_LINT_DUMP") && !strcmp(getenv("UI_LINT_DUMP"), name)) {   /* debugging: every text of one frame with its ink box */
        for (unsigned i = 0; i < nscr; i++)
            printf("  %-28s x%3d..%3d y%3d..%3d fl%u\n", scr[i].s, scr[i].x0, scr[i].x1, scr[i].y0, scr[i].y1, scr[i].fl);
    }
    for (unsigned i = 0; i < nscr; i++) {
        const lev_t *a = &scr[i];
        char key[96];
        if (((a->fl & 1u) && (!(a->fl & 8u) || a->y1 <= 28)) || a->x0 < 0 || a->x1 > 240 || a->y0 < 0 || a->y1 > 240) { snprintf(key, sizeof key, "%s", a->s); add("CUT", key, name); }
        for (unsigned j = i + 1; j < nscr && !(a->fl & 2u); j++) {
            const lev_t *b = &scr[j];
            if (b->fl & 2u) continue;
            int ox = (a->x1 < b->x1 ? a->x1 : b->x1) - (a->x0 > b->x0 ? a->x0 : b->x0);
            int oy = (a->y1 < b->y1 ? a->y1 : b->y1) - (a->y0 > b->y0 ? a->y0 : b->y0);
            if (ox >= 2 && oy >= 2 && strcmp(a->s, b->s)) {
                snprintf(key, sizeof key, "%s | %s", a->s, b->s);
                add("OVERLAP", key, name);
            }
        }
        if (!rest || is_ktag(a->s)) continue;
        if (!allowed(a->s, 0)) {
            if (words(a->s) >= 3 || (words(a->s) == 2 && strpbrk(a->s, ":,/"))) add("PHRASE", a->s, name);
            else if (is_number(a->s)) add("NUMBER", a->s, name);
        }
        if (strlen(a->s) >= 4 && !allowed(a->s, 1))
            for (unsigned j = i + 1; j < nscr; j++)
                if (!strcmp(a->s, scr[j].s) && (a->x0 != scr[j].x0 || a->y0 != scr[j].y0)) { add("DUPLICATE", a->s, name); break; }
    }
    {                                                    /* rule 7a: the header has no row of 1 2 3 4 pills (every frame) */
        unsigned pills = 0;
        for (unsigned i = 0; i < nscr; i++)
            if (scr[i].y1 <= 26 && scr[i].x0 >= 96 && scr[i].x1 <= 184 && isdigit((unsigned char)scr[i].s[0]) && !scr[i].s[1]) pills++;
        if (pills >= 3) add("SETPILLS", "header set pills 1 2 3 4 (rule 7a)", name);
    }
    nlev = nscr = 0;
}
int main(int argc, char **argv)
{
    char *fa[3] = { argv[0], (char *)"-", NULL };
    const char *out = argc > 1 ? argv[1] : "build/ui_lint_report.txt";
    static const char *const kn[6] = { "CUT", "OVERLAP", "SETPILLS", "PHRASE", "NUMBER", "DUPLICATE" };
    FILE *f = fopen("tests/ui_text_allowlist.txt", "r");
    FILE *r;
    char line[160];
    while (f && fgets(line, sizeof line, f) && nallow < sizeof allow / sizeof allow[0]) {
        char *bar = strchr(line, '|');
        if (line[0] == '#' || !bar) continue;
        *bar = 0;
        allow_dup[nallow] = strstr(bar + 1, "dup|") == bar + 1;
        snprintf(allow[nallow++], sizeof allow[0], "%s", line);
    }
    if (f) fclose(f);
    uxl_frames_main(2, fa);
    r = fopen(out, "w");
    if (!r) { printf("ui lint: cannot write %s, no report\n", out); r = fopen("/dev/null", "w"); }
    fprintf(r, "UI rules lint over %u frames (the UI rules)\n", lframes);
    for (unsigned k = 0; k < 6; k++) {
        fprintf(r, "\n== %s (%u occurrences)\n", kn[k], lcount[k]);
        for (unsigned i = 0; i < nlfind; i++)
            if (!strcmp(lfind[i].kind, kn[k])) fprintf(r, "%5u frames  %-40s first: %s\n", lfind[i].frames, lfind[i].key, lfind[i].first);
    }
    fclose(r);
    printf("ui lint: cut %u, overlap %u, setpills %u (errors); phrase %u, number %u, duplicate %u (errors unless UI_LINT_STRICT=0) over %u frames; report %s\n",
           lcount[0], lcount[1], lcount[2], lcount[3], lcount[4], lcount[5], lframes, out);
    if (lcount[0] || lcount[1] || lcount[2]) return 1;                    /* rules 7a and 14 are errors */
    { const char *st = getenv("UI_LINT_STRICT"); if (st && !strcmp(st, "0")) return 0; }
    return (lcount[3] || lcount[4] || lcount[5]) ? 1 : 0;
}
