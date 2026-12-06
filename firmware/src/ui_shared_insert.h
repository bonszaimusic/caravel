/* SPDX-License-Identifier: GPL-3.0-only */
/* INSERT's configured transfer/sweep and real control slots. No audio meter. */
typedef struct {
    uint8_t type,mix,ia,ib,ic,hold,track,hot,marked,interact,eligible;
    int8_t filt;
} uxl_insert_snap_t;
static int32_t uxl_insert_filter_pos(int32_t v)
{
    return 180 + (v<0 ? v*50/64 : v*50/63);
}
static int uxl_insert_dry(const uxl_insert_snap_t *v)
{
    return v->type==IT_OFF || !ins_mixq(v->mix);
}
static __attribute__((noinline)) void uxl_insert_paint(const uxl_insert_snap_t *v,uint32_t second,
                                const char *const label[4],const char *const value[4])
{
    int dry=uxl_insert_dry(v);
    for(uint32_t k=0;k<(second?4u:3u);k++){
        int32_t x=(k&1u)?122:4+UXL_I,y=k<2u?31:60;
        int device=!second&&k==2u;
        uint16_t c=device?T_THEME:(second&&k<3u&&v->type==IT_OFF)?T_MID:T_ACCENT;
        /* MIX and post-slicer FILTER already have functional setting cues.
         * Algorithm-specific values stay where the schematic transfer
         * cannot uniquely convey their independent settings. */
        const char *shown=!second&&k==1u?"":second&&k==3u?
                          v->filt<0?"LP":v->filt>0?"HP":"OFF":value[k];
        /* INSERT2 readout exceptions per algorithm:
         * SOFT/HARD/FOLD/FUZZ: DRIVE and LEVEL are not uniquely recoverable
         * from the mixed/clipped transfer; TONE cutoff is not graphed.
         * CRUSH: exact BITS/RATE choices, LPF cutoff absent in transfer.
         * PHASR/FLANG/CHOR: RATE Hz (fixed two cycles), FDBK independent;
         * DEPTH is the sweep amplitude. At tiny values use a presence cue.
         * OFF: editable dormant A/B/C have no algorithm graph. */
        if(second&&v->type>=IT_PHASER&&k==1u)shown="";
        if(second&&v->type==IT_OFF&&k<3u)shown="";
        uxl_control_head(x,y,device?232-2*UXL_I:114-UXL_I,k,label[k],shown,c,v->hot,
                         device?0:v->marked,!device&&v->interact&&!!(v->eligible&(1u<<k)));
        if(second&&v->type==IT_OFF&&k<3u){
            /* Configured but inactive raw setting: one position marker,
             * not an invented algorithm curve or active effect amount. */
            uint32_t raw=k==0u?v->ia:k==1u?v->ib:v->ic;
            int32_t bx=x+30,pos=bx+(int32_t)(raw*78u/127u);
            cv_line(bx,y+16,bx+78,y+16,T_MID);
            cv_frame(pos-1,y+14,3,5,T_TEXT);
        }
        if(device){
            cv_text(126-UXL_I,58,&AF_S,"DEVICE",T_THEME);
            if(v->hot==k)cv_frame(UXL_I?8:3,59,UXL_I?224:234,24,T_TEXT);
        }
    }
    if(second)cv_free_text(4+UXL_I,84,&AF_S,N_ITYPE[v->type],T_TEXT,T_BG,65);
    if(dry||v->type>=IT_PHASER)
        cv_free_text(second?72:4+UXL_I,84,&AF_S,dry?"TARGET DRY":"SWEEP",T_TEXT,T_BG,second?164-UXL_I:232-2*UXL_I);
    if(!second){
        /* Independent configured MIX, including stored mix with TYPE OFF. */
        int32_t n=(int32_t)((uint32_t)v->mix*78u+63u)/127u;
        cv_line(152,46,229,46,T_MID);
        if(n)cv_rect(152,45,n,3,T_ACCENT);
        int32_t end=152+(n?n-1:0);
        if(v->mix)cv_rect(end-1,44,3,5,T_TEXT);
        else{cv_line(151,44,153,48,T_TEXT);cv_line(151,48,153,44,T_TEXT);}
    }
    /* INSERT2 sweep is a configured trajectory independent of MIX.
     * TARGET DRY remains visible when the actual mix is zero. */
    if(second&&v->type>=IT_PHASER){
        uint8_t dep=v->ib&&v->ib<4u?4u:v->ib;
        insert_curve_raw(v->type,127,v->ia,dep,v->ic,T_ACCENT,18,204,132,34);
    }else insert_curve_raw(dry?IT_OFF:v->type,v->mix,v->ia,v->ib,v->ic,T_ACCENT,18,204,132,34);
    if(second){
        int32_t pos=uxl_insert_filter_pos(v->filt);
        cv_text(4+UXL_I,171,&AF_S,"POST SLICE",T_ACCENT);
        cv_rect(130,178,101,1,T_MID);
        if(pos!=180)cv_rect(pos<180?pos:180,177,(pos<180?180-pos:pos-180)+1,3,T_ACCENT);
        cv_rect(180,175,1,7,T_MID);
        cv_rect(pos-1,176,3,5,T_TEXT);
    }
}
