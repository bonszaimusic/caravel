/* SPDX-License-Identifier: GPL-3.0-only */
/* Native Web firmware: compare the actual PLAY/BUILD LCD body across both
 * canvas split boundaries. No project save or publication. */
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
static uint16_t body[171*240]; /* y28..198 inclusive */
/* The actual renderer frame and the shared contract must describe the same
 * physical global slots in both modes, including the two empty slots. */
static void chorus_slots(void)
{
    uxl_slot_t v[4];
    uxl_slot_views(UXL_SPACE,uxl_shared_group_for_id(UXL_SPACE,UXL_SHARED_CHORUS),v);
    assert(v[0].desc==&GP[G_CRATE]&&v[1].desc==&GP[G_CDEPTH]);
    assert(v[0].ref.kind==HP_GLOBAL&&v[1].ref.kind==HP_GLOBAL);
    assert(v[0].ref.id==G_CRATE&&v[1].ref.id==G_CDEPTH);
    assert(v[0].cue==UXL_CUE_UNIPOLAR&&v[1].cue==UXL_CUE_UNIPOLAR);
    assert(v[2].cue==UXL_CUE_EMPTY&&!v[2].desc&&v[3].cue==UXL_CUE_EMPTY&&!v[3].desc);
    assert(str_eq(v[0].label,"RATE")&&str_eq(v[1].label,"DEPTH"));
    assert(uxl_chorus_frame.rate==v[0].value&&uxl_chorus_frame.depth==v[1].value);
    assert(v[0].live==255u&&v[1].live==255u);
}
static void compare(uint32_t rate,uint32_t depth,uint32_t send,uint32_t gate)
{
    const uxl_shared_t *d=uxl_shared_by_id(UXL_SHARED_CHORUS);
    assert(d&&uxl_shared_available(d));
    uint32_t i=uxl_shared_page(d);
    ui.home=ui.menu=ui.confirm=ui.layer=0;
    uxl.play=uxl.inter=uxl.hot_t=uxl.pv=uxl.cap_view=uxl.lvl=0;
    ui.hot_t=0;fm1_in.buttons=0;fm1_in.notes=0;
    ui.page=(uint8_t)i; song.sel=0;
    song.g[G_CRATE]=(int16_t)rate; song.g[G_CDEPTH]=(int16_t)depth;
    TSEL->p[P_CHOR]=(int16_t)send; pf.mute=gate?1u:0u;pf.mg[0]=gate?0:4096;
    assert(uxl_ring_page());
    ui.force=1;uxl_ring_build();
    chorus_slots();
    memcpy(body,web_screen()+28*240,sizeof body);
    /* Require a nonempty graph, not two equally blank images. */
    uint32_t ink=0;
    for(i=1;i<NELEM(body);i++)ink+=body[i]!=body[0];
    assert(ink>500);
    uxl.play=1;uxl.area=UXL_SPACE;
    uxl_group_set(UXL_SPACE,uxl_legacy_area_ng(UXL_SPACE));
    assert(uxl_chorus_play_body());
#if CARAVEL_FX_ARCH_V2
    {
        uxl_chorus_view_t v=uxl_chorus_state(1);
        assert(v.arch_v2&&v.rev_type==fx_mode_of(song.g[G_RTYPE]));
        assert(v.hall==fx_arch_get(FXA_REV_RETURN,song.sel));
        if(v.rev_type==FX_SHIMMER) {
            assert(v.aux==fx_arch_get(FXA_SEND,song.sel));
            assert(v.shm_bus==fx_arch_get(FXA_BUS,song.sel));
            assert(v.feed==fx_arch_get(FXA_FEED,song.sel));
            assert(!v.stasis);
        }
    }
#endif
    /* The same control names in PLAY and BUILD. */
    {
        uxl_tg_t tg[4];
        assert(uxl_group(UXL_SPACE,uxl_group_now(),tg)==2u);
        assert(tg[0].lab&&str_eq(tg[0].lab,"RATE")&&tg[1].lab&&str_eq(tg[1].lab,"DEPTH"));
    }
    ui.force=1;uxl_draw_play();
    chorus_slots();
    assert(!memcmp(body,web_screen()+28*240,sizeof body));
    assert(song.g[G_CRATE]==rate&&song.g[G_CDEPTH]==depth&&TSEL->p[P_CHOR]==send);
    /* The real control and momentary path must remain active. */
    fm1_in.buttons=1u<<panel.btn[B_LFO];
    ui.force=1;uxl_draw_play();
    assert(!memcmp(body,web_screen()+28*240,sizeof body));
    uxl_knob(0,rate==127?-1:1);
    assert(uxl.mom&&song.g[G_CRATE]!=rate&&uxl_chorus_play_body());
    ui.force=1;uxl_draw_play();
    assert(uxl_chorus_frame_on&&uxl_chorus_frame.hot==0u);
    chorus_slots();
    fm1_in.buttons=0;uxl_mom_poll();assert(song.g[G_CRATE]==rate&&!uxl.mom);
    fm1_in.buttons=1u<<panel.btn[B_LFO];
    uxl_knob(1,depth==127?-1:1);
    assert(uxl.mom&&song.g[G_CDEPTH]!=depth&&song.g[G_CRATE]==rate);
    ui.force=1;uxl_draw_play();
    assert(uxl_chorus_frame_on&&uxl_chorus_frame.hot==1u);
    chorus_slots();
    fm1_in.buttons=0;uxl_mom_poll();
    assert(song.g[G_CDEPTH]==depth&&!uxl.mom);
}
/* The track name of the CHORUS header carries the states: struck through = silent, filled box = this track records. Shape, not
 * colour alone (MONO), and a change repaints without ui.force. Another track recording is not this page's business. */
static uint16_t head[28*26];
static void head_take(uint16_t *to){for(uint32_t y=0;y<28;y++)memcpy(to+y*26,web_screen()+y*240+56,26*sizeof*to);}
static int struck(void){const uint16_t*s=web_screen();uint16_t c=s[12*240+59];for(uint32_t x=59;x<=79;x++)if(s[12*240+x]!=c)return 0;return c!=s[1*240+57];}
static int boxed(void){const uint16_t*s=web_screen();return s[7*240+58]!=s[1*240+57]&&s[19*240+79]!=s[1*240+57];}
static void track_name(void)
{
    uint16_t now[28*26];
    trk[0].p[P_MUTE]=0;perf_held=perf_latched=perf_kill=0;song.rec=0;song.sel=0;
    ui.force=1;uxl_draw_play();assert(uxl_chorus_frame_on&&!struck()&&!boxed());head_take(head);
    trk[0].p[P_MUTE]=1;uxl_draw_play();assert(struck()&&!boxed());
    trk[0].p[P_MUTE]=0;uxl_draw_play();head_take(now);assert(!memcmp(head,now,sizeof now));
    perf_latched=PF_BIT(PF_M1);uxl_draw_play();assert(struck()&&!boxed());
    perf_latched=0;song.rec=1u;uxl_draw_play();assert(boxed()&&!struck());
    trk[0].p[P_MUTE]=1;uxl_draw_play();
    {const uint16_t*s=web_screen();assert(boxed()&&s[12*240+62]!=s[7*240+58]&&s[12*240+76]!=s[7*240+58]);}   /* struck inside the box */
    trk[0].p[P_MUTE]=0;song.rec=1u<<1;uxl_draw_play();head_take(now);assert(!memcmp(head,now,sizeof now));
    song.rec=0;uxl_draw_play();
}
#if CARAVEL_FX_ARCH_V2
static void shm_k3(void)
{   /* the SENDS page's K3 is WET in every reverb type (docs/WET_DRY_2026-12-06.md): SHIMMER's own send, DLY and STASIS are not reached from it and a turn does not touch them */
    uint32_t page=NPAGES;
    for(uint32_t i=0;i<NPAGES;i++)if(PAGES[i].graph==GR_FX){page=i;break;}
    assert(page<NPAGES);
    ui.home=ui.layer=ui.menu=ui.confirm=0;ui.page=page;
    uxl.play=0;fm1_in.buttons=0;song.g[G_RTYPE]=FX_SHIMMER;
    int32_t baseline[NTRK];
    for(uint32_t t=0;t<NTRK;t++){
        song.sel=t;trk[t].p[P_DLY]=17;trk[t].p[P_SSEND]=29;trk[t].p[P_FXM]=0;
        fx_arch_set(FXA_SEND,t,40);edit_param(2,1);baseline[t]=trk[t].p[P_WET];
        assert(trk[t].p[P_FXM]==1&&baseline[t]>0&&fx_arch_get(FXA_SEND,t)==40&&trk[t].p[P_DLY]==17&&trk[t].p[P_SSEND]==29);
        int16_t *vp=0;assert(page_desc(&PAGES[page],2,&vp)==&TP[P_WET]&&vp==&trk[t].p[P_WET]);
    }
    fm1_in.buttons=1u<<panel.btn[B_LFO];
    for(uint32_t t=0;t<NTRK;t++){song.sel=t;assert(mom_turn(2,-1));assert(trk[t].p[P_WET]<baseline[t]);}
    fm1_in.buttons=0;mom_restore();
    for(uint32_t t=0;t<NTRK;t++)assert(trk[t].p[P_WET]==baseline[t]);
    uxl.play=1;uxl.area=UXL_SPACE;uxl_group_set(UXL_SPACE,0);
    for(uint32_t t=0;t<NTRK;t++){
        song.sel=t;uxl_tg_t tg[4];uxl_group(UXL_SPACE,0,tg);
        assert(tg[2].id==P_WET&&tg[3].id==P_WMIX);
        fm1_in.buttons=1u<<panel.btn[B_LFO];uxl_knob(2,-1);
        assert(trk[t].p[P_WET]<baseline[t]);
    }
    fm1_in.buttons=0;uxl_mom_poll();
    for(uint32_t t=0;t<NTRK;t++)assert(trk[t].p[P_WET]==baseline[t]&&fx_arch_get(FXA_SEND,t)==40&&trk[t].p[P_DLY]==17&&trk[t].p[P_SSEND]==29);
    for(uint32_t t=0;t<NTRK;t++)trk[t].p[P_FXM]=trk[t].p[P_WET]=trk[t].p[P_WMIX]=0;   /* back to PARALLEL for the tests after this one */
    uxl.play=0;song.sel=0;
}
#endif
#if CARAVEL_FX_ARCH_V2
static void sends_body(void)
{
    uint32_t page=NPAGES;
    for(uint32_t i=0;i<NPAGES;i++)if(PAGES[i].graph==GR_FX){page=i;break;}
    assert(page<NPAGES);
    ui.home=ui.layer=ui.menu=ui.confirm=0;ui.page=page;song.sel=0;
    uxl.pv=uxl.lvl=uxl.cap_view=uxl.inter=0;ui.hot_t=uxl.hot_t=0;
    hp_el1.on=0;fm1_in.buttons=0;fm1_in.notes=0;
    for(uint32_t mode=2;mode<=4;mode++){
        song.g[G_RTYPE]=mode;
        TSEL->p[P_DIST]=23;TSEL->p[P_CHOR]=41;TSEL->p[P_DLY]=73;
        TSEL->p[P_SSEND]=96;TSEL->p[P_REV]=51;fx_arch_set(FXA_SEND,0,85);
        uxl.play=0;ui.force=1;uxl_ring_build();
        assert(uxl_chorus_frame_on==2u&&uxl_sends_frame.dist==23);
        assert(uxl_chorus_frame.aux==(mode==2?73:mode==3?96:85));
        assert((uxl_sends_frame.eligible&12u)==12u);                   /* WET and MIX can be recorded in every reverb type */
        assert(!stviz_enabled());
        memcpy(body,web_screen()+28*240,sizeof body);
        uxl.play=1;uxl.area=UXL_SPACE;uxl_group_set(UXL_SPACE,0);
        ui.force=1;uxl_draw_play();
        assert(uxl_chorus_frame_on==2u&&!stviz_enabled());
        assert(!memcmp(body,web_screen()+28*240,sizeof body));
        fm1_in.buttons=1u<<panel.btn[B_LFO];ui.force=1;uxl_draw_play();
        assert(!memcmp(body,web_screen()+28*240,sizeof body));
        fm1_in.buttons=0;uxl_mom_poll();
        TSEL->p[P_DIST]=24;uxl_draw_play();
        assert(uxl_sends_frame.dist==24&&memcmp(body,web_screen()+28*240,sizeof body));
        uxl.play=0;
    }
}
/* UI-17 U3: in SENDS' tall map the lane's height is the configured send, 1..17 px;
 * zero and a closed gate stay a one-pixel dotted line. Pixels of the LCD. */
