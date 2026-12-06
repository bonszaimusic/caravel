/* SPDX-License-Identifier: GPL-3.0-only */
/* Real 240x240 Web firmware, LFO LIVE design variants (prototype generator, not a test): argv[1] = output directory.
 * Existing shared-body/BUILD and SHIMMER-on probes remain unchanged.
 * Optional argv[1]: directory (already exists) for unscaled PPM LCD frames. */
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
#include "../web/emu/felucca_web.c"
#include <assert.h>
#include <stdio.h>
static void ctx(void)
{
    ui.home=ui.menu=ui.confirm=ui.layer=0;ui.msg_t=ui.help_t=0;
    uxl.play=1;uxl.inter=uxl.hot_t=uxl.pv=uxl.cap_view=uxl.lvl=0;
    fm1_in.buttons=0;fm1_in.notes=0;pl_committed.profile=PL_FULL;song.sel=0;
}
static void dumpf(const char *dir,const char *n)
{
    char f[400];snprintf(f,sizeof f,"%s/%s.ppm",dir,n);
    FILE *o=fopen(f,"wb");assert(o);fputs("P6\n240 240\n255\n",o);
    const uint16_t *q=web_screen();
    for(int i=0;i<57600;i++){uint16_t c=__builtin_bswap16(q[i]);fputc(((c>>11)&31)*255/31,o);fputc(((c>>5)&63)*255/63,o);fputc((c&31)*255/31,o);}
    assert(!fclose(o));
}
/* a label-free waveform: dashed zero/limit lines, one-cycle bracket, the curve; x0..x0+w, y top..bot */
static void p_plot(const uxl_lfo_snap_t *v,int x0,int w,int top,int bot,int hot)
{
    uint32_t wave=uxl_lfo_wave_of(v),uni=uxl_lfo_uni(v);
    uint32_t span=wave==4u?1024u:(uint32_t)v->span[0]|(uint32_t)v->span[1]<<8;
    if(!span)span=256u;
    if(wave==4u)w=w/4*4;
    int32_t per=(int32_t)(((uint32_t)w*256u+span/2u)/span);
    uint32_t start=uxl_lfo_phase_unused(v)?0u:(uint32_t)(v->phase&127u)<<25;
    int32_t zero=uni?bot:(top+bot)/2,amp=uni?bot-top:(bot-top)/2,last=0;
    cv_rect(x0,zero,w+1,1,T_MID);
    for(int32_t x=x0;x<x0+w;x+=6){cv_rect(x,top,2,1,T_LINE);if(!uni)cv_rect(x,bot,2,1,T_LINE);}
    for(uint32_t c=0;;c++){int32_t x=(int32_t)(c*(uint32_t)w*256u/span);if(x>w)break;for(int32_t y=top;y<=bot;y+=5)cv_rect(x0+x,y,1,2,T_LINE);}
    for(int32_t i=0;i<=w;i++){
        uint64_t pos=(((uint64_t)(uint32_t)i*span)<<24)/(uint32_t)w;
        if(i==w)pos--;
        uint32_t c=(uint32_t)(pos>>32);
        int32_t y=zero-uxl_lfo_level(wave,uni,start+(uint32_t)pos,c)*amp/32768;
        if(i)cv_line_t(x0+i-1,last,x0+i,y,T_ACCENT,hot?4:3);
        last=y;
    }
    cv_rect(x0,top-4,(per<w?per:w)+1,hot?2:1,T_TEXT);                      /* one cycle: what RATE or SYNC sets */
    cv_rect(x0,top-6,1,5,T_TEXT);
    if(per<=w)cv_rect(x0+per,top-6,1,5,T_TEXT);
}
static unsigned bip(int v,int range){int x=(v+range)*127/(2*range);return (unsigned)clamp(x,0,127);}
/* variant A: wave on top, four columns below (as SPACE PLAY B) */
static unsigned g_show_value;                                           /* 1: the focused column shows its value while it is being turned */
static void var_a(const uxl_lfo_snap_t *v,unsigned hot,int sync)
{
    p_plot(v,10,220,38,92,hot==0u);
    unsigned val[4]={v->rate,bip(v->pit,100),bip(v->flt,100),(unsigned)clamp((int)v->amp*127/100,0,127)};
    static const char *const nm[4]={"RATE","PIT","FLT","AMP"};
    for(unsigned k=0;k<4u;k++)
        uxl_b_column(36+(int)k*56,118,38,k,val[k],k==0u||k==3u?-1:63,nm[k],k==0u&&sync?"1/8":0,0,hot,0,0,0,255,k==0u&&sync);
    if(g_show_value&&hot<4u&&!(hot==0u&&sync)){                             /* the value, only while turning (the focus timer), above the column */
        static const uint8_t id[4]={P_LRATE,P_LD_PIT,P_LD_FLT,P_LD_AMP};
        char text[24];const char *unit;
        param_format(&TP[id[hot]],TSEL->p[id[hot]],text,&unit);
        if(unit&&*unit)str_cpy(text+str_len(text),unit,sizeof text-str_len(text));
        int cx=36+(int)hot*56,w=text_w(&AF_M,text)+10;
        cv_rrect(cx-w/2,99,w,18,3,T_BG,T_BG);
        cv_frame(cx-w/2,99,w,18,T_TEXT);
        uxl_b_text(cx,99+CAP_IN(M,18),text,T_TEXT);
    }
}
/* one horizontal bar row: key pill, name, bar with centre line for bipolar values */
static void p_row(int y,unsigned k,unsigned val,int neutral,const char *name,int blocked,int hot)
{
    uint16_t c=blocked?T_MID:T_ACCENT;
    if(hot==(int)k)cv_frame(8,y-1,224,23,T_TEXT);
    char s[3]={'K',(char)('1'+k),0};
    cv_rrect(12,y+2,28,17,3,c,T_BG);
    cv_text_on(26-text_w(&AF_M,s)/2,y+2+CAP_IN(M,17),&AF_M,s,T_INK,c);
    cv_text(46,y+CAP_IN(M,19),&AF_M,name,uxl_b_label(c));
    int bx=96,bw=130,bh=11,by=y+5;
    cv_frame(bx,by,bw,bh,T_MID);
    int p=bx+1+(int)(val*(unsigned)(bw-3)/127u),z=neutral<0?bx+1:bx+1+(int)((unsigned)neutral*(unsigned)(bw-3)/127u);
    int a=p<z?p:z,b=p<z?z:p;
    if(b>a)cv_rect(a,by+1,b-a,bh-2,c);
    if(neutral>=0)cv_rect(z,by-2,1,bh+4,T_TEXT);
    cv_rect(p-1<bx+1?bx+1:p-1,by+1,2,bh-2,T_TEXT);                         /* bright end mark as the B gauges */
    if(blocked){cv_line(bx+4,by+1,bx+bw-5,by+bh-2,T_TEXT);cv_line(bx+bw-5,by+1,bx+4,by+bh-2,T_TEXT);}
}
static void var_b(const uxl_lfo_snap_t *v,unsigned hot,int sync)
{
    p_plot(v,10,220,38,88,hot==0u);
    unsigned val[4]={v->rate,bip(v->pit,100),bip(v->flt,100),(unsigned)clamp((int)v->amp*127/100,0,127)};
    static const char *const nm[4]={"RATE","PIT","FLT","AMP"};
    for(unsigned k=0;k<4u;k++)p_row(100+(int)k*24,k,val[k],k==0u||k==3u?-1:63,nm[k],k==0u&&sync,(int)hot);
    if(sync)cv_text(46+text_w(&AF_M,"RATE")+8,100+CAP_IN(M,19),&AF_M,"1/8",T_TEXT);
}

/* ---------- ENV draft: envelope on top, four columns (ATK DEC SUS REL), values only while turning, note values with SYNC ---------- */
static int env_y(int top,int bot,uint32_t level_q15){return bot-(int)((level_q15*(uint32_t)(bot-top)+16384u)>>15);}
static void p_env_plot(const uxl_env_snap_t *s,int top,int bot,unsigned hot)
{
    uxl_env_view_t v;memset(&v,0,sizeof v);v.sync=s->sync;memcpy(&v.quarter,s->quarter,4);
    for(unsigned k=0;k<4u;k++)v.slot[k].value=s->value[k];
    uxl_env_coeff(&v);
    uint32_t sus=v.sustain>>9;
    int wa=uxl_env_width(uxl_env_attack_samples(v.attack)),wd=uxl_env_width(uxl_env_fall_samples(v.decay)),wr=uxl_env_width(uxl_env_fall_samples(v.release));
    int x0=14,xa=x0+wa,xd=xa+wd,xh=xd+UXL_ENV_HOLD,xr=xh+wr;
    uint32_t held=sus+(uint32_t)(((uint64_t)(32768u-sus)*uxl_env_left(v.decay,uxl_env_fall_samples(v.decay)/CTL))>>15);
    cv_rect(x0-3,bot+1,226-x0,1,T_MID);                                                  /* baseline */
    for(int y=top;y<=bot;y+=5){cv_rect(xa,y,1,2,T_LINE);cv_rect(xd,y,1,2,T_LINE);cv_rect(xh,y,1,3,T_TEXT);}
    cv_line_t(x0,bot,xa,env_y(top,bot,32768u),T_ACCENT,hot==0u?4:3);
    {int last=env_y(top,bot,32768u);                                                     /* decay */
     for(int i=1;i<=wd;i++){uint32_t lv=sus+(uint32_t)(((uint64_t)(32768u-sus)*uxl_env_left(v.decay,(uint32_t)i*uxl_env_fall_samples(v.decay)/(uint32_t)wd))>>15);int y=env_y(top,bot,lv);cv_line_t(xa+i-1,last,xa+i,y,T_ACCENT,hot==1u?4:3);last=y;}}
    cv_line_t(xd,env_y(top,bot,held),xh,env_y(top,bot,held),T_ACCENT,hot==2u?4:3);
    {int last=env_y(top,bot,held);                                                       /* release */
     for(int i=1;i<=wr;i++){uint32_t lv=(uint32_t)(((uint64_t)held*uxl_env_left(v.release,(uint32_t)i*uxl_env_fall_samples(v.release)/(uint32_t)wr))>>15);int y=env_y(top,bot,lv);cv_line_t(xh+i-1,last,xh+i,y,T_ACCENT,hot==3u?4:3);last=y;}}
    cv_rect(x0,top-5,xh-x0,2,T_TEXT);cv_rect(x0,top-7,2,6,T_TEXT);cv_rect(xh-1,top-7,2,6,T_TEXT);   /* the key held from NOTE ON to NOTE OFF */
    (void)xr;
}
static void var_env(const uxl_env_snap_t *s,unsigned hot,int show)
{
    p_env_plot(s,40,92,hot);
    static const char *const nm[4]={"ATK","DEC","SUS","REL"};
    static const char *const note[4]={"1/16","1/8","","1/4"};
    for(unsigned k=0;k<4u;k++){
        int cx=36+(int)k*56;
        uxl_b_column(cx,118,38,k,s->value[k],-1,nm[k],s->sync&&k!=2u?note[k]:0,0,hot,0,0,0,255,0);
    }
    if(show&&hot<4u&&!(s->sync&&hot!=2u)){
        static const uint8_t id[4]={P_ATK,P_DEC,P_SUS,P_REL};
        char text[24];const char *unit;
        param_format(&TP[id[hot]],TSEL->p[id[hot]],text,&unit);
        if(unit&&*unit){str_cpy(text+str_len(text)," ",sizeof text-str_len(text));str_cpy(text+str_len(text),unit,sizeof text-str_len(text));}
        int cx=36+(int)hot*56,w=text_w(&AF_M,text)+10;
        cv_rrect(cx-w/2,99,w,18,3,T_BG,T_BG);cv_frame(cx-w/2,99,w,18,T_TEXT);uxl_b_text(cx,99+CAP_IN(M,18),text,T_TEXT);
    }
}
/* ---------- MOD draft: four slot boxes, SOURCE -> DEST chips, one wide AMOUNT bar; no captions unless something is wrong ---------- */
static void p_key(int x,int y,unsigned k,uint16_t c)
{
    char s[3]={'K',(char)('1'+k),0};
    cv_rrect(x,y,28,17,3,c,T_BG);cv_text_on(x+14-text_w(&AF_M,s)/2,y+CAP_IN(M,17),&AF_M,s,T_INK,c);
}
static void var_mod(const uxl_mod_snap_t *v,unsigned hot,int show)
{
    uint16_t c=T_ACCENT;
    /* slots: K1 */
    p_key(10,34,0,c);
    for(unsigned k=0;k<4u;k++){
        int x=60+(int)k*42;char d[2]={(char)('1'+k),0};
        int on=(v->mask&(1u<<k))&&!(v->blocked&(1u<<k)),sel=k==v->slot;
        if(on)cv_rect(x,32,36,22,sel?T_ACCENT:T_RAISE);else cv_frame(x,32,36,22,T_MID);
        cv_text_on(x+18-text_w(&AF_M,d)/2,32+CAP_IN(M,22),&AF_M,d,on?(sel?T_INK:T_TEXT):T_MID,on?(sel?T_ACCENT:T_RAISE):T_BG);
        if(v->blocked&(1u<<k)){cv_line(x+2,33,x+33,52,T_TEXT);cv_line(x+33,33,x+2,52,T_TEXT);}
        if(sel)cv_frame(x-2,30,40,26,T_TEXT);
    }
    if(hot==0u)cv_frame(8,29,224,28,T_TEXT);
    /* route: K2 SOURCE chip -> K3 DEST chip */
    const char *src=v->src==MS_LFO?"LFO1":N_MSRC[v->src];
    p_key(10,76,1,c);p_key(122,76,2,c);
    cv_rrect(42,72,72,25,4,T_SURF,T_BG);uxl_b_text(78,72+CAP_IN(M,25),src,T_TEXT);
    cv_rrect(154,72,78,25,4,T_SURF,T_BG);uxl_b_text(193,72+CAP_IN(M,25),v->dst_name,T_TEXT);
    cv_line_t(116,84,120,84,T_MID,2);cv_line(118,80,121,84,T_MID);cv_line(118,88,121,84,T_MID);
    if(hot==1u)cv_frame(8,69,108,31,T_TEXT);if(hot==2u)cv_frame(120,69,112,31,T_TEXT);
    /* amount: K4, bipolar */
    p_key(10,122,3,c);
    int bx=48,bw=180,by=125,bh=12;
    cv_frame(bx,by,bw,bh,T_MID);
    int mid=bx+bw/2,p=mid+(int)v->amt*(bw/2-2)/64;
    int a=p<mid?p:mid,b=p<mid?mid:p;
    if(b>a)cv_rect(a,by+1,b-a,bh-2,c);
    cv_rect(mid,by-3,1,bh+6,T_TEXT);cv_rect(p-1,by+1,2,bh-2,T_TEXT);
    if(hot==3u)cv_frame(8,119,224,24,T_TEXT);
    /* the value, only while turning, above the bar */
    if(show&&hot==3u){
        char t[12];int n=v->amt;t[0]=0;
        char tmp[8];int len=0;if(n<0){t[0]='-';n=-n;}else t[0]='+';
        len=0;do{tmp[len++]=(char)('0'+n%10);n/=10;}while(n);
        int i=1;while(len)t[i++]=tmp[--len];t[i++]='%';t[i]=0;
        int w=text_w(&AF_M,t)+10;
        cv_rrect(mid-w/2,147,w,18,3,T_BG,T_BG);cv_frame(mid-w/2,147,w,18,T_TEXT);uxl_b_text(mid,147+CAP_IN(M,18),t,T_TEXT);
    }
}
typedef void (*env_fn)(const uxl_env_snap_t*,unsigned,int);
typedef void (*mod_fn)(const uxl_mod_snap_t*,unsigned,int);
static void render_env(const char *dir,const char *name,env_fn f,const uxl_env_snap_t *v,unsigned hot,int show)
{
    cv_begin(240,120,T_BG);cv_bg=T_BG;cv_oy=-28;uxl_y0=28;f(v,hot,show);uxl_b_rails_paint();cv_oy=0;cv_blit(0,28);
    cv_begin(240,52,T_BG);cv_bg=T_BG;cv_oy=-148;uxl_y0=148;f(v,hot,show);uxl_b_rails_paint();cv_oy=0;cv_blit(0,148);
    lcd_sync();dumpf(dir,name);
}
static void render_mod(const char *dir,const char *name,mod_fn f,const uxl_mod_snap_t *v,unsigned hot,int show)
{
    cv_begin(240,120,T_BG);cv_bg=T_BG;cv_oy=-28;uxl_y0=28;f(v,hot,show);uxl_b_rails_paint();cv_oy=0;cv_blit(0,28);
    cv_begin(240,52,T_BG);cv_bg=T_BG;cv_oy=-148;uxl_y0=148;f(v,hot,show);uxl_b_rails_paint();cv_oy=0;cv_blit(0,148);
    lcd_sync();dumpf(dir,name);
}
static void env_mod_drafts(const char *dir)
{
    /* ENV: real page and snapshot (SHAPE area, group 0) */
    ctx();uxl.area=UXL_SHAPE;uxl_group_set(UXL_SHAPE,uxl_view_at(UXL_SHAPE,0));
    TSEL->p[P_ATK]=30;TSEL->p[P_DEC]=70;TSEL->p[P_SUS]=70;TSEL->p[P_REL]=55;TSEL->p[P_ESYNC]=0;
    ui.force=1;uxl_draw_play();lcd_sync();ui.force=1;uxl_draw_play();lcd_sync();
    assert(uxl_chorus_frame_on==10u);
    uxl_env_snap_t e;memcpy(&e,&uxl_chorus_frame,sizeof e);dumpf(dir,"env_before");
    for(unsigned st=0;st<4;st++){
        uxl_env_snap_t t=e;if(st==1){t.sync=1;for(unsigned q=0;q<4;q++)t.quarter[q]=e.quarter[q];}
        ctx();ui.force=1;uxl_draw_play();lcd_sync();char n[48];snprintf(n,sizeof n,"env_A%u",st);
        render_env(dir,n,var_env,&t,st==2?1u:st==3?2u:255u,st>=2);
    }
    /* MOD: real page and snapshot (MOVE area, the MOD group) */
    ctx();uxl.area=UXL_MOVE;
    static const int16_t routes[4][3]={{MS_LFO,MD_PITCH,40},{MS_LFO2,MD_CUT,-30},{MS_ENV,MD_PD_FB,42},{MS_VEL,MD_AMP,0}};
    for(unsigned k=0;k<4;k++)memcpy(&TSEL->p[P_M1SRC+3u*k],routes[k],sizeof routes[k]);
    mod_ui_slot=0;
    for(unsigned pos=0;pos<uxl_view_ng(UXL_MOVE);pos++){uxl_group_set(UXL_MOVE,uxl_view_at(UXL_MOVE,pos));ui.force=1;uxl_draw_play();lcd_sync();if(uxl_chorus_frame_on==18u)break;}
    assert(uxl_chorus_frame_on==18u);
    ui.force=1;uxl_draw_play();lcd_sync();
    uxl_mod_snap_t m;memcpy(&m,&uxl_chorus_frame,sizeof m);dumpf(dir,"mod_before");
    for(unsigned st=0;st<3;st++){
        ui.force=1;uxl_draw_play();lcd_sync();char n[48];snprintf(n,sizeof n,"mod_A%u",st);
        render_mod(dir,n,var_mod,&m,st==1?3u:st==2?1u:255u,st==1);
    }
}

