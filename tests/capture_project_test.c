/* SPDX-License-Identifier: GPL-3.0-only */
/* Copyright (C) 2026 bonszaimusic */
/* CAPTURE loops kept with a project, on the real Web firmware and its flash image: SAVE and LOAD give the same loops (events,
 * length, part, start, rotation, QUANT, pause), they come back on the bar grid, survive a restart with the autosave, a save while
 * the transport runs, and a rename. A project without loops leaves the playing ones alone; loops that do not fit never stop a
 * save. */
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
#define WEB_FLASH_TEST 1
#include "../web/emu/felucca_web.c"
#include <assert.h>
#include <stdio.h>
/* the editor's SysEx handler on the same firmware (as format2_editor_test does): what it needs from the USB side */
#define __attribute__(x)
#define SXQ 1024u
static uint32_t so_w, so_r;
static void fl_inval(uint32_t off, uint32_t n) { (void)off; (void)n; }
static void audio_silence(void) {}
static int fl_erase4k(uint32_t off, uint32_t *took) { *took = 0; return st_erase(off); }
static int fl_write(uint32_t off, const void *p, uint32_t n) { return st_prog(off, p, n); }
static uint8_t reply[2048];
static uint32_t reply_n;
static void ota_wire_send(const void *p, uint32_t n) { memcpy(reply, p, n); reply_n = n; }
static int ota_frame_get(const uint8_t **p, uint32_t *n) { (void)p; (void)n; return 0; }
static void ota_frame_done(void) {}
#include "../firmware/src/editor.c"
#undef __attribute__