static uint32_t lane_height(int lane_y)
{
    uint16_t bg=web_screen()[lane_y*240+0];
    uint32_t n=0;
    for(int y=lane_y-8;y<=lane_y+8;y++){
        uint32_t ink=0;
        for(int x=55;x<65;x++)ink+=web_screen()[y*240+x]!=bg;
        n+=ink==10u;
    }
    return n;
}
static void sends_amount(void)
{
    static const int LANE[3]={65,83,101};               /* CHO, DLY, REV */
    static const uint8_t V[5]={1,32,64,96,127};
    song.g[G_RTYPE]=FX_DELAY;song.sel=0;pf.mute=0;pf.mg[0]=4096;
    ui.home=ui.layer=ui.menu=ui.confirm=0;ui.msg_t=0;
    uxl.pv=uxl.lvl=uxl.cap_view=uxl.inter=0;uxl.hot_t=0;fm1_in.buttons=0;
    uxl.play=1;uxl.area=UXL_SPACE;uxl_group_set(UXL_SPACE,0);
    for(uint32_t lane=0;lane<3u;lane++)for(uint32_t i=0;i<5u;i++){
        TSEL->p[P_CHOR]=TSEL->p[P_DLY]=TSEL->p[P_REV]=0;
        TSEL->p[lane==0u?P_CHOR:lane==1u?P_DLY:P_REV]=V[i];
        ui.force=1;uxl_draw_play();assert(uxl_chorus_frame_on==2u);
        uint32_t want=1u+(V[i]*16u+63u)/127u;
        assert(lane_height(LANE[lane])==want);
        for(uint32_t other=0;other<3u;other++)if(other!=lane)assert(lane_height(LANE[other])==0u);
    }
    TSEL->p[P_CHOR]=127;pf.mute=1u;pf.mg[0]=0;ui.force=1;uxl_draw_play();
    assert(lane_height(LANE[0])==0u);
    pf.mute=0;pf.mg[0]=4096;
    /* SHIMMER FEED closes both effective input paths in the DSP, but
     * must not erase the selected track's configured K3 amount or bank. */
    const int32_t old_send=fx_arch_get(FXA_SEND,0),old_bus=fx_arch_get(FXA_BUS,0),
                  old_feed=fx_arch_get(FXA_FEED,0);
    song.g[G_RTYPE]=FX_SHIMMER;
    fx_arch_set(FXA_SEND,0,127);
    for(uint32_t bus=0;bus<2u;bus++){
        const uint32_t lane=bus?90u:77u;
        fx_arch_set(FXA_BUS,0,bus);
        for(uint32_t feed=0;feed<2u;feed++){
            fx_arch_set(FXA_FEED,0,feed?127:0);
            ui.force=1;uxl_draw_play();
            assert(uxl_chorus_frame_on==2u&&uxl_chorus_frame.aux==127u);
            assert(uxl_chorus_frame.shm_bus==bus&&uxl_chorus_frame.feed==(feed?127u:0u));
            /* The second local segment starts at x57 on either bank.
             * Effective send is solid at max, dotted/dim when FEED=0. */
            const uint16_t *screen=web_screen();
            assert(screen[lane*240+57u]==__builtin_bswap16(feed?T_ACCENT:T_DIM));
            assert((screen[lane*240+59u]==__builtin_bswap16(T_ACCENT))==!!feed);
        }
    }
    fx_arch_set(FXA_SEND,0,old_send);fx_arch_set(FXA_BUS,0,old_bus);
    fx_arch_set(FXA_FEED,0,old_feed);
    song.g[G_RTYPE]=FX_DELAY;uxl.play=0;
}
static void delay_body(void)
{
    const uxl_shared_t *d=uxl_shared_by_id(UXL_SHARED_DELAY);
    assert(d);
    song.g[G_RTYPE]=FX_DELAY;
    uint32_t page=uxl_shared_page(d);
    assert(page<NPAGES&&uxl_shared_available(d));
    ui.home=ui.layer=ui.menu=ui.confirm=0;ui.page=page;song.sel=0;
    uxl.pv=uxl.lvl=uxl.cap_view=uxl.inter=0;ui.hot_t=uxl.hot_t=0;
    fm1_in.buttons=0;fm1_in.notes=0;hp_el1.on=0;
    uint32_t previous_peak=138u;
    for(uint32_t ti=0;ti<NELEM(DTIME_ORDER);ti++){
        song.g[G_DTIME]=DTIME_ORDER[ti];song.g[G_DFDBK]=ti?120:0;
        song.g[G_DCOLOR]=64;song.g[G_DMIX]=127;
        uxl.play=0;ui.force=1;uxl_ring_build();
        assert(uxl_chorus_frame_on==3u&&uxl_delay_frame.raw[0]==DTIME_ORDER[ti]);
        /* Actual LCD: the first full-height echo reaches y161. The
         * subsequent feedback peaks cannot reach that row. Longest
         * division first (4BAR), shortest last (1/32), no inverted cue. */
        uint32_t peak_x=0,peaks=0;
        uint16_t bg=web_screen()[161*240+112];
        for(uint32_t x=119u;x<=137u;x++)
            if(web_screen()[161*240+x]!=bg){peak_x=x;peaks++;}
        assert(peaks==1u&&peak_x<previous_peak);
        if(ti==0u)assert(peak_x==137u);
        if(ti==NELEM(DTIME_ORDER)-1u)assert(peak_x==119u);
        previous_peak=peak_x;
        /* Preserve the original alternating dry/wet parity cases. */
        if(ti&1u){
            song.g[G_DMIX]=0;
            ui.force=1;uxl_ring_build();
            bg=web_screen()[161*240+112];
            for(uint32_t x=119u;x<=137u;x++)assert(web_screen()[161*240+x]==bg);
        }
        memcpy(body,web_screen()+28*240,sizeof body);
        uxl.play=1;uxl.area=UXL_SPACE;
        uxl_group_set(UXL_SPACE,uxl_shared_group_for_id(UXL_SPACE,UXL_SHARED_DELAY));
        ui.force=1;uxl_draw_play();
        assert(uxl_chorus_frame_on==3u&&!memcmp(body,web_screen()+28*240,sizeof body));
        fm1_in.buttons=1u<<panel.btn[B_LFO];uxl_knob(0,ti==0u?1:-1);
        assert(uxl.mom&&song.g[G_DTIME]!=DTIME_ORDER[ti]);
        fm1_in.buttons=0;uxl_mom_poll();
        assert(song.g[G_DTIME]==DTIME_ORDER[ti]);
        uxl.hot_t=0;uxl.play=0;
    }
    song.g[G_RTYPE]=FX_SHIMMER;
    assert(!uxl_shared_available(d)&&uxl_compact_page(&PAGES[page])!=3u);
}
#if FXA_SHM_PAGES
/* Actual typed controls and shared native LCD graph. Compare only graph
 * crops: changing a badge alone cannot satisfy functional HOT. */
