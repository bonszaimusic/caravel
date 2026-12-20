/* SPDX-License-Identifier: GPL-3.0-only */
/* P06b (#54) logic on the real Web firmware: MACRO routes and ENV DEST as the audio bracket applies them.
 *   K1  the route predicate (HP_RT_*, hp_routes_active) against the real hp_begin / hp_end on random signed multi-target routes
 *   K2  the F1 cases (enum / ON-OFF / truncated / cancelling / unavailable routes), configured versus applied, NO EFFECT per macro
 *   K3  F2: a route the K3 chooser cannot offer still applies (current behaviour pinned; fix = decision:owner, audio path)
 *   K4  F3: K1/K2 on MACRO MAP write and dirty nothing; K3/K4 only when the stored route really changes; no flash write
 *   K5  ENV DEST support matrix per engine / wave and the marker rule; a pending engine switch changes nothing
 *   K6  frames: MAP rows, MACRO page and ENV DEST page show the muted NO EFFECT frame exactly where the model says;
 *       the paint stays inside x8..231; the two-line header title; reading and drawing write nothing */
#define UXL_SPB_NO_MAIN 1
#include "uxl_space_play_b_native_test.c"
static struct { uint8_t trk[sizeof trk]; hp_macro_t macro[NTRK][4]; uint32_t flash; uint8_t dirty; } s0, s1;
static void take(void *to)
{
    __typeof__(s0) *s = to;
    memcpy(s->trk, trk, sizeof trk);
    memcpy(s->macro, hp.macro, sizeof s->macro);
    s->flash = web_flash_writes;
    s->dirty = hp_dirty;
}
static uint32_t mm_rng = 0x2545F491u;
static uint32_t rnd(void) { mm_rng ^= mm_rng << 13; mm_rng ^= mm_rng >> 17; mm_rng ^= mm_rng << 5; return mm_rng; }
static uint32_t page_of(uint32_t graph) { for (uint32_t i = 0; i < NPAGES; i++) if (PAGES[i].graph == graph) return i; assert(0); return 0; }
static void clear_macros(uint32_t t) { memset(hp.macro[t], 0, sizeof hp.macro[t]); }
static void set_route(uint32_t t, uint32_t m, uint32_t j, uint32_t id, int amount)
{
    hp.macro[t][m].route[j].ref = hp_track_ref(t, id, 0xFFFF);
    hp.macro[t][m].route[j].amount = (int16_t)amount;
}
static void mid_all(track_t *tr)
{
    for (uint32_t id = 0; id < P_E0; id++) { const param_desc_t *d = track_desc(tr, id); tr->p[id] = (int16_t)((d->min + d->max) / 2); }
}
static int find_id(int (*want)(const param_desc_t *, uint32_t), uint32_t from)
{
    for (uint32_t id = from; id < P_COUNT; id++) { const param_desc_t *d = track_desc(TSEL, id); if (want(d, id)) return (int)id; }
    return -1;
}
static int want_enum(const param_desc_t *d, uint32_t id) { (void)id; return d->fmt == F_ENUM; }
static int want_onoff(const param_desc_t *d, uint32_t id) { (void)id; return d->fmt == F_ONOFF; }
static int want_small(const param_desc_t *d, uint32_t id)      /* continuous, range 1..63: amount 1 truncates to 0 at a full macro */
{ return d->fmt != F_ENUM && d->fmt != F_ONOFF && d->max - d->min > 0 && d->max - d->min < 64; }
static int want_wide(const param_desc_t *d, uint32_t id) { return d->fmt != F_ENUM && d->fmt != F_ONOFF && d->max - d->min >= 100 && motion_param(id); }
static int want_off_list(const param_desc_t *d, uint32_t id)    /* continuous, wide, but not on the motion list: the chooser never offers it */
{ return d->fmt != F_ENUM && d->fmt != F_ONOFF && d->max - d->min >= 100 && !motion_param(id); }

