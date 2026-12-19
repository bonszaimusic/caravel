/* SPDX-License-Identifier: GPL-3.0-only */
/* SPACE PLAY B, SHIMMER-off profile. All positions are configured settings,
 * not audio meters. BUILD and other profiles keep the existing painters.
 * The two PCM DMA strips remain at their original coordinates. */
/* Content band x8..231: x0..7 and x232..239 belong to the track rails (#90). */
enum { UXL_B_W=56, UXL_B_X0=8, UXL_B_X1=231, UXL_B_MAP_END=66 };
static void uxl_b_text(int x,int y,const char *s,uint16_t c)
{
    cv_text(x-text_w(&AF_M,s)/2,y,&AF_M,s,c);
}
/* THROW is 54 px in AF_M: it touches the 54 px focus contour. */
static const char *uxl_b_short(const char *s){return !strcmp(s,"THROW")?"THRW":s;}
static uint16_t uxl_b_label(uint16_t c){return c;}
static void uxl_b_key(int x,int y,unsigned k,int global)
{
    char s[3]={'K',(char)('1'+k),0};
    uint16_t c=global?T_THEME:T_ACCENT;
    cv_rrect(x-14,y,28,17,3,c,T_BG);
    cv_text_on(x-text_w(&AF_M,s)/2,y+CAP_IN(M,17),&AF_M,s,T_INK,c);
    /* Scope remains distinguishable even when palette colours coincide. */
    cv_rect(x-20,y+5,3,7,c);
    if(global)cv_rect(x-25,y+5,3,7,c);
}
static int uxl_b_pos(int y,int h,unsigned val)
{
    return y+h-1-(int)(((val>127u?127u:val)*(unsigned)(h-2)+126u)/127u);
}
/* x is centre, y is top, h is gauge height. neutral=-1 for unipolar.
 * blocked is distinct from zero; live=255 means no spring annotation. */
static void uxl_b_gauge(int x,int y,int h,unsigned val,int neutral,
                         unsigned live,int blocked,uint16_t c)
{
    int p=uxl_b_pos(y,h,val), z=neutral<0?y+h-1:uxl_b_pos(y,h,(unsigned)neutral);
    int top=p<z?p:z, bot=p>z?p:z;
    cv_frame(x-16,y,32,h,T_MID);
    if(p!=z)cv_rect(x-15,top,30,bot-top,c);
    if(neutral>=0)cv_rect(x-15,z,30,1,T_MID);
    if(p!=z){
        int cap=bot-top<2?bot-top:2;
        cv_rect(x-15,p<z?top:bot-cap,30,cap,T_TEXT);
    }
    if(live<=127u)cv_frame(x-20,clamp(uxl_b_pos(y,h,live)-2,y,y+h-5),40,5,T_TEXT);
    if(blocked){
        /* Two-tone cross: T_TEXT alone vanishes on the fill in palettes whose
         * text, theme and accent coincide (MONO). */
        cv_line(x-14,y+3,x+12,y+h-4,T_BG);
        cv_line(x+12,y+3,x-14,y+h-4,T_BG);
        cv_line(x-13,y+3,x+13,y+h-4,T_TEXT);
        cv_line(x+13,y+3,x-13,y+h-4,T_TEXT);
    }
}
static void uxl_b_column(int x,int y,int h,unsigned k,unsigned val,int neutral,
    const char *name,const char *choice,int global,unsigned hot,unsigned marked,
    unsigned eligible,unsigned interact,unsigned live,int blocked)
{
    uint16_t c=global?T_THEME:T_ACCENT;
    if(hot==k)cv_frame(x-27,y-2,54,h+36,T_TEXT);
    uxl_b_gauge(x,y,h,val,neutral,live,blocked,c);
    uxl_b_text(x,y+h+1,name,uxl_b_label(c));
    uxl_b_key(x,y+h+16,k,global);
    if((eligible&(1u<<k))&&(interact||(marked&(1u<<k)))){
        if(marked&(1u<<k))cv_rect(x+19,y+h+22,5,5,c);
        else cv_frame(x+19,y+h+22,5,5,T_TEXT);
    }
    if(choice)uxl_b_text(x,y-18,choice,T_TEXT);
}
static void uxl_b_node(int x,int y,int w,int focus,uint16_t c)
{
    cv_rect(x,y-3,w,7,T_BG);
    cv_frame(x,y-3,w,7,focus?T_TEXT:c);
    if(focus)cv_frame(x+2,y-2,w-4,5,T_TEXT);
}
#if CARAVEL_TRACK_RAILS && defined(CARAVEL_STASIS_SCOPE_V6) && CARAVEL_STASIS_SCOPE_V6
#define UXL_B_RAILS 1
/* Track activity rails (#90, variant A): T1/T2 at x0..7, T3/T4 at x232..239,
 * below the minimap (y68..196). Per track one 3x3 point with a 4 px tail at the
 * pitch of its latest accepted note (fixed scale, ~1 px per note), plus a
 * one-pixel glint beside it. A new note is an impulse (100/60/30 % over 3 ticks
 * of 64 ms). While a voice of the track is gated (key held) the point stays and
 * breathes slowly: 4 levels (55/70/85/100 %), 24 ticks (~1.5 s) per cycle, the
 * glint runs down the tail every 3 ticks, each track offset so they do not
 * blink together. After release it fades out. Four distinct palette colours
 * (owner request 2026-12-01; position tells the track apart in MONO).
 * State: last_ms, shown pitch, impulse phase (2 bit), held bit, breath level
 * and glint step (2 bit each) per track, pulse clock. */
enum { UXL_B_RAIL_Y0=68, UXL_B_RAIL_Y1=196, UXL_B_RAIL_MS=64, UXL_B_RAIL_CYCLE=24, UXL_B_RAIL_H=11, UXL_B_RAIL_W=4 };   /* window: 3 px point + 8 px tail */
/* Pitch uses seven bits; store the held flag in the otherwise unused high bit. */
static struct { uint32_t last_ms; uint8_t note[NTRK]; uint8_t phase, lv, sp, pc; } uxl_rail;
static unsigned uxl_rail_pitch(unsigned t){return uxl_rail.note[t]&0x7Fu;}
static unsigned uxl_rail_held(unsigned t){return uxl_rail.note[t]>>7;}
static void uxl_rail_note(unsigned t,unsigned p,unsigned held){uxl_rail.note[t]=(uint8_t)((p&0x7Fu)|((held&1u)<<7));}
/* window origin x, point column in the window, lane column, glint column */
static const struct { int16_t wx; uint8_t dot, lane, glint; } UXL_RAIL_G[NTRK]={{0,0,1,3},{4,1,2,0},{232,0,1,3},{236,1,2,0}};
static int uxl_rail_x(unsigned t){return UXL_RAIL_G[t&3u].wx+UXL_RAIL_G[t&3u].lane;}
/* centre of the point; its tail needs eight more rows inside the band */
static int uxl_rail_y(unsigned pitch){return UXL_B_RAIL_Y1-9-(int)(((pitch>127u?127u:pitch)*(UXL_B_RAIL_Y1-UXL_B_RAIL_Y0-10))/127u);}
static unsigned uxl_rail_ph(unsigned t){return (uxl_rail.phase>>(2u*t))&3u;}
static void uxl_rail_set(unsigned t,unsigned ph){uxl_rail.phase=(uint8_t)((uxl_rail.phase&~(3u<<(2u*t)))|(ph<<(2u*t)));}
static unsigned uxl_rail_lv(unsigned t){return (uxl_rail.lv>>(2u*t))&3u;}
static void uxl_rail_setlv(unsigned t,unsigned v){uxl_rail.lv=(uint8_t)((uxl_rail.lv&~(3u<<(2u*t)))|(v<<(2u*t)));}
static unsigned uxl_rail_sp(unsigned t){return (uxl_rail.sp>>(2u*t))&3u;}
static void uxl_rail_setsp(unsigned t,unsigned v){uxl_rail.sp=(uint8_t)((uxl_rail.sp&~(3u<<(2u*t)))|(v<<(2u*t)));}
static unsigned uxl_rail_breath(unsigned clock,unsigned t){unsigned i=(clock+5u*t)%UXL_B_RAIL_CYCLE;return i<12u?i/3u:(23u-i)/3u;}
static unsigned uxl_rail_spark(unsigned clock,unsigned t){return ((clock+5u*t)/3u)&3u;}
/* Both breath and spark repeat after 24 ticks; uint8_t wrap does not. */
static void uxl_rail_advance(void){if(++uxl_rail.pc==UXL_B_RAIL_CYCLE)uxl_rail.pc=0;}
static uint16_t uxl_rail_base(unsigned t)
{
    switch(t&3u){
    case 0: return T_ACCENT;                          /* cyan family */
    case 1: return T_TEXT;                            /* white */
    case 2: return T_THEME;                           /* warm */
    default: return ux_mix(T_ACCENT,T_THEME,50);      /* between */
    }
}
static uint16_t uxl_rail_col(unsigned t,unsigned pct){return ux_mix(T_BG,uxl_rail_base(t),pct);}
static unsigned uxl_rail_pct(unsigned t)
{
    static const uint8_t held[4]={55,70,85,100};
    if(uxl_rail_held(t))return held[uxl_rail_lv(t)];
    return uxl_rail_ph(t)>=3u?100u:uxl_rail_ph(t)==2u?60u:30u;
}
/* Comet: the tail is 8 rows, 100 % to 14 %, brightness taken from the point's 100 % (not from its breath level) so it stays
 * visible; the first four rows have fins (3 px wide). The glint is a bright 1x3 streak in a lightened track colour. Two of them run
 * down the tail every 3 ticks while the key is held; a new note starts with one at the top. */
