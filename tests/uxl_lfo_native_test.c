/* SPDX-License-Identifier: GPL-3.0-only */
/* Native Web firmware: the LFO LIVE pilot body (#48), PLAY only, on the real
 * handlers; read-only frame; no project save or publication. Also BUILD's
 * LFO / LFO SYNC source pages and the page strip (UI-17 corrections). */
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
static uint16_t body[171*240]; /* y28..198 */
static const uint8_t ID[4]={P_LRATE,P_LD_PIT,P_LD_FLT,P_LD_AMP};
static struct { uint8_t trk[sizeof trk]; int16_t g[G_COUNT]; uint32_t flash; uint8_t kb[sizeof kb_chn]; } before, after;
static void take(void *to)
{
    __typeof__(before) *s=to;
    memcpy(s->trk,trk,sizeof trk);memcpy(s->g,song.g,sizeof s->g);
    s->flash=web_flash_writes;memcpy(s->kb,kb_chn,sizeof s->kb);
}
static void context(void)
{
    ui.home=ui.menu=ui.confirm=ui.layer=0;ui.msg_t=0;ui.msg[0]=0;
    uxl.play=1;uxl.inter=uxl.pv=uxl.cap_view=uxl.lvl=0;
    uxl.hot_t=0;ui.hot_t=0;uxl.area=UXL_MOVE;uxl_group_set(UXL_MOVE,0);
    fm1_in.buttons=0;fm1_in.notes=0;
#if UXL_BUILD_PAGE_SETS
    memset(&play_sets, 0, sizeof play_sets);
    play_sets.active = 1u; play_sets.custom = 2u;
    memset(play_sets.mask[1], 255, sizeof play_sets.mask[1]);
#endif
}
static void draw(int force){if(force)ui.force=1;uxl_draw_play();}
static uxl_lfo_snap_t snap(void){uxl_lfo_snap_t s;memcpy(&s,&uxl_chorus_frame,sizeof s);return s;}
static uint32_t cycle_of(const uxl_lfo_snap_t *s){return (uint32_t)s->cycle[0]|(uint32_t)s->cycle[1]<<8;}
static void keep(void){memcpy(body,web_screen()+28*240,sizeof body);}
static int changed(void){return memcmp(body,web_screen()+28*240,sizeof body)!=0;}
/* the drawn frame: actual values, nothing written, no note, S&H generator untouched */
static void frame(void)
{
    context();take(&before);uint32_t seed=rng_state;draw(1);take(&after);
    assert(!memcmp(&before,&after,sizeof before)&&seed==rng_state);
    assert(uxl_chorus_frame_on==11u);
    uxl_lfo_snap_t s=snap();
    assert(s.rate==TSEL->p[P_LRATE]&&s.pit==TSEL->p[P_LD_PIT]&&s.flt==TSEL->p[P_LD_FLT]&&s.amp==TSEL->p[P_LD_AMP]);
    assert(s.shp==TSEL->p[P_LD_SHP]&&s.track==song.sel&&s.sync==TSEL->p[P_LSYNC]);
    assert(uxl_lfo_wave_of(&s)==(uint32_t)TSEL->p[P_LWAVE]&&uxl_lfo_uni(&s)==(uint32_t)TSEL->p[P_LPOL]);
}
/* The pixels themselves: K1..K4 tiles and the PIT / FLT / AMP rows against a
 * reference drawn from the explicitly named parameters, so that a swap in the
 * descriptor list, a gauge or a row cannot pass on the snapshot alone. */
static int same(const uint16_t *want,int x,int y,int w,int h)
{
    for(int r=y;r<y+h;r++)if(memcmp(want+r*240+x,web_screen()+r*240+x,(size_t)w*2))return 0;
    return 1;
}
static void bindings(void)
{
    static const uint8_t K[4]={P_LRATE,P_LD_PIT,P_LD_FLT,P_LD_AMP};
    static const int16_t V[4]={70,20,-33,90};
    static const char *const ROW[3]={"K2 PIT","K3 FLT","K4 AMP"};
    static uint16_t got[240*240],want[240*240];
    project_init_runtime();song.sel=0;
    for(uint32_t k=0;k<4u;k++)TSEL->p[K[k]]=V[k];
    context();draw(1);
    uxl_lfo_snap_t s=snap();
    memcpy(got,web_screen(),sizeof got);
    cv_begin(240,120,T_BG);cv_bg=T_BG;cv_oy=0;
    for(uint32_t k=0;k<4u;k++){
        char text[16];const char *unit;
        param_format(&TP[K[k]],V[k],text,&unit);
        if(unit&&*unit)str_cpy(text+str_len(text),unit,sizeof text-str_len(text));
        uxl_lfo_tile(k,&s,TP[K[k]].label,text);
        if(k==1u||k==2u){ /* the bipolar gauge again, from the named value */
            int32_t bx=((k&1u)?122:4+UXL_I)+114-UXL_I-32, y=k<2u?31:57;
            cv_rect(bx-1,y+9,33,12,T_BG);
            uxl_lfo_bar(bx,y,V[k],255);
        }
    }
    cv_blit(0,0);
    cv_begin(240,120,T_BG);cv_bg=T_BG;cv_oy=-120; /* rows lie in the lower strip */
    for(uint32_t r=0;r<3u;r++){
        int32_t y=UXL_LFO_ROW+(int32_t)r*UXL_LFO_ROW_H;
        cv_text(4+UXL_I,y,&AF_S,ROW[r],T_ACCENT);
        uxl_lfo_range(r,y,V[r+1u],0);
    }
    cv_oy=0;cv_blit(0,120);
    memcpy(want,web_screen(),sizeof want);
    memcpy((void*)web_screen(),got,sizeof got);
    for(uint32_t k=0;k<4u;k++)assert(same(want,(k&1u)?122:4+UXL_I,k<2u?31:57,114-UXL_I,22));   /* inset for the track rails (PLAY and BUILD alike) */
    assert(same(want,UXL_I?8:4,UXL_LFO_ROW+1,UXL_I?224:233,3*UXL_LFO_ROW_H));
}
/* The plotted shape is voice.c's, with its polarity step. */
static void waves(void)
{
    uint32_t n=0;
    project_init_runtime();song.sel=0;
    for(uint32_t wave=0;wave<4u;wave++)for(uint32_t pol=0;pol<2u;pol++){
        TSEL->p[P_LWAVE]=(int16_t)wave;TSEL->p[P_LPOL]=(int16_t)pol;TSEL->p[P_LSYNC]=0;TSEL->p[P_LRATE]=90;
        TSEL->lfo_ph=0;
        for(uint32_t i=0;i<400u;i++){
            track_lfo_tick(TSEL);
            assert(uxl_lfo_level(wave,pol,TSEL->lfo_ph,0)==TSEL->lfo_val);n++;
        }
    }
    printf("wave samples %u\n",n);
}
/* The cycle time against the DSP's own phase: blocks until the first wrap. */
static void cycles(void)
{
    uint32_t n=0;
    project_init_runtime();song.sel=1;
    for(uint32_t sync=0;sync<NELEM(N_LSYNC);sync++)
    for(uint32_t raw=0;raw<128u;raw+=(sync?127u:1u)){
        song.g[G_BPM]=120;song.g[G_CLOCK]=0;
        TSEL->p[P_LSYNC]=(int16_t)sync;TSEL->p[P_LRATE]=(int16_t)raw;
        uxl_lfo_snap_t s;context();uxl_lfo_snapshot(&s);
        TSEL->lfo_ph=0;uint32_t blocks=0,old;
        do{old=TSEL->lfo_ph;track_lfo_tick(TSEL);blocks++;}while(TSEL->lfo_ph>old&&blocks<10000000u);
        double dsp=(double)blocks*CTL*100.0/FS, shown=cycle_of(&s);
        if(shown<65535.0){
            double tol=1.5+dsp*0.01;
            if(!(shown-dsp<tol&&dsp-shown<tol)){printf("cycle sync %u raw %u shown %.1f dsp %.1f\n",sync,raw,shown,dsp);assert(0);}
        }
        n++;
    }
    printf("cycle cases %u\n",n);
}
/* Direct target numbers against voice.c's expressions at full-scale LFO. */
static void targets(void)
{
    char a[40],b[40];
    for(int32_t amt=-64;amt<=63;amt++){
        int32_t off=(32767*amt*3)>>15; /* 1/16 semitone */
        int32_t diff=(int32_t)uxl_lfo_pitch_tenths(amt)-(off<0?-off:off)*10/16;
        assert(diff>=-1&&diff<=1);
    }
    for(uint32_t amt=0;amt<=127u;amt++){
        int32_t gain=mulq15(32767,32767-mulq15(32767,(int32_t)amt*258));
        int32_t cut=(int32_t)(((32767-gain)*100+16384)/32767);
        int32_t diff=(int32_t)uxl_lfo_amp_percent(amt)-cut;
        assert(diff>=-1&&diff<=1);
    }
    char c[40],d[40];
    for(uint32_t row=0;row<3u;row++)for(uint32_t uni=0;uni<2u;uni++){
        uxl_lfo_effect(a,b,sizeof a,row,0,uni);assert(str_eq(a,"NO DIRECT")&&!b[0]);
        if(row<2u){uxl_lfo_effect(a,b,sizeof a,row,20,uni);uxl_lfo_effect(c,d,sizeof c,row,-20,uni);assert(!str_eq(a,c));}
    }
#define EFF(r,amt,uni,t,l) do{uxl_lfo_effect(a,b,sizeof a,r,amt,uni);assert(str_eq(a,t)&&str_eq(b,l));}while(0)
    EFF(0,63,0,"+11.8","-11.8ST");EFF(0,-64,1,"-12.0","0ST");EFF(1,-5,0,"CLOSE","OPEN");
    EFF(1,20,1,"OPEN","NONE");EFF(2,127,1,"-100%","FULL");EFF(2,64,0,"-50%","FULL");
#undef EFF
    /* range geometry: sign and attenuation, TOP / LOW ends, and the value column stays on the LCD */
    uint32_t n=0;
    for(uint32_t row=0;row<3u;row++)for(uint32_t uni=0;uni<2u;uni++)
    for(int32_t amt=row==2u?0:-64;amt<=(row==2u?127:63);amt++,n++){
        int32_t t,l,z;uxl_lfo_ends(row,amt,uni,&t,&l,&z);
        assert(t>=UXL_LFO_AX-UXL_LFO_AH&&t<=UXL_LFO_AX+UXL_LFO_AH&&l>=UXL_LFO_AX-UXL_LFO_AH&&l<=UXL_LFO_AX+UXL_LFO_AH);
        if(row==2u)assert(z==UXL_LFO_AX+UXL_LFO_AH&&l==z&&t<=l);
        else{assert(z==UXL_LFO_AX&&(amt>0?t>=z:t<=z));assert(uni?l==z:l-z==z-t);}
        if(amt){uxl_lfo_effect(a,b,sizeof a,row,amt,uni);
            assert(UXL_LFO_VX+9+text_w(&AF_S,a)+5+9+text_w(&AF_S,b)<=237);}
    }
    {int32_t t,l,z;uxl_lfo_ends(0,-64,0,&t,&l,&z);assert(t==UXL_LFO_AX-UXL_LFO_AH&&l==UXL_LFO_AX+UXL_LFO_AH);
     uxl_lfo_ends(2,127,0,&t,&l,&z);assert(t==UXL_LFO_AX-UXL_LFO_AH);}
    printf("range cases %u\n",n);
}
/* every wave, polarity, sync and target sign on the drawn frame; each repaints */
static void states(void)
{
    uint32_t n=0;
    project_init_runtime();song.sel=2;
    for(uint32_t wave=0;wave<5u;wave++)for(uint32_t pol=0;pol<2u;pol++)
    for(uint32_t sync=0;sync<2u;sync++)for(int32_t d=-64;d<=63;d+=(d<0?64:63)){
        TSEL->p[P_LWAVE]=(int16_t)wave;TSEL->p[P_LPOL]=(int16_t)pol;TSEL->p[P_LSYNC]=(int16_t)(sync*5u);
        /* all four direct amounts distinct, so a swapped slot shows */
        TSEL->p[P_LD_PIT]=(int16_t)d;TSEL->p[P_LD_FLT]=(int16_t)(-1-d);TSEL->p[P_LD_SHP]=(int16_t)(d/2+7);
        TSEL->p[P_LD_AMP]=(int16_t)(d<0?127:d+31);TSEL->p[P_LRATE]=(int16_t)(40+wave);
        TSEL->lfo_rnd=0x12345678u;
        frame();n++;
    }
    /* source fields alone must repaint through the signature */
    static const uint8_t F[]={P_LWAVE,P_LPOL,P_LSYNC,P_LD_SHP};
    for(uint32_t k=0;k<NELEM(F);k++){
        project_init_runtime();context();draw(1);keep();
        TSEL->p[F[k]]=(int16_t)(TSEL->p[F[k]]+1);draw(0);assert(changed());
    }
    project_init_runtime();TSEL->p[P_LSYNC]=5;context();song.g[G_BPM]=90;draw(1);keep();
    uint32_t c=cycle_of((const uxl_lfo_snap_t*)&uxl_chorus_frame);
    song.g[G_BPM]=180;draw(0);assert(changed()&&cycle_of((const uxl_lfo_snap_t*)&uxl_chorus_frame)<c);
    printf("drawn states %u\n",n);
}
static void notes_line(void)
{
    char s[40];uxl_lfo_snap_t v;
    project_init_runtime();context();
#define NOTE(x) do{uxl_lfo_snapshot(&v);uxl_lfo_note(&v,s,sizeof s);if(!str_eq(s,x)){printf("note '%s' want '%s'\n",s,x);assert(0);}}while(0)
    NOTE("SETTINGS PREVIEW, NOT LIVE");
    TSEL->p[P_LFADE]=40;NOTE("FADE IN: NEW PHRASE");
    TSEL->p[P_M1SRC]=MS_LFO;TSEL->p[P_M1DST]=MD_CUT;TSEL->p[P_M1AMT]=0;NOTE("FADE IN: NEW PHRASE");
    TSEL->p[P_M1AMT]=20;NOTE("MORE VIA MATRIX, SEE MOD");
    TSEL->p[P_M1SRC]=MS_VEL;TSEL->p[P_M1DST]=MD_DEPTH;NOTE("MATRIX SCALES LFO DEPTH");
    TSEL->p[P_M1DST]=MD_RATE;NOTE("MATRIX ALSO MOVES RATE");
    TSEL->p[P_LSYNC]=5;NOTE("SYNC 1/4: RATE NOT USED");
    TSEL->p[P_LSYNC]=0;TSEL->p[P_M1SRC]=0;TSEL->p[P_LFADE]=0;
    uxl_lfo_snapshot(&v);v.live[1]=(uint8_t)(v.pit+64);uxl_lfo_note(&v,s,sizeof s);assert(str_eq(s,"SETTINGS PREVIEW, NOT LIVE"));
    v.live[1]=3;uxl_lfo_note(&v,s,sizeof s);assert(str_eq(s,"SPRING: PICTURE = SET VALUES"));
#undef NOTE
}
/* The panel dispatcher: K1..K4 change only their own parameter of the selected
 * track and set HOT; with SYNC K1 still stores RATE. MOMENTARY restores. */
static void handlers(void)
{
    static int16_t p[NTRK][P_COUNT],g[G_COUNT];
    for(uint32_t sync=0;sync<2u;sync++){
        seq_stop();project_init_runtime();memset(&uxl,0,sizeof uxl);
        web_buttons(0);web_keys(0);ml_off();context();ui_input();
        pl_committed.profile=PL_FULL;song.sel=1;TSEL->p[P_LSYNC]=(int16_t)(sync*5u);
        for(uint32_t k=0;k<4u;k++)TSEL->p[ID[k]]=k==1u||k==2u?0:60;
        for(uint32_t k=0;k<4u;k++){
            context();draw(1);keep();
            int16_t was=TSEL->p[ID[k]];
            memcpy(g,song.g,sizeof g);for(uint32_t t=0;t<NTRK;t++)memcpy(p[t],trk[t].p,sizeof p[t]);
            uint32_t flash=web_flash_writes;
            web_enc(EN_K1+k,4);ui_input();
            assert(TSEL->p[ID[k]]>was);
            p[1][ID[k]]=TSEL->p[ID[k]];
            assert(!memcmp(g,song.g,sizeof g));
            for(uint32_t t=0;t<NTRK;t++){assert(!memcmp(p[t],trk[t].p,sizeof p[t]));assert(!trk[t].nheld);}
            assert(web_flash_writes==flash&&uxl.hot_t&&uxl.hot_k==k);
            draw(0);
            assert(uxl_chorus_frame_on==11u&&snap().hot==k&&changed());
            TSEL->p[ID[k]]=was;
        }
    }
    for(uint32_t k=0;k<4u;k++){
        context();draw(1);
        int16_t was=TSEL->p[ID[k]];
        fm1_in.buttons=1u<<panel.btn[B_LFO];draw(1);
        uxl_knob(k,1);
        assert(uxl.mom&&TSEL->p[ID[k]]!=was);
        draw(1);assert(uxl_chorus_frame_on==11u);
        fm1_in.buttons=0;uxl_mom_poll();assert(TSEL->p[ID[k]]==was&&!uxl.mom);
    }
}
static void overlays(void)
{
    seq_stop();project_init_runtime();memset(&uxl,0,sizeof uxl);context();
    uxl.pv=1;assert(uxl_compact_play_body()!=11u);uxl.pv=0;
    uxl.lvl=1;assert(uxl_compact_play_body()!=11u);uxl.lvl=0;
    uxl.cap_view=1;assert(uxl_compact_play_body()!=11u);uxl.cap_view=0;
    assert(uxl_compact_play_body()==11u);
    for(uint32_t g=1;g<uxl_area_ng(UXL_MOVE);g++){uxl_group_set(UXL_MOVE,g);assert(uxl_compact_play_body()!=11u);}
    /* no BUILD page takes the LIVE body (SOURCE, SYNC and DEST keep theirs) */
    for(uint32_t i=0;i<NPAGES;i++)assert(uxl_compact_page(&PAGES[i])!=11u);
    context();draw(1);keep();
    static uint16_t full[240*240];memcpy(full,web_screen(),sizeof full);
    str_cpy(ui.msg,"TEST MESSAGE",sizeof ui.msg);ui.msg_t=50;draw(0);
    assert(memcmp(full+UXL_CHO_MESSAGE_Y*240,web_screen()+UXL_CHO_MESSAGE_Y*240,14*240*2));
    assert(!changed());
    ui.msg_t=0;
}
/* RR3-03 preparation: characterise the PLAY MOVE order and the SELECT
 * direction to LFO DEST, with and without it in the profile. Not the pilot
 * acceptance: LFO DEST is the only filterable MOVE entry and comes last, so no
 * hidden page can lie between start and goal in this family. */
