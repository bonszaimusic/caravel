/* SPDX-License-Identifier: GPL-3.0-only */
/* Configured Hall focus, never a measured level or a decay-time estimate. */
static void uxl_reverb_paint(const uxl_chorus_view_t *v,const uint8_t raw[3],
                             const char *const fmt[3],unsigned legacy)
{
    uxl_chorus_view_t local=*v;
    uint16_t ret=v->hall?T_THEME:T_MID;
    local.marked=0;local.interact=0;
    uxl_chorus_minimap_focus(v,0);
    uxl_chorus_badge(4,90,114,0,raw[0],"SIZE",fmt[0],&local);
    uxl_chorus_badge(122,90,114,1,raw[1],"DAMP",fmt[1],&local);
    uxl_chorus_badge(4,174,114,2,raw[2],"RETURN",fmt[2],&local);
    if(legacy)cv_text(126,179,&AF_S,"DAMP AUTO",T_TEXT);
    cv_text(4,147,&AF_S,"REV",T_ACCENT);
    uxl_chorus_mini_local(30,49,155,v->rev,v->gate);
    uxl_chorus_mini_port(52,155);
    uxl_chorus_mini_rail(54,134,155,T_THEME);
    if(v->rev_type==3u||v->rev_type==4u){
        uint16_t feed=v->feed&&(v->rev_type==4u||(!v->grain_gate&&v->strength))?T_THEME:T_MID;
        cv_text(4,120,&AF_S,v->rev_type==3u?"STS FEED":"SHM FEED",feed);
        uxl_chorus_mini_rail(64,100,128,feed);
        cv_line(100,127,100,154,feed);
        cv_line(102,129,102,156,feed);
        cv_rect(99,154,4,3,T_THEME);
    }
    /* SIZE is a space cue; DAMP marks the loss of upper frequencies.
     * Neither schematic estimates decay time or measured energy. */
    int32_t space=8+(int32_t)raw[0]*17/127;
    int32_t roll=4+(int32_t)raw[1]*19/127;
    uint16_t size_ink=v->hot==0u?T_TEXT:T_THEME;
    uint16_t damp_ink=v->hot==1u?T_TEXT:T_THEME;
    cv_frame(141,126-space/5,space,4+space/3,size_ink);
    cv_line(185,127,229,127,T_MID);
    if(!legacy){
        cv_line(185,119,229-roll,119,damp_ink);
        cv_line(229-roll,119,229,126,damp_ink);
    }
    uxl_chorus_mini_node(134,155,45,"HALL",v->hot<2u);
    uxl_chorus_mini_rail(178,236,155,ret);
    uxl_chorus_arrow(236,155,ret);
    if(v->hall)cv_line(179,155,179+(int32_t)v->hall*53/127,155,ret);
    if(v->hot==2u)cv_frame(183,150,46,11,T_TEXT);
}