static unsigned uxl_rail_tail_pct(unsigned k,unsigned pct)
{
    static const uint8_t tail[8]={100,82,66,52,40,30,22,14};
    return tail[k]*(70u+30u*pct/100u)/100u;
}
static uint16_t uxl_rail_glint_col(unsigned t){return ux_mix(uxl_rail_base(t),T_TEXT,80);}
static int uxl_rail_glint_row(unsigned sp){static const uint8_t r[4]={0,3,6,8};return r[sp&3u];}   /* rows below the window top */
static int uxl_rail_glint_on(unsigned t){return uxl_rail_held(t)||uxl_rail_ph(t)>=3u;}
static void uxl_rail_shape(int ox,int oy,unsigned t)
{
    unsigned pct=uxl_rail_pct(t),sp=uxl_rail_held(t)?uxl_rail_sp(t):0u;
    int d=UXL_RAIL_G[t].dot,l=UXL_RAIL_G[t].lane,g=UXL_RAIL_G[t].glint;
    cv_rect(ox+d,oy,3,3,uxl_rail_col(t,pct));
    for(unsigned k=0;k<8u;k++)cv_rect(ox+l,oy+3+(int)k,1,1,uxl_rail_col(t,uxl_rail_tail_pct(k,pct)));
    for(unsigned k=0;k<4u;k++){                                                  /* fins on the first four rows */
        cv_rect(ox+l-1,oy+3+(int)k,1,1,uxl_rail_col(t,uxl_rail_tail_pct(k,pct)/2u));
        cv_rect(ox+l+1,oy+3+(int)k,1,1,uxl_rail_col(t,uxl_rail_tail_pct(k,pct)/2u));
    }
    if(uxl_rail_glint_on(t)){                                                     /* two streaks, half a cycle apart */
        cv_rect(ox+g,oy+uxl_rail_glint_row(sp),1,3,uxl_rail_glint_col(t));
        if(uxl_rail_held(t))cv_rect(ox+g,oy+uxl_rail_glint_row(sp+2u),1,3,uxl_rail_glint_col(t));
    }
}
/* Pages that keep x0..7/232..239 free. PLAY: SPACE and all ring pages (corner labels
 * inset by UXL_RING_INSET) and the shared compact bodies. BUILD: the shared compact
 * body on every BUILD ring page, compact body, SAVE family and MIXER (the FX pages use
 * the B painters like PLAY). Only BUILD's old card pages (MACRO, STEP, DETAIL, AUTOMATION,
 * RANDOM, JOURNEY, SPRING(S), PAIR) are not redrawn: no lanes, full width. */
static int uxl_rails_page(void)
{
    unsigned f=uxl_chorus_frame_on;
    if(uxl.lvl||uxl.cap_view||uxl.pv)return 0;
    if (uxl.play && uxl_group_now() >= UXL_EXTRA_BASE &&
        (cur_page()->graph == GR_EVENTS || cur_page()->graph == GR_PAIR)) return 0;
    if(uxl.play)return f==0u||(f>=1u&&f<=18u);
    return f<=20u;   /* every BUILD ring/compact page keeps the columns free; legacy card pages draw no lanes */
}
static void uxl_b_rails_paint(void)
{
    for(unsigned t=0;t<NTRK;t++){
        cv_rect(uxl_rail_x(t),UXL_B_RAIL_Y0,1,UXL_B_RAIL_Y1-UXL_B_RAIL_Y0,T_LINE);
        if(uxl_rail_ph(t))uxl_rail_shape(UXL_RAIL_G[t].wx,uxl_rail_y(uxl_rail_pitch(t))-1,t);
    }
}
#ifdef UXL_RAIL_STATS                  /* test only: LCD windows and RGB565 payload bytes sent by the rails tick */
static uint32_t uxl_rail_stat_blits,uxl_rail_stat_bytes;
#endif
static void uxl_rail_blit(unsigned t,unsigned pitch,int draw)
{
#ifdef UXL_RAIL_STATS
    uxl_rail_stat_blits++;uxl_rail_stat_bytes+=UXL_B_RAIL_W*UXL_B_RAIL_H*2u;
#endif
    int y=uxl_rail_y(pitch);
    cv_begin(UXL_B_RAIL_W,UXL_B_RAIL_H,T_BG);cv_bg=T_BG;cv_oy=0;
    if(draw)uxl_rail_shape(0,0,t);else cv_rect(UXL_RAIL_G[t].lane,0,1,UXL_B_RAIL_H,T_LINE);
    cv_blit((uint32_t)UXL_RAIL_G[t].wx,(uint32_t)(y-1));
}
/* Called when the page is unchanged. Consumes the mailboxes at most every 64 ms,
 * repaints only the changed windows (4x7 px), never blocks on a busy LCD transfer. */
static void uxl_b_rails_tick(void)
{
    /* HELP and messages only use the footer rows, never the rails: no guard on them. */
    if(!uxl_rails_page()||ui.menu||ui.confirm)return;
    uint32_t el=fm1_ms-uxl_rail.last_ms;
    if(el<UXL_B_RAIL_MS)return;
    if(el>1000u){                      /* hidden for a while (a slow frame is not "hidden"): nothing stale survives */
        for(unsigned t=0;t<NTRK;t++)trk_act_mark[t]=0;
        if(uxl_rail.phase){
            uxl_rail.phase=0;
            for(unsigned t=0;t<NTRK;t++)uxl_rail_note(t,uxl_rail_pitch(t),0);
            uxl.sig=~uxl.sig;ui.graph_sig=~ui.graph_sig;   /* repaint cleanly next frame (PLAY / BUILD) */
        }
        uxl_rail.last_ms=fm1_ms;return;
    }
    unsigned steps=el>=128u?2u:1u;
    uint8_t m[NTRK],held[NTRK];
    int any=0;
    for(unsigned t=0;t<NTRK;t++){
        uint32_t g=0;
        m[t]=trk_act_mark[t];
        for(unsigned i=0;i<NVOICE;i++)g|=trk[t].v[i].gate;   /* read only: the gate the engine already keeps */
        held[t]=g!=0u;
        any|=m[t]||uxl_rail_ph(t);
    }
    if(!any){uxl_rail.last_ms=fm1_ms;return;}
    if(!lcd_scope_ready())return;
    {   /* read and clear under the IRQ guard: a note accepted from the audio side after this point stays for the next tick */
        uint32_t irq=perf_irq_save();
        for(unsigned t=0;t<NTRK;t++){m[t]=trk_act_mark[t];trk_act_mark[t]=0;}
        perf_irq_restore(irq);
    }
    for(unsigned t=0;t<NTRK;t++){
        unsigned oph=uxl_rail_ph(t),opi=uxl_rail_pitch(t),ohb=uxl_rail_held(t),olv=uxl_rail_lv(t),osp=uxl_rail_sp(t);
        unsigned nph=oph>steps?oph-steps:0u,npi=opi,nhb=0u,nlv=0u,nsp=0u;
        if(m[t]){
            npi=m[t]&0x7Fu;nph=3u;nhb=0u;                      /* a new note flashes at 100 % first */
        }else if(held[t]&&oph)nph=3u,nhb=1u;               /* held: breathe, never fade */
        else if(ohb&&oph)nph=2u;                            /* just released: start fading */
        if(nhb){nlv=uxl_rail_breath(uxl_rail.pc,t);nsp=uxl_rail_spark(uxl_rail.pc,t);}
        int moved=npi!=opi,changed=nph!=oph||nhb!=ohb||(nhb&&(nlv!=olv||nsp!=osp));
        if(oph&&(!nph||moved))uxl_rail_blit(t,opi,0);       /* erase the old point */
        uxl_rail_note(t,npi,nhb);uxl_rail_set(t,nph);
        uxl_rail_setlv(t,nlv);uxl_rail_setsp(t,nsp);
        if(nph&&(moved||changed||!oph))uxl_rail_blit(t,npi,1);
    }
    uxl_rail_advance();
    uxl_rail.last_ms=fm1_ms;
}
#else
#define UXL_B_RAILS 0
#endif
/* The page/knob focus is a separate contour; it never alters gain or gate.
 * Same lane order as the canonical minimap: DRY, CHO, AUX, REV.
 * DIST is upstream of the four taps, not a fourth send. */