static void navigation(void)
{
    for(uint32_t with=0;with<2u;with++){
        seq_stop();project_init_runtime();memset(&uxl,0,sizeof uxl);web_buttons(0);web_keys(0);ml_off();context();
        pl_committed.profile=PL_CUSTOM;memset(pl_committed.mask,0,sizeof pl_committed.mask);
        pl_set_slot(&pl_committed,PL_LFO_DEST,(int)with);
        ui_input();context();draw(1);
        uint32_t n=uxl_view_ng(UXL_MOVE),dest=0;
        printf("RR3-03 profile CUSTOM lfo_dest=%u order:",with);
        for(uint32_t i=0;i<n;i++){
            uint32_t g=uxl_view_at(UXL_MOVE,i);
            const uxl_shared_t *d=uxl_shared_for_group(UXL_MOVE,g);
            printf(" %s",d?d->title:UXL_AREA[UXL_MOVE].g[g].name);
            if(d&&d->id==UXL_SHARED_LFO_DEST)dest=i;
        }
        puts("");
        assert(uxl_view_pos(UXL_MOVE,uxl_group_now())==0u);
#if UXL_BUILD_PAGE_SETS
        assert(dest != 0u);
#else
        assert((dest != 0u) == with);
#endif
        static int16_t p[NTRK][P_COUNT];for(uint32_t t=0;t<NTRK;t++)memcpy(p[t],trk[t].p,sizeof p[t]);
        uint32_t flash=web_flash_writes,steps=0;
        web_enc(EN_SELECT,-1);ui_input();
        printf("RR3-03   SELECT -1 from LIVE: position %u\n",uxl_view_pos(UXL_MOVE,uxl_group_now()));
        context();
        for(uint32_t i=1;i<n;i++){web_enc(EN_SELECT,1);ui_input();steps++;
            printf("RR3-03   SELECT +1: area %u position %u\n",uxl.area,uxl_view_pos(uxl.area,uxl_group_now()));}
        for(uint32_t t=0;t<NTRK;t++){assert(!memcmp(p[t],trk[t].p,sizeof p[t]));assert(!trk[t].nheld);}
        assert(web_flash_writes==flash);
    }
    pl_committed.profile=PL_FULL;
}
/* UI-17 U1: a faster LFO draws more cycles; the count grows with the cycle
 * rate in force (RATE or SYNC); S&H keeps its four example steps. */
static uint32_t span_of(const uxl_lfo_snap_t *s){return (uint32_t)s->span[0]|(uint32_t)s->span[1]<<8;}
static uint16_t lcd_colour(uint16_t c)  /* a palette colour as the LCD buffer holds it */
{
    cv_begin(1,1,c);cv_blit(0,239);return web_screen()[239*240];
}
static uint32_t crossings(uint16_t ink)  /* dips below zero followed by a rise above it, in the drawn trace */
{
    uint32_t n=0,below=0;
    const int zero=(UXL_LFO_TOP+UXL_LFO_BOT)/2;
    for(int x=UXL_LFO_X0+1;x<=UXL_LFO_X0+UXL_LFO_W;x++){
        int hi=0,lo=0;
        for(int y=UXL_LFO_TOP+1;y<zero-8;y++)hi+=web_screen()[y*240+x]==ink;
        for(int y=zero+9;y<UXL_LFO_BOT;y++)lo+=web_screen()[y*240+x]==ink;
        if(lo)below=1;
        if(hi&&below){n++;below=0;}
    }
    return n;
}
static uint16_t plot_px[47*240];
static void plot_keep(void){memcpy(plot_px,web_screen()+103*240,sizeof plot_px);}
static int plot_same(void){return !memcmp(plot_px,web_screen()+103*240,sizeof plot_px);}
static void rate_visible(void)
{
    project_init_runtime();song.sel=0;context();
    uint32_t last=0,first=0,seen=0,rises[3];
    for(uint32_t raw=0;raw<128u;raw++){
        TSEL->p[P_LRATE]=(int16_t)raw;uxl_lfo_snap_t s;uxl_lfo_snapshot(&s);
        uint32_t q=span_of(&s);
        assert(q>=last&&q>=64u);if(!raw)first=q;seen+=q!=last;last=q;
    }
    printf("cycles shown Q8: %u .. %u, %u steps\n",first,last,seen);
    assert(first>=100u&&first<=130u&&last>=3100u&&last<=3300u&&seen>100u);
    /* the drawn trace, not only the field */
    static const uint8_t R[3]={60,90,127};
    uint16_t ink=lcd_colour(T_ACCENT);
    for(uint32_t k=0;k<3u;k++){
        TSEL->p[P_LWAVE]=0;TSEL->p[P_LRATE]=R[k];context();draw(1);
        uxl_lfo_snap_t s=snap();
        rises[k]=crossings(ink);
        uint32_t want=span_of(&s)>>8;
        assert(rises[k]+1u>=want&&rises[k]<=want+1u);
    }
    assert(rises[0]<rises[1]&&rises[1]<rises[2]);
    /* a RATE step repaints the curve without ui.force */
    TSEL->p[P_LRATE]=60;context();draw(1);plot_keep();TSEL->p[P_LRATE]=75;draw(0);assert(!plot_same());
    /* SYNC: shorter note values show more cycles */
    TSEL->p[P_LSYNC]=1;uxl_lfo_snap_t a,b;uxl_lfo_snapshot(&a);
    TSEL->p[P_LSYNC]=(int16_t)(NELEM(N_LSYNC)-1u);uxl_lfo_snapshot(&b);
    assert(cycle_of(&a)!=cycle_of(&b)&&(cycle_of(&a)>cycle_of(&b))==(span_of(&a)<span_of(&b)));
    /* S&H: the four example steps at any rate */
    TSEL->p[P_LSYNC]=0;TSEL->p[P_LWAVE]=4;TSEL->p[P_LRATE]=20;context();draw(1);plot_keep();
    TSEL->p[P_LRATE]=120;draw(0);
    /* y103 still belongs to the descenders of the s/CYCLE line, which does change */
    assert(!memcmp(plot_px+240,web_screen()+104*240,sizeof plot_px-480));
}
/* The strip as drawn from explicitly named pages: name[i] for position i. */
static uint16_t strip_px[UXL_STRIP_H*240];
static int strip_is(int y,const char *const full[],const char *const shortn[],uint32_t n,uint32_t at)
{
    static uint16_t got[240*240];
    const char *name[UXL_STRIP_NAMES];
    for(int i=0;i<UXL_STRIP_NAMES;i++){int p=(int)at+i-UXL_STRIP_AT;
        name[i]=p<0||p>=(int)n?"":i==UXL_STRIP_AT?full[p]:shortn[p];}
    memcpy(got,web_screen(),sizeof got);
    cv_begin(240,UXL_STRIP_H,T_BG);cv_bg=T_BG;cv_oy=-y;
    uxl_strip_paint(y,name,n,at);
    cv_oy=0;cv_blit(0,y);
    memcpy(strip_px,web_screen()+y*240,sizeof strip_px);
    memcpy((void*)web_screen(),got,sizeof got);
    if(getenv("DBG")&&memcmp(strip_px,web_screen()+y*240,sizeof strip_px)){int c=0;for(int i=0;i<UXL_STRIP_H*240&&c<8;i++)if(strip_px[i]!=web_screen()[y*240+i]){fprintf(stderr,"diff x%d y%d\n",i%240,y+i/240);c++;}}
    return !memcmp(strip_px,web_screen()+y*240,sizeof strip_px);
}
/* Independent of the painter: the one inverted tab, as its first column and
 * width on the strip's second row (frames are T_LINE, not T_TEXT). */
static void strip_filled(int y,int *x0,int *w)
{
    uint16_t ink=lcd_colour(T_TEXT);   /* row 239 only; drawn again by the next frame */
    const uint16_t *r=web_screen()+(y+1)*240;
    int best=0,start=-1,run=0;*x0=0;
    for(int x=UXL_STRIP_X;x<235;x++){
        run=r[x]==ink?run+1:0;
        if(run==1)start=x;
        if(run>best){best=run;*x0=start;}
    }
    *w=best;
}
/* The action row ends above y212, the strip's frames and fill reach it. */
static int row_212_blank(void)
{
    const uint16_t *r=web_screen()+(UXL_STRIP_Y+UXL_STRIP_H-1)*240;
    for(int x=1;x<240;x++)if(r[x]!=r[0])return 0;
    return 1;
}
static int head_empty(int x0,int x1)     /* header columns with a single colour */
{
    const uint16_t *s=web_screen();
    for(int y=4;y<22;y++)for(int x=x0;x<x1;x++)if(s[y*240+x]!=s[y*240+x0])return 0;
    return 1;
}
/* UI-17 U4: PLAY's strip names exactly the pages SELECT turns through; the
 * header then names no page. */
static void play_strip(void)
{
    static const char *const MOVE[]={"LFO LIVE","RANDOM","JOURNEY","ELASTIC","SPRINGS","PAIR","LFO DEST","LFO SOURCE","LFO SYNC","LFO2","LFO2 SYNC","MOD"};
    static const char *const MOVES[]={"LFO","RANDOM","JOURNEY","ELASTIC","SPRINGS","PAIR","DEST","SRC","SYNC","LFO2","SYNC2","MOD"};
    static const char *const SHAPE[2]={"ENV","MACRO 1-4"};
    static const char *const SHAPES[2]={"ENV","MAC 1-4"};   /* (guess test 2026-12-18: MACRO 1-4, short MAC 1-4) */
    seq_stop();project_init_runtime();memset(&uxl,0,sizeof uxl);web_buttons(0);web_keys(0);ml_off();context();
    pl_committed.profile=PL_FULL;ui_input();context();
    assert(uxl_view_ng(UXL_MOVE)==NELEM(MOVE));
    for(uint32_t p=0;p<NELEM(MOVE);p++){uint32_t g=uxl_view_at(UXL_MOVE,p);
        assert(str_eq(uxl_strip_play_name(UXL_MOVE,g,1),MOVE[p])&&str_eq(uxl_strip_play_name(UXL_MOVE,g,0),MOVES[p]));}
    int x0,w;
    draw(1);assert(strip_is(UXL_STRIP_Y,MOVE,MOVES,NELEM(MOVE),0)&&!row_212_blank());
#if UXL_SPACE_PLAY_B
    assert(!head_empty(104,174));   /* set pills */
#else
    assert(head_empty(80,175));
#endif
    strip_filled(UXL_STRIP_Y,&x0,&w);assert(x0==UXL_STRIP_X&&w>=text_w(&AF_S,"LFO LIVE"));
    /* LFO held: the row is the action bank's and the header names the page again */
    fm1_in.buttons=1u<<panel.btn[B_LFO];draw(0);
    assert(!strip_is(UXL_STRIP_Y,MOVE,MOVES,NELEM(MOVE),0)&&row_212_blank());
#if !UXL_SPACE_PLAY_B
    assert(!head_empty(80,175));
#endif
    fm1_in.buttons=0;uxl_mom_poll();draw(0);
    assert(strip_is(UXL_STRIP_Y,MOVE,MOVES,NELEM(MOVE),0));
#if !UXL_SPACE_PLAY_B
    assert(head_empty(80,175));
#endif
    /* SHAPE: two pages, one SELECT detent each way */
    static int16_t p[NTRK][P_COUNT];for(uint32_t t=0;t<NTRK;t++)memcpy(p[t],trk[t].p,sizeof p[t]);
    uxl.area=UXL_SHAPE;uxl_group_set(UXL_SHAPE,0);draw(1);
    assert(strip_is(UXL_STRIP_Y,SHAPE,SHAPES,2,0));
    web_enc(EN_SELECT,1);ui_input();assert(uxl_view_pos(UXL_SHAPE,uxl_group_now())==1u);
    web_enc(EN_SELECT,-1);ui_input();context();uxl.area=UXL_SHAPE;uxl_group_set(UXL_SHAPE,0);draw(0);
    assert(strip_is(UXL_STRIP_Y,SHAPE,SHAPES,2,0));
#if CARAVEL_FX_ARCH_V2
    /* SPACE: SENDS shows DELAY and one detent per tab reaches it */
    song.g[G_RTYPE]=FX_DELAY;uxl.area=UXL_SPACE;uxl_group_set(UXL_SPACE,0);draw(1);
    static const char *full[16],*shortn[16];uint32_t n=uxl_view_ng(UXL_SPACE),dly=0;
    for(uint32_t i=0;i<n;i++){uint32_t g=uxl_view_at(UXL_SPACE,i);
        full[i]=uxl_strip_play_name(UXL_SPACE,g,1);shortn[i]=uxl_strip_play_name(UXL_SPACE,g,0);
        if(str_eq(full[i],"DELAY"))dly=i;}
    assert(str_eq(full[0],"SENDS")&&str_eq(full[1],"FX MODE")&&dly==2u);
    assert(strip_is(UXL_STRIP_Y,full,shortn,n,0));
    web_enc(EN_SELECT,(int)dly);ui_input();context();uxl.area=UXL_SPACE;draw(1);
    assert(uxl_view_pos(UXL_SPACE,uxl_group_now())==dly&&uxl_chorus_frame_on==3u&&strip_is(UXL_STRIP_Y,full,shortn,n,dly));
    strip_filled(UXL_STRIP_Y,&x0,&w);assert(x0>UXL_STRIP_X+20);
#endif
    for(uint32_t t=0;t<NTRK;t++){assert(!memcmp(p[t],trk[t].p,sizeof p[t]));assert(!trk[t].nheld);}
}
/* UI-17 U2: BUILD LFO and LFO SYNC draw the source with their own four knobs. */
static void build_draw(int force){if(force)ui.force=1;assert(uxl_ring_page());uxl_ring_build();}
static uint32_t page_of(const char *title){uint32_t p;for(p=0;p<NPAGES;p++)if(str_eq(PAGES[p].title,title))return p;assert(0);return 0;}
static void build_enter(uint32_t page)
{
    ui.home=ui.menu=ui.confirm=ui.layer=0;ui.msg_t=0;ui.msg[0]=0;ui.hot_t=0;ui.help_t=0;
    uxl.play=0;uxl.inter=0;fm1_in.buttons=0;fm1_in.notes=0;ui.page=(uint8_t)page;
}
static uint16_t src_px[88*240];                       /* y96..183: bracket, plot, FADE */
static void src_keep(void){memcpy(src_px,web_screen()+96*240,sizeof src_px);}
static int src_same(void){return !memcmp(src_px,web_screen()+96*240,sizeof src_px);}
static void build_pages(void)
{
    static const uint8_t ID[4]={P_LRATE,P_LWAVE,P_LPHASE,P_LFADE};
    seq_stop();project_init_runtime();memset(&uxl,0,sizeof uxl);web_buttons(0);web_keys(0);ml_off();context();
    pl_committed.profile=PL_FULL;song.sel=1;
    uint32_t src=page_of("LFO"),syn=page_of("LFO SYNC");
    assert(uxl_compact_page(&PAGES[src])==12u&&uxl_compact_page(&PAGES[syn])==13u);
    const uint32_t src2=page_of("LFO2"),syn2=page_of("LFO2 SYNC");
    assert(uxl_compact_page(&PAGES[src2])==14u&&uxl_compact_page(&PAGES[syn2])==15u);
    const uint32_t dest=page_of("LFO DEST");assert(uxl_compact_page(&PAGES[dest])==16u);
    const uint32_t mod=page_of("MOD");assert(uxl_compact_page(&PAGES[mod])==18u);
    for(uint32_t i=0;i<NPAGES;i++)if(i!=src&&i!=syn&&i!=src2&&i!=syn2&&i!=dest&&i!=mod){
        const uint32_t body=uxl_compact_page(&PAGES[i]);
        /* Preserve the independently accepted SPACE INSERT exception on
         * later combined trees; do not allow arbitrary non-MOVE bodies. */
        assert(body<12u||(PAGES[i].graph==GR_INS&&
               ((PAGES[i].id[0]==P_ITYPE&&body==19u)||(PAGES[i].id[0]==P_IA&&body==20u)))||
               (body==21u&&str_eq(PAGES[i].title,"SETUP")));   /* SPACE SETUP: corner cards around the dial */
    }
    TSEL->p[P_LRATE]=70;TSEL->p[P_LPHASE]=30;TSEL->p[P_LFADE]=40;TSEL->p[P_LWAVE]=2;
    build_enter(src);take(&before);uint32_t seed=rng_state;build_draw(1);take(&after);
    assert(!memcmp(&before,&after,sizeof before)&&seed==rng_state&&uxl_chorus_frame_on==12u);
    uxl_lfo_snap_t s=snap();
    assert(s.rate==70&&s.phase==30&&s.fade==40&&uxl_lfo_wave_of(&s)==2u&&s.track==1u);
    /* every one of the four changes the picture, without ui.force */
    for(uint32_t k=0;k<4u;k++){
        int16_t was=TSEL->p[ID[k]];build_draw(1);src_keep();
        TSEL->p[ID[k]]=(int16_t)(k==1u?0:was+20);build_draw(0);assert(!src_same());
        TSEL->p[ID[k]]=was;build_draw(0);assert(src_same());
    }
    /* FREE: PHS does not act; SYNC: RATE does not act */
    TSEL->p[P_LTRIG]=1;build_draw(1);src_keep();TSEL->p[P_LPHASE]=90;build_draw(0);assert(src_same());
    TSEL->p[P_LTRIG]=0;TSEL->p[P_LSYNC]=5;build_draw(1);src_keep();TSEL->p[P_LRATE]=110;build_draw(0);assert(src_same());
    TSEL->p[P_LSYNC]=0;TSEL->p[P_LRATE]=70;TSEL->p[P_LPHASE]=30;
    /* SYNC page: its three fields reach the picture */
    static const uint8_t SID[3]={P_LSYNC,P_LTRIG,P_LPOL};
    for(uint32_t k=0;k<3u;k++){
        int16_t was=TSEL->p[SID[k]];build_enter(syn);build_draw(1);assert(uxl_chorus_frame_on==13u);src_keep();
        TSEL->p[SID[k]]=(int16_t)(k?1:3);build_draw(0);assert(!src_same());
        TSEL->p[SID[k]]=was;
    }
    /* the panel's knobs write only their own parameter */
    static int16_t p[NTRK][P_COUNT],g[G_COUNT];
    for(uint32_t pg=0;pg<2u;pg++)for(uint32_t k=0;k<4u;k++){
        int has=!(pg&&k==3u);
        uint32_t id=pg?SID[k<3u?k:0u]:ID[k];
        for(uint32_t i=0;i<3u;i++)TSEL->p[SID[i]]=0;
        for(uint32_t i=0;i<4u;i++)TSEL->p[ID[i]]=i==1u?1:50;
        build_enter(pg?syn:src);ui_input();build_draw(1);src_keep();
        memcpy(g,song.g,sizeof g);for(uint32_t t=0;t<NTRK;t++)memcpy(p[t],trk[t].p,sizeof p[t]);
        uint32_t flash=web_flash_writes;
        web_enc(EN_K1+k,pg?1:(k==1u?1:8));ui_input();
        if(has){assert(TSEL->p[id]!=p[1][id]);p[1][id]=TSEL->p[id];}
        assert(!memcmp(g,song.g,sizeof g));
        for(uint32_t t=0;t<NTRK;t++){assert(!memcmp(p[t],trk[t].p,sizeof p[t]));assert(!trk[t].nheld);}
        assert(web_flash_writes==flash);
        build_draw(0);
        if(has)assert(snap().hot==k&&!src_same());
    }
    /* the strip: the LFO family in SELECT's order, in place of the LFO | LFO SYNC tabs */
    project_init_runtime();song.sel=0;build_enter(src);ui_input();build_draw(1);
    static const char *full[16],*shortn[16];
    const char *name[UXL_STRIP_NAMES];uint32_t at=0,n=uxl_strip_build_names(name,&at);
    assert(n>=6u&&at==0u&&str_eq(name[UXL_STRIP_AT],"LFO")&&str_eq(name[UXL_STRIP_AT+1],"SYNC")&&
           str_eq(name[UXL_STRIP_AT+2],"LFO2")&&str_eq(name[UXL_STRIP_AT+3],"SYNC2"));
    full[0]="LFO";shortn[0]="LFO";full[1]="LFO SYNC";shortn[1]="SYNC";full[2]="LFO2";shortn[2]="LFO2";
    full[3]="LFO2 SYNC";shortn[3]="SYNC2";full[4]="LFO DEST";shortn[4]="DEST";full[5]="MOD";shortn[5]="MOD";
    for(uint32_t i=6;i<n;i++){full[i]=shortn[i]=name[0];}
    assert(uxl_strip_build_y()==UXL_STRIP_Y&&strip_is(UXL_STRIP_Y,full,shortn,n,0));
    int x0,w,first;strip_filled(UXL_STRIP_Y,&first,&w);assert(first==UXL_STRIP_X);
    web_enc(EN_SELECT,1);ui_input();assert(ui.page==syn);build_draw(0);
    assert(uxl_chorus_frame_on==13u&&uxl_strip_build_names(name,&at)==n&&at==1u&&str_eq(name[UXL_STRIP_AT],"LFO SYNC"));
    strip_filled(UXL_STRIP_Y,&x0,&w);assert(x0>first&&w>=text_w(&AF_S,"LFO SYNC"));
    web_enc(EN_SELECT,-1);ui_input();assert(ui.page==src);build_draw(0);
}
/* Every BUILD family: the strip's list is what SELECT really turns through,
 * its place follows each detent; ring pages carry it in the tabs' row and drop
 * the title and the counter, a HELP line over the strip brings the title back;
 * pages with other content at the bottom keep their header. */
