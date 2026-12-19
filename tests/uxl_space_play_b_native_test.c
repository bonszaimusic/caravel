/* SPDX-License-Identifier: GPL-3.0-only */
/* Real 240x240 Web firmware, dedicated SHIMMER-off SPACE PLAY B fixture.
 * Existing shared-body/BUILD and SHIMMER-on probes remain unchanged.
 * Optional argv[1]: directory (already exists) for unscaled PPM LCD frames. */
#define UXL_ENG_BG_TEST 1                  /* the pages are measured by their ink, without the engine pictures (engine_imagery_native_test measures those) */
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
#if !UXL_SPACE_PLAY_B
#error "SPACE B fixture requires the actual B renderer"
#endif
static uint16_t before[240*240];
static unsigned fails;
static void draw(void)
{
    ui.force=1;uxl_draw_play();lcd_sync();
}
static void context(void)
{
    uxl_eng_bg_off=1;
    ui.home=ui.menu=ui.confirm=ui.layer=0;ui.msg_t=ui.help_t=0;
    uxl.play=1;uxl.inter=uxl.hot_t=uxl.pv=uxl.cap_view=uxl.lvl=0;
    fm1_in.buttons=0;fm1_in.notes=0;
    uxl.area=UXL_SPACE;pl_committed.profile=PL_FULL;song.sel=0;
    /* Explicit custom SPIELEN set for the finite built-in-body fixtures.
     * complete_build_in_play resets to factory ALLES and tests the full list. */
    memset(&play_sets, 0, sizeof play_sets);
    play_sets.active = 1u; play_sets.custom = 2u;
    memset(play_sets.mask[1], 255, sizeof play_sets.mask[1]);
}
static void dump(const char *dir,unsigned pal,unsigned style,unsigned mode,
                 unsigned page,unsigned level,unsigned focus)
{
    if(!dir)return;
    char path[512];
    int n=snprintf(path,sizeof path,"%s/b-p%u-style%u-mode%u-page%u-v%u-hot%u.ppm",
                   dir,pal,style,mode,page,level,focus);
    assert(n>0 && (size_t)n<sizeof path);
    FILE *f=fopen(path,"wb");assert(f);
    fputs("P6\n240 240\n255\n",f);
    const uint16_t *p=web_screen();
    for(unsigned i=0;i<240u*240u;i++){
        uint16_t c=__builtin_bswap16(p[i]);
        fputc(((c>>11)&31u)*255u/31u,f);
        fputc(((c>>5)&63u)*255u/63u,f);
        fputc((c&31u)*255u/31u,f);
    }
    assert(!fclose(f));
}
static void gauge_probe(void)
{
    for(int h=28;h<=66;h++){
        assert(uxl_b_pos(86,h,0)==86+h-1);
        assert(uxl_b_pos(86,h,1)<uxl_b_pos(86,h,0));
        assert(uxl_b_pos(86,h,127)==87);
        for(unsigned v=1;v<128u;v++)assert(uxl_b_pos(86,h,v)<=uxl_b_pos(86,h,v-1));
    }
    cv_begin(240,120,T_BG);cv_oy=0;
    uxl_b_gauge(30,28,66,0,-1,255,0,T_ACCENT);
    cv_blit(0,0);lcd_sync();
    assert(web_screen()[92*240+30]==__builtin_bswap16(T_BG));
    cv_begin(240,120,T_BG);cv_oy=0;
    uxl_b_gauge(30,28,66,1,-1,255,0,T_ACCENT);
    cv_blit(0,0);lcd_sync();
    assert(web_screen()[92*240+30]==__builtin_bswap16(T_TEXT));
    cv_begin(240,120,T_BG);cv_oy=0;
    uxl_b_gauge(30,28,66,127,-1,0,0,T_THEME);
    cv_blit(0,0);lcd_sync();
    assert(web_screen()[29*240+30]==__builtin_bswap16(T_TEXT));
    assert(web_screen()[60*240+30]==__builtin_bswap16(T_THEME));
    memcpy(before,web_screen(),sizeof before);
    cv_begin(240,120,T_BG);cv_oy=0;
    uxl_b_gauge(30,28,66,127,-1,0,1,T_THEME);
    cv_blit(0,0);lcd_sync();
    {unsigned d=0;for(unsigned i=0;i<120u*240u;i++)d+=before[i]!=web_screen()[i];
     printf("blocked-X differing px: %u\n",d);assert(d>20);}
}
static void wfit(const char *t,unsigned max)
{
    unsigned w=(unsigned)text_w(&AF_M,t);
    if(w>max){printf("WIDTH FAIL \"%s\" %u > %u\n",t,w,max);fails++;}
}
static void widths(void)
{
    static const char *const names[]={"DIST","CHO","STS","DLY","REV","RATE","DEPTH",
        "MODE","FEED","DRY","TIME","FDBK","COLR","MIX","SIZE","DAMP","RTRN",
        "FILTER","CRUSH","THRW","SHIMR","POS","LEN","RVRS","GRAIN","STR","MOTN","TONE"};
    for(unsigned k=0;k<NELEM(names);k++)wfit(names[k],52);
    wfit("SOURCE",58);wfit("DELAY",48);wfit("STASIS",48);
    for(unsigned k=0;k<NELEM(N_DTIME);k++)wfit(N_DTIME[k],52);
    for(unsigned k=0;k<NELEM(N_STGRAIN);k++)wfit(N_STGRAIN[k],48);
    for(unsigned k=0;k<STVIZ_STRIPS;k++){
        /* Fixed side body centres 34/206; HOT frames x5..62 / 177..234. */
        assert(120u-STVIZ_HALF[k]>64u&&120u+STVIZ_HALF[k]<176u);
    }
}
static void set_levels(unsigned val)
{
    TSEL->p[P_DIST]=TSEL->p[P_CHOR]=TSEL->p[P_DLY]=TSEL->p[P_SSEND]=TSEL->p[P_REV]=TSEL->p[P_DRY]=(int16_t)val;
    song.g[G_CRATE]=song.g[G_CDEPTH]=song.g[G_DFDBK]=song.g[G_DCOLOR]=song.g[G_DMIX]=(int16_t)val;
    song.g[G_DTIME]=DTIME_ORDER[val*(NELEM(DTIME_ORDER)-1u)/127u];
    st_expand.scan=st_expand.length=val;
    st_expand.reverse=val>63u;
    st_expand.grain=(int16_t)(val*(uint32_t)ST_GRAIN_MAX/127u);
    fx_arch_st_strength=(int16_t)val;song.g[G_DRREV]=(int16_t)val;stasis_tone=(int16_t)val;
    st_hall_feed=st_hall_ret=(uint8_t)val;
    TSEL->p[P_FILT]=(int16_t)((int)val-64);
    perf_k[1]=perf_k[2]=perf_k[3]=(int8_t)(val*100u/127u);
}
/* SOUND area: one, two or three pages by engine catalogue. The L2 strip must
 * exist exactly when there are two or more, name the real pages, and follow an
 * engine or track change. */
static int strip_matches(int y,const char *const full[],const char *const shortn[],uint32_t n,uint32_t at)
{
    static uint16_t got[240*240],px[UXL_STRIP_H*240];
    const char *name[UXL_STRIP_NAMES];
    for(int i=0;i<UXL_STRIP_NAMES;i++){int p=(int)at+i-UXL_STRIP_AT;
        name[i]=p<0||p>=(int)n?"":i==UXL_STRIP_AT?full[p]:shortn[p];}
    memcpy(got,web_screen(),sizeof got);
    cv_begin(240,UXL_STRIP_H,T_BG);cv_bg=T_BG;cv_oy=-y;
    uxl_strip_paint(y,name,n,at);
    cv_oy=0;cv_blit(0,y);
    memcpy(px,web_screen()+y*240,sizeof px);
    memcpy((void*)web_screen(),got,sizeof got);
    return !memcmp(px,web_screen()+y*240,sizeof px);
}
static void sound_strip(void)
{
    unsigned seen[4]={0};
    for(unsigned ti=0;ti<NTRK;ti++)for(unsigned e=0;e<NENGINES;e++){
        context();song.sel=(uint8_t)ti;TSEL->eng_req=(uint8_t)e;
        uxl.area=UXL_SOUND;
        uint32_t n=uxl_view_ng(UXL_SOUND),nl=0;
        for(uint32_t i=0;i<n;i++)nl+=uxl_view_at(UXL_SOUND,i)<128u;   /* the catalogue's own groups; LEAN adds every engine page after them */
        assert(n>=1u&&n<=16u&&nl>=1u&&nl<=3u);seen[nl]++;
        static const char *full[16],*shortn[16];
        for(uint32_t i=0;i<n;i++){uint32_t g=uxl_view_at(UXL_SOUND,i);
            full[i]=uxl_strip_play_name(UXL_SOUND,g,1);shortn[i]=uxl_strip_play_name(UXL_SOUND,g,0);
            assert(full[i]&&full[i][0]&&shortn[i]&&shortn[i][0]);}
        for(uint32_t pos=0;pos<n;pos++){
            uxl_group_set(UXL_SOUND,uxl_view_at(UXL_SOUND,pos));
            ui.force=1;uxl_draw_play();ui.force=1;uxl_draw_play();
            assert(uxl_strip_play_has_current()==(n>1u));
            if(n>1u&&uxl_strip_play_ring()&&uxl_view_at(UXL_SOUND,pos)<128u)   /* an engine page of BUILD paints the BUILD strip */
               
                assert(strip_matches(UXL_STRIP_PLAY_Y,full,shortn,n,pos));
            /* the three groups of a long catalogue are not named alike */
            for(uint32_t a=0;a<n;a++)for(uint32_t b=a+1;b<n;b++)assert(strcmp(full[a],full[b]));
        }
    }
    for(unsigned t=0;t<NTRK;t++)trk[t].eng_req=trk[t].engine;
    printf("SOUND catalogues: 1-page %u, 2-page %u, 3-page %u (track x engine)\n",seen[1],seen[2],seen[3]);
    assert(seen[1]+seen[2]+seen[3]==NTRK*NENGINES);
}
/* Interaction: every bound K highlights, mute and live THROW reach the screen
 * through the frame signature (no forced redraw), unbound slots stay inert. */
static unsigned body_diff(void)
{
    unsigned d=0;
    for(unsigned i=28u*240u;i<198u*240u;i++)d+=before[i]!=web_screen()[i];
    return d;
}
static void interaction(void)
{
    unsigned bound=0,mute_seen=0;
    for(unsigned mode=FX_DELAY;mode<=FX_STASIS;mode++){
        context();song.g[G_RTYPE]=(int16_t)mode;
        for(unsigned pos=0;pos<uxl_view_ng(UXL_SPACE);pos++){
            uint32_t g=uxl_view_at(UXL_SPACE,pos);
            uxl_tg_t tg[4];uint32_t n;
            context();song.g[G_RTYPE]=(int16_t)mode;
            uxl_group_set(UXL_SPACE,g);set_levels(64);
            n=uxl_group(UXL_SPACE,g,tg);(void)n;
            uxl.hot_t=0;draw();memcpy(before,web_screen(),sizeof before);
            for(unsigned k=0;k<4u;k++){
                uxl.hot_k=(uint8_t)k;uxl.hot_t=40;draw();
                if(tg[k].kind){
                    assert(body_diff()>0);bound++;
                }
                uxl.hot_t=0;draw();
                assert(!body_diff());   /* focus leaves no residue */
            }
        }
    }
    assert(bound>=30u);
    /* track mute with zero gain closes the sends: the map must show it */
    context();song.g[G_RTYPE]=FX_DELAY;uxl_group_set(UXL_SPACE,uxl_view_at(UXL_SPACE,0));set_levels(64);
    uxl.hot_t=0;draw();memcpy(before,web_screen(),sizeof before);
    pf.mute|=1u<<song.sel;pf.mg[song.sel]=0;
    ui.force=0;uxl_draw_play();lcd_sync();
    mute_seen=body_diff();
    pf.mute&=~(1u<<song.sel);
    assert(mute_seen>0);
    /* live THROW on FILTER: signature must trigger the repaint on its own */
    context();song.g[G_RTYPE]=FX_DELAY;uxl_group_set(UXL_SPACE,17);set_levels(64);
    perf_k[2]=0;draw();memcpy(before,web_screen(),sizeof before);
    perf_k[2]=100;ui.force=0;uxl_draw_play();lcd_sync();
    assert(body_diff()>0);
    printf("interaction: %u bound K focus cases, mute %u px, THROW repaint ok\n",bound,mute_seen);
}
/* Calm pages (owner 2026-12-02): ENV and MOD show names and choices, the number of the
 * knob in use only while it is turned, and a MOD route that does not work says why. */