/* K1 */
static void model_vs_hp_begin(void)
{
    uint32_t cases = 0, live_total = 0, cancel_total = 0, none_total = 0;
    seq_stop(); project_init_runtime(); hp_el1.on = 0; song.playing = 0;
    for (uint32_t n = 0; n < 6000u; n++) {
        uint32_t t = n % NTRK;
        track_t *tr = &trk[t];
        song.sel = (uint8_t)(rnd() % NTRK);                 /* SEL-owned refs (track 255) follow it */
        clear_macros(t);
        mid_all(tr);
        for (uint32_t m = 0; m < 4u; m++)
            for (uint32_t j = 0; j < 4u; j++) {
                hp_route_t *r = &hp.macro[t][m].route[j];
                uint32_t pick = rnd() % 10u;
                if (pick == 0) continue;                                         /* empty */
                if (pick == 1) { r->ref.kind = HP_GLOBAL; r->ref.id = G_BPM; r->amount = (int16_t)((int)(rnd() % 128u) - 64); continue; }
                r->ref = hp_track_ref(pick == 2 ? (t + 1u) % NTRK : t, rnd() % P_E0, 0xFFFF);
                if (pick == 3) r->ref.track = 255;                               /* SEL */
                if (pick == 4 && j) { *r = hp.macro[t][m].route[j - 1]; r->amount = (int16_t)-r->amount; continue; }   /* an equal opposite route */
                r->amount = (int16_t)((int)(rnd() % 128u) - 64);
            }
        for (uint32_t m = 0; m < 4u; m++) {
            hp_macro_view_t v;
            int16_t before[P_COUNT];
            uint8_t expect[P_COUNT], got[P_COUNT];
            uint32_t live = 0;
            hp_macro_view(t, m, &v);
            memset(expect, 0, sizeof expect); memset(got, 0, sizeof got);
            for (uint32_t j = 0; j < 4u; j++) {
                if (v.cls[j] == HP_RT_LIVE) { expect[hp_tid(hp.macro[t][m].route[j].ref)] = 1; live++; }
                live_total += v.cls[j] == HP_RT_LIVE; cancel_total += v.cls[j] == HP_RT_CANCEL;
                none_total += v.cls[j] == HP_RT_INERT || v.cls[j] == HP_RT_UNAVAIL;
            }
            assert(v.live == live && hp_routes_active(t, m) == live);
            for (uint32_t k = 0; k < 4u; k++) hp.macro[t][k].base = k == m ? 127 : 0;
            memcpy(before, tr->p, sizeof before);
            hp_begin(tr);
            for (uint32_t id = 0; id < P_COUNT; id++) got[id] = tr->p[id] != before[id];
            hp_end(tr);
            assert(!memcmp(before, tr->p, sizeof before));                       /* restored exactly */
            if (memcmp(expect, got, sizeof expect)) {
                for (uint32_t id = 0; id < P_COUNT; id++) if (expect[id] != got[id]) {printf("MISMATCH t%u m%u id %u model %u real %u p=%d\n", t, m, id, expect[id], got[id], before[id]);for(uint32_t j=0;j<4u;j++){const hp_route_t*q=&hp.macro[t][m].route[j];const param_desc_t*d=q->ref.kind==HP_TRACK?hp_desc(q->ref):0;const param_desc_t*d2=hp_tid(q->ref)<P_COUNT?track_desc(tr,hp_tid(q->ref)):0;printf("  j%u cls%u kind%u tr%u tid%u amt%d hpdesc[%d,%d] trkdesc[%d,%d]\n",j,v.cls[j],q->ref.kind,q->ref.track,hp_tid(q->ref),q->amount,d?d->min:0,d?d->max:0,d2?d2->min:0,d2?d2->max:0);}}
                assert(!"route model differs from hp_begin");
            }
            assert(!(hp_macro_noeffect(t, m)) || !v.live);
            cases++;
        }
        for (uint32_t k = 0; k < 4u; k++) hp.macro[t][k].base = 0;
    }
    assert(live_total > 2000u && cancel_total > 100u && none_total > 2000u);
    printf("model vs hp_begin: %u macro cases, %u live, %u cancelling, %u ineffective routes\n", cases, live_total, cancel_total, none_total);
}

