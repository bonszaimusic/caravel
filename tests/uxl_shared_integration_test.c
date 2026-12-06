/* SPDX-License-Identifier: GPL-3.0-only
 * Real native web-firmware integration gate for the experimental shared UI.
 * The renderer and hardware gestures require separate acceptance. */
#define FELUCCA_HOME_PERF 1
#define FELUCCA_PERF_HW 1
#define FELUCCA_PAIR_MORPH 1
#define FELUCCA_CPU2 0
#define CARAVEL_ACTION_BANKS 1
#define FELUCCA_RANDOM_MORPH 1
#define CARAVEL_SLIM 1
#define CARAVEL_STASIS_EXPAND 1
#define CARAVEL_REVERB_MINIMAL 1
#define CARAVEL_FORMAT2 1
#define CARAVEL_UX_LAYERS 1
#define CARAVEL_UX_EVOLVE 1
#define CARAVEL_ELASTIC_P1 1
#define CARAVEL_ELASTIC_PLAYABLE 1
#define CARAVEL_UX_SHARED_PAGES 1
#include "../web/emu/felucca_web.c"
#include <assert.h>
static void lfo_hold(int on)
{
    fm1_in.buttons=on?(1u<<panel.btn[B_LFO]):0;
}
static void lfo_dest(void)
{
    uxl.play=1;uxl.area=UXL_MOVE;
    uxl_group_set(UXL_MOVE,uxl_legacy_area_ng(UXL_MOVE));
    assert(uxl_effective_shared_id()==UXL_SHARED_LFO_DEST);
}
static void boundary(void)
{
    trk[0].seq_idx=trk[0].p[P_SLEN]-1u;
    trk[0].seq_pos=step_samples(&trk[0],div_samples((uint32_t)trk[0].p[P_SDIV]),trk[0].seq_idx)-CTL;
    project_pattern_tick(CTL);
}
static void oct_tap(uint32_t labels)
{
    web_buttons(labels);
    for (uint32_t j = 0; j < 20; j++) web_render(44);
    web_buttons(0);
    for (uint32_t j = 0; j < 20; j++) web_render(44);
}
static void oct_key(uint32_t mask)
{
    web_keys(mask);
    for (uint32_t j = 0; j < 20; j++) web_render(44);
}
/* #44: the PLAY frame's projection memo gives the unmemoised answers, and a
 * later scope sees a changed profile, capability or requested identity. */
static uint32_t projection_hash(void)
{
    uint32_t h = 17u;
    for (uint32_t a = 0; a < UXL_N; a++) {
        uint8_t o[UXL_VIEW_CAP];
        uint32_t n = uxl_view_order(a, o);
        h = h * 33u + n + uxl_area_ng(a) * 7u;
        for (uint32_t p = 0; p < n; p++) h = h * 33u + o[p];
    }
    for (uint32_t i = 0; i < NELEM(UXL_SHARED); i++)
        h = h * 33u + (uint32_t)uxl_shared_available(&UXL_SHARED[i]) +
            uxl_shared_page(&UXL_SHARED[i]) * 5u;
    return h * 33u + uxl_group_now() + uxl_effective_shared_id() * 31u;
}
static void capacity_fixture(void)
{
    /* Exercise future logical sizes without registering new live pages. */
    for (unsigned n = 0; n <= PL_SLOT_COUNT; n++) {
        for (unsigned k = 0; k <= n; k++) {
            uint8_t bits[PL_MASK_SIZE + 2u] = {0};
            bits[0] = 0xa5;
            bits[PL_MASK_SIZE + 1u] = 0x5a;
            uxl_bitmap_set(bits + 1, n, k);
            uxl_bitmap_set(bits + 1, n, UINT32_MAX);
            assert(bits[0] == 0xa5 && bits[PL_MASK_SIZE + 1u] == 0x5a);
            for (unsigned byte = 0; byte < PL_MASK_SIZE; byte++)
                assert(bits[byte + 1u] == (k < n && byte == (k >> 3) ? (1u << (k & 7u)) : 0u));
            for (unsigned j = 0; j <= n; j++)
                assert(uxl_bitmap_has(bits + 1, n, j) == (j == k && k < n));
            assert(!uxl_bitmap_has(bits + 1, n, UINT32_MAX));
        }
        const unsigned visible = pl_menu_visible_slots(n);
        assert(visible == (n < 7u ? n : 7u));
        for (unsigned selected = 0; selected <= n + 2u; selected++) {
            unsigned occurrences = 0, prev = 0;
            for (unsigned row = 0; row < visible + 3u; row++) {
                const unsigned logical = pl_menu_logical_row(n, selected, row);
                occurrences += logical == selected;
                assert(logical <= n + 2u);
                if (row == 0) assert(logical == 0);
                else if (row <= visible) {
                    assert(logical >= 1u && logical <= n);
                    if (row > 1u) assert(logical == prev + 1u);
                } else assert(logical == n + row - visible);
                if (n <= 7u) assert(logical == row);
                assert(28u + row * 18u <= 190u);
                prev = logical;
            }
            assert(occurrences == 1u);
        }
    }
}