static int shimmer_crop_changed(unsigned x0,unsigned x1,unsigned y0,unsigned y1)
{
    for(unsigned y=y0;y<=y1;y++)
        if(memcmp(body+(y-28u)*240u+x0,web_screen()+y*240u+x0,
                  (x1-x0+1u)*sizeof body[0]))return 1;
    return 0;
}
static void shimmer_cues(void)
{
    const unsigned ids[]={FXA_SHIFT_A,FXA_SHIFT_B,FXA_BLOOM,FXA_TONE,
                          FXA_FEED,FXA_INTENSITY,FXA_BUS,FXA_SEND};
    int32_t saved[NELEM(ids)];
    const unsigned old_sel=song.sel,old_mode=song.g[G_RTYPE];
    for(unsigned j=0;j<NELEM(ids);j++)saved[j]=fx_arch_get(ids[j],0);
    assert(text_w(&AF_S,"FEED")<=29&&text_w(&AF_S,"+dB")<=22);
    for(unsigned bank=0;bank<2u;bank++)
        for(unsigned hot=0;hot<5u;hot++)
            assert(text_w(&AF_S,uxl_shimmer_pitch_label(bank,hot))<=45);
    assert(str_eq(uxl_shimmer_pitch_label(0,2),"A LOOP"));
    assert(str_eq(uxl_shimmer_pitch_label(1,2),"B LOOP"));
    assert(str_eq(uxl_shimmer_pitch_label(0,3),"A FILT"));
    assert(str_eq(uxl_shimmer_pitch_label(1,3),"B FILT"));
    song.sel=0;song.g[G_RTYPE]=FX_SHIMMER;
    fx_arch_set(FXA_FEED,0,64);fx_arch_set(FXA_SEND,0,127);
    fm1_in.buttons=0;fm1_in.notes=0;
    ui.home=ui.layer=ui.menu=ui.confirm=0;
    uxl.inter=uxl.lvl=uxl.pv=uxl.cap_view=0;
    for(unsigned route=0;route<2u;route++){
        const uxl_shared_t *d=uxl_shared_by_id(route?UXL_SHARED_SHM_ROUTE:UXL_SHARED_SHIMMER);
        assert(d&&uxl_shared_available(d));
        const unsigned page=uxl_shared_page(d);
        assert(page<NPAGES);
        ui.page=page;uxl.play=0;ui.hot_t=uxl.hot_t=0;ui.force=1;
        uxl_ring_build();
        assert(uxl_chorus_frame_on==(route?7u:6u));
        memcpy(body,web_screen()+28*240,sizeof body);
        uxl.play=1;uxl.area=UXL_SPACE;
        uxl_group_set(UXL_SPACE,uxl_shared_group_for_id(UXL_SPACE,d->id));
        ui.force=1;uxl_draw_play();
        assert(uxl_chorus_frame_on==(route?7u:6u));
        assert(!memcmp(body,web_screen()+28*240,sizeof body));
        const unsigned first=route?1u:2u;
        for(unsigned k=first;k<=first+1u;k++){
            unsigned id=255u;
            const param_desc_t *desc=uxl_shm_binding(route,k,&id);
            assert(desc&&desc->min<desc->max);
            const unsigned expected=route?(k==1u?FXA_FEED:FXA_INTENSITY):(k==2u?FXA_BLOOM:FXA_TONE);
            assert(id==expected);
            fx_arch_set(id,0,k==1u?64:desc->min);
            const int32_t before=fx_arch_get(id,0);
            uxl_knob(k,1);
            assert(fx_arch_get(id,0)>before);
            ui.force=1;uxl_draw_play();
            assert(uxl_chorus_frame.hot==k);
            if(k==first)memcpy(body,web_screen()+28*240,sizeof body);
            else {
                const unsigned left=route?113u:62u,right=route?166u:108u;
                assert(shimmer_crop_changed(left,right,115,130));
                assert(shimmer_crop_changed(left,right,135,150));
            }
        }
        if(route){
            unsigned absent=255u;
            assert(!uxl_shm_binding(1,3,&absent));
            int32_t before[NELEM(ids)];
            for(unsigned j=0;j<NELEM(ids);j++)before[j]=fx_arch_get(ids[j],0);
            uxl.hot_t=0;uxl_knob(3,1);
            assert(!uxl.hot_t);
            for(unsigned j=0;j<NELEM(ids);j++)assert(fx_arch_get(ids[j],0)==before[j]);
            /* BUS choice stays visible with configured FEED closed. */
            fx_arch_set(FXA_FEED,0,0);
            for(unsigned bank=0;bank<2u;bank++){
                fx_arch_set(FXA_BUS,0,bank);ui.force=1;uxl_draw_play();
                const uint16_t *screen=web_screen();
                const unsigned lane=bank?143u:123u;
                assert(uxl_chorus_frame.shm_bus==bank&&!uxl_chorus_frame.feed);
                assert(screen[lane*240u+52u]==__builtin_bswap16(T_TEXT));
                assert(screen[(bank?123u:143u)*240u+52u]!=__builtin_bswap16(T_TEXT));
            }
        }
    }
    for(unsigned j=0;j<NELEM(ids);j++)fx_arch_set(ids[j],0,saved[j]);
    song.sel=old_sel;song.g[G_RTYPE]=old_mode;
    ui.hot_t=uxl.hot_t=0;uxl.play=0;
}
static void reverb_cues(void)
{
    const uxl_shared_t *hall=uxl_shared_by_id(UXL_SHARED_HALL);
    assert(hall);
    const uint32_t page=uxl_shared_page(hall);
    assert(page<NPAGES);
    ui.home=ui.layer=ui.menu=ui.confirm=0;
    ui.hot_t=ui.msg_t=uxl.hot_t=0;
    ui.page=page;
    uxl.play=uxl.inter=uxl.lvl=uxl.pv=0;
    song.g[G_RTYPE]=FX_DELAY;
    for(uint32_t k=0;k<3u;k++){
        unsigned id=255u;
        const param_desc_t *desc=uxl_reverb_binding(k,&id);
        const int x=k==0u?141:k==1u?185:179;
        const int width=k==0u?26:k==1u?45:54;
        const int y=k==2u?155:119;
        const int height=k==2u?1:12;
        assert(desc&&desc->min<desc->max);
        fx_arch_set(id,0,desc->min);
        ui.force=1;
        uxl_ring_build();
        assert(uxl_chorus_frame_on==8u);
        memcpy(body,web_screen()+28*240,sizeof body);
        fx_arch_set(id,0,desc->max);
        ui.force=1;
        uxl_ring_build();
        int changed=0;
        for(int row=y;row<y+height;row++)
            changed|=memcmp(body+(row-28)*240+x,web_screen()+row*240+x,(size_t)width*sizeof body[0])!=0;
        assert(changed);
        memcpy(body,web_screen()+28*240,sizeof body);
        uxl.play=1;
        uxl.area=UXL_SPACE;
        uxl_group_set(UXL_SPACE,uxl_shared_group_for_id(UXL_SPACE,UXL_SHARED_HALL));
        ui.force=1;
        uxl_draw_play();
        assert(uxl_chorus_frame_on==8u&&!memcmp(body,web_screen()+28*240,sizeof body));
        uxl.play=0;
    }
}
#endif
static void fx_navigation(void)
{
    const uxl_shared_t *ch=uxl_shared_by_id(UXL_SHARED_CHORUS),*dl=uxl_shared_by_id(UXL_SHARED_DELAY);
    assert(ch&&dl);
    uint32_t cp=uxl_shared_page(ch),dp=uxl_shared_page(dl);
    assert(cp<NPAGES&&dp<NPAGES);
    for(uint32_t mode=2;mode<=4;mode++){
        song.g[G_RTYPE]=mode;uxl.area=UXL_SPACE;
        uint32_t n=uxl_view_ng(UXL_SPACE);
#if FXA_SHM_PAGES
        assert(n==(mode==2?6u:7u));
#else
        assert(n==(mode==2?5u:mode==3?6u:4u));
#endif
        assert(uxl_view_at(UXL_SPACE,0)==0u);
#if FXA_SHM_PAGES
        assert(uxl_view_at(UXL_SPACE,1)==4u);
        assert(uxl_view_at(UXL_SPACE,n-1u)==1u);
        assert(uxl_play_page_at(UXL_SPACE,uxl_view_at(UXL_SPACE,n-2u))==cp);
        assert(uxl_view_at(UXL_SPACE,n-3u)==uxl_shared_group_for_id(UXL_SPACE,UXL_SHARED_HALL));
        if(mode==FX_STASIS){
            assert(uxl_view_at(UXL_SPACE,2)==3u);
            assert(uxl_view_at(UXL_SPACE,3)==2u);
        }
#else
        assert(uxl_play_page_at(UXL_SPACE,uxl_view_at(UXL_SPACE,1))==cp);
#endif
        uint32_t a,g;
        assert(uxl_play_page_find(&PAGES[dp],&a,&g)==(mode==2));
        if(mode==2)assert(a==UXL_SPACE&&uxl_view_pos(a,g)==2u);
        uint8_t seen[16]={0};
        for(uint32_t p=0;p<n;p++){
            g=uxl_view_at(UXL_SPACE,p);assert(g<NELEM(seen)&&!seen[g]);seen[g]=1;
            assert(uxl_view_pos(UXL_SPACE,g)==p);
            uxl_group_set(UXL_SPACE,g);assert(uxl_group_now()==g);
            uint32_t page=uxl_play_page_at(UXL_SPACE,g), a2,g2;
            if(page<NPAGES){
                assert(uxl_play_page_find(&PAGES[page],&a2,&g2));
                assert(a2==UXL_SPACE&&g2==g);
            }
            uxl_area_tap(UXL_MOVE);
            uxl_area_tap(UXL_SPACE);
            assert(uxl_group_now()==g);
        }
        /* SELECT stays bounded and advances through the projected order. */
        uxl_group_set(UXL_SPACE,uxl_view_at(UXL_SPACE,0));
        uxl_select(-1);assert(uxl_view_pos(UXL_SPACE,uxl_group_now())==0u);
        for(uint32_t p=1;p<n;p++){
            uxl_select(1);assert(uxl_view_pos(UXL_SPACE,uxl_group_now())==p);
        }
        uxl_select(1);assert(uxl_view_pos(UXL_SPACE,uxl_group_now())==n-1u);
        for(uint32_t p=n-1u;p>0;p--){
            uxl_select(-1);assert(uxl_view_pos(UXL_SPACE,uxl_group_now())==p-1u);
        }
        assert(seen[4]&&seen[1]);
#if FXA_SHM_PAGES
        const uxl_shared_t *hall=uxl_shared_by_id(UXL_SHARED_HALL);
        const uxl_shared_t *shm=uxl_shared_by_id(UXL_SHARED_SHIMMER);
        const uxl_shared_t *route=uxl_shared_by_id(UXL_SHARED_SHM_ROUTE);
        assert(hall&&shm&&route&&uxl_shared_available(hall));
        /* Typed binding dispatch shares the backend key, not the label. */
        const uxl_shared_t *typed_pages[]={shm,route,hall};
        for(uint32_t j=0;j<NELEM(typed_pages);j++){
            uint32_t pi=uxl_shared_page(typed_pages[j]);
            assert(pi<NPAGES);
            page_t renamed=PAGES[pi];
            renamed.title="RENAMED";
            assert(fx_arch_ui_page(&renamed)==j+1u);
            renamed.shared_key=UXL_PAGE_NONE;
            renamed.title=PAGES[pi].title;
            assert(!fx_arch_ui_page(&renamed));
        }
        assert(uxl_shared_available(shm)==(mode==FX_SHIMMER));
        assert(uxl_shared_available(route)==(mode==FX_SHIMMER));
        assert(uxl_compact_page(&PAGES[uxl_shared_page(hall)])==8u);
        uint32_t mp=uxl_play_page_at(UXL_SPACE,4u);
        assert(mp<NPAGES&&str_eq(PAGES[mp].title,"FX MODE"));
        assert(uxl_compact_page(&PAGES[mp])==9u);
        int16_t *vp=0;
#if FX_MODE_NO_DRY
        assert(!page_desc(&PAGES[mp],2u,&vp)&&!vp);       /* WET / MIX live on SENDS: no track DRY on FX MODE */
#else
        assert(page_desc(&PAGES[mp],2u,&vp)==&TP[P_DRY]&&vp==&TSEL->p[P_DRY]);
#endif
        assert(!page_desc(&PAGES[mp],3u,&vp)&&!vp);
        unsigned id=255u;
        const param_desc_t *d=fx_arch_ui_desc(&PAGES[mp],1u,&id);
        assert(!!d==(mode==FX_STASIS));
        if(d)assert(id==FXA_ST_FEED&&d==&ST_FEED_DESC);
#endif
        uint8_t pages[NPAGES];uint32_t bn=stasis_fx_pages(pages);
        assert(bn>=2);
#if FXA_SHM_PAGES
        assert(pages[1]==mp);
        /* Shared PLAY/BUILD pages have the same relative order; BUILD-only
         * advanced pages are not part of PLAY's projection. */
        uint32_t previous=0;
        for(uint32_t p=0;p<n;p++){
            uint32_t page=uxl_play_page_at(UXL_SPACE,uxl_view_at(UXL_SPACE,p));
            if(page>=NPAGES)continue;
            uint32_t j=previous;
            while(j<bn&&pages[j]!=page)j++;
            assert(j<bn);
            previous=j+1u;
        }
#else
        assert(pages[1]==cp);
#endif
        uint32_t found=0;for(uint32_t j=0;j<bn;j++)found+=pages[j]==dp;
        assert(found==(mode==2));
    }
    song.g[G_RTYPE]=3;uxl_group_set(UXL_SPACE,3);
    song.g[G_RTYPE]=2;assert(uxl_group_now()==4);
    song.g[G_RTYPE]=3;assert(uxl_group_now()==3);
#if FXA_SHM_PAGES
    song.g[G_RTYPE]=FX_DELAY;
    uxl_group_set(UXL_SPACE,uxl_shared_group_for_id(UXL_SPACE,UXL_SHARED_DELAY));
    song.g[G_RTYPE]=FX_STASIS;
    assert(uxl_effective_shared_id()==UXL_SHARED_HALL);
    assert(uxl.shared_id[UXL_SPACE]==UXL_SHARED_DELAY);
    song.g[G_RTYPE]=FX_DELAY;
    assert(uxl_effective_shared_id()==UXL_SHARED_DELAY);
#endif
}
#endif
/* The panel dispatcher, not just the lower-level turn helper: both modes,
 * all four slots, global ownership and no unrelated parameter/flash/note
 * writes. Run last because it resets the runtime. */
