/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef CARAVEL_UI_SHARED_CONTROL_H
#define CARAVEL_UI_SHARED_CONTROL_H
/* Read-only P03 control primitives. Physical K index 0..3, normalized
 * unipolar value 0..127, caller's real label/formatter and actual focus/mark.
 * New pilot callers use this arc only for assigned, available unipolar
 * continuous controls. Existing FX wrappers retain their prior visuals.
 * Pilots pick the tile by uxl_control_slot's class instead.
 * No parameter lookup, writes, note events, focus timer or saved state. */
/* Raster annulus: exactly four radial pixels for the active segment,
 * two for the remaining scale. Cross product determines angular fill;
 * no division per pixel, no floating point, and no widened outer radius. */
static void uxl_control_value_arc(int32_t cx,int32_t cy,uint32_t value)
{
    enum { R=15 };
    if(value>127u)value=127u;
    int32_t angle=(int32_t)(value*180u/127u);
    int32_t vx=-uxl_sin(90-angle), vy=-uxl_sin(angle);
    for(int32_t y=-R;y<=0;y++) {
        int32_t start=-R;
        uint16_t last=T_BG;
        for(int32_t x=-R;x<=R+1;x++) {
            int32_t d=x*x+y*y;
            int active=value && (value==127u || x*vy-y*vx>=0);
            uint16_t c=T_BG;
            if(x<=R && d<=R*R && d>(active?11*11:13*13))c=active?T_THEME:T_MID;
            if(c!=last) {
                if(last!=T_BG)cv_rect(cx+start,cy+y,x-start,1,last);
                start=x;last=c;
            }
        }
    }
}
/* Slot classes of the P03 contract. The class decides what may be drawn:
 * only UNIPOLAR and BIPOLAR have a value gauge. EMPTY draws nothing (no
 * fictitious control). BLOCKED means a real parameter that cannot act now;
 * the caller formats the reason. */
enum { UXL_CUE_EMPTY, UXL_CUE_UNIPOLAR, UXL_CUE_BIPOLAR, UXL_CUE_DISCRETE, UXL_CUE_BLOCKED };
/* named: the descriptor shows a name list (enum, or quantised note values) */
static __attribute__((unused)) uint8_t uxl_control_cue(int assigned,int32_t min,int32_t max,int named)
{
    if(!assigned)return UXL_CUE_EMPTY;
    if(max<=min)return UXL_CUE_BLOCKED;
    if(named)return UXL_CUE_DISCRETE;
    return min<0 && max>0 ? UXL_CUE_BIPOLAR : UXL_CUE_UNIPOLAR;
}
/* Focus outline, K keycap, label, formatted value and INTERACT/morph mark. */
static void uxl_control_head(int32_t x,int32_t y,int32_t w,uint32_t k,
                             const char *label,const char *formatted,uint16_t color,
                             uint8_t hot,uint8_t marked,uint8_t interact)
{
    char key[3]={'K',(char)('1'+k),0};
#if CARAVEL_TRACK_RAILS   /* language C builds (BUILD FX pages share PLAY's painters) */
    /* K tag of language C: an outline at rest, filled in the scope colour while the knob is turned */
    if (hot==k) {
        cv_rrect(x,y+2,24,18,UXL_DC_R,color,T_BG);
        cv_text_on(x+(24-text_w(&AF_S,key))/2,y+2+CAP_IN(S,18),&AF_S,key,T_INK,color);
    } else {
        uxl_dc_outline(x,y+2,24,18,ux_mix(T_BG,color,70),T_BG);
        cv_text_on(x+(24-text_w(&AF_S,key))/2,y+2+CAP_IN(S,18),&AF_S,key,color,T_BG);
    }
#else
    if (hot==k) cv_frame(x-1,y-1,w+2,24,T_TEXT);
    cv_rect(x,y,24,22,color);
    cv_text_on(x+(24-text_w(&AF_S,key))/2,y+5,&AF_S,key,T_INK,color);
#endif
    /* AF_S ink is rows 3..11 of a line: the two lines keep two clear rows, and one inside the focus frame */
    cv_text(x+28,y-2,&AF_S,label,color);
    cv_text(x+28,y+9,&AF_S,formatted,color);
    if (interact || (marked & (1u<<k))) {
        int32_t mx=x+28+text_w(&AF_S,label)+3;
        if (marked & (1u<<k)) cv_rect(mx,y+3,4,4,T_THEME);
        else cv_frame(mx,y+3,4,4,T_TEXT);
    }
}
/* Compact K tile, actual formatter, semicircular value arc, shape-only
 * focus outline and INTERACT/morph mark. No leader or fictitious controls. */
static void uxl_control_badge(int32_t x,int32_t y,int32_t w,uint32_t k,
                             uint32_t value,const char *label,const char *formatted,
                             uint8_t hot,uint8_t marked,uint8_t interact)
{
    if(k>=4u)return;
    if(value>127u)value=127u;
    /* 30px nominal diameter, up from 14px. Reserve the text/mark area,
     * and keep the end dot within the HOT outline. */
    enum { R=15 };
    int32_t cx=x+w-17, cy=y+18, fx=0,fy=0;
    uint32_t fill=value*180u/127u;
    uxl_control_head(x,y,w,k,label,formatted,T_THEME,hot,marked,interact);
    uxl_control_value_arc(cx,cy,value);
    fx=cx-R*uxl_sin(90-(int32_t)fill)/256;
    fy=cy-R*uxl_sin((int32_t)fill)/256;
    cv_rect(fx-1,fy-1,3,3,T_TEXT);
}
/* Class-aware tile. value, neutral, live: positions 0..127 of the range;
 * live is the effective value where it differs from the configured one
 * (an armed spring), 255 = none. BIPOLAR: a bar filled from its neutral
 * point, never an arc from the minimum. */
static __attribute__((unused)) void uxl_control_slot(int32_t x,int32_t y,int32_t w,uint32_t k,
                             uint8_t cue,uint32_t value,uint32_t neutral,uint32_t live,
                             const char *label,const char *formatted,
                             uint8_t hot,uint8_t marked,uint8_t interact)
{
    if(k>=4u || cue==UXL_CUE_EMPTY || cue>UXL_CUE_BLOCKED)return;
    if(value>127u)value=127u;
    if(neutral>127u)neutral=127u;
    if(cue==UXL_CUE_UNIPOLAR) {
        uxl_control_badge(x,y,w,k,value,label,formatted,hot,marked,interact);
        if(live<=127u) {
            int32_t a=(int32_t)(live*180u/127u);
            cv_frame(x+w-17-15*uxl_sin(90-a)/256-1,y+18-15*uxl_sin(a)/256-1,3,3,T_ACCENT);
        }
        return;
    }
    uxl_control_head(x,y,w,k,label,formatted,cue==UXL_CUE_BLOCKED?T_MID:T_THEME,hot,marked,interact);
    if(cue!=UXL_CUE_BIPOLAR)return;
    /* 31px bar in the arc's space */
    int32_t bx=x+w-32, vx=bx+(int32_t)(value*30u/127u), nx=bx+(int32_t)(neutral*30u/127u);
    cv_rect(bx,y+16,31,2,T_MID);
    if(vx!=nx)cv_rect(vx<nx?vx:nx,y+15,vx<nx?nx-vx+1:vx-nx+1,4,T_THEME);
    cv_rect(nx,y+12,1,9,T_TEXT);
    cv_rect(vx-1,y+15,3,4,T_TEXT);
    if(live<=127u)cv_frame(bx+(int32_t)(live*30u/127u)-1,y+9,3,3,T_ACCENT);
}
#endif
