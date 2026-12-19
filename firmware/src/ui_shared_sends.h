/* SPDX-License-Identifier: GPL-3.0-only */
/* Shared SENDS body. Caller owns the frozen snapshot and bindings.
 * All four controls belong to the selected track. DIST is not DRY. */
typedef struct { uint8_t dist, eligible, springs, live[4]; } uxl_sends_view_t;
/* Schematic transfer of the drive and soft-clipping stage, not a meter.
 * At zero DIST the DSP bypasses this stage. */
static void uxl_sends_dist_curve(int32_t cx, int32_t cy, uint32_t drive)
{
    int32_t knee = 13 - (int32_t)(drive * 9u / 127u);
    cv_line(cx - 15, cy, cx + 15, cy, T_MID);
    cv_line(cx, cy - 9, cx, cy + 9, T_MID);
    if (!drive) {
        cv_line(cx - 15, cy + 9, cx + 15, cy - 9, T_ACCENT);
        return;
    }
    cv_line(cx - 15, cy + 9, cx - knee, cy + 7, T_ACCENT);
    cv_line(cx - knee, cy + 7, cx + knee, cy - 7, T_ACCENT);
    cv_line(cx + knee, cy - 7, cx + 15, cy - 9, T_ACCENT);
}
static void uxl_sends_tile(int32_t x,int32_t y,uint32_t k,uint32_t value,
                           const char *label,const char *formatted,const uxl_chorus_view_t *v,
                           const uxl_sends_view_t *s)
{
    char key[3]={'K',(char)('1'+k),0};
    int32_t cx=x+96,cy=y+22;
    if(value>127u)value=127u;
    if(v->hot==k)cv_frame(x-1,y-1,116,32,T_TEXT);
    cv_rect(x,y+4,24,22,T_ACCENT);
    cv_text_on(x+(24-text_w(&AF_S,key))/2,y+9,&AF_S,key,T_INK,T_ACCENT);
    cv_text(x+28,y+1,&AF_S,label,T_ACCENT);
    cv_text(x+28,y+14,&AF_S,formatted,T_ACCENT);
    if((s->eligible&(1u<<k))&&(v->interact||(v->marked&(1u<<k)))){
        int32_t mx=x+28+text_w(&AF_S,label)+2;
        if(v->marked&(1u<<k))cv_rect(mx,y+4,4,4,T_ACCENT);
        else cv_frame(mx,y+4,4,4,T_TEXT);
    }
    if (k == 0u) {
        uxl_sends_dist_curve(cx, cy - 7, value);
        if (s->springs & 1u) {
            int32_t live = clamp(s->live[0], 0, 127);
            cv_frame(cx - 17 + live * 30 / 127, cy + 4, 5, 4, T_ACCENT);
        }
        return;
    }
    /* The configured SENDS amounts already control the labelled map lanes.
     * A spring is a separate live position. FX MODE uses the DRY level bar. */
    if (str_eq(label,"DRY") || (s->springs & (1u << k))) {
        cv_line(cx-15,cy,cx+15,cy,T_MID);
        if (value)
            cv_line(cx-15,cy,cx-15+(int32_t)value*30/127,cy,T_ACCENT);
        if (s->springs & (1u << k)) {
            int32_t live = clamp(s->live[k],0,127);
            cv_frame(cx-17+live*30/127,cy-6,5,5,T_TEXT);
        }
    }
}
/* SENDS K4's caption (UX 2026-12-18: "MIX" read as wet/dry): the border it moves, between the creative effect and the reverb */
static const char *uxl_sends_k4(const uxl_chorus_view_t *v)
{
    return v->rev_type==FX_STASIS?"STS/RV":v->rev_type==FX_SHIMMER?"SHM/RV":"DLY/RV";
}
static void uxl_sends_paint(const uxl_chorus_view_t *v,const uxl_sends_view_t *s,const char *const formatted[4])
{
    uxl_chorus_minimap_focus(v,3);
    uxl_sends_tile(4,116,0,s->dist,"DIST",formatted[0],v,s);
    uxl_sends_tile(122,116,1,v->send,"CHO",formatted[1],v,s);
    uxl_sends_tile(4,150,2,v->wet,"WET",formatted[2],v,s);
    uxl_sends_tile(122,150,3,v->wmix,uxl_sends_k4(v),formatted[3],v,s);
}