/* ---------- REGION / TEXTURE drafts: overpaint the side zones of the real page (scope stays); tall columns, values only while turning ---------- */
static void side_col(int ox,int x,unsigned k,unsigned val,const char *name,unsigned hot,int y,int h)
{
    uxl_b_column(x-ox,y,h,k,val,-1,name,0,1,hot,0,0,0,255,0);
}
static void side_chip(int ox,int x,unsigned k,const char *name,const char *choice,unsigned hot,int y)
{
    if(hot==k)cv_frame(x-ox-27,y-2,54,70,T_TEXT);
    cv_frame(x-ox-26,y,52,28,T_THEME);uxl_b_text(x-ox,y+CAP_IN(M,28),choice,T_TEXT);
    uxl_b_text(x-ox,y+29,name,uxl_b_label(T_THEME));uxl_b_key(x-ox,y+44,k,1);
}
static void turn_tip(int ox,int cx,int y,const char *t)
{
    int w=text_w(&AF_M,t)+10;
    cv_rrect(cx-ox-w/2,y,w,18,3,T_BG,T_BG);cv_frame(cx-ox-w/2,y,w,18,T_TEXT);uxl_b_text(cx-ox,y+CAP_IN(M,18),t,T_TEXT);
}
static void zone_begin(int x0,int w,int y0,int h){cv_begin(w,h,T_BG);cv_bg=T_BG;cv_oy=-y0;(void)x0;}
static void zone_end(int x0,int y0){cv_oy=0;cv_blit(x0,y0);}
static void side_zones(int page,const uxl_chorus_view_t *v,const uint8_t arc[4],const char *const fmt[4],unsigned hot,const char *tip)
{
    (void)v;
    /* left zone x0..71, right zone x169..239, y68..198 */
    int Y=70,H=84;
    zone_begin(0,72,68,130);
    if(page==4){side_col(0,34,0,arc[0],"POS",hot,Y,H);}
    else {side_col(0,15,1,arc[1],"STR",hot,Y,H);side_col(0,55,2,arc[2],"MOTN",hot,Y,H);}
    if(tip&&hot<2u&&page==4)turn_tip(0,34,Y+30,tip);
    if(tip&&page==5&&hot>=1u&&hot<=2u)turn_tip(0,hot==1u?15:55,Y+30,tip);
    zone_end(0,68);
    zone_begin(169,71,68,130);
    if(page==4){side_col(169,206,1,arc[1],"LEN",hot,Y,H);}
    else side_col(169,206,3,arc[3],"TONE",hot,Y,H);
    if(tip&&((page==4&&hot==1u)||(page==5&&hot==3u)))turn_tip(169,206,Y+30,tip);
    zone_end(169,68);
    /* bottom centre under the scope: the choice chip (RVRS / GRAIN) */
    zone_begin(72,96,168,32);
    if(page==4){
        if(hot==2u)cv_frame(0,168,96,31,T_TEXT);
        cv_frame(2,170,56,26,T_THEME);uxl_b_text(30,170+CAP_IN(M,26),fmt[2],T_TEXT);
        uxl_b_key(80,181,2,1);
    } else {
        if(hot==0u)cv_frame(0,168,96,31,T_TEXT);
        cv_frame(2,170,56,26,T_THEME);uxl_b_text(30,170+CAP_IN(M,26),fmt[0],T_TEXT);
        uxl_b_key(80,181,0,1);
    }
    zone_end(72,168);
}
static void region_texture_drafts(const char *dir)
{
    for(unsigned pg=4;pg<=5;pg++){
        ctx();uxl.area=UXL_SPACE;
        int found=0;
        for(unsigned pos=0;pos<uxl_view_ng(UXL_SPACE);pos++){uxl_group_set(UXL_SPACE,uxl_view_at(UXL_SPACE,pos));ui.force=1;uxl_draw_play();lcd_sync();if(uxl_chorus_frame_on==pg){found=1;break;}}
        if(!found){printf("page %u not reachable\n",pg);continue;}
        uint8_t arc[4];const char *fmt[4];char buf[4][24];
        if(pg==4){
            arc[0]=uxl_region_frame.raw[0];arc[1]=uxl_region_frame.raw[1];arc[2]=uxl_region_frame.raw[2]?127:0;
            fmt[0]=uxl_region_frame.effective[0];fmt[1]=uxl_region_frame.effective[1];
            {const char *u0;param_format(&ST_REGION_DESC[2],uxl_region_frame.raw[2],buf[2],&u0);}fmt[2]=buf[2];fmt[3]=0;
        } else {
            const param_desc_t *const desc[4]={&ST_GRAIN_DESC[0],&ST_STR_DESC,&ST_MOTION_DESC,&ST_TONE_DESC};
            for(unsigned k=0;k<4;k++){const param_desc_t *d=desc[k];uint8_t raw=uxl_texture_frame.raw[k];int32_t span=d->max-d->min,rank=enum_rank(d,raw);
                arc[k]=(uint8_t)(span>0?clamp((rank-d->min)*127/span,0,127):0);const char *u;param_format(d,raw,buf[k],&u);fmt[k]=buf[k];}
        }
        char n[48];
        ui.force=1;uxl_draw_play();lcd_sync();snprintf(n,sizeof n,"%s_before",pg==4?"region":"texture");dumpf(dir,n);
        for(unsigned st=0;st<3;st++){
            ui.force=1;uxl_draw_play();lcd_sync();
            unsigned hot=st==0?255u:st==1?(pg==4?0u:1u):(pg==4?2u:0u);
            side_zones(pg,0,arc,fmt,hot,st==1?"0.5s":0);
            snprintf(n,sizeof n,"%s_A%u",pg==4?"region":"texture",st);dumpf(dir,n);
        }
    }
}

/* ---------- REGION/TEXTURE v2: left->right = K1..K4 like the real keys ---------- */
static void tip_clamped(int ox,int w,int cx,int y,const char *t)
{
    int tw=text_w(&AF_M,t)+10,l=cx-tw/2;if(l<1)l=1;if(l+tw>w-1)l=w-1-tw;
    (void)ox;cv_rrect(l,y,tw,18,3,T_BG,T_BG);cv_frame(l,y,tw,18,T_TEXT);uxl_b_text(l+tw/2,y+CAP_IN(M,18),t,T_TEXT);
}
static void name_chip(int cx,int y,const char *name,const char *turn,uint16_t c)
{
    cv_rrect(cx-26,y,52,18,3,c,T_BG);
    if(turn){cv_rect(cx-24,y+2,48,14,T_BG);cv_text_on(cx-text_w(&AF_M,turn)/2,y+CAP_IN(M,18),&AF_M,turn,T_TEXT,T_BG);cv_frame(cx-26,y,52,18,T_TEXT);}
    else cv_text_on(cx-text_w(&AF_M,name)/2,y+CAP_IN(M,18),&AF_M,name,T_INK,c);
}
static void hbar(int cx,int y,unsigned k,unsigned val,const char *name,unsigned hot,const char *turn)
{
    uint16_t c=T_THEME;
    if(hot==k)cv_frame(cx-29,y-3,58,56,T_TEXT);
    name_chip(cx,y,name,hot==k?turn:0,c);
    cv_frame(cx-26,y+22,52,12,T_MID);cv_rect(cx-25,y+23,(int)(val*50u/127u),10,c);
    uxl_b_key(cx,y+37,k,1);
}
static void chip(int cx,int y,unsigned k,const char *name,const char *choice,unsigned hot,const char *turn)
{
    (void)turn;
    if(hot==k)cv_frame(cx-29,y-3,58,56,T_TEXT);
    name_chip(cx,y,name,0,T_THEME);
    cv_frame(cx-26,y+22,52,12,T_THEME);cv_rect(cx-25,y+23,50,10,T_BG);
    cv_text_on(cx-text_w(&AF_M,choice)/2,y+22+CAP_IN(M,12),&AF_M,choice,T_TEXT,T_BG);
    uxl_b_key(cx,y+37,k,1);
}
/* variant 1: tall columns in key order (left two = K1,K2; right two = K3,K4) ; variant 2: stacked bars, left K1/K2 top/bottom, right K3/K4 */
static void zones2(int page,int var,const uint8_t arc[4],const char *const fmt[4],unsigned hot,const char *tip)
{
    static const char *const nreg[4]={"POS","LEN","RVRS",0},*const ntex[4]={"GRN","STR","MOTN","TONE"};
    const char *const *nm=page==4?nreg:ntex;
    int Y=70,H=84;
    for(int side=0;side<2;side++){
        int x0=side?169:0,w=side?71:72;
        zone_begin(x0,w,68,130);
        for(int j=0;j<2;j++){
            unsigned k=(unsigned)(side*2+j);
            if(!nm[k])continue;
            int ischoice=page==4&&k==2u;
            if(var==1){
                int cx=(side?187:17)+j*36-x0;
                if(ischoice){int ccx=206-x0;chip(ccx,Y+40,k,nm[k],fmt[2],hot,0);}
                else {uxl_b_column(cx,Y,H,k,arc[k],-1,nm[k],0,1,hot,0,0,0,255,0);if(tip&&hot==k)tip_clamped(0,w,cx,Y+30,tip);}
            } else {
                int cx=(side?204:36)-x0,y=j?138:72;
                if(ischoice)chip(cx,y,k,nm[k],fmt[2],hot,0);else hbar(cx,y,k,arc[k],nm[k],hot,tip);
            }
        }
        zone_end(x0,68);
    }
    zone_begin(72,96,172,24);zone_end(72,172);   /* the old SET / ACT text goes away */
}
static void region_texture_v2(const char *dir)
{
    for(unsigned pg=4;pg<=5;pg++){
        ctx();uxl.area=UXL_SPACE;
        for(unsigned pos=0;pos<uxl_view_ng(UXL_SPACE);pos++){uxl_group_set(UXL_SPACE,uxl_view_at(UXL_SPACE,pos));ui.force=1;uxl_draw_play();lcd_sync();if(uxl_chorus_frame_on==pg)break;}
        uint8_t arc[4];const char *fmt[4];char buf[4][24];
        if(pg==4){
            arc[0]=uxl_region_frame.raw[0];arc[1]=uxl_region_frame.raw[1];arc[2]=uxl_region_frame.raw[2]?127:0;arc[3]=0;
            {const char *u0;param_format(&ST_REGION_DESC[2],uxl_region_frame.raw[2],buf[2],&u0);}fmt[2]=buf[2];fmt[0]=fmt[1]=fmt[3]=0;
        } else {
            const param_desc_t *const desc[4]={&ST_GRAIN_DESC[0],&ST_STR_DESC,&ST_MOTION_DESC,&ST_TONE_DESC};
            for(unsigned k=0;k<4;k++){const param_desc_t *d=desc[k];uint8_t raw=uxl_texture_frame.raw[k];int32_t span=d->max-d->min,rank=enum_rank(d,raw);
                arc[k]=(uint8_t)(span>0?clamp((rank-d->min)*127/span,0,127):0);fmt[k]=0;}
        }
        for(int var=1;var<=2;var++)for(int st=0;st<2;st++){
            ui.force=1;uxl_draw_play();lcd_sync();
            /* clear the real page's own side painter, scope stays */
            unsigned hot=st==0?255u:(pg==4?1u:3u);
            zones2(pg,var,arc,fmt,hot,st?(pg==4?"0.7s":"55%"):0);
            char n[48];snprintf(n,sizeof n,"%s_P%d_%d",pg==4?"region":"texture",var,st);dumpf(dir,n);
        }
    }
}

static void real_lfo_pages(const char *dir)
{
    for(unsigned area=0;area<2;area++){
        unsigned ar=area?UXL_SHAPE:UXL_MOVE;
        for(unsigned pos=0;pos<uxl_view_ng(ar);pos++){
            ctx();uxl.area=ar;TSEL->p[P_LSYNC]=0;
            uxl_group_set(ar,uxl_view_at(ar,pos));uxl.hot_t=0;ui.force=1;uxl_draw_play();lcd_sync();ui.force=1;uxl_draw_play();lcd_sync();
            unsigned f=uxl_chorus_frame_on;
            if(f<11||f>16)continue;
            char n[48];snprintf(n,sizeof n,"lfo_f%u_rest",f);dumpf(dir,n);
            uxl.hot_k=1;uxl.hot_t=40;ui.force=1;uxl_draw_play();lcd_sync();snprintf(n,sizeof n,"lfo_f%u_turn",f);dumpf(dir,n);
            if(f==11){TSEL->p[P_LSYNC]=6;uxl.hot_t=0;ui.force=1;uxl_draw_play();lcd_sync();snprintf(n,sizeof n,"lfo_f%u_sync",f);dumpf(dir,n);TSEL->p[P_LSYNC]=0;}
        }
    }
}

/* the real ring pages with a running 2 bar loop and with a full one: the loop strip with real capture data */
static void strip_real(const char *dir)
{
    static const struct{unsigned note,t,d;}N[6]={{52,0,900},{57,1200,700},{60,2600,900},{64,4200,1200},{59,5600,500},{67,7000,900}};
    for(int st=1;st<=2;st++){
        ctx();uxl.area=UXL_ARP;uxl_group_set(UXL_ARP,uxl_view_at(UXL_ARP,0));
        unsigned i=cap_selected();unsigned n=0;
        for(int k=0;k<6;k++){cap_loop[i][n++]=(cap_ev_t){N[k].t,(uint8_t)N[k].note,100};cap_loop[i][n++]=(cap_ev_t){N[k].t+N[k].d,(uint8_t)N[k].note,0};}
        cap_ln[i]=(uint8_t)n;cap_len[i]=2u<<16;cap_o[i]=perf_bars_q16-(3u<<14);cap_st[i]=(uint8_t)st;cap_publish();
        ui.force=1;uxl_draw_play();lcd_sync();ui.force=1;uxl_draw_play();lcd_sync();
        char nm[40];snprintf(nm,sizeof nm,"strip_real_%d",st);dumpf(dir,nm);
        cap_ln[i]=0;cap_st[i]=0;cap_publish();
    }
}
/* the real SOUND page 1 of every engine, and of the four PHYS models, at rest and with K2 turned */
static void engines_real(const char *dir)
{
    static const unsigned idx[]={0,9,9,9,9,14,15,16,17};
    static const char *nm[]={"analog","phys0","phys1","phys2","phys3","sem","hades","drone","ens"};
    for(int i=0;i<9;i++)for(int st=0;st<2;st++){
        ctx();uxl.area=UXL_SOUND;TSEL->engine=TSEL->eng_req=(uint8_t)idx[i];
        if(idx[i]==9){TSEL->p[P_E0]=i-1;TSEL->p[P_E1]=i==4?20:64;TSEL->p[P_E2]=70;TSEL->p[P_E3]=60;TSEL->p[P_E4]=i==4?70:50;}
        uxl_group_set(UXL_SOUND,uxl_view_at(UXL_SOUND,0));
        uxl.hot_k=1;uxl.hot_t=st?40:0;
        ui.force=1;uxl_draw_play();lcd_sync();ui.force=1;uxl_draw_play();lcd_sync();
        char n[48];snprintf(n,sizeof n,"engr_%s_%d",nm[i],st);dumpf(dir,n);
    }
}
/* the real action pages: MOVE verbs (rest, blink on/off, LFO held, a key down, K2 turned) and HARM (rest, SEL held, a key down) */
static void actions_real(const char *dir)
{
    static const char *nm[]={"random","journey","elastic","pair"};
    for(int ev=0;ev<4;ev++)for(int st=0;st<5;st++){
        ctx();uxl.area=UXL_MOVE;uxl_group_set(UXL_MOVE,uxl_view_at(UXL_MOVE,(unsigned)ev+1u));
        fm1_ms=st==1?450:0;
        if(st>=2)fm1_in.buttons=1u<<panel.btn[B_LFO];
        if(st==3)fm1_in.notes=1u<<action_keys[1];
        uxl.hot_k=1;uxl.hot_t=st==4?40:0;
        ui.force=1;uxl_draw_play();lcd_sync();ui.force=1;uxl_draw_play();lcd_sync();
        char n[48];snprintf(n,sizeof n,"act_%s_%d",nm[ev],st);dumpf(dir,n);
    }
    for(int st=0;st<4;st++){
        ctx();uxl.area=UXL_HARM;uxl_group_set(UXL_HARM,uxl_view_at(UXL_HARM,0));
        fm1_ms=st==1?450:0;
        harmony_on=1;
        if(st>=2)ui.ly=LAYER_SCL;
        if(st==3)fm1_in.notes=1u<<23;
        uxl.hot_k=1;uxl.hot_t=0;
        ui.force=1;uxl_draw_play();lcd_sync();ui.force=1;uxl_draw_play();lcd_sync();
        char n[48];snprintf(n,sizeof n,"act_harm_%d",st);dumpf(dir,n);
        ui.ly=0;harmony_on=0;
    }
    for(unsigned pos=0;pos<uxl_view_ng(UXL_SPACE)&&pos<8;pos++)for(int st=0;st<2;st++){
        ctx();uxl.area=UXL_SPACE;song.g[G_RTYPE]=3;uxl_group_set(UXL_SPACE,uxl_view_at(UXL_SPACE,pos));
        if(st){ui.ly=LAYER_FX;fm1_in.buttons=1u<<panel.btn[B_FX];}
        ui.force=1;uxl_draw_play();lcd_sync();ui.force=1;uxl_draw_play();lcd_sync();
        char n[48];snprintf(n,sizeof n,"act_space_%u_%d",pos,st);dumpf(dir,n);
        ui.ly=0;song.g[G_RTYPE]=0;
    }
}
/* SPACE + HOLD FX draft (package 5b): the real SENDS page with the keyboard row painted over it, two placements */
static void space_kb_draft(const char *dir)
{
    static const char *const v[6]={"FRZ","NEW","REL",0,0,0};
    static const char *const vk[6]={0,0,0,0,0,0};(void)vk;
    const char *vb[6]={"FRZ","NEW","REL",0,0,0};(void)v;
    static const uint8_t bl[5]={0,1,0,1,0};
    for(int var=0;var<2;var++)for(int held=0;held<2;held++){
        ctx();uxl.area=UXL_SPACE;song.g[G_RTYPE]=3;uxl_group_set(UXL_SPACE,uxl_view_at(UXL_SPACE,0));
        ui.force=1;uxl_draw_play();lcd_sync();ui.force=1;uxl_draw_play();lcd_sync();
        const uint16_t *q=web_screen();(void)q;
        int y=var?68:30;
        /* paint on a copy of the screen: two strips like the page does */
        cv_begin(240,120,T_BG);cv_bg=T_BG;cv_oy=-0;uxl_y0=0;
        /* re-use the page strips: draw page, then the row */
        uxl_paint_any();
        if(var==0){cv_rect(0,y-2,240,32,T_BG);uxl_pc_hold_kb(y,"FX",6,vb,bl,31,held,1,held?1:-1);}
        else{cv_rect(0,y-2,240,32,T_BG);uxl_pc_hold_kb(y,"FX",6,vb,bl,31,held,1,held?1:-1);}
        cv_blit(0,0);
        cv_begin(240,120,T_BG);cv_bg=T_BG;cv_oy=-120;uxl_y0=120;uxl_paint_any();
        cv_oy=0;cv_blit(0,120);
        lcd_sync();
        char n[48];snprintf(n,sizeof n,"spacekb_%c_%d",'a'+var,held);dumpf(dir,n);
        song.g[G_RTYPE]=0;
    }
}
static void ring_pages(const char *dir)
{
    static const unsigned areas[]={UXL_HARM,UXL_SHAPE,UXL_MOVE,UXL_SOUND,UXL_MIX,UXL_ARP};
    for(unsigned a=0;a<6;a++){
        for(unsigned pos=0;pos<uxl_view_ng(areas[a]);pos++){
            ctx();uxl.area=areas[a];uxl_group_set(areas[a],uxl_view_at(areas[a],pos));uxl.hot_t=0;ui.force=1;uxl_draw_play();lcd_sync();ui.force=1;uxl_draw_play();lcd_sync();
            if(uxl_chorus_frame_on)continue;
            char n[48];snprintf(n,sizeof n,"ring_%u_%u_rest",areas[a],pos);dumpf(dir,n);
            uxl.hot_k=1;uxl.hot_t=40;ui.force=1;uxl_draw_play();lcd_sync();snprintf(n,sizeof n,"ring_%u_%u_turn",areas[a],pos);dumpf(dir,n);
        }
    }
}