static void build_everywhere(void)
{
    uint32_t checked=0,ring=0,compact=0,none=0;
    for(uint32_t rtype=2;rtype<=4;rtype++)
    for(uint32_t start=0;start<NPAGES;start++){
        seq_stop();project_init_runtime();memset(&uxl,0,sizeof uxl);web_buttons(0);web_keys(0);ml_off();context();
        pl_committed.profile=PL_FULL;song.sel=0;song.g[G_RTYPE]=(int16_t)rtype;
        if(!page_visible(start))continue;
        build_enter(start);ui_input();
        if(ui.page!=start||!uxl_ring_page())continue;
        const char *name[UXL_STRIP_NAMES];uint32_t at=0,n=uxl_strip_build_names(name,&at);
        int32_t y=uxl_strip_build_y();
#if UXL_SPACE_PLAY_B
        assert((at<n)==(y!=0));
#else
        assert((n>=2u&&at<n)==(y!=0));
#endif
        if(!y){none++;continue;}
        if(y==UXL_STRIP_Y)compact++;else ring++;
        static int16_t p[NTRK][P_COUNT],g[G_COUNT];memcpy(g,song.g,sizeof g);
        for(uint32_t t=0;t<NTRK;t++)memcpy(p[t],trk[t].p,sizeof p[t]);
        uint32_t flash=web_flash_writes;
        for(int dir=-1;dir<=1;dir+=2){
            if(dir<0?at==0u:at+1u>=n)continue;
            web_enc(EN_SELECT,dir);ui_input();
            const char *now[UXL_STRIP_NAMES];uint32_t a2=0,n2=uxl_strip_build_names(now,&a2);
            if(n2!=n||a2!=(uint32_t)((int)at+dir)){printf("strip %s rtype %u dir %d: %u/%u -> %u/%u\n",
                PAGES[start].title,rtype,dir,at,n,a2,n2);assert(0);}
            web_enc(EN_SELECT,-dir);ui_input();checked++;
        }
        assert(!memcmp(g,song.g,sizeof g)&&web_flash_writes==flash);
        for(uint32_t t=0;t<NTRK;t++)assert(!memcmp(p[t],trk[t].p,sizeof p[t]));
    }
    printf("strip detents %u, pages ring %u compact %u single %u\n",checked,ring,compact,none);
    assert(checked>60u&&ring>20u&&compact>10u);
    /* HARM steps through logical views: walk the whole round in every role */
    for(uint32_t csrc=0;csrc<2u;csrc++)for(uint32_t chrd=0;chrd<=CH_BUS;chrd++)for(uint32_t follow=0;follow<2u;follow++){
        seq_stop();project_init_runtime();memset(&uxl,0,sizeof uxl);web_buttons(0);web_keys(0);ml_off();context();
        pl_committed.profile=PL_FULL;song.sel=0;
        TSEL->p[P_CSRC]=(int16_t)csrc;TSEL->p[P_CHRD]=(int16_t)chrd;harmony_follow[0]=(uint8_t)follow;
        uint32_t first=NPAGES;
        for(uint32_t i=0;i<NPAGES;i++)if(PAGES[i].fam==FAM_SCL&&PAGES[i].graph==GR_LINK){first=i;break;}
        assert(first<NPAGES);build_enter(first);link_setup_row=0;ui_input();
        const char *name[UXL_STRIP_NAMES];uint32_t at=0,n=uxl_strip_build_names(name,&at);
        assert(n>=3u&&at==0u&&uxl_strip_build_y()==(UXL_SPACE_PLAY_B?UXL_STRIP_PLAY_Y:UXL_STRIP_RING_Y));
        for(uint32_t k=1;k<n;k++){
            web_enc(EN_SELECT,1);ui_input();
            uint32_t n2=uxl_strip_build_names(name,&at);
            assert(n2==n&&at==k&&uxl_ring_page());
        }
        web_enc(EN_SELECT,1);ui_input();assert(uxl_strip_build_names(name,&at)==n&&at==n-1u);   /* no wrap */
    }
    /* header and tabs on one ring page, and HELP over it */
    seq_stop();project_init_runtime();memset(&uxl,0,sizeof uxl);context();pl_committed.profile=PL_FULL;
    uint32_t ring_page=page_of("ENV DEST");
    build_enter(ring_page);ui_prefs|=PREF_ANIM_OFF;menu_put(MI_HELP,0);ui.help_t=0;
    ui.force=1;ui_draw();ui.force=1;ui_draw();
    assert(uxl_strip_build_y()==(UXL_SPACE_PLAY_B?UXL_STRIP_PLAY_Y:UXL_STRIP_RING_Y)&&uxl_strip_build_names_page());
    static uint16_t head[28*240];memcpy(head,web_screen(),sizeof head);
    int x0,w;strip_filled(UXL_STRIP_RING_Y,&x0,&w);assert(w>0);
#if !UXL_SPACE_PLAY_B
    assert(head_empty(170,240));
#endif
    menu_put(MI_HELP,1);help_start();ui.force=1;ui_draw();ui.force=1;ui_draw();
    assert(!uxl_strip_build_names_page()&&!head_empty(170,240)&&memcmp(head,web_screen(),sizeof head));
    menu_put(MI_HELP,0);ui.help_t=0;ui.force=1;ui_draw();ui.force=1;ui_draw();
#if UXL_SPACE_PLAY_B
    assert(!memcmp(head,web_screen(),sizeof head));
#else
    assert(head_empty(170,240));
#endif
    /* pages that would collide keep title and layout */
    static const char *const KEEP[]={
#if !UXL_SPACE_PLAY_B
        "MACRO 1-4",
#endif
        "STEP","RANDOM","SPRING","PAIR"};   /* deferred to their ports */
    for(uint32_t i=0;i<NELEM(KEEP);i++){
        build_enter(page_of(KEEP[i]));assert(!uxl_ring_page()&&!uxl_strip_build_y());
        ui.force=1;ui_draw();ui.force=1;ui_draw();assert(!head_empty(150,240));
    }
}
/* Review MEDIUM 1: wherever a title is dropped, the highlighted tab is the
 * shown page. The expectation comes from the page itself, not from the list. */
static const char *shown_name(void)
{
    const page_t *pg=cur_page();
    if(pg->fam==FAM_SCL){
        static const char *const H[3]={"GLOBAL HARMONY","HARMONY CHORDS","HARMONY DURATION"};
        return pg->graph==GR_LINK?(link_setup_row?"RETRIG":"HARM"):pg->graph==GR_SCALE?"KEY":
               pg->graph==GR_CHORD?(chord_ext_row?"EXT DETAILS":"CHORD SHAPE"):H[clamp(harmony_edit_dur,0,2)];
    }
    uint8_t body=uxl_compact_page(pg);
    return body?uxl_compact_name(body):pg->title;
}
static int tab_is_page(const char *what,uint32_t rtype)
{
    ui.msg_t=0;ui.msg[0]=0;ui.help_t=0;ui.force=1;ui_draw();ui.force=1;ui_draw();ui.msg_t=0;ui.force=1;ui_draw();
    if(!uxl_ring_page())return 1;
    const char *name[UXL_STRIP_NAMES];uint32_t at=0;(void)uxl_strip_build_names(name,&at);
    int ok=uxl_strip_build_y()?str_eq(name[UXL_STRIP_AT],shown_name()):
           (uxl_compact_page(cur_page())?!head_empty(40,240):!head_empty(150,240));
    if(!ok)printf("tab/page mismatch: %s: page %s rtype %u strip_y %d tab '%s' want '%s'\n",what,cur_page()->title,
                  (unsigned)rtype,(int)uxl_strip_build_y(),name[UXL_STRIP_AT],shown_name());
    return ok;
}
static void strip_fresh(uint32_t rtype)
{
    seq_stop();project_init_runtime();memset(&uxl,0,sizeof uxl);web_buttons(0);web_keys(0);ml_off();context();
    pl_committed.profile=PL_FULL;song.sel=0;song.g[G_RTYPE]=(int16_t)rtype;ui_prefs|=PREF_ANIM_OFF;menu_put(MI_HELP,0);
    link_setup_row=0;chord_ext_row=0;harmony_edit_dur=0;harmony_follow[0]=0;
}
static void current_tab(void)
{
    uint32_t bad=0,n=0;
    /* CHORD page, K1 from DIA3 to BUS through the real handler, own and FOLLOW */
    uint32_t chordpg=NPAGES;
    for(uint32_t i=0;i<NPAGES;i++)if(PAGES[i].fam==FAM_SCL&&PAGES[i].graph==GR_CHORD){chordpg=i;break;}
    assert(chordpg<NPAGES);
    for(uint32_t follow=0;follow<2u;follow++){
        strip_fresh(2);harmony_follow[0]=(uint8_t)follow;TSEL->p[P_CHRD]=CH_DIA3;
        build_enter(chordpg);ui_input();
        bad+=!tab_is_page("CHORD before",2);
        for(uint32_t i=0;i<16u&&TSEL->p[P_CHRD]!=CH_BUS;i++){web_enc(EN_K1,1);ui_input();}
        assert(TSEL->p[P_CHRD]==CH_BUS&&ui.page==chordpg);
        bad+=!tab_is_page("CHORD after K1 to BUS",2);
    }
    /* every ring-built page in every FX mode and HARM role, entered directly */
    for(uint32_t rtype=2;rtype<=4;rtype++)for(uint32_t pg=0;pg<NPAGES;pg++)
    for(uint32_t csrc=0;csrc<2u;csrc++)for(uint32_t chrd=0;chrd<=CH_BUS;chrd+=chrd?CH_BUS-1u:1u)for(uint32_t follow=0;follow<2u;follow++){
        if((csrc||chrd||follow)&&PAGES[pg].fam!=FAM_SCL)continue;
        strip_fresh(rtype);
        if(!page_visible(pg))continue;
        TSEL->p[P_CSRC]=(int16_t)csrc;TSEL->p[P_CHRD]=(int16_t)chrd;harmony_follow[0]=(uint8_t)follow;
        build_enter(pg);ui_input();
        if(ui.page!=pg)continue;
        bad+=!tab_is_page("entry",rtype);n++;
    }
    /* and a page the mode no longer lists: DLY while the FX type moves on */
#if CARAVEL_FX_ARCH_V2
    for(uint32_t rtype=3;rtype<=4;rtype++){
        strip_fresh(FX_DELAY);build_enter(page_of("DLY"));ui_input();bad+=!tab_is_page("DLY",FX_DELAY);
        song.g[G_RTYPE]=(int16_t)rtype;bad+=!tab_is_page("DLY after type change",rtype);
    }
#endif
    printf("current tab: %u entries, %u mismatches\n",n,bad);
    assert(!bad);
}
/* Review MEDIUM 2: FREE + SYNC starts at PHS at PLAY (seq.c), so PHS acts. */
static int line_is(const char *want,int y)
{
    static uint16_t got[240*240];
    memcpy(got,web_screen(),sizeof got);
    cv_begin(240,12,T_BG);cv_bg=T_BG;cv_free_text(4+UXL_I,0,&AF_S,want,T_MID,T_BG,232-2*UXL_I);
#if UXL_B_RAILS
    if(uxl_rails_page()){cv_oy=-y;uxl_b_rails_paint();cv_oy=0;}   /* the rail lanes cross this row */
#endif
    cv_blit(0,y);
    const int skip=y==198-UXL_STRIP_STATUS_UP?5:0;   /* a ring page's status row: its first rows can hold the foot of an orbit graphic, the text ink is below */
    int same_=!memcmp(got+(y+skip)*240,web_screen()+(y+skip)*240,(size_t)(12-skip)*240*sizeof*got);
    memcpy((void*)web_screen(),got,sizeof got);
    return same_;
}
static void free_sync_phase(void)
{
    strip_fresh(2);TSEL->p[P_LWAVE]=0;TSEL->p[P_LTRIG]=1;TSEL->p[P_LSYNC]=5;TSEL->p[P_LPHASE]=64;
    /* the DSP: transport start sets the phase */
    TSEL->lfo_ph=0;seq_start();assert(TSEL->lfo_ph==0x80000000u);seq_stop();
    build_enter(page_of("LFO"));build_draw(1);
    assert(line_is("TRIG FREE: PHS SET AT PLAY",UXL_LFO_TRIG_Y));
    src_keep();TSEL->p[P_LPHASE]=20;build_draw(0);assert(!src_same());
    /* the PHS tile is live: not the grey of a blocked one */
    static uint16_t tile[22*114];
    for(int y=0;y<22;y++)memcpy(tile+y*114,web_screen()+(57+y)*240+4,114*2);
    TSEL->p[P_LSYNC]=0;build_draw(1);
    assert(line_is("TRIG FREE: PHS NOT USED",UXL_LFO_TRIG_Y));
    int differs=0;for(int y=0;y<22;y++)differs|=memcmp(tile+y*114,web_screen()+(57+y)*240+4,24*2)!=0;
    assert(differs);
    src_keep();TSEL->p[P_LPHASE]=90;build_draw(0);assert(src_same());
    /* PLAY LFO LIVE follows the same rule */
    context();TSEL->p[P_LSYNC]=5;TSEL->p[P_LPHASE]=0;draw(1);plot_keep();TSEL->p[P_LPHASE]=64;draw(0);assert(!plot_same());
    TSEL->p[P_LSYNC]=0;draw(1);plot_keep();TSEL->p[P_LPHASE]=20;draw(0);assert(plot_same());
}
/* LFO1 is track-wide: NOTE phase and FADE restart only when the voice gate
 * set was empty, not for a second overlapping note. FREE still fades in
 * at the phrase boundary but leaves phase running. Verify the real DSP
 * gate semantics and the renderer's cue on SOURCE and SYNC. */
static void phrase_cues(void)
{
    for(uint32_t free=0;free<2u;free++){
        strip_fresh(2);
        TSEL->p[P_LTRIG]=(int16_t)free;TSEL->p[P_LSYNC]=0;
        TSEL->p[P_LPHASE]=64;TSEL->p[P_LFADE]=40;
        trk_all_off(TSEL);
        TSEL->lfo_ph=0x12345678u;TSEL->lfo_fade=1234;
        trk_note_on(TSEL,60,100);
        uint32_t gate=0;
        for(uint32_t i=0;i<NVOICE;i++)gate|=TSEL->v[i].gate;
        assert(gate&&TSEL->lfo_fade==0);
        assert(TSEL->lfo_ph==(free?0x12345678u:0x80000000u));
        TSEL->lfo_ph=0x34567890u;TSEL->lfo_fade=2345;
        trk_note_on(TSEL,64,100);
        assert(TSEL->lfo_ph==0x34567890u&&TSEL->lfo_fade==2345);
        trk_all_off(TSEL);
        trk_note_on(TSEL,67,100);
        assert(TSEL->lfo_fade==0&&TSEL->lfo_ph==(free?0x34567890u:0x80000000u));
        trk_all_off(TSEL);
        const char *want=free?"TRIG FREE: PHS NOT USED":"TRIG NOTE: PHS AT PHRASE START";
        assert(text_w(&AF_S,want)<=232&&text_w(&AF_S,"FADE IN: NEW PHRASE")<=232);
        for(uint32_t page=0;page<2u;page++){
            build_enter(page_of(page?"LFO SYNC":"LFO"));build_draw(1);
            assert(line_is(want,UXL_LFO_TRIG_Y));
        }
        context();uxl_lfo_snap_t v;char s[40];
        uxl_lfo_snapshot(&v);uxl_lfo_note(&v,s,sizeof s);
        assert(str_eq(s,"FADE IN: NEW PHRASE"));
        take(&before);uint32_t seed=rng_state;draw(1);take(&after);
        assert(!memcmp(&before,&after,sizeof before)&&seed==rng_state);
    }
}
/* The status row of a ring page (198-UXL_STRIP_STATUS_UP..+11) equals the reference (198..209 of HARM)
 * except where the rail lanes cross its first rows (y<=196, x 1/6/233/238). */
