/* SPDX-License-Identifier: GPL-3.0-only */
/* CHORUS shared body, 240px LCD. Read-only configured route and modulation
 * geometry (not PCM, not two measured audio channels). Both modes supply the
 * same snapshot and use the same renderer. The shell owns status and gestures. */
typedef struct {
    uint8_t rate, depth, send, track, gate, others, hot, marked, interact;
    uint8_t dry, aux, rev, stasis, rev_type, record_gate, grain_gate, feed, strength, hall, dly_mix;
    uint8_t arch_v2, shm_bus; /* configured A/B route, not an audio meter */
    uint8_t wet, wmix;        /* the SENDS page's K3 and K4 (core.h P_WET, P_WMIX; a PARALLEL track: the ones its mix stands for) */
} uxl_chorus_view_t;

/* Shared graph ends before the independent PLAY shell. */
enum { UXL_CHO_BODY_END=198, UXL_CHO_ACTION_Y=199,
       UXL_CHO_CAPTURE_Y=218, UXL_CHO_CAPTURE_H=10, UXL_CHO_MESSAGE_Y=226 };   /* (message: 226, not 228, its ink
                                                 * ([ ] and descenders) ended under the screen: HOLD [SAVE] UNDO was cut;
                                                 * guess test 2026-12-18) */
/* Four physical action keys in a single row; use the actual font widths,
 * not four fixed columns (RANDOM alone exceeds 59px). */
static __attribute__((unused)) int uxl_chorus_action_positions(const char *const label[4], int32_t x[4])
{
    int32_t w[4], total=0, pos=4;
    for(uint32_t i=0;i<4u;i++) { w[i]=text_w(&AF_S,label[i]); total+=w[i]; }
    if(total>220) return 0; /* keep at least four pixels between labels */
    for(uint32_t i=0;i<4u;i++) {
        x[i]=pos+(232-total)*(int32_t)i/3;
        pos+=w[i];
    }
    return 1;
}

/* A completed save does not occupy FX space. Pending RAM commits and
 * all other messages must remain visible. */
static int uxl_chorus_notice(const char *s)
{
    return s[0] && !str_eq(s,"SAVED") && !str_eq(s,"SAVED: SOUND+HOME+PAIR");
}
/* No empty capture strip. A live window is meaningful while playing,
 * and recording, loop/wait, full and pending states always take priority. */
static int uxl_chorus_capture_visible(int state,int full,int pending,int rec,int live)
{
    return state||full||pending||rec||live;
}

/* Schematic only: period = 135/(1+rate/127*5) px (one to six cycles across the
 * 135px trace), amplitude = depth% * .30 (widened from v7.6 for legibility).
 * Q8 period preserves the subpixel geometry at fast rates. */
enum { UXL_CHO_AMP=30 };
static int32_t uxl_chorus_period_q8(uint32_t rate)
{
    if (rate > 127u) rate = 127u;
    return (int32_t)((135u * 127u * 256u) / (127u + 5u * rate));
}
static int32_t uxl_chorus_wave_y(uint32_t rate, uint32_t depth, int32_t x, uint32_t j)
{
    if (depth > 127u) depth = 127u;
    int32_t a = (x * 360 * 256) / uxl_chorus_period_q8(rate) + (j ? 46 : 0);
    int32_t v = uxl_sin(a) * (int32_t)depth * UXL_CHO_AMP;
    return 137 + (v >= 0 ? v + 16256 : v - 16256) / 32512;
}
static void uxl_chorus_rail(int32_t x0, int32_t x1, int32_t y, uint16_t c)
{
    cv_line(x0, y-2, x1, y-2, c);
    cv_line(x0, y+2, x1, y+2, c);
}
/* Device scope rule: selected-track paths use ACCENT (cyan), global paths
 * use THEME (orange); single/double rails distinguish scope in MONO.
 * Input styling describes configured send and a real closed track gate;
 * global rails never claim silence merely because this track sends zero. */
