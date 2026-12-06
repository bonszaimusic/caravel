/* SPDX-License-Identifier: GPL-3.0-only */
/* #58 UI-P12: SAVE, SYSTEM (the MENU), VOICES, the confirm dialogs and the locks, on the real 240x240 Web firmware (production
 * profile, see matrix_fixture.h).
 *   inventory   the SAVE family's pages, every MENU tab and row (typed names and counts, none twice, every row reachable and drawn)
 *   menu        every row's values by menu_put / menu_get, and the settings record (SAVE settings, load) keeping them
 *   voices      the VOICES tab: caps 1..5 per track, eight voices at most (refused, nothing changed), the cap bounds the real voices
 *   dialogs     every confirm dialog: drawn, distinct, closed by OCT-, executed by OCT+ with exactly its effect and nothing else; while
 *               one stands knobs, area buttons and keys write nothing
 *   projects    the four slots: SAVE / LOAD / ERASE / RENAME keep to their slot, a load of an empty slot writes nothing, SAVE while
 *               the transport runs waits (SAVED RAM / STOP TO COMMIT) and commits when it stops
 * Optional argv[1]: a directory (already exists) for the matrix report (system58-matrix.txt). */
#include "matrix_fixture.h"
#define NELEM(a) (sizeof(a) / sizeof((a)[0]))
#define CTL_US 0
static void settle_ms(unsigned ms) { while (ms > 23u) { web_render(1024); ms -= 23u; } web_render(1024); }
static void run_ms(unsigned ms) { while (ms > 23u) { web_render(1024); ui_input(); ms -= 23u; } }
static void tap(uint32_t bit) { web_buttons(1u << bit); ui_input(); web_buttons(0); ui_input(); }
static void redraw(int play) { ui.force = 1; if (play) uxl_draw_play(); else ui_draw(); lcd_sync(); }
static uint32_t body_hash(void)
{
    uint32_t h = 2166136261u;
    for (unsigned i = 20u * 240u; i < 220u * 240u; i++) h = (h ^ web_screen()[i]) * 16777619u;
    return h;
}
typedef struct { int16_t t[NTRK][P_COUNT]; int16_t g[G_COUNT]; step_t st[NTRK][NSTEP]; uint32_t mc; } world_t;
static void world_take(world_t *w)
{
    for (unsigned i = 0; i < NTRK; i++) { memcpy(w->t[i], trk[i].p, sizeof w->t[i]); memcpy(w->st[i], trk[i].step, sizeof w->st[i]); }
    memcpy(w->g, song.g, sizeof w->g); w->mc = motion.count;
}
static unsigned world_diff(const world_t *w)
{
    unsigned d = 0;
    for (unsigned i = 0; i < NTRK; i++) {
        for (unsigned k = 0; k < P_COUNT; k++) d += trk[i].p[k] != w->t[i][k];
        for (unsigned k = 0; k < NSTEP; k++) d += memcmp(&trk[i].step[k], &w->st[i][k], sizeof(step_t)) != 0;
    }
    for (unsigned k = 0; k < G_COUNT; k++) d += song.g[k] != w->g[k];
    return d + (motion.count != w->mc);
}
static void fresh(void)
{
    mx_context(); seq_stop(); uxl.play = 0; song.sel = 0; ui.cursor = 2;
    for (unsigned t = 0; t < NTRK; t++) {
        for (unsigned i = 0; i < NSTEP; i++) trk[t].step[i] = (step_t){{(uint8_t)(48 + t), 0, 0, 0}, 1, ST_NOTE, 0, 100, 0, 0, 0};
        trk[t].p[P_SLEN] = 16; trk[t].seq_active = 1; trk[t].nheld = 0; trk[t].arp_gate = 0;
        for (unsigned v = 0; v < NVOICE; v++) trk[t].v[v].gate = trk[t].v[v].active = 0;
    }
    motion.count = 0; motion.on = 0; hp.events = 0;
    ui.menu = 0; ui.confirm = 0; ui.msg_t = 0;
}