/* ---------- ring pages as columns (draft): the four targets of a PLAY group as K1..K4 columns / choice boxes ---------- */
static void ring_cols_draw(unsigned area,unsigned g,unsigned hot,int show)
{
    uxl_tg_t tg[4];uint32_t n=uxl_group(area,g,tg);
    for(unsigned k=0;k<4u&&k<n;k++){
        if(!tg[k].kind)continue;
        hp_ref_t r=uxl_ref(&tg[k]);const param_desc_t *d=hp_desc(r);if(!d)continue;
        int32_t v=hp_get(r);char b[24];const char *u;param_format(d,v,b,&u);
        if(u&&*u){str_cpy(b+str_len(b)," ",sizeof b-str_len(b));str_cpy(b+str_len(b),u,sizeof b-str_len(b));}
        const char *lab=tg[k].lab?tg[k].lab:d->label;
        int global=tg[k].kind==HP_GLOBAL;int cx=36+(int)k*56;
        if(d->fmt==F_ENUM){
            if(hot==k)cv_frame(cx-27,119,54,72,T_TEXT);
            cv_frame(cx-26,121,52,36,global?T_THEME:T_ACCENT);
            cv_text_on(cx-text_w(&AF_M,b)/2,121+CAP_IN(M,36),&AF_M,b,T_TEXT,T_BG);
            uxl_b_text(cx,158,lab,global?T_THEME:T_ACCENT);uxl_b_key(cx,173,k,global);
        } else {
            unsigned norm=(unsigned)clamp((v-d->min)*127/(d->max>d->min?d->max-d->min:1),0,127);
            int neutral=d->min<0?(int)((0-d->min)*127/(d->max-d->min)):-1;
            uxl_b_column(cx,121,36,k,norm,neutral,lab,0,global,hot,0,0,0,255,0);
            if(show&&hot==k)uxl_b_tip(cx,102,b);
        }
    }
}
static void ring_cols_draft(const char *dir)
{
    static const struct{unsigned area,pos;const char *n;}pg[]={{UXL_SOUND,0,"sound"},{UXL_MIX,0,"mix"},{UXL_ARP,0,"arp"},{UXL_MOVE,3,"elastic"}};
    for(unsigned i=0;i<4;i++){
        ctx();uxl.area=pg[i].area;unsigned g=uxl_view_at(pg[i].area,pg[i].pos);uxl_group_set(pg[i].area,g);
        ui.force=1;uxl_draw_play();lcd_sync();char n[48];snprintf(n,sizeof n,"rc_%s_before",pg[i].n);dumpf(dir,n);
        for(int st=0;st<2;st++){
            ui.force=1;uxl_draw_play();lcd_sync();
            cv_begin(240,120,T_BG);cv_bg=T_BG;cv_oy=-28;uxl_y0=28;ring_cols_draw(pg[i].area,g,st?1u:255u,st);cv_oy=0;cv_blit(0,28);
            cv_begin(240,52,T_BG);cv_bg=T_BG;cv_oy=-148;uxl_y0=148;ring_cols_draw(pg[i].area,g,st?1u:255u,st);cv_oy=0;cv_blit(0,148);
            lcd_sync();snprintf(n,sizeof n,"rc_%s_%d",pg[i].n,st);dumpf(dir,n);
        }
    }
}

/* ---------- CAPTURE display concepts for ring pages in column style (draft, synthetic loop data) ---------- */
static const int DR_N[6]={10,60,130,200,250,310};   /* loop note angles */
static void dr_chip(int x,int y,int w,const char *t,uint16_t fg,uint16_t fill,int framed)
{
    if(fill!=T_BG)cv_rrect(x,y,w,14,3,fill,T_BG);
    if(framed)cv_frame(x,y,w,14,fg);
    cv_text_on(x+(w-text_w(&AF_S,t))/2,y+CAP_IN(S,14),&AF_S,t,fg==fill?T_INK:fg,fill);
}
static void dr_ring(int cx,int cy,int r0,int r1,int ptr,int full,const char *lab)
{
    uxl_ring(cx,cy,r0,r1,0,359,0,359,T_LINE,T_LINE);
    int rm=(r0+r1)/2;
    for(int i=0;i<6;i++){int x=cx+(rm*uxl_sin(DR_N[i])+128)/256,y=cy-(rm*uxl_sin(DR_N[i]+90)+128)/256;cv_rect(x-1,y-1,3,3,full?T_MID:T_ACCENT);}
    {int x=cx+(rm*uxl_sin(ptr)+128)/256,y=cy-(rm*uxl_sin(ptr+90)+128)/256;cv_rect(x-2,y-2,5,5,full?T_MID:T_TEXT);}
    if(lab)uxl_text_c(cx,cy-5,&AF_S,lab,full?T_TEXT:T_MID);
}
static void dr_head(const char *name,int x,int y,int right)
{
    cv_text(x,y,&AF_M,name,T_TEXT);
    for(int i=0;i<3;i++)cv_rect(right-26+i*10,y+5,5,5,i==0?T_ACCENT:T_LINE);
}
static void dr_body(unsigned area,unsigned g,unsigned hot,int show,int concept,int full)
{
    const char *nm=area==UXL_SOUND?"SOUND":"ARP";
        switch(concept){
    case 1: dr_head(nm,12,30,228);dr_ring(120,72,22,28,100,full,"2 BARS");
            if(full)dr_chip(100,100,40,"FULL",T_TEXT,T_BG,1);break;
    case 2: dr_head(nm,12,30,228);dr_ring(120,62,13,18,100,full,0);
            for(int k=0;k<4;k++){int cx=36+k*56;cv_rect(cx,84,1,36,T_LINE);}
            cv_rect(36,84,168-36+1,1,T_LINE);cv_rect(120,81,1,4,T_LINE);
            uxl_text_c(120,86,&AF_S,full?"FULL":"2B",T_MID);break;
    case 3: dr_head(nm,12,30,228);
            dr_chip(12,52,44,full?"FULL":"2 BARS",full?T_TEXT:T_ACCENT,full?T_BG:T_ACCENT,full);
            cv_rect(62,48,166,22,T_SURF);
            for(int b=0;b<=2;b++)cv_rect(62+b*83,48,1,22,T_LINE);
            for(int i=0;i<6;i++){int x=62+DR_N[i]*166/360,y=66-(i*7)%16;cv_rect(x,y,10,3,full?T_MID:T_ACCENT);}
            cv_rect(62+100*166/360,46,2,26,full?T_MID:T_TEXT);break;
    case 4: dr_ring(30,48,11,16,100,full,0);
            cv_text(54,34,&AF_M,nm,T_TEXT);for(int i=0;i<3;i++)cv_rect(58+i*10,56,5,5,i==0?T_ACCENT:T_LINE);
            dr_chip(176,34,52,full?"FULL":"2B LOOP",full?T_TEXT:T_ACCENT,full?T_BG:T_ACCENT,full);break;
    default:dr_head(nm,12,30,228);
            dr_chip(84,50,72,full?"FULL":"2B LOOP",full?T_TEXT:T_ACCENT,full?T_BG:T_ACCENT,full);
            if(!full)cv_rect(90,54,6,6,T_TEXT);
    }
    ring_cols_draw(area,g,hot,show);
}
static void cap_concepts(const char *dir)
{
    static const struct{unsigned area,pos;const char *n;}pg[]={{UXL_SOUND,0,"sound"},{UXL_ARP,0,"arp"}};
    for(int c=1;c<=5;c++)for(int i=0;i<2;i++)for(int st=0;st<3;st++){
        ctx();uxl.area=pg[i].area;unsigned g=uxl_view_at(pg[i].area,pg[i].pos);uxl_group_set(pg[i].area,g);
        ui.force=1;uxl_draw_play();lcd_sync();
        unsigned hot=st==1?1u:255u;int full=st==2;
        cv_begin(240,120,T_BG);cv_bg=T_BG;cv_oy=-28;uxl_y0=28;dr_body(pg[i].area,g,hot,st==1,c,full);cv_oy=0;cv_blit(0,28);
        cv_begin(240,52,T_BG);cv_bg=T_BG;cv_oy=-148;uxl_y0=148;dr_body(pg[i].area,g,hot,st==1,c,full);cv_oy=0;cv_blit(0,148);
        lcd_sync();char n[48];snprintf(n,sizeof n,"cap%d_%s_%d",c,pg[i].n,st);dumpf(dir,n);
    }
}

/* ---------- per-control glyph columns (draft): each control draws what it does ---------- */
static int glyph_col(int cx,unsigned k,const char *lab,const char *txt,unsigned norm,int isenum,int global,unsigned hot)
{
    uint16_t c=global?T_THEME:T_ACCENT,hc=hot==k?T_TEXT:c;
    int x0=cx-25,px=x0+5,pw=40,ty=127,by=isenum?141:151,n=(int)norm,i;
    #define LN(a,b,cc,d,e) cv_line_t(a,b,cc,d,hc,e)
    int known=0;
    if(!strcmp(lab,"CUT")){known=1;int kn=px+6+n*24/127;LN(px,ty,kn,ty,2);LN(kn,ty,kn+9,by,2);}
    else if(!strcmp(lab,"RES")){known=1;int kn=px+22,bump=2+n*14/127,bs=ty+12;LN(px,bs,kn-7,bs,2);LN(kn-7,bs,kn-2,bs-bump,2);LN(kn-2,bs-bump,kn+3,bs+1,2);LN(kn+3,bs+1,kn+12,by,2);LN(kn+12,by,px+pw,by,2);}
    else if(!strcmp(lab,"ATK")){known=1;int d=4+n*30/127;LN(px,by,px+d,ty,2);LN(px+d,ty,px+pw,ty,2);}
    else if(!strcmp(lab,"REL")||!strcmp(lab,"DEC")){known=1;int d=4+n*30/127;LN(px,ty,px+4,ty,2);LN(px+4,ty,px+4+d/3,ty+(by-ty)*3/5,2);LN(px+4+d/3,ty+(by-ty)*3/5,px+4+d,by,2);LN(px+4+d,by,px+pw,by,2);}
    else if(!strcmp(lab,"MODE")){known=1;int off=txt[0]=='O'&&txt[1]=='F';
        if(off){for(i=0;i<4;i++)cv_rect(px+i*11,ty+8,7,2,T_MID);}
        else{for(i=0;i<5;i++){int yy=(txt[0]=='D')?ty+i*3:(txt[0]=='U'&&txt[1]=='P'&&!txt[2])?ty+12-i*3:ty+((i&1)?10:0);cv_rect(px+i*9,yy,6,3,hc);}}}
    else if(!strcmp(lab,"RATE")){known=1;int sp=4+(127-n)*9/127;for(int x=px;x<px+pw;x+=sp)cv_rect(x,ty+2,2,12,hc);}
    else if(!strcmp(lab,"OCT")){known=1;int m=1+n*3/127;for(i=0;i<4;i++){int h=4+i*4;cv_rect(px+i*11,by-h+(isenum?0:0),8,h,i<=m?hc:T_LINE);}}
    else if(!strcmp(lab,"GATE")){known=1;int per=20,on=3+n*(per-5)/127;for(int x=px;x<px+pw;x+=per){int w=x+on>px+pw?px+pw-x:on;cv_rect(x,ty+2,w,2,hc);cv_rect(x,ty+2,2,12,hc);cv_rect(x+w-2,ty+2,2,12,hc);cv_rect(x+w,ty+13,per-w>px+pw-x-w?px+pw-x-w:per-w,2,hc);}}
    if(!known)return 0;
    cv_frame(x0,121,50,36,hot==k?T_TEXT:c);
    if(isenum)cv_text_on(cx-text_w(&AF_S,txt)/2,145,&AF_S,txt,T_TEXT,T_BG);
    return 1;
}
static void glyph_cols_draw(unsigned area,unsigned g,unsigned hot,int show)
{
    uxl_tg_t tg[4];uint32_t n=uxl_group(area,g,tg);
    for(unsigned k=0;k<4u&&k<n;k++){
        if(!tg[k].kind)continue;
        hp_ref_t r=uxl_ref(&tg[k]);const param_desc_t *d=hp_desc(r);if(!d)continue;
        int32_t v=hp_get(r);char b[24];const char *u;param_format(d,v,b,&u);
        if(u&&*u){str_cpy(b+str_len(b)," ",sizeof b-str_len(b));str_cpy(b+str_len(b),u,sizeof b-str_len(b));}
        const char *lab=tg[k].lab?tg[k].lab:d->label;
        int global=tg[k].kind==HP_GLOBAL;int cx=36+(int)k*56;
        unsigned norm=(unsigned)clamp((v-d->min)*127/(d->max>d->min?d->max-d->min:1),0,127);
        if(hot==k)cv_frame(cx-27,119,54,72,T_TEXT);
        if(glyph_col(cx,k,lab,b,norm,d->fmt==F_ENUM,global,hot)){
            uxl_b_text(cx,158,lab,global?T_THEME:T_ACCENT);uxl_b_key(cx,173,k,global);
            if(show&&hot==k&&d->fmt!=F_ENUM)uxl_b_tip(cx,102,b);
        } else if(d->fmt==F_ENUM){
            cv_frame(cx-26,121,52,36,global?T_THEME:T_ACCENT);cv_text_on(cx-text_w(&AF_M,b)/2,121+CAP_IN(M,36),&AF_M,b,T_TEXT,T_BG);
            uxl_b_text(cx,158,lab,global?T_THEME:T_ACCENT);uxl_b_key(cx,173,k,global);
        } else {
            int neutral=d->min<0?(int)((0-d->min)*127/(d->max-d->min)):-1;
            uxl_b_column(cx,121,36,k,norm,neutral,lab,0,global,hot,0,0,0,255,0);
            if(show&&hot==k)uxl_b_tip(cx,102,b);
        }
    }
}
static void glyph_body(unsigned area,unsigned g,unsigned hot,int show,int full)
{
    const char *nm=area==UXL_SOUND?"SOUND":"ARP";
    dr_head(nm,12,30,228);
    dr_chip(12,52,44,full?"FULL":"2 BARS",full?T_TEXT:T_ACCENT,full?T_BG:T_ACCENT,full);
    cv_rect(62,48,166,22,T_SURF);
    for(int b=0;b<=2;b++)cv_rect(62+b*83,48,1,22,T_LINE);
    for(int i=0;i<6;i++){int x=62+DR_N[i]*166/360,y=66-(i*7)%16;cv_rect(x,y,10,3,full?T_MID:T_ACCENT);}
    cv_rect(62+100*166/360,46,2,26,full?T_MID:T_TEXT);
    glyph_cols_draw(area,g,hot,show);
}
static void glyph_drafts(const char *dir)
{
    static const struct{unsigned area,pos;const char *n;}pg[]={{UXL_SOUND,0,"sound"},{UXL_ARP,0,"arp"}};
    for(int i=0;i<2;i++)for(int st=0;st<3;st++){
        ctx();uxl.area=pg[i].area;unsigned g=uxl_view_at(pg[i].area,pg[i].pos);uxl_group_set(pg[i].area,g);
        ui.force=1;uxl_draw_play();lcd_sync();
        unsigned hot=st==1?0u:st==2?3u:255u;
        cv_begin(240,120,T_BG);cv_bg=T_BG;cv_oy=-28;uxl_y0=28;glyph_body(pg[i].area,g,hot,st>0,0);cv_oy=0;cv_blit(0,28);
        cv_begin(240,52,T_BG);cv_bg=T_BG;cv_oy=-148;uxl_y0=148;glyph_body(pg[i].area,g,hot,st>0,0);cv_oy=0;cv_blit(0,148);
        lcd_sync();char n[48];snprintf(n,sizeof n,"glyph_%s_%d",pg[i].n,st);dumpf(dir,n);
    }
}