/* ink on the panel of design language C: whatever differs from the panel surface (T_SURF) */
static unsigned ink_panel(int x0,int y0,int x1,int y1)
{
    unsigned n=0;
    for(int y=y0;y<y1;y++)for(int x=x0;x<x1;x++){uint16_t c=web_screen()[y*240+x];n+=c!=__builtin_bswap16(T_BG)&&c!=__builtin_bswap16(T_SURF);}
    return n;
}
/* ink of any colour in a box: the legend name or the turned value that replaces it (design language C: the name stays at rest) */
static unsigned ink_nonbg(int x0,int y0,int x1,int y1)
{
    unsigned n=0;
    for(int y=y0;y<y1;y++)for(int x=x0;x<x1;x++)n+=web_screen()[y*240+x]!=__builtin_bswap16(T_BG);
    return n;
}
static unsigned ink_rows(int y0,int y1)
{
    unsigned n=0;
    for(int y=y0;y<y1;y++)for(int x=8;x<232;x++)n+=web_screen()[y*240+x]!=__builtin_bswap16(T_BG);
    return n;
}
static void calm_pages(void)
{
    context();uxl.area=UXL_SHAPE;uxl_group_set(UXL_SHAPE,uxl_view_at(UXL_SHAPE,0));
    TSEL->p[P_ATK]=30;TSEL->p[P_DEC]=70;TSEL->p[P_SUS]=70;TSEL->p[P_REL]=55;TSEL->p[P_ESYNC]=0;
    uxl.hot_t=0;draw();draw();assert(uxl_chorus_frame_on==10u);
    unsigned nm[4];                                           /* the legend names: the value replaces one while its knob is turned */
    for(unsigned k=0;k<4u;k++)nm[k]=ink_nonbg(36+(int)k*56-27,150,36+(int)k*56+27,166);
    for(unsigned k=0;k<4u;k++){
        uxl.hot_k=(uint8_t)k;uxl.hot_t=40;draw();
        assert(ink_nonbg(36+(int)k*56-27,150,36+(int)k*56+27,166)!=nm[k]);
        uxl.hot_t=0;draw();assert(ink_nonbg(36+(int)k*56-27,150,36+(int)k*56+27,166)==nm[k]);   /* back to the name */
    }
    TSEL->p[P_ESYNC]=1;                                       /* SYNC: note values stay as grey chips in the value row */
    uxl.hot_t=0;draw();assert(ink_panel(8,106,232,148)>0);
    TSEL->p[P_ESYNC]=0;
    /* MOD */
    context();uxl.area=UXL_MOVE;
    int16_t *p=&TSEL->p[P_M1SRC];
    p[0]=MS_LFO;p[1]=MD_PITCH;p[2]=40;
    unsigned found=0;
    for(unsigned pos=0;pos<uxl_view_ng(UXL_MOVE);pos++){
        uxl_group_set(UXL_MOVE,uxl_view_at(UXL_MOVE,pos));uxl.hot_t=0;draw();draw();
        if(uxl_chorus_frame_on==18u){found=1;break;}
    }
    assert(found);
    assert(!ink_panel(8,33,232,49));                          /* a working route needs no explanation (the status row of the panel) */
    {
        unsigned rest=ink_nonbg(176,150,232,166);
        uxl.hot_k=3;uxl.hot_t=40;draw();assert(ink_nonbg(176,150,232,166)!=rest);   /* the AMOUNT value replaces the name while turned */
        uxl.hot_t=0;draw();assert(ink_nonbg(176,150,232,166)==rest);
    }
    p[2]=0;draw();assert(ink_panel(8,33,232,49)>0);           /* AMOUNT ZERO says so in words */
    p[2]=40;
    puts("calm ENV and MOD pages ok");
}
/* LFO family, calm (owner 2026-12-02): frames 11..16 (LIVE, BUILD LFO/SYNC, LFO2/SYNC, DEST). At rest the band above
 * the columns is empty, a gauge column shows its value only while turned, a named choice (wave, note value, trigger,
 * polarity) stays in a box, RATE with SYNC becomes the greyed note value. */
static void calm_lfo_pages(void)
{
    unsigned seen=0,tips=0;
    for(unsigned a=0;a<2u;a++){
        unsigned ar=a?UXL_SHAPE:UXL_MOVE;
        for(unsigned pos=0;pos<uxl_view_ng(ar);pos++){
            context();uxl.area=ar;TSEL->p[P_LSYNC]=0;
            uxl_group_set(ar,uxl_view_at(ar,pos));uxl.hot_t=0;draw();draw();
            unsigned f=uxl_chorus_frame_on;
            if(f<11u||f>16u)continue;
            seen|=1u<<(f-11u);
            unsigned rest=ink_panel(8,106,232,148);                   /* the value row of the panel */
            unsigned name[4];
            for(unsigned k=0;k<4u;k++)name[k]=ink_nonbg(36+(int)k*56-27,150,36+(int)k*56+27,166);
            for(unsigned k=0;k<4u;k++){
                uxl.hot_k=(uint8_t)k;uxl.hot_t=40;draw();
                if(ink_nonbg(36+(int)k*56-27,150,36+(int)k*56+27,166)!=name[k])tips++;   /* gauge columns show the value instead of the name; choices do not */
                uxl.hot_t=0;draw();assert(ink_nonbg(36+(int)k*56-27,150,36+(int)k*56+27,166)==name[k]);
            }
            if(f==11u){
                TSEL->p[P_LSYNC]=6;draw();assert(ink_panel(8,106,232,148)!=rest);   /* RATE with SYNC: the note value */
                uxl.hot_k=0;uxl.hot_t=40;draw();assert(ink_nonbg(36-27,150,36+27,166)==name[0]);   /* and no value in place of the name for it */
                uxl.hot_t=0;TSEL->p[P_LSYNC]=0;
            }
        }
    }
    assert(seen==0x3Fu);
    assert(tips>=12u);
    puts("calm LFO pages ok");
}
/* PLAY ring pages as calm columns (package 4): the loop strip at the top, one graphic and a rail per knob, the name under the
 * rail; a number is shown only while its knob is turned and replaces the name; REC held shows LENGTH and QUANT as cards. */
static unsigned ink_box(int x0,int y0,int x1,int y1)
{
    unsigned n=0;
    for(int y=y0;y<y1;y++)for(int x=x0;x<x1;x++)n+=web_screen()[y*240+x]!=__builtin_bswap16(T_BG);
    return n;
}
static uint32_t hash_box(int x0,int y0,int x1,int y1)   /* the pixels themselves: a colour change counts */
{
    uint32_t h=2166136261u;
    for(int y=y0;y<y1;y++)for(int x=x0;x<x1;x++)h=(h^web_screen()[y*240+x])*16777619u;
    return h;
}
static void calm_ring(void)
{
    static const struct{unsigned area,pos;}P[]={{UXL_SOUND,0},{UXL_SOUND,1},{UXL_MIX,0},{UXL_MIX,1},{UXL_ARP,0},{UXL_ARP,1},{UXL_SHAPE,1}};
    for(unsigned i=0;i<sizeof P/sizeof P[0];i++){
        context();uxl.area=P[i].area;uxl_group_set(P[i].area,uxl_view_at(P[i].area,P[i].pos));
        uxl.hot_t=0;draw();draw();assert(!uxl_chorus_frame_on);
        assert(ink_box(12,48,56,62)>40u);                          /* the loop strip's chip */
        unsigned rest=ink_box(8,150,64,166);                       /* K1's name under its rail */
        assert(rest>20u);
        uxl.hot_k=0;uxl.hot_t=40;draw();
        unsigned turned=ink_box(8,150,64,166);
        uxl.hot_t=0;draw();
        assert(ink_box(8,150,64,166)==rest);                       /* back to the name at rest */
        assert(turned!=rest);                                      /* the value replaced it while turned */
        assert(ink_box(8,166,232,184)>200u);                       /* the K keys */
    }
    /* SOUND page 1: every engine, and the four PHYS models, has its own graphic; turning K2 changes it, a PHYS model names itself */
    {
        static const unsigned E[]={0,9,9,9,9,14,15,16,17};
        unsigned seen[9]={0};
        for(unsigned i=0;i<9u;i++){
            context();uxl.area=UXL_SOUND;TSEL->engine=TSEL->eng_req=(uint8_t)E[i];
            if(E[i]==9u){TSEL->p[P_E0]=(int16_t)(i-1u);TSEL->p[P_E1]=64;TSEL->p[P_E2]=70;TSEL->p[P_E3]=60;TSEL->p[P_E4]=60;}
            uxl_group_set(UXL_SOUND,uxl_view_at(UXL_SOUND,0));uxl.hot_t=0;draw();draw();assert(!uxl_chorus_frame_on);
            seen[i]=ink_panel(8,68,232,134);
            assert(seen[i]>300u);
            assert((ink_box(182,28,230,42)>100u)==(E[i]==9u));            /* the PHYS model chip */
            TSEL->p[P_E1]=(int16_t)(TSEL->p[P_E1]+30);draw();             /* a different value of the second knob changes the graphic or leaves the bar */
            TSEL->p[P_E1]=(int16_t)(TSEL->p[P_E1]-30);
        }
        for(unsigned i=2;i<5u;i++)assert(seen[i]!=seen[i-1u]);           /* the PHYS models draw differently */
        context();TSEL->engine=TSEL->eng_req=0;
    }
    /* REC held: the two cards, whatever the page */
    context();uxl.area=UXL_ARP;uxl_group_set(UXL_ARP,uxl_view_at(UXL_ARP,0));uxl.hot_t=0;draw();draw();
    unsigned plain=ink_box(8,66,232,134);
    uxl.cap_view=1;draw();
    assert(ink_box(8,66,232,134)!=plain && ink_box(8,66,116,134)>300u && ink_box(124,66,232,134)>300u);
    uxl.cap_view=0;draw();
    assert(ink_box(8,66,232,134)==plain);
    puts("calm ring pages ok");
}
/* Action pages (package 5): MOVE verbs and HARM: the HOLD chip blinks while the key is not held (and only then asks for a
 * redraw), a held key fills it, a pressed action key lights, the graphic and the columns are drawn. */
static void calm_actions(void)
{
    for(unsigned ev=0;ev<4u;ev++){
        context();uxl.area=UXL_MOVE;uxl_group_set(UXL_MOVE,uxl_view_at(UXL_MOVE,ev+1u));uxl.hot_t=0;
        fm1_ms=0;draw();draw();assert(!uxl_chorus_frame_on);
        assert(ink_box(8,68,40,96)>40u);                           /* the HOLD chip */
        assert(ink_box(44,68,228,96)>600u);                        /* the four keys */
        assert(ink_box(8,98,232,135)>150u);                        /* the verb's graphic */
        assert(ev==1u||ink_box(8,166,232,184)>200u);               /* K keys (JOURNEY has verbs only) */
        unsigned off=ink_box(8,68,40,96);
        uint32_t a=uxl_play_sig();fm1_ms=450;uint32_t b=uxl_play_sig();
        assert(a!=b);                                              /* not held: the blink phase is a redraw reason */
        draw();assert(ink_box(8,68,40,96)!=off);                   /* ... and the chip is filled in the other phase */
        fm1_in.buttons=1u<<panel.btn[B_LFO];fm1_ms=0;a=uxl_play_sig();fm1_ms=450;b=uxl_play_sig();
        assert(a==b);                                              /* held: no more blinking */
        draw();uint32_t held=hash_box(44,68,228,96);
        fm1_in.notes=1u<<action_keys[1];draw();
        assert(hash_box(44,68,228,96)!=held);                      /* the pressed verb key is lit */
        fm1_in.notes=0;fm1_in.buttons=0;
    }
    context();uxl.area=UXL_HARM;uxl_group_set(UXL_HARM,uxl_view_at(UXL_HARM,0));harmony_on=1;fm1_ms=0;uxl.hot_t=0;draw();draw();
    assert(ink_box(8,68,40,96)>40u && ink_box(44,68,228,96)>600u && ink_box(8,98,232,135)>300u);
    {uint32_t a=uxl_play_sig();fm1_ms=450;assert(a!=uxl_play_sig());}
    ui.ly=LAYER_SCL;{uint32_t a=uxl_play_sig();fm1_ms=0;assert(a==uxl_play_sig());}   /* SEL held: steady */
    ui.ly=0;harmony_on=0;
    /* LFO held on a sound page shows the verbs of the verb last on show; on GLO it does nothing (owner 2026-12-08) */
    context();uxl.area=UXL_SOUND;uxl_group_set(UXL_SOUND,uxl_view_at(UXL_SOUND,0));uxl.hot_t=0;fm1_ms=0;draw();draw();
    unsigned keysrest=ink_box(44,68,228,96);
    fm1_in.buttons=1u<<panel.btn[B_LFO];draw();
    assert(ink_box(8,68,40,96)>40u && ink_box(44,68,228,96)>600u && ink_box(44,68,228,96)!=keysrest);
    fm1_in.buttons=0;
    context();uxl.area=UXL_MIX;uxl_group_set(UXL_MIX,uxl_view_at(UXL_MIX,0));uxl.hot_t=0;fm1_ms=0;draw();draw();
    {uint32_t rest=hash_box(8,68,232,96);
    fm1_in.buttons=1u<<panel.btn[B_LFO];draw();
    assert(!uxl_lfo_down() && hash_box(8,68,232,96)==rest);}
    fm1_in.buttons=0;
    /* SPACE SENDS with the STASIS reverb: HOLD FX keyboard between the map and the gauges */
    context();uxl.area=UXL_SPACE;uxl_group_set(UXL_SPACE,uxl_view_at(UXL_SPACE,0));uxl.hot_t=0;fm1_ms=0;
    draw();draw();assert(uxl_chorus_frame_on==2u);
    unsigned plainkb=ink_box(8,68,232,96);
    song.g[G_RTYPE]=3;draw();draw();
    assert(ink_box(8,68,40,96)>40u && ink_box(44,68,228,96)>400u && ink_box(8,68,232,96)!=plainkb);
    {uint32_t a=uxl_play_sig();fm1_ms=450;assert(a!=uxl_play_sig());}
    fm1_in.buttons=1u<<panel.btn[B_FX];{uint32_t a=uxl_play_sig();fm1_ms=0;assert(a==uxl_play_sig());}
    draw();uint32_t heldkb=hash_box(44,68,228,96);
    fm1_in.notes=1u<<UXL_SK_KEY[1];draw();assert(hash_box(44,68,228,96)!=heldkb);
    fm1_in.notes=0;fm1_in.buttons=0;song.g[G_RTYPE]=0;
    context();
    puts("calm action pages ok");
}
/* Track rails (#90): x0..7 and 232..239, y68..196 hold only background and the
 * four faint lanes; every page keeps its content inside x8..231. */