/* ------------------------------------------------------------ the expectation, written out ------------------------------- */
static const char *const SAVE_PAGES[5] = {"PROJECT", "USER", "PRESETS", "PHRASES", "TOOLS"};
/* the rows of the MENU, tab by tab, in the order the device shows them */
static const char *const TAB_NAME[7] = {"DISPLAY", "CONTROL", "AUDIO", "MIDI", "SYSTEM", "VOICES", "HOME"};
static const char *const TAB_ROWS[7][9] = {
    {"COLOR", "STYLE", "LARGE", "ANIM", "LEDS", "SCREEN OFF", "SCOPE", "HOME", 0},
    {"HOLD", "KNOB ACCEL", "FX LATCH", "TEMPO", "SCALE LEDS", "STEP PREVIEW", "CHORD ENTRY", "SELECT", 0},
    {"SPEAKER EQ", "USB LEVEL", "CLICK", "CLICK LEVEL", "COUNT-IN", "TUNE", "FX TRACK", "LIVE LOAD", 0},
    {"MIDI IN", "T1 CHANNEL", "T2 CHANNEL", "T3 CHANNEL", "T4 CHANNEL", "AUTO SELECT", "SCREEN WAKE", "LEARN CLEAR", 0},
    {"USB SERIAL", "RESTORE LAST", "HELP", "EXT START", "CALIBRATION", "INFO", "ABOUT", 0},
    {"MODE", "T1 VOICES", "T2 VOICES", "T3 VOICES", "T4 VOICES", "FX HOLD", 0, 0, 0},
    {"DEFAULT SET", "APPLY TO TRACK", "EDIT CELLS", 0, 0, 0, 0, 0, 0},
};

/* ------------------------------------------------------------ 1: inventory ------------------------------------------------- */
static unsigned inv_rows;
static void inventory(void)
{
    /* the SAVE family: five pages in this order, each a PLAY page of the SAVE area too */
    unsigned n = 0;
    for (uint32_t i = 0; i < NPAGES; i++) {
        if (PAGES[i].fam != FAM_SAVE) continue;
        CHECK(n < 5u && !strcmp(PAGES[i].title, SAVE_PAGES[n]), "SAVE page %u is '%s'", n, PAGES[i].title);
        CHECK(page_visible(i), "SAVE page '%s' is hidden", PAGES[i].title);
        fresh(); uxl.play = 1; uxl.area = UXL_SAVE;
        int reach = uxl_build_group(UXL_SAVE, i) != UXL_VIEW_EMPTY && uxl_view_pos(UXL_SAVE, uxl_build_group(UXL_SAVE, i)) != UXL_VIEW_EMPTY;
        uint32_t ng = uxl_view_ng(UXL_SAVE); for (uint32_t pos = 0; pos < ng; pos++) reach |= uxl_view_at(UXL_SAVE, pos) == 128u + i;
        CHECK(reach, "SAVE page '%s' is not reachable in PLAY", PAGES[i].title);
        n++;
    }
    CHECK(n == 5u, "%u SAVE pages, want 5", n);
    /* the MENU: names, tabs, counts */
    CHECK(MTAB_COUNT == 7u && MI_COUNT >= 40u, "MENU: %u tabs %u rows", (unsigned)MTAB_COUNT, (unsigned)MI_COUNT);
    for (unsigned t = 0; t < 7u; t++) {
        unsigned want = 0; while (TAB_ROWS[t][want]) want++;
        CHECK(!strcmp(MTAB_NAME[t], TAB_NAME[t]), "tab %u is '%s' want '%s'", t, MTAB_NAME[t], TAB_NAME[t]);
        CHECK(mtab_rows(t) == want, "tab %s has %u rows, want %u", TAB_NAME[t], (unsigned)mtab_rows(t), want);
        for (unsigned r = 0; r < want; r++) {
            uint32_t row = mtab_first(t) + r;
            CHECK(row < MI_COUNT && MI_TAB[row] == t && !strcmp(MI_NAME[row], TAB_ROWS[t][r]), "tab %s row %u is '%s' want '%s'", TAB_NAME[t], r, row < MI_COUNT ? MI_NAME[row] : "(none)", TAB_ROWS[t][r]);
            /* the row is reachable and drawn: the menu on it differs from the menu on the next row */
            fresh(); ui.menu = 1; ui.menu_sel = (uint8_t)row; redraw(0); uint32_t h0 = body_hash();
            uint32_t nxt = r + 1u < want ? row + 1u : row - 1u; ui.menu_sel = (uint8_t)nxt; redraw(0);
            CHECK(body_hash() != h0, "tab %s: the screen does not tell '%s' from its neighbour", TAB_NAME[t], TAB_ROWS[t][r]);
            inv_rows++;
        }
    }
    for (unsigned a = 0; a < MI_COUNT; a++) for (unsigned b = 0; b < a; b++) CHECK(strcmp(MI_NAME[a], MI_NAME[b]), "rows %u and %u are both '%s'", b, a, MI_NAME[a]);
    fresh();
    printf("inventory: %u SAVE pages and %u MENU rows in %u tabs, typed names, none twice, each drawn\n", n, inv_rows, 7u);
}