static void projection_memo_fixture(void)
{
    project_init_runtime();
    for (uint32_t prof = 0; prof < 3; prof++)
        for (uint32_t rtype = 0; rtype < 4; rtype++)
            for (uint32_t a = 0; a < UXL_N; a++)
                for (uint32_t id = 0; id <= NELEM(UXL_SHARED); id++) {
                    pl_committed.profile = (uint8_t)prof;
                    song.g[G_RTYPE] = (int16_t)rtype;
                    memset(&uxl, 0, sizeof uxl);
                    uxl.play = 1; uxl.area = (uint8_t)a;
                    uxl.shared_id[a] = id ? UXL_SHARED[id - 1u].id : 0;
                    uint32_t plain = projection_hash();
                    uxl_memo_begin();
                    for (unsigned i = 0; i < UXL_SHARED_BYTES; i++)
                        assert(!uxl_memo.known[i] && !uxl_memo.avail[i] && !uxl_memo.found[i]);
                    assert(projection_hash() == plain);
                    assert(projection_hash() == plain);
                    uxl_memo_end();
                    ui.force = 1;
                    web_frame();
                    assert(!uxl_memo.on);
                }
    pl_committed.profile = PL_FULL;
    song.g[G_RTYPE] = 0;
    memset(&uxl, 0, sizeof uxl);
}
static void octave_fixture(void)
{
    project_init_runtime();
    memset(&uxl, 0, sizeof uxl);
    uxl.play = 1; uxl.area = UXL_SOUND;
    ui.home = 1; ui.layer = ui.menu = ui.confirm = 0;
    song.grid = 0;
    const int8_t expected[NTRK] = {-2, 1, -3, 3};
    for (uint32_t t = 0; t < NTRK; t++) {
        track_select(t);
        assert(KB_OCTAVE(t) == 0);
        for (uint32_t j = 0; j < (uint32_t)(expected[t] < 0 ? -expected[t] : expected[t]); j++)
            oct_tap(1u << (expected[t] < 0 ? B_OCTDN : B_OCTUP));
        assert(KB_OCTAVE(t) == expected[t]);
    }
    oct_tap(1u << B_OCTUP); /* saturation on T4 */
    assert(KB_OCTAVE(3) == 3);
    track_select(2);
    oct_tap(1u << B_OCTDN); /* saturation on T3 */
    assert(KB_OCTAVE(2) == -3);
    for (uint32_t mode = 0; mode < 2; mode++) {
        uxl.play = (uint8_t)mode;
        for (uint32_t t = 0; t < NTRK; t++) {
            track_select(t);
            assert(KB_OCTAVE(t) == expected[t]);
            assert(oct_leds() == (expected[t] < 0 ? 1u : 2u));
            trk[t].eng_req = 0;
            trk[t].p[P_QUANT] = QN_OFF;
            trk[t].p[P_TRANS] = 0;
            trk[t].p[P_CHRD] = CH_OFF;
            trk[t].p[P_AMODE] = 0;
            trk[t].p[P_LATCH] = LT_OFF;
            assert(kb_map(&trk[t], 7) == (uint32_t)(60 + 12 * expected[t]));
        }
    }
    harmony_on = 0;
    track_select(0);
    oct_key(1u << 7);
    assert(kb_trk[7] == 0 && kb_note[7] == 36 && kb_chn[7] != 0);
    track_select(1);
    oct_tap(1u << B_OCTUP);
    assert(KB_OCTAVE(0) == -2 && KB_OCTAVE(1) == 2);
    assert(kb_trk[7] == 0 && kb_note[7] == 36);
    oct_key(0);
    assert(!kb_chn[7] && !kb_midin[7]);
    track_select(3);
    oct_tap((1u << B_OCTDN) | (1u << B_OCTUP));
    assert(KB_OCTAVE(3) == 0 && KB_OCTAVE(0) == -2 && KB_OCTAVE(1) == 2 && KB_OCTAVE(2) == -3);
    /* Pair setup initializes a new project; establish fresh distinct ranges. */
    assert(web_pair_prepare(0, 2, ENGI_SEM, ENGI_DRONE));
    for (uint32_t j = 0; j < 50; j++) web_render(44);
    trk[0].p[P_QUANT] = QN_OFF; trk[0].p[P_TRANS] = 0;
    trk[0].p[P_CHRD] = CH_OFF; trk[0].p[P_LATCH] = LT_OFF;
    trk[0].p[P_AMODE] = AM_OFF;
    track_select(0);
    oct_tap(1u << B_OCTUP);
    track_select(2);
    for (uint32_t j = 0; j < 3; j++) oct_tap(1u << B_OCTDN);
    assert(KB_OCTAVE(0) == 1 && KB_OCTAVE(2) == -3);
    /* Pair's follower keyboard uses its range before routing to the owner. */
    oct_key(1u << 7);
    assert(kb_trk[7] == 0 && kb_note[7] == 24 && kb_chn[7] != 0);
    track_select(0);
    oct_key(0);
    assert(!kb_chn[7] && !kb_midin[7]);
    /* The ARP must store the same octave snapshot, not its owner's range. */
    trk[0].p[P_AMODE] = AM_UP; trk[0].p[P_AHOLD] = 0; trk[0].p[P_AOCT] = 1;
    track_select(2);
    oct_key(1u << 7);
    assert(trk[0].nheld == 1 && trk[0].held[0] == 24 && held_key[0][0] == 8u);
    oct_tap(1u << B_OCTUP);
    assert(KB_OCTAVE(2) == -2 && KB_OCTAVE(0) == 1);
    uint32_t notes[64], count;
    assert(arp_list(&trk[0], notes, &count) == 1 && count == 1 && notes[0] == 24);
    track_select(0);
    oct_key(0);
    assert(!trk[0].nheld && !trk[0].arp_phys && !kb_chn[7] && !kb_midin[7]);
    pair_disable();
    project_init_runtime();
    for (uint32_t t = 0; t < NTRK; t++) assert(KB_OCTAVE(t) == 0);
}
static void select_owner_fixture(void)
{
    memset(&uxl, 0, sizeof uxl);
    web_buttons(0);
    web_keys(0);
    ui.menu = ui.confirm = ui.home = 0;
    ml_off();
    ui_input();
    uxl.play = 1;
    uxl.area = UXL_MOVE;
    assert(uxl_view_ng(UXL_MOVE) > 1u);
    uxl_group_set(UXL_MOVE, uxl_view_at(UXL_MOVE, 0));
    web_buttons(1u << B_LFO);
    ui_input();
    assert(mom_down());
    uint32_t before = uxl_group_now();
    uint16_t requested = uxl.shared_id[UXL_MOVE];
    int16_t bpm = song.g[G_BPM];
    web_enc(EN_SELECT, 2);
    ui_input();
    assert(uxl.area == UXL_MOVE && uxl_group_now() == before);
    assert(uxl.shared_id[UXL_MOVE] == requested && song.g[G_BPM] == bpm);
    web_buttons(0);
    ui_input();
    for (uint32_t j = 0; j < 500; j++) web_render(44);
    uxl.play = 1;
    uxl.area = UXL_MOVE;
    uxl_group_set(UXL_MOVE, uxl_view_at(UXL_MOVE, 0));
    web_enc(EN_SELECT, 1);
    ui_input();
    assert(uxl_view_pos(UXL_MOVE, uxl_group_now()) == 1u);
}
static void select_burst_fixture(void)
{
    uxl.play = 1;
    uxl.area = UXL_MOVE;
    uint32_t n = uxl_view_ng(UXL_MOVE);
    assert(n >= 3u);
    for (uint32_t start = 0; start < n; start++) {
        for (int32_t s = -10; s <= 10; s++) {
            uxl_group_set(UXL_MOVE, uxl_view_at(UXL_MOVE, start));
            uxl_select(s);
            uint32_t burst = uxl_group_now();
            uint16_t burst_id = uxl.shared_id[UXL_MOVE];
            uxl_group_set(UXL_MOVE, uxl_view_at(UXL_MOVE, start));
            for (int32_t left = s; left; left += left > 0 ? -1 : 1)
                uxl_select(left > 0 ? 1 : -1);
            assert(burst == uxl_group_now());
            assert(burst_id == uxl.shared_id[UXL_MOVE]);
            assert(uxl_view_pos(UXL_MOVE, burst) ==
                   (uint32_t)clamp((int32_t)start + s, 0, (int32_t)n - 1));
        }
    }
    uxl_group_set(UXL_MOVE, uxl_view_at(UXL_MOVE, 0));
    uxl.shared_id[UXL_MOVE] = 0xffffu; /* unresolved requested ID */
    uxl_select(-5);
    assert(uxl.shared_id[UXL_MOVE] == 0xffffu);
    uxl_select(0);
    assert(uxl.shared_id[UXL_MOVE] == 0xffffu);
    uxl_select(2);
    assert(uxl_view_pos(UXL_MOVE, uxl_group_now()) == 2u);
    assert(uxl.shared_id[UXL_MOVE] != 0xffffu);
}
#if CARAVEL_FX_ARCH_V2 && CARAVEL_STASIS2
static void hidden_home_fixture(void)
{
    memset(&uxl, 0, sizeof uxl);
    fm1_in.buttons = fm1_in.notes = 0;
    ui.home = ui.menu = ui.confirm = 0;
    const uxl_shared_t *d = uxl_shared_by_id(UXL_SHARED_DELAY);
    assert(d);
    uint32_t delay = uxl_shared_page(d);
    assert(delay < NPAGES);
    song.g[G_RTYPE] = FX_DELAY;
    ui.page = (uint8_t)delay;
    uxl_toggle();
    assert(uxl.play && uxl_effective_shared_id() == d->id);
    song.g[G_RTYPE] = FX_STASIS;
    assert(!uxl_shared_available(d));
    uxl_toggle();
    assert(!uxl.play && !ui.home && ui.page != delay && page_visible(ui.page));
    uint32_t fallback = ui.page;
    uxl_build_page_changed(); /* same context: no explicit navigation */
    assert(ui.page == fallback);
    uxl_toggle();
    assert(uxl.play && uxl.shared_id[UXL_SPACE] == d->id && uxl_effective_shared_id()!=d->id);
    uxl_toggle();
    assert(!uxl.play && ui.page == fallback);
    song.g[G_RTYPE] = FX_DELAY; /* context only, no page selection */
    uxl_toggle();
    assert(uxl.play && uxl_effective_shared_id() == d->id);
    uxl_toggle();
    assert(!uxl.play && ui.page == delay);
    uxl_toggle();
    song.g[G_RTYPE] = FX_STASIS;
    uxl_toggle();
    assert(!uxl.play && ui.page == fallback);
    uint8_t pages[NPAGES];uint32_t count=stasis_fx_pages(pages), pos=0;
    while(pos<count&&pages[pos]!=fallback)pos++;
    assert(pos<count&&count>1u);
    int32_t direction=pos+1u<count?1:-1;
    page_turn(direction);
    assert(ui.page != fallback);
    page_turn(-direction);
    assert(ui.page == fallback);
    uxl_toggle(); /* explicit navigation away and back supersedes the request */
    assert(uxl.play && uxl.shared_id[UXL_SPACE] != d->id);
}
#endif
static void profile_fixture(void)
{
    seq_stop();
    fm1_in.buttons=fm1_in.notes=0;ui.menu=ui.confirm=ui.home=0;
    pl_profile_t original=pl_committed;
    uint8_t raw[PL_WIRE_SIZE];memcpy(raw,PL_RAW,sizeof raw);
    settings_poll();
    uint32_t writes=web_flash_writes;
    int16_t saved_p[NTRK][P_COUNT],saved_g[G_COUNT];
    for(uint32_t t=0;t<NTRK;t++)memcpy(saved_p[t],trk[t].p,sizeof saved_p[t]);
    memcpy(saved_g,song.g,sizeof saved_g);
    uint32_t selected=song.sel;
    ui.menu=1;ui.menu_sel=MI_PLAY_LAYOUT;menu_input(2u);
    assert(ui.menu==4u&&pl_equal(&pl_draft,&pl_committed));
    pl_menu_row=PL_MENU_PROFILE;pl_menu_input(1u);
    assert(pl_equal(&original,&pl_committed)&&!memcmp(raw,PL_RAW,sizeof raw)&&web_flash_writes==writes);
    pl_menu_row=PL_MENU_DONE;pl_menu_input(2u);
    assert(ui.menu==1u&&pl_equal(&original,&pl_committed)&&!memcmp(raw,PL_RAW,sizeof raw));
    menu_input(2u);assert(ui.menu==4u);
    pl_menu_row=PL_MENU_FIRST+PL_ENV;menu_input(1u);
    assert(!pl_member(&pl_draft,PL_ENV)&&pl_member(&pl_committed,PL_ENV));
    assert(web_flash_writes==writes);
    /* A row detent and OCT+ in the same sample must not apply or discard. */
    pl_menu_row=PL_MENU_APPLY-1u; /* last appended slot, still no commit */
    web_enc(EN_PRESET,1);menu_input(2u);
    assert(ui.menu==4u&&pl_menu_row==PL_MENU_APPLY);
    assert(pl_equal(&original,&pl_committed)&&!memcmp(raw,PL_RAW,sizeof raw)&&web_flash_writes==writes);
    assert(!pl_member(&pl_draft,PL_ENV));
    web_enc(EN_PRESET,1);menu_input(2u);
    assert(ui.menu==4u&&pl_menu_row==PL_MENU_DONE&&!pl_member(&pl_draft,PL_ENV));
    assert(pl_equal(&original,&pl_committed)&&!memcmp(raw,PL_RAW,sizeof raw)&&web_flash_writes==writes);
    web_enc(EN_PRESET,-1);menu_input(0u);
    assert(pl_menu_row==PL_MENU_APPLY);
    pl_menu_input(2u);
    assert(pl_committed.profile==PL_CUSTOM&&!pl_member(&pl_committed,PL_ENV));
    assert(uxl_view_ng(UXL_SHAPE)==1u&&uxl_view_at(UXL_SHAPE,0u)==1u);
    assert(uxl_view_at(UXL_SHAPE,1u)==UXL_VIEW_EMPTY);
    uint32_t env=page_shared_index(UXL_PAGE_ENV,FAM_ENV);
    assert(env<NPAGES&&page_visible(env)&&!uxl_play_page_find(&PAGES[env],0,0));
    uxl.area=UXL_SHAPE;uxl.shared_id[UXL_SHAPE]=UXL_SHARED_ENV;
    assert(uxl_group_now()==1u&&uxl.shared_id[UXL_SHAPE]==UXL_SHARED_ENV);
    uxl_select(-1);assert(uxl.shared_id[UXL_SHAPE]==UXL_SHARED_ENV);
    settings_poll();
    writes=web_flash_writes;
    pl_menu_input(2u);settings_poll();assert(web_flash_writes==writes);
    pl_profile_t restored;assert(pl_decode(&restored,PL_RAW,PL_WIRE_SIZE)==PL_VALID&&pl_equal(&restored,&pl_committed));
    persist_t stored;
    assert(pl_save_state()==PL_SAVE_STORED);
    assert(st_load(OBJ_SETTINGS,&stored,sizeof stored)==sizeof stored);
    assert(pl_decode(&restored,stored.favorites.factory[14],PL_WIRE_SIZE)==PL_VALID&&pl_equal(&restored,&pl_committed));
    /* Restore requested hidden page without changing its underlying bindings. */
    pl_draft=original;pl_menu_input(2u);
    assert(uxl_group_now()==0u&&uxl_effective_shared_id()==UXL_SHARED_ENV);
    assert(uxl_play_page_find(&PAGES[env],0,0));
    const uint32_t source=page_shared_index(UXL_PAGE_LFO_SOURCE,FAM_LFO);
    uint32_t area,group;
    assert(source<NPAGES&&uxl_play_page_find(&PAGES[source],&area,&group));
    assert(area==UXL_MOVE&&uxl_shared_for_group(area,group)->id==UXL_LFO_SOURCE_ID);
    assert(UXL_LFO_SOURCE_ID!=UXL_LFO_LIVE_ID&&UXL_LFO_LIVE_ID!=UXL_SHARED_LFO_DEST);
    for(uint32_t t=0;t<NTRK;t++)assert(!memcmp(saved_p[t],trk[t].p,sizeof saved_p[t]));
    assert(!memcmp(saved_g,song.g,sizeof saved_g)&&song.sel==selected);
    ui.menu=0;ui.force=1;
}
/* #45: the three pilots' slots come from the bindings uxl_knob writes; the
 * adapter writes nothing and starts no note; each real turn changes only the
 * slot it names. */
