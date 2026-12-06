/* SPDX-License-Identifier: GPL-3.0-only */
/* Shared DELAY body: configured topology, never a measured waveform.
 * Raw values are formatted by the caller; normalized arc values respect
 * the parameter's real descriptor range and displayed enum order. */
typedef struct { uint8_t raw[4]; } uxl_delay_view_t;
static void uxl_delay_paint(const uxl_chorus_view_t *v,const uint8_t arc[4],const char *const fmt[4])
{
    uint16_t fb=arc[1]?T_THEME:T_MID, wet=arc[3]?T_THEME:T_MID;
    uxl_chorus_minimap_focus(v,2);
    uxl_chorus_badge(4,90,114,0,arc[0],"TIME",fmt[0],v);
    uxl_chorus_badge(122,90,114,1,arc[1],"FDBK",fmt[1],v);
    uxl_chorus_badge(4,174,114,2,arc[2],"COLR",fmt[2],v);
    uxl_chorus_badge(122,174,114,3,arc[3],"MIX",fmt[3],v);
    /* DSP: ring read x -> MIX -> SUM; x -> lowpass(COLR) -> FDBK -> ring write.
     * Feedback remains possible at MIX zero. Local input gate must not
     * falsely dim the common history or the other tracks' sends. */
    cv_text(4,117,&AF_S,"IN",T_THEME);
    cv_text(213,108,&AF_S,"SUM",T_THEME);
    uxl_chorus_mini_rail(23,64,125,T_THEME);
    uxl_chorus_mini_rail(100,170,125,T_THEME);
    uxl_chorus_mini_rail(206,235,125,wet);
    uxl_chorus_arrow(235,125,wet);
    cv_frame(42,122,7,7,T_THEME);
    uxl_chorus_mini_node(64,125,37,"DLY",v->hot==0u);
    uxl_chorus_mini_node(170,125,37,"MIX",v->hot==3u);
    cv_line(134,126,134,150,fb);cv_line(136,126,136,152,fb);
    uxl_chorus_mini_rail(126,135,151,fb);
    uxl_chorus_mini_rail(85,90,151,fb);
    uxl_chorus_mini_rail(45,48,151,fb);
    cv_line(44,128,44,152,fb);cv_line(46,128,46,150,fb);
    cv_line(41,133,45,129,fb);cv_line(49,133,45,129,fb);
    uxl_chorus_mini_node(90,151,37,"COLR",v->hot==2u);
    uxl_chorus_mini_node(48,151,38,"FDBK",v->hot==1u);
    /* Relative setting preview: TIME rank 0 is 4BAR (longest), rank 12 is 1/32.
     * Heights show the configured wet mix and successive feedback, not RT60. */
    const int32_t x = 112, y = 170;
    int32_t gap = 7 + (127 - (int32_t)arc[0]) * 18 / 127;
    int32_t level = arc[3];
    cv_line(x,y,x+3*gap+4,y,T_MID);
    for(int32_t i=1;i<=3;i++){
        if(!level)break;
        int32_t peak = 1 + level * 8 / 127;
        cv_line(x+i*gap,y-peak,x+i*gap,y,v->hot==0u||v->hot==3u?T_TEXT:T_THEME);
        /* The DSP feedback coefficient is raw * 230 in Q15. */
        level = level * (int32_t)arc[1] * 230 / 32768;
    }
}