static void chorus_dispatch(void)
{
    static int16_t gp_before[G_COUNT], tp_before[NTRK][P_COUNT];
    const uxl_shared_t *d=uxl_shared_by_id(UXL_SHARED_CHORUS);
    assert(d&&uxl_shared_available(d));
    seq_stop();project_init_runtime();
    memset(&uxl,0,sizeof uxl);
    web_buttons(0);web_keys(0);ml_off();
    ui.menu=ui.confirm=ui.home=ui.layer=0;
    ui_input();
    pl_committed.profile=PL_FULL;
    song.sel=1;
    song.g[G_CRATE]=40;song.g[G_CDEPTH]=60;
    for(uint32_t play=0;play<2u;play++){
        ui.menu=ui.confirm=ui.home=ui.layer=0;
        ui.page=(uint8_t)uxl_shared_page(d);
        uxl.play=(uint8_t)play;uxl.area=UXL_SPACE;
        uxl_group_set(UXL_SPACE,uxl_shared_group_for_id(UXL_SPACE,UXL_SHARED_CHORUS));
        ui.hot_t=uxl.hot_t=0;
        for(uint32_t k=0;k<4u;k++){
            memcpy(gp_before,song.g,sizeof gp_before);
            for(uint32_t tr=0;tr<NTRK;tr++)
                memcpy(tp_before[tr],trk[tr].p,sizeof tp_before[tr]);
            uint32_t flash=web_flash_writes;
            uint8_t keyboard[sizeof kb_chn];
            memcpy(keyboard,kb_chn,sizeof keyboard);
            uint8_t hot=play?uxl.hot_k:ui.hot_col;
            web_enc(EN_K1+k,1);ui_input();
            if(k<2u){
                uint32_t id=k?G_CDEPTH:G_CRATE;
                assert(song.g[id]!=gp_before[id]);
                gp_before[id]=song.g[id];
                assert(play?(uxl.hot_t&&uxl.hot_k==k):(ui.hot_t&&ui.hot_col==k));
            }else assert((play?uxl.hot_k:ui.hot_col)==hot);
            assert(!memcmp(gp_before,song.g,sizeof gp_before));
            for(uint32_t tr=0;tr<NTRK;tr++){
                assert(!memcmp(tp_before[tr],trk[tr].p,sizeof tp_before[tr]));
                assert(!trk[tr].nheld);
            }
            assert(web_flash_writes==flash&&!memcmp(keyboard,kb_chn,sizeof keyboard));
            ui.force=1;
            if(play)uxl_draw_play();else uxl_ring_build();
            assert(uxl_chorus_frame_on==1u);
            chorus_slots();
        }
    }
    puts("PASS CHORUS panel dispatch: BUILD/PLAY four physical slots");
}
#if CARAVEL_FX_ARCH_V2 && CARAVEL_UX_BUILD_FX_PLAY_STYLE && CARAVEL_STASIS_EXPAND && CARAVEL_STASIS_SCOPE_V6 && !FELUCCA_FM4
/* The captions are outside the scope's DMA-owned rows. Verify the real
 * font widths and shared BUILD/PLAY caption row, not a mock framebuffer. */
static void region_texture_captions(void)
{
    const int oldmode=song.g[G_RTYPE];
    const uint8_t oldscan=st_expand.scan,oldlen=st_expand.length;
    const int oldstr=fx_arch_st_strength;
    song.g[G_RTYPE]=FX_STASIS;
    st_expand.scan=0;st_expand.length=127;fx_arch_st_strength=127;
    for(unsigned kind=4;kind<=5;kind++){
        unsigned page=0;
        while(page<NPAGES && uxl_compact_page(&PAGES[page])!=kind)page++;
        assert(page<NPAGES);
        ui.home=ui.menu=ui.confirm=ui.layer=0;
        uxl.play=uxl.inter=uxl.hot_t=uxl.pv=uxl.cap_view=uxl.lvl=0;
        ui.hot_t=0;fm1_in.buttons=0;fm1_in.notes=0;
        ui.page=(uint8_t)page;ui.force=1;uxl_ring_build();
        assert(uxl_chorus_frame_on==kind);
        const uint16_t *p=web_screen(),ink=__builtin_bswap16(T_THEME);
        if(kind==4){
            /* Zero cross and maximum independent requested LENGTH mark. */
            assert(p[59*240+32]==ink&&p[59*240+34]==ink);
            assert(p[59*240+230]==ink&&p[63*240+230]==ink);
        }else assert(p[43*240+230]==ink&&p[47*240+230]==ink);
        memcpy(body,p+28*240,40*240*sizeof body[0]);
        uxl.play=1;uxl.area=UXL_SPACE;uxl_group_set(UXL_SPACE,kind==4?3u:2u);
        ui.force=1;uxl_draw_play();
        assert(uxl_chorus_frame_on==kind);
        assert(!memcmp(body,web_screen()+28*240,40*240*sizeof body[0]));
        if(stviz_has_last){
            stviz_partial(&stviz_frame);
            assert(!memcmp(body,web_screen()+28*240,40*240*sizeof body[0]));
        }
    }
    /* Requested and applied grain may differ for multiple frames. The
     * independent ACT/PEND row must survive HOT TONE and partial redraws. */
    const uint8_t oldgrain=st_expand.grain,oldactive=st.active_grain;
    st_expand.grain=0;st.active_grain=ST_GRAIN_MAX;
    uxl_group_set(UXL_SPACE,2u);
    uxl.hot_k=3;uxl.hot_t=10;ui.force=1;uxl_draw_play();
    assert(uxl_texture_frame.active_grain==ST_GRAIN_MAX);
    assert(text_w(&AF_S,"ACT 186ms PEND")<=112);
    memcpy(body,web_screen()+54*240,12*240*sizeof body[0]);
    unsigned ink=0;
    for(unsigned y=0;y<12;y++)for(unsigned x=4;x<116;x++)
        ink+=body[y*240+x]!=__builtin_bswap16(T_BG);
    assert(ink);
    st.active_grain=0;ui.force=0;uxl_draw_play();
    assert(uxl_texture_frame.active_grain==0);
    for(unsigned y=54;y<66;y++)for(unsigned x=4;x<116;x++)
        assert(web_screen()[y*240+x]==__builtin_bswap16(T_BG));
    st_expand.grain=oldgrain;st.active_grain=oldactive;uxl.hot_t=0;
    uxl.play=0;song.g[G_RTYPE]=oldmode;st_expand.scan=oldscan;
    st_expand.length=oldlen;fx_arch_st_strength=oldstr;
}
/* Real shared TEXTURE body, two independent returns and the same grain
 * gate as SENDS. Inject snapshot state, not measured audio or a DSP test. */
