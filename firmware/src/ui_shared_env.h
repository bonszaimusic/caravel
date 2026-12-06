/* SPDX-License-Identifier: GPL-3.0-only */
/* ENV shared body, 240px LCD, y28..198, used by PLAY and BUILD. Read-only
 * schematic of the configured host envelope for one key press: NOTE ON,
 * ATK, DEC, HOLD at SUS, NOTE OFF, REL from the level held at that moment.
 * Not a live voice phase and not an audio meter. Level is linear. Phase
 * widths are a log scale of the DSP coefficient's nominal time (each width
 * depends on its own knob only); HOLD has no time and a fixed width.
 * Track parameters: accent colour (the theme colour means global). */
typedef struct {
    uint8_t value[4], live[4];     /* live: spring position 0..127, 255 none */
    uint8_t quarter[4];            /* samples per quarter, 0 with SYNC off */
    uint8_t sync, ownenv, amp, cells, pending; /* pending: requested engine, 255 none */
    uint8_t track, hot, marked, interact;
} uxl_env_snap_t;

enum { UXL_ENV_X0 = 14, UXL_ENV_TOP = 101, UXL_ENV_BOT = 182, UXL_ENV_HOLD = 40,
       UXL_ENV_SEG = 60, UXL_ENV_FOOT = 183 };

/* log2 in Q8 (linear between powers of two) */
static uint32_t uxl_env_log2_q8(uint32_t v)
{
    if(v<2u)return 0u;
    uint32_t n=31u-(uint32_t)__builtin_clz(v);
    uint32_t f=n>=8u?(v>>(n-8u))&255u:(v<<(8u-n))&255u;
    return n*256u+f;
}
/* 2..60 px for 0..32 s */
static int32_t uxl_env_width(uint32_t samples)
{
    uint32_t ms=samples/(FS/1000u);
    int32_t seg=UXL_ENV_SEG-uxl_rail_inset();   /* PLAY: the plot leaves the rail columns free */
    return 2+(int32_t)clamp((int32_t)(uxl_env_log2_q8(ms+1u)*(uint32_t)(seg-2)/(15u*256u)),0,seg-2);
}
/* nominal times: ATK's linear step to full scale; DEC/REL ~99 % (4.6 time constants) */
static uint32_t uxl_env_attack_samples(uint32_t step)
{
    return step?((1u<<24)*(uint32_t)CTL+step-1u)/step:0u;
}
static uint32_t uxl_env_fall_samples(uint32_t coef)
{
    return coef?9646899u/coef:0u;
}
/* what is left (Q15) after `ticks` control ticks of env_tick's DEC/REL recurrence */
static uint32_t uxl_env_left(uint32_t coef,uint32_t ticks)
{
    uint32_t base=65536u-(coef>65535u?65535u:coef), r=32768u;
    while(ticks) {
        if(ticks&1u)r=(uint32_t)(((uint64_t)r*base)>>16);
        base=(uint32_t)(((uint64_t)base*base)>>16);
        ticks>>=1;
    }
    return r;
}
static int32_t uxl_env_y(uint32_t level_q15)
{
    return UXL_ENV_BOT-(int32_t)((level_q15*(uint32_t)(UXL_ENV_BOT-UXL_ENV_TOP)+16384u)>>15);
}
static void uxl_env_stroke(int32_t x0,int32_t y0,int32_t x1,int32_t y1,int hot,int dim)
{
    uint16_t c=hot?T_TEXT:dim?T_MID:T_ACCENT;
    cv_line_t(x0,y0,x1,y1,c,hot?4:2);
}
/* DEC (from full to sustain) or REL (from `from` to zero) over w pixels */
static void uxl_env_fall(int32_t x,int32_t w,uint32_t coef,uint32_t from,uint32_t to,int hot,int dim)
{
    uint32_t ticks=uxl_env_fall_samples(coef)/CTL;
    int32_t last=uxl_env_y(from);
    for(int32_t i=1;i<=w;i++) {
        uint32_t left=uxl_env_left(coef,ticks*(uint32_t)i/(uint32_t)w);
        int32_t y=uxl_env_y(to+(uint32_t)(((uint64_t)(from-to)*left)>>15));
        uxl_env_stroke(x+i-1,last,x+i,y,hot,dim);
        last=y;
    }
}
static void uxl_env_arc(int32_t cx,int32_t cy,uint32_t value)
{
    enum { R=15 };
    if(value>127u)value=127u;
    int32_t angle=(int32_t)(value*180u/127u);
    int32_t vx=-uxl_sin(90-angle), vy=-uxl_sin(angle);
    for(int32_t y=-R;y<=0;y++)
        for(int32_t x=-R;x<=R;x++) {
            int32_t d=x*x+y*y;
            int active=value && (value==127u || x*vy-y*vx>=0);
            if(d<=R*R && d>(active?11*11:13*13))cv_rect(cx+x,cy+y,1,1,active?T_ACCENT:T_MID);
        }
}
/* Same head, geometry and classes as uxl_control_slot, in the track colour.
 * A note-value (SYNC) control is discrete: no gauge. */