/* ---------- big live graphics (draft): one graphic per pair/page, moved by the knobs ---------- */
static void big_get(unsigned area,unsigned g,unsigned *nv,char txt[4][24])
{
    uxl_tg_t tg[4];uint32_t n=uxl_group(area,g,tg);
    for(unsigned k=0;k<4;k++){nv[k]=64;txt[k][0]=0;}
    for(unsigned k=0;k<4u&&k<n;k++){
        if(!tg[k].kind)continue;
        hp_ref_t r=uxl_ref(&tg[k]);const param_desc_t *d=hp_desc(r);if(!d)continue;
        int32_t v=hp_get(r);const char *u;param_format(d,v,txt[k],&u);
        nv[k]=(unsigned)clamp((v-d->min)*127/(d->max>d->min?d->max-d->min:1),0,127);
    }
}
static void big_sound(unsigned hot)
{
    unsigned nv[4];char t[4][24];big_get(UXL_SOUND,uxl_view_at(UXL_SOUND,0),nv,t);
    uint16_t cf=(hot==0||hot==1)?T_TEXT:T_ACCENT,ce=(hot==2||hot==3)?T_TEXT:T_ACCENT;
    int lx=14,ly=78,w=100,h=38,i;
    cv_frame(8,74,108,46,T_LINE);cv_frame(124,74,108,46,T_LINE);
    /* filter: knee by CUT, bump by RES */
    {int kn=lx+14+(int)nv[0]*(w-40)/127,bump=2+(int)nv[1]*18/127,top=ly+14,bot=ly+h-2;
     cv_line_t(lx,top,kn-8,top,cf,2);cv_line_t(kn-8,top,kn-3,top-bump,cf,2);cv_line_t(kn-3,top-bump,kn+3,top+1,cf,2);cv_line_t(kn+3,top+1,kn+16,bot,cf,2);cv_line_t(kn+16,bot,lx+w,bot,cf,2);}
    /* envelope: attack and release lengths */
    {int ex=130,a=6+(int)nv[2]*40/127,r=6+(int)nv[3]*40/127,top=ly+2,bot=ly+h-2,hold=24;
     cv_line_t(ex,bot,ex+a,top,ce,2);cv_line_t(ex+a,top,ex+a+hold,top,ce,2);
     cv_line_t(ex+a+hold,top,ex+a+hold+r/3,top+(bot-top)*3/5,ce,2);cv_line_t(ex+a+hold+r/3,top+(bot-top)*3/5,ex+a+hold+r,bot,ce,2);
     for(i=ex+a+hold;i<=ex+a+hold;i++)cv_rect(i,bot-0,1,1,ce);}
}
static void big_arp(unsigned hot)
{
    unsigned nv[4];char t[4][24];big_get(UXL_ARP,uxl_view_at(UXL_ARP,0),nv,t);
    int off=t[0][0]=='O'&&t[0][1]=='F';
    uint16_t c=hot<4?T_TEXT:T_ACCENT;
    int x0=14,x1=226,top=78,bot=114;
    cv_frame(8,74,224,46,T_LINE);
    if(off){for(int x=x0;x<x1;x+=14)cv_rect(x,96,8,2,T_MID);return;}
    int steps=4+(int)nv[1]*12/127;if(steps<4)steps=4;
    int range=6+(int)nv[2]*(bot-top-10)/127,sw=(x1-x0)/steps;
    int on=1+(sw-2)*(int)nv[3]/127;
    for(int i=0;i<steps;i++){
        int f=steps>1?i*range/(steps-1):0,yy;
        if(t[0][0]=='D')yy=top+f;else if(t[0][0]=='U'&&t[0][1]=='P'&&!t[0][2])yy=bot-4-f;else yy=((i&1)?bot-4-f/2:bot-4-f);
        if(yy<top)yy=top;
        cv_rect(x0+i*sw,yy,on,4,c);
    }
}
static void big_body(unsigned area,unsigned g,unsigned hot,int show,int full)
{
    const char *nm=area==UXL_SOUND?"SOUND":"ARP";
    dr_head(nm,12,30,228);
    dr_chip(12,52,44,full?"FULL":"2 BARS",full?T_TEXT:T_ACCENT,full?T_BG:T_ACCENT,full);
    cv_rect(62,48,166,18,T_SURF);
    for(int b=0;b<=2;b++)cv_rect(62+b*83,48,1,18,T_LINE);
    for(int i=0;i<6;i++){int x=62+DR_N[i]*166/360,y=62-(i*7)%14;cv_rect(x,y,10,3,T_ACCENT);}
    cv_rect(62+100*166/360,46,2,22,T_TEXT);
    if(area==UXL_SOUND)big_sound(hot);else big_arp(hot);
    ring_cols_draw(area,g,hot,0);
    if(show&&hot<4u){unsigned nv[4];char t[4][24];big_get(area,g,nv,t);uxl_b_tip(36+(int)hot*56,102,t[hot]);}
}
static void big_drafts(const char *dir)
{
    static const struct{unsigned area;const char *n;}pg[]={{UXL_SOUND,"sound"},{UXL_ARP,"arp"}};
    for(int i=0;i<2;i++)for(int st=0;st<3;st++){
        ctx();uxl.area=pg[i].area;unsigned g=uxl_view_at(pg[i].area,0);uxl_group_set(pg[i].area,g);
        ui.force=1;uxl_draw_play();lcd_sync();
        unsigned hot=st==1?1u:st==2?3u:255u;
        if(i==1&&st==2)hot=2;
        cv_begin(240,120,T_BG);cv_bg=T_BG;cv_oy=-28;uxl_y0=28;big_body(pg[i].area,g,hot,st>0,0);cv_oy=0;cv_blit(0,28);
        cv_begin(240,52,T_BG);cv_bg=T_BG;cv_oy=-148;uxl_y0=148;big_body(pg[i].area,g,hot,st>0,0);cv_oy=0;cv_blit(0,148);
        lcd_sync();char n[48];snprintf(n,sizeof n,"big_%s_%d",pg[i].n,st);dumpf(dir,n);
    }
}

static void dump_sound_labels(void)
{
    for(unsigned e=0;e<NENGINES;e++){
        ctx();uxl.area=UXL_SOUND;TSEL->eng_req=e;
        printf("ENG %u %s:",e,ENGINES[e]->name);
        for(unsigned g=0;g<uxl_view_ng(UXL_SOUND);g++){
            uxl_tg_t tg[4];uint32_t n=uxl_group(UXL_SOUND,uxl_view_at(UXL_SOUND,g),tg);
            printf(" | g%u:",g);
            for(unsigned k=0;k<n;k++){hp_ref_t r=uxl_ref(&tg[k]);const param_desc_t *d=hp_desc(r);printf(" %s",d?(tg[k].lab?tg[k].lab:d->label):"-");}
        }
        printf("\n");
    }
}

/* ---------- SOUND page 1 per engine (draft): big graphics, no gauges, value replaces the name while turning ---------- */
static int g_phys_model;
#define SP0 76
#define SP1 138
static void eng_get(unsigned *nv,char t[4][24],char l[4][16])
{
    uxl_tg_t tg[4];uint32_t n=uxl_group(UXL_SOUND,uxl_view_at(UXL_SOUND,0),tg);
    for(unsigned k=0;k<4;k++){nv[k]=64;t[k][0]=0;l[k][0]=0;}
    for(unsigned k=0;k<4u&&k<n;k++){
        hp_ref_t r=uxl_ref(&tg[k]);const param_desc_t *d=hp_desc(r);if(!d)continue;
        int32_t v=hp_get(r);const char *u;param_format(d,v,t[k],&u);
        if(u&&*u){str_cpy(t[k]+str_len(t[k])," ",24-str_len(t[k]));str_cpy(t[k]+str_len(t[k]),u,24-str_len(t[k]));}
        str_cpy(l[k],tg[k].lab?tg[k].lab:d->label,16);
        nv[k]=(unsigned)clamp((v-d->min)*127/(d->max>d->min?d->max-d->min:1),0,127);
    }
}
static uint16_t hc2(unsigned hot,unsigned a,unsigned b){return (hot==a||hot==b)?T_TEXT:T_ACCENT;}
static void g_filter(int x,int w,int type,unsigned cut,unsigned res,uint16_t c)
{   /* LP(0) BP(1) HP(2): knee by CUT, buckel by RES */
    int top=SP0+16,bot=SP1-6,kn=x+14+(int)cut*(w-44)/127,bump=3+(int)res*24/127,mid=(top+bot)/2;
    if(type==0){cv_line_t(x,top,kn-9,top,c,2);cv_line_t(kn-9,top,kn-3,top-bump,c,2);cv_line_t(kn-3,top-bump,kn+3,top+1,c,2);cv_line_t(kn+3,top+1,kn+18,bot,c,2);cv_line_t(kn+18,bot,x+w,bot,c,2);}
    else if(type==2){cv_line_t(x,bot,kn-18,bot,c,2);cv_line_t(kn-18,bot,kn-3,top+1,c,2);cv_line_t(kn-3,top+1,kn+3,top-bump,c,2);cv_line_t(kn+3,top-bump,kn+9,top,c,2);cv_line_t(kn+9,top,x+w,top,c,2);}
    else{cv_line_t(x,bot,kn-20,bot,c,2);cv_line_t(kn-20,bot,kn-4,mid-bump/2,c,2);cv_line_t(kn-4,mid-bump/2,kn+4,mid-bump/2,c,2);cv_line_t(kn+4,mid-bump/2,kn+20,bot,c,2);cv_line_t(kn+20,bot,x+w,bot,c,2);}
}
static void g_env(int x,unsigned a,unsigned r,uint16_t c)
{
    int top=SP0+8,bot=SP1-6,aa=8+(int)a*40/127,rr=8+(int)r*40/127,hold=24;
    cv_line_t(x,bot,x+aa,top,c,2);cv_line_t(x+aa,top,x+aa+hold,top,c,2);
    cv_line_t(x+aa+hold,top,x+aa+hold+rr/3,top+(bot-top)*3/5,c,2);cv_line_t(x+aa+hold+rr/3,top+(bot-top)*3/5,x+aa+hold+rr,bot,c,2);
}
static void g_sine(int x0,int x1,int cy,int amp,int cycles,int ph,uint16_t c)
{
    int px=x0,py=cy;
    for(int x=x0;x<=x1;x+=2){int a=ph+(x-x0)*360*cycles/(x1-x0);int y=cy-amp*uxl_sin(a)/256;if(x>x0)cv_line_t(px,py,x,y,c,2);px=x;py=y;}
}
static void eng_draw(int e,unsigned hot,int show)
{
    unsigned nv[4];char t[4][24],l[4][16];eng_get(nv,t,l);
    int cy=(SP0+SP1)/2;
    if(e<=5){cv_frame(8,SP0-4,106,SP1-SP0+8,T_LINE);cv_frame(124,SP0-4,108,SP1-SP0+8,T_LINE);}else cv_frame(8,SP0-4,224,SP1-SP0+8,T_LINE);
    switch(e){
    case 0:case 1:  /* ANALOG (e=0) */
        g_filter(14,94,0,nv[0],nv[1],hc2(hot,0,1));g_env(132,nv[2],nv[3],hc2(hot,2,3));break;
    case 2:{        /* SEM: STATE chooses LP BP HP, VINT = pitch wobble */
        int ty=(int)nv[2]*3/128;if(ty>2)ty=2;
        g_filter(14,94,ty,nv[0],nv[1],hc2(hot,0,1));
        cv_text(128,SP0,&AF_S,ty==0?"LP":ty==1?"BP":"HP",hc2(hot,2,2));
        g_sine(132,226,cy+6,4+(int)nv[3]*16/127,3,0,hc2(hot,3,3));break;}
    case 3:{        /* HADES: DRV clips the wave (top), BODY = low shelf at 120 Hz (bottom) */
        int amp=18,clip=amp-(int)nv[2]*(amp-4)/127,wy=SP0+19;
        g_filter(14,94,0,nv[0],nv[1],hc2(hot,0,1));
        int px=132,py=wy;
        for(int x=132;x<=226;x+=2){int a=(x-132)*720/94;int y=uxl_sin(a)*amp/256;if(y>clip)y=clip;if(y<-clip)y=-clip;if(x>132)cv_line_t(px,py,x,wy-y,hc2(hot,2,2),2);px=x;py=wy-y;}
        {int sy=SP1-14,lift=2+(int)nv[3]*14/127,sx=132,ex=226;
         uint16_t c=hc2(hot,3,3);cv_line_t(sx,sy-lift,sx+26,sy-lift,c,2);cv_line_t(sx+26,sy-lift,sx+44,sy,c,2);cv_line_t(sx+44,sy,ex,sy,c,2);
         cv_rect(sx,sy+1,ex-sx,1,T_LINE);cv_text(sx+2,SP1-8,&AF_S,"120",T_MID);}
        break;}
    case 4:{        /* PHYS, by model: 0 MODAL 1 STRNG 2 MEMB 3 SYMP */
        uint16_t cs=hc2(hot,0,1),cd=hc2(hot,2,2),cp=hc2(hot,3,3),c0=hc2(hot,0,0),c1=hc2(hot,1,1);
        int M=g_phys_model;
        /* K1/K2 (left) */
        if(M==0||M==2){   /* spectrum: positions by STRC (modal) or HARM (membrane: inharmonic -> harmonic), heights by BRIT */
            static const int DRUM[12]={100,159,214,230,265,292,300,331,342,363,380,398};
            cv_rect(12,SP1-6,98,1,T_LINE);
            for(int n=1;n<=12;n++){
                int x;
                if(M==0)x=14+(n-1)*7+(int)nv[0]*(n*n-1)*7/(127*25);
                else{int ih=(DRUM[n-1]-100)*7/50+0,hm=(n-1)*7*2/1;x=14+(ih*(127-(int)nv[0])+hm*(int)nv[0])/127;}
                if(x>106)break;
                int hh=52-(n-1)*(52-4)/11*(127-(int)nv[1])/127;if(hh<4)hh=4;
                cv_rect(x,SP1-7-hh,3,hh,cs);}
        } else if(M==1){  /* string: STRC low = curved bridge (buzz at the end), high = stiffness (shorter waves at the end); BRIT = tilt below */
            int wy=SP0+16,px=14,py=wy,strc=(int)nv[0];
            for(int x=14;x<=108;x+=2){int d=x-14;int a=d*360*2/94;
                if(strc>=32)a+=(strc-32)*d*d/2400; int y=wy-14*uxl_sin(a)/256;
                if(strc<32&&d>66){y+=((d&2)?1:-1)*(32-strc)/5;}
                if(x>14)cv_line_t(px,py,x,y,c0,2);px=x;py=y;}
            for(int n=1;n<=8;n++){int hh=22-(n-1)*(22-3)/7*(127-(int)nv[1])/127;if(hh<3)hh=3;cv_rect(18+n*10,SP1-7-hh,6,hh,c1);}
            cv_rect(12,SP1-6,98,1,T_LINE);
        } else {          /* SYMP: K1 CHRD = pitches of the 3 sympathetic strings above the note, K2 BRIT = tilt */
            int r=0;for(int i=0;i<7;i++)if(!strncmp(t[0],N_PHYS_CHORD[i],3))r=i;
            cv_rect(16,SP0+30,60,2,c0);   /* the note */
            for(int i=0;i<PX_NSYMP;i++){int cents=PHYS_CHORDS[r][i];int y=SP0+30-cents*26/1200;if(y<SP0+2)y=SP0+2;cv_rect(24+i*12,y,44-i*12,2,c0);}
            cv_text(82,SP0+24,&AF_S,t[0],hot==0?T_TEXT:T_MID);
            for(int n=1;n<=8;n++){int hh=18-(n-1)*(18-3)/7*(127-(int)nv[1])/127;if(hh<3)hh=3;cv_rect(18+n*10,SP1-7-hh,6,hh,c1);}
            cv_rect(12,SP1-6,98,1,T_LINE);
        }
        /* K3 DAMP: decay (right top) */
        {int wy=SP0+14,px=132,py=wy;for(int x=132;x<=228;x+=2){int d=x-132;int env=13*(100-d*(30+(int)nv[2]*70/127)/96)/100;if(env<1)env=1;int y=wy-env*uxl_sin(d*360*6/96)/256;if(x>132)cv_line_t(px,py,x,y,cd,2);px=x;py=y;}}
        /* K4 (right bottom) */
        if(M==2){          /* POS: centre -> rim on the drum head */
            int cx=180,cy=SP1-14,R=13;
            for(int a=0;a<360;a+=6){int x=cx+(R*uxl_sin(a)+128)/256,y=cy-(R*uxl_sin(a+90)+128)/256;cv_rect(x,y,2,2,T_MID);}
            int mx=cx+(int)nv[3]*R/127;cv_rect(mx-3,cy-3,7,7,cp);
        } else if(M==3){   /* SYMP: how strongly the sympathetic strings ring along */
            for(int i=0;i<3;i++){int wy=SP1-26+i*10,px=132,py=wy,amp=1+(int)nv[3]*4/127;
                for(int x=132;x<=228;x+=2){int y=wy-amp*uxl_sin((x-132)*360*(5+i)/96)/256;if(x>132)cv_line_t(px,py,x,y,cp,2);px=x;py=y;}}
        } else {           /* POS: strike / pluck point on the string */
            int sy=SP1-14,mx=132+(int)nv[3]*94/127;cv_rect(132,sy,96,2,T_MID);cv_rect(mx-1,sy-12,3,26,cp);cv_rect(mx-5,sy+8,11,5,cp);
        }
        break;}
    case 5:{        /* DRONE: left COUPLE = links between cells, CHAR = wave shape; right DRIFT = wander band, TONE = highs in the spectrum */
        uint16_t cc=hc2(hot,0,0),ch=hc2(hot,1,1),cd=hc2(hot,2,2),ct=hc2(hot,3,3);
        for(int i=0;i<4;i++){int x=22+i*25;if(i<3)cv_rect(x+4,SP0+14-((1+(int)nv[0]*5/127)/2),21,1+(int)nv[0]*5/127,cc);cv_rect(x,SP0+11,7,7,cc);}
        {int wy=SP0+49,px=14,py=wy,amp=14;for(int x=14;x<=108;x+=2){int sv=uxl_sin((x-14)*360*2/94);sv=sv*(256+(int)nv[1]*7)/256;if(sv>256)sv=256;if(sv<-256)sv=-256;int y=wy-amp*sv/256;if(x>14)cv_line_t(px,py,x,y,ch,2);px=x;py=y;}}
        {int cy2=SP0+17,band=2+(int)nv[2]*14/127;cv_rect(130,cy2-band,96,1,T_MID);cv_rect(130,cy2+band,96,1,T_MID);
         int px=130,py=cy2;for(int x=130;x<=226;x+=2){int d=x-130;int y=cy2-band*(uxl_sin(d*360/70)+uxl_sin(d*360/37+90))/512;if(x>130)cv_line_t(px,py,x,y,cd,2);px=x;py=y;}}
        {cv_rect(130,SP1-6,96,1,T_LINE);for(int i=0;i<8;i++){int hh=24-i*(24-3)/7*(127-(int)nv[3])/127;if(hh<3)hh=3;cv_rect(134+i*11,SP1-7-hh,7,hh,ct);}}
        break;}
    default:{       /* ENSEMBLE: voices spread by ENS, wet share by MIX, MORPH tilts */
        uint16_t c=hot<4?T_TEXT:T_ACCENT;
        int spread=6+(int)nv[1]*100/127;
        for(int i=-3;i<=3;i++){int x=120+i*spread/3,h=(i==0)?(10+(127-(int)nv[3])*50/127):(6+(int)nv[3]*40/127);
            int tilt=(int)nv[0]*i*3/127;cv_rect(x-3,SP1-4-h+tilt,6,h,c);}
        break;}
    }
    for(int k=0;k<4;k++){
        int cx=36+k*56;
        uxl_b_text(cx,158,(show&&hot==k)?t[k]:l[k],(hot==k)?T_TEXT:T_ACCENT);
        uxl_b_key(cx,173,k,0);
        {int fw=(int)nv[k]*42/127;uint16_t cc=(hot==k)?T_TEXT:T_ACCENT;
         cv_frame(cx-23,145,46,11,cc);cv_rect(cx-21,147,fw?fw:1,7,cc);}
    }
}
static void eng_body(int e,unsigned hot,int show)
{
    dr_head("SOUND",12,30,228);
    if(e==4){static const char *MN[]={"MODAL","STRNG","MEMB","SYMP"};dr_chip(72,30,48,MN[g_phys_model],T_ACCENT,T_ACCENT,0);}
    dr_chip(12,52,44,"2 BARS",T_ACCENT,T_ACCENT,0);
    cv_rect(62,48,166,18,T_SURF);
    for(int b=0;b<=2;b++)cv_rect(62+b*83,48,1,18,T_LINE);
    for(int i=0;i<6;i++){int x=62+DR_N[i]*166/360,y=62-(i*7)%14;cv_rect(x,y,10,3,T_ACCENT);}
    cv_rect(62+100*166/360,46,2,22,T_TEXT);
    eng_draw(e,hot,show);
}
static void eng_drafts(const char *dir)
{
    static const int idx[]={0,9,14,15,16,17};static const char *nm[]={"analog","phys","sem","hades","drone","ens"};
    for(int i=0;i<6;i++)for(int st=0;st<2;st++){
        ctx();uxl.area=UXL_SOUND;TSEL->eng_req=idx[i];uxl_group_set(UXL_SOUND,uxl_view_at(UXL_SOUND,0));
        ui.force=1;uxl_draw_play();lcd_sync();
        unsigned hot=st?1u:255u;
        cv_begin(240,120,T_BG);cv_bg=T_BG;cv_oy=-28;uxl_y0=28;eng_body(i==0?0:i==1?4:i==2?2:i==3?3:i==4?5:6,hot,st);cv_oy=0;cv_blit(0,28);
        cv_begin(240,52,T_BG);cv_bg=T_BG;cv_oy=-148;uxl_y0=148;eng_body(i==0?0:i==1?4:i==2?2:i==3?3:i==4?5:6,hot,st);cv_oy=0;cv_blit(0,148);
        lcd_sync();char n[48];snprintf(n,sizeof n,"eng_%s_%d",nm[i],st);dumpf(dir,n);
    }
}