static void uxl_chorus_send_line(int32_t x0, int32_t x1, int32_t y, const uxl_chorus_view_t *v)
{
    uint32_t pct = (v->send * 100u + 63u) / 127u;
    int32_t w = !pct || v->gate ? 1 : pct < 34u ? 1 : pct < 68u ? 2 : 3;
    uint16_t c = !pct || v->gate ? T_DIM : T_ACCENT;
    for (int32_t x=x0; x<=x1; x++) {
        uint32_t i=(uint32_t)(x-x0);
        if (!pct || v->gate ? i%6u==0u : pct<34u ? i%7u<3u : pct<68u ? i%10u<7u : 1)
            cv_rect(x,y-w/2,1,w,c);
    }
    if (v->gate) {
        int32_t x=(x0+x1)/2;
        cv_rect(x-4,y-4,9,9,T_BG);
        cv_line(x-3,y-3,x+3,y+3,T_TEXT);
        cv_line(x-3,y+3,x+3,y-3,T_TEXT);
    }
}
static void uxl_chorus_arrow(int32_t x,int32_t y,uint16_t c)
{
    cv_line(x-5,y-3,x,y,c); cv_line(x-5,y+3,x,y,c);
}
static void uxl_chorus_port(int32_t x,int32_t y)
{
    cv_rect(x-4,y-4,9,9,T_BG);
    cv_frame(x-4,y-4,9,9,T_THEME);
    uxl_chorus_arrow(x+2,y,T_THEME);
}
#include "ui_shared_control.h"
/* Compatibility entry points: other compact FX bodies retain their
 * existing caller and the renderer fixture retains the arc probe. */
static inline void uxl_chorus_value_arc(int32_t cx,int32_t cy,uint32_t value)
{
    uxl_control_value_arc(cx,cy,value);
}
static void uxl_chorus_badge(int32_t x,int32_t y,int32_t w,uint32_t k,
                             uint32_t value,const char *label,const char *formatted,
                             const uxl_chorus_view_t *v)
{
    uxl_control_badge(x,y,w,k,value,label,formatted,v->hot,v->marked,v->interact);
}
/* Four configured parallel track routes. These are topology and gain/gate
 * cues, not audio meters. A dimmed selected-track input never dims another
 * track's global bus. STASIS and conventional delay are mutually exclusive. */
static void uxl_chorus_mini_local(int32_t x0,int32_t x1,int32_t y,uint8_t gain,uint8_t gate)
{
    for(int32_t x=x0;x<=x1;x++) {
        uint32_t i=(uint32_t)(x-x0);
        if(gate || !gain ? i%5u==0u : gain<43u ? i%5u<2u : gain<86u ? i%7u<5u : 1)
            cv_rect(x,y,1,1,gate||!gain?T_DIM:T_ACCENT);
    }
    if(gate) {
        int32_t x=(x0+x1)/2;
        cv_line(x-2,y-2,x+2,y+2,T_TEXT);
        cv_line(x-2,y+2,x+2,y-2,T_TEXT);
    }
}
/* SENDS' tall map: the lane's height is the configured amount, 1..17 px. A
 * setting, not an audio meter; zero and a closed gate keep the dotted line. */
static __attribute__((noinline)) void uxl_chorus_mini_amount(int32_t x0,int32_t x1,int32_t y,uint8_t gain,uint8_t gate)
{
    if(gate || !gain){ uxl_chorus_mini_local(x0,x1,y,gain,gate); return; }
    int32_t h=1+((int32_t)(gain>127u?127u:gain)*16+63)/127;
    cv_rect(x0,y-h/2,x1-x0+1,h,T_ACCENT);
}
static void uxl_chorus_mini_lane(int tall,int32_t x0,int32_t x1,int32_t y,uint8_t gain,uint8_t gate)
{
    if(tall)uxl_chorus_mini_amount(x0,x1,y,gain,gate);
    else uxl_chorus_mini_local(x0,x1,y,gain,gate);
}
static void uxl_chorus_mini_rail(int32_t x0,int32_t x1,int32_t y,uint16_t col)
{
    cv_line(x0,y-1,x1,y-1,col); cv_line(x0,y+1,x1,y+1,col);
}
/* Node border and ink fit within a lane, with a full blank row between
 * CHO and STS boxes. Connect at the edge, never through another label. */