static int status_row_same(const uint16_t *want)
{
#if UXL_B_RAILS
    const unsigned lx[4]={1,6,233,238};
#endif
    for(unsigned yy=5;yy<12u;yy++)for(unsigned xx=0;xx<240u;xx++){   /* (the rows above can hold the foot of an orbit graphic or a keycap; the text ink is below) */
        uint16_t g=web_screen()[((unsigned)(198-UXL_STRIP_STATUS_UP)+yy)*240u+xx];
        if(g==want[yy*240u+xx])continue;
#if UXL_B_RAILS
        if((unsigned)(198-UXL_STRIP_STATUS_UP)+yy<=UXL_B_RAIL_Y1&&uxl_rails_page())
            for(unsigned k=0;k<4;k++)if(xx==lx[k]&&g==__builtin_bswap16(T_LINE))goto ok;
#endif
        return 0;
#if UXL_B_RAILS
        ok:;
#endif
    }
    return 1;
}
static int line_in_x(uint16_t colour,const char *want,int y,int x,int w)
{
    static uint16_t got[240*240];
    memcpy(got,web_screen(),sizeof got);
    cv_begin(240,12,T_BG);cv_bg=T_BG;cv_free_text(x,0,&AF_S,want,colour,T_BG,w);
#if UXL_B_RAILS
    if(uxl_rails_page()){cv_oy=-y;uxl_b_rails_paint();cv_oy=0;}   /* the rail lanes cross this row */
#endif
    cv_blit(0,y);
    const int skip=y==198-UXL_STRIP_STATUS_UP?5:0;   /* a ring page's status row: its first rows can hold the foot of an orbit graphic, the text ink is below */
    int same_=!memcmp(got+(y+skip)*240,web_screen()+(y+skip)*240,(size_t)(12-skip)*240*sizeof*got);
    memcpy((void*)web_screen(),got,sizeof got);
    return same_;
}
static int line_in(uint16_t colour,const char *want,int y){return line_in_x(colour,want,y,4+UXL_I,232-2*UXL_I);}
/* ring pages: the status/message row starts after the rail inset */
/* a message in the ring's status row: in M since the 60 cm rule (2026-12-18), its line 2 px higher than the row's S
 * text, 6 px higher with the page strip under it (its 19 rows end over the strip); compared over the M line's ink rows */
static int msg_in_ring(uint16_t colour,const char *want,int y)
{
    static uint16_t got[240*240];
    memcpy(got,web_screen(),sizeof got);
    cv_begin(240,19,T_BG);cv_bg=T_BG;cv_free_text(4+UXL_RING_INSET,0,&AF_M,want,colour,T_BG,232-2*UXL_RING_INSET);
#if UXL_B_RAILS
    if(uxl_rails_page()){cv_oy=-(y-6);uxl_b_rails_paint();cv_oy=0;}
#endif
    cv_blit(0,y-6);
    /* every inked pixel of the message is there (a page's own marks may sit next to its last letter) */
    int same_=1, x0=4+UXL_RING_INSET, x1=x0+text_w(&AF_M,want), ink=0;
    const uint16_t bg=web_screen()[(y-6)*240+x0];
    for(int r=y-6+AF_M_CAP_Y;r<y-6+AF_M_CAP_Y+AF_M_CAP_H;r++)
        for(int x=x0;x<x1&&x<240;x++)
            if(web_screen()[r*240+x]!=bg){ink++;if(got[r*240+x]!=web_screen()[r*240+x])same_=0;}
    same_=same_&&ink>50;
    memcpy((void*)web_screen(),got,sizeof got);
    return same_;
}
static int uxl_ev_group_is_verb(void){return uxl_ev_group()>=0;}
/* Owner 7258593537: SAVE and MIXER's top tabs are their strip: no title at the
 * header's right, the tabs and everything below the header as before. */
static void save_titles(void)
{
    static const char *const T[]={"PROJECT","USER","PRESETS","PHRASES","TOOLS","MIXER"};
    for(uint32_t i=0;i<NELEM(T);i++){
        strip_fresh(2);build_enter(page_of(T[i]));ui_input();ui.msg_t=0;ui.msg[0]=0;
        ui.force=1;ui_draw();ui.force=1;ui_draw();ui.msg_t=0;ui.force=1;ui_draw();
        assert(uxl_save_page()&&uxl_save_tab_names_page()&&!uxl_strip_build_y());
#if UXL_SPACE_PLAY_B
        assert(!head_empty(104,174));
#else
        assert(head_empty(150,240));
#endif
        /* the current tab: a filled pill in the accent, in the tabs' row */
        uint16_t acc=lcd_colour(T_ACCENT);uint32_t pill=0;
        for(int x=0;x<240;x++)pill+=web_screen()[31*240+x]==acc;
        assert(pill>8u);
        ui_message("TEST MESSAGE");ui.force=1;ui_draw();
#if UXL_SPACE_PLAY_B
        assert(!head_empty(178,239));
#else
        assert(!head_empty(60,150));
#endif
    }
    /* PLAY's project-only SAVE shortcut keeps its PROJECT pill */
    strip_fresh(2);build_enter(page_of("PROJECT"));play_project_save_only=1;
    assert(uxl_save_tab_names_page());
    ui.page=(uint8_t)page_of("USER");assert(!uxl_save_tab_names_page());
    play_project_save_only=0;
}
/* Owner 7258593537: PLAY ring pages have the strip; the status row is 8 px up
 * and the track list 3 px down, both unchanged in content. The one-page HARM
 * area keeps the old rows and is the reference. */
static uint16_t ref_status[12*240], ref_tracks[21*240];
static void play_frame(uint32_t area,uint32_t pos)
{
    context();song.g[G_RTYPE]=2;uxl.area=(uint8_t)area;uxl_group_set(area,uxl_view_at(area,pos));
    draw(1);draw(1);
}
static int rows_are(const uint16_t *want,int y,int h){return !memcmp(want,web_screen()+y*240,(size_t)h*240*2);}
/* L2 (SPACE PLAY readability): the track list sits UXL_STRIP_TRACKS_DOWN (7 px)
 * lower, so only the first 21-4 reference rows fit above y240. The four
 * rows that leave the screen must be blank in the reference: nothing dropped. */
static int tracks_moved(void)
{
    const int keep=240-(216+UXL_STRIP_TRACKS_DOWN);
    for(int i=keep*240;i<21*240;i++)if(ref_tracks[i]!=ref_tracks[20*240])return 0;
    return rows_are(ref_tracks,216+UXL_STRIP_TRACKS_DOWN,keep);
}
static void play_ring_strip(void)
{
    uint32_t ring=0,scope=0,columns=0;
    strip_fresh(2);
    play_frame(UXL_HARM,0);assert(uxl_view_ng(UXL_HARM)==1u);
    if(!uxl_strip_play_ring()){
        memcpy(ref_status,web_screen()+198*240,sizeof ref_status);
        memcpy(ref_tracks,web_screen()+216*240,sizeof ref_tracks);
    }else{      /* the one-page area has the strip too (the set chip, UI rule 7): the same rows, already moved */
        const int keep=240-(216+UXL_STRIP_TRACKS_DOWN);
        memcpy(ref_status,web_screen()+(198-UXL_STRIP_STATUS_UP)*240,sizeof ref_status);
        memcpy(ref_tracks,web_screen()+(216+UXL_STRIP_TRACKS_DOWN)*240,(size_t)keep*240*sizeof ref_tracks[0]);
        for(int i=keep*240;i<21*240;i++)ref_tracks[i]=ref_tracks[(keep-1)*240];   /* the rows that left the screen: blank */
    }
    for(uint32_t a=0;a<UXL_N;a++)for(uint32_t pos=0;pos<uxl_view_ng(a);pos++){
        strip_fresh(2);play_frame(a,pos);
        if(uxl_chorus_frame_on||uxl_view_ng(a)<2u)continue;
#if UXL_PCP
        if (uxl_pcp_page(a, uxl_group_now())) {
            uint32_t n = uxl_view_ng(a);
            const char *full[16], *shortn[16];
            for (uint32_t i = 0; i < n; i++) {
                uint32_t g = uxl_view_at(a, i);
                full[i] = uxl_strip_play_name(a, g, 1);
                shortn[i] = uxl_strip_play_name(a, g, 0);
            }
            assert(strip_is(UXL_STRIP_PLAY_Y, full, shortn, n, pos));
            ui_message("TEST MESSAGE"); draw(0);
            assert(strip_is(UXL_STRIP_PLAY_Y, full, shortn, n, pos));
            ui.msg_t = 0;
            if (pos + 1u < n) {
                web_enc(EN_SELECT, 1); ui_input(); draw(1);
                assert(uxl_view_pos(a, uxl_group_now()) == pos + 1u);
            }
            columns++;
            continue;
        }
#endif
#if CARAVEL_STASIS2 && defined(CARAVEL_STASIS_SCOPE_V6) && CARAVEL_STASIS_SCOPE_V6
        if(stviz_enabled()){scope++;assert(!uxl_strip_play_ring());continue;}
#endif
        assert(uxl_strip_play_ring());ring++;
        uint32_t n=uxl_view_ng(a);
        static const char *full[16],*shortn[16];
        for(uint32_t i=0;i<n;i++){uint32_t g=uxl_view_at(a,i);
            full[i]=uxl_strip_play_name(a,g,1);shortn[i]=uxl_strip_play_name(a,g,0);}
        assert(strip_is(UXL_STRIP_PLAY_Y,full,shortn,n,pos));
        /* rows 216..236 of the reference, UXL_STRIP_TRACKS_DOWN further down */
        assert(tracks_moved());
        /* the verbs have their own row; every other page the same status line */
        if(!uxl_ev_group_is_verb())assert(status_row_same(ref_status));
        else{uint32_t ink=0;for(int i=(198-UXL_STRIP_STATUS_UP)*240;i<(210-UXL_STRIP_STATUS_UP)*240;i++)ink+=web_screen()[i]!=web_screen()[(198-UXL_STRIP_STATUS_UP)*240];
            assert(ink>50u||str_eq(full[pos],"PAIR"));}   /* PAIR without a pair: the lock reason only, no explanatory row (UI rule 4) */
        /* a message takes the status row, strip and track list stay */
        ui_message("TEST MESSAGE");draw(0);
        assert(msg_in_ring(T_TEXT,"TEST MESSAGE",198-UXL_STRIP_STATUS_UP)&&strip_is(UXL_STRIP_PLAY_Y,full,shortn,n,pos)&&tracks_moved());
        ui.msg_t=0;ui.msg[0]=0;
        /* LFO held: the verbs show in the ring, the bottom rows do not jump */
        fm1_in.buttons=1u<<panel.btn[B_LFO];draw(0);assert(tracks_moved());fm1_in.buttons=0;uxl_mom_poll();
        /* one SELECT detent: the strip follows */
        if(pos+1u<n){draw(0);web_enc(EN_SELECT,1);ui_input();ui.msg_t=0;ui.msg[0]=0;draw(0);
            assert(uxl_view_pos(a,uxl_group_now())==pos+1u);
            if(!uxl_chorus_frame_on&&uxl_strip_play_ring())assert(strip_is(UXL_STRIP_PLAY_Y,full,shortn,n,pos+1u));}
    }
    printf("PLAY ring pages with strip %u, STASIS scope without %u\n",ring,scope);
#if UXL_PCP
    assert(columns >= 8u);
    printf("PLAY column strips checked %u\n", columns);
#else
    assert(ring>=8u);
#endif
#if CARAVEL_STASIS2 && defined(CARAVEL_STASIS_SCOPE_V6) && CARAVEL_STASIS_SCOPE_V6
    /* STASIS scope pages keep their rows */
    uint32_t seen=0;
    for(uint32_t pos=0;pos<uxl_view_ng(UXL_SPACE);pos++){
        strip_fresh(3);context();song.g[G_RTYPE]=3;uxl.area=UXL_SPACE;uxl_group_set(UXL_SPACE,uxl_view_at(UXL_SPACE,pos));
        draw(1);draw(1);
        if(!uxl_chorus_frame_on&&stviz_enabled()){assert(!uxl_strip_play_ring());seen++;}
    }
    printf("STASIS scope PLAY pages unchanged %u\n",seen);
#endif
}
/* LFO2 uses the virtual target IDs and a distinct track configuration,
 * never the LFO1 direct destinations or its runtime state. */
