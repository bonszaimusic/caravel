/* SPDX-License-Identifier: GPL-3.0-only */
/* #56 SOUND P10: the seven engines (ANALOG, PHYS, SEM, HADES, DRONE, ENSEMBLE, NOISE), their models and waves, on the real 240x240
 * Web firmware (the production profile: shared pages, FX V2, track rails, SHIMMER off). A script-driven matrix over every
 * engine and every model / wave / filter type:
 *   descriptors   the label of each of the eight engine slots as the screen names it, per model (an independent table)
 *   catalogue     PLAY: the groups and their K1..K4, BUILD: the engine pages; every slot is bound or empty, none twice
 *   knobs         the real encoders, in PLAY and in BUILD: the bound parameter moves, nothing else does, the cue shows
 *   audio         the real voice code, bit-exact from a snapshot: every shown slot changes the sound in some context; the
 *                 slots that are silent in others (SEM STATE under BP/HP, HADES PW outside PULSE) say so on the screen
 *   switch        every engine to every engine under a held note, the catalogue and the sound follow
 *   storage       project save / load and the FORMAT 2 pack keep each slot, model and wave
 * Optional argv[1]: a directory (already exists) for the matrix report (sound56-matrix.txt). */
#define FELUCCA_HOME_PERF 1
#define FELUCCA_PERF_HW 1
#define FELUCCA_PAIR_MORPH 1
#define FELUCCA_CPU2 0
#define CARAVEL_ACTION_BANKS 1
#define FELUCCA_RANDOM_MORPH 1
#define CARAVEL_SLIM 1
#define CARAVEL_STASIS_EXPAND 1
#define CARAVEL_REVERB_MINIMAL 1
#define CARAVEL_STASIS2 1
#define CARAVEL_FORMAT2 1
#define CARAVEL_UX_CAPTURE 1
#define CARAVEL_STASIS_SCOPE_V6 1
#define CARAVEL_UX_BUILD_FX_PLAY_STYLE 1
#define CARAVEL_UX_LAYERS 1
#define CARAVEL_UX_EVOLVE 1
#define CARAVEL_ELASTIC_P1 1
#define CARAVEL_ELASTIC_PLAYABLE 1
#define CARAVEL_UX_SHARED_PAGES 1
#define CARAVEL_FX_ARCH_V2 1
#define CARAVEL_SHIMMER_OFF 1
#define CARAVEL_TRACK_RAILS 1
#define UXL_RAIL_STATS 1
#include "../web/emu/felucca_web.c"
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <math.h>
#if !UXL_SPACE_PLAY_B
#error "SOUND matrix requires the actual B renderer"
#endif

/* ------------------------------------------------------------ the expectation, written out ------------------------------- */
/* The six engines in the order the machine shows them (ENGINE_ORDER) and the names of their eight slots E0..E7 as the screen
 * says them. Typed here, not read from the engine tables, so a changed table fails the test. */
#define NE7 7u
static const char *const SND_NAME[NE7] = {"ANALOG", "PHYS", "SEM", "HADES", "DRONE", "ENSEMB", "NOISE"};
static const char *const SND_LBL[NE7][8] = {
    {"WAVE", "DTN", "MIX", "NOIS", "CUT", "RES", "DRV", "KTR"},
    {"MODEL", "STRC", "BRIT", "DAMP", "POS", "ACC", "BOW", "EXC"},
    {"OSC1", "OSC2", "DTN", "MIX", "CUT", "RES", "STATE", "VINT"},
    {"WAVE", "PW", "SUB1", "SUB2", "CUT", "RES", "DRV", "BODY"},
    {"WIDTH", "DTUNE", "COUPLE", "TOPO", "CHAR", "DRIFT", "RATE", "TONE"},
    {"REG", "MORPH", "TONE", "DRIFT", "ENS", "RATE", "TEXT", "MIX"},
    {"MODE", "COLR", "FREQ", "RES", "TRK", "DENS", "DRFT", "DIRT"},
};
/* the selector's values, by engine: how many models / waves the first slot has (ANALOG 7 waves, PHYS 4 models, SEM 4 and 4 waves,
 * HADES 3, DRONE's TOPO in slot 3 has 6, ENSEMBLE none, NOISE 4 modes) */
static const char *const L_WAVE[7] = {"SAW", "SQR", "TRI", "SIN", "PWM", "SYNC", "SUB"};
static const char *const L_MODEL[4] = {"MODAL", "STRNG", "MEMB", "SYMP"};
static const char *const L_SEMW[4] = {"SAW", "PULSE", "TRI", "PWM"};
static const char *const L_HADW[3] = {"OFF", "SAW", "PULSE"};
static const char *const L_TOPO[6] = {"PAIRS", "CHAIN", "RING", "CELLPAIR", "CELLCHN", "CELLRING"};
static const char *const L_SEMT[3] = {"STATE", "BP", "HP"};
static const char *const L_NZM[4] = {"ANLG", "DUST", "LFSR", "META"};
/* the name a slot has under the selected model / wave (the descriptor hooks: ANALOG SYNC / SUB, PHYS per model) */
static const char *expect_label(unsigned n, unsigned k, int sel)
{
    if (n == 0u && sel == 5 && k == 1u) return "SYNC";
    if (n == 0u && sel == 6 && k == 2u) return "SUB";
    if (n == 1u && sel == 2) { if (k == 1u) return "HARM"; if (k == 6u) return "BEND"; }
    if (n == 1u && sel == 3) { if (k == 1u) return "CHRD"; if (k == 4u) return "SYMP"; if (k == 6u) return "BUZZ"; }
    if (n == 6u && sel >= 2) { if (k == 5u) return "LEN"; if (k == 7u) return "CLK"; }   /* NOISE LFSR / META: the register, the clock */
    return SND_LBL[n][k];
}
/* PLAY's catalogue: groups (the K1..K4 of each), as an engine slot 0..7, or ATK / REL (the common knobs), -1 empty */
#define ATK_ 100
#define REL_ 101
static const uint8_t NGRP[NE7] = {3, 2, 2, 2, 2, 2, 2};
static const int16_t GRP[NE7][3][4] = {
    {{4, 5, ATK_, REL_}, {0, 1, 2, 3}, {6, 7, -1, -1}},
    {{1, 2, 3, 4}, {0, 5, 6, 7}, {-1, -1, -1, -1}},
    {{4, 5, 6, 7}, {0, 1, 2, 3}, {-1, -1, -1, -1}},
    {{4, 5, 6, 7}, {0, 1, 2, 3}, {-1, -1, -1, -1}},
    {{2, 4, 5, 7}, {0, 1, 3, 6}, {-1, -1, -1, -1}},
    {{1, 4, 2, 7}, {0, 3, 5, 6}, {-1, -1, -1, -1}},
    {{2, 3, 7, 1}, {0, 4, 5, 6}, {-1, -1, -1, -1}},
};
/* BUILD's engine pages, in order, per engine: the title and the parameters of K1..K4 (E0..E7 as 0..7, others by name) */
enum { X_NONE = 255, X_VCE = 200, X_GLD, X_GLMOD, X_PRIO, X_ALLOC, X_DTUNE, X_PAN, X_MUTE, X_FTYPE, X_SPRD, X_MORPH, X_LDSHP };
typedef struct { const char *title; uint8_t id[4]; } bpage_t;
static const bpage_t B_EDIT1 = {"EDIT 1", {0, 1, 2, 3}}, B_EDIT2 = {"EDIT 2", {4, 5, 6, 7}},
    B_VOICE = {"VOICE", {X_VCE, X_GLD, X_GLMOD, X_PRIO}}, B_VOICE2 = {"VOICE 2", {X_ALLOC, X_DTUNE, X_PAN, X_NONE}},
    B_MORE_A = {"MORE", {X_SPRD, X_MORPH, X_FTYPE, X_NONE}},
    B_MORE = {"MORE", {X_SPRD, X_NONE, X_NONE, X_NONE}}, B_SEM = {"SEM MODE", {X_FTYPE, X_LDSHP, X_SPRD, X_NONE}};
static const bpage_t *const BPAGES[NE7][7] = {
    {&B_EDIT1, &B_EDIT2, &B_VOICE, &B_VOICE2, &B_MORE_A, 0, 0},
    {&B_EDIT1, &B_EDIT2, &B_VOICE, &B_VOICE2, &B_MORE, 0, 0},
    {&B_EDIT1, &B_EDIT2, &B_SEM, &B_VOICE, &B_VOICE2, 0, 0},
    {&B_EDIT1, &B_EDIT2, &B_VOICE, &B_VOICE2, &B_MORE, 0, 0},
    {&B_EDIT1, &B_EDIT2, &B_VOICE, &B_VOICE2, &B_MORE, 0, 0},
    {&B_EDIT1, &B_EDIT2, &B_VOICE, &B_VOICE2, &B_MORE, 0, 0},
    {&B_EDIT1, &B_EDIT2, &B_VOICE, &B_VOICE2, &B_MORE, 0, 0},
};
static uint32_t xid(unsigned x)
{
    switch (x) {
    case X_VCE: return P_VOICE; case X_GLD: return P_GLIDE; case X_GLMOD: return P_GLMODE; case X_PRIO: return P_PRIO;
    case X_ALLOC: return P_ALLOC; case X_DTUNE: return P_DETUNE; case X_PAN: return P_PAN; case X_MUTE: return P_MUTE;
    case X_FTYPE: return P_FTYPE; case X_SPRD: return P_SPRD; case X_MORPH: return P_MORPH; case X_LDSHP: return P_LD_SHP;
    default: return x < 8u ? P_E0 + x : 0xFFFFu;
    }
}

