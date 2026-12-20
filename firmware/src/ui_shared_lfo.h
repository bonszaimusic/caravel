/* SPDX-License-Identifier: GPL-3.0-only */
/* LFO LIVE shared body, 240px LCD, y28..198. LIVE is RATE / PIT / FLT / AMP
 * of the selected track's LFO 1; it is not LFO SOURCE and not LFO DEST.
 * Read-only schematic of the configured source and of its direct targets: no
 * live phase and no audio meter. The wave is the DSP's own shape with the
 * configured polarity; a faster LFO shows more cycles (their number grows
 * with the square root of the rate, so it is not a time axis) and the bracket
 * is one of them (S&H: always four example steps, the generator is not read).
 * The cycle time is the one in force (SYNC: the note value, RATE not used).
 * BUILD's LFO and LFO SYNC pages use the same plot with their own four
 * parameters, PHS as a shift and FADE as its own ramp. Each direct target is a range on its own axis with
 * the end reached at the wave's TOP (solid mark) and the end reached at its
 * LOW, or at zero with UNI (hollow mark). Matrix routes and FADE are named,
 * not drawn.
 * Track parameters: accent colour (the theme colour means global). */
typedef struct {
    uint8_t rate, amp;
    int8_t pit, flt, shp;
    uint8_t live[4];               /* spring position 0..127, 255 none */
    uint8_t wave_pol, sync;        /* wave | pol << 4 | free-trigger << 5 */
    uint8_t phase, fade;
    uint8_t cycle[2];              /* centiseconds of one cycle, little endian */
    uint8_t span[2];               /* cycles the plot shows, Q8, little endian */
    uint8_t hot, marked, flags, track;
} uxl_lfo_snap_t;
/* PLAY keeps x0..7 and x232..239 free for the track rails (BUILD unchanged): UXL_I is 4 there, else 0 */
#define UXL_I uxl_rail_inset()
enum { UXL_LFO_MX_RATE = 1, UXL_LFO_MX_DEPTH = 2, UXL_LFO_MX_ROUTE = 4,
       UXL_LFO_INTERACT = 8, UXL_LFO_SECOND = 16,
       UXL_LFO_SHP_PENDING = 32, UXL_LFO_SHP_UNAVAILABLE = 64 }; /* BUILD LFO2 is a matrix source */
enum { UXL_LFO_X0 = 40, UXL_LFO_W = 194, UXL_LFO_TOP = 108, UXL_LFO_BOT = 149,
       UXL_LFO_ROW = 150, UXL_LFO_ROW_H = 11 };
/* BUILD source pages: taller plot, then FADE's ramp and the trigger line */
enum { UXL_LFO_BBOT = 170, UXL_LFO_FADE_Y = 172, UXL_LFO_FADE_W = 134, UXL_LFO_TRIG_Y = 186 };
/* destination axis (centre +- half) and the column of the two end values */
enum { UXL_LFO_AX = 85, UXL_LFO_AH = 36, UXL_LFO_VX = 128 };

/* The direct SHP amount remains editable/stored. Only unconditional engine
 * absence and a requested/effective transition qualify its range. */
static uint8_t uxl_lfo_shape_flags(uint32_t requested,uint32_t effective)
{
    if(requested!=effective)return UXL_LFO_SHP_PENDING;
    return effective==ENGI_PHYS&&!(CARAVEL_PHYS_BBD&&TSEL->p[P_E0]>=4)?UXL_LFO_SHP_UNAVAILABLE:0u;
}
static const char *uxl_lfo_shape_cue(uint8_t flags)
{
    if(flags&UXL_LFO_SHP_PENDING)return "ENGINE CHANGE PENDING";
    if(flags&UXL_LFO_SHP_UNAVAILABLE)return "NO SHP IN PHYS";
    return 0;
}
static uint32_t uxl_lfo_wave_of(const uxl_lfo_snap_t *v) { return v->wave_pol & 15u; }
static uint32_t uxl_lfo_uni(const uxl_lfo_snap_t *v) { return (v->wave_pol >> 4) & 1u; }
static int uxl_lfo_phase_unused(const uxl_lfo_snap_t *v) { return (v->wave_pol&32u) && !v->sync; }
/* NOTE resets at a new gated phrase, not on overlapping note-ons. FREE +
 * SYNC resets on transport start; fade is independent of the trigger mode. */