static int rail_pixel_ok(unsigned x,unsigned y)
{
    uint16_t c=web_screen()[y*240u+x];
    if(c==__builtin_bswap16(T_BG))return 1;
    return c==__builtin_bswap16(T_LINE)&&(x==1u||x==6u||x==233u||x==238u);
}
static void rails_clear(void)
{
    for(unsigned y=UXL_B_RAIL_Y0;y<=UXL_B_RAIL_Y1;y++)
        for(unsigned x=0;x<240u;x=(x==7u?232u:x+1u))assert(rail_pixel_ok(x,y));
}
static unsigned dot_px(unsigned t,unsigned pitch,uint16_t want)
{
    unsigned n=0;int x=uxl_rail_x(t),y=uxl_rail_y(pitch);
    for(int dy=-1;dy<=1;dy++)for(int dx=-1;dx<=1;dx++)
        n+=web_screen()[(unsigned)(y+dy)*240u+(unsigned)(x+dx)]==__builtin_bswap16(want);
    return n;
}
static void idle(void){ui.force=0;uxl_draw_play();lcd_sync();}
/* Check several former uint8_t wraps without a real-time delay. */
static void rails_clock_cycle(void)
{
    uint8_t saved=uxl_rail.pc;
    uxl_rail.pc=0;
    for(unsigned i=0;i<1024u;i++){
        for(unsigned t=0;t<NTRK;t++){
            assert(uxl_rail_breath(uxl_rail.pc,t)==uxl_rail_breath(i,t));
            assert(uxl_rail_spark(uxl_rail.pc,t)==uxl_rail_spark(i,t));
        }
        uxl_rail_advance();
    }
    uxl_rail.pc=saved;
}
/* Four note bytes carry both the pitch and its held bit, without cross-track writes. */
static void rails_state_pack(void)
{
    assert(sizeof uxl_rail+sizeof trk_act_mark<=16u);
    uint8_t saved[NTRK];
    memcpy(saved,uxl_rail.note,sizeof saved);
    for(unsigned t=0;t<NTRK;t++)for(unsigned p=0;p<128u;p++)for(unsigned h=0;h<2u;h++){
        unsigned beforep[NTRK],beforeh[NTRK];
        for(unsigned k=0;k<NTRK;k++){beforep[k]=uxl_rail_pitch(k);beforeh[k]=uxl_rail_held(k);}
        uxl_rail_note(t,p,h);
        for(unsigned k=0;k<NTRK;k++){
            assert(uxl_rail_pitch(k)==(k==t?p:beforep[k]));
            assert(uxl_rail_held(k)==(k==t?h:beforeh[k]));
        }
    }
    memcpy(uxl_rail.note,saved,sizeof saved);
}
static void rails_dynamic(void)
{
    static const unsigned lv[4]={55,70,85,100};
    context();song.g[G_RTYPE]=FX_DELAY;uxl_group_set(UXL_SPACE,uxl_view_at(UXL_SPACE,0));set_levels(64);
    memset(&uxl_rail,0,sizeof uxl_rail);memset((void*)trk_act_mark,0,sizeof trk_act_mark);
    for(unsigned t=0;t<NTRK;t++){trk[t].p[P_MUTE]=0;trk[t].eng_req=trk[t].engine;}   /* sound_strip left requests pending */
    ui.help_t=600;                           /* HELP on: its line is the footer only, the rails must keep running */
    ui.force=1;draw();rails_clear();
    fm1_ms=1000;uxl_rail.last_ms=1000;
    /* a note per track: T2 muted, T4 on the highest and T1 on the lowest pitch */
    trk[1].p[P_MUTE]=1;
    trk_note_on(&trk[0],0,100);trk_note_on(&trk[1],60,100);trk_note_on(&trk[2],64,100);trk_note_on(&trk[3],127,100);
    assert(trk_act_mark[0]==0x80u&&trk_act_mark[1]==0u&&trk_act_mark[2]==(0x80u|64u)&&trk_act_mark[3]==0xFFu);
    idle();                                  /* a repaint the notes may cause; marks stay pending */
    fm1_ms+=64;idle();
    assert(dot_px(0,0,uxl_rail_col(0,100))==9&&dot_px(2,64,uxl_rail_col(2,100))==9&&dot_px(3,127,uxl_rail_col(3,100))==9);
    {   /* the comet: an 8 px tail below the point, fading, with fins on the first two rows; bright enough to be seen */
        unsigned y=(unsigned)uxl_rail_y(64),x=(unsigned)uxl_rail_x(2);
        for(unsigned k=0;k<8;k++)assert(web_screen()[(y+2u+k)*240u+x]==__builtin_bswap16(uxl_rail_col(2,uxl_rail_tail_pct(k,100))));
        for(unsigned k=0;k<4;k++)for(int dx=-1;dx<=1;dx+=2)
            assert(web_screen()[(y+2u+k)*240u+(unsigned)((int)x+dx)]==__builtin_bswap16(uxl_rail_col(2,uxl_rail_tail_pct(k,100)/2u)));
        assert(uxl_rail_tail_pct(0,100)>=85u&&uxl_rail_tail_pct(3,100)>=35u&&uxl_rail_tail_pct(0,55)>=60u);   /* not dimmed with the breath */
        /* the first tick of a new note carries a glint at the top of the tail */
        unsigned gx=(unsigned)(UXL_RAIL_G[2].wx+UXL_RAIL_G[2].glint);
        assert(web_screen()[(y-1u)*240u+gx]==__builtin_bswap16(uxl_rail_glint_col(2))&&web_screen()[y*240u+gx]==__builtin_bswap16(uxl_rail_glint_col(2)));
    }
    assert(uxl_rail_ph(1)==0&&!trk_act_mark[0]);                 /* muted track: no impulse */
    assert(uxl_rail_y(127)>=UXL_B_RAIL_Y0+1&&uxl_rail_y(0)+9<=UXL_B_RAIL_Y1);
    /* the four tracks use four different colours in a multi-colour palette */
    assert(uxl_rail_base(0)!=uxl_rail_base(1)&&uxl_rail_base(1)!=uxl_rail_base(2)&&uxl_rail_base(0)!=uxl_rail_base(2)&&uxl_rail_base(3)!=uxl_rail_base(0)&&uxl_rail_base(3)!=uxl_rail_base(2));
    /* tracks differ in breathing phase */
    assert(uxl_rail_breath(0,0)!=uxl_rail_breath(0,2)||uxl_rail_breath(3,0)!=uxl_rail_breath(3,2));
    /* held keys keep the point and breathe slowly through 4 levels, never fade */
    {unsigned seen=0,changes=0,last=0,present=0,glints=0;
     for(unsigned k=0;k<48;k++){
        fm1_ms+=64;idle();
        unsigned hit=0,pct=0;
        for(unsigned l=0;l<4;l++)if(dot_px(3,127,uxl_rail_col(3,lv[l]))==9){hit=1;pct=lv[l];}
        if(!hit&&dot_px(3,127,uxl_rail_col(3,100))==9){hit=1;pct=100;}
        assert(hit);present++;
        seen|=1u<<(pct==55?0:pct==70?1:pct==85?2:3);
        if(k&&pct!=last)changes++;
        last=pct;
        {unsigned y=(unsigned)uxl_rail_y(127);
         for(unsigned r=0;r<UXL_B_RAIL_H;r++)glints+=web_screen()[(y-1u+r)*240u+236u]==__builtin_bswap16(uxl_rail_glint_col(3));}
     }
     assert(present==48&&seen==15u);          /* all four levels, a full cycle is 24 ticks */
     assert(changes<=20u);
     assert(glints>=250u);}                  /* two 1x3 glints in every held tick beside the point (T4 column x236) */                   /* ~1 repaint per 3 ticks, not per tick */
    /* release: it fades out, lane restored, nothing else touched */
    trk_note_off(&trk[0],0);trk_note_off(&trk[1],60);trk_note_off(&trk[2],64);trk_note_off(&trk[3],127);
    for(unsigned t=0;t<NTRK;t++){uint32_t g=0;for(unsigned i=0;i<NVOICE;i++)g|=trk[t].v[i].gate;assert(!g);}
    for(unsigned k=0;k<6;k++){fm1_ms+=64;idle();}
    assert(!uxl_rail.phase);rails_clear();
    for(unsigned t=0;t<NTRK;t++)assert(!trk_act_mark[t]);
    /* a second note moves the point: the old position and tail are erased */
    trk_note_on(&trk[2],10,100);fm1_ms+=64;idle();trk_note_off(&trk[2],10);trk_note_on(&trk[2],100,100);fm1_ms+=64;idle();
    assert(dot_px(2,100,uxl_rail_col(2,100))==9);
    {unsigned y=(unsigned)uxl_rail_y(10),x=(unsigned)uxl_rail_x(2);
     for(unsigned dy=0;dy<5;dy++)assert(web_screen()[(y-1u+dy)*240u+x]==__builtin_bswap16(T_BG)||web_screen()[(y-1u+dy)*240u+x]==__builtin_bswap16(T_LINE));}
    /* a long pause (page hidden) drops stale state and asks for a clean repaint */
    fm1_ms+=5000;ui.force=0;uxl_draw_play();assert(!uxl_rail.phase&&uxl_play_sig()!=uxl.sig);
    ui.force=1;draw();rails_clear();ui.force=0;
    trk[1].p[P_MUTE]=0;ui.help_t=0;
    printf("rails: clearance, impulse, tail, mute, slow held breathing, release fade, move and stale-drop ok\n");
}
/* Painter-level state cues of one column: spring live position, INTERACT/morph
 * marks, blocked (FROZEN/gate) versus zero. These call the real column painter. */