typedef struct { int16_t p[NTRK][P_COUNT], g[G_COUNT]; uint32_t flash; uint8_t v[sizeof trk]; } p03_state_t;
static p03_state_t p03_before, p03_after;
static void p03_take(p03_state_t *s)
{
    for (uint32_t t = 0; t < NTRK; t++) memcpy(s->p[t], trk[t].p, sizeof s->p[t]);
    memcpy(s->g, song.g, sizeof s->g);
    s->flash = web_flash_writes;
    memcpy(s->v, trk, sizeof trk);     /* voices, note stacks and the rest of every track */
}
static void p03_page(uint32_t area, uint32_t g, const char *cues, const uint8_t *id, uint8_t global)
{
    uxl_slot_t v[4];
    uxl.play = 1; uxl.area = (uint8_t)area; uxl_group_set(area, g);
    assert(uxl_group_now() == g);
    p03_take(&p03_before);
    uxl_slot_views(area, g, v);
    uxl_memo_begin(); uxl_slot_views(area, g, v); uxl_memo_end();
    p03_take(&p03_after);
    assert(!memcmp(&p03_before, &p03_after, sizeof p03_before));
    for (uint32_t k = 0; k < 4u; k++) {
        static const char C[] = "EUBDX";
        assert(C[v[k].cue] == cues[k]);
        if (cues[k] == 'E') assert(!v[k].desc);
        else {
            assert(v[k].desc && v[k].ref.id == id[k]);
            assert(v[k].ref.kind == (global ? HP_GLOBAL : HP_TRACK));
            assert(v[k].value == hp_get(v[k].ref) && v[k].live == 255 && !v[k].held);
            if (cues[k] == 'B') assert(v[k].neutral > 0 && v[k].neutral < 127);
        }
        int16_t *at = cues[k] == 'E' ? 0 : global ? &song.g[id[k]] : &TSEL->p[id[k]];
        int16_t old = at ? *at : 0;
        if (at) *at = v[k].desc->min;
        p03_take(&p03_before);
        uxl_knob(k, 4);
        p03_take(&p03_after);
        assert(p03_before.flash == p03_after.flash);
        if (!at) assert(!memcmp(&p03_before, &p03_after, sizeof p03_before));
        else {
            assert(*at != v[k].desc->min);
            /* undo the one named value: nothing else may differ */
            if (global) p03_after.g[id[k]] = p03_before.g[id[k]];
            else p03_after.p[song.sel][id[k]] = p03_before.p[song.sel][id[k]];
            assert(!memcmp(p03_after.p, p03_before.p, sizeof p03_before.p));
            assert(!memcmp(p03_after.g, p03_before.g, sizeof p03_before.g));
            *at = old;
            /* MOMENTARY: reported while held, restored by the existing handler */
            *at = v[k].desc->min;
            lfo_hold(1); uxl_knob(k, 4);
            uxl_slot_t h[4]; uxl_slot_views(area, g, h);
            assert(h[k].held && h[k].value != v[k].desc->min);
            lfo_hold(0); uxl_mom_poll();
            uxl_slot_views(area, g, h);
            assert(!h[k].held && h[k].value == v[k].desc->min);
            *at = old;
        }
    }
}
static void pilot_contract_fixture(void)
{
    static const uint8_t chorus[4] = {G_CRATE, G_CDEPTH, 0, 0};
    static const uint8_t env[4] = {P_ATK, P_DEC, P_SUS, P_REL};
    static const uint8_t live[4] = {P_LRATE, P_LD_PIT, P_LD_FLT, P_LD_AMP};
    static const uint8_t dest[4] = {P_LD_PIT, P_LD_FLT, P_LD_SHP, P_LD_AMP};
    seq_stop();
    project_init_runtime();
    memset(&uxl, 0, sizeof uxl);
    fm1_in.buttons = fm1_in.notes = 0; ui.menu = ui.confirm = ui.home = 0;
    pl_committed.profile = PL_FULL; hp_el1.on = 0; song.sel = 0; ui.ml.on = 0;
    uxl.play = 1;
    p03_page(UXL_SPACE, uxl_shared_group_for_id(UXL_SPACE, UXL_SHARED_CHORUS), "UUEE", chorus, 1);
    TSEL->p[P_ESYNC] = 0;
    p03_page(UXL_SHAPE, 0, "UUUU", env, 0);
    TSEL->p[P_ESYNC] = 1;
    p03_page(UXL_SHAPE, 0, "DDUD", env, 0);
    TSEL->p[P_ESYNC] = 0;
    p03_page(UXL_MOVE, 0, "UBBU", live, 0);
    p03_page(UXL_MOVE, uxl_shared_group_for_id(UXL_MOVE, UXL_SHARED_LFO_DEST), "BBBU", dest, 0);
    assert(uxl_control_cue(1, 0, 0, 0) == UXL_CUE_BLOCKED && uxl_control_cue(0, 0, 127, 0) == UXL_CUE_EMPTY);
    uxl.mom = 0; ui.force = 1;
}
/* #47 functional ENV read model: compare to the actual audio coefficient
 * writer, including the measured external clock, without rendering or notes. */