static void texture_str_edge(const uint16_t *p,int x,int y,int n,int vertical,unsigned tier)
{
    for(int i=3;i<n-3;i++){
        int xx=x+(vertical?0:i),yy=y+(vertical?i:0);
        uint16_t want=__builtin_bswap16((unsigned)(i%4)<=tier?(tier?T_THEME:T_DIM):T_BG);
        assert(p[(yy-(vertical?0:1))*240+xx-(vertical?1:0)]==want);
        assert(p[(yy+(vertical?0:1))*240+xx+(vertical?1:0)]==want);
    }
}
static void texture_str_routes(void)
{
    static const uint8_t V[3]={0,64,127};
    const int oldmode=song.g[G_RTYPE],oldcfg=fx_arch_st_strength,oldstr=mod_stasis.strength;
    const int oldfeed=st_hall_feed,oldhall=st_hall_ret;
    const uint32_t oldready=st.gr_ready,oldxfade=st.grain_xfade,oldhold=st.auto_hold;
    const uint32_t oldstop=st.stopping,oldrel=st.releasing,oldmute=pf.mute;
    const int32_t oldsg=st.stop_gain,oldrg=st.release_gain,oldmg=pf.mg[0];
    const unsigned oldsel=song.sel;
    const int oldrev=trk[0].p[P_REV];
    assert(text_w(&AF_S,"GRN>STR")<=60);
    assert(text_w(&AF_S,"DIRECT")<=42&&text_w(&AF_S,"HALL")<=29);   /* (28 with the small face at weight 400; 500 since 2026-12-05) */
    assert(text_w(&AF_S,"FEED")<=28&&text_w(&AF_S,"REV")<=24);
    assert(text_w(&AF_S,"SUM")<=26);
    for(unsigned i=0;i<STVIZ_STRIPS;i++)assert(120u+STVIZ_HALF[i]<174u);
    song.g[G_RTYPE]=FX_STASIS;song.sel=0;
    fx_arch_st_strength=37;trk[0].p[P_REV]=0;pf.mute=1u;pf.mg[0]=0;
    unsigned page=0,partial=0;
    while(page<NPAGES&&uxl_compact_page(&PAGES[page])!=5u)page++;
    assert(page<NPAGES);
    ui.home=ui.menu=ui.confirm=ui.layer=0;ui.msg_t=0;
    uxl.inter=uxl.hot_t=uxl.pv=uxl.cap_view=uxl.lvl=0;
    ui.hot_t=0;fm1_in.buttons=0;fm1_in.notes=0;
    const uint32_t flash=web_flash_writes;
    for(unsigned s=0;s<3;s++)for(unsigned f=0;f<3;f++)for(unsigned h=0;h<3;h++)
    for(unsigned state=0;state<8;state++){
        mod_stasis.strength=V[s];st_hall_feed=V[f];st_hall_ret=V[h];
        st.gr_ready=state!=0u&&state!=3u;st.grain_xfade=state==3u;
        st.auto_hold=state==2u;st.stopping=state==4u||state==5u;
        st.releasing=state==6u||state==7u;
        st.stop_gain=state==5u;st.release_gain=state==7u;
        unsigned blocked=state==0u||state==4u||state==6u;
        for(unsigned play=0;play<2;play++){
            uxl.play=play;uxl.area=UXL_SPACE;ui.page=(uint8_t)page;
            uxl_group_set(UXL_SPACE,2u);ui.force=1;
            if(play)uxl_draw_play();else uxl_ring_build();
            assert(uxl_chorus_frame_on==5u);
            const uxl_chorus_view_t *v=&uxl_chorus_frame;
            assert(v->grain_gate==blocked&&v->strength==V[s]&&v->feed==V[f]&&v->hall==V[h]);
            assert(uxl_texture_frame.raw[1]==37u);
            uxl_texture_route_t route=uxl_texture_route(v);
            assert(!!route.str==(!blocked&&V[s]!=0u));
            assert(!!route.feed==(!blocked&&V[s]!=0u&&V[f]!=0u));
            assert(!!route.hall==(V[h]!=0u));
            const uint16_t *p=web_screen();
            /* Spatial contract: top DIRECT and lower REV/HALL flow left
             * to right; FEED descends at their shared split, SUM at right. */
            texture_str_edge(p,200,94,32,0,route.str);
            texture_str_edge(p,200,94,47,1,route.feed);
            texture_str_edge(p,174,140,27,0,3);
            texture_str_edge(p,200,140,32,0,route.hall);
            texture_str_edge(p,231,94,47,1,3);
            if(!blocked)texture_str_edge(p,174,94,27,0,route.str);
            assert(p[94*240+200]==__builtin_bswap16(route.str?T_THEME:T_DIM));
            assert(p[140*240+200]==__builtin_bswap16(T_THEME));
            assert(p[94*240+231]==__builtin_bswap16(route.str?T_THEME:T_DIM));
            assert(p[140*240+231]==__builtin_bswap16(T_THEME));
            assert(p[139*240+235]==__builtin_bswap16(T_THEME));
            assert(p[140*240+235]==__builtin_bswap16(T_THEME));
            assert(p[141*240+235]==__builtin_bswap16(T_THEME));
            if(blocked)assert(p[91*240+179]==__builtin_bswap16(T_TEXT));
            assert(fx_arch_st_strength==37&&mod_stasis.strength==V[s]&&st_hall_feed==V[f]&&st_hall_ret==V[h]);
            assert(web_flash_writes==flash&&trk[0].p[P_REV]==0);
            if(!play)memcpy(body,p+67*240,101*240*sizeof body[0]);
            else {
                for(unsigned y=67;y<=167;y++)
                    assert(!memcmp(body+(y-67)*240+174,p+y*240+174,62*sizeof body[0]));
                if(stviz_has_last&&state==2u&&s==2u&&f==2u&&h==2u){
                    stviz_partial(&stviz_frame);p=web_screen();partial++;
                    for(unsigned y=67;y<=167;y++)
                        assert(!memcmp(body+(y-67)*240+174,p+y*240+174,62*sizeof body[0]));
                }
            }
        }
    }
    assert(partial==1u);
    /* Effective changes, without editing the stored K2 or forcing a frame. */
    st.gr_ready=1;st.grain_xfade=st.auto_hold=st.stopping=st.releasing=0;
    for(unsigned play=0;play<2;play++){
        uxl.play=play;uxl.area=UXL_SPACE;ui.page=(uint8_t)page;uxl_group_set(UXL_SPACE,2u);
        mod_stasis.strength=0;st_hall_feed=st_hall_ret=0;ui.force=1;
        if(play)uxl_draw_play();else uxl_ring_build();
        for(unsigned step=0;step<3;step++){
            if(!step)mod_stasis.strength=127;
            else if(step==1u)st_hall_feed=127;
            else st_hall_ret=127;
            ui.force=0;if(play)uxl_draw_play();else uxl_ring_build();
            unsigned yy=step==2u?139u:step==1u?106u:93u,xx=step==1u?199u:208u;
            assert(web_screen()[yy*240+xx]==__builtin_bswap16(T_THEME));
            assert(uxl_texture_frame.raw[1]==37u&&web_flash_writes==flash);
        }
    }
    uxl.play=0;song.g[G_RTYPE]=oldmode;song.sel=oldsel;
    fx_arch_st_strength=oldcfg;mod_stasis.strength=oldstr;st_hall_feed=oldfeed;st_hall_ret=oldhall;
    st.gr_ready=oldready;st.grain_xfade=oldxfade;st.auto_hold=oldhold;
    st.stopping=oldstop;st.releasing=oldrel;st.stop_gain=oldsg;st.release_gain=oldrg;
    pf.mute=oldmute;pf.mg[0]=oldmg;trk[0].p[P_REV]=oldrev;
}
#endif
#if FXA_SHM_PAGES && CARAVEL_UX_BUILD_FX_PLAY_STYLE && CARAVEL_STASIS2 && CARAVEL_STASIS_EXPAND && !FELUCCA_FM4
/* Run last: reset runtime and exercise the actual existing SETUP handler.
 * Distinguish a requested tier from the applied capture rate; no DSP
 * transition is simulated as an actual capture. */
static void setup_history(void)
{
    seq_stop();project_init_runtime();memset(&uxl,0,sizeof uxl);
    web_buttons(0);web_keys(0);ml_off();
    ui.menu=ui.confirm=ui.home=ui.layer=0;
    ui_input();pl_committed.profile=PL_FULL;
    song.g[G_RTYPE]=FX_STASIS;song.g[G_DRLVL]=0;mod_stasis.capt=0;
    st.auto_hold=st.cap_pending=st.releasing=st.stopping=0;
    st_expand.quality=0;st.active_quality=0;
    uint32_t pg=0;
    while(pg<NPAGES && stasis_build_kind(&PAGES[pg])!=SB_SETUP)pg++;
    assert(pg<NPAGES);
    ui.page=(uint8_t)pg;ui.hot_t=0;ui.force=1;
    int16_t *vp=0;
    assert(!stasis_build_desc(SB_SETUP,0,&vp));
    assert(stasis_build_desc(SB_SETUP,1,&vp)==&GP[G_DRLVL]);
    assert(vp==&song.g[G_DRLVL]);
    assert(stasis_build_desc(SB_SETUP,2,&vp)==&ST_REGION_DESC[3]);
    assert(vp==&st_expand.quality);
    assert(!stasis_build_desc(SB_SETUP,3,&vp));
    static int16_t gp[G_COUNT],tp[NTRK][P_COUNT];
    memcpy(gp,song.g,sizeof gp);
    for(uint32_t t=0;t<NTRK;t++)memcpy(tp[t],trk[t].p,sizeof tp[t]);
    uint32_t flash=web_flash_writes;
    web_enc(EN_K1,1);ui_input();
    web_enc(EN_K4,1);ui_input();
    assert(st_expand.quality==0&&!memcmp(gp,song.g,sizeof gp));
    web_enc(EN_K2,1);ui_input();
    assert(song.g[G_DRLVL]==1);gp[G_DRLVL]=1;
    web_enc(EN_K3,1);ui_input();assert(st_expand.quality==0);
    web_enc(EN_K2,-1);ui_input();
    assert(song.g[G_DRLVL]==0);gp[G_DRLVL]=0;
    web_enc(EN_K3,1);ui_input();assert(st_expand.quality==1);
    assert(!memcmp(gp,song.g,sizeof gp)&&web_flash_writes==flash);
    for(uint32_t t=0;t<NTRK;t++){
        assert(!memcmp(tp[t],trk[t].p,sizeof tp[t]));
        assert(!trk[t].nheld);
    }
    for(uint32_t i=0;i<5u;i++){
        song.g[G_DRLVL]=i==0;mod_stasis.capt=i==1;
        st.auto_hold=i==2;st.cap_pending=i==3;st.releasing=i==4;
        assert(uxl_stasis_history_locked());
        assert(str_eq(stasis_exp_turn(2,1),"STASIS: RELEASE HOLD FIRST"));
        assert(st_expand.quality==1);
    }
    song.g[G_DRLVL]=0;mod_stasis.capt=0;
    st.auto_hold=st.cap_pending=st.releasing=0;st.stopping=1;
    assert(!uxl_stasis_history_locked());
    assert(str_eq(stasis_exp_turn(2,1),"STASIS HISTORY: NEW LIVE CAPTURE"));
    assert(st_expand.quality==2&&st.active_quality==0);
    stasis_exp_turn(2,1);assert(st_expand.quality==2);
    stasis_exp_turn(2,-3);assert(st_expand.quality==0);
    st_expand.quality=2;
    assert(text_w(&AF_S,"ACT 5.9s PEND")<=232);
    assert(text_w(&AF_S,"RELEASE HOLD")<=106);
    assert(text_w(&AF_S,"K3 NEW CAPTURE")<=106);
    ui.force=1;uxl_ring_build();
    assert(uxl_chorus_frame_on==21u);        /* SETUP is a compact body: corner cards, the dial stays in the middle */
    memcpy(body,web_screen()+146*240,12*240*sizeof body[0]);   /* the K4 corner: the tier that is really recording */
    uint32_t sig=ui.graph_sig;
    /* Inject a changed active tier to exercise invalidation, not DSP apply. */
    st.active_quality=2;ui.force=0;uxl_ring_build();
    assert(ui.graph_sig!=sig);
    assert(memcmp(body,web_screen()+146*240,12*240*sizeof body[0]));
    assert(st_expand.quality==2&&st.active_quality==2);
    st.stopping=0;
    puts("PASS SETUP bindings, lock guards and history caption redraw");
}
#endif
/* FILTER: real PLAY controls and redraw from actual configured state.
 * Inject perf_act only to exercise the mode-dependent renderer, not DSP. */
static void filter_body(void)
{
    seq_stop();project_init_runtime();memset(&uxl,0,sizeof uxl);
    ui.home=ui.menu=ui.confirm=ui.layer=0;
    ui.msg_t=0;fm1_in.buttons=0;fm1_in.notes=0;ml_off();
    uxl.play=1;uxl.area=UXL_SPACE;uxl_group_set(UXL_SPACE,1);
    assert(uxl_compact_play_body()==17u);
    uxl_tg_t tg[4];assert(uxl_group(UXL_SPACE,1,tg)==4u);
    for(uint32_t k=0;k<4u;k++)assert(tg[k].kind==UXL_KFILT&&tg[k].id==k);
    uint32_t saved_act=perf_act;
    for(uint32_t t=0;t<NTRK;t++){
        song.sel=t;TSEL->p[P_FILT]=(int16_t)(-40+20*(int32_t)t);
        perf_k[1]=23;perf_k[2]=37;perf_k[3]=50;perf_act=0;
        ui.force=1;uxl_draw_play();
        uxl_filter_view_t v;memcpy(&v,&uxl_chorus_frame,sizeof v);
        assert(v.filt==TSEL->p[P_FILT]&&v.crush==23&&v.throw_amt==37&&v.depth==50&&!v.harm);
        memcpy(body,web_screen()+28*240,sizeof body);
        uint32_t sig=uxl_play_sig();
        perf_act=PF_BIT(PF_OUP);
        assert(uxl_play_sig()!=sig);
        ui.force=0;uxl_draw_play();
        memcpy(&v,&uxl_chorus_frame,sizeof v);
        assert(v.harm&&v.depth==50&&uxl_filter_value(&v,3)==50);
        assert(memcmp(body,web_screen()+28*240,sizeof body));
        perf_act=0;ui.force=0;uxl_draw_play();
        memcpy(&v,&uxl_chorus_frame,sizeof v);assert(!v.harm);
    }
    song.sel=1;
    for(uint32_t harm=0;harm<2u;harm++){
        perf_act=harm?PF_BIT(PF_ODN):0u;
        for(uint32_t k=0;k<4u;k++){
            int16_t p[NTRK];for(uint32_t t=0;t<NTRK;t++)p[t]=trk[t].p[P_FILT];
            int8_t raw[4];for(uint32_t j=0;j<4u;j++)raw[j]=perf_k[j];
            uint32_t flash=web_flash_writes;
            fm1_in.buttons=1u<<panel.btn[B_LFO];uxl_knob(k,1);
            assert(uxl.mom);
            if(!k)assert(TSEL->p[P_FILT]!=p[song.sel]);
            else assert(k==3u&&!harm?perf_k[k]<raw[k]:perf_k[k]>raw[k]);
            ui.force=1;uxl_draw_play();
            uxl_filter_view_t v;memcpy(&v,&uxl_chorus_frame,sizeof v);assert(v.hot==k);
            for(uint32_t t=0;t<NTRK;t++)if(k||t!=song.sel)assert(trk[t].p[P_FILT]==p[t]);
            for(uint32_t j=0;j<4u;j++)if(!k||j!=k)assert(perf_k[j]==raw[j]);
            fm1_in.buttons=0;uxl_mom_poll();
            for(uint32_t t=0;t<NTRK;t++)assert(trk[t].p[P_FILT]==p[t]);
            for(uint32_t j=0;j<4u;j++)assert(perf_k[j]==raw[j]);
            assert(!uxl.mom&&web_flash_writes==flash);
        }
    }
    perf_act=saved_act;perf_k[1]=perf_k[2]=perf_k[3]=0;
    uxl.pv=1;assert(uxl_compact_play_body()!=17u);uxl.pv=0;
    uxl.lvl=1;assert(uxl_compact_play_body()!=17u);uxl.lvl=0;
    uxl.cap_view=1;assert(uxl_compact_play_body()!=17u);uxl.cap_view=0;
    puts("PASS FILTER track/live scope, mode redraw, knobs and restore");
}
/* Real BUILD INSERT pair; configured curve, not an audio measurement.
 * Deliberate FX HOLD settings changes are separate from read-only checks. */