static void lfo2_build_pages(void)
{
    seq_stop();project_init_runtime();memset(&uxl,0,sizeof uxl);
    web_buttons(0);web_keys(0);ml_off();context();pl_committed.profile=PL_FULL;
    const uint32_t pages[2]={page_of("LFO2"),page_of("LFO2 SYNC")};
    const uint32_t ids[2][4]={{L2_FIRST+L2_RATE,L2_FIRST+L2_WAVE,L2_FIRST+L2_PHASE,L2_FIRST+L2_FADE},
                              {L2_FIRST+L2_SYNC,L2_FIRST+L2_TRIG,L2_FIRST+L2_POL,0}};
    static uint8_t config[sizeof lfo2_config],state[sizeof lfo2_state];
    static int16_t p[NTRK][P_COUNT],g[G_COUNT];
    for(uint32_t t=0;t<NTRK;t++){
        lfo2_set(t,L2_FIRST+L2_RATE,60+t);
        lfo2_set(t,L2_FIRST+L2_WAVE,t%5u);
        lfo2_set(t,L2_FIRST+L2_PHASE,20+10*t);
        lfo2_set(t,L2_FIRST+L2_FADE,40+t);
        trk[t].p[P_LRATE]=10+t;
    }
    for(uint32_t t=0;t<NTRK;t++){
        song.sel=t;
        for(uint32_t pg=0;pg<2u;pg++){
            build_enter(pages[pg]);take(&before);
            memcpy(config,lfo2_config,sizeof config);memcpy(state,lfo2_state,sizeof state);
            uint32_t seed=rng_state;
            build_draw(1);take(&after);
            assert(!memcmp(&before,&after,sizeof before)&&rng_state==seed);
            assert(!memcmp(config,lfo2_config,sizeof config)&&!memcmp(state,lfo2_state,sizeof state));
            assert(uxl_chorus_frame_on==14u+pg);
            uxl_lfo_snap_t s=snap();
            assert(s.track==t&&s.rate==60u+t&&s.phase==20u+10u*t&&s.fade==40u+t);
            assert(uxl_lfo_wave_of(&s)==t%5u&&s.flags==UXL_LFO_SECOND);
            assert(!s.pit&&!s.flt&&!s.amp&&!s.shp&&s.live[0]==255u);
            for(uint32_t k=0;k<4u;k++){
                hp_ref_t ref;
                assert(!!uxl_inter_ref(k,&ref)==!!ids[pg][k]);
                if(ids[pg][k])assert(ref.kind==HP_LFO2&&ref.id==ids[pg][k]&&ref.track==t);
            }
        }
    }
    song.sel=2;
    for(uint32_t pg=0;pg<2u;pg++)for(uint32_t k=0;k<4u;k++){
        /* Put every field at a value that can be increased. */
        for(uint32_t j=0;j<L2_N;j++)lfo2_set(song.sel,L2_FIRST+j,0);
        build_enter(pages[pg]);ui_input();build_draw(1);
        lfo2_config_t expected[NTRK];
        memcpy(expected,lfo2_config,sizeof expected);
        memcpy(g,song.g,sizeof g);
        for(uint32_t t=0;t<NTRK;t++)memcpy(p[t],trk[t].p,sizeof p[t]);
        const uint32_t flash=web_flash_writes;
        web_enc(EN_K1+k,1);ui_input();build_draw(0);
        const uint32_t id=ids[pg][k];
        if(id){
            const int32_t value=lfo2_get(song.sel,id);
            assert(value>0&&snap().hot==k);
            expected[song.sel].p[id-L2_FIRST]=(uint8_t)value;
        }else{
            assert(!ui.hot_t&&snap().hot==255u);
        }
        assert(!memcmp(expected,lfo2_config,sizeof expected));
        assert(!memcmp(g,song.g,sizeof g)&&web_flash_writes==flash);
        for(uint32_t t=0;t<NTRK;t++){
            assert(!memcmp(p[t],trk[t].p,sizeof p[t])&&!trk[t].nheld);
        }
    }
    /* The synced rate is stored but does not move the configured plot. */
    lfo2_set(song.sel,L2_FIRST+L2_SYNC,5);
    lfo2_set(song.sel,L2_FIRST+L2_TRIG,1);
    lfo2_set(song.sel,L2_FIRST+L2_WAVE,0);
    build_enter(pages[0]);build_draw(1);src_keep();
    uxl_lfo_snap_t s=snap();
    uint32_t span=uxl_lfo_span_of(lfo2_sync_inc(s.sync));
    assert(((uint32_t)s.span[0]|(uint32_t)s.span[1]<<8)==span);
    lfo2_set(song.sel,L2_FIRST+L2_RATE,100);build_draw(0);
    assert(snap().rate==100&&src_same());
    assert(line_is("TRIG FREE: PHS SET AT PLAY",UXL_LFO_TRIG_Y));
    lfo2_set(song.sel,L2_FIRST+L2_SYNC,0);build_draw(0);
    assert(line_is("TRIG FREE: PHS NOT USED",UXL_LFO_TRIG_Y));
    src_keep();lfo2_set(song.sel,L2_FIRST+L2_PHASE,90);build_draw(0);assert(src_same());
    /* NOTE source and fade use the same phrase gate as LFO1, not each note. */
    lfo2_set(song.sel,L2_FIRST+L2_TRIG,0);
    lfo2_set(song.sel,L2_FIRST+L2_PHASE,64);
    lfo2_set(song.sel,L2_FIRST+L2_FADE,40);
    trk_all_off(TSEL);lfo2_state[song.sel].ph=0;lfo2_state[song.sel].fade=1234;
    trk_note_on(TSEL,60,100);
    assert(lfo2_state[song.sel].ph==0x80000000u&&lfo2_state[song.sel].fade==0);
    lfo2_state[song.sel].ph=1234;lfo2_state[song.sel].fade=2345;
    trk_note_on(TSEL,64,100);
    assert(lfo2_state[song.sel].ph==1234&&lfo2_state[song.sel].fade==2345);
    trk_all_off(TSEL);
    for(uint32_t pg=0;pg<2u;pg++){
        build_enter(pages[pg]);build_draw(1);
        assert(line_is("TRIG NOTE: PHS AT PHRASE START",UXL_LFO_TRIG_Y));
    }
    assert(text_w(&AF_S,"MATRIX SOURCE")<=232);
    /* LFO1 remains separate after every LFO2 edit. */
    build_enter(page_of("LFO"));build_draw(1);
    s=snap();assert(uxl_chorus_frame_on==12u&&!(s.flags&UXL_LFO_SECOND)&&s.rate==12u);
}
static void dest_pages(void)
{
    static const uint8_t ids[4]={P_LD_PIT,P_LD_FLT,P_LD_SHP,P_LD_AMP};
    seq_stop();project_init_runtime();memset(&uxl,0,sizeof uxl);
    web_buttons(0);web_keys(0);ml_off();context();pl_committed.profile=PL_FULL;
    const uint32_t pg=page_of("LFO DEST");
    assert(uxl_compact_page(&PAGES[pg])==16u);
    assert(uxl_compact_page(&PAGES[page_of("MOD")])==18u);
    const uint32_t g=uxl_shared_group_for_id(UXL_MOVE,UXL_SHARED_LFO_DEST);
    assert(g<uxl_area_ng(UXL_MOVE));
    uxl_tg_t tg[4];assert(uxl_group(UXL_MOVE,g,tg)==4u);
    for(uint32_t t=0;t<NTRK;t++){
        song.sel=t;
        for(uint32_t k=0;k<4u;k++){
            TSEL->p[ids[k]]=(int16_t)(k==3u?70+t:(int32_t)(k*13+t)-30);
            hp_ref_t ref=uxl_ref(&tg[k]);
            assert(ref.kind==HP_TRACK&&ref.track==t&&ref.id==ids[k]);
        }
        for(uint32_t pol=0;pol<2u;pol++){
            TSEL->p[P_LPOL]=(int16_t)pol;
            build_enter(pg);take(&before);uint32_t seed=rng_state;build_draw(1);take(&after);
            assert(!memcmp(&before,&after,sizeof before)&&rng_state==seed&&uxl_chorus_frame_on==16u);
            uxl_lfo_snap_t s=snap();
            assert(s.track==t&&s.pit==TSEL->p[ids[0]]&&s.flt==TSEL->p[ids[1]]);
            assert(s.shp==TSEL->p[ids[2]]&&s.amp==TSEL->p[ids[3]]&&uxl_lfo_uni(&s)==pol);
            for(uint32_t k=0;k<4u;k++){
                hp_ref_t ref;assert(uxl_inter_ref(k,&ref));
                assert(ref.kind==HP_TRACK&&ref.track==t&&ref.id==ids[k]);
            }
            /* Same configured body, excluding independent shell and notices. */
            memcpy(body,web_screen()+28*240,169*240*sizeof body[0]);
            context();uxl_group_set(UXL_MOVE,g);take(&before);draw(1);take(&after);
            assert(!memcmp(&before,&after,sizeof before)&&rng_state==seed&&uxl_chorus_frame_on==16u);
            uxl_lfo_snap_t p=snap();
            assert(!memcmp(&s,&p,sizeof s));
            assert(!memcmp(body,web_screen()+28*240,169*240*sizeof body[0]));
        }
    }
    for(uint32_t play=0;play<2u;play++){
        song.sel=1;
        if(play){context();uxl_group_set(UXL_MOVE,g);}else build_enter(pg);
        ui_input();
        for(uint32_t k=0;k<4u;k++){
            static int16_t p[NTRK][P_COUNT],gp[G_COUNT];
            for(uint32_t t=0;t<NTRK;t++)memcpy(p[t],trk[t].p,sizeof p[t]);
            memcpy(gp,song.g,sizeof gp);uint32_t flash=web_flash_writes;
            web_enc(EN_K1+k,1);ui_input();
            assert(TSEL->p[ids[k]]!=p[song.sel][ids[k]]);
            p[song.sel][ids[k]]=TSEL->p[ids[k]];
            if(play)draw(0);else build_draw(0);
            assert(snap().hot==k&&uxl_chorus_frame_on==16u);
            for(uint32_t t=0;t<NTRK;t++){
                assert(!memcmp(p[t],trk[t].p,sizeof p[t])&&!trk[t].nheld);
            }
            assert(!memcmp(gp,song.g,sizeof gp)&&web_flash_writes==flash);
        }
    }
    char top[16],low[16];
    for(uint32_t pol=0;pol<2u;pol++)for(int32_t v=-64;v<=63;v++){
        uxl_lfo_effect(top,low,sizeof top,3u,v,pol);
        assert(str_eq(top,v==0?"NO DIRECT":v>0?"PLUS":"MINUS"));
        assert(str_eq(low,v==0?"":pol?"NONE":v>0?"MINUS":"PLUS"));
        int32_t a,b,n;uxl_lfo_ends(3u,v,pol,&a,&b,&n);
        assert(n==UXL_LFO_AX&&b==(pol?n:2*n-a));
    }
    context();uxl_group_set(UXL_MOVE,g);
    uxl.pv=1;assert(uxl_compact_play_body()!=16u);uxl.pv=0;
    uxl.lvl=1;assert(uxl_compact_play_body()!=16u);uxl.lvl=0;
    uxl.cap_view=1;assert(uxl_compact_play_body()!=16u);uxl.cap_view=0;
    context();assert(uxl_compact_play_body()==11u);
}
static uxl_mod_snap_t mod_snap(void)
{
    uxl_mod_snap_t v;memcpy(&v,&uxl_chorus_frame,sizeof v);return v;
}
static void mod_pages(void)
{
    seq_stop();project_init_runtime();memset(&uxl,0,sizeof uxl);
    web_buttons(0);web_keys(0);ml_off();context();pl_committed.profile=PL_FULL;
    const uint32_t pg=page_of("MOD");
    for(uint32_t t=0;t<NTRK;t++){
        song.sel=t;build_enter(pg);mod_ui_slot=0;ui_input();
        for(uint32_t k=0;k<NMSLOT;k++){
            int16_t *p=&TSEL->p[P_M1SRC+3u*k];p[0]=p[1]=p[2]=0;
        }
        uxl_mod_snap_t v;
        for(uint32_t k=0;k<NMSLOT;k++){
            assert(mod_ui_slot==k);
            build_draw(1);assert(uxl_chorus_frame_on==18u);
            v=mod_snap();
            assert(v.slot==k&&v.track==t&&v.mask==((1u<<k)-1u));
            assert(uxl_mod_route_state(v.src,v.dst,v.amt)==UXL_MOD_NO_SRC);
            hp_ref_t ref;assert(!uxl_inter_ref(0,&ref));
            for(uint32_t col=1;col<4u;col++){
                assert(uxl_inter_ref(col,&ref));
                uint32_t id=P_M1SRC+3u*k+col-1u;
                assert(ref.kind==HP_TRACK&&ref.track==t&&hp_tid(ref)==id);
                static int16_t p[NTRK][P_COUNT],gp[G_COUNT];
                for(uint32_t j=0;j<NTRK;j++)memcpy(p[j],trk[j].p,sizeof p[j]);
                memcpy(gp,song.g,sizeof gp);uint32_t flash=web_flash_writes;
                web_enc(EN_K1+col,1);ui_input();
                assert(TSEL->p[id]!=p[t][id]);p[t][id]=TSEL->p[id];
                build_draw(0);v=mod_snap();assert(v.hot==col&&v.slot==k);
                for(uint32_t j=0;j<NTRK;j++)assert(!memcmp(p[j],trk[j].p,sizeof p[j])&&!trk[j].nheld);
                assert(!memcmp(gp,song.g,sizeof gp)&&flash==web_flash_writes);
            }
            assert(v.mask==((1u<<(k+1u))-1u));
            take(&before);web_enc(EN_K1,1);ui_input();take(&after);
            assert(!memcmp(&before,&after,sizeof before));
            assert(mod_ui_slot==(k<3u?k+1u:3u));
            build_draw(0);v=mod_snap();assert(v.hot==0u&&!(v.eligible&1u)&&!(v.marked&1u));
        }
        mod_ui_slot=3;int16_t *p=&TSEL->p[P_M4SRC];
        p[0]=MS_LFO2;p[1]=MD_DEPTH;p[2]=-64;
        lfo2_config[t].p[L2_POL]=0;build_draw(1);v=mod_snap();
        assert(v.src==MS_LFO2&&v.dst==MD_DEPTH&&v.amt==-64&&v.bipolar);
        keep();lfo2_config[t].p[L2_POL]=1;build_draw(0);v=mod_snap();
        assert(!v.bipolar);
#if !CARAVEL_TRACK_RAILS
        assert(changed());   /* the calm MOD page (B style) no longer prints the BI/UNI caption */
#endif
        p[2]=0;build_draw(0);v=mod_snap();assert(!(v.mask&8u)&&str_eq(uxl_mod_status(&v),"AMOUNT ZERO / NO ROUTE"));
        p[2]=63;p[1]=MD_E1;build_draw(0);v=mod_snap();assert(str_eq(v.dst_name,mod_dst_name(TSEL,MD_E1)));
        /* Inject configured engine/wave and applied engine independently;
         * do not claim an actual engine swap or measured modulation. */
        const uint8_t req=TSEL->eng_req,eff=TSEL->engine;
        const int16_t wave=TSEL->p[P_E0];
        TSEL->eng_req=TSEL->engine=0;TSEL->p[P_E0]=0;
        p[1]=MD_MORPH;build_draw(1);v=mod_snap();
        assert(v.availability==UXL_MOD_AVAILABLE&&(v.mask&8u)&&!(v.blocked&8u));
        keep();TSEL->p[P_E0]=4;build_draw(0);v=mod_snap();
        assert(v.availability==UXL_MOD_WAVE&&(v.blocked&8u)&&changed());
        TSEL->p[P_E0]=3;TSEL->engine=ENGI_SEM;build_draw(0);v=mod_snap();
        assert(v.availability==UXL_MOD_PENDING&&(v.blocked&8u));
        TSEL->eng_req=ENGI_SEM;build_draw(0);v=mod_snap();
        assert(v.availability==UXL_MOD_ENGINE&&(v.mask&8u)&&(v.blocked&8u));
        assert(p[1]==MD_MORPH&&p[2]==63);
        p[1]=MD_PD_FB;build_draw(0);v=mod_snap();
        assert(v.availability==UXL_MOD_RETIRED&&(v.mask&8u)&&(v.blocked&8u));
        p[2]=0;build_draw(0);v=mod_snap();
        assert(!(v.mask&8u)&&!(v.blocked&8u)&&str_eq(uxl_mod_status(&v),"AMOUNT ZERO / NO ROUTE"));
        p[2]=63;p[1]=MD_TIME;build_draw(0);v=mod_snap();
        assert(v.availability==UXL_MOD_AVAILABLE&&!(v.blocked&8u)&&str_eq(uxl_mod_context(v.dst),"SEQ x1 DELAY"));
        p[1]=MD_VEL;build_draw(0);v=mod_snap();
        assert(str_eq(uxl_mod_context(v.dst),"NOTE-ON VEL"));
        TSEL->eng_req=req;TSEL->engine=eff;TSEL->p[P_E0]=wave;
        take(&before);build_draw(1);take(&after);assert(!memcmp(&before,&after,sizeof before));
    }
    assert(uxl_strip_build_y()==UXL_STRIP_Y&&uxl_strip_build_names_page());
    context();assert(uxl_compact_play_body()==11u);
}
/* All four real configured edges, including a nonselected update with
 * identical occupancy. Verify frame data, actual graph pixels and no writes. */
/* Actual selected source caption, including polarity and consumer scope.
 * Reference draws the expected literal, independently of the caption helper. */
static void mod_source_domains(void)
{
    static const struct { uint8_t src,dst,pol; const char *want; } cases[]={
        {MS_ENV,MD_CUT,0,"UNI: VOICE"},
        {MS_ENV,MD_VEL,0,"UNI: LAST ENV"},
        {MS_ENV,MD_TIME,0,"UNI: LAST ENV"},
        {MS_KEY,MD_AMP,0,"BI: VOICE"},
        {MS_KEY,MD_PAN,0,"BI: LAST NOTE"},
        {MS_RAND,MD_TIME,0,"BI: STEP EVENT"},
        {MS_VEL,MD_VEL,0,"UNI: NOTE EVENT"},
        {MS_LFO,MD_DEPTH,0,"BI: PRE DEPTH"},
        {MS_LFO,MD_RATE,1,"UNI: POST DEPTH"},
        {MS_LFO2,MD_DEPTH,1,"UNI: TRACK"},
        {MS_SH2,MD_DEPTH,0,"BI: TRACK"},
        {MS_LFO,MD_STSTR,0,"BI: PRE DEPTH"},
        {MS_LFO,MD_PAIR,0,"BI: POST DEPTH"},
        {MS_ENV,MD_PAIR,0,"UNI / 0+"},
        {MS_LFO,MD_PD_FB,0,"BI / +/-"}
    };
    static uint16_t got[240*240];
    seq_stop();project_init_runtime();memset(&uxl,0,sizeof uxl);
    web_buttons(0);web_keys(0);ml_off();context();pl_committed.profile=PL_FULL;
    for(unsigned t=0;t<NTRK;t++){
        song.sel=t;build_enter(page_of("MOD"));mod_ui_slot=t;ui_input();
        ui.hot_t=0;uxl.hot_t=0;
        for(unsigned k=0;k<NELEM(cases);k++){
            int16_t *p=&TSEL->p[P_M1SRC+3u*t];
            p[0]=cases[k].src;p[1]=cases[k].dst;p[2]=63;
            TSEL->p[P_LPOL]=cases[k].pol;
            lfo2_config[t].p[L2_POL]=cases[k].pol;
            take(&before);uint32_t seed=rng_state;
            build_draw(k==0u);take(&after);
            assert(!memcmp(&before,&after,sizeof before)&&seed==rng_state);
            const uxl_mod_snap_t v=mod_snap();
            assert(v.slot==t&&v.src==cases[k].src&&v.dst==cases[k].dst);
            assert(str_eq(uxl_mod_source_caption(v.src,v.dst,v.bipolar),cases[k].want));
            assert(text_w(&AF_S,cases[k].want)<=114);
#if !CARAVEL_TRACK_RAILS   /* the calm MOD page (B style) prints no source caption */
            memcpy(got,web_screen(),sizeof got);
            cv_begin(240,12,T_BG);cv_bg=T_BG;
            cv_free_text(4+UXL_I,0,&AF_S,cases[k].want,T_MID,T_BG,114-UXL_I);
#if UXL_B_RAILS
            if(uxl_rails_page()){cv_oy=-91;uxl_b_rails_paint();cv_oy=0;}
#endif
            cv_blit(0,91);
            for(unsigned y=91;y<103;y++)
                assert(!memcmp(got+y*240+4+UXL_I,web_screen()+y*240+4+UXL_I,(114-UXL_I)*sizeof *got));
            memcpy((void*)web_screen(),got,sizeof got);
#endif
            keep();ui.force=0;build_draw(0);assert(!changed());
        }
    }
    context();puts("PASS MOD source scope and polarity captions");
}
static void mod_overview_pages(void)
{
    seq_stop();project_init_runtime();memset(&uxl,0,sizeof uxl);
    web_buttons(0);web_keys(0);ml_off();context();pl_committed.profile=PL_FULL;
    static const int16_t routes[4][3]={{MS_LFO,MD_PITCH,-64},{MS_LFO2,MD_CUT,63},
                                      {MS_ENV,MD_PD_FB,42},{MS_VEL,MD_AMP,0}};
    for(uint32_t tr=0;tr<NTRK;tr++){
        song.sel=tr;build_enter(page_of("MOD"));
        for(uint32_t selected=0;selected<NMSLOT;selected++){
            mod_ui_slot=selected;
            for(uint32_t k=0;k<NMSLOT;k++)
                memcpy(&TSEL->p[P_M1SRC+3u*k],routes[k],sizeof routes[k]);
            take(&before);uint32_t seed=rng_state;
            build_draw(1);take(&after);
            assert(!memcmp(&before,&after,sizeof before)&&rng_state==seed);
            uxl_mod_snap_t v=mod_snap();
            assert(v.track==tr&&v.slot==selected&&v.mask==7u&&v.blocked==4u);
            for(uint32_t k=0;k<NMSLOT;k++){
                uint16_t expected=(uint16_t)(routes[k][0]+16u*routes[k][1]+512u*(routes[k][2]<0));
                assert(uxl_mod_route_at(&v,k)==expected);
#if !CARAVEL_TRACK_RAILS   /* the calm MOD page has no overview rows */
                unsigned x=(unsigned)(4+UXL_I+(UXL_I?2:0))+(unsigned)(118-UXL_I*2+(UXL_I?2:0))*(k%2u),y=168u+15u*(k/2u);   /* as ui_shared_mod.h places the slot columns */
                const uint16_t *p=web_screen();
                assert(p[(y+7u)*240u+x+60u]==lcd_colour(k<2u?T_ACCENT:T_BG));
                if(k<2u)assert(p[(y+9u)*240u+x+60u]==lcd_colour(T_BG));
                if(k==2u)assert(p[(y+4u)*240u+x+59u]==lcd_colour(T_TEXT));
#endif
            }
            keep();
            uint32_t other=(selected+1u)%2u;
            int16_t *p=&TSEL->p[P_M1SRC+3u*other];
            p[0]=MS_LFO2;p[1]=MD_PAN;p[2]=-63;
            take(&before);ui.force=0;build_draw(0);take(&after);
            assert(!memcmp(&before,&after,sizeof before)&&rng_state==seed);
            uxl_mod_snap_t next=mod_snap();
            assert(next.mask==v.mask&&next.blocked==v.blocked&&next.slot==v.slot);
            assert(next.src==v.src&&next.dst==v.dst&&next.amt==v.amt);
            assert(uxl_mod_route_at(&next,other)==(uint16_t)(MS_LFO2+16u*MD_PAN+512u));
#if !CARAVEL_TRACK_RAILS
            assert(changed()&&"nonselected route identity must invalidate the frame");
#endif
            keep();ui.force=0;build_draw(0);assert(!changed());
        }
    }
    /* TIME/gain qualifiers must remain visible without overwriting the
     * lower K1 or upper SOURCE/DEST focus border. Render-only injection. */
    static const int16_t hints[3][2]={{MD_TIME,63},{MD_AMP,63},{MD_DEPTH,-63}};
    for(uint32_t selected=0;selected<NMSLOT;selected++){
        mod_ui_slot=selected;
        for(uint32_t q=0;q<3u;q++){
            int16_t *p=&TSEL->p[P_M1SRC+3u*selected];
            p[0]=MS_LFO;p[1]=hints[q][0];p[2]=hints[q][1];
            for(uint32_t hot=0;hot<3u;hot++){
                ui.hot_t=1;ui.hot_col=hot;
                take(&before);uint32_t seed=rng_state;
                build_draw(1);take(&after);
                assert(!memcmp(&before,&after,sizeof before)&&rng_state==seed);
                assert(mod_snap().hot==hot&&mod_snap().slot==selected);
#if !CARAVEL_TRACK_RAILS   /* qualifiers are gone on the calm page */
                const uint16_t *screen=web_screen();
                unsigned y=hot?66u:53u,x0=hot==2u?121u:(unsigned)(3+UXL_I);
                unsigned x1=hot==1u?118u:(unsigned)(236-UXL_I);   /* focus frames follow the inset heads */
                for(unsigned x=x0;x<=x1;x++)
                    assert(screen[y*240u+x]==lcd_colour(T_TEXT));
                unsigned ink=0;
                for(unsigned yy=54u;yy<66u;yy++)for(unsigned x=4u;x<236u;x++)
                    ink+=screen[yy*240u+x]!=lcd_colour(T_BG);
                assert(ink&&"MOD qualifier must remain visible between focus frames");
#endif
            }
        }
    }
    context();
    puts("PASS MOD four-slot graph and nonselected unforced changes");
}
/* Independent expected context, not derived from uxl_mod_availability.
 * Injection is deliberately render-only: no pair audio dispatch or mode
 * transition is claimed. Rotate the routes over every physical slot. */