static void phys_drafts(const char *dir)
{
    static const char *nm[]={"modal","strng","memb","symp"};
    for(int m=0;m<4;m++)for(int st=0;st<2;st++){
        ctx();uxl.area=UXL_SOUND;TSEL->eng_req=9;TSEL->p[P_E0]=m;
        TSEL->p[P_E1]=m==3?(m==3?20:64):64;TSEL->p[P_E2]=70;TSEL->p[P_E3]=60;TSEL->p[P_E4]=m==3?70:50;
        g_phys_model=m;uxl_group_set(UXL_SOUND,uxl_view_at(UXL_SOUND,0));
        ui.force=1;uxl_draw_play();lcd_sync();
        unsigned hot=st?1u:255u;
        cv_begin(240,120,T_BG);cv_bg=T_BG;cv_oy=-28;uxl_y0=28;eng_body(4,hot,st);cv_oy=0;cv_blit(0,28);
        cv_begin(240,52,T_BG);cv_bg=T_BG;cv_oy=-148;uxl_y0=148;eng_body(4,hot,st);cv_oy=0;cv_blit(0,148);
        lcd_sync();char n[48];snprintf(n,sizeof n,"phys_%s_%d",nm[m],st);dumpf(dir,n);
    }
}

static void dump_all_labels(void)
{
    static const unsigned areas[]={UXL_SPACE,UXL_HARM,UXL_SHAPE,UXL_MOVE,UXL_SOUND,UXL_MIX,UXL_ARP};
    static const char *an[]={"SPACE","HARM","SHAPE","MOVE","SOUND","MIX","ARP"};
    for(unsigned a=0;a<7;a++){
        ctx();uxl.area=areas[a];TSEL->eng_req=0;
        for(unsigned pos=0;pos<uxl_view_ng(areas[a]);pos++){
            unsigned g=uxl_view_at(areas[a],pos);uxl_group_set(areas[a],g);
            uxl_tg_t tg[4];uint32_t n=uxl_group(areas[a],g,tg);
            printf("L %s p%u (chorus_frame %u):",an[a],pos,uxl_chorus_frame_on);
            for(unsigned k=0;k<n;k++){hp_ref_t r=uxl_ref(&tg[k]);const param_desc_t *d=hp_desc(r);
                if(!d){printf(" -");continue;}
                printf(" %s[%s %d..%d%s]",tg[k].lab?tg[k].lab:d->label,d->fmt==F_ENUM?"ENUM":d->fmt==F_PCT?"PCT":"v",d->min,d->max,tg[k].kind==HP_GLOBAL?" G":"");}
            printf("\n");
        }
    }
}


static int g_held,g_press=-1,g_demo,g_blink,g_build,g_pinmask;static uint16_t g_hcol;
static uint16_t rgb565sw(int r,int g,int b){return (uint16_t)(((r>>3)<<11)|((g>>2)<<5)|(b>>3));}
/* the HOLD chip with the keyboard it belongs to: nw white keys, nm[i] the verb of key i (0 = not an action key), blk[i] a black key between key i and i+1 */
static void hold_kb(const char *l2,int nw,const char *const nm[],const int blk[],int kw)
{
    int lit=g_held||g_blink,ai=0;uint16_t hcol=g_hcol?g_hcol:T_SEL;
    cv_rrect(8,68,32,28,4,lit?hcol:T_BG,T_BG);if(!lit)cv_frame(8,68,32,28,hcol);
    cv_text_on(8+(32-text_w(&AF_S,"HOLD"))/2,70,&AF_S,"HOLD",lit?T_INK:T_TEXT,lit?hcol:T_BG);
    cv_text_on(8+(32-text_w(&AF_S,l2))/2,82,&AF_S,l2,lit?T_INK:T_TEXT,lit?hcol:T_BG);
    for(int i=0;i<nw;i++){int x=44+i*kw,w=kw-1;int act=nm[i]!=0;int pr=act&&g_held&&g_press==ai;
        uint16_t kf=act&&g_held?(pr?T_ACCENT:T_KEY):T_RAISE;
        cv_rrect(x,68+(pr?1:0),w,28-(pr?1:0),3,kf,T_BG);
        cv_rect(x+2,94,w-4,2,pr?T_ACCENT:(act&&g_held?T_MID:T_LINE));
        if(act){char lb[12];str_cpy(lb,nm[i],sizeof lb);cv_text_on(x+(w-text_w(&AF_S,lb))/2,82+CAP_IN(S,12)+(pr?1:0),&AF_S,lb,g_held?T_INK:T_TEXT,kf);ai++;}}
    for(int i=0;i<nw-1;i++)if(blk[i]){int bx=44+(i+1)*kw;cv_rrect(bx-8,68,16,15,2,g_held?T_INK:T_SURF,T_BG);cv_frame(bx-8,68,16,15,g_held?T_MID:T_LINE);}
}

