/* SPDX-License-Identifier: GPL-3.0-only */
/* PLAY SPACE/FILTER: configured track filter and shared performance macros.
 * No DSP meters, no parameter lookup or writes. One snapshot for both strips. */
typedef struct {
    int8_t filt;
    uint8_t crush, throw_amt, depth, harm, depth_key, hot, delay_parked;
    uint8_t rev_throw, echo_throw;
} uxl_filter_view_t;
static int32_t uxl_filter_value(const uxl_filter_view_t *v,uint32_t k)
{
    if(k==0u)return v->filt<0?v->filt*100/64:v->filt*100/63;
    if(k==1u)return v->crush;
    if(k==2u)return v->throw_amt;
    return v->harm?v->depth:100-v->depth;
}
static const char *uxl_filter_label(const uxl_filter_view_t *v,uint32_t k)
{
    return k==0u?"FILTER":k==1u?"CRUSH":k==2u?"THROW":v->harm?"SHIMR":"DEPTH";
}
static void uxl_filter_text(const uxl_filter_view_t *v,uint32_t k,char *b,uint32_t n)
{
    int32_t val=uxl_filter_value(v,k);
    /* The cursor owns the continuous value. Only polarity, bypass and
     * actual route availability need a separate text state. */
    str_cpy(b,k==0u?(val<0?"LP":val>0?"HP":"OFF"):
               k==2u&&v->delay_parked?"DLY PARK":
               k!=3u&&!val?"OFF":"",n);
}
/* Representative filter response, not measured frequency response.
 * x represents increasing frequency, y relative attenuation. LP/HP have
 * inverse shapes and every nonzero position retains a visible knee. */
static void uxl_filter_response(int32_t value,uint16_t ink)
{
    cv_line(12,101,228,101,T_MID);
    cv_line(12,53,12,101,T_MID);
    if(!value){cv_line_t(14,58,224,58,ink,2);return;}
    int32_t amount=value<0?-value:value;
    int32_t knee=value<0?210-amount*168/100:28+amount*168/100;
    if(value<0){
        cv_line_t(14,58,knee-12,58,ink,2);
        cv_line_t(knee-12,58,knee+12,98,ink,2);
        cv_line_t(knee+12,98,224,98,ink,2);
    }else{
        cv_line_t(14,98,knee-12,98,ink,2);
        cv_line_t(knee-12,98,knee+12,58,ink,2);
        cv_line_t(knee+12,58,224,58,ink,2);
    }
}
static void uxl_filter_macro(int32_t x,int32_t y,uint32_t k,const uxl_filter_view_t *v)
{
    char b[16];uxl_filter_text(v,k,b,sizeof b);
    uxl_control_head(x,y,114,k,uxl_filter_label(v,k),b,T_THEME,v->hot,0,0);
    int32_t value=uxl_filter_value(v,k),bx=x+30,pos=bx+value*78/100;
    if(value&&pos==bx)pos=bx+1;
    cv_line(bx,y+25,bx+78,y+25,T_MID);
    if(pos>bx)cv_rect(bx,y+24,pos-bx,3,T_THEME);
    cv_rect(pos-1,y+23,3,5,T_TEXT);
}
static __attribute__((noinline)) void uxl_filter_paint(const uxl_filter_view_t *v)
{
    char b[16];uxl_filter_text(v,0,b,sizeof b);
    uxl_control_head(4,30,114,0,"FILTER",b,T_ACCENT,v->hot,0,0);
    uxl_filter_response(uxl_filter_value(v,0),v->hot==0u?T_TEXT:T_ACCENT);
    /* Global macros outside the selected-track response. DRY SUM throw
     * is a distinct additive input; held throws are per-track actions. */
    uxl_filter_macro(4,112,1,v);
    uxl_filter_macro(122,112,2,v);
    uxl_filter_macro(4,168,3,v);
    if(!v->harm&&!v->depth_key)cv_text(4,151,&AF_S,"USE FX KEY",T_TEXT);
    uint16_t rev=v->throw_amt?T_THEME:T_DIM;
    uint16_t dly=v->throw_amt&&!v->delay_parked?T_THEME:T_DIM;
    cv_text(122,144,&AF_S,"DRY",T_THEME);
    cv_line(153,154,177,154,rev);
    cv_line(153,156,179,156,rev);
    cv_line(177,154,177,150,dly);
    cv_line(179,156,179,152,dly);
    cv_line(177,150,194,150,dly);cv_line(179,152,194,152,dly);
    cv_line(177,154,177,166,rev);cv_line(179,156,179,168,rev);
    cv_line(177,166,194,166,rev);cv_line(179,168,194,168,rev);
    cv_text(198,143,&AF_S,"DLY",dly);cv_text(198,159,&AF_S,"REV",rev);
    if(v->delay_parked){cv_line(186,147,192,153,T_TEXT);cv_line(186,153,192,147,T_TEXT);}
    if(v->rev_throw)cv_text(122,176,&AF_S,"TRK>REV",T_ACCENT);
    if(v->echo_throw&&!v->delay_parked)cv_text(122,187,&AF_S,"TRK>DLY",T_ACCENT);
}