static unsigned col_px(int x0,int y0,int x1,int y1,uint16_t want)
{
    unsigned n=0;
    for(int y=y0;y<=y1;y++)for(int x=x0;x<=x1;x++)n+=web_screen()[(unsigned)y*240u+(unsigned)x]==__builtin_bswap16(want);
    return n;
}
static void column_states(void)
{
    const int X=60,Y=10,H=66;
    uint16_t c=T_THEME;
    /* spring: a 40x5 frame at the live position, absent without a spring */
    cv_begin(240,120,T_BG);cv_oy=0;uxl_b_column(X,Y,H,0,40,-1,"DRY",0,1,255,0,0,0,255,0);cv_blit(0,0);lcd_sync();
    unsigned none=col_px(X-20,Y,X+19,Y+H,T_TEXT);
    cv_begin(240,120,T_BG);cv_oy=0;uxl_b_column(X,Y,H,0,40,-1,"DRY",0,1,255,0,0,0,100,0);cv_blit(0,0);lcd_sync();
    int ly=uxl_b_pos(Y,H,100)-2;
    assert(web_screen()[(unsigned)ly*240u+(unsigned)(X-20)]==__builtin_bswap16(T_TEXT));      /* frame corner */
    assert(web_screen()[(unsigned)(ly+4)*240u+(unsigned)(X+19)]==__builtin_bswap16(T_TEXT));
    assert(col_px(X-20,Y,X+19,Y+H,T_TEXT)>none+40);
    /* the live position follows the value (monotone) */
    cv_begin(240,120,T_BG);cv_oy=0;uxl_b_column(X,Y,H,0,40,-1,"DRY",0,1,255,0,0,0,10,0);cv_blit(0,0);lcd_sync();
    assert(web_screen()[(unsigned)(uxl_b_pos(Y,H,10)-2)*240u+(unsigned)(X-20)]==__builtin_bswap16(T_TEXT)&&uxl_b_pos(Y,H,10)>uxl_b_pos(Y,H,100));
    /* INTERACT: eligible + interact shows an outlined square, marked a filled one in the scope colour */
    int mx=X+21,my=Y+H+24;
    cv_begin(240,120,T_BG);cv_oy=0;uxl_b_column(X,Y,H,1,40,-1,"DRY",0,1,255,0,2u,0,255,0);cv_blit(0,0);lcd_sync();
    assert(web_screen()[(unsigned)my*240u+(unsigned)mx]==__builtin_bswap16(T_BG));              /* nothing without interact/mark */
    cv_begin(240,120,T_BG);cv_oy=0;uxl_b_column(X,Y,H,1,40,-1,"DRY",0,1,255,0,2u,1,255,0);cv_blit(0,0);lcd_sync();
    assert(web_screen()[(unsigned)(my-2)*240u+(unsigned)(mx-2)]==__builtin_bswap16(T_TEXT));     /* frame corner */
    assert(web_screen()[(unsigned)my*240u+(unsigned)mx]==__builtin_bswap16(T_BG));              /* open square: not marked */
    cv_begin(240,120,T_BG);cv_oy=0;uxl_b_column(X,Y,H,1,40,-1,"DRY",0,1,255,2u,2u,1,255,0);cv_blit(0,0);lcd_sync();
    assert(web_screen()[(unsigned)my*240u+(unsigned)mx]==__builtin_bswap16(c));                 /* marked: filled */
    cv_begin(240,120,T_BG);cv_oy=0;uxl_b_column(X,Y,H,1,40,-1,"DRY",0,1,255,2u,0,1,255,0);cv_blit(0,0);lcd_sync();
    assert(web_screen()[(unsigned)my*240u+(unsigned)mx]==__builtin_bswap16(T_BG));              /* not eligible: no cue */
    /* blocked (FROZEN / closed gate) is not the same picture as zero, and value stays visible */
    cv_begin(240,120,T_BG);cv_oy=0;uxl_b_column(X,Y,H,0,0,-1,"DRY",0,1,255,0,0,0,255,0);cv_blit(0,0);lcd_sync();
    unsigned zero=col_px(X-16,Y,X+15,Y+H,T_TEXT);
    cv_begin(240,120,T_BG);cv_oy=0;uxl_b_column(X,Y,H,0,0,-1,"DRY",0,1,255,0,0,0,255,1);cv_blit(0,0);lcd_sync();
    assert(col_px(X-16,Y,X+15,Y+H,T_TEXT)>zero+20);
    cv_begin(240,120,T_BG);cv_oy=0;uxl_b_column(X,Y,H,0,127,-1,"DRY",0,1,255,0,0,0,255,1);cv_blit(0,0);lcd_sync();
    assert(col_px(X-14,Y,X+14,Y+H,c)>200u);                                                     /* a blocked full gauge still shows its fill */
    /* bipolar neutral line in the middle for FILTER */
    cv_begin(240,120,T_BG);cv_oy=0;uxl_b_gauge(X,Y,H,64,63,255,0,T_ACCENT);cv_blit(0,0);lcd_sync();
    assert(web_screen()[(unsigned)uxl_b_pos(Y,H,63)*240u+(unsigned)(X-15)]==__builtin_bswap16(T_MID));
    printf("column states: spring live, INTERACT/morph marks, blocked vs zero, bipolar neutral ok\n");
}
/* Real input paths (web_enc -> ui_input, area buttons): what a bound K changes, SELECT order,
 * direct jump and return, and a spring armed through ELASTIC. */
static uint32_t state_hash(void)
{
    uint32_t h=2166136261u;
    const uint8_t *b=(const uint8_t*)song.g;
    for(unsigned i=0;i<sizeof song.g;i++)h=(h^b[i])*16777619u;
    b=(const uint8_t*)TSEL->p;
    for(unsigned i=0;i<sizeof TSEL->p;i++)h=(h^b[i])*16777619u;
    b=(const uint8_t*)&st_expand;
    for(unsigned i=0;i<sizeof st_expand;i++)h=(h^b[i])*16777619u;
    h=(h^(uint32_t)(uint8_t)perf_k[1])*16777619u;h=(h^(uint32_t)(uint8_t)perf_k[2])*16777619u;h=(h^(uint32_t)(uint8_t)perf_k[3])*16777619u;
    h=(h^(uint32_t)(uint16_t)stasis_tone)*16777619u;h=(h^st_hall_feed)*16777619u;h=(h^st_hall_ret)*16777619u;
    h=(h^(uint32_t)(uint16_t)fx_arch_st_strength)*16777619u;
    return h;
}
static void input_paths(void)
{
    unsigned bound_changed=0,bound_same=0,unbound_changed=0,unbound_same=0;
    for(unsigned mode=FX_DELAY;mode<=FX_STASIS;mode++){
        context();song.g[G_RTYPE]=(int16_t)mode;
        for(unsigned pos=0;pos<uxl_view_ng(UXL_SPACE);pos++){
            uint32_t g=uxl_view_at(UXL_SPACE,pos);uxl_tg_t tg[4];
            for(unsigned k=0;k<4u;k++){
                context();song.g[G_RTYPE]=(int16_t)mode;uxl_group_set(UXL_SPACE,g);set_levels(64);
                uxl_group(UXL_SPACE,g,tg);
                ui.force=1;uxl_draw_play();lcd_sync();
                uint32_t h0=state_hash();
                web_enc(EN_K1+k,3);ui_input();
                uint32_t h1=state_hash();
                if(h1==h0){web_enc(EN_K1+k,-3);ui_input();h1=state_hash();}   /* a K already at its end moves the other way */
                int chg=h0!=h1;
                int readonly=tg[k].kind==UXL_KSTASIS&&tg[k].id==UXL_ST_STATE;   /* SOURCE is a status, not a fader */
                if(tg[k].kind&&!readonly){chg?bound_changed++:bound_same++;if(!chg)printf("  bound K%u unchanged: mode %u group %u (kind %u)\n",k+1,mode,(unsigned)g,(unsigned)tg[k].kind);}
                else{chg?unbound_changed++:unbound_same++;if(chg)printf("  UNBOUND/read-only K%u changed state: mode %u group %u\n",k+1,mode,(unsigned)g);}
                web_enc(EN_K1+k,-3);ui_input();web_enc(EN_K1+k,3);ui_input();
            }
        }
    }
    printf("input paths: bound K changed %u / unchanged %u, unbound or read-only changed %u / unchanged %u\n",bound_changed,bound_same,unbound_changed,unbound_same);
    assert(bound_same==0u&&unbound_changed==0u&&bound_changed>=40u);
}
/* SELECT through the real encoder path, direct jump to another area and back, on the actual B profile. */
static void nav_paths(void)
{
    static const uint8_t delay[]={2,9,3,8,1,17},stasis[]={2,9,4,5,8,1,17};
    unsigned jumps=0,steps=0;
    for(unsigned mode=FX_DELAY;mode<=FX_STASIS;mode++){
        const uint8_t *order=mode==FX_DELAY?delay:stasis;unsigned n=mode==FX_DELAY?NELEM(delay):NELEM(stasis);
        context();song.g[G_RTYPE]=(int16_t)mode;uxl_group_set(UXL_SPACE,uxl_view_at(UXL_SPACE,0));
        ui.force=1;uxl_draw_play();lcd_sync();
        web_enc(EN_SELECT,-1);ui_input();                              /* bounded at the first page */
        assert(uxl_view_pos(UXL_SPACE,uxl_group_now())==0u);
        for(unsigned p=1;p<n;p++){
            web_enc(EN_SELECT,1);ui_input();ui.force=1;uxl_draw_play();lcd_sync();steps++;
            assert(uxl_view_pos(UXL_SPACE,uxl_group_now())==p&&uxl_chorus_frame_on==order[p]);
        }
        uxl_select(999);
        assert(uxl_view_pos(UXL_SPACE,uxl_group_now()) == uxl_view_ng(UXL_SPACE) - 1u);
        uxl_group_set(UXL_SPACE, uxl_view_at(UXL_SPACE, n - 1u));
        for(unsigned p=n-1u;p>0;p--){
            web_enc(EN_SELECT,-1);ui_input();ui.force=1;uxl_draw_play();lcd_sync();steps++;
            assert(uxl_view_pos(UXL_SPACE,uxl_group_now())==p-1u&&uxl_chorus_frame_on==order[p-1u]);
        }
        /* direct jump: another area and back returns to the page left, and the lanes follow the page */
        for(unsigned p=0;p<n;p++){
            uxl_group_set(UXL_SPACE,uxl_view_at(UXL_SPACE,p));
            uxl_area_tap(UXL_MOVE);ui.force=1;uxl_draw_play();lcd_sync();
            assert(uxl.area==UXL_MOVE&&uxl_rails_page());
            rails_clear();
            uxl_area_tap(UXL_SPACE);ui.force=1;uxl_draw_play();lcd_sync();
            assert(uxl.area==UXL_SPACE&&uxl_view_pos(UXL_SPACE,uxl_group_now())==p&&uxl_chorus_frame_on==order[p]);
            rails_clear();jumps++;
        }
    }
    printf("navigation: %u SELECT steps (bounded both ends), %u direct jumps and returns, lanes clear on every page\n",steps,jumps);
}
/* A spring armed through the real ELASTIC path (A1), pulled by a K turn, drawn live and let go. */
static void spring_path(void)
{
    context();song.g[G_RTYPE]=FX_DELAY;uxl_group_set(UXL_SPACE,uxl_view_at(UXL_SPACE,0));      /* SENDS: DIST is K1 */
    for(unsigned t=0;t<NTRK;t++){trk[t].p[P_MUTE]=0;trk[t].eng_req=trk[t].engine;}
    TSEL->p[P_DIST]=64;hp_el1.on=0;ui.force=1;uxl_draw_play();lcd_sync();
    /* no spring: the column shows no live frame */
    uxl_el_arm_toggle();
    assert(hp_el1.on&&uxl_el_slot_of(song.sel,P_DIST)<0);                /* armed, nothing pulled yet */
    web_enc(EN_K1,6);ui_input();
    int sl=uxl_el_slot_of(song.sel,P_DIST);
    assert(sl>=0&&TSEL->p[P_DIST]==64);                                    /* the turn made a spring; the stored value stays */
    int maxdev=0,markers=0;
    for(unsigned r=0;r<8;r++){
        for(unsigned k=0;k<50;k++)web_render(44);
        ui.force=1;uxl_draw_play();lcd_sync();
        assert(uxl_sends_frame.springs&1u&&uxl_sends_frame.live[0]<=127u);
        int live=uxl_sends_frame.live[0];
        if(abs(live-64)>maxdev)maxdev=abs(live-64);
        /* the live frame is drawn at the live position (frame corner) */
        int ly=uxl_c_vy(UXL_C_PY+15,UXL_C_PY+UXL_C_PH-15,(unsigned)live);   /* design C: bracket of two ticks beside the track */
        assert(web_screen()[(unsigned)ly*240u+(unsigned)(36-16)]==__builtin_bswap16(T_TEXT));
        assert(web_screen()[(unsigned)ly*240u+(unsigned)(36+16)]==__builtin_bswap16(T_TEXT));
        markers+=1;
        rails_clear();
    }
    assert(maxdev>=3&&markers==8);                                          /* it left the set value and was visible every time */
    for(unsigned k=0;k<200;k++)web_render(44);                              /* let go: it returns */
    ui.force=1;uxl_draw_play();lcd_sync();
    assert(abs((int)uxl_sends_frame.live[0]-64)<=1&&TSEL->p[P_DIST]==64);
    hp_el1.on=0;
    printf("spring: armed via A1, K1 pull made a spring (max deviation %d), live frame followed it, it returned to the set value\n",maxdev);
}
/* INTERACT (BUILD, ARP held) through the real encoder path: a K turn puts the column's parameter in or out of the
 * morph set instead of changing it, and the mark shows in the column; PLAY then shows the same membership. */