/* sets: four global sets of pages shown in PLAY; the pills sit in the header of both modes */
static void set_pills(int active)
{
    for(int i=0;i<4;i++){int x=104+i*18;char n[2]={(char)('1'+i),0};
        if(i==active){cv_rrect(x,5,16,16,3,T_THEME,T_BG);cv_text_on(x+(16-text_w(&AF_S,n))/2,5+CAP_IN(S,16),&AF_S,n,T_INK,T_THEME);}
        else{cv_frame(x,5,16,16,T_MID);cv_text_on(x+(16-text_w(&AF_S,n))/2,5+CAP_IN(S,16),&AF_S,n,T_MID,T_BG);}}
}
static void play_header(int set)
{
    cv_rrect(4,3,52,22,6,T_ACCENT,T_BG);cv_text_on(10,3+CAP_IN(M,22),&AF_M,"PLAY",T_INK,T_ACCENT);
    cv_text(62,3+CAP_IN(M,22),&AF_M,"T1",T_TEXT);set_pills(set);
    cv_text(190,3+CAP_IN(M,22),&AF_M,"120",T_THEME);cv_rect(228,6,10,10,T_MID);
}
static void build_header(int set)
{
    uint16_t bc=rgb565sw(160,120,255);
    cv_rrect(3,2,74,24,6,bc,T_BG);cv_frame(3,2,74,24,bc);cv_rect(5,4,70,1,T_TEXT);
    cv_text_on(10,2+CAP_IN(M,24),&AF_M,"BUILD",T_INK,bc);
    cv_text(84,2+CAP_IN(M,24),&AF_M,"T1",T_TEXT);set_pills(set);
    cv_text(190,2+CAP_IN(M,24),&AF_M,"120",T_THEME);
    cv_rect(228,6,10,10,T_MID);
}
static void build_head(const char *name,int cur,int pins,int np)
{
    cv_text(12,30,&AF_M,name,T_TEXT);
    for(int i=0;i<np;i++){int x=232-np*12+i*12;if(i==cur)cv_rect(x,31,9,9,T_TEXT);else cv_frame(x,31,9,9,T_MID);}
    if((pins>>cur)&1)dr_chip(72,30,64,"IN PLAY",T_THEME,T_BG,1);
}
/* the page tabs at the foot: a member of the active set carries the set's colour badge */
static void build_tabs(int cur,int memb)
{
    static const char *TN[3]={"KNOBS","EDIT","EDIT 2"};static const int X[3]={23,101,160},W[3]={76,57,70};
    const int Y=200;
    cv_rect(20,198,220,32,T_BG);
    for(int i=0;i<3;i++){int on=i==cur;
        cv_rect(X[i],Y,W[i],24,on?T_KEY:T_BG);if(!on)cv_frame(X[i],Y,W[i],24,T_MID);
        cv_text_on(X[i]+(W[i]-text_w(&AF_M,TN[i]))/2,Y+CAP_IN(M,24),&AF_M,TN[i],on?T_INK:T_TEXT,on?T_KEY:T_BG);
        if((memb>>i)&1){cv_rect(X[i],Y,10,10,T_THEME);cv_rect(X[i]+3,Y+2,3,6,T_INK);}}
}
/* ---------- other ring pages (draft): SOUND p2/p3, MIX, HARM, SPACE sends, MACRO, ARP ---------- */
typedef struct {unsigned nv[4];char t[4][24],l[4][16];int en[4],glob[4];int n;} pgd_t;
static void pg_get(unsigned area,unsigned pos,pgd_t *o)
{
    uxl_tg_t tg[4];unsigned g=uxl_view_at(area,pos);uxl_group_set(area,g);uint32_t n=uxl_group(area,g,tg);
    memset(o,0,sizeof *o);o->n=0;
    for(unsigned k=0;k<4u&&k<n;k++){
        if(!tg[k].kind)continue;
        hp_ref_t r=uxl_ref(&tg[k]);const param_desc_t *d=hp_desc(r);if(!d)continue;
        int32_t v=hp_get(r);const char *u;param_format(d,v,o->t[k],&u);
        if(u&&*u){str_cpy(o->t[k]+str_len(o->t[k])," ",24-str_len(o->t[k]));str_cpy(o->t[k]+str_len(o->t[k]),u,24-str_len(o->t[k]));}
        str_cpy(o->l[k],tg[k].lab?tg[k].lab:d->label,16);
        o->nv[k]=(unsigned)clamp((v-d->min)*127/(d->max>d->min?d->max-d->min:1),0,127);
        o->en[k]=d->fmt==F_ENUM;o->glob[k]=tg[k].kind==HP_GLOBAL;o->n=k+1;
    }
}
static void pg_foot(const pgd_t *o,unsigned hot,int show,int slider)
{
    for(int k=0;k<4;k++){
        if(!o->l[k][0])continue;
        int cx=36+k*56;uint16_t cc=o->glob[k]?T_THEME:T_ACCENT;if(hot==k)cc=T_TEXT;
        uxl_b_text(cx,158,(show&&hot==k)?o->t[k]:o->l[k],cc);
        uxl_b_key(cx,173,k,o->glob[k]);
        if(o->en[k]){cv_frame(cx-23,144,46,12,cc);cv_text_on(cx-text_w(&AF_S,o->t[k])/2,144+CAP_IN(S,12),&AF_S,o->t[k],T_TEXT,T_BG);}
        else if(slider){int fw=(int)o->nv[k]*42/127;cv_frame(cx-23,145,46,11,cc);cv_rect(cx-21,147,fw?fw:1,7,cc);}
    }
}
static void wave_glyph(int x0,int w,int cy,int amp,int r,uint16_t c)
{
    int px=x0,py=cy;
    for(int x=x0;x<=x0+w;x++){
        int ph=((x-x0)*2*256/w)&255;int y;
        switch(r){case 1:y=ph<128?-amp:amp;break;case 2:y=ph<128?amp*(ph*2-128)/128:amp*(384-ph*2)/128;y=-y;break;
                  case 3:y=-amp*uxl_sin(ph*360/256)/256;break;case 4:y=ph<64?-amp:amp;break;default:y=amp*(ph*2-256)/256;}
        if(x>x0)cv_line_t(px,py,x,cy+y,c,2);px=x;py=cy+y;
        if((r==1||r==4||r==0||r>=5)&&x>x0&&((ph==0)||(r!=0&&r<5&&(ph==128||ph==64)&&r!=1)||(r==1&&ph==128))){}
    }
}
static void pg_body(int id,unsigned hot,int show)
{
    static const struct{unsigned area,pos;const char *nm;}P[]={{UXL_SOUND,1,"SOUND"},{UXL_SOUND,2,"SOUND"},{UXL_MIX,0,"MIX"},{UXL_MIX,1,"MIX"},{UXL_HARM,0,"HARM"},{UXL_SPACE,0,"SPACE"},{UXL_SHAPE,1,"MACRO"},{UXL_ARP,0,"ARP"},{UXL_ARP,1,"ARP"}};
    pgd_t o;pg_get(P[id].area,P[id].pos,&o);
    if(g_build)build_head(P[id].nm,(int)P[id].pos,g_pinmask,3);else dr_head(P[id].nm,12,30,228);
    dr_chip(12,52,44,"2 BARS",T_ACCENT,T_ACCENT,0);
    cv_rect(62,48,166,18,T_SURF);
    for(int b=0;b<=2;b++)cv_rect(62+b*83,48,1,18,T_LINE);
    for(int i=0;i<6;i++){int x=62+DR_N[i]*166/360,y=62-(i*7)%14;cv_rect(x,y,10,3,T_ACCENT);}
    cv_rect(62+100*166/360,46,2,22,T_TEXT);
    uint16_t c0=hc2(hot,0,1),c1=hc2(hot,2,3),cg=hot<4?T_TEXT:T_ACCENT;
    int slider=1;
    switch(id){
    case 0:{ /* ANALOG WAVE DTN | MIX NOIS */
        cv_frame(8,SP0-4,106,SP1-SP0+8,T_LINE);cv_frame(124,SP0-4,108,SP1-SP0+8,T_LINE);
        wave_glyph(16,90,SP0+16,13,(int)o.nv[0]*7/128,hc2(hot,0,0));
        {int d=1+(int)o.nv[1]*18/127;uint16_t c=hc2(hot,1,1);cv_rect(61-d,SP1-24,3,20,c);cv_rect(60+d,SP1-24,3,20,c);cv_rect(14,SP1-5,92,1,T_LINE);}
        {int h1=3+(127-(int)o.nv[2])*26/127,h2=3+(int)o.nv[2]*26/127;uint16_t c=hc2(hot,2,2);cv_rect(150,SP0+31-h1,16,h1,c);cv_rect(190,SP0+31-h2,16,h2,c);cv_text(155,SP0+33,&AF_S,"1",T_MID);cv_text(195,SP0+33,&AF_S,"2",T_MID);}
        {uint32_t r=12345;int cnt=3+(int)o.nv[3]*44/127;for(int i=0;i<cnt;i++){r=r*1103515245u+12345u;int x=134+(int)((r>>8)%90),y=SP1-22+(int)((r>>20)%18);cv_rect(x,y,2,2,hc2(hot,3,3));}}
        break;}
    case 1:{ /* DRV transfer curve, KTR key tracking */
        cv_frame(8,SP0-4,106,SP1-SP0+8,T_LINE);cv_frame(124,SP0-4,108,SP1-SP0+8,T_LINE);
        int cx=61,cy=(SP0+SP1)/2,R=28,g=256+(int)o.nv[0]*1280/127,px=cx-R,py=cy+R;
        cv_rect(cx-R,cy,2*R,1,T_LINE);cv_rect(cx,cy-R,1,2*R,T_LINE);
        for(int x=-R;x<=R;x++){int y=x*g/256;if(y>R)y=R;if(y<-R)y=-R;if(x>-R)cv_line_t(px,py,cx+x,cy-y,hc2(hot,0,0),2);px=cx+x;py=cy-y;}
        {int x0=134,x1=222,yb=SP1-6,yt=SP0+4,ym=(yb+yt)/2,k=(int)o.nv[1];cv_rect(x0,ym,x1-x0,1,T_LINE);cv_line_t(x0,ym+(yb-yt)/4*(0)+ (0),x1,ym-(ym-yt)*k/127,hc2(hot,1,1),2);cv_text(x0,SP1-12,&AF_S,"NOTE",T_MID);}
        break;}
    case 2:case 6: /* bars in the columns: levels / macros */
        slider=0;
        for(int k=0;k<4;k++){int cx=36+k*56,h=(int)o.nv[k]*(SP1-SP0)/127;uint16_t c=hot==k?T_TEXT:T_ACCENT;cv_frame(cx-20,SP0-4,40,SP1-SP0+8,T_LINE);cv_rect(cx-18,SP1+2-h,36,h>0?h:1,c);}
        break;
    case 3:{ /* BPM ticks, SWG offsets (global) */
        cv_frame(8,SP0-4,106,SP1-SP0+8,T_LINE);cv_frame(124,SP0-4,108,SP1-SP0+8,T_LINE);
        {int sp=34-(int)o.nv[0]*26/127;uint16_t c=hc2(hot,0,0);for(int x=16;x<110;x+=sp)cv_rect(x,SP0+6,3,SP1-SP0-12,c);}
        {int sw=(int)o.nv[1]*18/127;uint16_t c=hc2(hot,1,1);for(int i=0;i<4;i++){int x=134+i*22+((i&1)?sw:0);cv_rect(x,SP0+10,6,SP1-SP0-20,c);}}
        break;}
    case 4:{ /* HARM: ROOT on a keyboard, LATCH */
        static const int blk[12]={0,1,0,1,0,0,1,0,1,0,1,0};int root=(int)o.nv[0]*12/128;
        for(int i=0;i<12;i++){int x=14+i*17;uint16_t c=(i==root)?(hot==0?T_TEXT:T_ACCENT):blk[i]?T_LINE:T_MID;
            if(blk[i])cv_rect(x,SP0,15,26,c);else cv_rect(x,SP0,15,40,c);if(i==root)cv_frame(x-1,SP0-1,17,42,T_TEXT);}
        {int held=o.t[3][0]!='O';uint16_t c=hc2(hot,3,3);cv_rect(160,SP0+58,10,24,c);cv_rect(160,SP0+58,held?64:22,6,c);}
        break;}
    case 5:{ /* SPACE sends: four mini glyphs under the FX key row (B4 C5 F5 G5 = STASIS verbs) */
        {static const char *const sn[6]={"HOLD","ADD",0,0,"BLND","REL"};static const int sb[5]={0,1,1,0,1};hold_kb("FX",6,sn,sb,30);}
        for(int k=0;k<4;k++){int cx=36+k*56,v=(int)o.nv[k],cy=120;uint16_t c=hot==k?T_TEXT:T_ACCENT;cv_frame(cx-26,100,52,42,T_LINE);
            if(k==0){int amp=15,clip=amp-v*(amp-3)/127,px=cx-22,py=cy;for(int x=-22;x<=22;x+=2){int y=uxl_sin((x+22)*360/44)*amp/256;if(y>clip)y=clip;if(y<-clip)y=-clip;if(x>-22)cv_line_t(px,py,cx+x,cy-y,c,2);px=cx+x;py=cy-y;}}
            else if(k==1){int off=v*6/127;for(int r=0;r<2;r++){int px=cx-22,py=cy;for(int x=-22;x<=22;x+=2){int y=9*uxl_sin((x+22)*360*2/44+r*off*8)/256+(r?off:-off);if(x>-22)cv_line_t(px,py,cx+x,cy+y,c,r?1:2);px=cx+x;py=cy+y;}}}
            else if(k==2){int R=5+v*12/127;uxl_ring(cx,cy,R,R+3,0,359,0,359,c,c);uxl_ring(cx,cy,R/2,R/2+2,0,359,0,359,c,c);cv_rect(cx-1,cy-1,3,3,c);}
            else {int n=3+v*5/127;for(int i=0;i<n;i++){int h=32-i*(28/n);cv_rect(cx-22+i*(44/n),cy+16-h,4,h>4?h:4,c);}}
        }
        break;}
    case 7:{ /* ARP pattern */
        cv_frame(8,SP0-4,224,SP1-SP0+8,T_LINE);
        int rk=(int)o.nv[0]*15/127;int off=!strncmp(o.t[0],"OFF",3);int up=!strncmp(o.t[0],"UP",2)&&o.t[0][2]!='D',dn=!strncmp(o.t[0],"DN",2),ud=!strncmp(o.t[0],"UPDN",4);
        (void)rk;
        if(off){for(int x=14;x<226;x+=14)cv_rect(x,SP0+30,8,2,T_MID);break;}
        int steps=4+(int)o.nv[1]*12/127,sw=(224-12)/steps,oct=1+(int)o.nv[2]*3/127,rng=6+(oct-1)*(SP1-SP0-16)/3,on=2+(sw-2)*(int)o.nv[3]/127;
        for(int i=0;i<steps;i++){int f=steps>1?i*rng/(steps-1):0,y;
            if(up)y=SP1-8-f;else if(dn)y=SP1-8-rng+f;else if(ud){int h=steps/2;int j=i<=h?i:steps-1-i;y=SP1-8-(h?j*rng/h:0);}else y=SP1-8-((i*7)%steps)*rng/(steps>1?steps-1:1);
            cv_rect(14+i*sw,y,on,4,cg);}
        break;}
    default:{ /* ARP SWG PROB | HOLD */
        cv_frame(8,SP0-4,106,SP1-SP0+8,T_LINE);cv_frame(124,SP0-4,108,SP1-SP0+8,T_LINE);
        {int sw=(int)o.nv[0]*18/127;uint16_t c=hc2(hot,0,0);for(int i=0;i<4;i++){int x=16+i*24+((i&1)?sw:0);cv_rect(x,SP0+4,6,22,c);}}
        {int on=1+(int)o.nv[1]*8/127;uint16_t c=hc2(hot,1,1);for(int i=0;i<8;i++){int x=18+i*11,y=SP1-14;if(i<on)cv_rect(x,y,7,7,c);else cv_frame(x,y,7,7,c);}}
        {int held=o.t[2][0]!='O';cv_rect(140,SP0+20,8,30,hc2(hot,2,2));cv_rect(140,SP0+20,held?80:24,8,hc2(hot,2,2));if(held)cv_text(148,SP0+40,&AF_S,"HOLD",T_MID);}
        break;}
    }
    (void)c0;(void)c1;
    pg_foot(&o,hot,show,slider);
}
static void pg_drafts(const char *dir)
{
    static const char *nm[]={"sound2","sound3","mix1","mix2","harm","space","macro","arp1","arp2"};
    for(int id=0;id<9;id++)for(int st=0;st<2;st++){
        ctx();TSEL->eng_req=0;TSEL->p[P_AMODE]=3;TSEL->p[P_ARATE]=5;TSEL->p[P_AOCT]=2;TSEL->p[P_AGATE]=64;
        static const unsigned A[]={UXL_SOUND,UXL_SOUND,UXL_MIX,UXL_MIX,UXL_HARM,UXL_SPACE,UXL_SHAPE,UXL_ARP,UXL_ARP};uxl.area=A[id];
        ui.force=1;uxl_draw_play();lcd_sync();
        unsigned hot=st?1u:255u;
        cv_begin(240,120,T_BG);cv_bg=T_BG;cv_oy=-28;uxl_y0=28;pg_body(id,hot,st);cv_oy=0;cv_blit(0,28);
        cv_begin(240,52,T_BG);cv_bg=T_BG;cv_oy=-148;uxl_y0=148;pg_body(id,hot,st);cv_oy=0;cv_blit(0,148);
        lcd_sync();char n[48];snprintf(n,sizeof n,"pg_%s_%d",nm[id],st);dumpf(dir,n);
    }
}

/* ---------- special ring pages (draft): the EVOLVE verb groups RANDOM, JOURNEY, ELASTIC, PAIR and HARM chords ---------- */
#define SV0 98
#define SV1 140
static void sp_body(int ev,unsigned hot,int show)
{
    static const char *NM[]={"RANDOM","JOURNEY","ELASTIC","PAIR"};
    uint32_t b=UXL_EVB[ev];char nm[4][16],val[4][24];int nv[4];
    for(int k=0;k<4;k++){uxl_ev_cap(b,k,nm[k],val[k]);int f=uxl_ev_frac(b,k);nv[k]=f<0?-1:f*127/76;}
    if(g_demo&&ev==2){nv[0]=110;nv[1]=50;nv[2]=90;nv[3]=100;}
    dr_head("MOVE",12,30,228);dr_chip(72,30,56,NM[ev],T_ACCENT,T_ACCENT,0);
    dr_chip(12,52,44,"2 BARS",T_ACCENT,T_ACCENT,0);
    cv_rect(62,48,166,18,T_SURF);for(int bb=0;bb<=2;bb++)cv_rect(62+bb*83,48,1,18,T_LINE);
    for(int i=0;i<6;i++){int x=62+DR_N[i]*166/360,y=62-(i*7)%14;cv_rect(x,y,10,3,T_ACCENT);}
    cv_rect(62+100*166/360,46,2,22,T_TEXT);
    {
        char lb[4][12];const char *nmv[4];
        for(int i=0;i<4;i++){str_cpy(lb[i],action_labels[b][i],12);for(int j=0;lb[i][j];j++)if(lb[i][j]==' '&&ev==3){lb[i][j]=0;break;}nmv[i]=lb[i];}
        static const int blk[3]={0,1,0};   /* D E F G: black key between D/E? no: D#=between D and E, F#=between F and G */
        static const int bl2[3]={1,0,1};(void)blk;
        hold_kb("LFO",4,nmv,bl2,46);
    }
    uint16_t c0=hc2(hot,0,1),c1=hc2(hot,2,3);
    switch(ev){
    case 0:{ /* RANDOM: K1 BARS = length of the random drift, K2 DEPTH = how far it strays */
        cv_frame(8,SV0-2,106,SV1-SV0+4,T_LINE);cv_frame(124,SV0-2,108,SV1-SV0+4,T_LINE);
        int nb=nv[0]<0?4:1+nv[0]*7/127;for(int i=0;i<8;i++){int x=14+i*12;if(i<nb)cv_rect(x,SV0+4,10,SV1-SV0-8,hc2(hot,0,0));else cv_frame(x,SV0+4,10,SV1-SV0-8,T_MID);}
        {int dep=nv[1]<0?30:nv[1]*20/127;uint32_t r=777;int cy=(SV0+SV1)/2,px=132,py=cy;cv_rect(130,cy,98,1,T_LINE);
         for(int x=132;x<=226;x+=8){r=r*1103515245u+12345u;int y=cy+((int)((r>>16)%41)-20)*dep/20;cv_line_t(px,py,x,y,hc2(hot,1,1),2);px=x;py=y;}}
        break;}
    case 1:{ /* JOURNEY: a path of waypoints; K1 on/off, K2 direction */
        cv_frame(8,SV0-2,224,SV1-SV0+4,T_LINE);
        static const int WY[6]={30,14,36,10,28,18};int px=0,py=0;
        for(int i=0;i<6;i++){int x=24+i*36,y=SV0+WY[i]*3/4+4;if(i)cv_line_t(px,py,x,y,hc2(hot,0,1),2);cv_rect(x-3,y-3,7,7,T_ACCENT);px=x;py=y;}
        cv_rect(24+2*36-5,SV0+WY[2]*3/4-2,11,11,T_TEXT);
        break;}
    case 2:{ /* ELASTIC: PULL = deflection, RETURN = how fast it comes back, RANGE = the limit, BOUNCE = overshoots */
        cv_frame(8,SV0-2,224,SV1-SV0+4,T_LINE);
        int cy=(SV0+SV1)/2,pull=nv[0]<0?64:nv[0],ret=nv[1]<0?64:nv[1],rng=nv[2]<0?100:nv[2],bnc=nv[3]<0?64:nv[3];
        int lim=6+rng*17/127;cv_rect(14,cy-lim,212,1,T_MID);cv_rect(14,cy+lim,212,1,T_MID);cv_rect(14,cy,212,1,T_LINE);
        int px=14,py=cy-(pull*20/127);
        for(int x=14;x<=226;x+=2){int d=x-14;int env=(pull*20/127)*(100-d*(20+ret*80/127)/212)/100;if(env<0)env=0;
            int y=cy-env*uxl_sin(d*360*(1+bnc*5/127)/212+90)/256;if(y<cy-lim)y=cy-lim;if(y>cy+lim)y=cy+lim;
            if(x>14)cv_line_t(px,py,x,y,c0,2);px=x;py=y;}
        break;}
    default:{ /* PAIR: MORPH between A and B */
        cv_frame(8,SV0-2,224,SV1-SV0+4,T_LINE);
        int m=nv[0]<0?64:nv[0],cy=(SV0+SV1)/2;
        for(int x=16;x<=226;x+=2){int a=(x-16)*360*2/210;int ya=(uxl_sin(a)>0?1:-1)*10,yb=uxl_sin(a)*12/256;
            cv_rect(x,cy-ya-0,1,1,T_MID);cv_rect(x,cy+yb+0,1,1,T_MID);}
        {int px=16,py=cy;for(int x=16;x<=226;x+=2){int a=(x-16)*360*2/210;int ya=(uxl_sin(a)>0?1:-1)*10,yb=uxl_sin(a)*12/256;int y=cy-(ya*(127-m)+(-yb)*m)/127;if(x>16)cv_line_t(px,py,x,y,hc2(hot,0,0),2);px=x;py=y;}}
        cv_text(12,SV0,&AF_S,"A",T_MID);cv_text(222,SV0,&AF_S,"B",T_MID);
        break;}
    }
    for(int k=0;k<4;k++){
        if(nm[k][0]=='-')continue;int cx=36+k*56;uint16_t cc=hot==(unsigned)k?T_TEXT:T_ACCENT;
        uxl_b_text(cx,158,(show&&hot==(unsigned)k)?val[k]:nm[k],cc);uxl_b_key(cx,173,k,0);
        if(nv[k]>=0){cv_frame(cx-23,145,46,11,cc);cv_rect(cx-21,147,nv[k]*42/127?nv[k]*42/127:1,7,cc);}
    }
    (void)c1;
}
static void sp_harm_body(unsigned hot,int show)
{
    dr_head("HARM",12,30,228);dr_chip(72,30,56,"CHORDS",T_ACCENT,T_ACCENT,0);
    dr_chip(12,52,44,"2 BARS",T_ACCENT,T_ACCENT,0);
    cv_rect(62,48,166,18,T_SURF);for(int bb=0;bb<=2;bb++)cv_rect(62+bb*83,48,1,18,T_LINE);
    for(int i=0;i<6;i++){int x=62+DR_N[i]*166/360,y=62-(i*7)%14;cv_rect(x,y,10,3,T_ACCENT);}
    cv_rect(62+100*166/360,46,2,22,T_TEXT);
    {static const char *const hn[4]={"PREV","NEXT","HOLD","RESET"};static const int hb[3]={1,0,1};hold_kb("SEL",4,hn,hb,46);}
    static const char *CH[4]={"C","Am","F","G"};int cur=1,left=5;
    static const int blk[12]={0,1,0,1,0,0,1,0,1,0,1,0};int root=0;
    /* K1 ROOT: a one-octave keyboard over the first column pair */
    for(int i=0;i<12;i++){int x=14+i*8;uint16_t c=(i==root)?(hot==0?T_TEXT:T_ACCENT):blk[i]?T_LINE:T_MID;cv_rect(x,100,7,blk[i]?8:16,c);}
    /* K2 CHORD: four slots, the target lit */
    for(int i=0;i<4;i++){int x=112+i*30;uint16_t c=(i==cur)?(hot==1?T_TEXT:T_ACCENT):T_MID;cv_frame(x,100,27,18,c);if(i==cur)cv_rect(x+1,101,25,16,c);
        cv_text_on(x+(27-text_w(&AF_S,CH[i]))/2,100+CAP_IN(S,18),&AF_S,CH[i],i==cur?T_INK:T_TEXT,i==cur?c:T_BG);}
    /* K3 LEFT: 16 cells, those left filled */
    for(int i=0;i<16;i++){int x=14+i*13;if(i<left)cv_rect(x,122,11,16,hc2(hot,2,2));else cv_frame(x,122,11,16,T_MID);}
    /* K4 LATCH */
    {int held=0;uint16_t c=hc2(hot,3,3);cv_rect(166,76+0,0,0,c);(void)held;}
    static const char *NMS[4]={"ROOT","CHORD","LEFT","LATCH"};static const char *VAL[4]={"C","2 Am","5","OFF"};
    static const int nvv[4]={0,42,40,0};
    for(int k=0;k<4;k++){int cx=36+k*56;uint16_t cc=hot==(unsigned)k?T_TEXT:T_ACCENT;
        uxl_b_text(cx,158,(show&&hot==(unsigned)k)?VAL[k]:NMS[k],cc);uxl_b_key(cx,173,k,0);
        if(k==3){cv_frame(cx-23,144,46,12,cc);cv_text_on(cx-text_w(&AF_S,"OFF")/2,144+CAP_IN(S,12),&AF_S,"OFF",T_TEXT,T_BG);}
        else if(k!=1){cv_frame(cx-23,145,46,11,cc);cv_rect(cx-21,147,nvv[k]*42/127?nvv[k]*42/127:1,7,cc);}
    }
}
static void sp_drafts(const char *dir)
{
    static const char *nm[]={"random","journey","elastic","pair","harm"};
    for(int ev=0;ev<4;ev++)for(int st=0;st<4;st++){
        ctx();TSEL->eng_req=0;uxl.area=UXL_MOVE;uxl.ev=(uint32_t)ev;g_blink=st==3;
        ui.force=1;uxl_draw_play();lcd_sync();
        g_held=st==1||st==2;g_press=st==2?2:-1;g_demo=1;g_hcol=rgb565sw(235,225,70);
        unsigned hot=st==1?1u:255u;
        cv_begin(240,120,T_BG);cv_bg=T_BG;cv_oy=-28;uxl_y0=28;sp_body(ev,hot,st==1);cv_oy=0;cv_blit(0,28);
        cv_begin(240,52,T_BG);cv_bg=T_BG;cv_oy=-148;uxl_y0=148;sp_body(ev,hot,st==1);cv_oy=0;cv_blit(0,148);
        lcd_sync();char n[48];snprintf(n,sizeof n,"sp_%s_%d",nm[ev],st);dumpf(dir,n);
    }
    g_demo=0;
    for(int st=0;st<4;st++){
        ctx();uxl.area=UXL_HARM;ui.force=1;uxl_draw_play();lcd_sync();
        g_held=st==1||st==2;g_press=st==2?1:-1;g_blink=st==3;g_hcol=rgb565sw(235,225,70);
        unsigned hot=255u;
        cv_begin(240,120,T_BG);cv_bg=T_BG;cv_oy=-28;uxl_y0=28;sp_harm_body(hot,0);cv_oy=0;cv_blit(0,28);
        cv_begin(240,52,T_BG);cv_bg=T_BG;cv_oy=-148;uxl_y0=148;sp_harm_body(hot,0);cv_oy=0;cv_blit(0,148);
        lcd_sync();char n[48];snprintf(n,sizeof n,"sp_harm_%d",st);dumpf(dir,n);
    }
    for(int st=0;st<4;st++){
        ctx();TSEL->eng_req=0;uxl.area=UXL_SPACE;ui.force=1;uxl_draw_play();lcd_sync();
        g_held=st==1||st==2;g_press=st==2?2:-1;g_blink=st==3;g_hcol=rgb565sw(235,225,70);
        cv_begin(240,120,T_BG);cv_bg=T_BG;cv_oy=-28;uxl_y0=28;pg_body(5,255,0);cv_oy=0;cv_blit(0,28);
        cv_begin(240,52,T_BG);cv_bg=T_BG;cv_oy=-148;uxl_y0=148;pg_body(5,255,0);cv_oy=0;cv_blit(0,148);
        lcd_sync();char n[48];snprintf(n,sizeof n,"sp_space_%d",st);dumpf(dir,n);
    }
    g_held=0;g_press=-1;g_blink=0;g_hcol=0;
}