static const char *uxl_lfo_trigger_cue(const uxl_lfo_snap_t *v)
{
    return uxl_lfo_phase_unused(v)?"TRIG FREE: PHS NOT USED":
           (v->wave_pol&32u)?"TRIG FREE: PHS SET AT PLAY":"TRIG NOTE: PHS AT PHRASE START";
}
/* voice.c lfo_wave at phase ph, with its polarity step; S&H: example values */
static int32_t uxl_lfo_level(uint32_t wave,uint32_t uni,uint32_t ph,uint32_t cycle)
{
    static const int16_t SH[4]={11000,-24000,29000,-6000};
    int32_t v;
    switch(wave) {
    case 1: v=osc_tri(ph); break;
    case 2: v=(int32_t)(ph>>16)-32768; break;
    case 3: v=ph<0x80000000u?32767:-32767; break;
    case 4: v=SH[cycle&3u]; break;
    default: v=osc_sine(ph); break;
    }
    return uni?(v+32768)>>1:v;
}
static __attribute__((noinline)) uint32_t uxl_lfo_isqrt(uint32_t v)
{
    uint32_t x=0;
    for(uint32_t b=1u<<15;b;b>>=1)if((x|b)*(x|b)<=v)x|=b;
    return x;
}
/* Cycles shown (Q8) for a phase step per control block: about 0.45 at the
 * slowest RATE, 12.6 at the fastest; never less than a quarter cycle. */
static uint32_t uxl_lfo_span_of(uint32_t inc)
{
    uint32_t q=uxl_lfo_isqrt(inc)*74u/256u;
    return q<64u?64u:q>65535u?65535u:q;
}
/* Largest direct pitch offset in tenths of a semitone: lfo * amount * 3 >> 15
 * in 1/16 semitone, lfo full scale. */
static uint32_t uxl_lfo_pitch_tenths(int32_t amount)
{
    return (uint32_t)(amount<0?-amount:amount)*30u/16u;
}
static uint32_t uxl_lfo_amp_percent(uint32_t amount) { return (amount*100u+63u)/127u; }
static void uxl_lfo_add(char *to,uint32_t size,const char *s)
{
    uint32_t n=str_len(to);
    if(n+1u<size)str_cpy(to+n,s,size-n);
}
static void uxl_lfo_add_int(char *to,uint32_t size,int32_t v)
{
    char n[12];
    fmt_int(n,v);
    uxl_lfo_add(to,size,n);
}
static void uxl_lfo_add_tenths(char *to,uint32_t size,const char *sign,uint32_t t)
{
    uxl_lfo_add(to,size,sign);
    uxl_lfo_add_int(to,size,(int32_t)(t/10u));
    uxl_lfo_add(to,size,".");
    uxl_lfo_add_int(to,size,(int32_t)(t%10u));
}
/* The direct effect of one target at the wave's TOP and at its other end
 * (BI: LOW; UNI: zero). row: 0 PIT, 1 FLT, 2 AMP. Amount 0: top is the whole
 * statement and low is empty. */
static void uxl_lfo_effect(char *top,char *low,uint32_t size,uint32_t row,int32_t amount,uint32_t uni)
{
    top[0]=0;
    low[0]=0;
    if(!amount){ uxl_lfo_add(top,size,"NO DIRECT"); return; }
    if(row==0u) {
        uint32_t t=uxl_lfo_pitch_tenths(amount);
        uxl_lfo_add_tenths(top,size,amount>0?"+":"-",t);
        if(uni)uxl_lfo_add(low,size,"0");
        else uxl_lfo_add_tenths(low,size,amount>0?"-":"+",t);
        uxl_lfo_add(low,size,"ST");
    } else if(row==1u) {
        uxl_lfo_add(top,size,amount>0?"OPEN":"CLOSE");
        uxl_lfo_add(low,size,uni?"NONE":amount>0?"CLOSE":"OPEN");
    } else if(row==3u) { /* DEST SHP: signed shape offset, not a filter */
        uxl_lfo_add(top,size,amount>0?"PLUS":"MINUS");
        uxl_lfo_add(low,size,uni?"NONE":amount>0?"MINUS":"PLUS");
    } else {
        uxl_lfo_add(top,size,"-");
        uxl_lfo_add_int(top,size,(int32_t)uxl_lfo_amp_percent((uint32_t)amount));
        uxl_lfo_add(top,size,"%");
        uxl_lfo_add(low,size,"FULL");
    }
}
/* Pixel positions on the row's axis. PIT: +-12 semitones around the centre.
 * FLT: right opens, left closes, length by the stored amount (no unit). AMP:
 * level from silent (left) to full (right). neutral: where nothing happens. */