static void uxl_b_map(const uxl_chorus_view_t *v,unsigned page)
{
    enum { DR=32,CH=42,ST=52,RV=62,PORT=58,THROW=78,SPLIT=142,MIX=196 };
    unsigned hot=v->hot;
    int idle=hot>3u, st=v->stasis==1u;
    int dist=page==2u&&(hot==0u||idle);
    int filter=page==17u&&(hot==0u||idle);
    int ch=page==1u||(page==2u&&hot==1u);
    int aux=page==3u||(page==2u&&hot==2u)||(page==9u&&(hot==0u||idle));
    int hall=page==8u||(page==2u&&hot==3u);
    int dry=page==9u&&(hot==2u||idle);
    int feed=page==9u&&(hot==1u||idle)&&st;
    int rec=(page==4u&&(hot==0u||hot==1u||idle))||page==21u;   /* SETUP: CAPT and HISTORY both belong to the recording side */
    int grain=page==5u||(page==4u&&(hot==2u||idle));
    int thr_focus=page==17u&&(hot==2u||idle);
    int crush=page==17u&&(hot==1u||idle), depth=page==17u&&(hot==3u||idle);
    uint16_t gc=v->grain_gate||!v->strength?T_MID:T_THEME;
    uint16_t fc=v->grain_gate||!v->strength||!v->feed?T_MID:T_THEME;
    uint16_t hc=v->hall?T_THEME:T_MID;
    uint16_t tc=uxl_b_throw?T_THEME:T_DIM;
    /* DIST precedes INSERT/SLICER and the track FILTER (fx.c).
     * The short line between the two nodes abstracts the other stages.
     * Each selected-track lane ends at its own global collector. */
    cv_line(1,DR,4,DR,T_ACCENT);
    cv_line(15,DR,20,DR,T_ACCENT);
    cv_line(31,DR,36,DR,T_ACCENT);
    cv_line(36,DR,36,RV,T_ACCENT);
    uxl_b_node(4,DR,12,dist,T_ACCENT);
    uxl_b_node(20,DR,12,filter,T_ACCENT);
    uxl_chorus_mini_local(36,55,DR,v->dry,v->gate);
    uxl_chorus_mini_local(36,55,CH,v->send,v->gate);
    uxl_chorus_mini_local(36,55,ST,v->aux,v->gate||v->stasis==2u);
    uxl_chorus_mini_local(36,55,RV,v->rev,v->gate);
    if(dry)cv_frame(37,DR-3,18,7,T_TEXT);
    if(page==2u)for(unsigned k=1;k<=3u;k++)
        if(hot==k||idle)cv_frame(37,DR+(int)k*10-3,18,7,T_TEXT);
    for(int y=DR;y<=RV;y+=10)
        if(y!=ST||v->stasis!=2u)uxl_chorus_mini_port(PORT,y);
    /* DRY is the global dry collector, not the selected track alone.
     * The independent global wet paths meet only at the sum. */
    uxl_chorus_mini_rail(60,MIX,DR,T_THEME);
    uxl_chorus_mini_rail(60,102,CH,T_THEME);
    uxl_b_node(102,CH,25,ch,T_THEME);
    uxl_chorus_mini_rail(126,MIX,CH,T_THEME);
    if(v->stasis!=2u){
        uxl_chorus_mini_rail(60,102,ST,T_THEME);
        if(st){
            uxl_b_node(102,ST,15,aux||rec,T_THEME);
            uxl_chorus_mini_rail(116,122,ST,T_THEME);
            uxl_b_node(122,ST,15,aux||grain,T_THEME);
            uxl_chorus_mini_rail(136,MIX,ST,gc);
            cv_line(SPLIT,ST+1,SPLIT,RV-1,fc);
            cv_line(SPLIT+2,ST+1,SPLIT+2,RV-1,fc);
            cv_rect(SPLIT-1,ST-1,4,3,gc);
            if(feed)cv_frame(SPLIT-3,ST+2,9,RV-ST-3,T_TEXT);
            if(v->record_gate){
                cv_line(96,ST-2,100,ST+2,T_TEXT);
                cv_line(96,ST+2,100,ST-2,T_TEXT);
            }
            if(v->grain_gate){
                cv_rect(137,ST-2,5,5,T_BG);
                cv_line(137,ST-2,141,ST+2,T_TEXT);
                cv_line(137,ST+2,141,ST-2,T_TEXT);
            }
        }else{
            uint16_t dc=v->dly_mix?T_THEME:T_MID;
            uxl_b_node(102,ST,25,aux,T_THEME);
            uxl_chorus_mini_rail(126,MIX,ST,dc);
        }
        cv_rect(MIX,ST-1,3,3,st?gc:v->dly_mix?T_THEME:T_MID);
    }
    uxl_chorus_mini_rail(60,163,RV,T_THEME);
    if(st)cv_rect(SPLIT-1,RV-1,4,3,T_THEME);
    uxl_b_node(163,RV,25,hall,T_THEME);
    uxl_chorus_mini_rail(187,MIX,RV,hc);
    /* perf_pre(): dry mix -> DLY/REV inputs, never CHO or STASIS REC.
     * The gap at a crossing is not a junction. With STASIS active the
     * delay contribution has no return here, so only REV is connected. */
    for(int y=DR+2;y<RV-1;y++){
        if(y>=CH-2&&y<=CH+2)continue;
        if(st&&y>=ST-2&&y<=ST+2)continue;
        if(uxl_b_throw||y%3==0){
            cv_rect(THROW,y,1,1,tc);cv_rect(THROW+2,y,1,1,tc);
        }
    }
    cv_rect(THROW-1,DR-1,4,3,tc);
    if(!st&&v->rev_type==FX_DELAY)cv_rect(THROW-1,ST-1,4,3,tc);
    cv_rect(THROW-1,RV-1,4,3,tc);
    if(thr_focus){
        /* Side brackets illuminate the branch without joining other lanes. */
        for(int y=DR+3;y<RV-2;y+=10){
            cv_rect(THROW-4,y,1,3,T_TEXT);
            cv_rect(THROW+6,y,1,3,T_TEXT);
        }
    }
    cv_line(MIX,DR,MIX,RV,T_THEME);cv_line(MIX+2,DR,MIX+2,RV,T_THEME);
    cv_rect(MIX-1,DR,4,1,T_THEME);
    cv_rect(MIX,CH-1,3,3,T_THEME);
    cv_rect(MIX,RV-1,3,3,hc);
    /* Post-master live-FX bank. CRUSH is one stage, DEPTH is a macro of
     * an active effect in the bank rather than a fictitious serial node. */
    uxl_chorus_mini_rail(MIX+2,208,CH,T_THEME);
    uxl_b_node(208,CH,22,crush,T_THEME);
    if(depth)cv_frame(205,CH-6,29,13,T_TEXT);
    uxl_chorus_mini_rail(229,234,CH,T_THEME);
    uxl_chorus_arrow(239,CH,T_THEME);
    cv_rect(0,UXL_B_MAP_END,240,1,T_LINE);
}
static void uxl_pc_hold_kb(int y,const char *hold2,int nw,const char *const verb[],
    int held,int blink_on,int pressed);   /* ui_play_cols.h */
