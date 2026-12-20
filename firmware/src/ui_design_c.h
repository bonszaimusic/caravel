/* SPDX-License-Identifier: GPL-3.0-only */
/* Design language C (owner decision 2026-12-05, from the 2026-12 UI drafts): one value language for the calm PLAY/SPACE pages.
 *   - a value is a track (1 px guide / 2 px data line) plus ONE round handle that sits exactly on the value and carries
 *     the number of its knob (1..4); at rest it has a thin rim in the scope colour, turned it grows a ring and a soft halo
 *     in the scope colour (orange = global, cyan = track);
 *   - ONE corner radius (UXL_DC_R = 4) for chips, K tags, panels; ONE panel per page; hairlines separate its parts;
 *   - K tags are outlines at rest and filled while the knob is turned;
 *   - data lines are 2 px, guides 1 px (T_LINE); the main curve of a page carries a faint tint (16 %) down to its baseline.
 * Nothing here reads firmware state: every painter takes what it shows. Rails x0..7 and x232..239 get no ink; the halo
 * of a turned handle is kept inside x8..231 by uxl_dc_hx(). Included by ui_uxl.c before ui_space_play_b.h. */
#define UXL_DC_R 4
#define UXL_DC_X0 8                    /* content band x8..231 */
#define UXL_DC_X1 231
#define UXL_DC_UNUSED __attribute__((unused))
static UXL_DC_UNUSED int uxl_dc_plain(void){return ux.mono||ux.key==ux.text;}   /* MONO/GREY: no hue to tell global from track */
#define UXL_DC_HALO 14                 /* radius of the halo of a turned handle */
static UXL_DC_UNUSED int uxl_dc_hx(int x){return x<UXL_DC_X0+UXL_DC_HALO?UXL_DC_X0+UXL_DC_HALO:x>UXL_DC_X1-UXL_DC_HALO?UXL_DC_X1-UXL_DC_HALO:x;}
static UXL_DC_UNUSED uint16_t uxl_dc_col(int global){return global?T_THEME:T_ACCENT;}
/* a filled rounded outline: rim c, inside bg (nothing outside the rounded shape is touched) */
static UXL_DC_UNUSED void uxl_dc_outline(int x,int y,int w,int h,uint16_t c,uint16_t bg)
{
    cv_rrect(x,y,w,h,UXL_DC_R,c,bg);
    cv_rrect(x+1,y+1,w-2,h-2,UXL_DC_R-1,bg,c);
}
/* the one panel of a page */
#if CARAVEL_PHYS_BBD                                         /* PHYS looks at its MODEL too */
#define UXL_BG(t) ((t)->engine|(unsigned)(t)->p[P_E0]<<8)
static uint32_t snd_pic(uint32_t e,uint32_t k)   /* the same for preset k of engine e, or (NENGINES) the user preset in slot k */
{
    return e==NENGINES?up_engine(k)|up_model(k)<<8:e|(uint32_t)ENGINES[e]->presets[k].e[0]<<8;
}
static const char *snd_kind(uint32_t pic)         /* the engine's name; PHYS: its MODEL's */
{
    const uint32_t e=pic&255u;
    return e==ENGI_PHYS?N_PHYS_MODEL[(pic>>8)%PM_COUNT]:ENGINES[e]->name;
}
#else
#define UXL_BG(t) ((t)->engine)
#endif
static void uxl_pcp_eng_bg(unsigned engine,int x,int y,int w,int h);   /* ui_play_pages.h: the engine's picture */
/* a graph panel; a big one (200 x 40 and more) carries the engine's picture on every page that has one (owner 2026-12-05) */
static UXL_DC_UNUSED void uxl_dc_panel(int x,int y,int w,int h){cv_rrect(x,y,w,h,UXL_DC_R,T_SURF,T_BG);if(w>=200&&h>=30)uxl_pcp_eng_bg(UXL_BG(TSEL),x,y,w,h);}
/* the handle: a pearl on the value; num 0..3 = number of its knob (-1: none). hot: ring and halo in the scope colour.
 * under = the surface it lies on (the panel). */