/* K2 */
static void f1_cases(void)
{
    int e, o, sm, w, w2;
    hp_macro_view_t v;
    seq_stop(); project_init_runtime(); hp_el1.on = 0; song.sel = 0; song.playing = 0;
    e = find_id(want_enum, 0); o = find_id(want_onoff, 0); sm = find_id(want_small, 0); w = find_id(want_wide, 0); w2 = find_id(want_wide, (uint32_t)w + 1u);
    assert(e >= 0 && sm >= 0 && w >= 0 && w2 >= 0);          /* (no ON-OFF target exists among the track parameters: ENUM covers that branch) */
    if (o < 0) o = e;
    clear_macros(0);
    set_route(0, 0, 0, (uint32_t)e, 30); set_route(0, 0, 1, (uint32_t)o, 30); set_route(0, 0, 2, (uint32_t)sm, 1);
    hp_macro_view(0, 0, &v);                                                       /* the old predicate counted these three as active */
    assert(v.cls[0] == HP_RT_INERT && v.cls[1] == HP_RT_INERT && v.cls[2] == HP_RT_INERT && v.cls[3] == HP_RT_EMPTY);
    assert(v.configured == 3 && v.live == 0 && hp_routes_active(0, 0) == 0 && hp_macro_noeffect(0, 0));
    set_route(0, 0, 3, (uint32_t)w, 20);                                           /* one that moves: the macro has an effect now */
    hp_macro_view(0, 0, &v);
    assert(v.cls[3] == HP_RT_LIVE && v.live == 1 && !hp_macro_noeffect(0, 0));
    set_route(0, 1, 0, (uint32_t)w, 25); set_route(0, 1, 1, (uint32_t)w, -25);     /* equal and opposite: configured, cancelled */
    hp_macro_view(0, 1, &v);
    assert(v.cls[0] == HP_RT_CANCEL && v.cls[1] == HP_RT_CANCEL && v.live == 0 && hp_macro_noeffect(0, 1));
    set_route(0, 1, 2, (uint32_t)w, 3);                                            /* a third route leaves a sum: all live again */
    hp_macro_view(0, 1, &v);
    assert(v.cls[0] == HP_RT_LIVE && v.cls[1] == HP_RT_LIVE && v.cls[2] == HP_RT_LIVE && v.live == 3);
    set_route(0, 2, 0, (uint32_t)w, 20); set_route(0, 2, 1, (uint32_t)w2, -20);    /* two targets, not cancelling */
    hp_macro_view(0, 2, &v);
    assert(v.live == 2 && !hp_macro_noeffect(0, 2));
    set_route(0, 3, 0, (uint32_t)w, 20); hp.macro[0][3].route[0].ref.track = 1;    /* another track's target: hp_begin skips it */
    hp_macro_view(0, 3, &v);
    assert(v.cls[0] == HP_RT_UNAVAIL && v.live == 0 && hp_macro_noeffect(0, 3));
    hp.macro[0][3].route[0].ref.track = 255;                                       /* SEL follows the selected track */
    hp_macro_view(0, 3, &v);
    assert(v.cls[0] == HP_RT_LIVE);
    song.sel = 1; hp_macro_view(0, 3, &v); assert(v.cls[0] == HP_RT_UNAVAIL); song.sel = 0;
    hp.macro[0][3].route[0].amount = 0;                                            /* neutral: set up, 0, no marker, no effect */
    hp_macro_view(0, 3, &v);
    assert(v.cls[0] == HP_RT_NEUTRAL && v.configured == 0 && !hp_macro_noeffect(0, 3));
    clear_macros(0);
    for (uint32_t m = 0; m < 4u; m++) assert(!hp_macro_noeffect(0, m) && hp_routes_active(0, m) == 0);   /* no route at all: empty, not marked */
    puts("F1 cases ok");
}