static void uxl_env_tile(int32_t x,int32_t y,uint32_t k,const uxl_env_snap_t *v,
                         const char *label,const char *formatted,int discrete)
{
    int32_t W=114-uxl_rail_inset();
    uxl_control_head(x,y,W,k,label,formatted,T_ACCENT,v->hot,v->marked,v->interact);
    if(discrete)return;
    int32_t cx=x+W-17, cy=y+18;
    int32_t a=(int32_t)(v->value[k]*180u/127u);
    uxl_env_arc(cx,cy,v->value[k]);
    cv_rect(cx-15*uxl_sin(90-a)/256-1,cy-15*uxl_sin(a)/256-1,3,3,T_TEXT);
    if(v->live[k]<=127u && v->live[k]!=v->value[k]) {
        a=(int32_t)(v->live[k]*180u/127u);
        cv_frame(cx-15*uxl_sin(90-a)/256-2,cy-15*uxl_sin(a)/256-2,5,5,T_TEXT);
    }
}
/* One line on what limits the picture; pending engine first. */
static const char *uxl_env_note(const uxl_env_snap_t *v)
{
    if(v->pending!=255u)return "ENGINE SWITCH PENDING";
    if(v->ownenv)return "ENGINE ENV: ADSR NOT AMP";
    if(v->amp)return "ENGINE ALSO SHAPES AMP";
    if(v->cells)return "DRONE CELLS: AMP W/O VEL";
    for(uint32_t k=0;k<4u;k++)
        if(v->live[k]<=127u && v->live[k]!=v->value[k])return "SPRING: SHAPE = SET VALUES";
    return v->sync?"SYNC: NOTE VALUES":"ENV PREVIEW, NOT LIVE";
}
/* coef: ATK step, DEC and REL coefficient (Q16), sustain Q24, as env_tick */
static void uxl_env_paint(const uxl_env_snap_t *v,const char *const label[4],
                          const char *const formatted[4],uint32_t attack,
                          uint32_t decay,uint32_t release,uint32_t sustain)
{
    const int32_t I=uxl_rail_inset(),X0=UXL_ENV_X0+I;
    for(uint32_t k=0;k<4u;k++)
        uxl_env_tile((k&1u)?122:4+I,k<2u?31:57,k,v,label[k],formatted[k],v->sync && k!=2u);
    cv_free_text(4+I,81,&AF_S,uxl_env_note(v),T_TEXT,T_BG,232-2*I);

    uint32_t sus=sustain>>9; /* Q15 */
    int dim=v->ownenv;
    int32_t wa=uxl_env_width(uxl_env_attack_samples(attack));
    int32_t wd=uxl_env_width(uxl_env_fall_samples(decay));
    int32_t wr=uxl_env_width(uxl_env_fall_samples(release));
    int32_t xa=X0+wa, xd=xa+wd, xh=xd+UXL_ENV_HOLD, xr=xh+wr;
    /* what DEC has not yet covered when HOLD starts (~1 %) */
    uint32_t held=sus+(uint32_t)(((uint64_t)(32768u-sus)*
        uxl_env_left(decay,uxl_env_fall_samples(decay)/CTL))>>15);

    /* level axis, zero line, phase and gate boundaries */
    cv_rect(X0-3,UXL_ENV_TOP,1,UXL_ENV_BOT-UXL_ENV_TOP+2,T_MID);
    cv_rect(X0-3,UXL_ENV_BOT+1,239-X0-2*I,1,T_MID);
    cv_rect(X0-6,UXL_ENV_TOP,3,1,T_MID);
    for(int32_t y=UXL_ENV_TOP;y<=UXL_ENV_BOT;y+=5) {
        cv_rect(xa,y,1,2,T_LINE);
        cv_rect(xd,y,1,2,T_LINE);
        cv_rect(xh,y,1,3,T_TEXT); /* NOTE OFF */
    }
    /* SUS is a level: its mark on the level axis */
    cv_rect(X0-9,uxl_env_y(sus)-(v->hot==2u?2:0),6,v->hot==2u?5:1,v->hot==2u?T_TEXT:T_ACCENT);

    uxl_env_stroke(X0,UXL_ENV_BOT,xa,uxl_env_y(32768u),v->hot==0u,dim);
    uxl_env_fall(xa,wd,decay,32768u,sus,v->hot==1u,dim);
    uxl_env_stroke(xd,uxl_env_y(held),xh,uxl_env_y(held),v->hot==2u,dim);
    uxl_env_fall(xh,wr,release,held,0u,v->hot==3u,dim);
    if(xr<234-I)cv_rect(xr,UXL_ENV_BOT,234-I-xr,1,T_MID);

    /* gate: key down from ON to OFF */
    cv_rect(X0,UXL_ENV_TOP-5,xh-X0,2,T_TEXT);
    cv_rect(X0,UXL_ENV_TOP-7,2,6,T_TEXT);
    cv_rect(xh-1,UXL_ENV_TOP-7,2,6,T_TEXT);

    cv_text(2+2*I,UXL_ENV_FOOT,&AF_S,"ON",T_TEXT);
    int32_t wh=text_w(&AF_S,"HOLD"), wo=text_w(&AF_S,"OFF");
    int32_t hx=(xd+xh-wh)/2;
    if(hx<24)hx=24;
    cv_text(hx,UXL_ENV_FOOT,&AF_S,"HOLD",v->hot==2u?T_TEXT:T_MID);
    int32_t ox=xh-wo/2;
    if(ox<hx+wh+4)ox=hx+wh+4;
    cv_text(ox,UXL_ENV_FOOT,&AF_S,"OFF",T_TEXT);
    cv_text(236-I-text_w(&AF_S,"LOG TIME"),UXL_ENV_TOP-9,&AF_S,"LOG TIME",T_MID);
}