/* PLAY SENDS while the reverb is STASIS: the HOLD FX keys (D E F G; FRZ NEW REL on D E F) sit between the map and the
 * gauges, which are 14 px shorter then. The caller sets the flag (uxl_sends_kb). */
static uint8_t uxl_sends_kb;
/* ---- design language C (ui_design_c.h) on SPACE: the minimap band stays; one panel y68..145, numbered handles on the values,
 * the legend (name, K tag) under it. Colours: all three pages here are global (orange). ---- */
#define UXL_C_PY 68
#define UXL_C_PH 78
/* a name under a knob that does not fit the 54 px of the medium face is written short (owner 2026-12-05: an abbreviation, not a smaller font);
 * only these names are in the table, a value or any other long text still drops to the small face */
static const char *uxl_short_name(const char *s)
{
    static const char *const T[][2]={{"RETURN","RETRN"},{"REFLECT","REFLCT"},{"BOUNCE","BOUNC"},{"TRANSP","TRNSP"},{"COUPLE","COUPL"},
                                     {"NO PAIR","NO PR"},{"SMOOTH","SMTH"},{"AMOUNT","AMNT"},{"SOURCE","SRCE"},{"ANALOG","ANALG"}};
    unsigned i;
    if(!s||text_w(&AF_M,s)<=54)return s;
    for(i=0;i<sizeof T/sizeof T[0];i++)if(str_eq(s,T[i][0]))return T[i][1];
    return s;
}
/* turn: the formatted value shown instead of the name while the knob is turned (0 = none); a long one drops to the small font */
static void uxl_c_legend_v(unsigned k,const char *name,const char *turn,int global,unsigned hot)
{
    int cx=36+(int)k*UXL_B_W;
    const char *s=uxl_short_name(hot==k&&turn&&*turn?turn:name);
    uint16_t c=hot==k?T_TEXT:uxl_dc_col(global);
    if(text_w(&AF_M,s)>54)cv_text(cx-text_w(&AF_S,s)/2,153,&AF_S,s,c);
    else uxl_b_text(cx,150,s,c);                       /* (capitals end 3 rows above the K tag: closer, every name read as underlined) */
    uxl_dc_ktag(cx,168,k,global,hot==k);
}
static void uxl_c_legend(unsigned k,const char *name,int global,unsigned hot){uxl_c_legend_v(k,name,0,global,hot);}
static void uxl_c_hdl(unsigned k,int x,int y,unsigned hot,int global)
{
    uxl_dc_handle(x,y,hot==k,uxl_dc_col(global),(int)k,T_SURF);
}
/* a short arrow of 2 px: shaft from x0 to x1 at y, head at x1 */
static void uxl_c_arrow(int x0,int x1,int y,uint16_t c)
{
    cv_line_t(x0,y,x1,y,c,2);
    cv_line_t(x1,y,x1-5,y-4,c,2);
    cv_line_t(x1,y,x1-5,y+4,c,2);
}
/* vertical value track of a column page (SENDS, MODE, FILTER): 1 px guide, 2 px data line from the base (bottom, or the neutral
 * tick of a bipolar value) to the handle, live (spring) position as a small ring, blocked = hollow grey handle with a slash */