static void uxl_lfo_ends(uint32_t row,int32_t amount,uint32_t uni,int32_t *top,int32_t *low,int32_t *neutral)
{
    if(row==2u) {
        *neutral=*low=UXL_LFO_AX+UXL_LFO_AH;
        *top=*neutral-(int32_t)(uxl_lfo_amp_percent((uint32_t)amount)*(2u*UXL_LFO_AH)/100u);
        return;
    }
    int32_t d=row==0u?(int32_t)uxl_lfo_pitch_tenths(amount)*UXL_LFO_AH/120
                     :(amount<0?-amount:amount)*UXL_LFO_AH/64;
    if(amount<0)d=-d;
    *neutral=UXL_LFO_AX;
    *top=UXL_LFO_AX+d;
    *low=uni?UXL_LFO_AX:UXL_LFO_AX-d;
}
/* TOP: solid; LOW / zero: hollow. Shape, not colour (MONO). */
static void uxl_lfo_mark(int32_t x,int32_t y,int top)
{
    if(top)cv_rect(x-1,y-3,3,7,T_TEXT);
    else cv_frame(x-3,y-3,7,7,T_TEXT);
}
static void uxl_lfo_range(uint32_t row,int32_t y,int32_t amount,uint32_t uni)
{
    char top[16], low[16];
    int32_t a, b, n, mid=y+7;
    uxl_lfo_effect(top,low,sizeof top,row,amount,uni);
    uxl_lfo_ends(row,amount,uni,&a,&b,&n);
    cv_rect(UXL_LFO_AX-UXL_LFO_AH,mid,2*UXL_LFO_AH+1,1,T_MID);
    cv_rect(n,mid-4,1,9,T_MID);
    if(!amount) {
        cv_text(UXL_LFO_VX,y,&AF_S,top,T_MID);
        return;
    }
    cv_rect(a<b?a:b,mid-1,(a<b?b-a:a-b)+1,3,T_ACCENT);
    uxl_lfo_mark(b,mid,0);
    uxl_lfo_mark(a,mid,1);
    int32_t x=UXL_LFO_VX;
    uxl_lfo_mark(x+3,mid,1);
    cv_text(x+9,y,&AF_S,top,T_TEXT);
    x+=9+text_w(&AF_S,top)+5;
    uxl_lfo_mark(x+3,mid,0);
    cv_text(x+9,y,&AF_S,low,T_TEXT);
}
/* One line on what limits the picture. */
static void uxl_lfo_note(const uxl_lfo_snap_t *v,char *out,uint32_t size)
{
    const char *s="SETTINGS PREVIEW, NOT LIVE";
    out[0]=0;
    if(v->sync) {
        uxl_lfo_add(out,size,"SYNC ");
        uxl_lfo_add(out,size,N_LSYNC[v->sync%NELEM(N_LSYNC)]);
        uxl_lfo_add(out,size,": RATE NOT USED");
        return;
    }
    if(v->flags&UXL_LFO_SECOND)s="MATRIX SOURCE";                   /* (rule 4: the state only, no "SEE MOD") */
    else if(v->flags&UXL_LFO_MX_RATE)s="MATRIX ALSO MOVES RATE";
    else if(v->flags&UXL_LFO_MX_DEPTH)s="MATRIX SCALES LFO DEPTH";
    else if(v->flags&UXL_LFO_MX_ROUTE)s="MORE VIA MATRIX, SEE MOD";
    else if(v->fade)s="FADE IN: NEW PHRASE";
    for(uint32_t k=0;k<4u;k++) {
        int32_t set=k==0u?v->rate:k==1u?v->pit+64:k==2u?v->flt+64:v->amp;
        if(v->live[k]<=127u && v->live[k]!=set)s="SPRING: PICTURE = SET VALUES";
    }
    uxl_lfo_add(out,size,s);
}
static void uxl_lfo_bar(int32_t x,int32_t y,int32_t value,int32_t live)
{
    /* 31px bipolar bar in the arc's space, -64..63 around its neutral */
    int32_t nx=x+(64*30)/127, vx=x+((value+64)*30)/127;
    cv_rect(x,y+16,31,2,T_MID);
    if(vx!=nx)cv_rect(vx<nx?vx:nx,y+15,vx<nx?nx-vx+1:vx-nx+1,4,T_ACCENT);
    cv_rect(nx,y+12,1,9,T_TEXT);
    cv_rect(vx-1,y+15,3,4,T_TEXT);
    if(live<=127)cv_frame(x+live*30/127-1,y+9,3,3,T_TEXT);
}
/* K1..K4 in the track colour. With SYNC the stored RATE can still be turned
 * but does not act: grey, no gauge. */