/* ------------------------------------------------------------ the fixture ------------------------------------------------- */
static unsigned fails, checks;
#define CHECK(c, ...) do { checks++; if (!(c)) { fails++; if (fails < 60u) { printf("FAIL %s:%d ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } } while (0)
static FILE *rep;
#define REP(...) do { if (rep) fprintf(rep, __VA_ARGS__); } while (0)
static uint16_t before[240 * 240];
static void context(void)
{
    ui.home = ui.menu = ui.confirm = ui.layer = 0; ui.msg_t = ui.help_t = 0;
    uxl.play = 1; uxl.inter = uxl.hot_t = uxl.pv = uxl.cap_view = uxl.lvl = 0; ui.hot_t = 0;
    fm1_in.buttons = 0; fm1_in.notes = 0;
    uxl.area = UXL_SOUND; pl_committed.profile = PL_FULL; song.sel = 0;
    memset(&play_sets, 0, sizeof play_sets);
    play_sets.active = 1u; play_sets.custom = 2u;
    memset(play_sets.mask[1], 255, sizeof play_sets.mask[1]);
}
static void draw(void) { ui.force = 1; uxl_draw_play(); lcd_sync(); }
static void settle_ms(unsigned ms) { while (ms > 23u) { web_render(1024); ms -= 23u; } web_render(1024); }
/* the engine n of the six, on track t, with its own defaults and first preset (the machine's engine switch) */
static void use_engine(unsigned t, unsigned n)
{
    song.sel = (uint8_t)t;
    set_engine_of(&trk[t], ENGINE_ORDER[n]);
    trk[t].engine = trk[t].eng_req; trk[t].xf_on = 0;
}

/* ------------------------------------------------------------ selector contexts ------------------------------------------ */
/* every model / wave / filter type of an engine: ANALOG 7 waves x 3 filter types, PHYS 4 models, SEM 4 x 4 waves x 3 types,
 * HADES 3 waves, DRONE 6 topologies, ENSEMBLE 1, NOISE 4 modes */
static unsigned nctx(unsigned n) { static const uint8_t N[NE7] = {21, 4, 48, 3, 6, 1, 4}; return N[n]; }
/* writes context c of engine n into track t (the engine is set already); returns the selector the labels follow (ANALOG wave, PHYS model) */
static int apply_ctx(track_t *t, unsigned n, unsigned c)
{
    switch (n) {
    case 0: t->p[P_E0] = (int16_t)(c % 7u); t->p[P_FTYPE] = (int16_t)(c / 7u); return (int)(c % 7u);
    case 1: t->p[P_E0] = (int16_t)c; return (int)c;
    case 2: t->p[P_E0] = (int16_t)(c % 4u); t->p[P_E1] = (int16_t)((c / 4u) % 4u); t->p[P_FTYPE] = (int16_t)(c / 16u); return 0;
    case 3: t->p[P_E0] = (int16_t)c; return 0;
    case 4: t->p[P_E3] = (int16_t)c; return 0;
    case 6: t->p[P_E0] = (int16_t)c; if (c == 1u) t->p[P_E5] = 64; return (int)c;   /* DUST: with crackles (OPEN WIND's DENS 0 is silent) */
    default: return 0;
    }
}
static void ctx_name(unsigned n, unsigned c, char *o, unsigned sz)
{
    switch (n) {
    case 0: snprintf(o, sz, "WAVE %s TYPE %s", L_WAVE[c % 7u], c / 7u == 0u ? "LP" : c / 7u == 1u ? "BP" : "HP"); break;
    case 1: snprintf(o, sz, "MODEL %s", L_MODEL[c]); break;
    case 2: snprintf(o, sz, "OSC1 %s OSC2 %s TYPE %s", L_SEMW[c % 4u], L_SEMW[(c / 4u) % 4u], L_SEMT[c / 16u]); break;
    case 3: snprintf(o, sz, "WAVE %s", L_HADW[c]); break;
    case 4: snprintf(o, sz, "TOPO %s", L_TOPO[c]); break;
    case 6: snprintf(o, sz, "MODE %s%s", L_NZM[c], c == 1u ? " DENS 64" : ""); break;
    default: snprintf(o, sz, "-"); break;
    }
}

/* ------------------------------------------------------------ 1: descriptors ---------------------------------------------- */
static void descriptors(void)
{
    unsigned cases = 0;
    for (unsigned n = 0; n < NE7; n++) {
        CHECK(ENGINES[ENGINE_ORDER[n]] && !strcmp(ENGINES[ENGINE_ORDER[n]]->name, SND_NAME[n]), "engine %u name", n);
        for (unsigned c = 0; c < nctx(n); c++) {
            context(); use_engine(0, n);
            int sel = apply_ctx(&trk[0], n, c);
            for (unsigned k = 0; k < 8u; k++) {
                const param_desc_t *d = track_desc(&trk[0], P_E0 + k);
                const char *want = expect_label(n, k, sel);
                CHECK(d && d->label && !strcmp(d->label, want), "%s ctx %u slot E%u label '%s' want '%s'", SND_NAME[n], c, k, d ? d->label : "(null)", want);
                CHECK(d && d->max > d->min && d->def >= d->min && d->def <= d->max, "%s E%u range", SND_NAME[n], k);
                /* the name the screen draws is the one the handler writes: the same descriptor behind hp_desc */
                hp_ref_t r = {0}; r.kind = HP_TRACK; r.id = (uint16_t)(P_E0 + k); r.track = 0; r.engine = 255;
                CHECK(hp_desc(r) == d, "%s E%u hp_desc differs from track_desc", SND_NAME[n], k);
                cases++;
            }
        }
    }
    /* the selected model / wave names (the selector's own value names) */
    for (unsigned c = 0; c < 7u; c++) { context(); use_engine(0, 0); trk[0].p[P_E0] = (int16_t)c; char b[16]; const char *u; param_format(track_desc(&trk[0], P_E0), c, b, &u); CHECK(!strcmp(b, L_WAVE[c]), "ANALOG wave %u name '%s'", c, b); }
    for (unsigned c = 0; c < 4u; c++) { context(); use_engine(0, 1); char b[16]; const char *u; param_format(track_desc(&trk[0], P_E0), c, b, &u); CHECK(!strcmp(b, L_MODEL[c]), "PHYS model %u name '%s'", c, b); }
    for (unsigned c = 0; c < 4u; c++) for (unsigned o = 0; o < 2u; o++) { context(); use_engine(0, 2); char b[16]; const char *u; param_format(track_desc(&trk[0], P_E0 + o), c, b, &u); CHECK(!strcmp(b, L_SEMW[c]), "SEM osc%u wave %u name '%s'", o + 1u, c, b); }
    for (unsigned c = 0; c < 3u; c++) { context(); use_engine(0, 2); char b[16]; const char *u; param_format(track_desc(&trk[0], P_FTYPE), c, b, &u); CHECK(!strcmp(b, L_SEMT[c]), "SEM type %u name '%s'", c, b); }
    for (unsigned c = 0; c < 3u; c++) { context(); use_engine(0, 3); char b[16]; const char *u; param_format(track_desc(&trk[0], P_E0), c, b, &u); CHECK(!strcmp(b, L_HADW[c]), "HADES wave %u name '%s'", c, b); }
    /* (param_format copies five characters: the three cell topologies read CELLP, CELLC, CELLR) */
    for (unsigned c = 0; c < 6u; c++) { context(); use_engine(0, 4); char b[16]; const char *u; param_format(track_desc(&trk[0], P_E3), c, b, &u); CHECK(!strncmp(b, L_TOPO[c], 5) && strlen(b) <= 5u, "DRONE topo %u name '%s'", c, b); }
    /* a stored raw value survives a model / wave change: the slot is the same byte under a new name (F3 of the prep note) */
    for (unsigned n = 0; n < 2u; n++) {
        context(); use_engine(0, n);
        int16_t keep[8];
        for (unsigned c = 0; c < nctx(n); c++) {
            for (unsigned k = 1; k < 8u; k++) trk[0].p[P_E0 + k] = (int16_t)(11 + 13 * (int)k + (int)c);
            memcpy(keep, &trk[0].p[P_E0], sizeof keep);
            for (unsigned c2 = 0; c2 < nctx(n); c2++) {
                apply_ctx(&trk[0], n, c2);
                for (unsigned k = 1; k < 8u; k++) CHECK(trk[0].p[P_E0 + k] == keep[k], "%s raw E%u lost across model change %u->%u", SND_NAME[n], k, c, c2);
            }
        }
    }
    printf("descriptors: %u slot descriptors over every model and wave\n", cases);
}