static int uxl_c_vy(int y0,int y1,unsigned val){return y1-(int)((val>127u?127u:val)*(unsigned)(y1-y0)/127u);}
static void uxl_c_vtrack(unsigned k,int y0,int y1,unsigned val,int neutral,int global,unsigned hot,unsigned live,int blocked)
{
    int cx=36+(int)k*UXL_B_W,p=uxl_c_vy(y0,y1,val),z=neutral<0?y1:uxl_c_vy(y0,y1,(unsigned)neutral);
    uint16_t c=blocked?T_MID:uxl_dc_col(global);
    uxl_dc_vguide(cx,y0,y1-y0+1);
    if(neutral>=0)uxl_dc_hguide(cx-6,z,13);
    if(!blocked&&p!=z)cv_line_t(cx,p<z?p:z,cx,p<z?z:p,c,2);
    if(blocked){
        uxl_disc(cx,p,9,T_SURF);uxl_disc(cx,p,8,T_MID);uxl_disc(cx,p,6,T_SURF);
        cv_line_t(cx-5,p+5,cx+5,p-5,T_MID,2);
        {char s[2]={(char)('1'+k),0};cv_text_on(cx-text_w(&AF_S,s)/2,p-7+CAP_IN(S,14),&AF_S,s,T_MID,T_SURF);}
    }else uxl_dc_handle(cx,p,hot==k,c,(int)k,T_SURF);
    /* live (spring) position: a bracket of two 2 px ticks beside the track, on top, so it stays visible over the handle */
    if(live<=127u){int ly=uxl_c_vy(y0,y1,live);cv_rect(cx-17,ly-1,7,2,T_TEXT);cv_rect(cx+11,ly-1,7,2,T_TEXT);}
}
/* the two small marks beside a K tag: this value can be marked / is marked for the interact gesture (as before) */
static void uxl_c_mark(unsigned k,unsigned marked,unsigned eligible,unsigned interact,int global)
{
    int cx=36+(int)k*UXL_B_W;
    if((eligible&(1u<<k))&&(interact||(marked&(1u<<k)))){
        if(marked&(1u<<k))cv_rect(cx+19,174,5,5,uxl_dc_col(global));
        else cv_frame(cx+19,174,5,5,T_TEXT);
    }
}
/* CHORUS: RATE = the period of the wave (handle at the end of one period), DEPTH = its height (handle on the crest) */
static void uxl_b_chorus(const uxl_chorus_view_t *v)
{
    const int x=UXL_B_X0,y=UXL_C_PY,w=UXL_B_X1+1-UXL_B_X0,h=UXL_C_PH;
    int cy=y+h/2,x0=x+16,ww=w-48,amp=3+(int)v->depth*(h/2-16)/127,rate=(int)v->rate;
    int32_t period=(int32_t)ww*127*256/(127+5*rate);
    unsigned hot=v->hot;
    uxl_b_map(v,1);
    uxl_dc_panel(x,y,w,h);
    uxl_dc_hguide(x0,cy,ww);
    for(unsigned j=0;j<2u;j++){
        int last=0;
        uint16_t c=j?ux_mix(T_SURF,T_THEME,60):T_THEME;
        for(int i=0;i<=ww;i++){
            int yy=cy-uxl_sin(i*360*256/period+(j?50:0))*amp/256;
            if(i)uxl_dc_line(x0+i-1,last,x0+i,yy,c);
            last=yy;
        }
    }
    {
        int ax=x+w-22,pe=(int)(period/256);
        if(pe>ww)pe=ww;
        uxl_dc_vguide(ax,cy-amp,2*amp+1);
        uxl_dc_hguide(ax-4,cy-amp,9);uxl_dc_hguide(ax-4,cy+amp,9);
        uxl_c_hdl(0,x0+pe,cy,hot,1);
        uxl_c_hdl(1,ax,cy-amp,hot,1);
    }
    uxl_c_legend(0,"RATE",1,hot);
    uxl_c_legend(1,"DEPTH",1,hot);
}
/* SENDS: four vertical tracks, one panel; while the reverb is STASIS the HOLD FX keyboard takes the top and the tracks get shorter */
static void uxl_b_sends(const uxl_chorus_view_t *v,const uxl_sends_view_t *s)
{
    /* K1 DIST and K2 CHO are tracks as before. K3 WET and K4 MIX are the two borders of one bar that shows where the track's sound goes (docs/WET_DRY_2026-12-06.md):
     * DRY (the direct sound, track colour) | the creative send, DLY / STS / SHM (light) | REV (full), the widths the shares of the power (equal power: they add up to 1).
     * K3 moves the border between DRY and the effects, K4 divides the effects between the creative send and REV */
    const char *cre=v->rev_type==FX_STASIS?"STS":v->rev_type==FX_SHIMMER?"SHM":"DLY";
    const char *const labels[]={"DIST","CHO","WET",uxl_sends_k4(v)};   /* K4 names its job: the wet part between the creative effect and REV */
    const uint8_t values[]={s->dist,v->send,v->wet,v->wmix};
    int y0=UXL_C_PY+15,y1=UXL_C_PY+UXL_C_PH-15;
    uxl_b_map(v,2);
#if CARAVEL_STASIS2
    if(uxl_sends_kb){
        static const char *const vb[4]={"FRZ","NEW","REL",0};
        int held=(fm1_in.buttons&(1u<<panel.btn[B_FX]))!=0,pr=-1;
        for(int i=0;i<3;i++)if(fm1_in.notes&(1u<<UXL_SK_KEY[i]))pr=i;
        uxl_pc_hold_kb(68,"FX",4,vb,held,(int)((fm1_ms/450u)&1u),pr);
        y0=112;y1=134;
        uxl_dc_panel(UXL_B_X0,100,UXL_B_X1+1-UXL_B_X0,46);
    }else
#endif
    uxl_dc_panel(UXL_B_X0,UXL_C_PY,UXL_B_X1+1-UXL_B_X0,UXL_C_PH);
    {
        const int bx0=122,bw=88,cy=(y0+y1)/2,bh=12;
        wd_gain_t g=wd_target(v->wet,v->wmix);
        int dw=(int)(((int64_t)g.dry*g.dry)>>15)*bw>>15,cw=(int)(((int64_t)g.cre*g.cre)>>15)*bw>>15;
        int p1,p2;
        uint16_t tc=uxl_dc_col(0),gc=uxl_dc_col(1);
        if(dw>bw)dw=bw;
        if(dw+cw>bw)cw=bw-dw;
        p1=bx0+dw;p2=bx0+dw+cw;
        if(dw>0)cv_rect(bx0,cy-bh/2,dw,bh,tc);
        if(cw>0)cv_rect(p1,cy-bh/2,cw,bh,ux_mix(T_SURF,gc,45));
        if(bx0+bw-p2>0)cv_rect(p2,cy-bh/2,bx0+bw-p2,bh,gc);
        {   /* the three names, at fixed places (a border that moves does not drag a name with it); above the bar, away from the
             * knobs' names (UX 2026-12-18: REV under the bar read as K3's name) */
            const int ly=cy-bh/2-16;
            cv_text(bx0,ly,&AF_S,"DRY",tc);
            cv_text(bx0+bw/2-text_w(&AF_S,cre)/2,ly,&AF_S,cre,ux_mix(T_SURF,gc,70));
            cv_text(bx0+bw-text_w(&AF_S,"REV"),ly,&AF_S,"REV",gc);
        }
        {   /* two borders that meet (no creative send) would print 3 over 4: the first rides below the bar then (the names are above),
             * its place along the bar unchanged */
            const int y1h=p2-p1<18?cy+13:cy;
            if(v->hot==3u)uxl_dc_handle(p1,y1h,0,tc,2,T_SURF);
            else uxl_dc_handle(p2,cy,0,tc,3,T_SURF);
            if(v->hot==3u)uxl_dc_handle(p2,cy,0,tc,3,T_SURF);
            else uxl_dc_handle(p1,y1h,v->hot==2u,tc,2,T_SURF);
            if(v->hot==3u)uxl_dc_handle(p2,cy,1,tc,3,T_SURF);
        }
    }
    for(unsigned k=0;k<4u;k++){
        if(k<2u)uxl_c_vtrack(k,y0,y1,values[k],-1,0,v->hot,s->springs&(1u<<k)?s->live[k]:255u,0);
        uxl_c_legend(k,labels[k],0,v->hot);
        uxl_c_mark(k,v->marked,s->eligible,v->interact,0);
    }
}
/* MODE: the two modes as chips (the selected one filled), FEED and DRY as tracks; one hairline between the choice and the values */
static void uxl_dc_choice(int cx,int y,int w,int h,const char *s,int on,uint16_t c)
{
    const int small=text_w(&AF_M,s)>w-6;
    const aafont_t *f=small?&AF_S:&AF_M;
    int x=cx-w/2;
    if(x<UXL_DC_X0)x=UXL_DC_X0;
    if(x+w>UXL_DC_X1+1)x=UXL_DC_X1+1-w;
    if(on)cv_rrect(x,y,w,h,UXL_DC_R,c,T_BG);
    else uxl_dc_outline(x,y,w,h,ux_mix(T_BG,c,70),T_SURF);
    if(small)cv_text_on(x+(w-text_w(f,s))/2,y+CAP_IN(S,h),f,s,on?T_INK:c,on?c:T_SURF);
    else cv_text_on(x+(w-text_w(f,s))/2,y+CAP_IN(M,h),f,s,on?T_INK:c,on?c:T_SURF);
}
static void uxl_b_mode(const uxl_chorus_view_t *v)
{
    uxl_b_map(v,9);
    uxl_dc_panel(UXL_B_X0,UXL_C_PY,UXL_B_X1+1-UXL_B_X0,UXL_C_PH);
    uxl_dc_choice(36,UXL_C_PY+12,52,24,"DELAY",v->rev_type==FX_DELAY,uxl_dc_col(1));
    uxl_dc_choice(36,UXL_C_PY+42,52,24,"STASIS",v->rev_type==FX_STASIS,uxl_dc_col(1));
    uxl_dc_vguide(66,UXL_C_PY+8,UXL_C_PH-16);
    uxl_c_legend(0,"MODE",1,v->hot);
    if(fx_mode_slot(v->rev_type,1u)){
        uxl_c_vtrack(1,UXL_C_PY+15,UXL_C_PY+UXL_C_PH-15,v->feed,-1,1,v->hot,255u,0);
        uxl_c_legend(1,"FEED",1,v->hot);
    }
#if !FX_MODE_NO_DRY
    uxl_c_vtrack(2,UXL_C_PY+15,UXL_C_PY+UXL_C_PH-15,v->dry,-1,0,v->hot,uxl_b_dry_live,0);
    uxl_c_legend(2,"DRY",0,v->hot);
    uxl_c_mark(2,v->marked,4,v->interact,0);
#endif
}
/* horizontal track of a column (28 px at x=cx-14..cx+13, so a turned handle sits exactly on its value): neutral>=0 = bipolar tick;
 * dormant = a stored value that does not act (grey) */
static void uxl_c_htrack(unsigned k,int y,unsigned val,int neutral,int global,unsigned hot,int dormant,unsigned live)
{
    int cx=36+(int)k*UXL_B_W,x0=cx-14,p=x0+(int)((val>127u?127u:val)*27u/127u),z=neutral<0?x0:x0+neutral*27/127;
    uint16_t c=dormant?T_MID:uxl_dc_col(global);
    uxl_dc_hguide(x0,y,28);
    if(neutral>=0)uxl_dc_vguide(z,y-4,9);
    if(p!=z)cv_line_t(p<z?p:z,y,p<z?z:p,y,c,2);
    uxl_dc_handle(p,y,hot==k,c,(int)k,T_SURF);
    /* live (spring) position: two 2 px ticks above and below the track, on top of the handle */
    if(live<=127u){int lx=x0+(int)(live*27u/127u);cv_rect(lx-1,y-18,2,7,T_TEXT);cv_rect(lx-1,y+11,2,7,T_TEXT);}
}
/* INSERT / INSERT 2 (shared by PLAY and BUILD): the transfer curve in the one panel, the values in a row under a hairline, the
 * legend below. INSERT: K1 TYPE chip, K2 MIX track, K3 FX HOLD chip. INSERT 2: the type's A B C and the post-slicer FILTER. */
static void uxl_b_insert(const uxl_insert_snap_t *v,uint32_t second,const char *const label[4],const char *const value[4])
{
    const int dry=uxl_insert_dry(v),cy=68,ay=28,ry=126;
    const char *cue=dry?"TARGET DRY":v->type>=IT_PHASER?"SWEEP":0;
    const unsigned n=second?4u:3u;
    uxl_dc_panel(UXL_B_X0,30,UXL_B_X1+1-UXL_B_X0,116);
    uxl_dc_hguide(16,104,208);
    if(second)cv_text(14,33,&AF_S,N_ITYPE[v->type],T_TEXT);
    if(cue)cv_text(second?60:14,33,&AF_S,cue,T_TEXT);
    if(second&&v->type>=IT_PHASER){
        uint8_t dep=v->ib&&v->ib<4u?4u:v->ib;
        insert_curve_raw(v->type,127,v->ia,dep,v->ic,T_ACCENT,18,204,cy,ay);
    }else insert_curve_raw(dry?IT_OFF:v->type,v->mix,v->ia,v->ib,v->ic,T_ACCENT,18,204,cy,ay);
    for(unsigned k=0;k<n;k++){
        int cx=36+(int)k*UXL_B_W,device=!second&&k==2u;
        if(device)uxl_dc_choice(cx,ry-11,52,22,value[k],v->hold,uxl_dc_col(1));
        else if(!second&&k==0u)uxl_dc_choice(cx,ry-11,54,22,value[k],1,uxl_dc_col(0));
        else if(second&&k==3u){
            {
                const char *st=v->filt<0?"POST LP":v->filt>0?"POST HP":"POST OFF";
                cv_text(224-text_w(&AF_S,st),33,&AF_S,st,T_TEXT);
            }
            uxl_c_htrack(k,ry,(unsigned)(v->filt+64),64,0,v->hot,0,255u);
        }else uxl_c_htrack(k,ry,k==0u?(second?v->ia:v->mix):second?(k==1u?v->ib:v->ic):v->mix,-1,0,v->hot,second&&v->type==IT_OFF,255u);
        uxl_c_legend_v(k,label[k],second||k==1u?value[k]:0,!!device,v->hot);
        if(!device)uxl_c_mark(k,v->marked,v->eligible,v->interact,0);
    }
}
/* DELAY: TIME = the gap of the echoes (handle at the end of the first gap, the rhythm is the one readout), FDBK = how fast they fade
 * (handle on the third echo), COLR = the knee of the tone curve, MIX = the height of the first echo */