/* ------------------------------------------------------------ 2: menu values ---------------------------------------------- */
static unsigned menu_cases;
static void menu_values(void)
{
    for (uint32_t row = 0; row < MI_COUNT; row++) {
        if (!menu_valued(row) || row == MI_VMODE || MI_VCAP(row)) continue;
        if (row == MI_HOME || row == MI_SELECT || row == MI_BPMLOCK) continue;                 /* informational rows */
        uint32_t n = menu_n(row), keep = menu_get(row);
        CHECK(n >= 2u, "%s has %u values", MI_NAME[row], n);
        for (uint32_t v = 0; v < n; v++) {
            menu_put(row, v);
            CHECK(menu_get(row) == v, "%s: put %u reads back %u", MI_NAME[row], v, menu_get(row));
            menu_cases++;
        }
        menu_put(row, keep);
    }
    /* the settings record keeps the rows that are settings (not the project's own: TUNE, FX TRACK, MIDI IN, T1..T4 CHANNEL) */
    persist_t p;
    unsigned kept = 0;
    for (uint32_t row = 0; row < MI_COUNT; row++) {
        if (!menu_valued(row) || row == MI_VMODE || MI_VCAP(row) || MI_PROJECT(row) || MI_TAB[row] == MTAB_HP) continue;   /* (the HOME tab's DEFAULT SET is the HOME store's) */
        if (row == MI_HOME || row == MI_SELECT || row == MI_BPMLOCK || row == MI_LIVELOAD) continue;
        uint32_t n = menu_n(row), keep = menu_get(row), want = (keep + 1u) % n;
        menu_put(row, want);
        memset(&p, 0, sizeof p); settings_export(&p);
        menu_put(row, keep);
        CHECK(settings_import(&p, sizeof p) == 1, "%s: the settings record was not accepted", MI_NAME[row]);
        CHECK(menu_get(row) == want, "%s: settings round trip reads %u want %u", MI_NAME[row], menu_get(row), want);
        menu_put(row, keep);
        kept++;
    }
    printf("menu: %u values put and read back, %u rows kept by the settings record\n", menu_cases, kept);
}