static void uxl_lfo_tile(uint32_t k,const uxl_lfo_snap_t *v,const char *label,const char *formatted)
{
    const int32_t W=114-UXL_I;
    int32_t x=(k&1u)?122:4+UXL_I, y=k<2u?31:57, cx=x+W-17, cy=y+18;
    int blocked=k==0u && v->sync;
    uxl_control_head(x,y,W,k,label,formatted,blocked?T_MID:T_ACCENT,v->hot,v->marked,0);
    if(blocked)return;
    if(k==1u||k==2u) {
        uxl_lfo_bar(x+W-32,y,k==1u?v->pit:v->flt,v->live[k]<=127u?v->live[k]:255);
        return;
    }
    uint32_t value=k?v->amp:v->rate;
    int32_t a=(int32_t)(value*180u/127u);
    uxl_env_arc(cx,cy,value);
    cv_rect(cx-15*uxl_sin(90-a)/256-1,cy-15*uxl_sin(a)/256-1,3,3,T_TEXT);
    if(v->live[k]<=127u && v->live[k]!=value) {
        a=(int32_t)(v->live[k]*180u/127u);
        cv_frame(cx-15*uxl_sin(90-a)/256-2,cy-15*uxl_sin(a)/256-2,5,5,T_TEXT);
    }
}
/* rows: the TOP / LOW marks the destination rows refer to (PLAY); without
 * them the configured PHS is shown against the unshifted wave (BUILD). */