static void uxl_b_delay(const uxl_chorus_view_t *v,const uint8_t arc[4],const char *const fmt[4])
{
    static const char *const labels[]={"TIME","FDBK","COLR","MIX"};
    const int x=UXL_B_X0,y=UXL_C_PY,w=UXL_B_X1+1-UXL_B_X0,h=UXL_C_PH;
    int tm=arc[0],fb=arc[1],co=arc[2],rt=arc[3];
    int gap=16+tm*48/127,x0=x+20,base=y+h-12,top=y+32,hmax=(base-top)*(30+rt*70/127)/100,i,hh2;
    unsigned hot=v->hot;
    uxl_b_map(v,3);
    uxl_dc_panel(x,y,w,h);
    uxl_dc_hguide(x+8,base,w-16);
    for(i=0;i<9;i++){
        int xx=x0+i*gap,hh=i==0?hmax:hmax*80/100;
        if(xx>x+w-76&&i)break;
        for(int j=0;j<i;j++)hh=hh*(30+fb*65/127)/100;
        if(hh<2)hh=2;
        cv_rect(xx-1,base-hh,3,hh,i==0?T_ACCENT:T_THEME);
    }
    hh2=hmax*80/100;
    for(int j=0;j<2;j++)hh2=hh2*(30+fb*65/127)/100;
    if(hh2<2)hh2=2;
    {
        int ry=y+20;
        cv_rect(x0,ry,gap,1,T_MID);cv_rect(x0,ry-3,1,7,T_MID);
        uxl_c_hdl(0,x0+gap,ry,hot,1);
        if(fmt&&fmt[0])cv_text(x0+gap+12,ry-7,&AF_M,fmt[0],T_TEXT);
    }
    uxl_c_hdl(1,x0+2*gap,base-hh2,hot,1);
    uxl_c_hdl(3,x0,base-hmax,hot,1);
    {
        int ix=x+w-66,iy=y+10,iw=54,ih=30,cut=4+co*(iw-16)/127,l2=0;
        uxl_dc_hguide(ix,iy+ih,iw);
        uxl_dc_base=iy+ih;
        for(i=0;i<iw;i++){
            int yy=iy+6+(i>cut?(i-cut)*(i-cut)/14:0);
            if(yy>iy+ih-2)yy=iy+ih-2;
            if(i)uxl_dc_line(ix+i-1,l2,ix+i,yy,T_THEME);
            l2=yy;
        }
        uxl_dc_base=-1;
        uxl_c_hdl(2,ix+cut,iy+6,hot,1);
    }
    for(unsigned k=0;k<4u;k++)uxl_c_legend(k,labels[k],1,hot);
}
/* REVERB: SIZE = the room (handle on its front corner), DAMP = how fast the tail falls (handle on the curve, AUTO when the
 * legacy tone follows the size), RTRN = the arrow's length */
static void uxl_b_reverb(const uxl_chorus_view_t *v,const uint8_t raw[3],unsigned legacy)
{
    static const char *const labels[]={"SIZE","DAMP","RTRN"};
    const int x=UXL_B_X0,y=UXL_C_PY,w=UXL_B_X1+1-UXL_B_X0,h=UXL_C_PH;
    int size=raw[0],damp=raw[1],rt=raw[2];
    int bw=30+size*56/127,bh=24+size*(h-60)/127,bx=x+18,by=y+h-16-bh;
    uint16_t room=T_THEME,back=ux_mix(T_SURF,T_THEME,60);
    unsigned hot=v->hot;
    uxl_b_map(v,8);
    uxl_dc_panel(x,y,w,h);
    cv_frame(bx,by,bw,bh,room);
    cv_frame(bx+9,by-9,bw,bh,back);
    cv_line(bx,by,bx+9,by-9,back);cv_line(bx+bw,by,bx+bw+9,by-9,back);cv_line(bx+bw,by+bh,bx+bw+9,by+bh-9,back);
    uxl_c_hdl(0,bx+bw,by,hot,1);
    {
        int dx=x+124,dw=w-124-62,base=y+h-16,top=y+22,last=0,hy=0;
        uxl_dc_hguide(dx,base,dw);
        uxl_dc_base=base;
        for(int i=0;i<=dw;i++){
            int yy=base-(base-top)*256/(256+i*(60+damp*3)/12);
            if(i)uxl_dc_line(dx+i-1,last,dx+i,yy,T_THEME);
            last=yy;
            if(i==dw*2/3)hy=yy;
        }
        uxl_dc_base=-1;
        uxl_c_hdl(1,dx+dw*2/3,hy,hot,1);
        if(legacy)cv_text(dx,base-10,&AF_S,"AUTO",T_MID);
    }
    {
        int ax=x+w-54,al=6+rt*28/127;
        uxl_c_arrow(ax,ax+al,y+h/2,T_THEME);
        uxl_c_hdl(2,ax+al+8,y+h/2,hot,1);
    }
    for(unsigned k=0;k<3u;k++)uxl_c_legend(k,labels[k],1,hot);
}
/* Calm pages (owner 2026-12-02): names and choices only, no parameter numbers at rest.
 * The value of the knob being turned is shown in a box above its column while `hot`
 * is set (same timer as the focus frame). */