static void hold_colours(const char *dir)
{
    static const struct{int r,g,b;const char *n;}C[]={{160,120,255,"violet"},{255,90,170,"pink"},{235,225,70,"yellow"},{120,230,110,"green"}};
    for(int i=0;i<4;i++){
        ctx();TSEL->eng_req=0;uxl.area=UXL_MOVE;uxl.ev=2;ui.force=1;uxl_draw_play();lcd_sync();
        g_held=1;g_press=1;g_demo=1;g_blink=0;g_hcol=rgb565sw(C[i].r,C[i].g,C[i].b);
        cv_begin(240,120,T_BG);cv_bg=T_BG;cv_oy=-28;uxl_y0=28;sp_body(2,255,0);cv_oy=0;cv_blit(0,28);
        cv_begin(240,52,T_BG);cv_bg=T_BG;cv_oy=-148;uxl_y0=148;sp_body(2,255,0);cv_oy=0;cv_blit(0,148);
        lcd_sync();char n[48];snprintf(n,sizeof n,"hold_%s",C[i].n);dumpf(dir,n);
    }
    g_held=0;g_press=-1;g_demo=0;g_hcol=0;
}

static void dump_more(void)
{
    ctx();song.g[G_RTYPE]=3;uxl.area=UXL_SPACE;
    for(unsigned pos=0;pos<uxl_view_ng(UXL_SPACE);pos++){
        unsigned g=uxl_view_at(UXL_SPACE,pos);uxl_group_set(UXL_SPACE,g);
        uxl_tg_t tg[4];uint32_t n=uxl_group(UXL_SPACE,g,tg);
        printf("M SPACE p%u:",pos);
        for(unsigned k=0;k<n;k++){hp_ref_t r=uxl_ref(&tg[k]);const param_desc_t *d=hp_desc(r);
            if(tg[k].kind==UXL_KFILT){printf(" FILT%u",tg[k].id);continue;}
            if(!d){printf(" -(kind %x)",tg[k].kind);continue;}
            printf(" %s[%s %d..%d]",tg[k].lab?tg[k].lab:d->label,d->fmt==F_ENUM?"ENUM":d->fmt==F_PCT?"PCT":"v",d->min,d->max);}
        printf("\n");
    }
    static const int idx[]={9,14,15,16,17};static const char *nm[]={"PHYS","SEM","HADES","DRONE","ENS"};
    for(int i=0;i<5;i++){ctx();uxl.area=UXL_SOUND;TSEL->eng_req=idx[i];
        for(unsigned pos=0;pos<uxl_view_ng(UXL_SOUND);pos++){
            unsigned g=uxl_view_at(UXL_SOUND,pos);uxl_group_set(UXL_SOUND,g);uxl_tg_t tg[4];uint32_t n=uxl_group(UXL_SOUND,g,tg);
            printf("M %s p%u:",nm[i],pos);
            for(unsigned k=0;k<n;k++){hp_ref_t r=uxl_ref(&tg[k]);const param_desc_t *d=hp_desc(r);if(!d){printf(" -");continue;}
                printf(" %s[%s %d..%d]",tg[k].lab?tg[k].lab:d->label,d->fmt==F_ENUM?"ENUM":d->fmt==F_PCT?"PCT":"v",d->min,d->max);}
            printf("\n");}}
}

/* ---------- remaining drafts: FILTER, SOUND follow-up pages of the other engines, REC held ---------- */
static void mini4(int cx,int kind,int v,uint16_t c)
{   /* one 44x38 mini graphic centred at cx, cy 120; kinds: 0 FILTER lp->hp, 1 CRUSH, 2 THROW, 3 DEPTH */
    int cy=120;
    if(kind==0){int pos=v*36/127;int x0=cx-22;   /* lowpass at 0, highpass at 127: the slope crosses over */
        if(v<64){cv_line_t(x0,cy-10,cx-4+v/6,cy-10,c,2);cv_line_t(cx-4+v/6,cy-10,cx+8+v/6,cy+12,c,2);cv_line_t(cx+8+v/6,cy+12,cx+22,cy+12,c,2);}
        else{int k=v-64;cv_line_t(x0,cy+12,cx-8+k/5,cy+12,c,2);cv_line_t(cx-8+k/5,cy+12,cx+4+k/5,cy-10,c,2);cv_line_t(cx+4+k/5,cy-10,cx+22,cy-10,c,2);}(void)pos;}
    else if(kind==1){int st=1+(127-v)*8/127;int px=cx-22,py=cy;for(int x=-22;x<=22;x++){int a=(x+22)*360*2/44;int y=14*uxl_sin(a)/256;y=y/ (1+ st/2)*(1+st/2);int yy=cy-y;if(x>-22)cv_line_t(px,py,cx+x,py,c,2),cv_line_t(cx+x,py,cx+x,yy,c,1);px=cx+x;py=yy;}}
    else if(kind==2){int n=2+v*5/127;for(int i=0;i<n;i++){int h=30-i*(26/n);cv_rect(cx-22+i*(44/n),cy+17-h,5,h>3?h:3,c);}}
    else{for(int i=0;i<5;i++){int on=(v*5/128)>=i;int w=40-i*8;cv_frame(cx-w/2,cy-17+i*6,w,6,on?c:T_MID);if(on)cv_rect(cx-w/2+1,cy-16+i*6,w-2,4,c);}}
}
static void rem_filter(unsigned hot,int show)
{
    pgd_t o;uxl_group_set(UXL_SPACE,uxl_view_at(UXL_SPACE,6));
    uxl_tg_t tg[4];uint32_t n=uxl_group(UXL_SPACE,uxl_view_at(UXL_SPACE,6),tg);(void)n;
    static const char *LB[4]={"FILTER","CRUSH","THROW","DEPTH"};static const int KD[4]={0,1,2,3};int v[4]={20,60,90,40};
    dr_head("SPACE",12,30,228);dr_chip(72,30,64,"FILTER",T_ACCENT,T_ACCENT,0);
    dr_chip(12,52,44,"2 BARS",T_ACCENT,T_ACCENT,0);
    cv_rect(62,48,166,18,T_SURF);for(int bb=0;bb<=2;bb++)cv_rect(62+bb*83,48,1,18,T_LINE);
    for(int i=0;i<6;i++){int x=62+DR_N[i]*166/360,y=62-(i*7)%14;cv_rect(x,y,10,3,T_ACCENT);}
    cv_rect(62+100*166/360,46,2,22,T_TEXT);
    for(int k=0;k<4;k++){int cx=36+k*56;uint16_t cc=hot==(unsigned)k?T_TEXT:T_ACCENT;cv_frame(cx-26,100,52,42,T_LINE);mini4(cx,KD[k],v[k],cc);
        uxl_b_text(cx,158,(show&&hot==(unsigned)k)?"50 %":LB[k],cc);uxl_b_key(cx,173,k,0);cv_frame(cx-23,145,46,11,cc);cv_rect(cx-21,147,v[k]*42/127,7,cc);}
}
static void rem_page2(int id,unsigned hot,int show)
{   /* 0 PHYS p1 | 1 SEM p1 | 2 HADES p1 | 3 DRONE p1 | 4 ENS p1 */
    static const struct{unsigned eng;const char *nm;const char *chip;}E[]={{9,"SOUND","EXCT"},{14,"SOUND","OSC"},{15,"SOUND","WAVE"},{16,"SOUND","FIELD"},{17,"SOUND","VOICE"}};
    pgd_t o;pg_get(UXL_SOUND,1,&o);
    dr_head(E[id].nm,12,30,228);dr_chip(72,30,52,E[id].chip,T_ACCENT,T_ACCENT,0);
    dr_chip(12,52,44,"2 BARS",T_ACCENT,T_ACCENT,0);
    cv_rect(62,48,166,18,T_SURF);for(int bb=0;bb<=2;bb++)cv_rect(62+bb*83,48,1,18,T_LINE);
    for(int i=0;i<6;i++){int x=62+DR_N[i]*166/360,y=62-(i*7)%14;cv_rect(x,y,10,3,T_ACCENT);}
    cv_rect(62+100*166/360,46,2,22,T_TEXT);
    cv_frame(8,SP0-4,106,SP1-SP0+8,T_LINE);cv_frame(124,SP0-4,108,SP1-SP0+8,T_LINE);
    unsigned *nv=o.nv;
    switch(id){
    case 0:{ /* PHYS: MODEL icons, ACC strike strength | BOW sustain hits, EXC exciter mix */
        for(int i=0;i<4;i++){int x=16+i*24,sel=(int)(nv[0]*4/128)==i;uint16_t c=sel?hc2(hot,0,0):T_MID;cv_frame(x,SP0+2,22,22,c);if(sel)cv_rect(x+1,SP0+3,20,20,T_RAISE);
            if(i==0)for(int j=0;j<4;j++)cv_rect(x+3+j*5,SP0+22-4*(4-j),3,4*(4-j),c);
            else if(i==1)cv_line_t(x+3,SP0+14,x+19,SP0+14,c,2);
            else if(i==2)uxl_ring(x+11,SP0+13,5,7,0,359,0,359,c,c);
            else {cv_line_t(x+3,SP0+8,x+19,SP0+8,c,1);cv_line_t(x+3,SP0+14,x+19,SP0+14,c,1);cv_line_t(x+3,SP0+20,x+19,SP0+20,c,2);}}
        cv_text(16,SP0+30,&AF_S,o.t[0],hc2(hot,0,0));
        {int h=4+(int)nv[1]*28/127;cv_rect(20,SP1-4-h,6,h,hc2(hot,1,1));for(int i=0;i<10;i++){int dh=h*(10-i)/10;cv_rect(28+i*8,SP1-4-dh,4,dh>1?dh:1,hc2(hot,1,1));}}
        {uint32_t r=99;int cnt=(int)nv[2]*18/127;for(int i=0;i<cnt;i++){r=r*1103515245u+12345u;cv_rect(132+(int)((r>>8)%88),SP0+4+(int)((r>>20)%26),4,4,hc2(hot,2,2));}cv_rect(130,SP0+36,92,1,T_LINE);}
        {int a=4+(int)nv[3]*30/127;cv_rect(140,SP1-6-a,14,a,hc2(hot,3,3));cv_rect(180,SP1-6-(34-a>0?34-a:2),14,34-a>0?34-a:2,T_MID);}
        break;}
    case 1:{ /* SEM: OSC1 OSC2 waves, DTN, MIX */
        wave_glyph(14,44,SP0+14,9,(int)nv[0]*4/128,hc2(hot,0,0));wave_glyph(62,44,SP0+14,9,(int)nv[1]*4/128,hc2(hot,1,1));
        {int d=1+(int)nv[2]*14/50;cv_rect(61-d,SP1-22,3,18,hc2(hot,2,2));cv_rect(60+d,SP1-22,3,18,hc2(hot,2,2));}
        {int h1=3+(127-(int)nv[3])*26/127,h2=3+(int)nv[3]*26/127;cv_rect(150,SP0+30-h1,16,h1,hc2(hot,3,3));cv_rect(190,SP0+30-h2,16,h2,hc2(hot,3,3));}
        break;}
    case 2:{ /* HADES: WAVE, PW | SUB1 SUB2 */
        wave_glyph(14,92,SP0+12,9,(int)nv[0]*3/128+0,hc2(hot,0,0));
        {int duty=6+(int)nv[1]*40/127;uint16_t c=hc2(hot,1,1);int y1=SP1-26,y2=SP1-10,x=16;for(int rep=0;rep<2;rep++){cv_rect(x,y1,duty,2,c);cv_rect(x,y1,2,16,c);cv_rect(x+duty,y1,2,16,c);cv_rect(x+duty,y2+4,46-duty,2,c);x+=46;}}
        {int a1=3+(int)nv[2]*22/127,a2=3+(int)nv[3]*22/127;uint16_t c1=hc2(hot,2,2),c2=hc2(hot,3,3);for(int i=0;i<4;i++)cv_rect(132+i*22,SP0+4,10,a1,c1);for(int i=0;i<2;i++)cv_rect(132+i*44,SP0+34,22,a2,c2);}
        break;}
    case 3:{ /* DRONE: SPREAD DETUNE | TOPO RATE */
        {int sp=2+(int)nv[0]*40/127;for(int i=-2;i<=2;i++)cv_rect(61+i*sp/2,SP0+6,5,5,hc2(hot,0,0));cv_rect(12,SP0+14,98,1,T_LINE);}
        {int d=1+(int)nv[1]*18/127;for(int i=0;i<3;i++){cv_rect(40+i*20-d*(i-1),SP1-24,3,18,hc2(hot,1,1));}}
        {int rk=(int)nv[2]*6/128;for(int i=0;i<4;i++){int a=i*90,x=178+(30*uxl_sin(a))/256,y=SP0+18-(14*uxl_sin(a+90))/256;cv_rect(x-3,y-3,7,7,hc2(hot,2,2));}
         int lk[6][4]={{1,0,0,0},{1,1,1,0},{1,1,1,1},{0,1,0,1},{1,0,1,0},{1,1,0,1}};(void)lk;
         for(int i=0;i<4;i++){int j=(i+1)%4;if(rk>=1||i<2){int a=i*90,b=j*90;cv_line_t(178+(30*uxl_sin(a))/256,SP0+18-(14*uxl_sin(a+90))/256,178+(30*uxl_sin(b))/256,SP0+18-(14*uxl_sin(b+90))/256,hc2(hot,2,2),1);}}}
        {int per=40-(int)nv[3]*30/127;for(int x=134;x<224;x+=per)cv_rect(x,SP1-18,3,14,hc2(hot,3,3));}
        break;}
    default:{ /* ENS: REG DRIFT | RATE TEXT */
        {int w=8+(int)nv[0]*70/127;cv_rect(14,SP0+10,92,12,T_RAISE);cv_rect(14+(92-w)/2,SP0+10,w,12,hc2(hot,0,0));}
        {int amp=2+(int)nv[1]*10/127,py=SP1-18,px=14;for(int x=14;x<=106;x+=3){int y=SP1-18+amp*uxl_sin(x*5)/256;if(x>14)cv_line_t(px,py,x,y,hc2(hot,1,1),2);px=x;py=y;}}
        {int cyc=1+(int)nv[2]*5/127;int px=132,py=SP0+18;for(int x=132;x<=224;x+=2){int y=SP0+18-12*uxl_sin((x-132)*360*cyc/92)/256;if(x>132)cv_line_t(px,py,x,y,hc2(hot,2,2),2);px=x;py=y;}}
        {uint32_t r=5;int cnt=4+(int)nv[3]*30/127;for(int i=0;i<cnt;i++){r=r*1103515245u+12345u;cv_rect(132+(int)((r>>8)%88),SP0+40+(int)((r>>20)%24),2,2,hc2(hot,3,3));}}
        break;}
    }
    pg_foot(&o,hot,show,1);
}
static void rem_rec(unsigned hot,int show)
{
    static const char *LEN[6]={"1","2","4","8","16","32"};static const char *Q[6]={"OFF","1/16","1/8","1/4","1/2","1/1"};
    dr_head("REC",12,30,228);dr_chip(72,30,64,"LOOP T1",T_ACCENT,T_ACCENT,0);
    dr_chip(12,52,44,"2 BARS",T_ACCENT,T_ACCENT,0);
    cv_rect(62,48,166,18,T_SURF);for(int bb=0;bb<=2;bb++)cv_rect(62+bb*83,48,1,18,T_LINE);
    for(int i=0;i<6;i++){int x=62+DR_N[i]*166/360,y=62-(i*7)%14;cv_rect(x,y,10,3,T_ACCENT);}
    cv_rect(62+100*166/360,46,2,22,T_TEXT);
    int ln=1,qn=2;
    for(int i=0;i<6;i++){int x=14+i*36;uint16_t c=hot==0?T_TEXT:T_ACCENT;cv_frame(x,78,34,26,i==ln?c:T_MID);if(i==ln)cv_rect(x+1,79,32,24,c);
        cv_text_on(x+(34-text_w(&AF_M,LEN[i]))/2,78+CAP_IN(M,26),&AF_M,LEN[i],i==ln?T_INK:T_TEXT,i==ln?c:T_BG);}
    for(int i=0;i<6;i++){int x=14+i*36;uint16_t c=hot==1?T_TEXT:T_ACCENT;cv_frame(x,110,34,24,i==qn?c:T_MID);if(i==qn)cv_rect(x+1,111,32,22,c);
        cv_text_on(x+(34-text_w(&AF_S,Q[i]))/2,110+CAP_IN(S,24),&AF_S,Q[i],i==qn?T_INK:T_TEXT,i==qn?c:T_BG);}
    const char *nmz[2]={"LENGTH","QUANT"};
    for(int k=0;k<2;k++){int cx=36+k*56;uxl_b_text(cx,158,nmz[k],hot==(unsigned)k?T_TEXT:T_ACCENT);uxl_b_key(cx,173,k,0);}
    dr_chip(150,150,78,"NEXT LOOP",T_ACCENT,T_ACCENT,0);
}
static void rem_drafts(const char *dir)
{
    static const char *nm[]={"phys2","sem2","hades2","drone2","ens2"};
    for(int st=0;st<2;st++){
        ctx();song.g[G_RTYPE]=3;uxl.area=UXL_SPACE;ui.force=1;uxl_draw_play();lcd_sync();
        unsigned hot=st?1u:255u;
        cv_begin(240,120,T_BG);cv_bg=T_BG;cv_oy=-28;uxl_y0=28;rem_filter(hot,st);cv_oy=0;cv_blit(0,28);
        cv_begin(240,52,T_BG);cv_bg=T_BG;cv_oy=-148;uxl_y0=148;rem_filter(hot,st);cv_oy=0;cv_blit(0,148);
        lcd_sync();char n[48];snprintf(n,sizeof n,"rem_filter_%d",st);dumpf(dir,n);
        ctx();uxl.area=UXL_SOUND;ui.force=1;uxl_draw_play();lcd_sync();
        cv_begin(240,120,T_BG);cv_bg=T_BG;cv_oy=-28;uxl_y0=28;rem_rec(hot,st);cv_oy=0;cv_blit(0,28);
        cv_begin(240,52,T_BG);cv_bg=T_BG;cv_oy=-148;uxl_y0=148;rem_rec(hot,st);cv_oy=0;cv_blit(0,148);
        lcd_sync();snprintf(n,sizeof n,"rem_rec_%d",st);dumpf(dir,n);
    }
    static const unsigned EI[]={9,14,15,16,17};
    for(int id=0;id<5;id++)for(int st=0;st<2;st++){
        ctx();uxl.area=UXL_SOUND;TSEL->eng_req=EI[id];uxl_group_set(UXL_SOUND,uxl_view_at(UXL_SOUND,1));ui.force=1;uxl_draw_play();lcd_sync();
        unsigned hot=st?1u:255u;
        cv_begin(240,120,T_BG);cv_bg=T_BG;cv_oy=-28;uxl_y0=28;rem_page2(id,hot,st);cv_oy=0;cv_blit(0,28);
        cv_begin(240,52,T_BG);cv_bg=T_BG;cv_oy=-148;uxl_y0=148;rem_page2(id,hot,st);cv_oy=0;cv_blit(0,148);
        lcd_sync();char n[48];snprintf(n,sizeof n,"rem_%s_%d",nm[id],st);dumpf(dir,n);
    }
}