/* ------------------------------------------------------------ 2: catalogue ----------------------------------------------- */
/* the label of a target as the shared slot snapshot (what the screen draws) says it */
static const char *tg_label(const uxl_tg_t *t) { hp_ref_t r = uxl_ref(t); const param_desc_t *d = hp_desc(r); return t->lab ? t->lab : d ? d->label : 0; }
static int is_empty_label(const char *l) { return !l || !l[0] || (l[0] == '-' && !l[1]); }
static void catalogue(void)
{
    unsigned slots = 0, pages = 0;
    for (unsigned n = 0; n < NE7; n++) {
        for (unsigned c = 0; c < nctx(n); c += (n == 2u ? 5u : 1u)) {
            context(); use_engine(0, n);
            int sel = apply_ctx(&trk[0], n, c);
            uint32_t ng = uxl_view_ng(UXL_SOUND), legacy = 0;
            uint8_t seen[8] = {0};
            for (uint32_t pos = 0; pos < ng; pos++) legacy += uxl_view_at(UXL_SOUND, pos) < 128u;
            CHECK(legacy == NGRP[n], "%s ctx %u: %u legacy groups, want %u", SND_NAME[n], c, legacy, NGRP[n]);
            for (uint32_t pos = 0; pos < legacy && pos < 3u; pos++) {
                uint32_t g = uxl_view_at(UXL_SOUND, pos); uxl_tg_t tg[4]; uxl_slot_t sv[4];
                uxl_group(UXL_SOUND, g, tg); uxl_slot_views(UXL_SOUND, g, sv);
                for (unsigned k = 0; k < 4u; k++) {
                    int w = GRP[n][pos][k];
                    if (w < 0) { CHECK(!tg[k].kind && sv[k].cue == UXL_CUE_EMPTY, "%s g%u K%u should be empty", SND_NAME[n], g, k + 1u); continue; }
                    uint32_t id = w == ATK_ ? P_ATK : w == REL_ ? P_REL : P_E0 + (uint32_t)w;
                    const char *want = w == ATK_ ? "ATK" : w == REL_ ? "REL" : expect_label(n, (unsigned)w, sel);
                    CHECK(tg[k].kind == HP_TRACK && tg[k].id == id, "%s g%u K%u bound to %u want %u", SND_NAME[n], g, k + 1u, tg[k].id, id);
                    CHECK(sv[k].desc && sv[k].label && !strcmp(sv[k].label, want), "%s g%u K%u shows '%s' want '%s'", SND_NAME[n], g, k + 1u, sv[k].label ? sv[k].label : "(null)", want);
                    CHECK(sv[k].cue != UXL_CUE_EMPTY, "%s g%u K%u is a dead slot", SND_NAME[n], g, k + 1u);
                    if (w < 8) { CHECK(!seen[w], "%s E%d on two keys", SND_NAME[n], w); seen[w] = 1; }
                    slots++;
                }
            }
            for (unsigned w = 0; w < 8u; w++) CHECK(seen[w], "%s E%u is not on any PLAY key", SND_NAME[n], w);
        }
    }
    /* BUILD: the engine pages, in order, and every PLAY key lands on them (LEAN shows every SOUND page) */
    for (unsigned n = 0; n < NE7; n++) {
        context(); use_engine(0, n); apply_ctx(&trk[0], n, 0);
        unsigned want = 0, got = 0;
        while (BPAGES[n][want]) want++;
        for (uint32_t i = 0; i < NPAGES; i++) {
            if (PAGES[i].fam != FAM_EDIT || !page_visible(i)) continue;
            const bpage_t *b = BPAGES[n][got];
            CHECK(b && !strcmp(PAGES[i].title, b->title), "%s BUILD page %u is '%s' want '%s'", SND_NAME[n], got, PAGES[i].title, b ? b->title : "(none)");
            if (b) for (unsigned k = 0; k < 4u; k++) {
                int16_t *vp = 0; const param_desc_t *d = page_desc(&PAGES[i], k, &vp);
                uint32_t id = xid(b->id[k]);
                if (b->id[k] == X_NONE) { CHECK(!d || is_empty_label(d->label), "%s %s K%u should be empty", SND_NAME[n], b->title, k + 1u); continue; }
                CHECK(d && !is_empty_label(d->label), "%s %s K%u has no descriptor", SND_NAME[n], b->title, k + 1u);
                CHECK(vp == &trk[0].p[id], "%s %s K%u writes the wrong byte", SND_NAME[n], b->title, k + 1u);
                if (b->id[k] < 8u) CHECK(d && !strcmp(d->label, expect_label(n, b->id[k], 0)), "%s %s K%u label", SND_NAME[n], b->title, k + 1u);
                slots++;
            }
            got++; pages++;
        }
        CHECK(got == want, "%s: %u visible EDIT pages, want %u", SND_NAME[n], got, want);
        /* no control twice, none lost (owner 2026-12-19): every parameter of the BUILD pages is on exactly one BUILD key and, in every
         * page set, on exactly one key of PLAY's SOUND ring (its own groups and the BUILD pages it adds) */
        for (unsigned set = 0; set < 3u; set++) {
            uint8_t play[P_COUNT] = {0}, build[P_COUNT] = {0};
            play_sets.active = (uint8_t)set; play_sets.custom = 0;
            uint32_t ng = uxl_view_ng(UXL_SOUND);
            for (uint32_t pos = 0; pos < ng; pos++) {
                uint32_t g = uxl_view_at(UXL_SOUND, pos); uxl_tg_t tg[4];
                if (g < 128u) { uxl_group(UXL_SOUND, g, tg); for (unsigned k = 0; k < 4u; k++) if (tg[k].kind) play[tg[k].id]++; }
                else for (unsigned k = 0; k < 4u; k++) if (page_desc(&PAGES[g - 128u], k, 0)) play[PAGES[g - 128u].id[k]]++;
            }
            for (uint32_t i = 0; i < NPAGES; i++)
                if (PAGES[i].fam == FAM_EDIT && page_visible(i))
                    for (unsigned k = 0; k < 4u; k++) if (page_desc(&PAGES[i], k, 0)) build[PAGES[i].id[k]]++;
            CHECK(ng == (n == 0u ? 6u : 5u), "%s set %u: %u pages in PLAY's SOUND", SND_NAME[n], set + 1u, ng);
            for (unsigned id = 0; id < P_COUNT; id++) {
                CHECK(build[id] <= 1u, "%s: parameter %u on %u BUILD keys", SND_NAME[n], id, build[id]);
                CHECK(play[id] <= 1u, "%s set %u: parameter %u on %u PLAY keys", SND_NAME[n], set + 1u, id, play[id]);
                CHECK(!build[id] || play[id], "%s set %u: parameter %u of BUILD is not in PLAY", SND_NAME[n], set + 1u, id);
            }
        }
    }
    printf("catalogue: %u slots on %u BUILD pages, all bound, every parameter once in PLAY and once in BUILD\n", slots, pages);
}