/* ------------------------------------------------------------ 3: VOICES ---------------------------------------------------- */
static unsigned voice_cases;
static unsigned sounding(unsigned t) { unsigned n = 0; for (unsigned v = 0; v < NVOICE; v++) n += trk[t].v[v].gate != 0; return n; }
static void voices(void)
{
    for (unsigned c = 0; c < 5u * 5u * 5u * 5u; c += 7u) {
        unsigned cap[4] = {1u + c % 5u, 1u + (c / 5u) % 5u, 1u + (c / 25u) % 5u, 1u + (c / 125u) % 5u};
        voice_policy = VOICE_POLICY_DEFAULT; menu_put(MI_VMODE, 0);
        for (unsigned t = 0; t < 4u; t++) voice_policy = (voice_policy & ~(15u << (4u * t))) | 2u << (4u * t);
        uint32_t before = voice_policy, total = 0;
        for (unsigned t = 0; t < 4u; t++) total += cap[t];
        /* one track at a time, as the knob does: raise the caps, each refused when the eight are used */
        for (unsigned t = 0; t < 4u; t++) {
            uint32_t b = voice_policy; menu_put(MI_V1 + t, cap[t] - 1u);
            uint32_t sum = 0; for (unsigned u = 0; u < 4u; u++) sum += voice_policy_cap(voice_policy, u);
            CHECK(sum <= 8u, "VOICES case %u: caps add up to %u (more than eight)", c, sum);
            CHECK(menu_get(MI_V1 + t) == cap[t] - 1u || voice_policy == b, "VOICES case %u T%u: cap %u neither taken nor refused unchanged", c, t + 1u, cap[t]);
        }
        (void)before; (void)total;
        voice_cases++;
    }
    /* the cap bounds the voices of its track in FIXED; in AUTO the track may use what the engine allows (the budget is shared) */
    for (unsigned fixed = 0; fixed < 2u; fixed++) for (unsigned cap = 1; cap <= 5u; cap++) {
        fresh(); voice_policy = VOICE_POLICY_DEFAULT;
        for (unsigned t = 0; t < 4u; t++) voice_policy = (voice_policy & ~(15u << (4u * t))) | 1u << (4u * t);
        voice_policy = (voice_policy & ~15u) | cap | (fixed ? VOICE_POLICY_FIXED : 0u);
        CHECK(voice_policy_normalize(voice_policy), "VOICES cap %u: the policy is not valid", cap);
        voice_policy_sync();
        trk[0].p[P_VOICE] = V_POLY; trk[0].p[P_PRIO] = 0;
        for (unsigned n = 0; n < 6u; n++) trk_note_on(&trk[0], (uint32_t)(48 + 4 * n), 100);
        unsigned on = sounding(0), room = trk_nvoice(&trk[0]);
        if (fixed) CHECK(on >= 1u && on <= cap && room == (cap < ENGINES[trk[0].engine]->poly || !ENGINES[trk[0].engine]->poly ? cap : room), "VOICES FIXED cap %u: %u voices sound under six held notes (room %u)", cap, on, room);
        else CHECK(on == (room < 6u ? room : 6u), "VOICES AUTO (cap %u kept for FIXED): %u voices sound, the engine has room for %u", cap, on, room);
        trk_all_off(&trk[0]); voice_cases++;
    }
    voice_policy = VOICE_POLICY_DEFAULT;
    fresh();
    printf("voices: %u cap sets and caps against the real voices\n", voice_cases);
}