static void insert_body(void)
{
    seq_stop();project_init_runtime();memset(&uxl,0,sizeof uxl);
    web_buttons(0);web_keys(0);ml_off();
    ui.home=ui.menu=ui.confirm=ui.layer=0;ui.msg_t=0;
    ui_input();pl_committed.profile=PL_FULL;
    uint32_t pg=0,pg2=0;
    for(uint32_t i=0;i<NPAGES;i++){
        if(PAGES[i].graph==GR_INS&&PAGES[i].id[0]==P_ITYPE)pg=i;
        if(PAGES[i].graph==GR_INS&&PAGES[i].id[0]==P_IA)pg2=i;
    }
    assert(pg&&pg2&&uxl_compact_page(&PAGES[pg])==19u&&uxl_compact_page(&PAGES[pg2])==20u);
    static int16_t tp[NTRK][P_COUNT],gp[G_COUNT];
    const uint32_t hold=menu_get(MI_FXHOLD);
    for(uint32_t t=0;t<NTRK;t++){
        song.sel=t;
        for(uint32_t ty=0;ty<IT_N;ty++){
            TSEL->p[P_ITYPE]=(int16_t)ty;TSEL->p[P_IA]=21;TSEL->p[P_IB]=53;TSEL->p[P_IC]=93;
            TSEL->p[P_IMIX]=(int16_t)(t==0?0:t==1?127:64);
            TSEL->p[P_FILT]=(int16_t)(t==0?-64:t==1?0:63);
            for(uint32_t second=0;second<2u;second++){
                ui.page=(uint8_t)(second?pg2:pg);
                assert(uxl_ring_page());ui.force=1;
                memcpy(gp,song.g,sizeof gp);for(uint32_t j=0;j<NTRK;j++)memcpy(tp[j],trk[j].p,sizeof tp[j]);
                uint32_t flash=web_flash_writes;
                uxl_ring_build();
                uxl_insert_snap_t v;memcpy(&v,&uxl_chorus_frame,sizeof v);
                assert(uxl_chorus_frame_on==(second?20u:19u));
                assert(v.track==t&&v.type==ty&&v.mix==TSEL->p[P_IMIX]&&v.filt==TSEL->p[P_FILT]&&v.hold==hold);
                assert(v.ia==21&&v.ib==53&&v.ic==93&&uxl_insert_dry(&v)==(!ty||!v.mix));
                assert(!memcmp(gp,song.g,sizeof gp)&&flash==web_flash_writes);
                for(uint32_t j=0;j<NTRK;j++)assert(!memcmp(tp[j],trk[j].p,sizeof tp[j])&&!trk[j].nheld);
                for(uint32_t k=0;k<4u;k++){
                    int16_t *p=0;const param_desc_t *d=page_desc(cur_page(),k,&p);
                    if(second){assert(d==(k<3u?ins_desc(ty,k):&TP[P_FILT]));assert(p==&TSEL->p[k<3u?P_IA+k:P_FILT]);}
                    else if(k<2u){assert(d==&TP[k?P_IMIX:P_ITYPE]);assert(p==&TSEL->p[k?P_IMIX:P_ITYPE]);}
                    else assert(!d&&!p&&!(v.eligible&(1u<<k)));
                }
            }
        }
    }
    song.sel=0;ui.page=(uint8_t)pg;
    TSEL->p[P_ITYPE]=IT_OFF;TSEL->p[P_IMIX]=64;
    memcpy(gp,song.g,sizeof gp);for(uint32_t j=0;j<NTRK;j++)memcpy(tp[j],trk[j].p,sizeof tp[j]);
    uint32_t flash=web_flash_writes;
    ui.hot_t=0;web_enc(EN_K4,1);ui_input();
    assert(!ui.hot_t&&!memcmp(gp,song.g,sizeof gp)&&web_flash_writes==flash&&menu_get(MI_FXHOLD)==hold);
    for(uint32_t j=0;j<NTRK;j++)assert(!memcmp(tp[j],trk[j].p,sizeof tp[j]));
    web_enc(EN_K1,1);ui_input();assert(TSEL->p[P_ITYPE]!=tp[0][P_ITYPE]&&ui.hot_col==0u&&ui.hot_t);tp[0][P_ITYPE]=TSEL->p[P_ITYPE];
    web_enc(EN_K2,1);ui_input();assert(TSEL->p[P_IMIX]!=tp[0][P_IMIX]&&ui.hot_col==1u&&ui.hot_t);tp[0][P_IMIX]=TSEL->p[P_IMIX];
    for(uint32_t j=0;j<NTRK;j++)assert(!memcmp(tp[j],trk[j].p,sizeof tp[j]));
    web_enc(EN_K3,hold?-1:1);ui_input();
    assert(menu_get(MI_FXHOLD)!=hold&&ui.hot_col==2u&&ui.hot_t);
    uxl_ring_build();uxl_insert_snap_t v;memcpy(&v,&uxl_chorus_frame,sizeof v);
    assert(v.hold!=hold&&v.hot==2u&&!(v.eligible&4u));
    assert(!memcmp(gp,song.g,sizeof gp));
    for(uint32_t j=0;j<NTRK;j++)assert(!memcmp(tp[j],trk[j].p,sizeof tp[j]));
    web_enc(EN_K3,hold?1:-1);ui_input();assert(menu_get(MI_FXHOLD)==hold);
    ui.page=(uint8_t)pg2;TSEL->p[P_ITYPE]=IT_CRUSH;
    for(uint32_t k=0;k<4u;k++){
        const uint32_t id=k<3u?P_IA+k:P_FILT;
        TSEL->p[id]=0;
        for(uint32_t j=0;j<NTRK;j++)memcpy(tp[j],trk[j].p,sizeof tp[j]);
        web_enc(EN_K1+k,1);ui_input();assert(TSEL->p[id]!=tp[0][id]&&ui.hot_col==k&&ui.hot_t);
        tp[0][id]=TSEL->p[id];
        for(uint32_t j=0;j<NTRK;j++)assert(!memcmp(tp[j],trk[j].p,sizeof tp[j]));
    }
    puts("PASS INSERT configured types, real controls and FX HOLD device scope");
}
/* Actual BUILD SLICER dispatch and physical targets; controlled clock index
 * is a fixture input, not a proof of transport/audio timing. */
static void slicer_body(void)
{
    seq_stop();project_init_runtime();memset(&uxl,0,sizeof uxl);
    web_buttons(0);web_keys(0);ml_off();
    ui.home=ui.menu=ui.confirm=ui.layer=0;ui.msg_t=0;ui.hot_t=0;
    ui_input();pl_committed.profile=PL_FULL;
    uint32_t pg=0;
    const uint8_t ids[4]={P_SLCR,P_SLPAT,P_SLRATE,P_SLDEPTH};
    for(uint32_t i=0;i<NPAGES;i++)if(PAGES[i].graph==GR_SLCR)pg=i;
    assert(pg);
    ui.page=(uint8_t)pg;
    static int16_t tp[NTRK][P_COUNT],gp[G_COUNT];
    static sl_t clock_before[NTRK];
    for(uint32_t t=0;t<NTRK;t++){
        song.sel=t;
        for(uint32_t mode=SL_OFF;mode<=SL_STUT;mode++){
            for(uint32_t n=0;n<16u;n++){
                const uint32_t depth=n==0?0u:n==1?127u:n==2?1u:n==3?7u:n==4?8u:64u;
                TSEL->p[P_SLCR]=(int16_t)mode;TSEL->p[P_SLPAT]=(int16_t)(n+1u);
                TSEL->p[P_SLRATE]=(int16_t)(n%6u);TSEL->p[P_SLDEPTH]=(int16_t)depth;
                sl[t].idx=(uint8_t)n;
                uint32_t pat=sl_pattern(TSEL);
                for(uint32_t k=0;k<4u;k++){
                    int16_t *p=0;
                    assert(page_desc(cur_page(),k,&p)==&TP[ids[k]]&&p==&TSEL->p[ids[k]]);
                }
                assert(uxl_ring_page());ui.force=1;
                memcpy(gp,song.g,sizeof gp);memcpy(clock_before,sl,sizeof clock_before);
                for(uint32_t j=0;j<NTRK;j++)memcpy(tp[j],trk[j].p,sizeof tp[j]);
                uint32_t flash=web_flash_writes;
                uxl_ring_build();
                const uint16_t *screen=web_screen();
                for(uint32_t k=0;k<16u;k++){
                    const uint32_t x=24u+12u*k, bit=(pat>>k)&1u;
                    const uint32_t style=bit?UXL_SL_SOLID:mode==SL_OFF||!depth?UXL_SL_OUTLINE:
                                              mode==SL_GATE?UXL_SL_GATE:UXL_SL_REPEAT;
                    const uint16_t col=__builtin_bswap16(mode==SL_OFF?T_DIM:k==n?T_ACCENT:T_THEME);
                    assert(uxl_slicer_step_style(mode,depth,bit)==style);
                    if(style==UXL_SL_OUTLINE){
                        assert(screen[108u*240u+x+1u]==col);
                        assert(screen[115u*240u+x+1u]!=col);
                    }else if(style==UXL_SL_SOLID)assert(screen[115u*240u+x+1u]==col);
                    else if(style==UXL_SL_REPEAT){
                        assert(screen[108u*240u+x+1u]==col);
                        assert(screen[109u*240u+x+1u]!=col);
                    }else{
                        /* Independent semantic boundary: every nonzero closed
                         * step has a different shape from an open step. */
                        assert(screen[108u*240u+x+1u]!=col);
                        if(depth==127u){
                            assert(screen[124u*240u+x+1u]==col);
                            assert(screen[123u*240u+x+1u]!=col);
                        }else{
                            assert(screen[123u*240u+x+1u]==col);
                            assert(screen[124u*240u+x+1u]!=col);
                            if(depth<=8u)assert(screen[109u*240u+x+1u]==col);
                            if(depth==64u){
                                assert(screen[115u*240u+x+1u]!=col);
                                assert(screen[116u*240u+x+1u]==col);
                            }
                        }
                    }
                    if(mode!=SL_OFF&&k==n)assert(screen[104u*240u+x+1u]==__builtin_bswap16(T_ACCENT));
                    else assert(screen[104u*240u+x+1u]==__builtin_bswap16(T_BG));
                }
                assert(!memcmp(gp,song.g,sizeof gp)&&!memcmp(clock_before,sl,sizeof clock_before)&&flash==web_flash_writes);
                for(uint32_t j=0;j<NTRK;j++)assert(!memcmp(tp[j],trk[j].p,sizeof tp[j])&&!trk[j].nheld);
            }
        }
        uint32_t sig=ui.graph_sig;ui.force=0;sl[t].idx=0;
        uxl_ring_build();assert(ui.graph_sig!=sig);
        assert(web_screen()[104u*240u+25u]==__builtin_bswap16(T_ACCENT));
    }
    song.sel=0;ui.page=(uint8_t)pg;
    TSEL->p[P_SLCR]=SL_OFF;TSEL->p[P_SLPAT]=1;TSEL->p[P_SLRATE]=0;TSEL->p[P_SLDEPTH]=0;
    memcpy(gp,song.g,sizeof gp);
    for(uint32_t k=0;k<4u;k++){
        for(uint32_t j=0;j<NTRK;j++)memcpy(tp[j],trk[j].p,sizeof tp[j]);
        web_enc(EN_K1+k,1);ui_input();
        assert(TSEL->p[ids[k]]!=tp[0][ids[k]]&&ui.hot_col==k&&ui.hot_t);
        tp[0][ids[k]]=TSEL->p[ids[k]];
        assert(!memcmp(gp,song.g,sizeof gp));
        for(uint32_t j=0;j<NTRK;j++)assert(!memcmp(tp[j],trk[j].p,sizeof tp[j]));
    }
    puts("PASS SLICER configured pattern, real controls and no paint writes");
}
/* G2 negative coverage: targeted actual native painter probes in isolation.
 * Existing BUILD/PLAY tests above still verify snapshots, bindings and redraw.
 * Render the same 120/92-row LCD strips as the BUILD shell; use distinct
 * configured values, never compare two calls to the same mutated body. */