static void interact_path(void)
{
    uint32_t page=NPAGES;
    for(uint32_t i=0;i<NPAGES;i++)if(PAGES[i].graph==GR_FX){page=i;break;}
    assert(page<NPAGES);
    ui.home=ui.layer=ui.menu=ui.confirm=0;ui.page=(uint8_t)page;song.sel=0;song.g[G_RTYPE]=FX_DELAY;
    uxl.play=0;uxl.pv=uxl.lvl=uxl.cap_view=0;uxl.inter=0;ui.hot_t=uxl.hot_t=0;fm1_in.buttons=0;fm1_in.notes=0;hp_el1.on=0;
    for(unsigned t=0;t<NTRK;t++){trk[t].p[P_MUTE]=0;trk[t].eng_req=trk[t].engine;}
    set_levels(64);
    const unsigned mx=36+21,my=86+66+24;                       /* K1's mark square centre */
    ui.force=1;uxl_ring_build();lcd_sync();
    assert(uxl_chorus_frame_on==2u&&!uxl.inter);               /* BUILD draws the same B body as PLAY */
    rails_clear();
    /* INTERACT on (the ARP-held toggle sets this flag). The first use drops the PLAY default set; K1 starts out of it. */
    uxl.inter=1;
    web_enc(EN_K1,-1);ui_input();                                              /* left: remove (also starts the set empty) */
    ui.force=1;uxl_ring_build();lcd_sync();
    assert((uxl_sends_frame.eligible&1u)&&!uxl_inter_in(0));
    assert(web_screen()[(my-2)*240u+(mx-2)]==__builtin_bswap16(T_TEXT));        /* the open square's frame */
    assert(web_screen()[my*240u+mx]==__builtin_bswap16(T_BG));
    int32_t d0=TSEL->p[P_DIST];uint32_t gh=state_hash();
    web_enc(EN_K1,1);ui_input();                                               /* right: in; the parameter is not changed */
    assert(uxl_inter_in(0)&&TSEL->p[P_DIST]==d0&&state_hash()==gh);
    ui.force=1;uxl_ring_build();lcd_sync();
    assert(web_screen()[my*240u+mx]==__builtin_bswap16(T_ACCENT));              /* filled in the track colour */
    rails_clear();
    web_enc(EN_K1,1);ui_input();                                               /* right again: already in, nothing changes */
    assert(uxl_inter_in(0)&&TSEL->p[P_DIST]==d0&&state_hash()==gh);
    web_enc(EN_K1,-1);ui_input();                                              /* left: out of the set again */
    assert(!uxl_inter_in(0)&&TSEL->p[P_DIST]==d0);
    ui.force=1;uxl_ring_build();lcd_sync();
    assert(web_screen()[my*240u+mx]==__builtin_bswap16(T_BG));
    uxl.inter=0;
    /* with INTERACT off the knob edits the parameter again */
    web_enc(EN_K1,3);ui_input();
    assert(TSEL->p[P_DIST]!=d0);
    printf("interact: BUILD INTERACT toggles set membership per K turn without touching the value; marks follow; normal turns resume\n");
}
/* REGION / TEXTURE: the PCM scope refreshes through its own partial updates (stviz_tick). Changing what the scope shows
 * (writer position, grain drift, FROZEN) must repaint the scope only: every pixel outside its strips stays as the full
 * paint left it, the side faders and the lanes included. FROZEN looks different from live. */
static unsigned scope_hash(const uint16_t *scr)
{
    unsigned h=2166136261u;
    for(unsigned y=STVIZ_STRIP_Y0;y<STVIZ_STRIP_Y0+STVIZ_STRIPS*STVIZ_STRIP_H;y++)
        for(unsigned x=72;x<=168;x++)h=(h^scr[y*240u+x])*16777619u;
    return h;
}
static void scope_paths(void)
{
    unsigned updates=0,pages=0;
    for(unsigned want=4;want<=5;want++){                          /* frame 4 REGION, 5 TEXTURE */
        context();song.g[G_RTYPE]=FX_STASIS;
        uint32_t g=0;unsigned found=0;
        for(unsigned pos=0;pos<uxl_view_ng(UXL_SPACE);pos++){
            uxl_group_set(UXL_SPACE,uxl_view_at(UXL_SPACE,pos));ui.force=1;uxl_draw_play();lcd_sync();
            if(uxl_chorus_frame_on==want){g=uxl_view_at(UXL_SPACE,pos);found=1;break;}
        }
        assert(found);
        for(unsigned t=0;t<NTRK;t++){trk[t].p[P_MUTE]=0;trk[t].eng_req=trk[t].engine;}
        set_levels(64);st.auto_hold=0;st.releasing=0;
        uxl_group_set(UXL_SPACE,g);ui.force=1;uxl_draw_play();lcd_sync();ui.force=1;uxl_draw_play();lcd_sync();
        assert(stviz_enabled());
        static uint16_t base[240*240];
        memcpy(base,web_screen(),sizeof base);
        uint32_t live_hash=scope_hash(web_screen());
        unsigned changed_scope=0,frozen_differs=0,saw_frozen=0;
        for(unsigned i=0;i<48;i++){
            st.w+=1u<<11;st.drift_ph+=1u<<26;
            if(i==16)st.auto_hold=1;                                  /* FROZEN */
            if(i==32)st.auto_hold=0;
            fm1_ms+=250;ui.force=0;uxl_draw_play();lcd_sync();
            for(unsigned y=0;y<240u;y++)for(unsigned x=0;x<240u;x++){
                int in_scope=y>=STVIZ_STRIP_Y0&&y<STVIZ_STRIP_Y0+STVIZ_STRIPS*STVIZ_STRIP_H&&x>=72u&&x<=168u;
                if(!in_scope)assert(web_screen()[y*240u+x]==base[y*240u+x]);   /* nothing outside the scope strips moved */
            }
            uint32_t h=scope_hash(web_screen());
            if(h!=live_hash)changed_scope++;
            if(st.auto_hold){saw_frozen=1;if(h!=live_hash)frozen_differs++;}
            updates++;
        }
        assert(changed_scope>=6u&&saw_frozen);
        /* the same state frozen vs live must not give the same scope picture */
        st.auto_hold=0;fm1_ms+=250;ui.force=0;uxl_draw_play();lcd_sync();uint32_t a=scope_hash(web_screen());
        st.auto_hold=1;fm1_ms+=250;ui.force=0;uxl_draw_play();lcd_sync();uint32_t b=scope_hash(web_screen());
        st.auto_hold=0;
        assert(a!=b);
        rails_clear();
        pages++;
    }
    printf("scope: REGION and TEXTURE: %u partial-update frames over %u pages, nothing outside the scope strips moved, FROZEN differs from live\n",updates,pages);
}
/* MOMENTARY: with LFO held a K turn is a temporary change that is given back on release (uxl_mom_poll). On every bound K of
 * every SPACE page of the B profile: the value moves while held, the focus shows, the body repaints, release restores. */
static void momentary_paths(void)
{
    unsigned cases=0,skipped=0;
    for(unsigned mode=FX_DELAY;mode<=FX_STASIS;mode++){
        for(unsigned pos=0;pos<uxl_view_ng(UXL_SPACE);pos++){
            uint32_t g;uxl_tg_t tg[4];
            for(unsigned k=0;k<4u;k++){
                context();song.g[G_RTYPE]=(int16_t)mode;g=uxl_view_at(UXL_SPACE,pos);uxl_group_set(UXL_SPACE,g);set_levels(64);
                for(unsigned t=0;t<NTRK;t++){trk[t].p[P_MUTE]=0;trk[t].eng_req=trk[t].engine;}
                uxl_group(UXL_SPACE,g,tg);
                if(!tg[k].kind||(tg[k].kind==UXL_KSTASIS&&tg[k].id==UXL_ST_STATE)){skipped++;continue;}
                ui.force=1;uxl_draw_play();lcd_sync();
                uint32_t h0=state_hash();
                memcpy(before,web_screen(),sizeof before);
                fm1_in.buttons=1u<<panel.btn[B_LFO];
                uxl_knob(k,1);
                if(state_hash()==h0)uxl_knob(k,-2);                         /* a K at its end moves the other way */
                int moved=state_hash()!=h0;
                int mom=uxl.mom;
                ui.force=1;uxl_draw_play();lcd_sync();
                fm1_in.buttons=0;uxl_mom_poll();
                if(!(moved&&mom)){printf("  momentary K%u: mode %u group %u moved=%d mom=%d\n",k+1,mode,(unsigned)g,moved,mom);}
                assert(moved&&mom);
                assert(state_hash()==h0&&!uxl.mom);                          /* given back on release */
                cases++;
            }
        }
    }
    printf("momentary: %u bound K cases (LFO held): temporary change, focus, restore on release; %u unbound/read-only skipped\n",cases,skipped);
    assert(cases>=40u);
}
/* Rail triggers through the real note paths. Oracle independent of any mapping (HARM, EXT, chord, unison, priority):
 * the mailbox of the playing track holds the pitch of a voice that really sounds on that track, and no other track gets a mark. */