/* ------------------------------------------------------------ 3: knobs ------------------------------------------------------ */
typedef struct { int16_t t[NTRK][P_COUNT]; int16_t g[G_COUNT]; uint8_t engine[NTRK], req[NTRK]; } world_t;
static void world_take(world_t *w)
{
    for (unsigned i = 0; i < NTRK; i++) { memcpy(w->t[i], trk[i].p, sizeof w->t[i]); w->engine[i] = trk[i].engine; w->req[i] = trk[i].eng_req; }
    memcpy(w->g, song.g, sizeof w->g);
}
/* number of bytes (track parameters, globals, engines) that differ from w; *first the first differing track parameter id */
static unsigned world_diff(const world_t *w, int *first)
{
    unsigned d = 0;
    if (first) *first = -1;
    for (unsigned i = 0; i < NTRK; i++) {
        for (unsigned k = 0; k < P_COUNT; k++) if (trk[i].p[k] != w->t[i][k]) { if (first && *first < 0) *first = (int)(i * 1000u + k); d++; }
        d += trk[i].engine != w->engine[i] || trk[i].eng_req != w->req[i];
    }
    for (unsigned k = 0; k < G_COUNT; k++) d += song.g[k] != w->g[k];
    return d;
}
static unsigned body_diff(void)
{
    unsigned d = 0;
    for (unsigned i = 28u * 240u; i < 198u * 240u; i++) d += before[i] != web_screen()[i];
    return d;
}
static void redraw(int play) { ui.force = 1; if (play) uxl_draw_play(); else ui_draw(); lcd_sync(); }
/* one slot, by the real encoder: the bound parameter moves (and only it), the cue shows, the screen follows */
static unsigned bound_turns, inert_turns;
static void turn_slot(int play, unsigned k, uint32_t id, const param_desc_t *d, const char *where)
{
    world_t w;
    if (d) {
        int32_t mid = d->min + (d->max - d->min) / 2;
        trk[0].p[id] = (int16_t)mid;
    }
    ui.hot_t = uxl.hot_t = 0; redraw(play); memcpy(before, web_screen(), sizeof before);
    world_take(&w);
    web_enc(EN_K1 + k, 1); ui_input();
    int first;
    unsigned dif = world_diff(&w, &first);
    if (d) {
        CHECK(dif == 1u && first == (int)id, "%s K%u: %u bytes moved (first %d), want exactly %u", where, k + 1u, dif, first, id);
        CHECK(trk[0].p[id] != w.t[0][id], "%s K%u: the parameter did not move", where, k + 1u);
        CHECK(play ? (uxl.hot_t && uxl.hot_k == k) : (ui.hot_t && ui.hot_col == k), "%s K%u: no turn cue", where, k + 1u);
        redraw(play);
        CHECK(body_diff() > 0, "%s K%u: the screen did not change", where, k + 1u);
        web_enc(EN_K1 + k, -1); ui_input();
        CHECK(trk[0].p[id] == w.t[0][id], "%s K%u: turning back did not restore", where, k + 1u);
        bound_turns++;
    } else {
        CHECK(dif == 0u, "%s K%u: an empty slot moved %u bytes (first %d)", where, k + 1u, dif, first);
        inert_turns++;
    }
    ui.hot_t = uxl.hot_t = 0;
}
static void knobs(void)
{
    char where[64];
    for (unsigned n = 0; n < NE7; n++) {
        /* PLAY, every group of the SOUND area (the legacy groups; the extra ones are BUILD's pages, entered by the same keys) */
        for (unsigned c = 0; c < nctx(n); c += (n == 2u ? 7u : n == 0u ? 4u : 1u)) {
            context(); use_engine(0, n); apply_ctx(&trk[0], n, c);
            uint32_t ng = uxl_view_ng(UXL_SOUND);
            for (uint32_t pos = 0; pos < ng; pos++) {
                uint32_t g = uxl_view_at(UXL_SOUND, pos);
                context(); uxl.area = UXL_SOUND;
                uxl_group_set(UXL_SOUND, g);
                if (g >= 128u) { /* an extra group is BUILD's own page: its slots are page_desc's */
                    const page_t *pg = &PAGES[g - 128u];
                    for (unsigned k = 0; k < 4u; k++) {
                        int16_t *vp = 0; const param_desc_t *d = page_desc(pg, k, &vp);
                        if (d && is_empty_label(d->label)) d = 0;
                        snprintf(where, sizeof where, "PLAY %s %s ctx %u", SND_NAME[n], pg->title, c);
                        context(); uxl.area = UXL_SOUND; uxl_group_set(UXL_SOUND, g); uxl.play = 1;
                        turn_slot(0, k, vp ? (uint32_t)(vp - trk[0].p) : 0u, d, where);
                    }
                    continue;
                }
                uxl_tg_t tg[4]; uxl_group(UXL_SOUND, g, tg);
                for (unsigned k = 0; k < 4u; k++) {
                    const param_desc_t *d = tg[k].kind ? hp_desc(uxl_ref(&tg[k])) : 0;
                    snprintf(where, sizeof where, "PLAY %s g%u ctx %u", SND_NAME[n], g, c);
                    context(); uxl.area = UXL_SOUND; uxl_group_set(UXL_SOUND, g);
                    turn_slot(1, k, tg[k].id, d, where);
                }
            }
        }
        /* BUILD: each engine page */
        context(); use_engine(0, n); apply_ctx(&trk[0], n, 0);
        for (uint32_t i = 0; i < NPAGES; i++) {
            if (PAGES[i].fam != FAM_EDIT || !page_visible(i)) continue;
            for (unsigned k = 0; k < 4u; k++) {
                int16_t *vp = 0; const param_desc_t *d = page_desc(&PAGES[i], k, &vp);
                if (d && is_empty_label(d->label)) d = 0;
                snprintf(where, sizeof where, "BUILD %s %s", SND_NAME[n], PAGES[i].title);
                context(); uxl.play = 0; ui.page = (uint8_t)i; ui.fam_last[FAM_EDIT] = (uint8_t)i;
                turn_slot(0, k, vp ? (uint32_t)(vp - trk[0].p) : 0u, d, where);
            }
        }
    }
    context();
    printf("knobs: %u bound turns (parameter, cue, screen, restore) and %u empty slots that stay inert\n", bound_turns, inert_turns);
}

/* ------------------------------------------------------------ 4: audio, bit-exact -------------------------------------------- */
/* The real voice code (engine_block, track_render, and ens_post for ENSEMBLE: the part's own mix stage) on track 1, from one
 * snapshot of the track, its engine memory, the modulation state and the voice clock: the same setting renders the same samples,
 * so any difference between two settings is the setting. Silence thresholds are not used. */
#define NBLK 160u
typedef struct { float s[NBLK * CTL]; } wav_t;
static track_t sn_trk; static uint8_t sn_mem[sizeof eng_mem[0]], sn_own; static modw_t sn_mod; static uint32_t sn_vage, sn_eb; static int sn_have;
static void snap_put(void)
{
    if (!sn_have) { sn_trk = trk[0]; memcpy(sn_mem, &eng_mem[0], sizeof sn_mem); sn_own = eng_mem_owner[0]; sn_mod = MOD(&trk[0]); sn_vage = vage; sn_eb = ens_blocks; sn_have = 1; return; }
    trk[0] = sn_trk; memcpy(&eng_mem[0], sn_mem, sizeof sn_mem); eng_mem_owner[0] = sn_own; MOD(&trk[0]) = sn_mod; vage = sn_vage; ens_blocks = sn_eb;
}
static void blocks(unsigned nb, wav_t *o, unsigned at)
{
    for (unsigned b = 0; b < nb; b++) {
        int32_t out[CTL];
        ens_blocks++; engine_block(&trk[0]); track_render(&trk[0], out, CTL);
        if (trk[0].engine == ENGI_ENSEMBLE) ens_post(&trk[0], out, CTL, 0);
        if (o) for (unsigned i = 0; i < CTL; i++) o->s[(at + b) * CTL + i] = (float)out[i] / 8388608.0f;
    }
}
typedef struct { int id, val; } set_t;
/* engine n (its first preset), the settings, then one note 57 held for NBLK blocks, from its attack */
static void note_render(wav_t *o, unsigned n, const set_t *st, unsigned ns)
{
    snap_put(); song.sel = 0;
    set_engine_of(&trk[0], ENGINE_ORDER[n]);
    for (unsigned i = 0; i < ns; i++) trk[0].p[st[i].id] = (int16_t)st[i].val;
    engine_block(&trk[0]);
    trk_note_on(&trk[0], 57, 110);
    blocks(NBLK, o, 0);
}
static double rms_of(const wav_t *a) { double d = 0; for (unsigned i = 0; i < NBLK * CTL; i++) d += (double)a->s[i] * a->s[i]; return sqrt(d / (NBLK * CTL)); }
/* relative difference of two renderings: 0 = the same samples */
static double wdiff(const wav_t *a, const wav_t *b)
{
    double n = 0, d = 0;
    for (unsigned i = 0; i < NBLK * CTL; i++) { double x = (double)a->s[i] - b->s[i]; n += x * x; d += (double)a->s[i] * a->s[i] + (double)b->s[i] * b->s[i]; }
    return d > 0 ? sqrt(n / d) : (n > 0 ? 1e9 : 0);
}
/* brightness: the share of the signal's change from sample to sample (a spectral centroid without a transform) */
static double bright(const wav_t *a)
{
    double n = 0, d = 0, p = 0;
    for (unsigned i = 0; i < NBLK * CTL; i++) { double x = a->s[i] - p; p = a->s[i]; n += x * x; d += (double)a->s[i] * a->s[i]; }
    return d > 0 ? sqrt(n / d) : 0;
}
static wav_t Wa, Wb, Wc;
/* the settings of context c of engine n as snapshot writes (the same table as apply_ctx) */
static unsigned ctx_set(unsigned n, unsigned c, set_t *st)
{
    switch (n) {
    case 0: st[0] = (set_t){P_E0, (int)(c % 7u)}; st[1] = (set_t){P_FTYPE, (int)(c / 7u)}; return 2;
    case 1: st[0] = (set_t){P_E0, (int)c}; return 1;
    case 2: st[0] = (set_t){P_E0, (int)(c % 4u)}; st[1] = (set_t){P_E1, (int)((c / 4u) % 4u)}; st[2] = (set_t){P_FTYPE, (int)(c / 16u)}; return 3;
    case 3: st[0] = (set_t){P_E0, (int)c}; return 1;
    case 4: st[0] = (set_t){P_E3, (int)c}; return 1;
    case 6: st[0] = (set_t){P_E0, (int)c}; if (c == 1u) { st[1] = (set_t){P_E5, 64}; return 2; } return 1;
    default: return 0;
    }
}
/* where a slot is silent by design: SEM STATE morphs the filter only while TYPE is STATE (BP and HP are single outputs),
 * HADES PW shapes the pulse only while the wave is PULSE (settled; the waves OFF and SAW do not use it) */