static __attribute__((noinline)) void uxl_lfo_plot(const uxl_lfo_snap_t *v,int32_t top,int32_t bot,int rows)
{
    uint32_t wave=uxl_lfo_wave_of(v), uni=uxl_lfo_uni(v);
    /* S&H holds one value per cycle: four example steps at any rate */
    uint32_t span=wave==4u?1024u:(uint32_t)v->span[0]|(uint32_t)v->span[1]<<8;
    if(!span)span=256u;
    const int32_t WW=UXL_LFO_W-UXL_I;
    int32_t w=wave==4u?WW/4*4:WW;
    int32_t per=(int32_t)(((uint32_t)w*256u+span/2u)/span);
    /* NOTE trigger restarts at PHS when no voice is gated (voice.c); FREE
     * with SYNC at PLAY (seq.c). FREE without SYNC has no fixed start. */
    uint32_t start=uxl_lfo_phase_unused(v)?0u:(uint32_t)(v->phase&127u)<<25;
    int32_t zero=uni?bot:(top+bot)/2;
    int32_t amp=uni?bot-top:(bot-top)/2;
    int32_t last=0;
    /* the waveform levels */
    cv_rect(UXL_LFO_X0-3,top,1,bot-top+1,T_MID);
    cv_rect(UXL_LFO_X0-3,zero,w+4,1,T_MID);
    for(int32_t x=UXL_LFO_X0;x<UXL_LFO_X0+WW;x+=6)cv_rect(x,top,2,1,T_LINE);
    if(!uni)
        for(int32_t x=UXL_LFO_X0;x<UXL_LFO_X0+WW;x+=6)cv_rect(x,bot,2,1,T_LINE);
    cv_text(2+2*UXL_I,top-5,&AF_S,"TOP",T_TEXT);
    if(rows)uxl_lfo_mark(UXL_LFO_X0-9,top+2,1);
    if(!uni)cv_text(16,zero-7,&AF_S,"0",T_MID);
    cv_text(uni?16:2+2*UXL_I,bot-12,&AF_S,uni?"0":"LOW",T_TEXT);
    if(rows)uxl_lfo_mark(UXL_LFO_X0-9,bot-3,0);
    for(uint32_t c=0;;c++) {
        int32_t x=(int32_t)(c*(uint32_t)w*256u/span);
        if(x>w)break;
        for(int32_t y=top;y<=bot;y+=5)cv_rect(UXL_LFO_X0+x,y,1,2,T_LINE);
    }
    int shifted=!rows && start && wave!=4u;
    for(int32_t i=0;i<=w;i++) {
        uint64_t pos=(((uint64_t)(uint32_t)i*span)<<24)/(uint32_t)w;
        if(i==w)pos--;
        uint32_t c=(uint32_t)(pos>>32);
        int32_t y=zero-uxl_lfo_level(wave,uni,start+(uint32_t)pos,c)*amp/32768;
        if(i)cv_line_t(UXL_LFO_X0+i-1,last,UXL_LFO_X0+i,y,T_ACCENT,v->hot==0u?4:2);
        if(shifted && !(i%3))
            cv_rect(UXL_LFO_X0+i,zero-uxl_lfo_level(wave,uni,(uint32_t)pos,c)*amp/32768,1,1,T_MID);
        last=y;
    }
    if(shifted)
        cv_rect(UXL_LFO_X0-3,zero-uxl_lfo_level(wave,uni,start,0)*amp/32768-3,7,7,T_TEXT);
    /* the bracket is one cycle: what RATE or SYNC sets; it has no right end
     * where less than a whole cycle is shown */
    cv_rect(UXL_LFO_X0,top-3,(per<w?per:w)+1,v->hot==0u?2:1,T_TEXT);
    cv_rect(UXL_LFO_X0,top-5,1,5,T_TEXT);
    if(per<=w)cv_rect(UXL_LFO_X0+per,top-5,1,5,T_TEXT);
}
/* wave, polarity and the time of one cycle */
static __attribute__((noinline)) void uxl_lfo_cycle_line(const uxl_lfo_snap_t *v,const char *wave)
{
    char line[40];
    uint32_t cs=(uint32_t)v->cycle[0]|(uint32_t)v->cycle[1]<<8;
    line[0]=0;
    uxl_lfo_add(line,sizeof line,wave);
    uxl_lfo_add(line,sizeof line,uxl_lfo_uni(v)?"  UNI  ":"  BI  ");
    uxl_lfo_add_int(line,sizeof line,(int32_t)(cs/100u));
    uxl_lfo_add(line,sizeof line,".");
    uxl_lfo_add_int(line,sizeof line,(int32_t)(cs/10u%10u));
    uxl_lfo_add_int(line,sizeof line,(int32_t)(cs%10u));
    uxl_lfo_add(line,sizeof line,"s/CYCLE");
    if(uxl_lfo_wave_of(v)==4u)uxl_lfo_add(line,sizeof line,"  EXAMPLE");
    cv_free_text(4+UXL_I,91,&AF_S,line,T_ACCENT,T_BG,232-2*UXL_I);
}
/* BUILD LFO (page 0: RATE WAVE PHS FADE) and LFO SYNC (page 1: SYNC TRIG POL).
 * A parameter that does not act now is grey and has no gauge: RATE with SYNC,
 * PHS with TRIG FREE and SYNC off (with SYNC it is set at PLAY). FADE has its own ramp on a log time axis (the stored
 * value), it is not drawn onto the wave. */