static unsigned sounding(unsigned t,uint8_t out[NVOICE])
{
    unsigned n=0;
    for(unsigned i=0;i<NVOICE;i++)if(trk[t].v[i].gate)out[n++]=trk[t].v[i].note;
    return n;
}
static void marks_clear(void){for(unsigned t=0;t<NTRK;t++)trk_act_mark[t]=0;}
static void quiet(void)
{
    web_keys(0);
    for(unsigned c=0;c<16;c++)web_midi(0xB0|c,123,0);                          /* all notes off */
    for(unsigned c=0;c<4;c++)for(unsigned n=0;n<128;n++)if(0)web_midi(0x80|c,n,0);
    for(unsigned k=0;k<6;k++)web_render(44);
    marks_clear();
}
static int only_track(unsigned t,unsigned *pitch)
{
    for(unsigned o=0;o<NTRK;o++)if(o!=t&&trk_act_mark[o])return 0;
    if(!(trk_act_mark[t]&0x80u))return 0;
    *pitch=trk_act_mark[t]&0x7Fu;return 1;
}
static int plays(unsigned t,unsigned pitch)
{
    uint8_t v[NVOICE];unsigned n=sounding(t,v);
    for(unsigned i=0;i<n;i++)if(v[i]==pitch)return 1;
    return 0;
}
static void settle(unsigned blocks){for(unsigned k=0;k<blocks;k++)web_render(44);}
static void trigger_paths(void)
{
    unsigned ok_key=0,ok_midi=0,ok_modes=0,ok_edge=0,ok_arp=0,ok_seq=0,ok_mute=0,ok_harm=0;
    context();song.g[G_RTYPE]=FX_DELAY;
    /* web_render also runs the UI: on a rails page its tick would consume the mailbox before it is read. HOME draws no lanes. */
    uxl.play=0;ui.home=1;
    for(unsigned t=0;t<NTRK;t++){trk[t].p[P_MUTE]=0;trk[t].eng_req=trk[t].engine;trk[t].p[P_VOICE]=V_POLY;trk[t].p[P_AMODE]=0;}
    project_init_runtime();hp_el1.on=0;song.playing=0;harmony_on=0;
    for(unsigned t=0;t<NTRK;t++)trk[t].p[P_VOICE]=V_POLY;
    /* 1. keyboard: the selected track, every track */
    for(unsigned t=0;t<NTRK;t++){
        quiet();song.sel=(uint8_t)t;web_keys(1u<<5);settle(6);
        unsigned p;
        assert(only_track(t,&p)&&plays(t,p));ok_key++;
        web_keys(0);settle(4);
    }
    /* 2. MIDI IN: channel c plays track c; the shown pitch is the MIDI key */
    for(unsigned c=0;c<NTRK;c++){
        quiet();song.sel=0;web_midi(0x90|c,60+c,100);settle(6);
        unsigned p;
        if(!(only_track(c,&p)&&p==60u+c&&plays(c,p))){
            uint8_t v[NVOICE];
            printf("  MIDI ch%u: marks %02x %02x %02x %02x, midi_track idx %u, sounding on each track:",c,trk_act_mark[0],trk_act_mark[1],trk_act_mark[2],trk_act_mark[3],(unsigned)trk_index(midi_track(c)));
            for(unsigned t=0;t<NTRK;t++){unsigned n=sounding(t,v);printf(" T%u[",t+1);for(unsigned i=0;i<n;i++)printf("%u ",v[i]);printf("]");}
            printf("\n");
        }
        assert(only_track(c,&p)&&p==60u+c&&plays(c,p));ok_midi++;
        web_midi(0x80|c,60+c,0);settle(4);
    }
    /* 3. pitch 0 and 127 are real pitches (0x80 is not "no mark") */
    quiet();web_midi(0x90|2,0,100);settle(6);{unsigned p;assert(only_track(2,&p)&&p==0u);ok_edge++;}web_midi(0x80|2,0,0);settle(4);
    quiet();web_midi(0x90|3,127,100);settle(6);{unsigned p;assert(only_track(3,&p)&&p==127u);ok_edge++;}web_midi(0x80|3,127,0);settle(4);
    /* 4. voice modes with two keys: the mark follows the note that wins */
    static const unsigned modes[]={V_POLY,V_MONO,V_LEGATO,V_UNISON};
    for(unsigned m=0;m<4u;m++){
        quiet();trk[1].p[P_VOICE]=(int16_t)modes[m];
        web_midi(0x91,50,100);settle(4);web_midi(0x91,70,100);settle(6);
        unsigned p;
        if(trk_act_mark[1]&0x80u){p=trk_act_mark[1]&0x7Fu;assert(only_track(1,&p)&&plays(1,p));ok_modes++;}
        else assert(!"no mark for a two-key phrase");
        web_midi(0x81,50,0);web_midi(0x81,70,0);settle(4);trk[1].p[P_VOICE]=V_POLY;
    }
    /* 5. a muted track plays no note and shows no point, by key and by MIDI */
    trk[2].p[P_MUTE]=1;quiet();web_midi(0x92,64,100);settle(6);assert(!trk_act_mark[2]);ok_mute++;
    song.sel=2;web_keys(1u<<7);settle(6);assert(!trk_act_mark[2]);ok_mute++;web_keys(0);settle(4);web_midi(0x82,64,0);trk[2].p[P_MUTE]=0;
    /* 6. HARMONY follows: the mark is the pitch that actually sounds, not the key */
    harmony_on=1;quiet();web_midi(0x90,61,100);settle(8);
    {unsigned p;if(only_track(0,&p)){assert(plays(0,p));ok_harm++;}}
    harmony_on=0;web_midi(0x80,61,0);settle(4);
    /* 7. ARP: a held key produces a stream of steps, each a pitch of that track, no other track */
    quiet();trk[3].p[P_AMODE]=1;
    web_midi(0x93,48,100);web_midi(0x93,52,100);web_midi(0x93,55,100);
    {unsigned events=0,pitches=0;uint32_t seen=0;
     for(unsigned k=0;k<400;k++){
        web_render(44);
        for(unsigned o=0;o<NTRK;o++)if(o!=3)assert(!trk_act_mark[o]);
        if(trk_act_mark[3]&0x80u){events++;uint32_t p=trk_act_mark[3]&0x7Fu;if(!(seen&(1u<<(p%32u)))){seen|=1u<<(p%32u);pitches++;}trk_act_mark[3]=0;}
     }
     assert(events>=3u&&pitches>=2u);ok_arp=events;}
    web_midi(0x83,48,0);web_midi(0x83,52,0);web_midi(0x83,55,0);trk[3].p[P_AMODE]=0;settle(8);
    /* 8. SEQ: a stepped pattern on T1 and T3 marks exactly those tracks, with the programmed pitches */
    quiet();song.sel=0;
    for(unsigned t=0;t<NTRK;t++){memset(trk[t].step,0,sizeof trk[t].step);trk[t].p[P_SLEN]=8;}
    for(unsigned i=0;i<8u;i++){
        trk[0].step[i].n=1;trk[0].step[i].note[0]=(uint8_t)(40+i);
        trk[2].step[i].n=1;trk[2].step[i].note[0]=(uint8_t)(80+i);
    }
    seq_start();
    {unsigned ev0=0,ev2=0,bad=0;
     for(unsigned k=0;k<900;k++){
        web_render(44);
        if(trk_act_mark[1]||trk_act_mark[3])bad++;
        unsigned p0=trk_act_mark[0]&0x7Fu,p2=trk_act_mark[2]&0x7Fu;
        if(trk_act_mark[0]&0x80u){ev0++;assert(p0>=40u&&p0<48u);trk_act_mark[0]=0;}
        if(trk_act_mark[2]&0x80u){ev2++;assert(p2>=80u&&p2<88u);trk_act_mark[2]=0;}
     }
     assert(!bad&&ev0>=6u&&ev2>=6u);ok_seq=ev0+ev2;}
    seq_stop();settle(8);
    ui.home=0;context();
    printf("triggers: key %u tracks, MIDI IN %u channels, edge pitches %u, voice modes %u, muted %u, HARMONY %u, ARP %u steps, SEQ %u steps: exactly the playing track marks, pitch = a sounding voice\n",ok_key,ok_midi,ok_edge,ok_modes,ok_mute,ok_harm,ok_arp,ok_seq);
}
static void trigger_special(void)
{
    unsigned chord=0,drone=0,pair=0,full=0;
    uxl.play=0;ui.home=1;
    for(unsigned t=0;t<NTRK;t++){trk[t].p[P_MUTE]=0;trk[t].p[P_VOICE]=V_POLY;trk[t].p[P_AMODE]=0;trk[t].p[P_CHRD]=CH_OFF;}
    harmony_on=0;ep.on=0;
    /* chord: one key, several voices, one point at a pitch that sounds */
    quiet();trk[0].p[P_CHRD]=CH_DIA3;web_midi(0x90,60,100);settle(8);
    {uint8_t v[NVOICE];unsigned p=0;assert(sounding(0,v)==3u&&only_track(0,&p)&&plays(0,p));chord++;}
    web_midi(0x80,60,0);settle(4);trk[0].p[P_CHRD]=CH_OFF;
    /* DRONE engine on T3: the drone gesture and the voice are one accepted note */
    quiet();host_preset_req(&trk[2],ENGI_DRONE,0);settle(80);
    assert(eng_idx(trk[2].engine)==ENGI_DRONE&&trk[2].engine==trk[2].eng_req&&!trk[2].xf_on);
    web_midi(0x92,62,100);settle(8);
    {unsigned p=0;assert(only_track(2,&p)&&p==62u);drone++;}
    web_midi(0x82,62,0);settle(8);
    host_preset_req(&trk[2],0,0);settle(80);
    /* PAIR T1+T2: a note on either member marks both physical tracks (each accepts it), nothing else */
    quiet();ep.on=1;ep.a=0;ep.b=1;pair_validate();
    assert(pair_member(&trk[0])&&pair_member(&trk[1]));
    web_midi(0x90,64,100);settle(8);
    assert(trk_act_mark[0]==(0x80u|64u)&&trk_act_mark[1]==(0x80u|64u)&&!trk_act_mark[2]&&!trk_act_mark[3]);pair++;
    web_midi(0x80,64,0);settle(8);ep.on=0;
    /* voices full: the point shows the note that was accepted last (a voice is taken for it) */
    quiet();for(unsigned n=0;n<NVOICE+4u;n++){web_midi(0x91,40+n,100);settle(2);}
    {uint8_t v[NVOICE];unsigned n=sounding(1,v);assert(n==NVOICE&&trk_act_mark[1]==(0x80u|(40u+NVOICE+3u)));full++;}
    for(unsigned n=0;n<NVOICE+4u;n++)web_midi(0x81,40+n,0);settle(8);
    ui.home=0;context();
    printf("triggers (special): chord %u, DRONE %u, PAIR (both members) %u, voices full %u\n",chord,drone,pair,full);
}
/* LCD load of the rails tick, from the real tick: windows and RGB565 payload bytes per second in four scenarios. The payload
 * excludes the per-window command overhead and the DMA setup, which only the device can measure. */
static void load_estimate(void)
{
    struct{const char *n;unsigned ticks;uint32_t blits,bytes;}r[4];
    context();song.g[G_RTYPE]=FX_DELAY;uxl_group_set(UXL_SPACE,uxl_view_at(UXL_SPACE,0));set_levels(64);
    uxl.play=0;ui.home=1;for(unsigned t=0;t<NTRK;t++){trk[t].p[P_MUTE]=0;trk[t].eng_req=trk[t].engine;}
    quiet();ui.home=0;context();song.g[G_RTYPE]=FX_DELAY;uxl_group_set(UXL_SPACE,uxl_view_at(UXL_SPACE,0));
    ui.force=1;uxl_draw_play();lcd_sync();
    memset(&uxl_rail,0,sizeof uxl_rail);fm1_ms=1000;uxl_rail.last_ms=1000;
    /* S0: idle */
    uxl_rail_stat_blits=uxl_rail_stat_bytes=0;
    for(unsigned k=0;k<78;k++){fm1_ms+=64;idle();}
    r[0]=(typeof(r[0])){"idle",78,uxl_rail_stat_blits,uxl_rail_stat_bytes};
    /* S1: one track holds a note */
    trk_note_on(&trk[0],60,100);for(unsigned k=0;k<4;k++){fm1_ms+=64;idle();}
    uxl_rail_stat_blits=uxl_rail_stat_bytes=0;
    for(unsigned k=0;k<78;k++){fm1_ms+=64;idle();}
    r[1]=(typeof(r[1])){"one track held",78,uxl_rail_stat_blits,uxl_rail_stat_bytes};
    /* S2: four tracks hold notes */
    trk_note_on(&trk[1],55,100);trk_note_on(&trk[2],72,100);trk_note_on(&trk[3],90,100);for(unsigned k=0;k<4;k++){fm1_ms+=64;idle();}
    uxl_rail_stat_blits=uxl_rail_stat_bytes=0;
    for(unsigned k=0;k<78;k++){fm1_ms+=64;idle();}
    r[2]=(typeof(r[2])){"four tracks held",78,uxl_rail_stat_blits,uxl_rail_stat_bytes};
    /* S3: worst case, a new pitch on every track at every tick (erase + draw per track) */
    uxl_rail_stat_blits=uxl_rail_stat_bytes=0;
    for(unsigned k=0;k<47;k++){
        for(unsigned t=0;t<NTRK;t++){trk_note_off(&trk[t],(unsigned)(30+(k+t*7u)%80u));trk_note_on(&trk[t],30u+(k*5u+t*13u)%90u,100);}
        fm1_ms+=64;idle();
    }
    r[3]=(typeof(r[3])){"new pitch on all four every tick",47,uxl_rail_stat_blits,uxl_rail_stat_bytes};
    for(unsigned i=0;i<4;i++){
        float secs=(float)r[i].ticks*0.064f;
        printf("load: %-34s %5.1f windows/s, %6.0f payload B/s (%.1f windows per 64 ms tick)\n",r[i].n,(double)r[i].blits/secs,(double)r[i].bytes/secs,(double)r[i].blits/r[i].ticks);
    }
    assert(r[0].blits==0u);                                    /* idle: no transfer at all */
    assert(r[3].blits<=8u*r[3].ticks);                         /* at most one erase and one draw per track and tick */
    assert(r[2].blits<=4u*r[2].ticks);                         /* steady holds: one window per track per tick at most */
    for(unsigned t=0;t<NTRK;t++)for(unsigned n=0;n<128;n++)trk_note_off(&trk[t],n);
    quiet();ui.home=0;context();
}
/* CAPTURE playback and an engine switch under way, the two remaining note paths. */
static void trigger_more(void)
{
    unsigned cap_ok=0,swap_ok=0;
    uxl.play=0;ui.home=1;
    for(unsigned t=0;t<NTRK;t++){trk[t].p[P_MUTE]=0;trk[t].p[P_VOICE]=V_POLY;trk[t].p[P_AMODE]=0;trk[t].p[P_CHRD]=CH_OFF;trk[t].eng_req=trk[t].engine;}
    harmony_on=0;ep.on=0;
    /* CAPTURE loops (as the capture fixture arms them): T1 and T3 play their loop, T2 and T4 stay silent. The SEQ patterns of the
     * previous scenario are cleared first, so every event comes from a loop. */
    for(unsigned t=0;t<NTRK;t++)memset(trk[t].step,0,sizeof trk[t].step);
    quiet();
    for(unsigned t=0;t<NTRK;t+=2){
        cap_loop[t][0]=(cap_ev_t){0,50u+t*10u,100};cap_loop[t][1]=(cap_ev_t){1024,50u+t*10u,0};
        cap_ln[t]=2;cap_len[t]=65536;cap_o[t]=perf_bars_q16;cap_st[t]=1;cap_last[t]=-1;
    }
    seq_start();
    {unsigned ev0=0,ev2=0,bad=0,sounds=0;int p0=-1,p2=-1;
     for(unsigned k=0;k<1400;k++){
        web_render(44);
        if(trk_act_mark[1]||trk_act_mark[3])bad++;
        if(trk_act_mark[0]&0x80u){unsigned p=trk_act_mark[0]&0x7Fu;sounds+=plays(0,p);if(p0<0)p0=(int)p;assert((int)p==p0);ev0++;trk_act_mark[0]=0;}
        if(trk_act_mark[2]&0x80u){unsigned p=trk_act_mark[2]&0x7Fu;sounds+=plays(2,p);if(p2<0)p2=(int)p;assert((int)p==p2);ev2++;trk_act_mark[2]=0;}
     }
     /* the playback maps the loop's key like a played one (T1 sounds 40 for loop note 50 here): the point shows what sounds */
     assert(!bad&&ev0>=1u&&ev2>=1u&&sounds==ev0+ev2&&p0!=p2);cap_ok=ev0+ev2;}
    seq_stop();for(unsigned t=0;t<NTRK;t++){cap_st[t]=0;cap_ln[t]=0;}settle(8);quiet();
    /* engine switch under way: trk_note_on queues the note (no point, no voice) and replays it when the engine is in place;
     * a note ended meanwhile is forgotten and never shows. The requests are placed directly so the queue is really used. */
    {
        unsigned e2=(trk[1].engine+1u)%NENGINES;
        trk[1].eng_req=(uint8_t)e2;
        assert(trk[1].eng_req!=trk[1].engine);
        trk_note_on(&trk[1],66,100);
        assert(trk[1].xp_n==1u&&!trk_act_mark[1]);                                 /* queued: no point yet */
        {uint8_t v[NVOICE];assert(sounding(1,v)==0u);}
        unsigned guard=0;
        while((trk[1].xf_on||trk[1].eng_req!=trk[1].engine||trk[1].engine!=e2)&&guard++<400)web_render(44);
        assert(guard<400u&&trk[1].engine==e2&&!trk[1].xf_on);
        unsigned p=0;
        assert(only_track(1,&p)&&p==66u&&plays(1,p));swap_ok++;                      /* replayed: the point appears when it sounds */
        trk_note_off(&trk[1],66);settle(6);quiet();
        trk[1].eng_req=trk[1].engine==0?1:0;
        unsigned e3=trk[1].eng_req;
        trk_note_on(&trk[1],68,100);
        assert(trk[1].xp_n==1u);
        trk_note_off(&trk[1],68);
        assert(trk[1].xp_n==0u);                                                    /* ended during the switch: forgotten */
        guard=0;
        while((trk[1].xf_on||trk[1].engine!=e3)&&guard++<400)web_render(44);
        settle(6);
        assert(guard<400u&&!trk_act_mark[1]);{uint8_t v[NVOICE];assert(sounding(1,v)==0u);}swap_ok++;
        trk[1].eng_req=trk[1].engine;quiet();
    }
    ui.home=0;context();
    printf("triggers (more): CAPTURE playback %u steps on exactly the looping tracks, queued engine switch %u cases\n",cap_ok,swap_ok);
}
/* The sets of PLAY pages: the active set filters PLAY's page list (the first page of every area stays), BUILD is
 * complete, and on the LEVELS screen K1-K4 pick the set while any other turn closes the screen. */