static void steps(unsigned ms) { while (ms--) web_ms(); }
static void press(unsigned b) { web_buttons(1u << b); steps(60); web_buttons(0); steps(300); }
static void key(unsigned k) { web_keys(1u << k); steps(260); web_keys(0); steps(240); }
typedef struct { uint8_t ln, st, wait, wl, fr, rot, q; uint16_t bf; uint32_t len; cap_ev_t ev[CAP_N]; } snap_t;
static snap_t snap(unsigned i)
{
    snap_t s;
    memset(&s, 0, sizeof s);
    s.ln = cap_ln[i]; s.st = cap_st[i]; s.wait = cap_wait[i]; s.wl = cap_wl[i]; s.fr = cap_fr[i]; s.rot = cap_rot[i];
    s.q = cap_qwant[i]; s.bf = cap_bf[i]; s.len = cap_len[i];
    memcpy(s.ev, cap_loop[i], cap_ln[i] * sizeof s.ev[0]);
    return s;
}
static int same_loop(const snap_t *a, const snap_t *b)
{
    return a->ln == b->ln && a->wl == b->wl && a->fr == b->fr && a->rot == b->rot && a->q == b->q && a->bf == b->bf &&
           a->len == b->len && !memcmp(a->ev, b->ev, a->ln * sizeof a->ev[0]);
}
static void wipe(void) { for (unsigned i = 0; i < NTRK; i++) (void)cap_post(CAP_OP_WIPE, i, 0u); steps(100); }
static void stop(void) { if (song.playing) press(B_PLAY); steps(200); assert(!song.playing); }
static void start(void) { if (!song.playing) press(B_PLAY); steps(200); assert(song.playing); }
/* the head against the bar clock: a loaded loop's bar 1 sits on whole loops counted from PLAY */
static void on_grid(unsigned i)
{
    cap_view_t v;
    cap_view(i, &v);
    assert(v.st == 1u && !v.rot);
    const uint32_t len_u = CAP_U(cap_len[i]), off = cap_grid_off(cap_bf[i], len_u);
    const uint32_t g = (cap_head(&v, perf_bars_q16) + off) & (len_u - 1u);
    const uint32_t clock = CAP_U(perf_bars_q16 - cap_zero) & (len_u - 1u);
    assert(((g - clock + len_u) & (len_u - 1u)) <= 1u || ((clock - g + len_u) & (len_u - 1u)) <= 1u);
}
static void take(unsigned track, unsigned bars_index)
{
    song.sel = (uint8_t)track;
    cap_li[track] = (uint8_t)bars_index;
    start();
    key(7); key(9); key(11); key(12);
    press(B_REC);
    assert(cap_ln[track]);
}
static void fill(unsigned i)                    /* a loop with every event slot used */
{
    cap_clear(i);
    cap_len[i] = 4u << 16;
    for (unsigned k = 0; k < CAP_N; k++)
        cap_loop[i][k] = (cap_ev_t){k * 128u, 40u + (k / 2u) % 40u, k & 1u ? 0u : 90u};
    cap_ln[i] = CAP_N; cap_st[i] = 1; cap_o[i] = perf_bars_q16; cap_tt[i] = perf_bars_q16 + i + 1u; cap_last[i] = -1;
}
/* ---- the USB backup protocol, as the tools speak it (the payload of ed_backup_handle's reply) ---- */
static const uint8_t *rep;
static uint32_t rep_n;
static void ask(uint32_t cmd, const uint8_t *a, uint32_t n)
{
    ed_begin(cmd);
    assert(ed_backup_handle(cmd, a, n));
    rep = ed_out + 5;
    rep_n = ed_n - 5u;
}
static void put32(uint8_t *p, uint32_t v) { for (unsigned i = 0; i < 5u; i++) p[i] = (v >> (7u * i)) & 127u; }
typedef struct { uint32_t len, crc; uint8_t b[7200]; } obj_t;
static obj_t get_object(unsigned id, uint32_t len, uint32_t crc)
{
    static obj_t o;
    o.len = len;
    o.crc = crc;
    for (uint32_t off = 0; off < len; off += 256u) {
        const uint32_t n = len - off < 256u ? len - off : 256u;
        uint8_t a[8] = {(uint8_t)id};
        put32(a + 1, off);
        a[6] = n & 127u;
        a[7] = (uint8_t)(n >> 7);
        ask(ED_BACKUP_GET, a, 8);
        assert(rep[0] == id && !rep[1]);
        for (uint32_t i = 9, got = 0; got < n;) {
            const uint32_t mask = rep[i++];
            for (unsigned k = 0; k < 7u && got < n; k++, got++)
                o.b[off + got] = (uint8_t)(rep[i++] | ((mask >> k) & 1u) << 7);
        }
    }
    assert(st_crc32(o.b, len) == crc);
    return o;
}
static unsigned put_object(unsigned id, const obj_t *o)
{
    uint8_t a[12 + 300] = {0, (uint8_t)id};
    put32(a + 2, o->len);
    put32(a + 7, o->len ? o->crc : 0u);
    ask(ED_BACKUP_PUT, a, 12);
    if (rep[2]) return rep[2];
    for (uint32_t off = 0; off < o->len; off += 256u) {
        uint32_t n = o->len - off < 256u ? o->len - off : 256u, at = 7;
        a[0] = 1;
        put32(a + 2, off);
        for (uint32_t g = 0; g < n; g += 7u) {
            const uint32_t k = n - g < 7u ? n - g : 7u, m = at++;
            a[m] = 0;
            for (uint32_t i = 0; i < k; i++) {
                a[m] |= (uint8_t)((o->b[off + g + i] >> 7) << i);
                a[at++] = o->b[off + g + i] & 127u;
            }
        }
        ask(ED_BACKUP_PUT, a, at);
        assert(!rep[2]);
    }
    a[0] = 2;
    ask(ED_BACKUP_PUT, a, 2);
    return rep[2];
}
static uint32_t r32(const uint8_t *p) { uint32_t v = 0; for (unsigned i = 0; i < 5u; i++) v |= (uint32_t)p[i] << (7u * i); return v; }
static void usb_backup(void)
{
    static const unsigned IDS[5] = {16, 18, 19, 20, 21};
    static obj_t project, saved, work;
    uint32_t len[5], crc[5], plen, pcrc;
    const uint8_t one = 1;
    snap_t b0, b1, w2, now;

    wipe();
    take(0, 1);
    take(1, 1);
    stop();
    assert(hp_project_save(1, 0) == 0);
    b0 = snap(0); b1 = snap(1);
    take(2, 2);                                              /* the playing loops differ from the saved ones */
    stop();
    w2 = snap(2);

    ask(ED_BACKUP_LIST, 0, 0);                              /* the catalog the older tools know is unchanged */
    assert(rep[0] == 2u && !rep[1] && rep[2] == 8u && rep_n == 3u + 8u * 11u);
    plen = r32(rep + 3 + 3 * 11 + 1); pcrc = r32(rep + 3 + 3 * 11 + 6);
    ask(ED_BACKUP_LIST, &one, 1);
    assert(rep[0] == 2u && !rep[1] && rep[2] == 5u && rep_n == 3u + 5u * 11u);
    for (unsigned i = 0; i < 5u; i++) {
        assert(rep[3 + i * 11] == IDS[i]);
        len[i] = r32(rep + 4 + i * 11);
        crc[i] = r32(rep + 9 + i * 11);
    }
    assert(len[0] && len[2] && crc[0] != crc[2]);
    work = get_object(16, len[0], crc[0]);
    project = get_object(3, plen, pcrc);
    saved = get_object(19, len[2], crc[2]);

    wipe();
    assert(!hp_forget(1) && !hp_slot(1));
    assert(put_object(19, &saved) == 2u);                    /* no project there yet: nothing written */
    assert(put_object(3, &project) == 0u);
    assert(hp_project_load(1) == 1 && !cap_ln[0]);           /* the project alone comes without loops */
    assert(put_object(19, &saved) == 0u);
    assert(hp_project_load(1) == 1);
    now = snap(0); assert(same_loop(&b0, &now));
    now = snap(1); assert(same_loop(&b1, &now));
    assert(put_object(16, &work) == 0u);
    now = snap(2); assert(same_loop(&w2, &now));
    saved.b[20] ^= 1u;                                       /* damaged on the way (the tool's CRC matches it): refused */
    saved.crc = st_crc32(saved.b, saved.len);
    assert(put_object(19, &saved) == 2u);
    printf("USB backup: %u B working loops, %u B in project B\n", (unsigned)len[0], (unsigned)len[2]);
}