static void uxl_chorus_mini_node(int32_t x,int32_t y,int32_t w,const char *name,int focus)
{
    cv_rect(x,y-6,w,12,T_SURF);
    cv_frame(x,y-6,w,12,focus?T_TEXT:T_THEME);
    cv_text_on(x+(w-text_w(&AF_S,name))/2,y-8,&AF_S,name,T_THEME,T_SURF);
}
static void uxl_chorus_mini_port(int32_t x,int32_t y)
{
    cv_frame(x-2,y-2,5,5,T_THEME);
}
/* focus: 0 none, 1 CHO, 2 DLY, 3 SENDS (no node focus, tall lanes) */
static void uxl_chorus_minimap_focus(const uxl_chorus_view_t *v,int focus)
{
    enum { PORT=68, MIX=230, SPLIT=158 };
    const int tall=focus==3;
    const int32_t DR=tall?48:35, CH=tall?65:47, ST=tall?83:61, RV=tall?101:76;
    const char *reverb=v->rev_type==0u?"ROOM":v->rev_type==1u?"SPR":"HALL";
    uint16_t grain=v->grain_gate||!v->strength?T_MID:T_THEME;
    uint16_t feed=v->grain_gate||!v->strength||!v->feed?T_MID:T_THEME;
    int shm=v->arch_v2&&v->rev_type==4u;
    uint16_t hall=(v->arch_v2||v->stasis==1u)&&!v->hall?T_MID:T_THEME;
    const int32_t label_x = tall ? 10 : 4;
    const int32_t lane_x = tall ? 55 : 33;
    if (tall) {
        /* DIST acts on the track before the dry mix and every local send.
         * These taps mark track scope; global returns are drawn separately. */
        uint16_t dist = v->hot == 0u ? T_TEXT : T_ACCENT;
        cv_frame(4,28,55,15,dist);
        cv_text(8,28,&AF_S,"K1 DIST",dist);
        cv_line(4,43,4,RV,T_ACCENT);
        cv_line(4,DR,8,DR,T_ACCENT);
        cv_line(4,CH,8,CH,T_ACCENT);
        cv_line(4,ST,8,ST,T_ACCENT);
        cv_line(4,RV,8,RV,T_ACCENT);
    }
    cv_text(label_x,DR-7,&AF_S,"DRY",T_ACCENT);
    cv_text(label_x,CH-7,&AF_S,tall?"K2 CHO":"CHO",tall&&v->hot==1u?T_TEXT:T_ACCENT);
    const char *aux = shm ? (tall ? "K3 SHM" : "SHM") :
                      v->stasis == 1u ? (tall ? "K3 STS" : "STS") :
                      tall ? "K3 DLY" : "DLY";
    cv_text(label_x,ST-7,&AF_S,aux,v->stasis==2u?T_DIM:tall&&v->hot==2u?T_TEXT:T_ACCENT);
    cv_text(label_x,RV-7,&AF_S,tall?"K4 REV":"REV",tall&&v->hot==3u?T_TEXT:T_ACCENT);
    uxl_chorus_mini_local(lane_x,MIX-1,DR,v->dry,v->gate);
    uxl_chorus_mini_lane(tall,lane_x,PORT-3,CH,v->send,v->gate);
    if(shm) {
        int32_t lane=v->shm_bus?ST+7:ST-6;
        uint8_t gain=v->feed?v->aux:0;
        uxl_chorus_mini_lane(tall,lane_x,56,ST,gain,v->gate);
        cv_line(56,ST,56,lane,gain&&!v->gate?T_ACCENT:T_DIM);
        uxl_chorus_mini_local(57,PORT-3,lane,gain,v->gate);
    } else uxl_chorus_mini_lane(tall,lane_x,PORT-3,ST,v->aux,v->gate||v->stasis==2u);
    uxl_chorus_mini_lane(tall,lane_x,PORT-3,RV,v->rev,v->gate);
    /* The shared sum is an explicit bus; all input junctions terminate
     * at it. Do not brighten closed branches merely to mark a junction. */
    cv_line(MIX,DR,MIX,RV,T_THEME);cv_line(MIX+2,DR,MIX+2,RV,T_THEME);
    cv_rect(MIX-1,DR,4,1,T_THEME);
    uxl_chorus_mini_port(PORT,CH);
    uxl_chorus_mini_rail(PORT+2,82,CH,T_THEME);
    uxl_chorus_mini_rail(118,MIX,CH,T_THEME);
    cv_rect(MIX,CH-1,3,3,T_THEME);
    uxl_chorus_mini_node(82,CH,37,"CHO",focus==1);
    if(shm) {
        /* Two independent global pitch histories, shared FEED to REV only.
         * The local send enters its configured bank; the other can carry
         * other tracks or a tail. Do not draw a direct SHIMMER return. */
        uint16_t shfeed=v->feed?T_THEME:T_MID;
        for(int32_t y=ST-6;y<=ST+7;y+=13) {
            uxl_chorus_mini_port(PORT,y);
            uxl_chorus_mini_rail(PORT+2,125,y,T_THEME);
            uxl_chorus_mini_rail(149,SPLIT,y,shfeed);
            /* 11px frame encloses 9px ink; two empty rows separate A/B. */
            const char *bank=y==ST-6?"A":"B";
            cv_rect(125,y-6,25,11,T_SURF);
            cv_frame(125,y-6,25,11,T_THEME);
            cv_text_on(125+(25-text_w(&AF_S,bank))/2,y-8,&AF_S,bank,T_THEME,T_SURF);
        }
        cv_line(SPLIT,ST-7,SPLIT,RV-1,shfeed);
        cv_line(SPLIT+2,ST-5,SPLIT+2,RV-1,shfeed);
        cv_rect(SPLIT-1,ST+6,4,3,shfeed);
        cv_text(165,ST+1,&AF_S,"FEED",shfeed);
    } else if(v->stasis!=2u) {
        uxl_chorus_mini_port(PORT,ST);
        uxl_chorus_mini_rail(PORT+2,82,ST,T_THEME);
        if(v->stasis==1u) {
            uxl_chorus_mini_rail(110,120,ST,T_THEME);
            uxl_chorus_mini_rail(148,MIX,ST,grain);
            /* FEED originates downstream of the common STR/grain gate,
             * then joins the global REV bus (not the local REV send). */
            cv_line(SPLIT,ST+1,SPLIT,RV-1,feed);
            cv_line(SPLIT+2,ST+1,SPLIT+2,RV-1,feed);
            cv_rect(SPLIT-1,ST-1,4,3,grain);
            cv_text(165,ST+1,&AF_S,"FEED",feed);
            if(v->grain_gate) {
                cv_rect(150,ST-2,5,5,T_BG);
                cv_line(150,ST-2,154,ST+2,T_TEXT);
                cv_line(150,ST+2,154,ST-2,T_TEXT);
            }
            if(v->record_gate) {
                cv_line(75,ST-2,79,ST+2,T_TEXT);
                cv_line(75,ST+2,79,ST-2,T_TEXT);
            }
            uxl_chorus_mini_node(82,ST,29,"REC",0);
            uxl_chorus_mini_node(120,ST,29,"GRN",0);
            cv_rect(MIX,ST-1,3,3,grain);
        } else {
            uint16_t delay=v->dly_mix?T_THEME:T_MID;
            uxl_chorus_mini_rail(118,MIX,ST,delay);
            uxl_chorus_mini_node(82,ST,37,"DLY",focus==2);
            cv_rect(MIX,ST-1,3,3,delay);
        }
    }
    uxl_chorus_mini_port(PORT,RV);
    uxl_chorus_mini_rail(PORT+2,197,RV,T_THEME);
    if(shm||v->stasis==1u) cv_rect(SPLIT-1,RV-1,4,3,T_THEME);
    uxl_chorus_mini_rail(228,MIX,RV,hall);
    uxl_chorus_mini_node(197,RV,32,v->arch_v2||v->stasis==1u?"HALL":v->stasis==2u?"STS":reverb,0);
    cv_rect(MIX,RV-1,3,3,hall);
    cv_line(MIX+2,CH,239,CH,T_THEME);uxl_chorus_arrow(239,CH,T_THEME);
    cv_rect(0,tall?110:83,240,1,T_LINE);
}
static void uxl_chorus_minimap(const uxl_chorus_view_t *v)
{
    uxl_chorus_minimap_focus(v,1);
}
static void uxl_chorus_paint(const uxl_chorus_view_t *v,const char *rate,const char *depth)
{
    int32_t x, j, period=(uxl_chorus_period_q8(v->rate)+128)/256;
    int32_t amp=((int32_t)v->depth*UXL_CHO_AMP+63)/127;
    uint16_t rc=v->hot==0u?T_TEXT:T_THEME, dc=v->hot==1u?T_TEXT:T_THEME;
    uxl_chorus_minimap(v);
    uxl_chorus_badge(4,86,114,0,v->rate,"RATE",rate,v);
    uxl_chorus_badge(122,86,114,1,v->depth,"DEPTH",depth,v);
    /* Detail: one selected-track send, collector, global modulation delay,
     * global return to SUM; neither CHO->STASIS nor a false wet gate. */
    cv_rect(56,110,153,88,T_SURF);cv_frame(56,110,153,88,T_THEME);
    cv_text_on(132-text_w(&AF_S,"GLOBAL")/2,110,&AF_S,"GLOBAL",T_THEME,T_SURF);
    cv_text(4,143,&AF_S,"CHO",T_ACCENT);
    uxl_chorus_send_line(0,35,160,v);uxl_chorus_port(39,160);
    uxl_chorus_rail(43,56,160,T_THEME);
    for(j=0;j<(v->depth?2:1);j++) {
        int32_t last=uxl_chorus_wave_y(v->rate,v->depth,0,(uint32_t)j)+23;
        for(x=64;x<=198;x++) {
            int32_t next=uxl_chorus_wave_y(v->rate,v->depth,x-63,(uint32_t)j)+23;
            cv_line_t(x-1,last,x,next,T_THEME,j?1:2);last=next;
        }
    }
    uxl_chorus_rail(208,239,160,T_THEME);uxl_chorus_arrow(239,160,T_THEME);
    cv_text(211,143,&AF_S,"SUM",T_THEME);
    /* HOT RATE: the first period of the trace itself is marked */
    if(v->hot==0u) {
        int32_t last=uxl_chorus_wave_y(v->rate,v->depth,0,0)+23;
        for(x=64;x<=63+period;x++) {
            int32_t next=uxl_chorus_wave_y(v->rate,v->depth,x-63,0)+23;
            cv_line_t(x-1,last,x,next,T_TEXT,3);last=next;
        }
    }
    /* HOT DEPTH: the excursion limits across the whole trace, dashed */
    if(v->hot==1u)
        for(x=63;x<=196;x+=7) {
            cv_line(x,160-amp,x+2,160-amp,T_TEXT);
            cv_line(x,161+amp,x+2,161+amp,T_TEXT);
        }
    /* one period of RATE, under the scope label (ink to y121) and above the traces (from y130) */
    cv_line(63,123,63,127,rc);
    cv_line(63,125,63+period,125,rc);
    cv_line(63+period,123,63+period,127,rc);
    if(v->hot==0u)cv_line(63,124,63+period,124,rc);
    cv_line(199,160-amp,205,160-amp,dc);
    cv_line(204,160-amp,204,160+amp,dc);
    cv_line(205,160+amp,199,160+amp,dc);
    if(v->hot==1u)cv_line(205,160-amp,205,160+amp,dc);
}