static int expect_inert(unsigned n, unsigned k, unsigned c)
{
    if (n == 2u && k == 6u) return c / 16u != 0u;
    if (n == 3u && k == 1u) return c != 2u;
    return 0;
}
static unsigned audio_cases, audio_inert;
static void audio(void)
{
    char cn[96];
    for (unsigned n = 0; n < NE7; n++) {
        unsigned silent_ctx[8] = {0}, shown[8] = {0};
        REP("== %s\n", SND_NAME[n]);
        for (unsigned c = 0; c < nctx(n); c++) {
            set_t st[8]; unsigned ns = ctx_set(n, c, st);
            ctx_name(n, c, cn, sizeof cn);
            for (unsigned k = 0; k < 8u; k++) {
                const param_desc_t *d = &ENGINES[ENGINE_ORDER[n]]->edit[k];
                set_t s2[8]; memcpy(s2, st, sizeof st);
                int isel = 0;
                for (unsigned q = 0; q < ns; q++) isel |= st[q].id == (int)(P_E0 + k);
                if (isel) continue;                                  /* the selector itself: see models() */
                int lo = d->min, hi = d->max, mid = (lo + hi) / 2;
                s2[ns] = (set_t){(int)(P_E0 + k), lo}; note_render(&Wa, n, s2, ns + 1u);
                s2[ns].val = mid;                      note_render(&Wb, n, s2, ns + 1u);
                s2[ns].val = hi;                       note_render(&Wc, n, s2, ns + 1u);
                double mx = wdiff(&Wa, &Wb), y = wdiff(&Wa, &Wc), z = wdiff(&Wb, &Wc);
                if (y > mx) mx = y;
                if (z > mx) mx = z;
                int inert = mx < 1e-9;
                shown[k]++; silent_ctx[k] += (unsigned)inert; audio_cases++;
                CHECK(inert == expect_inert(n, k, c), "%s %s %s: %s", SND_NAME[n], SND_LBL[n][k], cn, inert ? "silent where it should sound" : "sounds where it should be silent");
                /* the screen's cue follows the sound: NO EFFECT exactly where the slot is silent and set away from its neutral value
                 * (SEM STATE 0, HADES PW 64), never on a slot that sounds */
                for (unsigned h = 0; h < 2u; h++) {
                    int v = h ? hi : lo, neutral = n == 2u && k == 6u ? 0 : n == 3u && k == 1u ? 64 : v;
                    snap_put(); set_engine_of(&trk[0], ENGINE_ORDER[n]);
                    for (unsigned q = 0; q < ns; q++) trk[0].p[st[q].id] = (int16_t)st[q].val;
                    trk[0].p[P_E0 + k] = (int16_t)v;
                    CHECK(uxl_sound_noeffect_id(&trk[0], P_E0 + k) == (inert && v != neutral), "%s %s %s value %d: cue %s", SND_NAME[n], SND_LBL[n][k], cn, v,
                          inert ? "missing" : "on a slot that sounds");
                }
            }
        }
        for (unsigned k = 0; k < 8u; k++) {
            if (shown[k]) REP("  E%u %-6s silent in %u of %u contexts%s\n", k, SND_LBL[n][k], silent_ctx[k], shown[k], silent_ctx[k] ? "  (by design: marked on the screen)" : "");
            audio_inert += silent_ctx[k];
            CHECK(!shown[k] || silent_ctx[k] < shown[k], "%s %s never changes the sound (a dead slot)", SND_NAME[n], SND_LBL[n][k]);
        }
    }
    printf("audio: %u slot x context renderings bit-exact; %u silent by design (SEM STATE under BP/HP, HADES PW outside PULSE), no dead slot\n", audio_cases, audio_inert);
}
/* the model / wave / filter type itself: every value sounds different from every other (a model that sounds like another is a dead entry).
 * One designed exception: PWM takes its width from the shape (ENV DEST SHP, LFO SHP, the matrix), which rests at the middle, so it is a
 * square (ANALOG SQR, SEM PULSE) until the shape moves; with the envelope on the shape it is not. */
static void models(void)
{
    static const struct { unsigned n; int id; unsigned nv; int pwm_a, pwm_b; } M[] = {
        {0, P_E0, 7, 1, 4}, {0, P_FTYPE, 3, -1, -1}, {1, P_E0, 4, -1, -1},
        {2, P_E0, 4, 1, 3}, {2, P_E1, 4, 1, 3}, {2, P_FTYPE, 3, -1, -1},
        {3, P_E0, 3, -1, -1}, {4, P_E3, 6, -1, -1}, {6, P_E0, 4, -1, -1},
    };
    static wav_t W[7], V[7];
    unsigned pairs = 0, squares = 0;
    for (unsigned m = 0; m < sizeof M / sizeof M[0]; m++) {
        for (unsigned v = 0; v < M[m].nv; v++) {
            set_t st[4]; unsigned ns = 0;
            st[ns++] = (set_t){M[m].id, (int)v};
            if (M[m].n == 2u && M[m].id == P_E1) st[ns++] = (set_t){P_E3, 127};     /* OSC2 only sounds with MIX up */
            if (M[m].n == 2u && M[m].id == P_E0) st[ns++] = (set_t){P_E3, 0};       /* OSC1 alone */
            note_render(&W[v], M[m].n, st, ns);
            st[ns++] = (set_t){P_ED_SHP, 127};                                      /* the envelope moves the shape */
            note_render(&V[v], M[m].n, st, ns);
        }
        for (unsigned a = 0; a < M[m].nv; a++) for (unsigned b = a + 1u; b < M[m].nv; b++) {
            int sq = (int)a == M[m].pwm_a && (int)b == M[m].pwm_b;
            pairs++;
            if (sq) {
                CHECK(wdiff(&W[a], &W[b]) < 1e-9, "%s PWM at rest should be the square", SND_NAME[M[m].n]);
                CHECK(wdiff(&V[a], &V[b]) > 1e-4, "%s PWM with the envelope on the shape sounds like the square", SND_NAME[M[m].n]);
                squares++;
            } else {
                CHECK(wdiff(&W[a], &W[b]) > 1e-4, "%s selector %d: values %u and %u sound the same", SND_NAME[M[m].n], M[m].id, a, b);
            }
        }
    }
    printf("models: %u model / wave / type pairs sound different (%u PWM pairs equal the square until the shape moves)\n", pairs, squares);
}
/* "bound to what the screen says": the slots named CUT / BRIT / TONE make the sound brighter when turned up, DAMP shortens it */
static void semantics(void)
{
    static const struct { unsigned n, k; } BR[] = {{0, 4}, {2, 4}, {3, 4}, {1, 2}, {4, 7}, {5, 2}, {6, 2}};
    unsigned ok = 0;
    for (unsigned i = 0; i < sizeof BR / sizeof BR[0]; i++) {
        unsigned n = BR[i].n, k = BR[i].k;
        const param_desc_t *d = &ENGINES[ENGINE_ORDER[n]]->edit[k];
        set_t st[1] = {{(int)(P_E0 + k), d->min}};
        note_render(&Wa, n, st, 1); st[0].val = d->max; note_render(&Wb, n, st, 1);
        CHECK(bright(&Wb) > bright(&Wa), "%s %s: turned up is not brighter (%.4f -> %.4f)", SND_NAME[n], SND_LBL[n][k], bright(&Wa), bright(&Wb));
        ok += bright(&Wb) > bright(&Wa);
        REP("  %s %s brightness %.4f -> %.4f\n", SND_NAME[n], SND_LBL[n][k], bright(&Wa), bright(&Wb));
    }
    printf("semantics: %u of %zu brightness slots (CUT, BRIT, TONE) get brighter when turned up\n", ok, sizeof BR / sizeof BR[0]);
}


/* ------------------------------------------------------------ 5: the common sound slots (VOICE, VOICE 2, FILTER, MORE, SEM MODE) */
/* two note sequences: a chord with overlaps (voice mode, priority, glide, unison), and a repeated figure with short notes and a
 * long release (allocation: which voice a note takes) */