int main(void)
{
    snap_t a0, a1, now;
    web_nor_erase();
    web_boot();
    web_test_build();
    steps(2800);
    web_master(700);
    uxl.play = 1;
    steps(600);

    /* two loops with settings, saved stopped */
    take(0, 1);
    take(1, 2);
    (void)cap_post(CAP_OP_PLAY, 1, 3u); steps(50);
    (void)cap_post(CAP_OP_FROM, 1, 4u); steps(50);
    (void)cap_post(CAP_OP_ROTATE, 1, 5u); steps(50);
    (void)cap_post(CAP_OP_QUANT, 1, 2u); steps(2600);
    stop();
    a0 = snap(0); a1 = snap(1);
    assert(a1.wl == 3u && a1.fr == 4u && a1.rot == 5u && a1.q == 2u);
    assert(hp_project_save(0, 0) == 0);
    printf("two loops: %u B behind the project data\n", (unsigned)hp_lp_n);

    wipe();
    assert(!cap_ln[0] && !cap_ln[1]);
    assert(hp_project_load(0) == 1);
    steps(200);
    now = snap(0); assert(same_loop(&a0, &now) && now.st == 2u && now.wait);
    now = snap(1); assert(same_loop(&a1, &now) && now.st == 2u && now.wait);
    assert(!cap_ln[2] && !cap_ln[3]);
    start();                                                /* waiting loops start with the transport, on the grid */
    assert(cap_st[0] == 1u && cap_st[1] == 1u);
    on_grid(0);
    steps(1700);
    on_grid(0);
    stop();

    /* a rename keeps them */
    assert(hp_project_rename(0, "LOOPED") == 0);
    wipe();
    assert(hp_project_load(0) == 1);
    now = snap(0); assert(same_loop(&a0, &now));
    now = snap(1); assert(same_loop(&a1, &now));

    /* paused by hand stays paused */
    start();
    (void)cap_post(CAP_OP_TOGGLE, 0, 0u); steps(100);
    stop();
    assert(hp_project_save(1, 0) == 0);
    wipe();
    assert(hp_project_load(1) == 1);
    assert(cap_st[0] == 2u && !cap_wait[0] && cap_wait[1]);
    start();
    assert(cap_st[0] == 2u && cap_st[1] == 1u);
    (void)cap_post(CAP_OP_TOGGLE, 0, 0u); steps(100);
    on_grid(0);

    /* saved while the transport runs: held in RAM, the loops of that moment are written at STOP */
    a0 = snap(0);
    assert(hp_project_save(2, 0) == 0 && (hp_pending_mask & 4u));
    (void)cap_post(CAP_OP_WIPE, 0, 0u); steps(100);
    assert(hp_project_load(2) == 1);                        /* from RAM */
    now = snap(0); assert(same_loop(&a0, &now));
    wipe();
    stop();
    steps(2000);
    assert(!hp_pending_mask);
    assert(hp_project_load(2) == 1);                        /* from flash */
    now = snap(0); assert(same_loop(&a0, &now));

    /* a project without loops leaves the playing ones alone */
    wipe();
    assert(hp_project_save(3, 0) == 0 && !hp_lp_n);
    take(2, 1);
    stop();
    a0 = snap(2);
    assert(hp_project_load(3) == 1);
    now = snap(2); assert(same_loop(&a0, &now));

    /* the autosave brings them back after a restart */
    take(0, 1);
    stop();
    a0 = snap(0); a1 = snap(2);
    steps(25000);
    for (unsigned i = 0; i < NTRK; i++) cap_clear(i);       /* the RAM of a restart is empty */
    web_booted = 0;
    web_boot();
    steps(500);
    now = snap(0); assert(same_loop(&a0, &now));
    now = snap(2); assert(same_loop(&a1, &now));

    /* four full loops: the save goes through, the selected track's loop is in it, the rest as far as there is room */
    uxl.play = 1;
    stop();
    for (unsigned i = 0; i < NTRK; i++) fill(i);
    steps(100);
    stop();
    song.sel = 3;
    a1 = snap(3);
    assert(hp_project_save(0, 0) == 0);
    printf("four full loops: %u B kept, %u loop(s) left out, message \"%s\"\n", (unsigned)hp_lp_n, (unsigned)hp_lp_skipped, ui.msg);
    wipe();
    assert(hp_project_load(0) == 1);
    now = snap(3); assert(same_loop(&a1, &now));
    {
        unsigned got = 0;
        for (unsigned i = 0; i < NTRK; i++) got += cap_ln[i] != 0u;
        assert(got + hp_lp_skipped == NTRK);
    }
    usb_backup();
    puts("capture_project: OK");
    return 0;
}
