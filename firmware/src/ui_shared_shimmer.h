/* SPDX-License-Identifier: GPL-3.0-only */
/* Supersedes checkpoint 10 renderer. Shared semantic zoom for both pages.
 * All rail cues describe configured topology, never measured audio. */
/* Keep the bank identity when a shared parameter is hot. BLOOM is
 * regeneration inside each pitch history; TONE is its filter. Neither
 * belongs to the downstream return gain. */
static const char *uxl_shimmer_pitch_label(unsigned bank,unsigned hot)
{
    if(hot==2u)return bank?"B LOOP":"A LOOP";
    if(hot==3u)return bank?"B FILT":"A FILT";
    return bank?"PIT B":"PIT A";
}
/* FEED and INTENS multiply the same return, before bank combination.
 * One node, two labelled fields; the HOT outline selects a field, not
 * a fictitious additional serial DSP stage or a change in gain. */
static void uxl_shimmer_gain_node(int32_t y,unsigned hot)
{
    cv_rect(113,y-6,54,12,T_SURF);
    cv_frame(113,y-6,54,12,T_THEME);
    if(hot==1u)cv_frame(113,y-6,31,12,T_TEXT);
    if(hot==2u)cv_frame(144,y-6,23,12,T_TEXT);
    cv_text_on(113+(31-text_w(&AF_S,"FEED"))/2,y-8,&AF_S,"FEED",hot==1u?T_TEXT:T_THEME,T_SURF);
    cv_text_on(144+(23-text_w(&AF_S,"+dB"))/2,y-8,&AF_S,"+dB",hot==2u?T_TEXT:T_THEME,T_SURF);
}
static void uxl_shimmer_graph(const uxl_chorus_view_t *v,int route)
{
    uint16_t feed=v->feed?T_THEME:T_MID;
    uint16_t hall=v->hall?T_THEME:T_MID;
    uint8_t gain=v->feed?v->aux:0;
    int32_t lane=v->shm_bus?143:123;
    int32_t y;
    cv_text(4,125,&AF_S,"SHM",T_ACCENT);
    uxl_chorus_mini_local(29,39,133,gain,v->gate);
    cv_line(39,133,39,lane,gain&&!v->gate?T_ACCENT:T_DIM);
    uxl_chorus_mini_local(40,49,lane,v->gate?0:gain,0);
    for(y=123;y<=143;y+=20){
        int chosen=y==lane;
        unsigned bank=(unsigned)(y==143);
        unsigned pitch_focus=route?255u:v->hot;
        int pitch_hot=pitch_focus==bank||pitch_focus==2u||pitch_focus==3u;
        cv_frame(50,y-2,5,5,chosen?T_TEXT:T_THEME);
        if(chosen){
            cv_rect(51,y-1,3,3,T_TEXT); /* configured choice, even if muted */
            if(route&&v->hot==0u){
                cv_line(50,y-4,54,y-4,T_TEXT);
                cv_line(50,y+4,54,y+4,T_TEXT);
            }
        }
        uxl_chorus_mini_rail(54,62,y,T_THEME);
        uxl_chorus_mini_rail(108,113,y,T_THEME);
        cv_line(166,y-1,175,y-1,feed);
        cv_line(166,y+1,177,y+1,feed);
        uxl_chorus_mini_node(62,y,47,uxl_shimmer_pitch_label(bank,pitch_focus),pitch_hot);
        uxl_shimmer_gain_node(y,route?v->hot:255u);
    }
    /* Shared FEED/INTENS settings are applied to each bank before combine.
     * REV joins downstream, and only the common Hall reaches the mix. */
    cv_line(175,122,175,162,feed);
    cv_line(177,124,177,164,feed);
    cv_rect(174,142,4,3,feed);
    cv_text(4,155,&AF_S,"REV",T_THEME);
    uxl_chorus_mini_rail(33,192,163,T_THEME);
    cv_rect(174,162,4,3,T_THEME);
    uxl_chorus_mini_rail(228,236,163,hall);
    uxl_chorus_arrow(236,163,hall);
    uxl_chorus_mini_node(192,163,37,"HALL",0);
}
/* Configured position, not a measured return. Keep zero shape distinct. */
static void uxl_shimmer_setting(int32_t x,int32_t y,uint32_t value,int hot)
{
    int32_t n=(int32_t)((value*78u+63u)/127u);
    uint16_t ink=hot?T_TEXT:T_THEME;
    cv_line(x,y,x+77,y,T_MID);
    if(n)cv_rect(x,y-1,n,3,ink);
    int32_t end=x+(n?n-1:0);
    if(value)cv_rect(end-1,y-2,3,5,ink);
    else{cv_line(x-1,y-2,x+1,y+2,ink);cv_line(x-1,y+2,x+1,y-2,ink);}
}
static void uxl_shimmer_paint(const uxl_chorus_view_t *v,
                              const uint8_t arc[4],const char *const fmt[4])
{
    uxl_chorus_minimap_focus(v,0);
    /* Pitch interval is a discrete choice. BLOOM and TONE are distinct
     * continuous settings for the feedback loop and its filter. */
    uxl_control_head(4,90,114,0,"SHIFT A",fmt[0],T_THEME,v->hot,0,0);
    uxl_control_head(122,90,114,1,"SHIFT B",fmt[1],T_THEME,v->hot,0,0);
    uxl_control_head(4,174,114,2,"BLOOM","",T_THEME,v->hot,0,0);
    uxl_control_head(122,174,114,3,"TONE","",T_THEME,v->hot,0,0);
    uxl_shimmer_setting(34,189,arc[2],v->hot==2u);
    uxl_shimmer_setting(152,189,arc[3],v->hot==3u);
    uxl_shimmer_graph(v,0);
}
/* BUS is a choice, not a gain. Use explicit A/B selection, no value arc.
 * K4 has no badge, no read, and no implied control. */
static void uxl_shimmer_route_paint(const uxl_chorus_view_t *v,
                                    const uint8_t arc[3],const char *const fmt[3])
{
    uxl_chorus_minimap_focus(v,0);
    if(v->hot==0u)cv_frame(3,89,116,24,T_TEXT);
    cv_rect(4,90,24,22,T_ACCENT);
    cv_text_on(9,95,&AF_S,"K1",T_INK,T_ACCENT);
    cv_text(32,94,&AF_S,"BUS",T_ACCENT);
    cv_frame(82,90,16,22,T_ACCENT);
    cv_frame(101,90,16,22,T_ACCENT);
    cv_rect(v->shm_bus?102:83,91,14,20,T_ACCENT);
    cv_text_on(86,95,&AF_S,"A",v->shm_bus?T_ACCENT:T_INK,v->shm_bus?T_BG:T_ACCENT);
    cv_text_on(105,95,&AF_S,"B",v->shm_bus?T_INK:T_ACCENT,v->shm_bus?T_ACCENT:T_BG);
    uxl_control_head(122,90,114,1,"FEED","",T_THEME,v->hot,0,0);
    uxl_shimmer_setting(152,105,arc[1],v->hot==1u);
    /* Exact dB is useful for gain staging and is not an output meter. */
    uxl_control_head(4,174,114,2,"INTENS",fmt[2],T_THEME,v->hot,0,0);
    uxl_shimmer_graph(v,1);
}