typedef struct { uint8_t src,dst; int8_t amt; } mod_ctx_route_t;
static const mod_ctx_route_t mod_ctx_cases[][4]={
    {{MS_LFO,MD_PAIR,-64},{MS_LFO2,MD_PAIR,63},{MS_SH2,MD_PAIR,63},{MS_LFO,MD_PAIR,0}},
    {{MS_LFO,MD_PAIR,63},{MS_LFO2,MD_PAIR,-64},{MS_ENV,MD_PAIR,63},{MS_OFF,MD_PAIR,63}},
    {{MS_LFO,MD_PAIR,-64},{MS_LFO2,MD_PAIR,63},{MS_SLEW2,MD_PAIR,63},{MS_LFO,MD_OFF,63}},
    {{MS_LFO,MD_STCAP,-64},{MS_ENV,MD_STSTR,63},{MS_SH,MD_STMOTN,-64},{MS_LFO2,MD_STSCAN,63}},
    {{MS_LFO,MD_PAIR,63},{MS_ENV,MD_STSTR,-64},{MS_OFF,MD_STCAP,63},{MS_LFO2,MD_STSCAN,0}}
};
static const uint8_t mod_ctx_steps[][2]={
    {0,2},{1,2},{2,2},{3,2},{3,3},{2,3},{1,3},{0,3},{0,4},{0,3}
};
static uint8_t mod_ctx_expected(const mod_ctx_route_t *r,unsigned pc,unsigned mode)
{
    if(r->dst==MD_PAIR){
        if(r->src!=MS_LFO&&r->src!=MS_LFO2)return UXL_MOD_PAIR_SOURCE;
        if(!pc)return UXL_MOD_PAIR_OFF;
        return pc==1u?UXL_MOD_PAIR_TRACK:UXL_MOD_AVAILABLE;
    }
    if(r->dst>=MD_STCAP&&r->dst<=MD_STSCAN)
        return mode==3u?UXL_MOD_AVAILABLE:UXL_MOD_STASIS_MODE;
    return UXL_MOD_AVAILABLE;
}
static const char *mod_ctx_status(const mod_ctx_route_t *r,unsigned reason)
{
    if(!r->src)return "NO SOURCE";
    if(!r->dst)return "NO DEST";
    if(!r->amt)return "AMOUNT ZERO / NO ROUTE";
    switch(reason){
    case UXL_MOD_PAIR_SOURCE:return "PAIR: LFO1/LFO2 ONLY";
    case UXL_MOD_PAIR_OFF:return "PAIR OFF";
    case UXL_MOD_PAIR_TRACK:return "NOT A PAIR TRACK";
    case UXL_MOD_STASIS_MODE:return "SELECT STASIS MODE";
    default:assert(reason==UXL_MOD_AVAILABLE);return "CONFIGURED ROUTE";
    }
}
static void mod_context_pages(void)
{
    seq_stop();project_init_runtime();memset(&uxl,0,sizeof uxl);
    web_buttons(0);web_keys(0);ml_off();context();pl_committed.profile=PL_FULL;
    const unsigned pg=page_of("MOD");
    const unsigned old_on=ep.on,old_a=ep.a,old_b=ep.b;
    const int16_t old_mode=song.g[G_RTYPE];
    unsigned frames=0,transitions=0;
    for(unsigned t=0;t<NTRK;t++){
        song.sel=t;build_enter(pg);mod_ui_slot=0;ui_input();
        ui.hot_t=0;uxl.hot_t=0;
        const uint16_t accent=lcd_colour(T_ACCENT),mid=lcd_colour(T_MID),
                       bg=lcd_colour(T_BG),text=lcd_colour(T_TEXT);
        for(unsigned c=0;c<NELEM(mod_ctx_cases);c++){
            mod_ctx_route_t routes[4];
            for(unsigned k=0;k<NMSLOT;k++){
                routes[k]=mod_ctx_cases[c][(k+t)%NMSLOT];
                int16_t *p=&TSEL->p[P_M1SRC+3u*k];
                p[0]=routes[k].src;p[1]=routes[k].dst;p[2]=routes[k].amt;
            }
            for(unsigned slot=0;slot<NMSLOT;slot++){
                mod_ui_slot=slot;
                unsigned prior_reason=255u,prior_blocked=255u,prior_dormant=255u;
                for(unsigned q=0;q<NELEM(mod_ctx_steps);q++){
                    const unsigned pc=mod_ctx_steps[q][0],mode=mod_ctx_steps[q][1];
                    ep.on=pc!=0u;
                    ep.a=pc==2u?t:(t+1u)%NTRK;
                    ep.b=pc==3u?t:(t+2u)%NTRK;
                    song.g[G_RTYPE]=(int16_t)mode;
                    unsigned mask=0,blocked=0,dormant=0,reason=0;
                    for(unsigned k=0;k<NMSLOT;k++){
                        const mod_ctx_route_t *r=&routes[k];
                        unsigned why=mod_ctx_expected(r,pc,mode);
                        if(k==slot)reason=why;
                        if(r->src&&r->dst&&r->amt){
                            mask|=1u<<k;if(why!=UXL_MOD_AVAILABLE)blocked|=1u<<k;
                            if(why==UXL_MOD_PAIR_OFF||why==UXL_MOD_PAIR_TRACK||why==UXL_MOD_STASIS_MODE)dormant|=1u<<k;
                        }
                    }
                    const mod_ctx_route_t *r=&routes[slot];
                    const unsigned ready=!!(mask&(1u<<slot))&&!(blocked&(1u<<slot));
                    const char *want=mod_ctx_status(r,reason);
                    const unsigned on=ep.on,a=ep.a,b=ep.b;
                    const uint32_t seed=rng_state;
                    take(&before);
                    ui.force=0;build_draw(q==0u);
                    take(&after);assert(!memcmp(&before,&after,sizeof before)&&seed==rng_state);
                    assert(ep.on==on&&ep.a==a&&ep.b==b&&song.sel==t&&mod_ui_slot==slot);
                    assert(uxl_chorus_frame_on==18u);
                    uxl_mod_snap_t v=mod_snap();
                    assert(v.track==t&&v.slot==slot&&v.src==r->src&&v.dst==r->dst&&v.amt==r->amt);
                    assert(v.mask==mask&&v.blocked==blocked&&v.dormant==dormant&&v.availability==reason);
                    assert(str_eq(uxl_mod_status(&v),want));
                    /* Actual framebuffer: route edge, all four occupancy
                     * indicators and status glyphs, not just snapshot bits. */
#if CARAVEL_TRACK_RAILS
                    /* calm MOD (B style): four slot boxes, and the status in words only when the route does not work */
                    const uint16_t *p=web_screen(),raise=lcd_colour(T_RAISE);
                    for(unsigned k=0;k<NMSLOT;k++){
                        const unsigned x=62u+42u*k;
                        const unsigned occupied=!!(mask&(1u<<k)),crossed=!!(blocked&(1u<<k));
                        if(occupied&&!crossed)assert(p[40*240+x+3u]==(k==slot?accent:raise));
                        else assert(p[34*240+x+10u]==mid);
                    }
                    if(!(ready&&r->amt))assert(line_in(T_TEXT,want,178));
#else
                    const uint16_t *p=web_screen();
                    assert(p[108*240+100]==(ready?accent:bg));
                    assert(p[109*240+100]==(ready?accent:bg));
                    assert(p[112*240+100]==(ready?accent:bg));
                    for(unsigned k=0;k<NMSLOT;k++){
                        const unsigned x=127u+26u*k;
                        const unsigned occupied=!!(mask&(1u<<k)),crossed=!!(blocked&(1u<<k));
                        assert(p[36*240+x+8u]==(occupied&&!crossed?accent:mid));
                        const unsigned gx=(unsigned)(4+UXL_I+(UXL_I?2:0))+(unsigned)(118-UXL_I*2+(UXL_I?2:0))*(k%2u),gy=168u+15u*(k/2u);
                        if(!crossed)assert(p[(gy+9u)*240u+gx+60u]==(occupied?accent:bg));
                        else if(dormant&(1u<<k)){
                            assert(p[(gy+7u)*240u+gx+60u]==text);
                            assert(p[(gy+7u)*240u+gx+62u]==bg);
                            assert(p[(gy+7u)*240u+gx+64u]==text);
                        }else assert(p[(gy+7u)*240u+gx+62u]==text);
                        const uint16_t inner=crossed?text:occupied?accent:bg;
                        assert(p[37*240+x+4u]==inner&&p[37*240+x+15u]==inner);
                        assert(p[44*240+x+4u]==inner&&p[44*240+x+15u]==inner);
                    }
                    assert(line_in(ready?T_TEXT:T_MID,want,119));
#endif
                    if(q!=0u){
                        if(blocked!=prior_blocked||dormant!=prior_dormant||(reason!=prior_reason&&(mask&(1u<<slot))))assert(changed());
                        transitions++;
                    }
                    keep();
                    ui.force=0;build_draw(0);
                    take(&after);assert(!memcmp(&before,&after,sizeof before)&&seed==rng_state);
                    assert(ep.on==on&&ep.a==a&&ep.b==b&&mod_ui_slot==slot);
                    assert(!changed());uxl_mod_snap_t repeat=mod_snap();
                    assert(!memcmp(&v,&repeat,sizeof v));
                    prior_reason=reason;prior_blocked=blocked;prior_dormant=dormant;frames++;
                }
            }
        }
        ep.on=old_on;ep.a=old_a;ep.b=old_b;song.g[G_RTYPE]=old_mode;
    }
    assert(frames==NTRK*NELEM(mod_ctx_cases)*NMSLOT*NELEM(mod_ctx_steps));
    assert(transitions==NTRK*NELEM(mod_ctx_cases)*NMSLOT*(NELEM(mod_ctx_steps)-1u));
    context();
    printf("PASS MOD context: %u frames + stable repeats, %u unforced transitions\n",frames,transitions);
}
/* Only configured engine state is injected, never an actual engine swap.
 * All eight engine destinations have nonzero span in the six current engines.
 * For each destination/engine pair rotate through all slots over four tracks;
 * within a requested engine sweep only the effective engine changes. */
static void mod_engine_context_pages(void)
{
    static const uint8_t engines[]={0,ENGI_PHYS,ENGI_SEM,ENGI_HADES,ENGI_DRONE,ENGI_ENSEMBLE};
    static const uint8_t dest[]={MD_SHP,MD_E1,MD_E1+1u,MD_E1+2u,MD_E1+3u,
                                 MD_E1+4u,MD_E1+5u,MD_E1+6u,MD_E1+7u,MD_CUT};
    seq_stop();project_init_runtime();memset(&uxl,0,sizeof uxl);
    web_buttons(0);web_keys(0);ml_off();context();pl_committed.profile=PL_FULL;
    const unsigned pg=page_of("MOD");
    unsigned frames=0,transitions=0;
    for(unsigned t=0;t<NTRK;t++){
        song.sel=t;build_enter(pg);mod_ui_slot=0;ui_input();
        ui.hot_t=0;uxl.hot_t=0;
        const uint8_t req=TSEL->eng_req,eff=TSEL->engine;
        TSEL->p[P_E0]=(int16_t)(t==3u?4:0);                 /* PHYS: MODAL, and BBD, which has a shape */
        const uint16_t accent=lcd_colour(T_ACCENT),bg=lcd_colour(T_BG),
                       mid=lcd_colour(T_MID),text=lcd_colour(T_TEXT);
        for(unsigned d=0;d<NELEM(dest);d++){
            for(unsigned r=0;r<NELEM(engines);r++){
                const unsigned slot=(t+d+r)%NMSLOT;
                mod_ui_slot=slot;TSEL->eng_req=engines[r];
                for(unsigned k=0;k<NMSLOT;k++){
                    int16_t *p=&TSEL->p[P_M1SRC+3u*k];
                    p[0]=MS_LFO;p[1]=k==slot?dest[d]:MD_CUT;p[2]=k==slot?-64:63;
                }
                unsigned prior=255u;
                for(unsigned e=0;e<NELEM(engines);e++){
                    TSEL->engine=engines[e];
                    unsigned why=UXL_MOD_AVAILABLE;
                    if(dest[d]!=MD_CUT){
                        if(r!=e)why=UXL_MOD_PENDING;
                        else if(dest[d]==MD_SHP&&engines[e]==ENGI_PHYS&&TSEL->p[P_E0]<4)why=UXL_MOD_NO_SHAPE;
                    }
                    const unsigned blocked=why!=UXL_MOD_AVAILABLE?1u<<slot:0u;
                    const char *want=why==UXL_MOD_PENDING?"ENGINE CHANGE PENDING":
                        why==UXL_MOD_NO_SHAPE?"NO SHP IN PHYS":"CONFIGURED ROUTE";
                    const uint32_t seed=rng_state;
                    take(&before);ui.force=0;build_draw(e==0u);
                    take(&after);assert(!memcmp(&before,&after,sizeof before)&&seed==rng_state);
                    assert(TSEL->eng_req==engines[r]&&TSEL->engine==engines[e]&&song.sel==t);
                    assert(uxl_chorus_frame_on==18u);
                    uxl_mod_snap_t v=mod_snap();
                    assert(v.slot==slot&&v.track==t&&v.src==MS_LFO&&v.dst==dest[d]&&v.amt==-64);
                    assert(v.mask==15u&&v.blocked==blocked&&v.availability==why);
                    assert(str_eq(uxl_mod_status(&v),want));
#if CARAVEL_TRACK_RAILS
                    {
                        const uint16_t *p=web_screen(),raise=lcd_colour(T_RAISE);
                        for(unsigned k=0;k<NMSLOT;k++){
                            const unsigned x=62u+42u*k,crossed=!!(blocked&(1u<<k));
                            if(!crossed)assert(p[40*240+x+3u]==(k==slot?accent:raise));
                            else assert(p[34*240+x+10u]==mid);
                        }
                        if(blocked)assert(line_in(T_TEXT,want,178));
                    }
#else
                    const uint16_t *p=web_screen();
                    assert(p[108*240+100]==(blocked?bg:accent));
                    assert(p[112*240+100]==bg);
                    for(unsigned k=0;k<NMSLOT;k++){
                        const unsigned x=127u+26u*k,crossed=!!(blocked&(1u<<k));
                        assert(p[36*240+x+8u]==(crossed?mid:accent));
                        assert(p[37*240+x+4u]==(crossed?text:accent));
                    }
                    assert(line_in(blocked?T_MID:T_TEXT,want,119));
#endif
                    if(e){if(why!=prior)assert(changed());transitions++;}
                    keep();ui.force=0;build_draw(0);
                    take(&after);assert(!memcmp(&before,&after,sizeof before)&&seed==rng_state);
                    assert(!changed());uxl_mod_snap_t again=mod_snap();
                    assert(!memcmp(&v,&again,sizeof v));
                    prior=why;frames++;
                }
            }
        }
        TSEL->eng_req=req;TSEL->engine=eff;
    }
    assert(frames==NTRK*NELEM(dest)*NELEM(engines)*NELEM(engines));
    assert(transitions==NTRK*NELEM(dest)*NELEM(engines)*(NELEM(engines)-1u));
    context();
    printf("PASS MOD engine context: %u frames + stable repeats, %u unforced transitions\n",frames,transitions);
}
/* SHP is stored in every engine, but PHYS has no SHP consumer, but for BBD and B.LOOP (MODEL 4, 5: track 4).
 * Rotate signs/polarities over the tracks. Change only effective engine
 * within each sweep to exercise unforced redraw and pending transitions. */