/* ------------------------------------------------------------ 4: the confirm dialogs ---------------------------------------- */
static unsigned dlg_cases;
static const struct { unsigned kind; const char *name; } DLG[] = {
    {CF_CLEAR_SEQ, "CLEAR SEQ"}, {CF_CLEAR_TRK, "CLEAR TRK"}, {CF_OVR_PROJ, "OVERWRITE PROJECT"}, {CF_OVR_USER, "OVERWRITE USER"}, {CF_LOAD_PAT, "LOAD PATTERN"},
    {CF_DEL_ROW, "DELETE ROW"}, {CF_CLEAR_SONG, "CLEAR SONG"}, {CF_INIT_SOUND, "INIT SOUND"}, {CF_CLEAR_MOTION, "CLEAR AUTOMATION"},
    {CF_ERASE_USER, "ERASE USER"}, {CF_ERASE_PROJ, "ERASE PROJECT"}, {CF_CLEAN_SOUND, "CLEAN INIT"}, {CF_INIT_PROJECT, "INIT PROJECT"},
};
static void dialogs(void)
{
    uint32_t hash[NELEM(DLG)];
    /* each dialog: drawn, and different from every other */
    for (unsigned d = 0; d < NELEM(DLG); d++) {
        fresh(); ui.confirm = (uint8_t)DLG[d].kind; ui.confirm_trk = 1; redraw(0); redraw(0); hash[d] = body_hash();
        for (unsigned e = 0; e < d; e++) CHECK(hash[d] != hash[e], "dialogs '%s' and '%s' look the same", DLG[d].name, DLG[e].name);
        fresh(); redraw(0); CHECK(hash[d] != body_hash(), "dialog '%s' does not change the screen", DLG[d].name);
    }
    /* while one stands: knobs, buttons and keys write nothing, and it stays; OCT- closes it without any effect */
    for (unsigned d = 0; d < NELEM(DLG); d++) {
        fresh(); ui.confirm = (uint8_t)DLG[d].kind; ui.confirm_trk = 1; redraw(0);
        world_t w; world_take(&w);
        for (unsigned k = 0; k < 4u; k++) { web_enc(EN_K1 + k, 3); ui_input(); web_enc(EN_K1 + k, -2); ui_input(); }
        web_enc(EN_SELECT, 2); ui_input();
        static const uint8_t BTN[] = {B_FX, B_SCL, B_ENV, B_LFO, B_EDIT, B_GLO, B_ARP, B_SEQ};
        for (unsigned b = 0; b < NELEM(BTN); b++) tap(BTN[b]);
        web_keys(0x15u); run_ms(60); web_keys(0); run_ms(60);
        CHECK(ui.confirm == DLG[d].kind, "dialog '%s' was closed by a knob, button or key (now %u)", DLG[d].name, ui.confirm);
        CHECK(world_diff(&w) == 0u, "dialog '%s': a knob, button or key wrote %u bytes", DLG[d].name, world_diff(&w));
        tap(B_OCTDN);
        CHECK(!ui.confirm, "dialog '%s': OCT- did not close it", DLG[d].name);
        CHECK(world_diff(&w) == 0u, "dialog '%s': OCT- changed something", DLG[d].name);
        dlg_cases++;
    }
    /* OCT+ does it, with exactly its effect. CLEAR SEQ / CLEAR TRK: the steps of that one track go back to the defaults */
    for (unsigned k = 0; k < 2u; k++) {
        fresh(); ui.confirm = (uint8_t)(k ? CF_CLEAR_TRK : CF_CLEAR_SEQ); ui.confirm_trk = 2; redraw(0);
        world_t w; world_take(&w); tap(B_OCTUP);
        CHECK(!ui.confirm, "CLEAR %s: OCT+ left the dialog open", k ? "TRK" : "SEQ");
        unsigned empty = 0; for (unsigned i = 0; i < NSTEP; i++) empty += trk[2].step[i].time == ST_REST || trk[2].step[i].n == 0;
        CHECK(empty == NSTEP, "CLEAR %s: %u of %u steps of T3 are empty", k ? "TRK" : "SEQ", empty, (unsigned)NSTEP);
        for (unsigned t = 0; t < NTRK; t++) if (t != 2u) CHECK(!memcmp(trk[t].step, w.st[t], sizeof w.st[t]) && !memcmp(trk[t].p, w.t[t], sizeof w.t[t]), "CLEAR %s changed T%u", k ? "TRK" : "SEQ", t + 1u);
        CHECK(!memcmp(song.g, w.g, sizeof w.g), "CLEAR %s changed a global", k ? "TRK" : "SEQ");
        dlg_cases++;
    }
    /* CLEAR AUTOMATION: that track's records go, the other tracks' stay */
    { fresh(); ui.page = 0;
      motion.count = 0; motion.event[0] = (motion_event_t){1, P_ATK, 10}; motion.event[1] = (motion_event_t){1, P_REL, 20}; motion.count = 2;
      unsigned before = motion.count, mine = motion_count(&trk[1]);
      ui.confirm = CF_CLEAR_MOTION; ui.confirm_trk = 1; redraw(0); tap(B_OCTUP);
      CHECK(!ui.confirm && motion_count(&trk[1]) == 0u, "CLEAR AUTOMATION: %u of T2's records left", motion_count(&trk[1]));
      CHECK(motion.count == before - mine, "CLEAR AUTOMATION: %u records left, want %u", motion.count, before - mine); dlg_cases++; }
    /* INIT SOUND / CLEAN INIT: the selected track's sound is the basic one, its steps and the other tracks stay */
    for (unsigned k = 0; k < 2u; k++) {
        fresh(); song.sel = 1; trk[1].p[P_ATK] = 90; trk[1].p[P_REL] = 100; trk[1].p[P_LEVEL] = 20;
        world_t w; world_take(&w); ui.confirm = (uint8_t)(k ? CF_CLEAN_SOUND : CF_INIT_SOUND); ui.confirm_trk = 1; redraw(0); tap(B_OCTUP);
        CHECK(!ui.confirm, "%s: OCT+ left the dialog open", DLG[k ? 11 : 7].name);
        CHECK(trk[1].p[P_ATK] != 90 && trk[1].p[P_REL] != 100, "%s: the sound of T2 is not back to the basics", DLG[k ? 11 : 7].name);
        CHECK(!memcmp(trk[1].step, w.st[1], sizeof w.st[1]), "%s: it changed the steps", DLG[k ? 11 : 7].name);
        for (unsigned t = 0; t < NTRK; t++) if (t != 1u) CHECK(!memcmp(trk[t].p, w.t[t], sizeof w.t[t]) && !memcmp(trk[t].step, w.st[t], sizeof w.st[t]), "%s changed T%u", DLG[k ? 11 : 7].name, t + 1u);
        dlg_cases++;
    }
    /* INIT PROJECT: every track and the globals are the defaults */
    { fresh(); song.g[G_BPM] = 77; trk[3].p[P_ATK] = 99; ui.confirm = CF_INIT_PROJECT; ui.confirm_trk = 0; redraw(0); tap(B_OCTUP);
      CHECK(!ui.confirm && song.g[G_BPM] == GP[G_BPM].def && trk[3].p[P_ATK] != 99, "INIT PROJECT: tempo %d, T4 ATK %d", song.g[G_BPM], trk[3].p[P_ATK]); dlg_cases++; }
    fresh();
    printf("dialogs: %u cases: drawn, distinct, inert while open, OCT- cancels, OCT+ does exactly its effect\n", dlg_cases);
}