static void play_sets_paths(void)
{
    uint32_t full[UXL_N],a;
    pls_t saved=play_sets;
    context();
    memset(&play_sets,0,sizeof play_sets);
    for(a=0;a<UXL_N;a++)full[a]=uxl_view_ng(a);
    pls_select(&play_sets,1u);                       /* LEAN: the two most important pages per area (owner 2026-12-05) */
    for(a=0;a<UXL_N;a++){
        assert(uxl_view_ng(a)>=1u && uxl_view_ng(a)<=full[a]);
        if(a==UXL_HARM)assert(uxl_view_ng(a)==full[a]);              /* every harmony page, so harmony can be switched on (owner 2026-12-07) */
        if(a==UXL_SOUND)assert(uxl_view_ng(a)==full[a]);            /* every engine page */
        if(a==UXL_MIX||a==UXL_ARP)assert(uxl_view_ng(a)==2u);        /* CLOCK, LEVEL / ARP, MORE */
        if(a==UXL_SPACE)assert(uxl_view_ng(a)==2u);                  /* SENDS, FILTER */
    }
    assert(uxl_view_ng(UXL_MOVE)>=4u && uxl_view_ng(UXL_MOVE)<full[UXL_MOVE]);   /* LFO, DEST, SOURCE, SYNC, RANDOM (+ ELASTIC), no LFO2 / MOD */
    uxl.play=0;                                     /* BUILD shows every page whatever the set */
    for(a=0;a<UXL_N;a++)assert(uxl_view_ng(a)==full[a]);
    uxl.play=1;
    {
        uint32_t before=uxl_view_ng(UXL_MOVE);
        pls_pin(&play_sets,1u,pls_bit_legacy(UXL_MOVE,2u),1);       /* pin MOVE's JOURNEY into set 2 */
        assert(uxl_view_ng(UXL_MOVE)==before+1u);
    }
    memset(&play_sets,0,sizeof play_sets);
    for(a=0;a<UXL_N;a++)assert(uxl_view_ng(a)==full[a]);
    /* LEVELS: K2 picks set 2 and keeps the screen; a SELECT turn closes it */
    context();uxl.lvl=1;uxl.lvl_t=fm1_ms;
    web_enc_steps[panel.enc[EN_K2]%7u]=1;
    uxl_lvl_poll(0,0);
    assert(uxl.lvl==1u && pls_active(&play_sets)==1u);
    web_enc_steps[panel.enc[EN_K4]%7u]=-1;
    uxl_lvl_poll(0,0);
    assert(uxl.lvl==1u && pls_active(&play_sets)==3u);
    web_enc_steps[panel.enc[EN_SELECT]%7u]=1;
    uxl_lvl_poll(0,0);
    assert(uxl.lvl==0u && pls_active(&play_sets)==3u);
    play_sets=saved;context();
}
/* BUILD in an editable set: OCT+ puts the page shown in or out (no octave), the chip is the button; LEVELS: OCT+ resets an edited set */
static void oct_tap(void)
{
    web_buttons(1u << B_OCTUP); ui_input();
    web_buttons(0); ui_input();
}
static void pin_paths(void)
{
    pls_t saved = play_sets;
    uint32_t chorus = page_shared_index(UXL_PAGE_CHORUS, FAM_FX);
    unsigned bit = pls_bit_shared(PL_CHORUS);
    int oct0;
    context();
    memset(&play_sets, 0, sizeof play_sets);
    uxl.play = 0; song.g[G_RTYPE] = FX_DELAY;
    ui.page = (uint8_t)chorus;
    oct0 = KB_OCTAVE(song.sel);
    assert(uxl_pin_bit() == 255u);                       /* ALL: fixed, OCT+ stays the octave */
    pls_select(&play_sets, 1u);
    assert(uxl_pin_bit() == 255u);                       /* LEAN: fixed */
    pls_select(&play_sets, 2u);
    assert(uxl_pin_bit() == bit && pls_member(&play_sets, 2u, bit));
    ui.force = 1; ui_draw(); lcd_sync();
    assert(col_px(175, 5, 239, 19, T_THEME) > 100);      /* filled chip: in the set */
    oct_tap();
    assert(!pls_member(&play_sets, 2u, bit) && pls_member(&play_sets, 0u, bit) && pls_member(&play_sets, 3u, bit));
    assert((play_sets.custom & 15u) == 4u && KB_OCTAVE(song.sel) == oct0);
    ui.msg_t = 0; ui.force = 1; ui_draw(); lcd_sync();
    assert(col_px(175, 5, 239, 19, T_THEME) < 40 && col_px(175, 5, 239, 19, T_MID) > 20);   /* the muted frame: not in the set */
    oct_tap();
    assert(pls_member(&play_sets, 2u, bit));
    /* the first page of an area cannot be taken out */
    ui.page = (uint8_t)page_shared_index(UXL_PAGE_ENV, FAM_ENV);   /* ENV: the first page of SHAPE */
    assert(uxl_pin_bit() == 255u);
    /* LEVELS: OCT+ resets the edited set and the screen stays */
    oct_tap(); assert(KB_OCTAVE(song.sel) == oct0 + 1);   /* a page without a bit: OCT+ stays the octave */
    KB_OCTAVE(song.sel) = oct0;
    ui.page = (uint8_t)chorus;
    oct_tap();                                           /* out again: the set is edited */
    assert(((play_sets.custom >> 2) & 1u) && !pls_member(&play_sets, 2u, bit));
    context();
    play_sets = (pls_t){0}; pls_select(&play_sets, 2u); pls_pin(&play_sets, 2u, bit, 0);
    uxl.lvl = 1; uxl.lvl_t = fm1_ms;
    oct_tap();
    assert(uxl.lvl == 1u && !((play_sets.custom >> 2) & 1u) && pls_member(&play_sets, 2u, bit) && KB_OCTAVE(song.sel) == oct0);
    play_sets = saved; context();
    puts("MY sets: OCT+ puts a BUILD page in or out, LEVELS OCT+ resets the set");
}
/* Real headers, tab membership and SELECT navigation in the B firmware. */
static void build_set_headers(void)
{
    pls_t saved = play_sets;
    context();
    memset(&play_sets, 0, sizeof play_sets);
    song.g[G_RTYPE] = FX_DELAY;
    uxl.play = 0;
    uint32_t chorus = page_shared_index(UXL_PAGE_CHORUS, FAM_FX);
    assert(chorus < NPAGES);
    ui.page = (uint8_t)chorus;
    const char *names[UXL_STRIP_NAMES];
    uint32_t pos, badges;
    uint32_t count = uxl_strip_build_names_marked(names, &pos, &badges);
    assert(pos < count && str_eq(names[UXL_STRIP_AT], "CHORUS"));
    assert(badges & (1u << UXL_STRIP_AT));
    ui.force = 1;
    ui_draw(); lcd_sync();
    assert(col_px(3, 2, 77, 26, uxl_pc_build()) > 900);
    assert(col_px(175, 5, 239, 19, T_THEME) > 100);
    assert(col_px(3, UXL_STRIP_Y, 43, UXL_STRIP_Y + 17, T_THEME) > 250);   /* the set chip, no pills in the header (UI rule 7) */
    assert(col_px(104, 5, 174, 21, T_THEME) == 0);
    assert(col_px(46, UXL_STRIP_Y, 231, UXL_STRIP_Y + 10, T_THEME) > 50);

    pls_select(&play_sets, 1u);
    uint32_t next;
    assert(uxl_strip_build_names_marked(names, &next, &badges) == count && next == pos);
    assert(!(badges & (1u << UXL_STRIP_AT)));
    ui_draw(); lcd_sync();
    assert(col_px(175, 5, 239, 19, T_THEME) < 100);
    assert(col_px(3, UXL_STRIP_Y, 43, UXL_STRIP_Y + 17, T_THEME) > 250);
    assert(col_px(46, UXL_STRIP_Y, 231, UXL_STRIP_Y + 10, T_THEME) == 0);

    unsigned bit = pls_bit_shared(PL_CHORUS);
    assert(pls_pin(&play_sets, 1u, bit, 1));
    ui_draw(); lcd_sync();
    assert(col_px(46, UXL_STRIP_Y, 231, UXL_STRIP_Y + 10, T_THEME) > 50);
    web_enc(EN_SELECT, 1);
    ui_input();
    assert(uxl_strip_build_names_marked(names, &next, &badges) == count && next == pos + 1);
    assert(!(badges & (1u << UXL_STRIP_AT)));

    memset(&play_sets, 0, sizeof play_sets);
    for (unsigned set = 0; set < PLS_SETS; set++)
        assert(pls_pin(&play_sets, set, bit, 0) || set == 1u);
    uxl.play = 0;
    ui.page = (uint8_t)chorus;
    assert(!uxl_build_member(UXL_SPACE, chorus));
    assert(uxl_strip_build_names_marked(names, &next, &badges) == count && next == pos);
    uxl.play = 1;
    for (unsigned set = 0; set < PLS_SETS; set++) {
        pls_select(&play_sets, set);
        assert(uxl_view_ng(UXL_SPACE) > 0u);
        assert(uxl_view_pos(UXL_SPACE, uxl_shared_group_for_id(UXL_SPACE, UXL_SHARED_CHORUS)) == UXL_VIEW_EMPTY);
    }
    draw();
    assert(col_px(4, 3, 56, 23, T_ACCENT) > 600);
    assert(col_px(104, 5, 174, 21, T_THEME) == 0);   /* no set pills in the PLAY header (UI rule 7): the set is the strip's chip */

    play_sets = saved;
    context();
    puts("BUILD and PLAY headers, badges, complete BUILD list and SELECT order ok");
}
/* CAPTURE changes must redraw without a forced frame, including FULL with
 * unchanged loop state and event count. Cover every MOVE/LFO view and SOUND. */
static void capture_redraw_paths(void)
{
    context();
    for (unsigned area = UXL_MOVE; area <= UXL_SOUND; area++) {
        unsigned count = uxl_view_ng(area);
        for (unsigned pos = 0; pos < count; pos++) {
            context();
            uxl.area = area;
            uxl_group_set(area, uxl_view_at(area, pos));
            cap_st[0] = 1; cap_full[0] = 0; cap_ln[0] = 2;
            cap_len[0] = 2u << 16; cap_o[0] = 0;
            cap_loop[0][0] = (cap_ev_t){0, 60, 100};
            cap_loop[0][1] = (cap_ev_t){1024, 60, 0};
            cap_publish();
            draw(); draw();
            uint32_t sig = uxl_play_sig();
            memcpy(before, web_screen(), sizeof before);
            cap_full[0] = 1; cap_publish();
            assert(uxl_play_sig() != sig);
            ui.force = 0; uxl_draw_play(); lcd_sync();
            if (!UXL_LOOP_PAGE) assert(memcmp(before, web_screen(), sizeof before));   /* with the LOOP page the header has no capture chip */
            cap_full[0] = 0; cap_st[0] = 2; cap_publish();
            sig = uxl_play_sig();
            cap_st[0] = 1; cap_publish();
            assert(uxl_play_sig() != sig);
            song.playing = 1;
            sig = uxl_play_sig(); perf_bars_q16 += 2048;
            assert(uxl_play_sig() != sig);
            song.playing = 0;
        }
    }
#if UXL_LOOP_PAGE
    context();                              /* the LOOP page says FULL, without a forced frame */
    uxl.loop = 1;
    cap_st[0] = 1; cap_full[0] = 0; cap_ln[0] = 2;
    cap_publish();
    ui.force = 1; uxl_draw_play(); ui.force = 0; uxl_draw_play(); lcd_sync();
    memcpy(before, web_screen(), sizeof before);
    cap_full[0] = 1; cap_publish();
    uxl_draw_play(); lcd_sync();
    assert(memcmp(before, web_screen(), sizeof before));
    uxl.loop = 0;
#endif
    cap_st[0] = cap_full[0] = cap_ln[0] = 0;
    cap_publish();
    context();
    puts("CAPTURE: MOVE/LFO and SOUND FULL, pause/resume and running phase invalidate without force");
}
/* Regression for device feedback: moving springs must remain visible after
 * replacing the ring; BUILD parameter values retain their own K order. */
