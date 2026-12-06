/* SPDX-License-Identifier: GPL-3.0-only */
/* Native Web firmware: the ENV pilot body (#47). PLAY and BUILD on the real
 * handlers; read-only frame; no project save or publication. */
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
#include "../web/emu/felucca_web.c"
#include <assert.h>
static uint16_t body[171*240], other[171*240]; /* y28..198 */
static const uint8_t ID[4]={P_ATK,P_DEC,P_SUS,P_REL};
static struct { uint8_t trk[sizeof trk]; int16_t g[G_COUNT]; uint32_t flash; uint8_t kb[sizeof kb_chn]; } before, after;
static void take(void *to)
{
    __typeof__(before) *s=to;
    memcpy(s->trk,trk,sizeof trk);memcpy(s->g,song.g,sizeof s->g);
    s->flash=web_flash_writes;memcpy(s->kb,kb_chn,sizeof s->kb);
}
static uint32_t env_page(void){return uxl_shared_page(uxl_shared_by_id(UXL_SHARED_ENV));}
static void context(uint32_t play)
{
    ui.home=ui.menu=ui.confirm=ui.layer=0;ui.msg_t=0;ui.msg[0]=0;
    uxl.play=(uint8_t)play;uxl.inter=uxl.pv=uxl.cap_view=uxl.lvl=0;
    uxl.hot_t=0;ui.hot_t=0;uxl.area=UXL_SHAPE;uxl_group_set(UXL_SHAPE,0);
    ui.page=(uint8_t)env_page();fm1_in.buttons=0;fm1_in.notes=0;
}
static void draw(uint32_t play,int force)
{
    if(force)ui.force=1;
    if(play)uxl_draw_play();else{assert(uxl_ring_page());uxl_ring_build();}
}
static uxl_env_snap_t snap(void){uxl_env_snap_t s;memcpy(&s,&uxl_chorus_frame,sizeof s);return s;}
/* Both modes show the same body, from the actual selected-track values, and
 * rendering writes nothing and starts no note. */