/* K3 */
static void f2_chooser_vs_apply(void)
{
    int x;
    track_t *tr = &trk[0];
    hp_macro_view_t v;
    int16_t before[P_COUNT];
    seq_stop(); project_init_runtime(); hp_el1.on = 0; song.sel = 0; song.playing = 0;
    x = find_id(want_off_list, 0);
    assert(x >= 0);
    clear_macros(0); mid_all(tr);
    set_route(0, 0, 0, (uint32_t)x, 40);
    hp_macro_view(0, 0, &v);
    assert(v.cls[0] == HP_RT_LIVE && v.live == 1 && v.off_list == 1);                 /* applies, though K3 could never have picked it */
    hp.macro[0][0].base = 127; memcpy(before, tr->p, sizeof before);
    hp_begin(tr); assert(tr->p[x] != before[x]); hp_end(tr);                         /* CURRENT BEHAVIOUR: moved (decision:owner, audio path) */
    assert(!memcmp(before, tr->p, sizeof before));
    hp.macro[0][0].base = 0;
    puts("F2 pinned");
}
static void open_map(void)
{
    ui.home = ui.menu = ui.confirm = ui.layer = 0; ui.msg_t = 0; uxl.play = 0;
    ui.page = (uint8_t)page_of(GR_MACROMAP); fm1_in.buttons = 0; fm1_in.notes = 0;
}
static void f2_chooser_walk(void)
{
    uint32_t steps = 0, last = 0xFFFFu;
    seq_stop(); project_init_runtime(); hp_el1.on = 0; song.sel = 0; open_map();
    clear_macros(0); hp_macro_sel = 0; hp_route_sel = 0;
    for (uint32_t n = 0; n < 400u; n++) {
        const hp_route_t *r = &hp.macro[0][0].route[0];
        hp_page_knob(2, 1);
        if (!r->ref.kind) break;
        const param_desc_t *d = hp_desc(r->ref);
        assert(d && d->fmt != F_ENUM && d->fmt != F_ONOFF && motion_param(hp_tid(r->ref)));
        steps += !n || hp_tid(r->ref) != last;
        last = hp_tid(r->ref);
    }
    assert(steps > 10u);
    for (uint32_t n = 0; n < 400u; n++) hp_page_knob(2, -1);                         /* and back down to NONE: the route is cleared whole */
    assert(!hp.macro[0][0].route[0].ref.kind && !hp.macro[0][0].route[0].amount);
    printf("F2 chooser walk: %u eligible targets, all on the motion list\n", steps);
}

/* K4 */
static void f3_selectors_write_nothing(void)
{
    seq_stop(); project_init_runtime(); hp_el1.on = 0; song.sel = 0; open_map(); ui_input();
    clear_macros(0); hp_macro_sel = 0; hp_route_sel = 0; hp_dirty = 0;
    set_route(0, 0, 0, P_ATK, 10);
    hp_dirty = 0;
    take(&s0);
    for (uint32_t k = 0; k < 2u; k++)
        for (int dir = -1; dir <= 1; dir += 2) {
            for (uint32_t n = 0; n < 5u; n++) { web_enc(EN_K1 + k, dir); ui_input(); }
            assert(hp_dirty == 0);
        }
    take(&s1);
    assert(!memcmp(&s0, &s1, sizeof s0));                                          /* no stored route, no parameter, no flash write */
    /* K3 / K4: dirty exactly when the stored route changed */
    hp_macro_sel = 0; hp_route_sel = 0; hp_dirty = 0;
    web_enc(EN_K4, 1); ui_input();
    assert(hp.macro[0][0].route[0].amount == 11 && hp_dirty == 1);
    hp.macro[0][0].route[0].amount = 63; hp_dirty = 0;
    web_enc(EN_K4, 5); ui_input();
    assert(hp.macro[0][0].route[0].amount == 63 && hp_dirty == 0);                   /* at the end stop: no change, no mark */
    hp.macro[0][0].route[0].amount = -64;
    web_enc(EN_K4, -5); ui_input();
    assert(hp.macro[0][0].route[0].amount == -64 && hp_dirty == 0);
    hp_route_sel = 1; hp_dirty = 0;                                                 /* an empty slot turned down stays empty */
    web_enc(EN_K3, -1); ui_input();
    assert(!hp.macro[0][0].route[1].ref.kind && hp_dirty == 0);
    web_enc(EN_K3, 1); ui_input();
    assert(hp.macro[0][0].route[1].ref.kind == HP_TRACK && hp_dirty == 1);
    hp_dirty = 0; take(&s0);
    web_enc(EN_K3, -1); ui_input();                                                 /* back to NONE: cleared and marked once */
    assert(!hp.macro[0][0].route[1].ref.kind && hp_dirty == 1);
    puts("F3 selectors write nothing; routes dirty only when changed");
}