#define NSCEN 2u
static void chord_render(wav_t *o, unsigned n, const set_t *st, unsigned ns, unsigned scen)
{
    snap_put(); song.sel = 0;
    set_engine_of(&trk[0], ENGINE_ORDER[n]);
    for (unsigned i = 0; i < ns; i++) trk[0].p[st[i].id] = (int16_t)st[i].val;
    if (scen) trk[0].p[P_REL] = 25;
    engine_block(&trk[0]);
    for (unsigned b = 0; b < NBLK; b++) {
        if (!scen) {
            if (b == 0u) trk_note_on(&trk[0], 57, 110);
            if (b == 30u) trk_note_on(&trk[0], 64, 100);
            if (b == 60u) trk_note_on(&trk[0], 52, 100);
            if (b == 100u) trk_note_off(&trk[0], 64);
        } else {
            static const uint8_t N[6] = {57, 64, 57, 62, 64, 57};
            if (b % 24u == 0u && b / 24u < 6u) trk_note_on(&trk[0], N[b / 24u], 100);
            if (b % 24u == 12u && b / 24u < 6u) trk_note_off(&trk[0], N[b / 24u]);
        }
        blocks(1, o, b);
    }
}
static unsigned common_cases;
static void common_slots(void)
{
    static const struct { int id, hi; const char *name; int cue; } S[] = {
        {P_VOICE, 3, "VCE", 0}, {P_GLIDE, 127, "GLD", 0}, {P_GLMODE, 1, "GLMOD", 1}, {P_PRIO, 2, "PRIO", 1}, {P_ALLOC, 1, "ALLOC", 1}, {P_DETUNE, 127, "DTUNE", 1}};
    for (unsigned n = 0; n < NE7; n++) {
        unsigned live[6] = {0}, tried[6] = {0};
        REP("== %s common slots\n", SND_NAME[n]);
        for (unsigned vce = 0; vce < 4u; vce++) for (unsigned gld = 0; gld < 2u; gld++) for (unsigned sl = 1; sl < 6u; sl++) {
            if (S[sl].id == P_GLIDE && gld) continue;                               /* the slot is the coordinate */
            if (vce == V_UNISON && S[sl].id != P_DETUNE) {                          
/* UNISON draws random start phases (voice.c mono_play, a function static): not repeatable; the rule alone */
                set_t a[1] = {{P_VOICE, (int)vce}}; snap_put(); set_engine_of(&trk[0], ENGINE_ORDER[n]);
                trk[0].p[P_VOICE] = (int16_t)vce; trk[0].p[P_GLIDE] = (int16_t)(gld ? 60 : 0); trk[0].p[S[sl].id] = (int16_t)S[sl].hi; (void)a;
                if (S[sl].cue) CHECK(uxl_sound_noeffect_id(&trk[0], (unsigned)S[sl].id) == (S[sl].id == P_GLMODE ? !gld : S[sl].id == P_ALLOC ? 1 : 0), "%s %s under UNISON", SND_NAME[n], S[sl].name);
                continue;
            }
            const param_desc_t *d = &TP[S[sl].id];
            set_t a[3] = {{P_VOICE, (int)vce}, {P_GLIDE, gld ? 60 : 0}, {S[sl].id, d->min}};
            int audible = 0;
            for (unsigned sc = 0; sc < NSCEN; sc++) {
                a[2].val = d->min; chord_render(&Wa, n, a, 3, sc);
                a[2].val = S[sl].hi; chord_render(&Wb, n, a, 3, sc);
                audible |= wdiff(&Wa, &Wb) > 1e-9;
            }
            tried[sl]++; live[sl] += (unsigned)audible; common_cases++;
            REP("    %s %s VCE %s GLD %s: %s\n", SND_NAME[n], S[sl].name, N_VOICE[vce], gld ? "on" : "off", audible ? "audible" : "silent");
            if (S[sl].cue) {      /* the screen says "no effect" exactly where the slot is silent (it is set away from its neutral value) */
                snap_put(); set_engine_of(&trk[0], ENGINE_ORDER[n]);
                trk[0].p[P_VOICE] = (int16_t)vce; trk[0].p[P_GLIDE] = (int16_t)(gld ? 60 : 0); trk[0].p[S[sl].id] = (int16_t)S[sl].hi;
                CHECK(uxl_sound_noeffect_id(&trk[0], (unsigned)S[sl].id) == !audible, "%s %s VCE %s GLD %s: %s", SND_NAME[n], S[sl].name,
                      N_VOICE[vce], gld ? "on" : "off", audible ? "audible but marked NO EFFECT" : "silent and not marked");
            }
        }
        for (unsigned a = 0; a < 4u; a++) for (unsigned b = a + 1u; b < 4u; b++) {
            set_t sa[1] = {{P_VOICE, (int)a}}, sb[1] = {{P_VOICE, (int)b}};
            int audible = 0;
            for (unsigned sc = 0; sc < NSCEN; sc++) { chord_render(&Wa, n, sa, 1, sc); chord_render(&Wb, n, sb, 1, sc); audible |= wdiff(&Wa, &Wb) > 1e-9; }
            tried[0]++; live[0] += (unsigned)audible;
            if (!audible) REP("    VCE %s and %s sound the same on %s\n", N_VOICE[a], N_VOICE[b], SND_NAME[n]);
        }
        for (unsigned sl = 0; sl < 6u; sl++) {
            REP("  %-6s changes the sound in %u of %u settings\n", S[sl].name, live[sl], tried[sl]);
            CHECK(live[sl] > 0 || (S[sl].id == P_ALLOC && (!ENGINES[ENGINE_ORDER[n]]->keep || ENGINE_ORDER[n] == ENGI_NOISE)) || (S[sl].id == P_DETUNE && n == 4u),
                  "%s %s is a dead slot and not marked", SND_NAME[n], S[sl].name);
        }
    }
    printf("common: %u VOICE slot x setting renderings; ALLOC (PHYS, DRONE, NOISE) and DTUNE (DRONE) never sound and say NO EFFECT when set\n", common_cases);
}

/* SEM MODE's SHP (the LFO's reach on the pulse width): sounds only with a PWM oscillator, and says NO EFFECT otherwise */
static void sem_shape(void)
{
    unsigned heard = 0, quiet = 0;
    for (unsigned w1 = 0; w1 < 4u; w1++) for (unsigned w2 = 0; w2 < 4u; w2++) {
        set_t a[4] = {{P_E0, (int)w1}, {P_E1, (int)w2}, {P_E3, 64}, {P_LD_SHP, -64}}, b[4];
        memcpy(b, a, sizeof a); b[3].val = 63;
        note_render(&Wa, 2, a, 4); note_render(&Wb, 2, b, 4);
        int audible = wdiff(&Wa, &Wb) > 1e-9, pwm = w1 == 3u || w2 == 3u;
        CHECK(audible == pwm, "SEM SHP with OSC1 %s OSC2 %s: %s", L_SEMW[w1], L_SEMW[w2], audible ? "sounds without a PWM oscillator" : "silent with a PWM oscillator");
        snap_put(); set_engine_of(&trk[0], ENGINE_ORDER[2]); trk[0].p[P_E0] = (int16_t)w1; trk[0].p[P_E1] = (int16_t)w2; trk[0].p[P_LD_SHP] = 63;
        CHECK(uxl_sound_noeffect_id(&trk[0], P_LD_SHP) == !audible, "SEM SHP cue with OSC1 %s OSC2 %s", L_SEMW[w1], L_SEMW[w2]);
        trk[0].p[P_LD_SHP] = 0; CHECK(!uxl_sound_noeffect_id(&trk[0], P_LD_SHP), "SEM SHP at 0 is neutral");
        heard += (unsigned)audible; quiet += (unsigned)!audible;
    }
    printf("sem shape: SHP sounds in %u of 16 oscillator pairs (those with PWM), says NO EFFECT in %u\n", heard, quiet);
}