static void uxl_b_tip(int cx,int y,const char *t)
{
    int w=text_w(&AF_M,t)+10,l=cx-w/2;
    if(l<UXL_B_X0)l=UXL_B_X0;
    if(l+w>UXL_B_X1)l=UXL_B_X1-w;
    cv_rrect(l,y,w,18,3,T_BG,T_BG);cv_frame(l,y,w,18,T_TEXT);
    cv_text_on(l+w/2-text_w(&AF_M,t)/2,y+CAP_IN(M,18),&AF_M,t,T_TEXT,T_BG);
}
static int uxl_b_env_y(uint32_t level_q15,int top,int bot){return bot-(int)((level_q15*(uint32_t)(bot-top)+16384u)>>15);}
static void uxl_b_env(const uxl_env_snap_t *v,const char *const formatted[4],uint32_t attack,
                      uint32_t decay,uint32_t release,uint32_t sustain)
{
    static const char *const NM[4]={"ATK","DEC","SUS","REL"};
    enum { TOP=46, BOT=90, X0=18, RY=126 };
    const uint32_t sus=sustain>>9;
    const int dim=v->ownenv;
    const int wa=uxl_env_width(uxl_env_attack_samples(attack)),wd=uxl_env_width(uxl_env_fall_samples(decay)),
              wr=uxl_env_width(uxl_env_fall_samples(release));
    const int xa=X0+wa,xd=xa+wd,xh=xd+UXL_ENV_HOLD;
    const uint32_t held=sus+(uint32_t)(((uint64_t)(32768u-sus)*uxl_env_left(decay,uxl_env_fall_samples(decay)/CTL))>>15);
    unsigned hot=v->hot;
    const uint16_t lc=dim?T_MID:T_ACCENT;
    uxl_dc_panel(UXL_B_X0,30,UXL_B_X1+1-UXL_B_X0,116);
    uxl_dc_hguide(16,104,208);
    /* one line only when something limits the picture */
    {
        const char *n=uxl_env_note(v);
        if(strcmp(n,"ENV PREVIEW, NOT LIVE")&&strcmp(n,"SYNC: NOTE VALUES"))
            cv_free_text(14,33,&AF_S,n,T_TEXT,T_SURF,UXL_B_X1-14-8);
    }
    uxl_dc_hguide(X0-2,BOT+1,UXL_B_X1-X0-6);
    for(int y=TOP;y<=BOT;y+=5){cv_rect(xa,y,1,2,T_LINE);cv_rect(xd,y,1,2,T_LINE);cv_rect(xh,y,1,3,T_TEXT);}
    uxl_dc_base=BOT;
    uxl_dc_line(X0,BOT,xa,uxl_b_env_y(32768u,TOP,BOT),lc);
    {
        int last=uxl_b_env_y(32768u,TOP,BOT);
        uint32_t ticks=uxl_env_fall_samples(decay)/CTL;
        for(int i=1;i<=wd;i++){
            uint32_t lv=sus+(uint32_t)(((uint64_t)(32768u-sus)*uxl_env_left(decay,ticks*(uint32_t)i/(uint32_t)wd))>>15);
            int y=uxl_b_env_y(lv,TOP,BOT);
            uxl_dc_line(xa+i-1,last,xa+i,y,lc);last=y;
        }
    }
    uxl_dc_line(xd,uxl_b_env_y(held,TOP,BOT),xh,uxl_b_env_y(held,TOP,BOT),lc);
    {
        int last=uxl_b_env_y(held,TOP,BOT);
        uint32_t ticks=uxl_env_fall_samples(release)/CTL;
        for(int i=1;i<=wr;i++){
            uint32_t lv=(uint32_t)(((uint64_t)held*uxl_env_left(release,ticks*(uint32_t)i/(uint32_t)wr))>>15);
            int y=uxl_b_env_y(lv,TOP,BOT);
            uxl_dc_line(xh+i-1,last,xh+i,y,lc);last=y;
        }
    }
    uxl_dc_base=-1;
    cv_rect(X0,BOT+8,xh-X0,1,T_TEXT);cv_rect(X0,BOT+5,1,7,T_TEXT);cv_rect(xh-1,BOT+5,1,7,T_TEXT);   /* key down from NOTE ON to NOTE OFF */
    for(unsigned k=0;k<4u;k++){
        int cx=36+(int)k*UXL_B_W;
        if(v->sync&&k!=2u)uxl_dc_choice(cx,RY-11,54,22,formatted[k],0,T_MID);   /* SYNC: the note value, greyed */
        else uxl_c_htrack(k,RY,v->value[k],-1,0,hot,dim,v->live[k]);
        uxl_c_legend_v(k,NM[k],v->sync&&k!=2u?0:formatted[k],0,hot);
        uxl_c_mark(k,v->marked,0xFu,v->interact,0);
    }
}
/* LFO family (LIVE, DEST, BUILD LFO / SYNC, LFO2 / SYNC): the wave without labels on top, four
 * columns below; named choices (wave, note value, trigger, polarity) are boxes with their name in them,
 * numbers only while a knob is turned. kind: 0 LIVE, 1 DEST, 2 BUILD LFO, 3 BUILD SYNC. */
/* the wave of the LFO in the panel (x18..221), 2 px line with the 16 % tint to its zero line, the dashed cycle guides, and under it a
 * ruler as long as one cycle: what RATE or SYNC sets */
static void uxl_b_lfo_plot(const uxl_lfo_snap_t *v,int top,int bot)
{
    const int x0=18,w0=204;
    uint32_t wave=uxl_lfo_wave_of(v),uni=uxl_lfo_uni(v);
    uint32_t span=wave==4u?1024u:(uint32_t)v->span[0]|(uint32_t)v->span[1]<<8;
    if(!span)span=256u;
    int w=wave==4u?w0/4*4:w0;
    int per=(int)(((uint32_t)w*256u+span/2u)/span);
    uint32_t start=uxl_lfo_phase_unused(v)?0u:(uint32_t)(v->phase&127u)<<25;
    int zero=uni?bot:(top+bot)/2,amp=uni?bot-top:(bot-top)/2,last=0;
    uxl_dc_hguide(x0,zero,w+1);
    for(uint32_t c=0;;c++){int x=(int)(c*(uint32_t)w*256u/span);if(x>w)break;for(int y=top;y<=bot;y+=5)cv_rect(x0+x,y,1,2,T_LINE);}
    uxl_dc_base=zero;
    for(int i=0;i<=w;i++){
        uint64_t pos=(((uint64_t)(uint32_t)i*span)<<24)/(uint32_t)w;
        if(i==w)pos--;
        uint32_t c=(uint32_t)(pos>>32);
        int y=zero-uxl_lfo_level(wave,uni,start+(uint32_t)pos,c)*amp/32768;
        if(i)uxl_dc_line(x0+i-1,last,x0+i,y,T_ACCENT);
        last=y;
    }
    uxl_dc_base=-1;
    cv_rect(x0,bot+7,(per<w?per:w)+1,1,T_TEXT);
    cv_rect(x0,bot+4,1,7,T_TEXT);
    if(per<=w)cv_rect(x0+per,bot+4,1,7,T_TEXT);
}
/* LFO pages (kind 0 LIVE, 1 DEST, 2/3 SOURCE and SYNC): the wave in the one panel, under a hairline the values on small tracks (a stored
 * but inactive RATE under SYNC is a grey chip with its note value), choices as chips, the legend below. All are track values (cyan). */