static void build_drafts(const char *dir)
{
    /* set 1 = all pages, set 2 = pages 1 and 3 only */
    static const struct{int set,page,memb;const char *n;}C[]={{0,1,0x7,"b_set1_p2"},{1,1,0x5,"b_set2_p2"},{1,2,0x5,"b_set2_p3"}};
    for(int i=0;i<3;i++){
        ctx();TSEL->eng_req=0;uxl.area=UXL_SOUND;ui.force=1;uxl_draw_play();lcd_sync();
        g_build=1;g_pinmask=C[i].memb;
        int id=C[i].page==2?1:0;(void)id;
        cv_begin(240,28,T_BG);cv_bg=T_BG;cv_oy=0;uxl_y0=0;build_header(C[i].set);cv_blit(0,0);
        cv_begin(240,120,T_BG);cv_bg=T_BG;cv_oy=-28;uxl_y0=28;pg_body(C[i].page==2?1:0,255,0);cv_oy=0;cv_blit(0,28);
        cv_begin(240,52,T_BG);cv_bg=T_BG;cv_oy=-148;uxl_y0=148;pg_body(C[i].page==2?1:0,255,0);cv_oy=0;cv_blit(0,148);
        cv_begin(240,32,T_BG);cv_bg=T_BG;cv_oy=-198;uxl_y0=198;build_tabs(C[i].page,C[i].memb);cv_oy=0;cv_blit(0,198);
        lcd_sync();dumpf(dir,C[i].n);
        g_build=0;
    }
    ctx();TSEL->eng_req=0;uxl.area=UXL_SOUND;ui.force=1;uxl_draw_play();lcd_sync();
    cv_begin(240,28,T_BG);cv_bg=T_BG;cv_oy=0;uxl_y0=0;play_header(1);cv_blit(0,0);
    lcd_sync();dumpf(dir,"b_play_hdr");
}

/* Small set of real LCD frames for the BUILD tabs and both headers. */
static void build_real(const char *dir)
{
    static const char *const pages[] = {"CHORUS", "FX", "EDIT 1", "EDIT 2"};
    pls_t saved = play_sets;
    for (unsigned set = 0; set < 2; set++) {
        for (unsigned i = 0; i < NELEM(pages); i++) {
            ctx();
            song.g[G_RTYPE] = FX_DELAY;
            TSEL->eng_req = 0;
            uxl.play = 0;
            pls_select(&play_sets, set);
            uint32_t page = 0;
            while (page < NPAGES && !str_eq(PAGES[page].title, pages[i])) page++;
            if (page == NPAGES) continue;
            ui.page = (uint8_t)page;
            ui.force = 1;
            ui_draw();
            lcd_sync();
            char name[32];
            snprintf(name, sizeof name, "build_real_s%u_p%u", set + 1, i);
            dumpf(dir, name);
        }
    }
    ctx();
    uxl.area = UXL_SOUND;
    ui.force = 1;
    uxl_draw_play();
    lcd_sync();
    dumpf(dir, "play_real_set2");

    /* Proposed footer on the GLO map. This mock is not wired to input. */
    uxl.play = 0;
    ui.layer = LAYER_GLO;
    ui.force = 1;
    ui_draw();
    lcd_sync();
    cv_begin(240, 18, T_BG);
    uxl_text_c(120, 2, &AF_S, "PIN PAGE", T_THEME);
    cv_blit(0, 184);
    lcd_sync();
    dumpf(dir, "build_pin_footer_draft");
    ui.layer = 0;
    play_sets = saved;
    ctx();
}

/* ---------- LEVELS screen with the set choice (draft) ---------- */
static void levels_new(int set)
{
    int32_t r;
    cv_rrect(4,3,50,19,5,T_ACCENT,T_BG);cv_text_on(11,4,&AF_M,"PLAY",T_INK,T_ACCENT);
    cv_text(64,5,&AF_M,"TWO LEVELS",T_TEXT);
    cv_rrect(4,28,232,38,8,T_SURF,T_BG);
    cv_rrect(12,32,50,19,5,T_ACCENT,T_SURF);cv_text_on(19,33,&AF_M,"PLAY",T_INK,T_ACCENT);
    cv_text(72,33,&AF_M,"YOU ARE HERE",T_ACCENT);cv_text(12,52,&AF_S,"PERFORM: ARCS, LOOPS, EFFECTS",T_MID);
    cv_rrect(4,69,232,38,8,T_SURF,T_BG);
    cv_rrect(12,73,70,19,5,T_TEXT,T_SURF);
    for(r=0;r<12;r++){int32_t hw=(r*6)/11;cv_rect(21-hw,75+r,2*hw+1,1,T_THEME);}
    cv_rect(21,79,1,4,T_INK);cv_rect(21,84,1,1,T_INK);
    cv_text_on(30,74,&AF_M,"BUILD",T_INK,T_TEXT);cv_text(92,74,&AF_M,"MAKE AND SAVE",T_TEXT);
    cv_text(12,93,&AF_S,"SOUNDS, PAGES, PROJECTS",T_MID);
    /* new: the four sets of pages shown in PLAY */
    cv_rrect(4,108,232,68,8,T_SURF,T_BG);
    cv_text(12,111,&AF_S,"PAGES IN PLAY",T_MID);
    for(int i=0;i<4;i++){int cx=36+i*56;char n[2]={(char)('1'+i),0};
        if(i==set){cv_rrect(cx-23,131,46,24,5,T_THEME,T_SURF);cv_text_on(cx-text_w(&AF_M,n)/2,131+CAP_IN(M,24),&AF_M,n,T_INK,T_THEME);}
        else{cv_frame(cx-23,131,46,24,T_MID);cv_text_on(cx-text_w(&AF_M,n)/2,131+CAP_IN(M,24),&AF_M,n,T_TEXT,T_SURF);}
        uxl_b_key(cx,160,i,1);}
    uxl_hold_pill(180,28,"HOLD 1 SECOND");
    uxl_text_c(120,212,&AF_S,"SWITCHES BUILD AND PLAY",T_TEXT);
    uxl_text_c(120,223,&AF_S,"K1-K4 PICK A SET  ANY KEY CLOSES",T_DIM);
}
static void levels_drafts(const char *dir)
{
    for(int set=0;set<2;set++){
        ctx();uxl.area=UXL_SOUND;ui.force=1;uxl_draw_play();lcd_sync();
        cv_begin(240,120,T_BG);cv_bg=T_BG;cv_oy=0;uxl_y0=0;levels_new(set);cv_oy=0;cv_blit(0,0);
        cv_begin(240,120,T_BG);cv_bg=T_BG;cv_oy=-120;uxl_y0=120;levels_new(set);cv_oy=0;cv_blit(0,120);
        lcd_sync();char n[48];snprintf(n,sizeof n,"levels_set%d",set+1);dumpf(dir,n);
    }
    ctx();uxl.area=UXL_SOUND;uxl.lvl=1;uxl.lvl_t=fm1_ms;ui.force=1;uxl_draw_play();lcd_sync();dumpf(dir,"levels_now");uxl.lvl=0;
}
typedef void (*var_fn)(const uxl_lfo_snap_t*,unsigned,int);
static void render(const char *dir,const char *name,var_fn f,const uxl_lfo_snap_t *v,unsigned hot,int sync)
{
    cv_begin(240,120,T_BG);cv_bg=T_BG;cv_oy=-28;uxl_y0=28;f(v,hot,sync);uxl_b_rails_paint();cv_oy=0;cv_blit(0,28);
    cv_begin(240,52,T_BG);cv_bg=T_BG;cv_oy=-148;uxl_y0=148;f(v,hot,sync);uxl_b_rails_paint();cv_oy=0;cv_blit(0,148);
    lcd_sync();dumpf(dir,name);
}
static void elastic_live_frames(const char *dir)
{
    ctx();
    TSEL->engine = TSEL->eng_req = 0;
    uxl.area = UXL_SOUND; uxl_group_set(UXL_SOUND, 0);
    TSEL->p[P_E4] = 64;
    hp_el1.on = 0; uxl_el_arm_toggle();
    web_enc(EN_K1, 8); ui_input();
    int slot = uxl_el_slot_of(song.sel, P_E4);
    if (slot < 0) return;
    for (unsigned state = 0; state < 3; state++) {
        hp_er_track[song.sel].spring[slot].x = state == 0 ? 16 * 256 : state == 1 ? -16 * 256 : 0;
        uxl.area = UXL_SOUND; uxl_group_set(UXL_SOUND, 0); uxl.hot_t = 0;
        ui.force = 1; uxl_draw_play(); lcd_sync();
        char name[48]; snprintf(name, sizeof name, "spring_column_%u", state); dumpf(dir, name);
        uxl.area = UXL_MOVE; uxl_group_set(UXL_MOVE, 3);
        ui.force = 1; uxl_draw_play(); lcd_sync();
        snprintf(name, sizeof name, "spring_activity_%u", state); dumpf(dir, name);
    }
    hp_el1.on = 0; ctx();
}
static void complete_page_frames(const char *dir)
{
    pls_t saved = play_sets;
    ctx(); memset(&play_sets, 0, sizeof play_sets);
    TSEL->engine = TSEL->eng_req = ENGI_HADES;
    uxl.area = UXL_SOUND;
    for (unsigned pos = 0; pos < uxl_view_ng(UXL_SOUND); pos++) {
        uxl_group_set(UXL_SOUND, uxl_view_at(UXL_SOUND, pos));
        ui.force = 1; uxl_draw_play(); lcd_sync();
        char name[48]; snprintf(name, sizeof name, "all_hades_%02u", pos); dumpf(dir, name);
    }
    ctx(); memset(&play_sets, 0, sizeof play_sets); song.g[G_RTYPE] = FX_DELAY;
    uxl.area = UXL_SPACE;
    uxl_group_set(UXL_SPACE, uxl_shared_group_for_id(UXL_SPACE, UXL_SHARED_HALL));
    const unsigned values[][3] = {{16,16,16},{112,16,112},{112,112,112}};
    for (unsigned state = 0; state < 3u; state++) {
        for (unsigned k = 0; k < 3u; k++) {
            unsigned id; uxl_reverb_binding(k, &id); fx_arch_set(id, 0, values[state][k]);
        }
        ui.force = 1; uxl_draw_play(); lcd_sync();
        char name[48]; snprintf(name, sizeof name, "reverb_graphic_%u", state); dumpf(dir, name);
    }
    play_sets = saved; ctx();
}
int main(int argc,char **argv)
{
    const char *dir=argc>1?argv[1]:".";
    web_nor_erase();web_boot();for(unsigned k=0;k<1200;k++)web_render(44);
    seq_stop();project_init_runtime();memset(&uxl,0,sizeof uxl);hp_el1.on=0;
    palette_set(2);ux.style=ST_FLAT;
    ctx();uxl.area=UXL_MOVE;uxl_group_set(UXL_MOVE,uxl_view_at(UXL_MOVE,0));
    TSEL->p[P_LRATE]=70;TSEL->p[P_LD_PIT]=40;TSEL->p[P_LD_FLT]=-30;TSEL->p[P_LD_AMP]=90;
    ui.force=1;uxl_draw_play();lcd_sync();ui.force=1;uxl_draw_play();lcd_sync();
    assert(uxl_chorus_frame_on==11u);
    uxl_lfo_snap_t s;memcpy(&s,&uxl_chorus_frame,sizeof s);
    dumpf(dir,"before_live");
    g_show_value=0;
    for(unsigned st=0;st<3;st++){
        uxl_lfo_snap_t t=s;int sync=st==1;t.sync=sync?1:0;
        unsigned hot=st==2?1u:255u;
        char n[64];
        ctx();ui.force=1;uxl_draw_play();lcd_sync();
        snprintf(n,sizeof n,"A_state%u",st);render(dir,n,var_a,&t,hot,sync);
        ctx();ui.force=1;uxl_draw_play();lcd_sync();
        snprintf(n,sizeof n,"B_state%u",st);render(dir,n,var_b,&t,hot,sync);
    }
    /* A with the value shown while turning: K1 RATE, K2 PIT, K3 FLT, K4 AMP */
    g_show_value=1;
    for(unsigned k=0;k<4u;k++){
        char n[64];ctx();ui.force=1;uxl_draw_play();lcd_sync();
        snprintf(n,sizeof n,"A_turn_K%u",k+1);render(dir,n,var_a,&s,k,0);
    }
    env_mod_drafts(dir);
    real_lfo_pages(dir);
    ring_pages(dir);
    strip_real(dir);
    engines_real(dir);
    actions_real(dir);
    space_kb_draft(dir);
    ring_cols_draft(dir);
    rem_drafts(dir);
    build_drafts(dir);
    build_real(dir);
    elastic_live_frames(dir);
    complete_page_frames(dir);
    levels_drafts(dir);
    pg_drafts(dir);
    sp_drafts(dir);
    hold_colours(dir);
    eng_drafts(dir);
    phys_drafts(dir);
    cap_concepts(dir);
    glyph_drafts(dir);
    big_drafts(dir);
    region_texture_drafts(dir);
    region_texture_v2(dir);
    printf("variants written to %s\n",dir);
    return 0;
}