/* ------------------------------------------------------------ 6: what the screen says --------------------------------------- */
static uint16_t shot[2][240 * 240];
static unsigned ink_box(const uint16_t *f, int x0, int y0, int x1, int y1)
{
    unsigned n = 0;
    for (int y = y0; y < y1; y++) for (int x = x0; x < x1; x++) n += f[y * 240 + x] != __builtin_bswap16(T_BG) && f[y * 240 + x] != __builtin_bswap16(T_SURF);
    return n;
}
static unsigned box_diff(const uint16_t *a, const uint16_t *b, int x0, int y0, int x1, int y1)
{
    unsigned n = 0;
    for (int y = y0; y < y1; y++) for (int x = x0; x < x1; x++) n += a[y * 240 + x] != b[y * 240 + x];
    return n;
}
static void dump_ppm(const char *name, const uint16_t *p)
{
    const char *dir = getenv("SOUND56_FRAMES"); char path[512];
    if (!dir || !dir[0]) return;
    snprintf(path, sizeof path, "%s/%s.ppm", dir, name);
    FILE *f = fopen(path, "wb"); if (!f) return;
    fputs("P6\n240 240\n255\n", f);
    for (unsigned i = 0; i < 240u * 240u; i++) { uint16_t c = __builtin_bswap16(p[i]); fputc(((c >> 11) & 31u) * 255u / 31u, f); fputc(((c >> 5) & 63u) * 255u / 63u, f); fputc((c & 31u) * 255u / 31u, f); }
    fclose(f);
}
/* the NO EFFECT frame under the K tag: in PLAY (the engine's own group) and in BUILD (EDIT 2), only while the slot is silent and set */
static void cues(void)
{
    unsigned seen = 0;
    static const struct { unsigned n, k, g, build_page_title; int silent_set[3]; int sounding_set[3]; } C[] = {
        {2, 6, 0, 0, {P_FTYPE, 1, 0}, {P_FTYPE, 0, 0}},          /* SEM STATE (K3 of group 0) under BP / under TYPE STATE */
        {3, 1, 1, 0, {P_E0, 1, 0}, {P_E0, 2, 0}},                /* HADES PW (K2 of group 1) under SAW / under PULSE */
    };
    for (unsigned i = 0; i < 2u; i++) {
        unsigned n = C[i].n, k = C[i].k, col = n == 2u ? 2u : 1u;
        int cx = 36 + (int)col * 56;
        for (unsigned play = 0; play < 2u; play++) {
            unsigned ink[2];
            for (unsigned st = 0; st < 2u; st++) {
                context(); use_engine(0, n); ui.msg_t = 0;   /* (the load's HOLD [SAVE] UNDO: not part of this frame) */
                const int *set = st ? C[i].sounding_set : C[i].silent_set;
                trk[0].p[set[0]] = (int16_t)set[1];
                trk[0].p[P_E0 + k] = n == 2u ? 90 : 100;
                if (play) { uxl_group_set(UXL_SOUND, C[i].g); }
                else { uxl.play = 0; ui.page = (uint8_t)(n == 2u ? 24 : 23); ui.fam_last[FAM_EDIT] = ui.page; }
                CHECK(uxl_sound_noeffect_id(&trk[0], P_E0 + k) == !st, "%s cue predicate", SND_NAME[n]);
                redraw(play); redraw(play);
                memcpy(shot[st], web_screen(), sizeof shot[st]);
                { char fn[48]; snprintf(fn, sizeof fn, "noeff-%s-%s-%s", SND_NAME[n], play ? "play" : "build", st ? "sounding" : "silent"); dump_ppm(fn, shot[st]); }
                { unsigned run = 0; for (int x = cx - 22; x <= cx + 22; x++) run += shot[st][(199 - UXL_STRIP_STATUS_UP - 3) * 240 + x] == __builtin_bswap16(T_MID); ink[st] = run; }   /* the frame's top edge, a line */
            }
            CHECK(ink[0] >= 24u && ink[1] < 8u, "%s %s: the NO EFFECT frame is not drawn under K%u (frame edge %u silent, %u sounding)", SND_NAME[n], play ? "PLAY" : "BUILD", col + 1u, ink[0], ink[1]);
            /* in PLAY the frame takes the status row (HARM, REVERB) as a message does: no text of it beside the frame */
            if (play) CHECK(ink_box(shot[0], 4, 189 - 0, 232, 198) < 400u, "%s PLAY: the status row still shows beside the NO EFFECT frame", SND_NAME[n]);
            seen++;
        }
    }
    /* SEM: the filter picture names what the filter does: TYPE BP / HP alone, with TYPE STATE the knob morphs LP - NOTCH - HP; BP and HP ignore STATE */
    {
        static const struct { int ft, state; } F[6] = {{0, 5}, {0, 64}, {0, 120}, {1, 5}, {2, 5}, {1, 120}};
        static uint16_t fr[6][240 * 240];
        for (unsigned i = 0; i < 6u; i++) {
            context(); use_engine(0, 2); trk[0].p[P_FTYPE] = (int16_t)F[i].ft; trk[0].p[P_E6] = (int16_t)F[i].state;
            uxl_group_set(UXL_SOUND, 0); redraw(1); redraw(1); memcpy(fr[i], web_screen(), sizeof fr[i]); { char fn[32]; snprintf(fn, sizeof fn, "sem-filter-%u", i); dump_ppm(fn, fr[i]); }
        }
        for (unsigned a = 0; a < 5u; a++) for (unsigned b = a + 1u; b < 5u; b++) {
            unsigned d = box_diff(fr[a], fr[b], 14, UXL_PCP_Y0, 110, UXL_PCP_Y1);
            if (a == 2u && b == 4u) CHECK(d == 0u, "SEM HP by STATE and HP by TYPE should be the same picture");     /* the same filter */
            else CHECK(d > 30u, "SEM filter picture %u and %u look alike", a, b);
        }
        CHECK(box_diff(fr[3], fr[5], 14, UXL_PCP_Y0, 110, UXL_PCP_Y1) == 0u, "SEM BP picture follows the ignored STATE");
        seen += 7;
    }
    printf("cues: %u screen checks (NO EFFECT under K in PLAY and BUILD, the SEM filter picture)\n", seen);
}

/* UNISON draws random start phases (a function static in voice.c mono_play, outside any snapshot), so two renderings of it never match;
 * DETUNE is proved on the voices themselves: the unison voices' fine tuning spreads with it, and DRONE (one voice) has none to spread */
static void unison_detune(void)
{
    unsigned ok = 0;
    for (unsigned n = 0; n < NE7; n++) {
        int span[2] = {0, 0};
        for (unsigned h = 0; h < 2u; h++) {
            snap_put(); song.sel = 0;
            set_engine_of(&trk[0], ENGINE_ORDER[n]);
            trk[0].p[P_VOICE] = V_UNISON; trk[0].p[P_DETUNE] = (int16_t)(h ? 127 : 0);
            engine_block(&trk[0]); trk_note_on(&trk[0], 57, 100); blocks(8, 0, 0);
            int lo = 1 << 20, hi = -(1 << 20), act = 0;
            for (unsigned i = 0; i < NVOICE; i++) if (trk[0].v[i].active) { act++; if (trk[0].v[i].fine < lo) lo = trk[0].v[i].fine; if (trk[0].v[i].fine > hi) hi = trk[0].v[i].fine; }
            span[h] = act > 1 ? hi - lo : 0;
        }
        REP("  %s UNISON voices' fine tuning spread: DTUNE 0 -> %d, 127 -> %d\n", SND_NAME[n], span[0], span[1]);
        CHECK(span[0] == 0, "%s UNISON at DTUNE 0 has detuned voices", SND_NAME[n]);
        if (n == 4u) CHECK(span[1] == 0, "DRONE has one voice: DTUNE cannot spread it");
        else { CHECK(span[1] > 0, "%s UNISON DTUNE does not spread the voices", SND_NAME[n]); ok++; }
    }
    printf("unison: DTUNE spreads the voices of %u engines in UNISON (DRONE has one voice)\n", ok);
}


/* ------------------------------------------------------------ 8: engine switch --------------------------------------------- */
/* every engine to every engine (the same one too) under a held note, through the machine's own select_engine: the request is
 * taken at once, the sounding voices fade on the old engine (XF_BLOCKS), then the new engine runs with its defaults and its first
 * preset, the note played during the fade starts on it, the catalogue and the labels follow, other tracks stay as they were */