static __attribute__((noinline)) void uxl_lfo_build_paint(const uxl_lfo_snap_t *v,uint32_t page,
        const char *const label[4],const char *const formatted[4],const char *wave)
{
    char line[40];
    int unused=uxl_lfo_phase_unused(v);
    for(uint32_t k=0;k<(page?3u:4u);k++) {
        int32_t x=(k&1u)?122:4+UXL_I, y=k<2u?31:57, cx=x+114-UXL_I-17, cy=y+18;
        int blocked=!page && ((k==0u && v->sync) || (k==2u && unused));
        uxl_control_head(x,y,114-UXL_I,k,label[k],formatted[k],blocked?T_MID:T_ACCENT,v->hot,v->marked,
                         !!(v->flags&UXL_LFO_INTERACT));
        if(page || blocked || k==1u)continue;
        uint32_t value=k==0u?v->rate:k==2u?v->phase:v->fade;
        int32_t a=(int32_t)(value*180u/127u);
        uxl_env_arc(cx,cy,value);
        cv_rect(cx-15*uxl_sin(90-a)/256-1,cy-15*uxl_sin(a)/256-1,3,3,T_TEXT);
    }
    uxl_lfo_note(v,line,sizeof line);
    cv_free_text(4+UXL_I,80,&AF_S,line,T_TEXT,T_BG,232-2*UXL_I);
    uxl_lfo_cycle_line(v,wave);
    uxl_lfo_plot(v,UXL_LFO_TOP,UXL_LFO_BBOT,0);

    int32_t f=(int32_t)(v->fade&127u)*UXL_LFO_FADE_W/127, base=UXL_LFO_FADE_Y+11;
    cv_text(4+UXL_I,UXL_LFO_FADE_Y,&AF_S,"FADE",v->fade?T_ACCENT:T_MID);
    cv_rect(UXL_LFO_X0,base,UXL_LFO_FADE_W,1,T_LINE);
    for(int32_t i=0;i<UXL_LFO_FADE_W;i++) {
        int32_t h=i<f?i*8/f:8;
        cv_rect(UXL_LFO_X0+i,base-h,1,1,T_TEXT);
        if(i<f)cv_rect(UXL_LFO_X0+i,base-h,1,h+1,T_ACCENT);
    }
    cv_text(UXL_LFO_X0+UXL_LFO_FADE_W+6,UXL_LFO_FADE_Y,&AF_S,"LOG TIME",T_MID);
    cv_free_text(4+UXL_I,UXL_LFO_TRIG_Y,&AF_S,uxl_lfo_trigger_cue(v),T_MID,T_BG,232-2*UXL_I);
}
/* label/formatted: K1..K4 as the real formatters give them; shp: SHP's */
static void uxl_lfo_paint(const uxl_lfo_snap_t *v,const char *const label[4],
                          const char *const formatted[4],const char *wave,const char *shp)
{
    char line[40];
    for(uint32_t k=0;k<4u;k++)uxl_lfo_tile(k,v,label[k],formatted[k]);
    uxl_lfo_note(v,line,sizeof line);
    cv_free_text(4+UXL_I,80,&AF_S,line,T_TEXT,T_BG,232-2*UXL_I);

    uxl_lfo_cycle_line(v,wave);
    uxl_lfo_plot(v,UXL_LFO_TOP,UXL_LFO_BOT,1);

    static const char *const ROW[4]={"K2 PIT","K3 FLT","K4 AMP","SHP"};
    const int32_t amount[3]={v->pit,v->flt,v->amp};
    for(uint32_t r=0;r<4u;r++) {
        int32_t y=UXL_LFO_ROW+(int32_t)r*UXL_LFO_ROW_H;
        cv_text(4+UXL_I,y,&AF_S,ROW[r],r<3u?T_ACCENT:T_MID);
        if(r<3u) {
            uxl_lfo_range(r,y,amount[r],uxl_lfo_uni(v));
            if(v->hot==r+1u)cv_frame(UXL_I?8:1,y+1,UXL_I?224:238,UXL_LFO_ROW_H+2,T_TEXT);
        } else {
            line[0]=0;
            const char *cue=uxl_lfo_shape_cue(v->flags);
            uxl_lfo_add(line,sizeof line,v->shp?shp:"NO DIRECT");
            uxl_lfo_add(line,sizeof line,"  ");
            uxl_lfo_add(line,sizeof line,cue?cue:"ON LFO DEST");
            cv_free_text(49,y,&AF_S,line,T_MID,T_BG,188);
        }
    }
}