static void neg_begin(int32_t y)
{
    assert(y==28||y==148);
    cv_begin(240,y==28?120:92,T_BG);cv_oy=-y;
}
static void neg_end(unsigned y)
{
    cv_oy=0;cv_blit(0,y);
}
static uint16_t neg_pixel(unsigned x,unsigned y)
{
    return web_screen()[y*240u+x];
}
static void neg_colour(unsigned x,unsigned y,uint16_t expected)
{
    assert(neg_pixel(x,y)==__builtin_bswap16(expected));
}
/* Compare only the dial crop to the unchanged lower-level control primitive
 * with the independently named parameter, not the body's own badge call. */
static void neg_dial(unsigned y,unsigned tile_y,unsigned k,unsigned expected,
                     const char *label,const char *value)
{
    uint16_t got[17][33];
    for(unsigned row=0;row<17;row++)
        memcpy(got[row],web_screen()+(tile_y+3u+row)*240u+85u,sizeof got[row]);
    neg_begin((int32_t)y);
    uxl_control_badge(4,(int32_t)tile_y,114,k,expected,label,value,255,0,0);
    neg_end(y);
    for(unsigned row=0;row<17;row++)
        assert(!memcmp(got[row],web_screen()+(tile_y+3u+row)*240u+85u,sizeof got[row]));
}
#if CARAVEL_UX_LAYERS && CARAVEL_STASIS2
static void stasis_hold_footer_cues(void)
{
    const unsigned oldplay=uxl.play,oldmode=song.g[G_RTYPE],oldheld=uxl_new_held,
                   oldfired=uxl_new_fired,oldstep=uxl_new_step,oldhold=st.auto_hold,
                   oldmsg=ui.msg_t;
    uxl.play=1;song.g[G_RTYPE]=3u;uxl_new_held=1;uxl_new_fired=0;st.auto_hold=1;
    assert(text_w(&AF_S,"B4 FRZ")<=56&&text_w(&AF_S,"C5 NEW 0.8s")<=88&&
           text_w(&AF_S,"D5 REL")<=66);
    ui.msg_t=1; /* A notice must not replace the real progress row. */
    for(unsigned step=0;step<4;step++){
        uxl_new_step=step;
        cv_begin(240,H_FOOT,T_BG);cv_bg=T_BG;
        uxl_stasis_hold_footer();cv_blit(0,Y_FOOT);
        for(unsigned y=14;y<19;y++)for(unsigned x=4;x<236;x++)
            neg_colour(x,Y_FOOT+y,T_BG);
    }
    uxl_new_held=0;uxl_new_fired=0;
    cv_begin(240,H_FOOT,T_BG);cv_bg=T_BG;
    uxl_stasis_hold_footer();cv_blit(0,Y_FOOT);
    for(unsigned y=14;y<19;y++)for(unsigned x=4;x<236;x++)
        neg_colour(x,Y_FOOT+y,T_BG);
    uxl.play=oldplay;song.g[G_RTYPE]=oldmode;uxl_new_held=oldheld;
    uxl_new_fired=oldfired;uxl_new_step=oldstep;st.auto_hold=oldhold;ui.msg_t=oldmsg;
}
#endif
/* L2: check the real 15 px font, strip bounds, and the two compact rows
 * which must still work when CAPTURE and a notice coexist. */
static void strip_l2_geometry(void)
{
    static const char *const names[UXL_STRIP_NAMES]={"","","","SENDS","FX MODE","DELAY","","",""};
    static const int32_t rows[]={UXL_STRIP_Y,UXL_STRIP_PLAY_Y,UXL_STRIP_RING_Y};
    static const char *const tags[]={"32B FULL","32B PEND","32B LOOP","32B WAIT","32B CAP"};
    assert(UXL_STRIP_H==19&&UXL_STRIP_MAX==3);
    assert(UXL_STRIP_Y+UXL_STRIP_H==UXL_CHO_CAPTURE_Y);
    {   /* the message row's real ink (brackets reach rows 2..13 of the line): under the CAPTURE row, above the
         * screen's foot (guess test 2026-12-18: at 228 HOLD [SAVE] UNDO was cut, the old check assumed 12 rows) */
        int32_t top=99,bot=0;
        for(const char *c="HOLD [SAVE] UNDO";*c;c++){
            const aag_t *g=&AF_S.g[glyph(&AF_S,(uint8_t)*c)];
            if(!g->bw)continue;
            if(g->by<top)top=g->by;
            if(g->by+g->bh>bot)bot=g->by+g->bh;
        }
        assert(UXL_CHO_MESSAGE_Y+top>=UXL_CHO_CAPTURE_Y+UXL_CHO_CAPTURE_H);
        assert(UXL_CHO_MESSAGE_Y+bot<=240);
    }
    assert(UXL_STRIP_PLAY_Y+UXL_STRIP_H<=216+UXL_STRIP_TRACKS_DOWN);
    assert(228+UXL_STRIP_TRACKS_DOWN<240);
    assert(uxl_strip_w(names[3])+uxl_strip_w(names[4])+uxl_strip_w(names[5])<=UXL_STRIP_SPAN);
    for(unsigned pal=0;pal<NPALETTES;pal++){
        palette_set(pal);
        for(unsigned j=0;j<NELEM(rows);j++){
            int32_t y=rows[j];
            neg_begin(148);uxl_strip_paint(y,names,3,1);neg_end(148);
            unsigned ink=0;
            for(int32_t yy=148;yy<240;yy++)for(unsigned x=0;x<240;x++){
                int painted=neg_pixel(x,(unsigned)yy)!=__builtin_bswap16(T_BG);
                if(yy<y||yy>=y+UXL_STRIP_H)assert(!painted);
                else ink+=painted;
            }
            assert(ink>200);
        }
        for(unsigned j=0;j<NELEM(tags);j++){
            neg_begin(148);
            assert(text_w(&AF_S,tags[j])<=75);
            cv_free_text(7,UXL_CHO_CAPTURE_Y+CAP_IN(S,UXL_CHO_CAPTURE_H),&AF_S,tags[j],T_TEXT,T_BG,75);
            neg_end(148);
            unsigned ink=0;
            for(unsigned y=148;y<240;y++)for(unsigned x=0;x<240;x++){
                int painted=neg_pixel(x,y)!=__builtin_bswap16(T_BG);
                if(y<UXL_CHO_CAPTURE_Y||y>=UXL_CHO_CAPTURE_Y+UXL_CHO_CAPTURE_H)assert(!painted);   /* (its own row; the message's ink starts below it) */
                else ink+=painted;
            }
            assert(ink>0);
        }
    }
    puts("PASS L2 strip and capture label pixel bounds");
}
static void negative_painter_cues(void)
{
    const unsigned depths[]={0,23,50,77,100};
    const uint8_t values[]={0,32,64,96,127};
    for(unsigned pal=0;pal<NPALETTES;pal++){
        palette_set(pal);
        assert(T_BG!=T_TEXT&&T_BG!=T_THEME&&T_BG!=T_ACCENT);
#if CARAVEL_UX_LAYERS && CARAVEL_STASIS2
        stasis_hold_footer_cues();
#endif
        /* Independent curve anchors (LP attenuates high end; HP low).
         * Not a text or coordinate formula echo of the cursor implementation. */
        for(int p=-1;p<=1;p++){
            neg_begin(28);uxl_filter_response(p,T_ACCENT);neg_end(28);
            neg_colour(14,p>0?98:58,T_ACCENT);
            neg_colour(224,p<0?98:58,T_ACCENT);
        }
        /* FILTER polarity: exhaustive values + representative cursor pixels. */
        for(unsigned harm=0;harm<2;harm++){
            uxl_filter_view_t f={0};f.harm=harm;f.hot=255;
            for(unsigned d=0;d<=100;d++){
                f.depth=d;
                assert(uxl_filter_value(&f,3)==(int32_t)(harm?d:100u-d));
            }
            for(unsigned j=0;j<NELEM(depths);j++){
                f.depth=depths[j];
                unsigned value=harm?depths[j]:100u-depths[j];
                neg_begin(148);uxl_filter_paint(&f);neg_end(148);
                unsigned pos=34u+value*78u/100u;
                for(unsigned x=pos-1;x<=pos+1;x++)neg_colour(x,193,T_TEXT);
            }
        }
        /* CHORUS RATE dial: independent RATE and DEPTH, including endpoints. */
        uxl_chorus_view_t v={0};v.hot=255;v.rev_type=2;
        for(unsigned j=0;j<NELEM(values);j++){
            v.rate=values[j];v.depth=values[(j+2u)%NELEM(values)];
            assert(v.rate!=v.depth);
            neg_begin(28);uxl_chorus_paint(&v,"RATE VALUE","DEPTH VALUE");neg_end(28);
            neg_dial(28,86,0,values[j],"RATE","RATE VALUE");
        }
#if CARAVEL_FX_ARCH_V2 && CARAVEL_STASIS2 && !FELUCCA_FM4
        const char *const fmt4[]={"1/4","40","64","80"};
        const uint8_t delay_arc[]={32,40,64,80};
        v.arch_v2=1;v.rev_type=FX_DELAY;
        /* DELAY HOT: FDBK is K2; COLR is K3. Check both borders, idle too. */
        for(unsigned hot=0;hot<5;hot++){
            v.hot=hot==4u?255:hot;
            neg_begin(148);uxl_delay_paint(&v,delay_arc,fmt4);neg_end(148);
            neg_colour(60,156,hot==1u?T_TEXT:T_THEME);
            neg_colour(100,156,hot==2u?T_TEXT:T_THEME);
        }
        /* SENDS: independent real glyph reference, not the mini-map's lane. */
        const char *const aux_fmt[]={"23","41","85","51"};
        uxl_sends_view_t sends={0};v.hot=255;v.rev_type=FX_SHIMMER;
        for(unsigned bank=0;bank<2;bank++){
            v.shm_bus=bank;
            neg_begin(148);uxl_sends_paint(&v,&sends,aux_fmt);neg_end(148);
            uint16_t got[13][48];
            for(unsigned row=0;row<13;row++)
                memcpy(got[row],web_screen()+(151u+row)*240u+32u,sizeof got[row]);
            const char *label="WET";   /* K3 is WET in every reverb type; the SHIMMER bank is shown on its own pages */
            assert(text_w(&AF_S,label)<=48);
            neg_begin(148);cv_text(32,151,&AF_S,label,T_ACCENT);neg_end(148);
            for(unsigned row=0;row<13;row++)
                assert(!memcmp(got[row],web_screen()+(151u+row)*240u+32u,sizeof got[row]));
        }
#if FXA_SHM_PAGES
        const char *const fmt3[]={"64","64","64"};
        const uint8_t raw3[]={64,64,64};
        v.rev_type=FX_DELAY;v.hot=255;
        /* REVERB: intermediate return width, ignoring arrow overlap at x231+. */
        for(unsigned j=0;j<NELEM(values);j++){
            v.hall=values[j];
            neg_begin(148);uxl_reverb_paint(&v,raw3,fmt3,0);neg_end(148);
            for(unsigned x=179;x<=229;x++)
                neg_colour(x,155,v.hall&&x<=179u+values[j]*53u/127u?T_THEME:T_BG);
        }
        /* SHIMMER route: selector interior separate from the already-tested
         * BUS lane. Closed FEED must not hide the configured A/B choice. */
        v.rev_type=FX_SHIMMER;v.feed=0;
        for(unsigned bank=0;bank<2;bank++){
            v.shm_bus=bank;
            neg_begin(28);uxl_shimmer_route_paint(&v,raw3,fmt3);neg_end(28);
            neg_colour(84,92,bank?T_BG:T_ACCENT);
            neg_colour(103,92,bank?T_ACCENT:T_BG);
        }
        /* MODE FEED is the STASIS feed only (see fx_navigation).
         * SHIMMER has its own ROUTE feed; do not invent a MODE control. */
        for(unsigned mode=FX_DELAY;mode<=FX_SHIMMER;mode++){
            v.rev_type=mode;
            assert(!!fx_mode_slot(mode,1u)==(mode==FX_STASIS));
            if(mode!=FX_STASIS){
                v.feed=64;
                neg_begin(148);uxl_mode_paint(&v,"FEED VALUE","DRY");neg_end(148);
                for(unsigned y=155;y<179;y++)
                    for(unsigned x=4;x<118;x++)neg_colour(x,y,T_BG);
                continue;
            }
            for(unsigned j=0;j<NELEM(values);j++){
                v.feed=values[j];
                neg_begin(148);uxl_mode_paint(&v,"FEED VALUE","DRY");neg_end(148);
                neg_dial(148,155,1,values[j],"FEED","FEED VALUE");
            }
        }
#endif
#endif
    }
    puts("PASS targeted SPACE painter value, route, label and HOT probes");
}
#if UXL_SPACE_PLAY_B
/* B keeps the shared CHORUS bindings, with columns inside the rail lanes.
 * Legacy ring crops and editable SHIMMER controls belong to the other profile. */