static void direct_shape_pages(void)
{
    static const uint8_t engines[]={0,ENGI_PHYS,ENGI_SEM,ENGI_HADES,ENGI_DRONE,ENGI_ENSEMBLE};
    static uint16_t got[240*240];
    seq_stop();project_init_runtime();memset(&uxl,0,sizeof uxl);
    web_buttons(0);web_keys(0);ml_off();context();pl_committed.profile=PL_FULL;
    const unsigned pg=page_of("LFO DEST");
    const unsigned g=uxl_shared_group_for_id(UXL_MOVE,UXL_SHARED_LFO_DEST);
    unsigned frames=0,transitions=0;
    for(unsigned mode=0;mode<3u;mode++)for(unsigned t=0;t<NTRK;t++){
        song.sel=t;
        if(mode==2u)build_enter(pg);
        else{context();if(mode)uxl_group_set(UXL_MOVE,g);}
        const uint8_t req=TSEL->eng_req,eff=TSEL->engine;
        TSEL->p[P_LD_SHP]=(int16_t)(t==0u?-64:t==1u?63:t==2u?0:17);
        TSEL->p[P_E0]=(int16_t)(t==3u?4:0);
        TSEL->p[P_LPOL]=(int16_t)(t&1u);
        for(unsigned r=0;r<NELEM(engines);r++){
            TSEL->eng_req=engines[r];
            unsigned prior=255u;
            for(unsigned e=0;e<NELEM(engines);e++){
                TSEL->engine=engines[e];
                const unsigned why=r!=e?UXL_LFO_SHP_PENDING:engines[e]==ENGI_PHYS&&TSEL->p[P_E0]<4?UXL_LFO_SHP_UNAVAILABLE:0u;
                const char *cue=why==UXL_LFO_SHP_PENDING?"ENGINE CHANGE PENDING":why==UXL_LFO_SHP_UNAVAILABLE?"NO SHP IN PHYS":0;
                uint32_t seed=rng_state;
                take(&before);ui.force=0;
                if(mode==2u)build_draw(!e);else draw(!e);
                take(&after);assert(!memcmp(&before,&after,sizeof before)&&seed==rng_state);
                assert(uxl_chorus_frame_on==(mode?16u:11u));
                uxl_lfo_snap_t v=snap();
                assert((v.flags&(UXL_LFO_SHP_PENDING|UXL_LFO_SHP_UNAVAILABLE))==why&&v.shp==TSEL->p[P_LD_SHP]&&v.track==t);
                assert(cue?str_eq(uxl_lfo_shape_cue(v.flags),cue):!uxl_lfo_shape_cue(v.flags));
                if(e){if(why!=prior)assert(changed());transitions++;}
                /* Compare the actual SHP row's interior to its expected
                 * cue or configured range, excluding the label and adjacent row. */
                int y=UXL_LFO_ROW+(mode?2:3)*UXL_LFO_ROW_H;
                char want[40]={0};
                if(!mode){
                    char raw[24];const char *unit;uint8_t named=fmt_named;
                    param_format(&TP[P_LD_SHP],v.shp,raw,&unit);
                    if(unit&&*unit)str_cpy(raw+str_len(raw),unit,sizeof raw-str_len(raw));
                    fmt_named=named;
                    uxl_lfo_add(want,sizeof want,v.shp?raw:"NO DIRECT");
                    uxl_lfo_add(want,sizeof want,"  ");
                    uxl_lfo_add(want,sizeof want,cue?cue:"ON LFO DEST");
                }else if(cue)str_cpy(want,cue,sizeof want);
                memcpy(got,web_screen(),sizeof got);
                cv_begin(240,12,T_BG);cv_bg=T_BG;cv_oy=0;
                if(!mode||cue)cv_free_text(49,0,&AF_S,want,T_MID,T_BG,188);
                else uxl_lfo_range(3u,0,v.shp,t&1u);
#if UXL_B_RAILS
                if(uxl_rails_page()){cv_oy=-y;uxl_b_rails_paint();cv_oy=0;}   /* the rail lanes cross the compared row */
#endif
                cv_blit(0,y);
                for(int yy=3;yy<11;yy++)
                    assert(!memcmp(got+(y+yy)*240+49,web_screen()+(y+yy)*240+49,188*sizeof got[0]));
                memcpy((void*)web_screen(),got,sizeof got);
                keep();ui.force=0;
                if(mode==2u)build_draw(0);else draw(0);
                take(&after);assert(!memcmp(&before,&after,sizeof before)&&seed==rng_state);
                assert(!changed());uxl_lfo_snap_t again=snap();
                assert(!memcmp(&v,&again,sizeof v));
                prior=why;frames++;
            }
        }
        TSEL->eng_req=req;TSEL->engine=eff;
    }
    assert(frames==3u*NTRK*NELEM(engines)*NELEM(engines));
    assert(transitions==3u*NTRK*NELEM(engines)*(NELEM(engines)-1u));
    context();
    printf("PASS direct SHP context: %u frames + stable repeats, %u unforced transitions\n",frames,transitions);
}
static unsigned dest_k3_gauge_pixels(uint16_t bg)
{
    const uint16_t *pixels=web_screen();
    unsigned ink=0;
    /* Gauge interior, excluding the label, value and neighbouring rows. */
    for(int y=66;y<79;y++)
        for(int x=84;x<119;x++)
            ink+=pixels[y*240+x]!=bg;
    return ink;
}
/* All newly registered MOVE pages use the same configured body and real
 * owner/slot in PLAY and BUILD. No new persisted reference or selector write. */
static void move_shared_pages(void)
{
    static const struct { uint16_t id; const char *name; uint8_t body; uint8_t kind; uint16_t target[4]; } pages[]={
        {UXL_LFO_SOURCE_ID,"LFO",12,HP_TRACK,{P_LRATE,P_LWAVE,P_LPHASE,P_LFADE}},
        {UXL_LFO_SYNC_ID,"LFO SYNC",13,HP_TRACK,{P_LSYNC,P_LTRIG,P_LPOL,0xffffu}},
        {UXL_LFO2_SOURCE_ID,"LFO2",14,HP_LFO2,{L2_FIRST+L2_RATE,L2_FIRST+L2_WAVE,L2_FIRST+L2_PHASE,L2_FIRST+L2_FADE}},
        {UXL_LFO2_SYNC_ID,"LFO2 SYNC",15,HP_LFO2,{L2_FIRST+L2_SYNC,L2_FIRST+L2_TRIG,L2_FIRST+L2_POL,0xffffu}},
        {UXL_MOD_ID,"MOD",18,HP_TRACK,{0xffffu,P_M1SRC,P_M1DST,P_M1AMT}}
    };
    static uint16_t expected[169*240];
    static int16_t raw[NTRK][P_COUNT],globals[G_COUNT];
    static lfo2_config_t cfg[NTRK];
    static uint8_t runtime[sizeof lfo2_state];
    seq_stop();project_init_runtime();memset(&uxl,0,sizeof uxl);
    web_buttons(0);web_keys(0);ml_off();context();pl_committed.profile=PL_FULL;
    for(unsigned t=0;t<NTRK;t++)for(unsigned j=0;j<NELEM(pages);j++){
        song.sel=t;
        unsigned pg=page_of(pages[j].name),group=uxl_shared_group_for_id(UXL_MOVE,pages[j].id),area,actual;
        assert(group<uxl_area_ng(UXL_MOVE)&&uxl_play_page_find(&PAGES[pg],&area,&actual));
        assert(area==UXL_MOVE&&actual==group);
        mod_ui_slot=t;
        build_enter(pg);build_draw(1);memcpy(expected,web_screen()+28*240,sizeof expected);
        context();uxl_group_set(UXL_MOVE,group);
        ui.page=(uint8_t)page_of("LFO DEST"); /* retained unrelated BUILD page */
        take(&before);memcpy(cfg,lfo2_config,sizeof cfg);memcpy(runtime,lfo2_state,sizeof runtime);
        uint32_t seed=rng_state;
        draw(1);take(&after);
        assert(!memcmp(&before,&after,sizeof before)&&rng_state==seed);
        assert(!memcmp(cfg,lfo2_config,sizeof cfg)&&!memcmp(runtime,lfo2_state,sizeof runtime));
        assert(uxl_chorus_frame_on==pages[j].body);
        assert(!memcmp(expected,web_screen()+28*240,sizeof expected));
        keep();ui.force=0;draw(0);assert(!changed());
        for(unsigned k=0;k<4u;k++){
            uxl_tg_t tg[4];uxl_group(UXL_MOVE,group,tg);
            uint16_t id=pages[j].target[k];
            if(pages[j].id==UXL_MOD_ID&&k)id+=(uint16_t)(3u*mod_ui_slot);
            for(unsigned tr=0;tr<NTRK;tr++)memcpy(raw[tr],trk[tr].p,sizeof raw[tr]);
            memcpy(globals,song.g,sizeof globals);memcpy(cfg,lfo2_config,sizeof cfg);
            uint32_t flash=web_flash_writes;
            if(id==0xffffu){
                assert(!tg[k].kind);unsigned was=mod_ui_slot,journal=uxl.mom;
                web_enc(EN_K1+k,3);ui_input();
                assert(mod_ui_slot==(pages[j].id==UXL_MOD_ID&&was<3u?was+1u:was));
                assert(uxl.mom==journal);
                if(pages[j].id==UXL_MOD_ID){
                    was=mod_ui_slot;fm1_in.buttons=1u<<panel.btn[B_LFO];uxl_knob(k,-1);
                    assert(mod_ui_slot==(was?was-1u:0u)&&uxl.mom==journal);
                    fm1_in.buttons=0;uxl_mom_poll();
                }
            }else{
                hp_ref_t r=uxl_ref(&tg[k]);assert(r.kind==pages[j].kind&&r.track==t&&r.id==id);
                const param_desc_t *d=hp_desc(r);assert(d&&d->min<d->max);
                const uint8_t *order=enum_order(d);
                hp_set(r,d->min+(order?order[0]:0),0);
                int32_t initial=hp_get(r);
                web_enc(EN_K1+k,1);ui_input();
                assert(hp_get(r)!=initial&&uxl.hot_k==k&&uxl.hot_t);
                if(r.kind==HP_TRACK)raw[t][id]=hp_get(r);
                else cfg[t].p[id-L2_FIRST]=(uint8_t)hp_get(r);
                int32_t was=hp_get(r);unsigned slot=mod_ui_slot;
                fm1_in.buttons=1u<<panel.btn[B_LFO];uxl_knob(k,-1);
                assert(uxl.mom&&hp_get(r)!=was);
                /* A different current owner and slot must not retarget undo. */
                song.sel=(t+1u)%NTRK;mod_ui_slot=(slot+1u)%NMSLOT;
                fm1_in.buttons=0;uxl_mom_poll();assert(!uxl.mom&&hp_get(r)==was);
                song.sel=t;mod_ui_slot=slot;
            }
            for(unsigned tr=0;tr<NTRK;tr++)assert(!memcmp(raw[tr],trk[tr].p,sizeof raw[tr])&&!trk[tr].nheld);
            assert(!memcmp(globals,song.g,sizeof globals)&&!memcmp(cfg,lfo2_config,sizeof cfg)&&web_flash_writes==flash);
        }
        uxl.pv=1;assert(uxl_compact_play_body()!=pages[j].body);uxl.pv=0;
        uxl.lvl=1;assert(uxl_compact_play_body()!=pages[j].body);uxl.lvl=0;
        uxl.cap_view=1;assert(uxl_compact_play_body()!=pages[j].body);uxl.cap_view=0;
    }
    context();puts("PASS new shared MOVE pages, actual knobs and owner-specific momentary");
}
static void dest_gauge_and_fade(void)
{
    static const int16_t shapes[]={-64,0,63};
    static const struct { uint8_t requested,effective,blocked; } states[]={
        {0,0,0}, {ENGI_PHYS,ENGI_PHYS,1}, {ENGI_PHYS,0,1}
    };
    const unsigned pg=page_of("LFO DEST");
    const unsigned g=uxl_shared_group_for_id(UXL_MOVE,UXL_SHARED_LFO_DEST);
    for(unsigned build=0;build<2u;build++)for(unsigned t=0;t<NTRK;t++){
        seq_stop();project_init_runtime();memset(&uxl,0,sizeof uxl);
        web_buttons(0);web_keys(0);ml_off();context();pl_committed.profile=PL_FULL;
        song.sel=t;
        if(build)build_enter(pg);else uxl_group_set(UXL_MOVE,g);
        for(unsigned e=0;e<NELEM(states);e++){
            TSEL->eng_req=states[e].requested;
            TSEL->p[P_E0]=0;                                /* PHYS: MODAL, without a shape */
            TSEL->engine=states[e].effective;
            for(unsigned s=0;s<NELEM(shapes);s++){
                TSEL->p[P_LD_SHP]=shapes[s];ui.hot_t=0;uxl.hot_t=0;
                if(build)build_draw(1);else draw(1);
                const unsigned ink=dest_k3_gauge_pixels(lcd_colour(T_BG));
                if(states[e].blocked)assert(ink==0&&"blocked DEST K3 draws no gauge");
                else assert(ink>0&&"available DEST K3 draws a gauge");
            }
        }
        TSEL->eng_req=TSEL->engine=0;
        TSEL->p[P_LFADE]=40;
        if(build)build_draw(1);else draw(1);
        assert(line_in(T_TEXT,"FADE IN: NEW PHRASE",80));
        TSEL->p[P_LFADE]=0;
        if(build)build_draw(1);else draw(1);
        assert(line_in(T_TEXT,"LFO1: SET RANGES, NOT LIVE",80));
    }
    context();
    puts("PASS LFO DEST blocked K3 gauge and phrase fade note");
}
/* EVOLVE keeps the text header with one dot per MOVE view. Five more shared
 * pages must not push the area name into the track role glyph (x8..19). */
static void evolve_header_clear_of_role(void)
{
    seq_stop();project_init_runtime();memset(&uxl,0,sizeof uxl);
    web_buttons(0);web_keys(0);ml_off();context();pl_committed.profile=PL_FULL;
    unsigned seen=0;
    for(uint32_t pos=0;pos<uxl_view_ng(UXL_MOVE);pos++){
        context();uxl_group_set(UXL_MOVE,uxl_view_at(UXL_MOVE,pos));
        draw(1);
        if(uxl_chorus_frame_on)continue;
        const uint16_t *p=web_screen();
        for(unsigned y=28;y<43;y++)
            for(unsigned x=20;x<22;x++)assert(p[y*240+x]==p[28*240+0]);
        seen++;
    }
    assert(seen==5u);
    context();puts("PASS EVOLVE header clear of the track role glyph");
}
/* P08 native integration: actual handlers, catalog, and framebuffer. */
static void evolve_p08(void)
{
    seq_stop();project_init_runtime();memset(&uxl,0,sizeof uxl);web_buttons(0);web_keys(0);ml_off();context();
    song.sel=0;pl_committed.profile=PL_FULL;hp_eng_ovr=255u;hp_rm_reset_all();
    uint32_t g=uxl_shared_group_for_id(UXL_MOVE,UXL_SPRINGS_ID);
    assert(g<uxl_area_ng(UXL_MOVE)&&uxl_view_member(UXL_MOVE,g));
    uxl_group_set(UXL_MOVE,3u);take(&before);uxl_select(1);take(&after);
    assert(!memcmp(&before,&after,sizeof before)&&uxl_group_now()==g&&uxl_el_page2()&&uxl_ev_group()==2);
    uxl_select(-1);assert(uxl_group_now()==3u&&!uxl_el_page2());
    pl_committed.profile=PL_ESSENTIAL;uxl.ev=2;uxl_ev_a4(1);
    assert(uxl_group_now()==3u&&uxl_el_page2());
    uxl_ev_a4(1);assert(!uxl_el_page2());
    pl_committed.profile=PL_FULL;uxl_ev_a4(1);assert(uxl_group_now()==g);
    uxl_ev_a4(1);assert(uxl_group_now()==3u&&!uxl_el_page2());
    /* K4 on SPRINGS is explicitly empty, not the retained BUILD parameter. */
    uxl_group_set(UXL_MOVE,g);take(&before);uxl_knob(3,1);take(&after);
    assert(!memcmp(&before,&after,sizeof before));
    /* Real target identity and per-track origins. */
    hp_ref_t typed=hp_track_ref(0,P_E0,0),raw={.kind=HP_TRACK,.track=0,.id=P_E0,.engine=255};
    assert(hp_rm_same(typed,raw));raw.track=1;assert(!hp_rm_same(typed,raw));raw.track=0;
    hp_rm.scope=HP_RM_TRACK;hp_eng[1].used=1;assert(hp_rm_scope_busy(HP_RM_ALL));assert(!hp_rm_scope_busy(HP_RM_ROW));
    assert(action_scope_lock_mask(HP_RM_TRACK)==2u);
    hp_eng[1].used=0;hp_rm.used=1;hp_rm.state=HP_RM_DONE;
    assert(action_scope_lock_mask(HP_RM_TRACK)==3u);
    action_bank=0;action_setup_turn(2,1);assert(hp_rm.scope==HP_RM_TRACK&&hp_rm.used==1);
    hp_rm_reset_all();
    /* Real BUILD INTERACT path is membership-only, including first removal. */
    build_enter(page_of("ENV"));uxl.inter=1;uxl.uset=0;
    hp_track_t original=hp.track[0];
    take(&before);uxl_inter_knob(0,-1);assert(!memcmp(&original,&hp.track[0],sizeof original)&&!uxl.uset);
    uxl_inter_knob(0,1);assert((uxl.uset&1u)&&uxl_set_count(0)==1u);
    uxl_inter_knob(0,1);assert(uxl_set_count(0)==1u);
    uxl_ev_targets_t count=uxl_ev_targets();assert(count.total==1u&&count.family[FAM_ENV]==1u);
    uxl_inter_draw();take(&after);assert(!memcmp(&before,&after,sizeof before));
    hp_ref_t writer;assert(uxl_inter_ref(0,&writer));
    assert(str_eq(uxl_inter_writer(writer),"--"));
    hp_rm.count=1;hp_rm.cell[0].ref=writer;hp_rm.cell[0].released=0;
    hp_rm.state=HP_RM_RANDOM;assert(str_eq(uxl_inter_writer(writer),"RND"));
    char line[32];assert(uxl_writer_line(0,line)&&str_eq(line,"W 1RND"));
    /* Source-line ownership follows the real PLAY mapping, not BUILD's page. */
    uxl.play=1;uxl.area=UXL_SHAPE;uxl_group_set(UXL_SHAPE,0);
    assert(uxl_writer_line(1,line)&&str_eq(line,"W 1RND"));
    uxl.area=UXL_MOVE;uxl_group_set(UXL_MOVE,1);
    assert(!uxl_writer_line(1,line)&&!line[0]);
    uxl.play=0;
    hp_rm.state=HP_RM_RETURN;assert(str_eq(uxl_inter_writer(writer),"BACK"));
    hp_rm.state=HP_RM_RECALL;assert(str_eq(uxl_inter_writer(writer),"SCENE"));
    hp_rm.state=HP_RM_FROZEN;assert(str_eq(uxl_inter_writer(writer),"HOLD"));
    hp_rm.cell[0].released=1;assert(str_eq(uxl_inter_writer(writer),"--"));
    assert(!uxl_writer_line(0,line)&&!line[0]&&uxl_set_count(0)==1u);
    hp_rm.cell[0].released=0;hp_rm.state=HP_RM_DONE;
    assert(str_eq(uxl_inter_writer(writer),"--"));hp_rm_reset_all();
    uxl_inter_knob(0,-1);assert(!(uxl.uset&1u));
    /* All EVOLVE views are read-only even with real selected and blocked states. */
    context();pl_committed.profile=PL_FULL;hp_rm_reset_all();
    for(uint32_t pos=0;pos<uxl_view_ng(UXL_MOVE);pos++){
        uxl_group_set(UXL_MOVE,uxl_view_at(UXL_MOVE,pos));
        if(uxl_ev_group()<0)continue;
        hp_et_cfg_t times=hp_el_times_track[0];hp_elastic_cfg_t cfg=hp_el_cfg_track[0];
        uint8_t bank=action_bank,setup=hp_el_setup_page;
        take(&before);draw(1);take(&after);
        assert(!memcmp(&before,&after,sizeof before));
        assert(!memcmp(&times,&hp_el_times_track[0],sizeof times)&&!memcmp(&cfg,&hp_el_cfg_track[0],sizeof cfg));
        assert(action_bank==bank&&hp_el_setup_page==setup);
    }
    context();puts("PASS P08 navigation, scope, membership and read-only EVOLVE frames");
}
/* Actual button/encoder paths and audio keyboard polling, not direct verb calls. */
static void p08_ticks(uint32_t n)
{
    while(n--)web_render(44);
}
static void p08_no_notes(void)
{
    for(uint32_t t=0;t<NTRK;t++)assert(!trk[t].nheld);
    for(uint32_t k=0;k<4u;k++)assert(kb_note[action_keys[k]]==KB_SILENT||!(fm1_in.notes&(1u<<action_keys[k])));
}
/* Real BUILD catalog, 32 distinct targets, cap/duplicate/removal and
 * independent selected-track membership. No fabricated parameter IDs. */