/* DEST's own K order. Reuse the configured source plot and the existing
 * nominal endpoint semantics, never the LIVE knob-to-destination mapping. */
static void uxl_lfo_dest_note(const uxl_lfo_snap_t *v,char *out,uint32_t size)
{
    const int32_t value[4]={v->pit+64,v->flt+64,v->shp+64,v->amp};
    const char *cue="LFO1: SET RANGES, NOT LIVE";
    if(v->flags&UXL_LFO_MX_RATE)cue="MATRIX ALSO MOVES RATE";
    else if(v->flags&UXL_LFO_MX_DEPTH)cue="MATRIX SCALES LFO DEPTH";
    else if(v->flags&UXL_LFO_MX_ROUTE)cue="MORE VIA MATRIX, SEE MOD";
    else if(v->fade)cue="FADE IN: NEW PHRASE";
    for(uint32_t k=0;k<4u;k++)
        if(v->live[k]<=127u && v->live[k]!=value[k])cue="SPRING: PICTURE = SET VALUES";
    str_cpy(out,cue,size);
}
static __attribute__((noinline)) void uxl_lfo_dest_paint(const uxl_lfo_snap_t *v,
             const char *const label[4],const char *const formatted[4],const char *wave)
{
    const int32_t amount[4]={v->pit,v->flt,v->shp,v->amp};
    static const uint8_t kind[4]={0u,1u,3u,2u};
    static const char *const row[4]={"K1 PIT","K2 FLT","K3 SHP","K4 AMP"};
    char line[40];
    const char *shape_cue=uxl_lfo_shape_cue(v->flags);
    for(uint32_t k=0;k<4u;k++){
        int32_t x=(k&1u)?122:4+UXL_I,y=k<2u?31:57;
        int blocked=k==2u&&shape_cue;
        uxl_control_head(x,y,114-UXL_I,k,label[k],formatted[k],blocked?T_MID:T_ACCENT,v->hot,v->marked,
                         !!(v->flags&UXL_LFO_INTERACT));
        if(blocked)continue;
        if(k<3u)uxl_lfo_bar(x+82-UXL_I,y,amount[k],v->live[k]);
        else {
            int32_t cx=x+97-UXL_I,cy=y+18,a=amount[k]*180/127;
            uxl_env_arc(cx,cy,amount[k]);
            cv_rect(cx-15*uxl_sin(90-a)/256-1,cy-15*uxl_sin(a)/256-1,3,3,T_TEXT);
            if(v->live[k]<=127u && v->live[k]!=amount[k]){
                a=v->live[k]*180/127;
                cv_frame(cx-15*uxl_sin(90-a)/256-2,cy-15*uxl_sin(a)/256-2,5,5,T_TEXT);
            }
        }
    }
    uxl_lfo_dest_note(v,line,sizeof line);
    cv_free_text(4+UXL_I,80,&AF_S,line,T_TEXT,T_BG,232-2*UXL_I);
    uxl_lfo_cycle_line(v,wave);
    uxl_lfo_snap_t source=*v;
    source.hot=255u; /* K1 is PIT, not RATE. */
    uxl_lfo_plot(&source,UXL_LFO_TOP,UXL_LFO_BOT,1);
    for(uint32_t k=0;k<4u;k++){
        int32_t y=UXL_LFO_ROW+(int32_t)k*UXL_LFO_ROW_H;
        int blocked=k==2u&&shape_cue;
        cv_text(4+UXL_I,y,&AF_S,row[k],blocked?T_MID:T_ACCENT);
        if(blocked)cv_free_text(49,y,&AF_S,shape_cue,T_MID,T_BG,188);
        else uxl_lfo_range(kind[k],y,amount[k],uxl_lfo_uni(v));
        if(v->hot==k)cv_frame(UXL_I?8:1,y+1,UXL_I?224:238,UXL_LFO_ROW_H+2,T_TEXT);
    }
}