static void compare(void)
{
    context(0);take(&before);draw(0,1);take(&after);
    assert(!memcmp(&before,&after,sizeof before));
    assert(uxl_chorus_frame_on==10u);
    uxl_env_snap_t a=snap();
    memcpy(body,web_screen()+28*240,sizeof body);
    uint32_t ink=0;
    for(uint32_t i=1;i<NELEM(body);i++)ink+=body[i]!=body[0];
    assert(ink>800);
    context(1);assert(uxl_effective_shared_id()==UXL_SHARED_ENV);
    take(&before);draw(1,1);take(&after);
    assert(!memcmp(&before,&after,sizeof before));
    assert(uxl_chorus_frame_on==10u);
    uxl_env_snap_t b=snap();
    assert(!memcmp(&a,&b,sizeof a));
    assert(!memcmp(body,web_screen()+28*240,sizeof body));
    for(uint32_t k=0;k<4u;k++)assert(a.value[k]==TSEL->p[ID[k]]);
    uint32_t q;memcpy(&q,a.quarter,4);
    assert(a.sync==(TSEL->p[P_ESYNC]!=0)&&q==(a.sync?beat_samples():0u));
    assert(a.track==song.sel&&a.cells==(eng_idx(TSEL->engine)==ENGI_DRONE&&drone_cells(TSEL)));
    assert(a.pending==(TSEL->eng_req!=TSEL->engine?TSEL->eng_req:255u));
}
/* every selectable engine, every DRONE topology, a pending switch */
static void engines(void)
{
    uint32_t n=0,cells=0;
    for(uint32_t e=0;e<NENGINES;e++){
        if(!eng_ok(e))continue;
        for(uint32_t topo=0;topo<(e==ENGI_DRONE?6u:1u);topo++){
            project_init_runtime();song.sel=n%NTRK;
            TSEL->engine=TSEL->eng_req=(uint8_t)e;
            if(e==ENGI_DRONE)TSEL->p[P_E3]=(int16_t)topo;
            for(uint32_t sync=0;sync<2u;sync++){TSEL->p[P_ESYNC]=(int16_t)sync;compare();}
            uxl_env_snap_t s=snap();
            assert(s.cells==(e==ENGI_DRONE&&topo>=3u)&&s.pending==255u);
            assert(s.ownenv==(ENGINES[e]->ownenv!=0)&&s.amp==(ENGINES[e]->amp!=0));
            cells+=s.cells;n++;
        }
    }
    assert(n>=11u&&cells==3u);
    project_init_runtime();song.sel=0;TSEL->engine=TSEL->eng_req; /* no audio here to finish a switch */
    context(1);draw(1,1);
    assert(snap().pending==255u);
    memcpy(body,web_screen()+28*240,sizeof body);
    TSEL->eng_req=TSEL->engine==ENGI_SEM?ENGI_PHYS:ENGI_SEM;
    draw(1,0);                                   /* the signature alone repaints */
    assert(snap().pending==TSEL->eng_req);
    assert(str_eq(uxl_env_note((const uxl_env_snap_t *)&uxl_chorus_frame),"ENGINE SWITCH PENDING"));
    assert(memcmp(body,web_screen()+28*240,sizeof body));
    compare();
    TSEL->eng_req=TSEL->engine;
    printf("engine cases %u (DRONE cell topologies %u)\n",n,cells);
}
static void values(void)
{
    static const uint8_t V[]={0,1,20,64,100,126,127};
    uint32_t n=0;
    project_init_runtime();song.sel=2;
    for(uint32_t clock=0;clock<2u;clock++)
    for(uint32_t sync=0;sync<2u;sync++)
        for(uint32_t k=0;k<4u;k++)
            for(uint32_t i=0;i<NELEM(V);i++){
                song.g[G_CLOCK]=(int16_t)clock;midi_beat_samples=20000u;
                for(uint32_t j=0;j<4u;j++)TSEL->p[ID[j]]=64;
                TSEL->p[ID[k]]=V[i];TSEL->p[P_ESYNC]=(int16_t)sync;
                compare();n++;
            }
    song.g[G_CLOCK]=0;midi_beat_samples=0;
    printf("value cases %u\n",n);
}
/* Time widths come from the DSP coefficients: each grows with its own knob;
 * REL starts at the level HOLD is left at. */
static void model(void)
{
    for(uint32_t sync=0;sync<2u;sync++){
        int32_t wa=0,wd=0,wr=0;
        for(uint32_t raw=0;raw<128u;raw++){
            uint32_t q=(uint32_t)FS*60u/90u;
            int32_t a=uxl_env_width(uxl_env_attack_samples(sync?esync_one(q,raw,0):ENV_LIN[raw]));
            int32_t d=uxl_env_width(uxl_env_fall_samples(sync?esync_one(q,raw,1):ENV_EXP[raw]));
            int32_t r=uxl_env_width(uxl_env_fall_samples(sync?esync_one(q,raw,2):ENV_EXP[raw]));
            assert(a>=wa&&d>=wd&&r>=wr&&a>=2&&a<=UXL_ENV_SEG&&d<=UXL_ENV_SEG&&r<=UXL_ENV_SEG);
            wa=a;wd=d;wr=r;
        }
        assert(wa>30&&wd>30&&wr>30);
    }
    for(uint32_t raw=0;raw<128u;raw+=7u){
        uint32_t c=ENV_EXP[raw],T=uxl_env_fall_samples(c)/CTL,env=1u<<24;
        for(uint32_t i=0;i<T;i++)env-=(uint32_t)mulq16((int32_t)env,(int32_t)c);
        int32_t model_y=uxl_env_y(uxl_env_left(c,T)),dsp_y=uxl_env_y(env>>9);
        assert(model_y-dsp_y<=2&&dsp_y-model_y<=2);
    }
}
/* Qualifications no current engine or this test's spring state reaches
 * (own envelope, engine amp curve, live spring): synthetic frames through the
 * same painter. REL starts at the level HOLD is left at. */