static void chorus_b_profile(void)
{
    const uxl_shared_t *d = uxl_shared_by_id(UXL_SHARED_CHORUS);
    assert(d && uxl_shared_available(d));
    const uint32_t page = uxl_shared_page(d);
    pl_committed.profile = PL_FULL;
    for (unsigned pal = 0; pal < NPALETTES; pal++) {
        palette_set(pal);
        for (unsigned mode = FX_DELAY; mode <= FX_STASIS; mode++) {
            song.g[G_RTYPE] = mode;
            for (unsigned track = 0; track < NTRK; track++) {
                song.sel = track;
                ui.home = ui.menu = ui.confirm = ui.layer = 0;
                ui.help_t = ui.msg_t = ui.hot_t = 0;
                uxl.inter = uxl.hot_t = uxl.pv = uxl.cap_view = uxl.lvl = 0;
                fm1_in.buttons = fm1_in.notes = 0;
                ui.page = page;
                song.g[G_CRATE] = 40;
                song.g[G_CDEPTH] = 60;
                uxl.play = 0;
                ui.force = 1;
                uxl_ring_build();
                chorus_slots();
                memcpy(body, web_screen() + 28 * 240, sizeof body);
                uxl.play = 1;
                uxl.area = UXL_SPACE;
                uxl_group_set(UXL_SPACE, uxl_shared_group_for_id(UXL_SPACE, d->id));
                ui.force = 1;
                uxl_draw_play();
                chorus_slots();
                assert(!memcmp(body, web_screen() + 28 * 240, sizeof body));
                for (unsigned y = 68; y <= 196; y++) {
                    for (unsigned x = 0; x < 240; x++) {
                        if (x >= 8 && x < 232) continue;
                        uint16_t c = web_screen()[y * 240 + x];
                        assert(c == __builtin_bswap16(T_BG) ||
                               (c == __builtin_bswap16(T_LINE) &&
                                (x == 1 || x == 6 || x == 233 || x == 238)));
                    }
                }
                uint32_t before_rate = song.g[G_CRATE];
                fm1_in.buttons = 1u << panel.btn[B_LFO];
                uxl_knob(0, 1);
                assert(uxl.mom && song.g[G_CRATE] != before_rate);
                fm1_in.buttons = 0;
                uxl_mom_poll();
                assert(song.g[G_CRATE] == before_rate);
            }
        }
        song.sel = 0;
        track_name();
    }
    song.g[G_RTYPE] = FX_DELAY;
    chorus_dispatch();
    puts("PASS B CHORUS shared bindings, body, rail clearance, momentary and track states");
}
#endif
int main(void)
{
    web_nor_erase();web_boot();for(uint32_t i=0;i<1200;i++)web_render(44);
    memset(&uxl,0,sizeof uxl);hp_el1.on=0;
#if UXL_SPACE_PLAY_B
    chorus_b_profile();
    return 0;
#endif
#if CARAVEL_FX_ARCH_V2
    shm_k3();
    fx_navigation();
    sends_body();
    sends_amount();
    delay_body();
#if FXA_SHM_PAGES
    reverb_cues();
#endif
#endif
    for(uint32_t pal=0;pal<NPALETTES;pal++){
        palette_set(pal);
        filter_body();
        insert_body();
        slicer_body();
#if CARAVEL_FX_ARCH_V2 && CARAVEL_UX_BUILD_FX_PLAY_STYLE && CARAVEL_STASIS_EXPAND && CARAVEL_STASIS_SCOPE_V6 && !FELUCCA_FM4
        region_texture_captions();
        texture_str_routes();
#endif
#if CARAVEL_FX_ARCH_V2 && FXA_SHM_PAGES
        shimmer_cues();
#endif
        for(uint32_t mode=2;mode<=
#if CARAVEL_FX_ARCH_V2
            4
#else
            3
#endif
            ;mode++){
            song.g[G_RTYPE]=mode;
            compare(0,0,0,0);compare(40,60,64,0);compare(127,127,127,0);compare(40,60,127,1);
#if CARAVEL_FX_ARCH_V2
            if(mode==FX_SHIMMER) {
                fx_arch_set(FXA_SEND,0,127);fx_arch_set(FXA_FEED,0,64);
                for(uint32_t bus=0;bus<2;bus++){
                    fx_arch_set(FXA_BUS,0,bus);fx_arch_set(FXA_REV_RETURN,0,64);
                    compare(40,60,64,0);
                    fx_arch_set(FXA_REV_RETURN,0,0);compare(40,60,64,0);
                }
                fx_arch_set(FXA_REV_RETURN,0,64);
            }
#endif
        }
        track_name();
    }
    {
        const char *const labels[][4]={{"1 RANDOM","2 FREEZE","3 RETURN","4 SNAP"},
            {"1 PLAY","2 DIR","3 NEXT","4 WAIT"},{"1 ARM","2 SPR BG","3 HOLD","4 RESET"},
            {"1 ARM","2 SPR ON","3 HOLD","4 RESET"},{"1 A 0%","2 50%","3 B 100%","4 MOTION"}};
        for(uint32_t b=0;b<NELEM(labels);b++) {
            int32_t x[4];assert(uxl_chorus_action_positions(labels[b],x));
            for(uint32_t i=1;i<4;i++)assert(x[i]>=x[i-1]+text_w(&AF_S,labels[b][i-1])+4);
            assert(x[3]+text_w(&AF_S,labels[b][3])<=236);
        }
        assert(!uxl_chorus_notice("SAVED"));
        assert(uxl_chorus_notice("SAVED / STOP TO COMMIT"));
        assert(uxl_chorus_notice("TOO LARGE: NOT SAVED"));
        /* Native metrics: all actual formatted values and the INTERACT
         * mark must clear the 30px dial, including endpoints. */
        assert(28+text_w(&AF_S,"RATE")+7<=79);
        assert(28+text_w(&AF_S,"DEPTH")+7<=79);
        for(uint32_t v=0;v<128u;v++) {
            char value[24];const char *unit;
            param_format(&GP[G_CRATE],(int16_t)v,value,&unit);
            if(unit&&*unit) {
                str_cpy(value+str_len(value)," ",sizeof value-str_len(value));
                str_cpy(value+str_len(value),unit,sizeof value-str_len(value));
            }
            assert(28+text_w(&AF_S,value)<=79);
            param_format(&GP[G_CDEPTH],(int16_t)v,value,&unit);
            if(unit&&*unit)str_cpy(value+str_len(value),unit,sizeof value-str_len(value));
            assert(28+text_w(&AF_S,value)<=79);
        }
    }
    chorus_dispatch();
#if FXA_SHM_PAGES && CARAVEL_UX_BUILD_FX_PLAY_STYLE && CARAVEL_STASIS2 && CARAVEL_STASIS_EXPAND && !FELUCCA_FM4
    setup_history();
#endif
    negative_painter_cues();
    strip_l2_geometry();
    puts("PASS native CHORUS body pixel parity, real momentary control and action widths");
    return 0;
}