/* ------------------------------------------------------------ 5: projects: slots and the locks ------------------------------ */
static unsigned slot_cases;
static void mark_project(unsigned s)
{
    fresh();
    for (unsigned t = 0; t < NTRK; t++) { trk[t].step[0].note[0] = (uint8_t)(40 + s * 7u + t); trk[t].p[P_ARATE] = (int16_t)(s + t) % 10; }
    song.g[G_BPM] = (int16_t)(60 + 20 * (int)s); song.g[G_SWING] = (int16_t)(5 * s);
}
static void check_project(unsigned s, const char *w)
{
    CHECK(song.g[G_BPM] == 60 + 20 * (int)s && song.g[G_SWING] == (int)(5 * s), "%s: slot %u tempo %d swing %d", w, s, song.g[G_BPM], song.g[G_SWING]);
    for (unsigned t = 0; t < NTRK; t++) CHECK(trk[t].step[0].note[0] == 40 + s * 7u + t && trk[t].p[P_ARATE] == (int)((s + t) % 10u), "%s: slot %u T%u note %u rate %d", w, s, t + 1u, trk[t].step[0].note[0], trk[t].p[P_ARATE]);
}
static void projects(void)
{
    for (unsigned s = 0; s < 4u; s++) { mark_project(s); int rc = hp_project_save(s, 0); CHECK(!rc, "save slot %u returned %d: %s", s, rc, ui.msg); }
    for (unsigned r = 0; r < 2u; r++) for (unsigned s = 0; s < 4u; s++) {
        unsigned slot = r ? 3u - s : s;
        fresh(); song.g[G_BPM] = 100; for (unsigned t = 0; t < NTRK; t++) { trk[t].step[0].note[0] = 1; trk[t].p[P_ARATE] = 7; }
        CHECK(hp_project_load(slot), "load slot %u", slot);
        check_project(slot, "load"); slot_cases++;
    }
    /* RENAME: the new name (upper case) in that slot only; ERASE: that slot is empty, the others keep their content */
    CHECK(!project_rename(1, "My Tune"), "rename slot 1");
    { char b[16]; project_name(1, b); CHECK(!strcmp(b, "MY TUNE"), "slot 1 is named '%s'", b); project_name(2, b); CHECK(strcmp(b, "MY TUNE"), "the rename reached slot 2"); }
    CHECK(project_used(2), "slot 2 is not used before the erase");
    { int rc = project_erase(2); CHECK(!rc, "erase slot 2 returned %d", rc); }
    CHECK(!project_used(2), "slot 2 is still used after the erase");
    for (unsigned s = 0; s < 4u; s++) if (s != 2u) { CHECK(project_used(s), "slot %u was used and is gone after erasing 2", s); fresh(); hp_project_load(s); check_project(s, "after erase"); }
    /* a load of an empty slot is refused and writes nothing */
    { fresh(); world_t w; world_take(&w); ui.msg_t = 0; int ok = hp_project_load(2);
      CHECK(world_diff(&w) == 0u, "load of the empty slot 2 wrote %u bytes (returned %d)", world_diff(&w), ok); slot_cases++; }
    /* the transport runs: SAVE waits ("SAVED RAM / STOP TO COMMIT"), the project is the RAM copy, and it is committed after the stop */
    mark_project(1); transport_req = 1; run_ms(200);
    CHECK(song.playing, "the transport did not start");
    { int rc = hp_project_save(1, 0); CHECK(rc == 0 && !strcmp(ui.msg, "SAVED / STOP TO COMMIT"), "save while playing: %d '%s'", rc, ui.msg);
      CHECK(hp_pending_mask & 2u, "save while playing: slot 1 is not pending"); }
    transport_req = 2; run_ms(600); for (unsigned i = 0; i < 60u && (hp_pending_mask & 2u); i++) run_ms(100);
    CHECK(!(hp_pending_mask & 2u), "slot 1 was not committed after the stop (pending mask %u)", hp_pending_mask);
    fresh(); hp_project_load(1); check_project(1, "after the committed save"); slot_cases++;
    fresh();
    printf("projects: %u slot cases (save, load, rename, erase, empty load, save while playing)\n", slot_cases);
}

int main(int argc, char **argv)
{
    if (argc > 1 && argv[1] && argv[1][0] && strcmp(argv[1], "-")) {
        char path[512]; snprintf(path, sizeof path, "%s/system58-matrix.txt", argv[1]); rep = fopen(path, "w");
    }
    web_nor_erase(); web_boot(); web_test_build(); settle_ms(2800);
    web_master(1023);
    inventory();
    menu_values();
    voices();
    dialogs();
    projects();
    printf("system58: %u checks, %u failed\n", checks, fails);
    if (rep) fclose(rep);
    if (fails) { puts("FAIL system58 native"); return 1; }
    puts("PASS system58 native");
    return 0;
}