static void synthetic(void)
{
    uxl_env_snap_t s;
    memset(&s,0,sizeof s);
    s.pending=255u;memset(s.live,255,sizeof s.live);memset(s.value,64,4);s.hot=255u;
    assert(str_eq(uxl_env_note(&s),"ENV PREVIEW, NOT LIVE"));
    s.sync=1;assert(str_eq(uxl_env_note(&s),"SYNC: NOTE VALUES"));
    s.live[0]=100;assert(str_eq(uxl_env_note(&s),"SPRING: SHAPE = SET VALUES"));
    s.cells=1;assert(str_eq(uxl_env_note(&s),"DRONE CELLS: AMP W/O VEL"));
    s.amp=1;assert(str_eq(uxl_env_note(&s),"ENGINE ALSO SHAPES AMP"));
    s.ownenv=1;assert(str_eq(uxl_env_note(&s),"ENGINE ENV: ADSR NOT AMP"));
    s.pending=ENGI_SEM;assert(str_eq(uxl_env_note(&s),"ENGINE SWITCH PENDING"));
    static const char *const L[4]={"ATK","DEC","SUS","REL"};
    for(uint32_t v=0;v<128u;v+=127u){
        s.sync=0;memset(s.value,(int)v,4);
        cv_begin(240,120,T_BG);cv_oy=-28;
        uxl_env_paint(&s,L,L,ENV_LIN[v],ENV_EXP[v],ENV_EXP[v],v<<17);
        cv_oy=0;
    }
}
/* The panel dispatcher: each knob changes only its own parameter, sets HOT in
 * both modes; MOMENTARY restores. */
static void handlers(void)
{
    static int16_t p[NTRK][P_COUNT],g[G_COUNT];
    for(uint32_t sync=0;sync<2u;sync++)for(uint32_t play=0;play<2u;play++){
        seq_stop();project_init_runtime();memset(&uxl,0,sizeof uxl);
        web_buttons(0);web_keys(0);ml_off();context(0);ui_input();
        pl_committed.profile=PL_FULL;song.sel=1;TSEL->p[P_ESYNC]=(int16_t)sync;
        for(uint32_t k=0;k<4u;k++)TSEL->p[ID[k]]=60;
        context(play);draw(play,1);
        for(uint32_t k=0;k<4u;k++){
            context(play);draw(play,1);
            memcpy(body,web_screen()+28*240,sizeof body);
            memcpy(g,song.g,sizeof g);for(uint32_t t=0;t<NTRK;t++)memcpy(p[t],trk[t].p,sizeof p[t]);
            uint32_t flash=web_flash_writes;
            web_enc(EN_K1+k,sync&&k!=2u?8:1);ui_input();
            assert(TSEL->p[ID[k]]>60);
            p[1][ID[k]]=TSEL->p[ID[k]];
            assert(!memcmp(g,song.g,sizeof g));
            for(uint32_t t=0;t<NTRK;t++){assert(!memcmp(p[t],trk[t].p,sizeof p[t]));assert(!trk[t].nheld);}
            assert(web_flash_writes==flash);
            assert(play?(uxl.hot_t&&uxl.hot_k==k):(ui.hot_t&&ui.hot_col==k));
            draw(play,0);                        /* signature, not ui.force */
            assert(uxl_chorus_frame_on==10u&&snap().hot==k&&snap().value[k]==TSEL->p[ID[k]]);
            assert(memcmp(body,web_screen()+28*240,sizeof body));
            TSEL->p[ID[k]]=60;
        }
    }
    /* PLAY, LFO held: momentary on each knob, restored on release */
    for(uint32_t k=0;k<4u;k++){
        context(1);draw(1,1);
        fm1_in.buttons=1u<<panel.btn[B_LFO];draw(1,1);
        memcpy(other,web_screen()+28*240,sizeof other);
        uxl_knob(k,1);
        assert(uxl.mom&&TSEL->p[ID[k]]!=60);
        draw(1,1);assert(uxl_chorus_frame_on==10u&&snap().value[k]==TSEL->p[ID[k]]);
        fm1_in.buttons=0;uxl_mom_poll();assert(TSEL->p[ID[k]]==60&&!uxl.mom);
    }
}
/* Overlays keep the middle; a message is shown; INTERACT marks stay BUILD only;
 * a tempo change repaints with SYNC on. */
