/* SPDX-License-Identifier: GPL-3.0-only */
/* Include after page_t and FXA_SHM_SEND_DESC. Typed IDs are session-only. */
#if FXA_SHM_PAGES
#include "ui_shimmer_bindings.h"
#include "ui_reverb_binding.h"
#endif
static unsigned fx_arch_ui_page(const page_t *pg)
{
#if FXA_SHM_PAGES
    if(pg&&pg->fam==FAM_FX){
#if CARAVEL_UX_SHARED_PAGES
        if(pg->shared_key==UXL_PAGE_SHIMMER)return 1u;
        if(pg->shared_key==UXL_PAGE_SHM_ROUTE)return 2u;
        if(pg->shared_key==UXL_PAGE_HALL)return 3u;
#else
        if(str_eq(pg->title,"SHIMMER"))return 1u;
        if(str_eq(pg->title,"SHIMMER ROUTE"))return 2u;
        if(str_eq(pg->title,"HALL"))return 3u;
#endif
        if(str_eq(pg->title,"FX MODE"))return 4u;
    }
#else
    (void)pg;
#endif
    return 0u;
}
static const param_desc_t *fx_arch_ui_desc(const page_t *pg,unsigned slot,unsigned *id)
{
    if(!pg)return 0;
#if FXA_SHM_PAGES
    unsigned page=fx_arch_ui_page(pg);
    if(page==3u)return uxl_reverb_binding(slot,id);
    if(page==4u){
        if(fx_mode_slot(fx_mode_of(song.g[G_RTYPE]),slot)==2u){
            *id=FXA_ST_FEED;return &ST_FEED_DESC;
        }
        return 0;
    }
#endif
    if(fx_mode_of(song.g[G_RTYPE])!=FX_SHIMMER)return 0;
#if CARAVEL_STASIS2 && !FELUCCA_FM4
    if(pg->graph==GR_FX&&pg->id[0]==P_DIST)return 0;   /* the SENDS page: K3 WET, K4 MIX in every mode (core.h P_FXM); SHIMMER's send is part of the creative share */
#endif
    if(pg->graph==GR_FX&&slot==2u){*id=FXA_SEND;return &FXA_SHM_SEND_DESC;}
#if FXA_SHM_PAGES
    if(page==1u||page==2u)return uxl_shm_binding(page-1u,slot,id);
#endif
    return 0;
}
static const param_desc_t *fx_arch_ui_id_desc(unsigned id)
{
    if(id==FXA_SEND)return &FXA_SHM_SEND_DESC;
#if FXA_SHM_PAGES
    if(id==FXA_ST_FEED)return &ST_FEED_DESC;
    for(unsigned k=0;k<3u;k++){
        unsigned candidate=255u;
        const param_desc_t *d=uxl_reverb_binding(k,&candidate);
        if(candidate==id)return d;
    }
    for(unsigned p=0;p<2u;p++)for(unsigned s=0;s<4u;s++){
        unsigned candidate=255u;
        const param_desc_t *d=uxl_shm_binding(p,s,&candidate);
        if(d&&candidate==id)return d;
    }
#endif
    return 0;
}
static unsigned fx_arch_ui_available(unsigned id)
{
#if FXA_SHM_PAGES
    if(fx_arch_ui_hall_id(id))return 1u;
    if(id==FXA_ST_FEED)return fx_mode_of(song.g[G_RTYPE])==FX_STASIS;
#endif
    (void)id;
    return fx_mode_of(song.g[G_RTYPE])==FX_SHIMMER;
}
static inline unsigned fx_arch_ui_raw_slot(const page_t *pg,unsigned slot)
{
#if FXA_SHM_PAGES
    if(fx_arch_ui_page(pg)==4u)return slot==0u||slot==2u;
#else
    (void)pg;(void)slot;
#endif
    return 0u;
}
static unsigned fx_arch_ui_local(unsigned id){return id==FXA_SEND||id==FXA_BUS;}
static unsigned fx_arch_ui_owner(unsigned id,unsigned track){return fx_arch_ui_local(id)?track:0u;}
static unsigned fx_arch_ui_restore_for(unsigned id,unsigned owner,unsigned track)
{
    return !fx_arch_ui_local(id)||owner==track;
}
