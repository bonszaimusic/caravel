/* SPDX-License-Identifier: GPL-3.0-only */
/* The shared PCM scope owns x72..168, y68..167. The route detail uses only
 * the right-hand margin; neither it nor the four controls enter DMA strips. */
typedef struct { uint8_t str,feed,hall,blocked; } uxl_texture_route_t;
/* Same configured gain law as ST_GAIN_Q12 in fx.c (64 = unity, 127 = x3).
 * Density is relative to each path's maximum, not audio amplitude. */
static uint32_t uxl_texture_gain_q12(uint32_t v)
{
    return v<=64u?v*64u:4096u+(v-64u)*8192u/63u;
}
static uint8_t uxl_texture_tier(uint32_t gain,uint32_t max)
{
    return gain?(uint8_t)(1u+(gain-1u)*3u/max):0u;
}
static uxl_texture_route_t uxl_texture_route(const uxl_chorus_view_t *v)
{
    uxl_texture_route_t r={0,0,0,v->grain_gate};
    /* Effective modulated STR, not the stored K2 value. FROZEN only closes
     * recording; grain_gate is the same read gate used by the SENDS map.
     * Keep positive configured paths visible even at sub-LSB DSP gain. */
    if(!r.blocked){
        uint32_t direct=(v->strength*240u+63u)/127u;
        uint32_t feed=(v->strength*1408u+63u)/127u;
        r.str=uxl_texture_tier(direct,240u);
        r.feed=uxl_texture_tier(feed*uxl_texture_gain_q12(v->feed),1408u*12288u);
    }
    /* The global REV input and hall tail do not depend on STR or FEED. */
    r.hall=uxl_texture_tier(uxl_texture_gain_q12(v->hall),12288u);
    return r;
}
/* Double rails identify global paths even in MONO. Zero remains dotted;
 * open paths have 2/4, 3/4 or 4/4 density. Endpoints always meet. */
static void uxl_texture_rail(int32_t x,int32_t y,int32_t n,int vertical,uint8_t tier)
{
    uint16_t c=tier?T_THEME:T_DIM;
    for(int32_t i=0;i<n;i++)if(i==n-1||(uint32_t)(i%4)<=tier){
        if(vertical){cv_rect(x-1,y+i,1,1,c);cv_rect(x+1,y+i,1,1,c);}
        else {cv_rect(x+i,y-1,1,1,c);cv_rect(x+i,y+1,1,1,c);}
    }
}
static void uxl_texture_route_paint(const uxl_chorus_view_t *v)
{
    uxl_texture_route_t r=uxl_texture_route(v);
    uint16_t grain=r.str?T_THEME:T_DIM;
    uint16_t hall=r.hall?T_THEME:T_DIM;
    /* Same orientation as SENDS: STR before split, DIRECT upper lane,
     * FEED down into independent REV, HALL lower lane, SUM at right.
     * This is a focus map of the shared returns, not a level meter. */
    cv_text(174,67,&AF_S,"GRN>STR",v->hot==1u?T_TEXT:T_THEME);
    cv_text(209-text_w(&AF_S,"DIRECT")/2,80,&AF_S,"DIRECT",grain);
    cv_text(216-text_w(&AF_S,"FEED")/2,106,&AF_S,"FEED",r.feed?T_THEME:T_DIM);
    cv_text(174,124,&AF_S,"REV",T_THEME);
    cv_text(215-text_w(&AF_S,"HALL")/2,144,&AF_S,"HALL",hall);
    cv_text(222-text_w(&AF_S,"SUM")/2,156,&AF_S,"SUM",T_THEME);
    uxl_texture_rail(174,94,27,0,r.str);     /* GRN/STR -> split */
    uxl_texture_rail(200,94,32,0,r.str);     /* DIRECT -> SUM */
    uxl_texture_rail(200,94,47,1,r.feed);    /* FEED -> REV junction */
    uxl_texture_rail(174,140,27,0,3);        /* independent REV input */
    uxl_texture_rail(200,140,32,0,r.hall);   /* HALL -> SUM */
    uxl_texture_rail(231,94,47,1,3);        /* shared SUM bus */
    uxl_texture_rail(231,140,5,0,3);        /* right-facing output */
    cv_rect(199,93,3,3,grain);
    cv_rect(199,139,3,3,T_THEME);
    cv_rect(230,93,3,3,grain);
    cv_rect(230,139,3,3,T_THEME);
    cv_line(232,137,235,140,T_THEME);
    cv_line(232,143,235,140,T_THEME);
    if(r.blocked){
        cv_rect(178,90,9,9,T_BG);
        cv_line(179,91,185,97,T_TEXT);
        cv_line(179,97,185,91,T_TEXT);
    }
}
static void uxl_texture_tiles(const uxl_chorus_view_t *v,
                              const uint8_t arc[4], const char *const fmt[4],const char *active)
{
    /* Requested GRAIN is a discrete duration. The PCM scope shows active
     * duration only when it differs. STR SET remains distinct from effective
     * STR/FEED routing. All four settings retain their actual knob slots. */
    uxl_control_head(4,30,114,0,"GRAIN SET",fmt[0],T_THEME,v->hot,0,0);
    if(active){
        char b[20];
        str_cpy(b,"ACT ",sizeof b);
        str_cpy(b+4,active,sizeof b-4u);
        str_cpy(b+str_len(b)," PEND",sizeof b-str_len(b));
        cv_free_text(4,54,&AF_S,b,T_TEXT,T_BG,112);
    }
    uxl_control_head(122,30,114,1,"STR SET","",T_THEME,v->hot,0,0);
    uxl_region_setting(152,45,79,arc[1],v->hot==1u?T_TEXT:T_THEME);
    uxl_control_head(4,174,114,2,"MOTN","",T_THEME,v->hot,0,0);
    uxl_region_setting(34,189,79,arc[2],v->hot==2u?T_TEXT:T_THEME);
    uxl_control_head(122,174,114,3,"TONE","",T_THEME,v->hot,0,0);
    uxl_region_setting(152,189,79,arc[3],v->hot==3u?T_TEXT:T_THEME);
    uxl_texture_route_paint(v);
}