static void evolve_p08_capacity(void)
{
    seq_stop();project_init_runtime();memset(&uxl,0,sizeof uxl);
    web_buttons(0);web_keys(0);ml_off();context();ui_input();
    song.sel=0;pl_committed.profile=PL_FULL;hp_eng_ovr=255u;hp_rm_reset_all();
    hp_ref_t refs[33];uint8_t pages[33],knobs[33];uint32_t n=0;
    for(uint32_t p=0;p<NPAGES&&n<33u;p++){
        build_enter(p);if(!page_visible(p))continue;
        for(uint32_t k=0;k<4u&&n<33u;k++){
            hp_ref_t r;if(!uxl_inter_ref(k,&r))continue;
            uint32_t i=0;for(;i<n;i++)if(uxl_ref_same(refs[i],r))break;
            if(i!=n)continue;
            refs[n]=r;pages[n]=(uint8_t)p;knobs[n++]=(uint8_t)k;
        }
    }
    assert(n==33u);take(&before);
    for(uint32_t i=0;i<32u;i++){
        build_enter(pages[i]);uxl.inter=1;uxl_inter_knob(knobs[i],1);
        assert(uxl_set_count(0)==i+1u&&uxl_ev_targets().total==i+1u);
    }
    hp_track_t full=hp.track[0];
    build_enter(pages[0]);uxl.inter=1;uxl_inter_knob(knobs[0],1);
    assert(!memcmp(&full,&hp.track[0],sizeof full));
    build_enter(pages[32]);uxl.inter=1;uxl_inter_knob(knobs[32],1);
    assert(!memcmp(&full,&hp.track[0],sizeof full)&&uxl_ev_targets().total==32u);
    build_enter(pages[0]);uxl.inter=1;uxl_inter_knob(knobs[0],-1);
    assert(uxl_set_count(0)==31u&&uxl_ev_targets().total==31u);
    build_enter(pages[32]);uxl.inter=1;uxl_inter_knob(knobs[32],1);
    assert(uxl_set_count(0)==32u&&uxl_ev_targets().total==32u);
    take(&after);assert(!memcmp(&before,&after,sizeof before));
    track_select(1);build_enter(page_of("ENV"));uxl.inter=1;
    uxl_inter_knob(0,1);assert(uxl_set_count(1)==1u&&uxl_ev_targets().total==1u);
    track_select(0);assert(uxl_set_count(0)==32u&&uxl_ev_targets().total==32u);
    context();puts("PASS P08 real target catalog, duplicate/cap/remove and track isolation");
}
/* A historical/custom HOME set can have multiple stored cells for
 * the same target. Membership and capacity use canonical identities;
 * explicit removal must not touch an inactive engine or spring row. */
static void evolve_p08_aliases(void)
{
    seq_stop();project_init_runtime();memset(&uxl,0,sizeof uxl);
    web_buttons(0);web_keys(0);ml_off();context();ui_input();
    song.sel=0;pl_committed.profile=PL_FULL;hp_eng_ovr=255u;hp_rm_reset_all();
    build_enter(page_of("ENV"));uxl.inter=1;
    hp_ref_t r,other;assert(uxl_inter_ref(0,&r)&&uxl_inter_ref(1,&other));
    hp_ref_t alias=r,inactive=r;
    alias.track=255u;alias.engine=trk[0].eng_req;
    inactive.engine=(uint8_t)((trk[0].eng_req+1u)%NENGINES);
    assert(uxl_ref_same(r,uxl_set_ref(0,alias))&&!uxl_ref_same(r,inactive));
    hp_track_t *h=&hp.track[0];
    memset(h->cell,0,sizeof h->cell);h->count=3;h->active=1;uxl.uset=1u;
    h->cell[0][0]=r;h->cell[1][0]=alias;h->cell[1][1]=inactive;h->cell[2][0]=other;
    h->cell[UXL_EL_ROW][0]=r; /* reserved row outside the custom set */
    hp_track_t stored=*h;
    hp_rm.scope=HP_RM_ROW;
    assert(uxl_set_count(0)==3u&&uxl_ev_targets().total==3u);
    assert(uxl_morph_has(r)&&uxl_set_row_has(0,1,r));
    song.sel=1;assert(uxl_set_count(0)==3u&&uxl_set_find(0,r,0,0));
    song.sel=0;assert(!memcmp(&stored,h,sizeof stored));
    /* If a legacy 32-row set overlaps a live reserved spring binding,
     * reject removal rather than accidentally clearing that binding. */
    h->count=HP_ROWS;hp_el_free_track[0]=1u;
    hp_track_t overlap=*h;take(&before);uxl_inter_knob(0,-1);take(&after);
    assert(!memcmp(&overlap,h,sizeof overlap)&&!memcmp(&before,&after,sizeof before));
    hp_el_free_track[0]=0;h->count=stored.count;
    take(&before);uxl_inter_knob(0,1);assert(!memcmp(&stored,h,sizeof stored));
    uxl_inter_knob(0,-1);
    assert(!uxl_set_find(0,r,0,0)&&uxl_set_count(0)==2u&&uxl_ev_targets().total==2u);
    assert(!memcmp(&h->cell[1][1],&inactive,sizeof inactive)&&!memcmp(&h->cell[2][0],&other,sizeof other));
    assert(!memcmp(&h->cell[UXL_EL_ROW][0],&r,sizeof r));
    take(&after);assert(!memcmp(&before,&after,sizeof before));
    context();puts("PASS P08 canonical INTERACT aliases and ROW owner");
}
static void evolve_p08_gestures(void)
{
    seq_stop();project_init_runtime();memset(&uxl,0,sizeof uxl);
    web_buttons(0);web_keys(0);ml_off();context();ui_input();
    song.sel=0;pl_committed.profile=PL_FULL;hp_eng_ovr=255u;hp_rm_reset_all();
    hp_rm_snapshot_clear();hp_rm.scope=HP_RM_TRACK;
    build_enter(page_of("ENV"));ui_input();
    uint32_t page=ui.page;
    /* Cancel an ARP hold on a track switch, even when the new context is
     * held long enough to otherwise arm it. A fresh press still works. */
    web_buttons(1u<<B_ARP);p08_ticks(100);track_select(1);p08_ticks(800);
    assert(!uxl.inter);web_buttons(0);p08_ticks(30);track_select(0);
    assert(ui.page==page);
    web_buttons(1u<<B_ARP);p08_ticks(800);assert(uxl.inter);
    web_buttons(0);p08_ticks(30);assert(uxl.inter&&ui.page==page);
    hp_ref_t r;assert(uxl_inter_ref(0,&r));int32_t old=hp_get(r);
    web_enc(EN_K1,1);ui_input();
    assert((uxl.uset&1u)&&uxl_set_count(0)==1u&&hp_get(r)==old);
    web_enc(EN_K1,-1);ui_input();assert(!(uxl.uset&1u)&&hp_get(r)==old);
    web_enc(EN_K1,1);ui_input();assert(uxl_set_count(0)==1u);
    web_buttons(1u<<B_ARP);p08_ticks(800);assert(!uxl.inter);
    web_buttons(0);p08_ticks(30);assert(ui.page==page);p08_no_notes();
    context();uxl_group_set(UXL_MOVE,1u);action_snap_slot=0;ui_input();
    web_buttons(1u<<B_LFO);p08_ticks(30);
    web_keys(1u<<action_keys[3]);p08_ticks(100);p08_no_notes();
    web_keys(0);p08_ticks(30);assert(action_snap_slot==1u);
    web_buttons(0);p08_ticks(30);
    assert(!hp_rm_snapshot_count(0,1));
    web_buttons(1u<<B_LFO);p08_ticks(30);
    web_keys(1u<<action_keys[3]);p08_ticks(600);p08_no_notes();
    assert(hp_rm_snapshot_count(0,1)==1u);
    /* Release LFO first: the already swallowed key must not become a note. */
    web_buttons(0);p08_ticks(30);p08_no_notes();
    web_keys(0);p08_ticks(30);assert(action_snap_slot==1u);
    /* Pending hold must not act in the track selected after the press. */
    web_buttons(1u<<B_LFO);p08_ticks(30);
    web_keys(1u<<action_keys[3]);p08_ticks(100);
    track_select(1);p08_ticks(600);p08_no_notes();
    web_keys(0);web_buttons(0);p08_ticks(30);
    assert(action_snap_slot==1u&&!hp_rm_snapshot_count(1,1));
    track_select(0);
    /* Save/load in isolated emulator NOR; no physical device writes. */
    assert(!hp_project_save(0,0));
    uxl.uset=0;hp_rm_snapshot_clear();hp_set(r,old==0?1:0,0);
    assert(hp_project_load(0));assert((uxl.uset&1u)&&uxl_set_count(0)==1u);
    assert(hp_rm_snapshot_count(0,1)==1u&&hp_get(r)==old);
    /* A project replacement must settle the old PLAY journal before it
     * restores the saved values, even if LFO is still physically down. */
    context();track_select(0);uxl.area=UXL_SHAPE;uxl_group_set(UXL_SHAPE,0);
    web_buttons(1u<<B_LFO);ui_input();web_enc(EN_K1,1);ui_input();
    assert(uxl.mom&&hp_get(r)!=old);
    project_load(0);assert(!uxl.mom&&hp_get(r)==old);
    web_buttons(0);ui_input();assert(!uxl.mom&&hp_get(r)==old);
    /* Reload the stored slot through the boot scan of emulator NOR after
     * clearing runtime target/snapshot state (not physical cold power-on). */
    hp_rm_reset_all();hp_rm_snapshot_clear();uxl.uset=0;hp_init();
    hp_autosave_boot(0);project_load(0);
    assert((uxl.uset&1u)&&uxl_set_count(0)==1u);
    assert(hp_rm_snapshot_count(0,1)==1u&&hp_get(r)==old);
    context();puts("PASS P08 physical ARP/G5, no-note, context cancellation and project/NOR roundtrip");
}
static void evolve_p08_momentary(void)
{
    seq_stop();project_init_runtime();memset(&uxl,0,sizeof uxl);
    web_buttons(0);web_keys(0);ml_off();context();ui_input();
    pl_committed.profile=PL_FULL;song.sel=0;
    for(uint32_t keep_it=0;keep_it<2u;keep_it++){
        context();track_select(0);trk[0].p[P_LRATE]=60;trk[1].p[P_ATK]=60;
        web_buttons(1u<<B_LFO);ui_input();
        web_enc(EN_K1,1);ui_input();
        int16_t rate=trk[0].p[P_LRATE];assert(rate!=60&&uxl.mom);
        track_select(1);uxl.area=UXL_SHAPE;uxl_group_set(UXL_SHAPE,0);
        web_enc(EN_K1,1);ui_input();
        int16_t atk=trk[1].p[P_ATK];assert(atk!=60&&trk[0].p[P_LRATE]==rate);
        if(keep_it){web_buttons((1u<<B_LFO)|(1u<<B_OCTUP));ui_input();assert(!uxl.mom);}
        web_buttons(0);ui_input();assert(!uxl.mom);
        assert(trk[0].p[P_LRATE]==(keep_it?rate:60));
        assert(trk[1].p[P_ATK]==(keep_it?atk:60));p08_no_notes();
    }
    /* Every PLAY overlay invalidates a held journal; clearing the overlay
     * must not resurrect it. Exercise the real momentary restore routine. */
    for(uint32_t overlay=0;overlay<8u;overlay++){
        context();track_select(0);trk[0].p[P_LRATE]=60;
        web_buttons(1u<<B_LFO);ui_input();web_enc(EN_K1,1);ui_input();
        assert(uxl.mom&&trk[0].p[P_LRATE]!=60);
        switch(overlay){
        case 0:ui.menu=1;break;
        case 1:ui.confirm=1;break;
        case 2:ui.layer=1;break;
        case 3:ui.uboot=1;break;
        case 4:uxl.pv=1;break;
        case 5:uxl.lvl=1;break;
        case 6:uxl.cap_view=1;break;
        case 7:uxl.play=0;break;
        }
        uxl_mom_poll();assert(!uxl.mom&&trk[0].p[P_LRATE]==60);
        ui.menu=ui.confirm=ui.layer=ui.uboot=0;
        uxl.pv=uxl.lvl=uxl.cap_view=0;uxl.play=1;
        web_buttons(0);ui_input();assert(!uxl.mom&&trk[0].p[P_LRATE]==60);
    }
    context();track_select(0);trk[0].p[P_LRATE]=60;
    web_buttons(1u<<B_LFO);ui_input();web_enc(EN_K1,1);ui_input();
    assert(uxl.mom&&trk[0].p[P_LRATE]!=60);
    web_buttons(1u<<B_OCTUP);ui_input();
    assert(!uxl.mom&&trk[0].p[P_LRATE]==60);
    web_buttons(0);ui_input();p08_no_notes();
    context();puts("PASS P08 MOMENTARY RESTORE/KEEP across track, page and overlay");
}
int main(void)
{
    web_nor_erase();web_boot();
    for(uint32_t j=0;j<1200;j++)web_render(44);
    seq_stop();hp_el1.on=0;memset(&uxl,0,sizeof uxl);pl_committed.profile=PL_FULL;
    waves();puts("PASS LFO plotted wave and polarity against the DSP phase");
    cycles();puts("PASS LFO cycle time (RATE table and SYNC) against the DSP phase");
    targets();puts("PASS LFO direct target direction and size");
#if !CARAVEL_TRACK_RAILS   /* pixel layout of the old LFO pages; the calm B pages are checked in uxl_space_play_b_native_test */
    bindings();puts("PASS LFO drawn tiles and rows bound to RATE / PIT / FLT / AMP");
#endif
#if !CARAVEL_TRACK_RAILS   /* pixel layout of the old LFO pages; the calm B pages are checked in uxl_space_play_b_native_test */
    states();puts("PASS LFO actual values, read-only frame, repaint");
#endif
    notes_line();puts("PASS LFO qualification line");
    handlers();puts("PASS LFO real knobs, HOT, momentary");
    overlays();puts("PASS LFO overlays, message, other pages unaffected");
    navigation();puts("PASS LFO navigation characterised, read-only");
#if !CARAVEL_TRACK_RAILS   /* pixel layout of the old LFO pages; the calm B pages are checked in uxl_space_play_b_native_test */
    rate_visible();puts("PASS LFO a faster rate draws more cycles, S&H four steps");
#endif
    play_strip();puts("PASS PLAY page strip names the SELECT order, yields to LFO held");
#if !CARAVEL_TRACK_RAILS   /* pixel layout of the old LFO pages; the calm B pages are checked in uxl_space_play_b_native_test */
    build_pages();puts("PASS BUILD LFO / LFO SYNC source picture, own knobs, page strip");
#endif
    build_everywhere();puts("PASS BUILD page strip follows SELECT on every ring-built page; colliding pages unchanged");
    save_titles();puts("PASS SAVE and MIXER: the top tabs name the page, no header title");
    play_ring_strip();puts("PASS PLAY ring pages: strip, status 8 px up, track list 3 px down");
    current_tab();puts("PASS the highlighted tab is the shown page, else the title stays");
#if !CARAVEL_TRACK_RAILS   /* pixel layout of the old LFO pages; the calm B pages are checked in uxl_space_play_b_native_test */
    free_sync_phase();puts("PASS LFO FREE + SYNC: PHS acts at PLAY and is drawn; FREE alone: not used");
#endif
#if !CARAVEL_TRACK_RAILS   /* pixel layout of the old LFO pages; the calm B pages are checked in uxl_space_play_b_native_test */
    phrase_cues();puts("PASS LFO phrase-boundary phase and fade cues");
#endif
#if !CARAVEL_TRACK_RAILS   /* pixel layout of the old LFO pages; the calm B pages are checked in uxl_space_play_b_native_test */
    lfo2_build_pages();puts("PASS LFO2 BUILD source and sync, independent track config and real knobs");
#endif
    dest_pages();puts("PASS LFO DEST shared configured ranges, real knobs and modal fallback");
    mod_pages();puts("PASS MOD real slot selector, routes, polarity and redraw");
    move_shared_pages();
    mod_source_domains();
    mod_overview_pages();
    mod_context_pages();
    mod_engine_context_pages();
#if !CARAVEL_TRACK_RAILS   /* pixel layout of the old LFO pages; the calm B pages are checked in uxl_space_play_b_native_test */
    direct_shape_pages();
#endif
#if !CARAVEL_TRACK_RAILS   /* pixel layout of the old LFO pages; the calm B pages are checked in uxl_space_play_b_native_test */
    dest_gauge_and_fade();
#endif
    evolve_header_clear_of_role();
    evolve_p08();
    evolve_p08_momentary();
    evolve_p08_capacity();
    evolve_p08_aliases();
    evolve_p08_gestures();
    return 0;
}