/* K5 */
static unsigned expect_support(uint32_t eng, uint32_t wave, uint32_t w1, unsigned dest)
{
    if (dest != UXL_ED_SHP) return UXL_EDS_ACTIVE;
    switch (eng) {
    case ENGI_PHYS: return wave >= 4 ? UXL_EDS_ACTIVE : UXL_EDS_NONE;   /* BBD, B.LOOP: FDBK */
    case ENGI_SEM: return wave == 3 || w1 == 3 ? UXL_EDS_ACTIVE : UXL_EDS_NONE;
    case ENGI_HADES: case ENGI_ENSEMBLE: return UXL_EDS_COND;
    case ENGI_DRONE: case ENGI_NOISE: return UXL_EDS_ACTIVE;          /* COUPLE, COLR */
    default: return wave == 4 || wave == 5 ? UXL_EDS_ACTIVE : wave == 3 || wave == 6 ? UXL_EDS_NONE : UXL_EDS_COND;
    }
}
static void envdest_matrix(void)
{
    uint32_t n = 0, none = 0, engines = 0;
    seq_stop(); project_init_runtime(); hp_el1.on = 0;
    for (uint32_t e = 0; e < NENGINES; e++) {
        if (!eng_ok(e)) continue;
        engines++;
        for (uint32_t wave = 0; wave < 8u; wave++)
            for (uint32_t w1 = 0; w1 < 4u; w1++) {
                track_t *tr = &trk[1];
                tr->engine = tr->eng_req = (uint8_t)e;
                tr->p[P_E0] = (int16_t)wave; tr->p[P_E1] = (int16_t)w1;
                for (unsigned dest = 0; dest < 3u; dest++) {
                    unsigned want = ENGINES[e]->ownenv ? UXL_EDS_NONE : expect_support(e, wave, w1, dest);
                    assert(uxl_envdest_support(tr, dest) == want);
                    for (int amount = -64; amount <= 63; amount += 127) {          /* -64 and 63; zero below */
                        static const uint8_t ID[3] = {P_ED_FLT, P_ED_PIT, P_ED_SHP};
                        tr->p[ID[dest]] = (int16_t)amount;
                        assert(uxl_envdest_noeffect(tr, dest) == (want == UXL_EDS_NONE));
                        assert(uxl_envdest_noeffect_id(tr, ID[dest]) == (want == UXL_EDS_NONE));
                        tr->p[ID[dest]] = 0;
                        assert(!uxl_envdest_noeffect(tr, dest));                    /* zero is neutral: never marked */
                        n++; none += want == UXL_EDS_NONE;
                    }
                }
                /* a pending switch to another engine does not move the marker until it has happened */
                tr->eng_req = (uint8_t)(e == ENGI_PHYS ? ENGI_SEM : ENGI_PHYS);
                assert(uxl_envdest_support(tr, UXL_ED_SHP) == (ENGINES[e]->ownenv ? UXL_EDS_NONE : expect_support(e, wave, w1, UXL_ED_SHP)));
            }
    }
    assert(uxl_envdest_noeffect_id(&trk[0], P_LEVEL) == 0 && engines >= 6u && none > 80u);
    printf("ENV DEST matrix: %u engines, %u cases, %u without consumer\n", engines, n, none);
}

