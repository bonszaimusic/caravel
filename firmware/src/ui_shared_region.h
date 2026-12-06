/* SPDX-License-Identifier: GPL-3.0-only */
/* REGION: distinguish the requested encoder settings from the effective
 * captured region. Preserve the existing PCM DMA ownership (y68..167).
 * SOURCE is read-only, not a fourth parameter. */
static void uxl_region_setting(int32_t x,int32_t y,int32_t w,uint32_t value,uint16_t ink)
{
    if(value>127u)value=127u;
    int32_t n=(int32_t)((value*(uint32_t)w+63u)/127u);
    cv_line(x,y,x+w-1,y,T_MID);
    if(n)cv_rect(x,y-1,n,3,ink);
    if(value){
        int32_t end=x+(n?n-1:0);
        cv_rect(end-1,y-2,3,5,ink);
    }else{
        cv_line(x-1,y-2,x+1,y+2,ink);
        cv_line(x-1,y+2,x+1,y-2,ink);
    }
}
static void uxl_region_tiles(const uxl_chorus_view_t *v,
                             const uint8_t arc[3], const char *const fmt[3])
{
    char pos[20],len[20];
    str_cpy(pos,"ACT ",sizeof pos);str_cpy(pos+4,fmt[0],sizeof pos-4u);
    str_cpy(len,"ACT ",sizeof len);str_cpy(len+4,fmt[1],sizeof len-4u);
    uxl_control_head(4,30,114,0,"POS SET",pos,T_THEME,v->hot,0,0);
    uxl_control_head(122,30,114,1,"LEN SET",len,T_THEME,v->hot,0,0);
    /* Effective seconds remain meaningful when the ring is constrained or
     * unavailable. SET bars are independent of the effective ring. */
    uxl_region_setting(33,61,80,arc[0],v->hot==0u?T_TEXT:T_THEME);
    uxl_region_setting(151,61,80,arc[1],v->hot==1u?T_TEXT:T_THEME);
    uxl_control_head(4,174,114,2,"RVRS SET",fmt[2],T_THEME,v->hot,0,0);
    cv_text(122,174,&AF_S,"SOURCE",T_THEME);
}