static UXL_DC_UNUSED void uxl_dc_handle(int x,int y,int hot,uint16_t c,int num,uint16_t under)
{
    uint16_t body=hot?T_TEXT:ux_mix(T_BG,T_TEXT,92);
    if(hot){
        x=uxl_dc_hx(x);
        uxl_disc(x,y,UXL_DC_HALO,ux_mix(under,c,28));uxl_disc(x,y,11,c);uxl_disc(x,y,9,under);uxl_disc(x,y,7,body);
    }else{
        uxl_disc(x,y,9,under);uxl_disc(x,y,8,c);uxl_disc(x,y,7,body);
    }
    if(num>=0){
        char s[2]={(char)('1'+num),0};
        cv_text_on(x-text_w(&AF_S,s)/2,y-7+CAP_IN(S,14),&AF_S,s,T_INK,body);
    }
}
/* the K tag of the legend: outline at rest, filled while turned. Global tags carry a second inner line in MONO/GREY
 * (where orange and cyan are the same colour). */
static UXL_DC_UNUSED void uxl_dc_ktag(int cx,int y,unsigned k,int global,int hot)
{
    char s[3]={'K',(char)('1'+k),0};
    uint16_t c=uxl_dc_col(global);
    int x=cx-14,h=17;
    if(hot){
        cv_rrect(x,y,28,h,UXL_DC_R,c,T_BG);
        cv_text_on(cx-text_w(&AF_M,s)/2,y+CAP_IN(M,h),&AF_M,s,T_INK,c);
        if(global&&uxl_dc_plain())cv_frame(x+2,y+2,24,h-4,T_BG);
    }else{
        uxl_dc_outline(x,y,28,h,ux_mix(T_BG,c,70),T_BG);
        cv_text_on(cx-text_w(&AF_M,s)/2,y+CAP_IN(M,h),&AF_M,s,c,T_BG);
        if(global&&uxl_dc_plain())cv_frame(x+2,y+2,24,h-4,c);
    }
}
/* a named choice: the selected value as a filled chip (the options of the page are the knob's own business) */
static UXL_DC_UNUSED void uxl_dc_chip(int cx,int y,int w,int h,const char *s,uint16_t c)
{
    int x=cx-w/2;
    if(x<UXL_DC_X0)x=UXL_DC_X0;
    if(x+w>UXL_DC_X1+1)x=UXL_DC_X1+1-w;
    cv_rrect(x,y,w,h,UXL_DC_R,c,T_BG);
    if(text_w(&AF_M,s)+6>w)                                /* a long name (FOLLOW) in the small face, whole */
        cv_text_on(x+(w-text_w(&AF_S,s))/2,y+CAP_IN(S,h),&AF_S,s,T_INK,c);
    else
        cv_text_on(x+(w-text_w(&AF_M,s))/2,y+CAP_IN(M,h),&AF_M,s,T_INK,c);
}
/* data line: 2 px; with uxl_dc_base >= 0 a faint tint down to that baseline (the main curve of the page) */
static int uxl_dc_base=-1;
static UXL_DC_UNUSED void uxl_dc_line(int x0,int y0,int x1,int y1,uint16_t c)
{
    if(uxl_dc_base>=0){
        uint16_t t=ux_mix(T_SURF,c,16);
        int n=x1>x0?x1-x0:1;
        for(int k=0;k<n;k++){
            int yy=y0+(y1-y0)*k/n;
            if(yy<uxl_dc_base)cv_rect(x0+k,yy+2,1,uxl_dc_base-yy-2,t);
            else if(yy>uxl_dc_base)cv_rect(x0+k,uxl_dc_base+1,1,yy-uxl_dc_base-1,t);
        }
    }
    cv_line_t(x0,y0,x1,y1,c,2);
}
/* a 1 px guide */
static UXL_DC_UNUSED void uxl_dc_hguide(int x,int y,int w){cv_rect(x,y,w,1,T_LINE);}
static UXL_DC_UNUSED void uxl_dc_vguide(int x,int y,int h){cv_rect(x,y,1,h,T_LINE);}