static void overlays(void)
{
    seq_stop();project_init_runtime();memset(&uxl,0,sizeof uxl);context(1);
    uxl.pv=1;assert(uxl_compact_play_body()!=10u);uxl.pv=0;
    uxl.lvl=1;assert(uxl_compact_play_body()!=10u);uxl.lvl=0;
    uxl.cap_view=1;assert(uxl_compact_play_body()!=10u);uxl.cap_view=0;
    assert(uxl_compact_play_body()==10u);
    uxl_group_set(UXL_SHAPE,1);assert(uxl_compact_play_body()!=10u);
    context(0);
    ui.menu=1;assert(!uxl_ring_page());ui.menu=0;
    ui.confirm=1;assert(!uxl_ring_page());ui.confirm=0;
    ui.layer=LAYER_SCL;assert(!uxl_ring_page());ui.layer=0;
    assert(uxl_compact_page(&PAGES[env_page()])==10u);
    for(uint32_t i=0;i<NPAGES;i++)if(i!=env_page())assert(uxl_compact_page(&PAGES[i])!=10u);
    for(uint32_t play=0;play<2u;play++){
        context(play);draw(play,1);
        memcpy(body,web_screen()+28*240,sizeof body);
        static uint16_t full[240*240];memcpy(full,web_screen(),sizeof full);
        str_cpy(ui.msg,"TEST MESSAGE",sizeof ui.msg);ui.msg_t=50;draw(play,0);
        assert(memcmp(full+UXL_CHO_MESSAGE_Y*240,web_screen()+UXL_CHO_MESSAGE_Y*240,14*240*2));
        assert(!memcmp(body,web_screen()+28*240,sizeof body));
        ui.msg_t=0;
    }
    context(0);TSEL->p[P_ESYNC]=1;song.g[G_CLOCK]=0;song.g[G_BPM]=90;draw(0,1);
    memcpy(body,web_screen()+28*240,sizeof body);
    song.g[G_BPM]=200;draw(0,0);
    assert(memcmp(body,web_screen()+28*240,sizeof body));
    uxl.inter=1;draw(0,1);assert(snap().interact);
    context(1);uxl.inter=1;draw(1,1);assert(!snap().interact);
    {uxl_slot_t v[4];uxl_slot_views(UXL_SHAPE,0,v);for(uint32_t k=0;k<4u;k++)assert(((snap().marked>>k)&1u)==v[k].morph);}
    uxl.inter=0;
}
int main(void)
{
    web_nor_erase();web_boot();
    for(uint32_t j=0;j<1200;j++)web_render(44);
    seq_stop();hp_el1.on=0;memset(&uxl,0,sizeof uxl);pl_committed.profile=PL_FULL;
    model();puts("PASS ENV time widths and fall curve against the DSP recurrence");
    engines();puts("PASS ENV engine, DRONE topology and pending-switch frames");
    synthetic();puts("PASS ENV synthetic qualification frames");
    values();puts("PASS ENV PLAY/BUILD identical body, actual values, read-only");
    handlers();puts("PASS ENV real knobs, HOT, momentary");
    overlays();puts("PASS ENV overlays, message, tempo repaint");
    return 0;
}