static void uxl_b_lfo(const uxl_lfo_snap_t *v,unsigned kind,unsigned page,const char *const formatted[4])
{
    const int ry=126;
    unsigned hot=v->hot;
    const int sync=v->sync!=0,unused=uxl_lfo_phase_unused(v);
    uxl_dc_panel(UXL_B_X0,30,UXL_B_X1+1-UXL_B_X0,116);
    uxl_dc_hguide(16,104,208);
    /* one line only when something limits the picture */
    {
        char line[40];
        if(kind==1u&&uxl_lfo_shape_cue(v->flags))str_cpy(line,uxl_lfo_shape_cue(v->flags),sizeof line);   /* why SHP does not act */
        else if(kind==1u)uxl_lfo_dest_note(v,line,sizeof line);else uxl_lfo_note(v,line,sizeof line);
        if(strcmp(line,"SETTINGS PREVIEW, NOT LIVE")&&strcmp(line,"LFO1: SET RANGES, NOT LIVE")&&!(kind!=1u&&sync&&strstr(line,"RATE NOT USED")))
            cv_free_text(14,33,&AF_S,line,T_TEXT,T_SURF,UXL_B_X1-14-8);
    }
    uxl_b_lfo_plot(v,50,90);
    unsigned n=4u;
    const char *nm[4]={0};
    unsigned val[4]={0};int neutral[4]={-1,-1,-1,-1},blocked[4]={0},choice[4]={0};
    const char *txt[4]={0};
    if(kind<=1u){
        const unsigned bipv[3]={(unsigned)clamp(v->pit+64,0,127),(unsigned)clamp(v->flt+64,0,127),(unsigned)clamp(v->shp+64,0,127)};
        if(kind==0u){
            static const char *const N[4]={"RATE","PIT","FLT","AMP"};
            for(unsigned k=0;k<4u;k++)nm[k]=N[k];
            val[0]=v->rate;val[1]=bipv[0];val[2]=bipv[1];val[3]=v->amp;neutral[1]=neutral[2]=64;
            blocked[0]=sync;if(sync)txt[0]=N_LSYNC[v->sync%NELEM(N_LSYNC)];
        } else {
            static const char *const N[4]={"PIT","FLT","SHP","AMP"};
            for(unsigned k=0;k<4u;k++)nm[k]=N[k];
            val[0]=bipv[0];val[1]=bipv[1];val[2]=bipv[2];val[3]=v->amp;neutral[0]=neutral[1]=neutral[2]=64;
            blocked[2]=!!uxl_lfo_shape_cue(v->flags);
        }
    } else if(page==0u){
        static const char *const N[4]={"RATE","WAVE","PHS","FADE"};
        for(unsigned k=0;k<4u;k++)nm[k]=N[k];
        val[0]=v->rate;val[2]=v->phase;val[3]=v->fade;
        blocked[0]=sync;blocked[2]=unused;choice[1]=1;txt[1]=N_LWAVE[uxl_lfo_wave_of(v)];
        if(sync)txt[0]=N_LSYNC[v->sync%NELEM(N_LSYNC)];
    } else {
        static const char *const N[4]={"SYNC","TRIG","POL",0};
        for(unsigned k=0;k<3u;k++)nm[k]=N[k];
        n=3u;choice[0]=choice[1]=choice[2]=1;
        txt[0]=N_LSYNC[v->sync%NELEM(N_LSYNC)];txt[1]=(v->wave_pol&32u)?"FREE":"NOTE";txt[2]=uxl_lfo_uni(v)?"UNI":"BI";
    }
    for(unsigned k=0;k<n;k++){
        int cx=36+(int)k*UXL_B_W;
        if(choice[k])uxl_dc_choice(cx,ry-11,54,22,txt[k],1,uxl_dc_col(0));
        else if(blocked[k]&&txt[k])uxl_dc_choice(cx,ry-11,54,22,txt[k],0,T_MID);   /* RATE with SYNC: the note value, greyed */
        else uxl_c_htrack(k,ry,val[k],neutral[k],0,hot,blocked[k],v->live[k]);
        uxl_c_legend_v(k,nm[k],choice[k]||blocked[k]?0:formatted[k],0,hot);
        uxl_c_mark(k,v->marked,0xFu,!!(v->flags&UXL_LFO_INTERACT),0);
    }
}
/* MOD: the four slots as chips (selected filled, off grey, blocked struck out), SOURCE and DEST as chips, AMOUNT bipolar on a track */
static void uxl_b_mod(const uxl_mod_snap_t *v,const char *amount)
{
    const int ready=uxl_mod_route_state(v->src,v->dst,v->amt)==UXL_MOD_READY&&v->availability==UXL_MOD_AVAILABLE;
    const char *src=v->src==MS_LFO?"LFO1":N_MSRC[v->src];
    unsigned hot=v->hot;
    const int ry=126;
    uxl_dc_panel(UXL_B_X0,30,UXL_B_X1+1-UXL_B_X0,116);
    uxl_dc_hguide(16,104,208);
    for(unsigned k=0;k<4u;k++){
        int cx=44+(int)k*48;char d[2]={(char)('1'+k),0};
        int on=(v->mask&(1u<<k))&&!(v->blocked&(1u<<k)),sel=k==v->slot;
        uxl_dc_choice(cx,52,40,26,d,sel&&on,on?uxl_dc_col(0):T_MID);
        if(v->blocked&(1u<<k))cv_line_t(cx-14,74,cx+14,56,T_MID,2);
        if(hot==0u&&sel)uxl_dc_outline(cx-23,49,46,32,T_TEXT,T_SURF);
    }
    uxl_dc_choice(36+UXL_B_W,ry-11,50,22,src,1,uxl_dc_col(0));
    uxl_dc_choice(36+2*UXL_B_W,ry-11,50,22,v->dst_name,1,uxl_dc_col(0));
    uxl_c_htrack(3,ry,(unsigned)clamp((int)v->amt+64,0,127),64,0,hot,0,255u);
    uxl_c_legend(0,"SLOT",0,hot);
    uxl_c_legend(1,"SOURCE",0,hot);
    uxl_c_legend(2,"DEST",0,hot);
    uxl_c_legend_v(3,"AMOUNT",amount,0,hot);
    /* what blocks the route, in words; nothing when it works */
    if(!ready)cv_free_text(UXL_B_X0,36,&AF_S,uxl_mod_status(v),T_TEXT,T_SURF,UXL_B_X1-UXL_B_X0-8);
    if((v->eligible&15u)&&(v->interact||v->marked))
        for(unsigned k=0;k<4u;k++)
            if(v->eligible&(1u<<k))uxl_c_mark(k,v->marked,15u,v->interact,0);
}
#if CARAVEL_UX_BUILD_FX_PLAY_STYLE && CARAVEL_STASIS_EXPAND && defined(CARAVEL_STASIS_SCOPE_V6) && CARAVEL_STASIS_SCOPE_V6
/* REGION / TEXTURE side columns (the PCM scope between them stays untouched): name (the turned value replaces it), a short track
 * with the numbered handle, the K tag. Choices are one chip. Items sit at x=36 / 204 and y=68 / 144, the upper item's texts
 * above row 120, the lower's below row 148 (UX 2026-12-18: PLAY sends the screen in strips split at row 120, BUILD at 148;
 * the K1 / K3 tags and BUILD's lower names lay across a split, half in each strip, and the guess packets lost them) */
static void uxl_b_side(unsigned k,const char *name,const char *turn,unsigned hot,int val,const char *choice)
{
    int cx=(k&2u)?204:36,y=(k&1u)?144:68,x0=cx-14;
    if(choice)uxl_dc_chip(cx,y+18,52,18,choice,T_THEME);
    else{
        int hx=x0+val*27/127;
        uxl_dc_hguide(x0,y+27,28);
        if(val)cv_line_t(x0,y+27,hx,y+27,T_THEME,2);
        uxl_dc_handle(hx,y+27,hot==k,T_THEME,(int)k,T_BG);
    }
    /* after the handle: the turned one's glow reaches into the value's last rows */
    uxl_b_text(cx,y+1,hot==k&&turn&&!choice?turn:name,hot==k?T_TEXT:T_THEME);
    uxl_dc_ktag(cx,y+37,k,1,hot==k);
}
static void uxl_b_region(const uxl_chorus_view_t *v,const uint8_t arc[3],
                          const char *const fmt[3],unsigned state)
{
    uxl_b_map(v,4);
    /* the tip shows the effective seconds: they differ from the requested
     * position while filling or frozen */
    uxl_b_side(0,"POS",fmt[0],v->hot,arc[0],0);
    uxl_b_side(1,"LEN",fmt[1],v->hot,arc[1],0);
    uxl_b_side(2,"RVRS",0,v->hot,0,fmt[2]);
    (void)state; /* current source state is already in the real PCM scope */
}
/* SETUP: only K2 CAPT (level) and K3 HISTORY (a tier, one chip) exist; K1 and K4 stay empty */
static void uxl_b_setup(const uxl_chorus_view_t *v,unsigned capt,const char *capt_txt,const char *hist)
{
    uxl_b_map(v,21);
    uxl_b_side(1,"CAPT",capt_txt,v->hot,(int)capt,0);
    uxl_b_side(2,"HIST",0,v->hot,0,hist);
}
static void uxl_b_texture(const uxl_chorus_view_t *v,const uint8_t arc[4],
                           const char *const fmt[4],unsigned state)
{
    uxl_b_map(v,5);
    uxl_b_side(0,"GRAIN",0,v->hot,0,fmt[0]);   /* (round 4, 2026-12-18: GRN read as nothing) */
    uxl_b_side(1,"STR",fmt[1],v->hot,arc[1],0);
    uxl_b_side(2,"MOTN",fmt[2],v->hot,arc[2],0);
    uxl_b_side(3,"TONE",fmt[3],v->hot,arc[3],0);
    (void)state; /* actual FROZEN / WAIT / FILL remains inside the PCM scope */
}
#endif
static void uxl_b_filter(const uxl_filter_view_t *v,const uxl_chorus_view_t *route)
{
    static const char *const cues[]={"TRACK FILTER","BITS / HOLD","DRY TO DLY/REV","FX WET SHARE"};
    uxl_b_map(route,17);
    uxl_dc_panel(UXL_B_X0,UXL_C_PY,UXL_B_X1+1-UXL_B_X0,UXL_C_PH);
    for(unsigned k=0;k<4u;k++){
        int val=uxl_filter_value(v,k);
        unsigned norm=(unsigned)(k?val*127/100:(val+100)*127/200);
        int blocked=k==3u&&!v->harm&&!v->depth_key;
        uxl_c_vtrack(k,UXL_C_PY+28,UXL_C_PY+UXL_C_PH-14,norm,k?-1:63,k!=0u,v->hot,255u,blocked);
        uxl_c_legend(k,uxl_b_short(uxl_filter_label(v,k)),k!=0u,v->hot);
    }
    const char *cue=v->hot<4u?cues[v->hot]:"LIVE FX / MIX";
    if(v->hot==3u&&v->harm)cue="OCT FEEDBACK";
    if((v->hot==3u||v->hot>3u)&&!v->harm&&!v->depth_key)cue="";   /* the cross on DEPTH says it */
    uxl_b_text(150,UXL_C_PY+4,cue,T_TEXT);
    uxl_b_text(36,UXL_C_PY+4,v->filt<0?"LP":v->filt>0?"HP":"OFF",T_TEXT);
}