/* K6 */
static unsigned mid_pixels(int x0, int y0, int x1, int y1)
{
    unsigned c = 0;
    for (int y = y0; y < y1; y++) for (int x = x0; x < x1; x++) c += web_screen()[y * 240 + x] == __builtin_bswap16(T_MID);
    return c;
}
static void dump_ppm(const char *name)
{
    const char *dir = getenv("MM_DUMP");
    char path[512];
    FILE *f;
    if (!dir) return;
    snprintf(path, sizeof path, "%s/%s.ppm", dir, name);
    f = fopen(path, "wb");
    assert(f);
    fputs("P6\n240 240\n255\n", f);
    for (unsigned i = 0; i < 240u * 240u; i++) { uint16_t c = __builtin_bswap16(web_screen()[i]); fputc(((c >> 11) & 31) * 255 / 31, f); fputc(((c >> 5) & 63) * 255 / 63, f); fputc((c & 31) * 255 / 31, f); }
    assert(!fclose(f));
}
static void build_draw(uint32_t page)
{
    context(); uxl.play = 0; ui.page = (uint8_t)page; ui.hot_t = 0;
    ui.force = 1; ui_draw(); lcd_sync();
    ui.force = 1; ui_draw(); lcd_sync();
}
static uint16_t shot[240 * 240];
static void frames(void)
{
    uint32_t map = page_of(GR_MACROMAP), macro = page_of(GR_MACRO), dest = 0;
    int e, w;
    uxl_save_t m;
    for (uint32_t i = 0; i < NPAGES; i++) if (str_eq(PAGES[i].title, "ENV DEST")) dest = i;
    assert(dest);
    seq_stop(); project_init_runtime(); hp_el1.on = 0;
    e = find_id(want_enum, 0); w = find_id(want_wide, 0);
    clear_macros(0);
    set_route(0, 0, 0, (uint32_t)w, 30); set_route(0, 0, 1, (uint32_t)e, 30);
    set_route(0, 0, 2, (uint32_t)w + 0u, 0);                                            /* slot 3 left empty below */
    memset(&hp.macro[0][0].route[2], 0, sizeof hp.macro[0][0].route[2]);
    hp_macro_sel = 0; hp_route_sel = 0;
    /* MAP */
    take(&s0); build_draw(map); take(&s1);
    assert(!memcmp(&s0, &s1, sizeof s0));                                              /* drawing writes nothing */
    uxl_save_model(&m);
    assert(m.kind == 3 && !m.r[0].noeff && m.r[1].noeff && !m.r[2].noeff && !m.r[3].noeff);
    memcpy(shot, web_screen(), sizeof shot);
    hp.macro[0][0].route[1].ref = hp_track_ref(0, (uint32_t)w + 0u, 0xFFFF);          /* the same row made live (no marker) */
    hp.macro[0][0].route[1].ref.id = hp.macro[0][0].route[0].ref.id;
    hp.macro[0][0].route[1].amount = 30;
    build_draw(map); uxl_save_model(&m);
    assert(!m.r[1].noeff && m.r[0].noeff == 0);
    {   /* the marker changes only pixels between x8 and x231; the rails columns stay as they were */
        unsigned diff = 0, out = 0;
        for (unsigned y = 28; y < 226; y++) for (unsigned x = 0; x < 240u; x++)
            if (shot[y * 240 + x] != web_screen()[y * 240 + x]) { diff++; out += x < 8u || x > 231u; }
        assert(diff > 100u && out == 0);
    }
    hp.macro[0][0].route[1].ref = hp_track_ref(0, (uint32_t)e, 0xFFFF);
    hp.macro[0][0].route[1].amount = 30;
    build_draw(map);
    assert(mid_pixels(128, 58 + 30 + 4, 200, 58 + 30 + 24) > 40u);                       /* the muted frame and its word are there (row 2) */
    dump_ppm("map");
    /* the header is one row (rule 4): "MACRO MAP" does not fit the 62 px, it shows "MAC MAP" without a "..." cut */
    {
        unsigned row = 0;
        for (unsigned y = 5; y < 20u; y++) for (unsigned x = 178; x < 240u; x++) row += web_screen()[y * 240 + x] != __builtin_bswap16(T_BG);
        assert(text_w(&AF_S, "MACRO MAP") > 62 && text_w(&AF_S, "MAC MAP") <= 62);
        assert(row > 20u);
    }
    /* MACRO: macro 1 has routes but none moves (marker over K1), macro 2 a live one, macro 3 and 4 nothing */
    clear_macros(0);
    set_route(0, 0, 0, (uint32_t)e, 30);
    set_route(0, 1, 0, (uint32_t)w, 30);
    take(&s0); build_draw(macro); take(&s1); dump_ppm("macro");
    assert(!memcmp(&s0, &s1, sizeof s0));
    assert(hp_macro_noeffect(0, 0) && !hp_macro_noeffect(0, 1) && !hp_macro_noeffect(0, 2) && !hp_macro_noeffect(0, 3));
    {
        unsigned c[4];
        for (unsigned k = 0; k < 4u; k++) c[k] = mid_pixels(36 + (int)k * 56 - 27, 187, 36 + (int)k * 56 + 28, 198);
        assert(c[0] > 30u && !c[1] && !c[2] && !c[3]);
    }
    /* ENV DEST: PHYS with SHP set has no consumer (marker over K3); FLT and PIT set do (none); zero shows none */
    {
        track_t *tr = &trk[0];
        tr->engine = tr->eng_req = ENGI_PHYS;
        tr->p[P_ED_FLT] = 20; tr->p[P_ED_PIT] = -12; tr->p[P_ED_SHP] = 30;
        take(&s0); build_draw(dest); take(&s1); dump_ppm("envdest");
        assert(!memcmp(&s0, &s1, sizeof s0));
        unsigned a = mid_pixels(36 + 2 * 56 - 27, 187, 36 + 2 * 56 + 28, 198), b = mid_pixels(36 - 27, 187, 36 + 28, 198), d = mid_pixels(36 + 56 - 27, 187, 36 + 56 + 28, 198);
        assert(a > 30u && !b && !d);
        tr->p[P_ED_SHP] = 0; build_draw(dest);
        assert(!mid_pixels(36 + 2 * 56 - 27, 187, 36 + 2 * 56 + 28, 198));
        tr->engine = tr->eng_req = 0; tr->p[P_ED_SHP] = 30; tr->p[P_E0] = 4; build_draw(dest);   /* ANALOG PWM: it has one */
        assert(!mid_pixels(36 + 2 * 56 - 27, 187, 36 + 2 * 56 + 28, 198));
    }
    puts("frames ok");
}

int main(void)
{
    web_nor_erase(); web_boot();
    for (unsigned j = 0; j < 1200; j++) web_render(44);
    seq_stop(); hp_el1.on = 0; memset(&uxl, 0, sizeof uxl); pl_committed.profile = PL_FULL;
    model_vs_hp_begin();  puts("PASS K1 MACRO route model against the real hp_begin / hp_end (signed, multi-target)");
    f1_cases();           puts("PASS K2 F1: configured versus applied, NO EFFECT per macro");
    f2_chooser_vs_apply();
    f2_chooser_walk();    puts("PASS K3 F2: chooser and applied routes (behaviour pinned)");
    f3_selectors_write_nothing(); puts("PASS K4 F3: selectors write nothing, routes dirty only when changed");
    envdest_matrix();     puts("PASS K5 ENV DEST support matrix per engine and wave");
    frames();             puts("PASS K6 NO EFFECT frames, rails, header title, read-only");
    return 0;
}