static unsigned switch_cases;
static void engine_switch(void)
{
    for (unsigned a = 0; a < NE7; a++) for (unsigned b = 0; b < NE7; b++) {
        context(); use_engine(0, a); use_engine(1, (a + 2u) % NE7); use_engine(0, a); song.sel = 0;
        track_t other = trk[1];
        engine_block(&trk[0]);                               /* its state region, before the note (as the ISR does) */
        trk_note_on(&trk[0], 57, 110);
        wav_t held; memset(&held, 0, sizeof held);
        blocks(6, &held, 0);
        CHECK(rms_of(&held) > 0.0, "%s->%s: the held note is silent before the switch", SND_NAME[a], SND_NAME[b]);
        select_engine(ENGINE_ORDER[b]);
        CHECK(trk[0].eng_req == ENGINE_ORDER[b], "%s->%s: request %u", SND_NAME[a], SND_NAME[b], trk[0].eng_req);
        trk_note_on(&trk[0], 64, 100);                       /* arrives during the switch */
        if (a != b) CHECK(trk[0].xp_n == 1u && trk[0].xp_note[0] == 64u, "%s->%s: the new note is not queued (xp_n %u)", SND_NAME[a], SND_NAME[b], trk[0].xp_n);
        unsigned nb = 0; int32_t out[CTL];
        while ((trk[0].engine != trk[0].eng_req || trk[0].xf_on) && nb < 12u) {
            if (nb) CHECK(trk[0].engine == ENGINE_ORDER[a] || a == b || !trk[0].xf_on, "%s->%s: engine changed inside the fade", SND_NAME[a], SND_NAME[b]);
            ens_blocks++; engine_block(&trk[0]); track_render(&trk[0], out, CTL); nb++;
        }
        CHECK(nb <= 6u, "%s->%s: %u blocks to switch", SND_NAME[a], SND_NAME[b], nb);
        CHECK(trk[0].engine == ENGINE_ORDER[b] && !trk[0].xf_on, "%s->%s: engine %u xf %u after the fade", SND_NAME[a], SND_NAME[b], trk[0].engine, trk[0].xf_on);
        CHECK(trk[0].xp_n == 0u, "%s->%s: queue not played", SND_NAME[a], SND_NAME[b]);
        /* the new engine's own values: defaults, then preset 0 */
        const engine_t *e = ENGINES[ENGINE_ORDER[b]]; int16_t want[P_COUNT]; lfo2_config_t l2;
        preset_sound_values(ENGINE_ORDER[b], 0, want, &l2);
        for (unsigned k = 0; k < 8u; k++) CHECK(trk[0].p[P_E0 + k] == want[P_E0 + k] && want[P_E0 + k] == e->presets[0].e[k], "%s->%s: E%u %d want %d", SND_NAME[a], SND_NAME[b], k, trk[0].p[P_E0 + k], e->presets[0].e[k]);
        CHECK(trk[0].p[P_ATK] == want[P_ATK] && trk[0].p[P_REL] == want[P_REL], "%s->%s: envelope", SND_NAME[a], SND_NAME[b]);
        /* the note after the switch sounds on the new engine (a held note on the same engine was released by the preset load) */
        wav_t after; memset(&after, 0, sizeof after);
        if (a != b) { int any = 0; for (unsigned i = 0; i < NVOICE; i++) any |= trk[0].v[i].active && trk[0].v[i].note == 64u; CHECK(any, "%s->%s: queued note has no voice", SND_NAME[a], SND_NAME[b]); }
        else trk_note_on(&trk[0], 64, 100);
        blocks(40, &after, 0);
        CHECK(rms_of(&after) > 0.0, "%s->%s: silent after the switch", SND_NAME[a], SND_NAME[b]);
        /* catalogue and labels follow the new engine */
        uxl_tg_t tg[4]; uxl_slot_t sv[4]; unsigned pos = 0, legacy = 0;
        for (uint32_t q = 0; q < uxl_view_ng(UXL_SOUND); q++) legacy += uxl_view_at(UXL_SOUND, q) < 128u;
        CHECK(legacy == NGRP[b], "%s->%s: %u groups want %u", SND_NAME[a], SND_NAME[b], legacy, NGRP[b]);
        for (pos = 0; pos < legacy && pos < 3u; pos++) {
            uint32_t g = uxl_view_at(UXL_SOUND, pos); uxl_group(UXL_SOUND, g, tg); uxl_slot_views(UXL_SOUND, g, sv);
            for (unsigned k = 0; k < 4u; k++) {
                int w = GRP[b][pos][k];
                if (w < 0) { CHECK(!tg[k].kind, "%s->%s g%u K%u not empty", SND_NAME[a], SND_NAME[b], pos, k + 1u); continue; }
                const char *wl = w == ATK_ ? "ATK" : w == REL_ ? "REL" : expect_label(b, (unsigned)w, (int)trk[0].p[P_E0]);
                CHECK(sv[k].label && !strcmp(sv[k].label, wl), "%s->%s g%u K%u '%s' want '%s'", SND_NAME[a], SND_NAME[b], pos, k + 1u, sv[k].label ? sv[k].label : "(null)", wl);
            }
        }
        /* the other track did not move (parameters and engine) */
        CHECK(!memcmp(trk[1].p, other.p, sizeof other.p) && trk[1].engine == other.engine && trk[1].eng_req == other.eng_req, "%s->%s: track 2 changed", SND_NAME[a], SND_NAME[b]);
        switch_cases++;
    }
    /* a retired / unknown engine id plays as ANALOG (the table has NENGINES places) */
    for (uint32_t id = NENGINES; id < NENGINES + 4u; id++) CHECK(eng_idx(id) == 0u, "unknown engine %u: index %u", id, eng_idx(id));
    printf("switch: %u engine transitions under a held note\n", switch_cases);
}

/* ------------------------------------------------------------ 9: storage ------------------------------------------------------ */
/* project SAVE / LOAD (the machine's own path) keeps every engine slot, every selector (model / wave / type / topology), the filter
 * type, the VOICE page, the SEM shape and the engine of each track; the stored engine number is its place in ENGINE_ORDER */
static unsigned store_cases;
static const uint16_t STORE_ID[] = {P_E0, P_E0 + 1, P_E0 + 2, P_E0 + 3, P_E0 + 4, P_E0 + 5, P_E0 + 6, P_E0 + 7, P_FTYPE, P_LD_SHP, P_VOICE, P_GLIDE,
    P_GLMODE, P_PRIO, P_ALLOC, P_DETUNE, P_PAN, P_MUTE, P_SPRD, P_MORPH, P_ATK, P_DEC, P_SUS, P_REL};
static void engine_storage(void)
{
    for (unsigned n = 0; n < NE7; n++) for (unsigned c = 0; c < nctx(n); c += (n == 2u ? 3u : 1u)) {
        context();
        for (unsigned t = 0; t < 4u; t++) use_engine(t, (n + t) % NE7);
        track_t *s = &trk[0];
        for (unsigned i = 0; i < NELEM(STORE_ID); i++) {
            const param_desc_t *d = track_desc(s, STORE_ID[i]);
            if (!d) continue;
            int span = d->max - d->min;
            s->p[STORE_ID[i]] = (int16_t)(d->min + (span * (int)((i * 7u + c * 3u + 2u) % 9u + 1u)) / 10);
        }
        apply_ctx(s, n, c);
        int16_t want[4][NELEM(STORE_ID)]; uint8_t weng[4];
        for (unsigned t = 0; t < 4u; t++) { for (unsigned i = 0; i < NELEM(STORE_ID); i++) want[t][i] = trk[t].p[STORE_ID[i]]; weng[t] = trk[t].eng_req; }
        char nm[40]; ctx_name(n, c, nm, sizeof nm);
        { unsigned nz = 0; for (unsigned i = 0; i < NELEM(STORE_ID); i++) nz += want[0][i] != 0; CHECK(nz >= 12u, "%s %s: the stored pattern is mostly zero", SND_NAME[n], nm); }
        CHECK(!hp_project_save(0, 0), "%s %s: save", SND_NAME[n], nm);
        for (unsigned t = 0; t < 4u; t++) { use_engine(t, (n + t + 3u) % NE7); for (unsigned i = 0; i < NELEM(STORE_ID); i++) trk[t].p[STORE_ID[i]] = 0; }
        CHECK(hp_project_load(0), "%s %s: load", SND_NAME[n], nm);
        for (unsigned t = 0; t < 4u; t++) {
            CHECK(trk[t].eng_req == weng[t], "%s %s t%u: engine %u want %u", SND_NAME[n], nm, t, trk[t].eng_req, weng[t]);
            for (unsigned i = 0; i < NELEM(STORE_ID); i++)
                CHECK(trk[t].p[STORE_ID[i]] == want[t][i], "%s %s t%u: param %u is %d want %d", SND_NAME[n], nm, t, STORE_ID[i], trk[t].p[STORE_ID[i]], want[t][i]);
        }
        /* the screen follows the loaded model / wave */
        int sel = (int)trk[0].p[P_E0];
        for (unsigned k = 0; k < 8u; k++) { const param_desc_t *d = track_desc(&trk[0], P_E0 + k); CHECK(d && !strcmp(d->label, expect_label(n, k, sel)), "%s %s: label E%u after load", SND_NAME[n], nm, k); }
        store_cases++;
    }
    /* FORMAT 2 stores an engine as its place in ENGINE_ORDER; a removed engine is stored as the fallback's */
    for (unsigned n = 0; n < NE7; n++) CHECK(eng_store(ENGINE_ORDER[n]) == n && eng_unstore(n) == ENGINE_ORDER[n], "%s: store/unstore", SND_NAME[n]);
    CHECK(eng_unstore(NE7) == 0xFFu, "a seventh stored engine is refused");
    for (uint32_t e = 0; e < NENGINES; e++) {
        int live = 0; for (unsigned n = 0; n < NE7; n++) live |= ENGINE_ORDER[n] == e;
        if (!live) CHECK(eng_store(e) == eng_store(ENG_FALLBACK) && eng_unstore(eng_store(e)) != 0xFFu, "retired engine %u is not stored as the fallback's", e);
    }
    printf("storage: %u engine / model / wave contexts survive project SAVE + LOAD on four tracks\n", store_cases);
}

int main(int argc, char **argv)
{
    if (argc > 1 && argv[1] && argv[1][0] && strcmp(argv[1], "-")) {
        char path[512]; snprintf(path, sizeof path, "%s/sound56-matrix.txt", argv[1]); rep = fopen(path, "w");
    }
    web_nor_erase(); web_boot(); web_test_build(); settle_ms(2800);
    web_master(1023);
    descriptors();
    catalogue();
    knobs();
    audio();
    models();
    semantics();
    common_slots();
    unison_detune();
    sem_shape();
    cues();
    engine_switch();
    engine_storage();
    printf("sound56: %u checks, %u failed\n", checks, fails);
    if (rep) fclose(rep);
    if (fails) { puts("FAIL sound56 native"); return 1; }
    puts("PASS sound56 native");
    return 0;
}