static void env_model_fixture(void)
{
    static const uint8_t id[4]={P_ATK,P_DEC,P_SUS,P_REL};
    project_init_runtime();
    memset(&uxl,0,sizeof uxl);
    fm1_in.buttons=fm1_in.notes=0; ui.menu=ui.confirm=ui.home=0;
    pl_committed.profile=PL_FULL; hp_el1.on=0;
    int16_t old_clock=song.g[G_CLOCK], old_bpm=song.g[G_BPM];
    uint32_t old_beat=midi_beat_samples, covered=0;
    for(uint32_t tr=0;tr<NTRK;tr++){
        song.sel=tr;
        const uxl_shared_t *p=uxl_shared_by_id(UXL_SHARED_ENV);
        assert(p);
        if(!uxl_shared_available(p)){
            uxl_env_view_t unavailable;
            assert(!uxl_env_state(&unavailable));
            continue;
        }
        covered++;
        for(uint32_t sync=0;sync<2;sync++)
            for(uint32_t clock=0;clock<2;clock++){
                TSEL->p[P_ESYNC]=(int16_t)sync;
                song.g[G_CLOCK]=(int16_t)clock;
                song.g[G_BPM]=90;
                midi_beat_samples=20000u;
                for(uint32_t raw=0;raw<128;raw++){
                    for(uint32_t k=0;k<4;k++)TSEL->p[id[k]]=(int16_t)((raw+k*31u)&127u);
                    esync_coef(TSEL);
                    uxl_env_view_t v;
                    p03_take(&p03_before);
                    assert(uxl_env_state(&v));
                    p03_take(&p03_after);
                    assert(!memcmp(&p03_before,&p03_after,sizeof p03_before));
                    assert(v.track==tr && v.sync==sync);
                    assert(v.engine==TSEL->engine && v.requested==TSEL->eng_req);
                    assert(v.quarter==(sync?beat_samples():0u));
                    assert(v.attack==T_ESYNC(TSEL)[0] && v.decay==T_ESYNC(TSEL)[1] && v.release==T_ESYNC(TSEL)[2]);
                    assert(v.sustain==((uint32_t)TSEL->p[P_SUS]<<17));
                    const engine_t *e=ENGINES[eng_idx(TSEL->engine)];
                    assert(v.ownenv==(e->ownenv!=0) && v.amp==(e->amp!=0));
                    assert(v.cells==(eng_idx(TSEL->engine)==ENGI_DRONE && drone_cells(TSEL)));
                    for(uint32_t k=0;k<4;k++){
                        assert(v.slot[k].ref.kind==HP_TRACK && v.slot[k].ref.track==tr && hp_tid(v.slot[k].ref)==id[k]);
                        assert(v.slot[k].desc==track_desc(TSEL,id[k]) && v.slot[k].value==TSEL->p[id[k]]);
                        assert(v.slot[k].cue==(sync && k!=2?UXL_CUE_DISCRETE:UXL_CUE_UNIPOLAR));
                        assert(v.slot[k].live==255u && !v.slot[k].held);
                    }
                }
            }
    }
    assert(covered>0u); /* no vacuous PASS when every ENV page is ineligible */
    song.g[G_CLOCK]=old_clock; song.g[G_BPM]=old_bpm; midi_beat_samples=old_beat;
    project_init_runtime(); memset(&uxl,0,sizeof uxl);
    puts("PASS ENV nominal host coefficients, actual selected-track descriptors and read-only frame");
}
int main(void)
{
    web_nor_erase();web_boot();
    for(uint32_t j=0;j<1200;j++)web_render(44);
    song.sel=0;hp_el1.on=0;memset(&uxl,0,sizeof uxl);
    lfo_dest();
    /* Existing BUILD-only learn policy: PLAY turns do not select new mappings. */
    ui.ml.on=1;ui.ml.pick=0;uxl_knob(0,1);assert(!ui.ml.pick);ml_off();
    /* Use actual knob dispatch, not the journal helper, for rejected fifth target. */
    uxl.ev_a=UXL_SOUND;uxl.ev_g=0;lfo_hold(1);
    for(uint32_t j=0;j<4;j++)uxl_knob(j,1);
    assert(uxl.mom==15);
    uxl.area=UXL_SHAPE;uxl_group_set(UXL_SHAPE,0);
    int16_t attack=TSEL->p[P_ATK];
    uxl_knob(0,1);
    assert(TSEL->p[P_ATK]==attack&&uxl.ev_a==UXL_SOUND&&uxl.ev_g==0);
    lfo_hold(0);uxl_mom_poll();
    uxl_knob(0,1);assert(uxl.ev_a==UXL_SHAPE&&uxl.ev_g==0);
    /* Same-engine preset replacement goes through load_begin / mom_back. */
    lfo_dest();TSEL->p[P_LD_PIT]=10;lfo_hold(1);uxl_knob(0,1);
    assert(uxl.mom&&TSEL->p[P_LD_PIT]!=10);
    apply_preset_to(TSEL,TSEL->preset);
    int16_t loaded=TSEL->p[P_LD_PIT];assert(!uxl.mom);
    lfo_hold(0);uxl_mom_poll();assert(TSEL->p[P_LD_PIT]==loaded);
    /* Real queued FULL launch must settle before publication and keep the
     * new scene when LFO is eventually released. No EVOLVE sync in this
     * test: the existing save-codec regression is a separate P0 gate. */
    song.g[G_CLOCK]=0;menu_put(MI_LIVELOAD,1);
    TSEL->p[P_LD_PIT]=55;
    seq_start();assert(!project_save(0));
    TSEL->p[P_LD_PIT]=10;lfo_dest();lfo_hold(1);uxl_knob(0,1);assert(uxl.mom);
    assert(project_pattern_queue(0)==0&&LAUNCH_STATE.live_pending&&LAUNCH_STATE.live_full);
    assert(!uxl.mom&&TSEL->p[P_LD_PIT]==10);
    uxl_knob(0,1);assert(!uxl.mom&&TSEL->p[P_LD_PIT]==10);
    boundary();assert(!LAUNCH_STATE.live_pending&&LAUNCH_STATE.live_notice&&TSEL->p[P_LD_PIT]==55);
    uxl_knob(0,1);assert(!uxl.mom&&TSEL->p[P_LD_PIT]==55);
    lfo_hold(0);uxl_mom_poll();assert(TSEL->p[P_LD_PIT]==55);
    seq_stop();
    octave_fixture();
    select_burst_fixture();
    select_owner_fixture();
    profile_fixture();
    capacity_fixture();
    projection_memo_fixture();
    pilot_contract_fixture();
    env_model_fixture();
#if CARAVEL_FX_ARCH_V2 && CARAVEL_STASIS2
    hidden_home_fixture();
#endif
    puts("PASS real shared UI knob, ROW, preset, FULL lifecycle and per-track keyboard octave");
    return 0;
}