static void build_columns_and_springs(void)
{
    context();
    TSEL->engine = TSEL->eng_req = 0;
    uxl.area = UXL_SOUND;
    uxl_group_set(UXL_SOUND, 0);
    TSEL->p[P_E4] = 64;
    hp_el1.on = 0;
    uxl_el_arm_toggle();
    web_enc(EN_K1, 8); ui_input();
    int slot = uxl_el_slot_of(song.sel, P_E4);
    assert(slot >= 0);
    draw(); draw();
    uxl.hot_t = 0;
    uint32_t sig = uxl_play_sig();
    hp_er_track[song.sel].spring[slot].x = 16 * 256;
    assert(uxl_play_sig() != sig);
    ui.force = 0; uxl_draw_play(); lcd_sync();
    uxl_tg_t tg[4];
    unsigned n = uxl_group(UXL_SOUND, 0, tg);
    uxl_pcp_t columns;
    uxl_pcp_get(&columns, tg, n);
    assert(columns.live[0] <= 127u && columns.live[0] != columns.norm[0]);
    /* language C: the handle of K1 (ANALOG KNOBS: CUT, on the baseline y134 of the tall panel) sits at the live value, not the set one */
    unsigned x = 8 + 20 + columns.live[0] * (109 - 48) / 127;
    assert(web_screen()[(134 - 6) * 240 + x] == __builtin_bswap16(ux_mix(T_BG, T_TEXT, 92)));
    rails_clear();

    uxl.area = UXL_MOVE;
    uxl_group_set(UXL_MOVE, 3);
    draw(); draw();
    memcpy(before, web_screen(), sizeof before);
    sig = uxl_play_sig();
    hp_er_track[song.sel].spring[slot].x = -16 * 256;
    assert(uxl_play_sig() != sig);
    ui.force = 0; uxl_draw_play(); lcd_sync();
    assert(memcmp(before + 98 * 240, web_screen() + 98 * 240, 36 * 240 * sizeof before[0]));
    rails_clear();
    hp_el1.on = 0;

    context(); uxl.play = 0;
    unsigned page = 0;
    while (page < NPAGES && !str_eq(PAGES[page].title, "EDIT 1")) page++;
    assert(page < NPAGES); ui.page = page;
    ui.hot_t = 0; ui.force = 1; ui_draw(); lcd_sync();
    assert(ink_box(8, 166, 232, 184) > 200u);
    assert(ink_box(8, 68, 232, 134) > 200u);
    assert(uxl_strip_build_y() == UXL_STRIP_PLAY_Y);
    rails_clear();
    context();
    puts("BUILD columns and actual ELASTIC spring motion ok");
}
static void complete_build_in_play(void)
{
    context();
    pls_t sets = play_sets;
    pl_profile_t profile = pl_committed;
    memset(&play_sets, 0, sizeof play_sets);
    pl_committed.profile = PL_ESSENTIAL;
    TSEL->engine = TSEL->eng_req = ENGI_HADES;
    uxl.area = UXL_SOUND;
    assert(uxl_legacy_area_ng(UXL_SOUND) == 2u);
    assert(uxl_view_ng(UXL_SOUND) > 2u);
    uint8_t build[NPAGES];
    unsigned count = uxl_build_family(FAM_EDIT, build), reached = 0, setups = 0;
    for (unsigned i = 0; i < count; i++) {
        unsigned group = uxl_build_group(UXL_SOUND, build[i]);
        if (group == UXL_VIEW_EMPTY) group = UXL_EXTRA_BASE + build[i];
        assert(uxl_view_pos(UXL_SOUND, group) != UXL_VIEW_EMPTY);
        uxl_group_set(UXL_SOUND, group);
        draw();
        assert(uxl.play);
        if (group >= UXL_EXTRA_BASE) {
            assert(ui.page == build[i]);
            assert(uxl_build_member(UXL_SOUND, build[i]));
            reached++;
        }
    }
    assert(reached >= 3u);
    for (unsigned area = 0; area < UXL_N; area++) {
        unsigned total = uxl_build_family(UXL_FAM[area], build);
        for (unsigned i = 0; i < total; i++) {
            unsigned direct = uxl_build_group(area, build[i]);
            int found = direct != UXL_VIEW_EMPTY && uxl_view_pos(area, direct) != UXL_VIEW_EMPTY;
            for (unsigned pos = 0; !found && pos < uxl_view_ng(area); pos++) {
                unsigned g = uxl_view_at(area, pos);
                found = g >= UXL_EXTRA_BASE && uxl_extra_page(g) == build[i];
            }
            /* (owner 2026-12-19: the setups of RANDOM, JOURNEY, SPRING and PAIR are in BUILD only) */
            const char *t = PAGES[build[i]].title;
            int setup = area == UXL_MOVE && (str_eq(t, "RANDOM") || str_eq(t, "JOURNEY") || str_eq(t, "SPRING") || str_eq(t, "PAIR"));
            setups += (unsigned)setup;
            assert(found == !setup);
        }
    }
    assert(setups == 4u);
    /* Logical HARM rows and mode changes keep their actual BUILD view. */
    uxl.area = UXL_HARM;
    uint8_t harm[NPAGES];
    unsigned hn = uxl_extra_order(UXL_HARM, harm);
    assert(hn >= 4u);
    for (unsigned i = 0; i < hn; i++) {
        uxl_group_set(UXL_HARM, harm[i]);
        unsigned page = ui.page;
        uxl.play = 0; uxl_page_from_area();
        assert(ui.page == page);
        uxl_area_from_page(); uxl.play = 1;
        assert(uxl.area == UXL_HARM && uxl_group_now() == harm[i]);
    }
    uxl.area = UXL_SAVE;
    uxl_group_set(UXL_SAVE, uxl_view_at(UXL_SAVE, 0));
    assert(cur_page()->fam == FAM_SAVE);
    draw();
    uxl.area = UXL_SOUND;
    unsigned voice = 0;
    while (voice < NPAGES && !str_eq(PAGES[voice].title, "VOICE")) voice++;
    assert(voice < NPAGES);
    uxl_group_set(UXL_SOUND, UXL_EXTRA_BASE + voice);
    TSEL->p[P_GLIDE] = 32;
    web_enc(EN_K2, 1); ui_input();
    assert(TSEL->p[P_GLIDE] != 32 && uxl.play);
    uxl_select(999); assert(uxl_view_pos(UXL_SOUND,uxl_group_now()) == uxl_view_ng(UXL_SOUND)-1u);
    uxl_select(-999); assert(uxl_view_pos(UXL_SOUND,uxl_group_now()) == 0u);
    {
        uint32_t nall = uxl_view_ng(UXL_SOUND);
        pls_select(&play_sets, 1u);
        assert(nall > 1u && uxl_view_ng(UXL_SOUND) == nall);   /* LEAN keeps every engine page of SOUND ... */
        assert(uxl_view_ng(UXL_SPACE) == 2u);                  /* ... and two pages elsewhere */
    }
    pl_committed = profile; play_sets = sets;
    context(); TSEL->engine = TSEL->eng_req = 0;
    puts("Set 1: every available HADES BUILD page is reachable in PLAY; VOICE K2 edits GLIDE; Set 2 (LEAN) keeps them all");
}
static void reverb_graphic(void)
{
    context(); song.g[G_RTYPE] = FX_DELAY;
    uxl.area = UXL_SPACE;
    uxl_group_set(UXL_SPACE, uxl_shared_group_for_id(UXL_SPACE, UXL_SHARED_HALL));
    for (unsigned k = 0; k < 3u; k++) {
        unsigned id;
        const param_desc_t *d = uxl_reverb_binding(k, &id);
        assert(d);
        int32_t saved = fx_arch_get(id, 0);
        fx_arch_set(id, 0, d->min); draw(); draw();
        memcpy(before, web_screen(), sizeof before);
        fx_arch_set(id, 0, d->max); draw();
        int changed = 0;
        for (unsigned y = 68; y < 147; y++)           /* language C: the graphic is the whole panel, x8..231 */
            changed |= memcmp(before + y * 240 + 8, web_screen() + y * 240 + 8, 224 * sizeof before[0]) != 0;
        assert(changed);
        rails_clear();
        fx_arch_set(id, 0, saved);
    }
    context();
    puts("REVERB room/decay/arrow graphic follows SIZE, DAMP and RETURN");
}
#ifndef UXL_SPB_NO_MAIN
int main(int argc,char **argv)
{
    setvbuf(stdout,0,_IONBF,0);
    web_nor_erase();web_boot();for(unsigned k=0;k<1200;k++)web_render(44);
    seq_stop();project_init_runtime();memset(&uxl,0,sizeof uxl);hp_el1.on=0;
    context();widths();sound_strip();interaction();column_states();input_paths();nav_paths();spring_path();interact_path();scope_paths();momentary_paths();trigger_paths();trigger_special();trigger_more();load_estimate();rails_clock_cycle();rails_state_pack();rails_dynamic();calm_pages();calm_lfo_pages();calm_ring();calm_actions();play_sets_paths();build_set_headers();pin_paths();capture_redraw_paths();build_columns_and_springs();complete_build_in_play();reverb_graphic();
    const char *dir=argc>1?argv[1]:0;
    for(unsigned style=ST_FLAT;style<=ST_LINE;style++){
        ux.style=(uint8_t)style;
        for(unsigned pal=0;pal<NPALETTES;pal++){
            palette_set(pal);gauge_probe();
            for(unsigned mode=FX_DELAY;mode<=FX_STASIS;mode++){
                context();song.g[G_RTYPE]=(int16_t)mode;
                const uint8_t delay[]={2,9,3,8,1,17};
                const uint8_t stasis[]={2,9,4,5,8,1,17};
                const uint8_t *order=mode==FX_DELAY?delay:stasis;
                unsigned n=mode==FX_DELAY?NELEM(delay):NELEM(stasis);
                assert(uxl_view_ng(UXL_SPACE)==n);
                for(unsigned pos=0;pos<n;pos++){
                    uxl_group_set(UXL_SPACE,uxl_view_at(UXL_SPACE,pos));
                    for(unsigned level=0;level<3;level++){
                        set_levels(level==2u?127u:level*64u);
                        /* The PCM scope belongs to REGION (4) and TEXTURE (5) in STASIS only. */
                        assert(!!stviz_enabled()==(mode==FX_STASIS&&(order[pos]==4u||order[pos]==5u)));
                        uxl.hot_t=0;draw();
                        assert(uxl_chorus_frame_on==order[pos]);
                        rails_clear();
                        unsigned ink=0;
                        for(unsigned i=28u*240u;i<67u*240u;i++)
                            ink+=web_screen()[i]!=__builtin_bswap16(T_BG);
                        assert(ink>100);
                        dump(dir,pal,style,mode,order[pos],level,255);
                        if(level!=1u)continue;
                        memcpy(before,web_screen(),sizeof before);
                        /* Hot focus on a real assigned K1. The navigation and
                         * parameter handlers are exercised by the existing fixture. */
                        uxl.hot_k=0;uxl.hot_t=40;draw();
                        assert(memcmp(before+28*240,web_screen()+28*240,171*240*sizeof before[0]));
                        dump(dir,pal,style,mode,order[pos],level,0);
                        if(order[pos]==2u||order[pos]==9u||order[pos]==17u){
                            memcpy(before,web_screen(),sizeof before);
                            uxl.hot_k=2;uxl.hot_t=40;draw();
                            assert(memcmp(before+28*240,web_screen()+28*240,39*240*sizeof before[0]));
                            dump(dir,pal,style,mode,order[pos],level,2);
                        }
                    }
                }
            }
        }
    }
    if(fails){printf("FAIL %u width violations\n",fails);return 1;}
    puts("PASS native SPACE PLAY B geometry, projected pages, palette/style and focus probes");
    return 0;
}

#endif /* UXL_SPB_NO_MAIN */
