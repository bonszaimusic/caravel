/* SPDX-License-Identifier: GPL-3.0-only */
/* MODE is a discrete choice, DRY belongs to the selected track. */
static void uxl_mode_paint(const uxl_chorus_view_t *v,const char *feed,const char *dry)
{
    static const char *const names[]={"DELAY","STASIS","SHIMMER"};
    uxl_sends_view_t local={0};
    local.eligible=4u;
    uxl_chorus_minimap_focus(v,0);
    if(v->hot==0u)cv_frame(3,89,234,52,T_TEXT);
    cv_rect(4,90,24,22,T_THEME);
    cv_text_on(9,95,&AF_S,"K1",T_INK,T_THEME);
    cv_text(32,94,&AF_S,"MODE",T_THEME);
    const unsigned n=FX_MODE_LAST-FX_DELAY+1u;
    const int32_t step=234/(int32_t)n,w=step-4;
    for(unsigned i=0;i<n;i++){
        int32_t x=4+step*(int32_t)i;
        unsigned on=v->rev_type==FX_DELAY+i;
        cv_frame(x,116,w,22,T_THEME);
        if(on)cv_rect(x+1,117,w-2,20,T_THEME);
        cv_text_on(x+(w-text_w(&AF_S,names[i]))/2,121,&AF_S,names[i],on?T_INK:T_THEME,on?T_THEME:T_BG);
    }
    if(fx_mode_slot(v->rev_type,1u)){
        uxl_chorus_view_t global=*v;
        global.marked=0;global.interact=0;
        uxl_chorus_badge(4,155,114,1,v->feed,"FEED",feed,&global);
    }
#if !FX_MODE_NO_DRY
    uxl_sends_tile(122,151,2,v->dry,"DRY",dry,v,&local);
#else
    (void)dry;
#endif
}
