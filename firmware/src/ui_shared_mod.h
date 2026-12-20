/* SPDX-License-Identifier: GPL-3.0-only */
/* BUILD MOD: configured matrix routes, never a measured modulation signal.
 * K1 selects a slot; only K2..4 are stored values. */
typedef struct {
    uint8_t slot:2,track:2,bipolar:1,interact:1;
    uint8_t marked:4,eligible:4;
    uint8_t src,dst,hot;
    uint8_t availability:4,dormant:4; /* configured but context-inactive slots */
    uint8_t mask:4,blocked:4; /* one bit per matrix slot */
    int8_t amt;
    char dst_name[10];
    uint8_t other[4]; /* three 10-bit route summaries, in slot order excluding selected */
} uxl_mod_snap_t;
_Static_assert(NMSLOT==4u && MS_N<=16u && MD_N<=32u,"MOD overview route encoding");
_Static_assert(sizeof(uxl_mod_snap_t)==22u,"MOD overview keeps the body frame size");

/* Source and destination are the actual configured IDs; sign is separate
 * from source polarity. Invalid IDs are displayed as OFF. No live signal. */
static uint16_t uxl_mod_route_bits(uint32_t src,uint32_t dst,int32_t amt)
{
    return (uint16_t)((src<MS_N?src:0u)|((dst<MD_N?dst:0u)<<4)|((uint32_t)(amt<0)<<9));
}
static void uxl_mod_other_set(uxl_mod_snap_t *v,uint32_t slot,uint16_t route)
{
    if(slot>=NMSLOT||slot==v->slot)return;
    uint32_t bit=10u*(slot-(slot>v->slot)),i=bit/8u,shift=bit%8u;
    uint32_t w=v->other[i]|((uint32_t)v->other[i+1u]<<8);
    w=(w&~(0x3ffu<<shift))|(((uint32_t)route&0x3ffu)<<shift);
    v->other[i]=(uint8_t)w;
    v->other[i+1u]=(uint8_t)(w>>8);
}
static uint16_t uxl_mod_route_at(const uxl_mod_snap_t *v,uint32_t slot)
{
    if(slot>=NMSLOT)return 0;
    if(slot==v->slot)return uxl_mod_route_bits(v->src,v->dst,v->amt);
    uint32_t bit=10u*(slot-(slot>v->slot)),i=bit/8u,shift=bit%8u;
    uint32_t w=v->other[i]|((uint32_t)v->other[i+1u]<<8);
    return (uint16_t)((w>>shift)&0x3ffu);
}
enum { UXL_MOD_READY, UXL_MOD_NO_SRC, UXL_MOD_NO_DST, UXL_MOD_ZERO };
static uint8_t uxl_mod_route_state(uint32_t src,uint32_t dst,int32_t amt)
{
    if(!src||src>=MS_N)return UXL_MOD_NO_SRC;
    if(!dst||dst>=MD_N)return UXL_MOD_NO_DST;
    return amt?UXL_MOD_READY:UXL_MOD_ZERO;
}
/* Configured destination context, not measured modulation or live waveform. */
enum { UXL_MOD_AVAILABLE, UXL_MOD_RETIRED, UXL_MOD_ENGINE, UXL_MOD_WAVE, UXL_MOD_PENDING,
       UXL_MOD_PAIR_SOURCE, UXL_MOD_PAIR_OFF, UXL_MOD_PAIR_TRACK,
       UXL_MOD_STASIS_MODE, UXL_MOD_STASIS_UNSUPPORTED,
       UXL_MOD_NO_SHAPE, UXL_MOD_NO_SPAN };
_Static_assert(UXL_MOD_NO_SPAN<16,"MOD availability encoding");
static int uxl_mod_dormant(uint8_t reason)
{
    return reason==UXL_MOD_PENDING||reason==UXL_MOD_PAIR_OFF||
           reason==UXL_MOD_PAIR_TRACK||reason==UXL_MOD_STASIS_MODE;
}
enum { UXL_MOD_PAIR_DISABLED, UXL_MOD_PAIR_OTHER, UXL_MOD_PAIR_MEMBER };
static uint8_t uxl_mod_availability(uint32_t src,uint32_t dst,uint32_t requested,
                                    uint32_t effective,int32_t wave,
                                    uint32_t pair_context,uint32_t stasis_mode)
{
    (void)src;(void)pair_context;(void)stasis_mode;
#if FELUCCA_PAIR_MORPH
    if(dst==MD_PAIR){
        if(src!=MS_LFO&&src!=MS_LFO2)return UXL_MOD_PAIR_SOURCE;
        if(pair_context==UXL_MOD_PAIR_DISABLED)return UXL_MOD_PAIR_OFF;
        if(pair_context!=UXL_MOD_PAIR_MEMBER)return UXL_MOD_PAIR_TRACK;
        return UXL_MOD_AVAILABLE;
    }
#endif
#if CARAVEL_REVERB_MINIMAL
    if(dst==MD_STCAP||dst==MD_STSTR||dst==MD_STMOTN
#if CARAVEL_STASIS_EXPAND
       ||dst==MD_STSCAN
#endif
       )return stasis_mode?UXL_MOD_AVAILABLE:UXL_MOD_STASIS_MODE;
#elif CARAVEL_STASIS_EXPAND
    /* The enum can exist without the shared STASIS modulation dispatch. */
    if(dst==MD_STSCAN)return UXL_MOD_STASIS_UNSUPPORTED;
#endif
    if(dst==MD_PD_FB)return UXL_MOD_RETIRED;
    if(dst!=MD_MORPH)return UXL_MOD_AVAILABLE;
    if(requested!=0u)return UXL_MOD_ENGINE;
    if(wave<0||wave>=4)return UXL_MOD_WAVE;
    if(effective!=requested)return UXL_MOD_PENDING;
    return UXL_MOD_AVAILABLE;
}
/* The configured engine label is not necessarily the running renderer.
 * Only unconditional absence is blocked here; wave-dependent SHP and
 * enum modulation can still have a consumer, so do not infer audibility. */
static uint8_t uxl_mod_engine_availability(uint8_t current,uint32_t dst,
                                            uint32_t requested,uint32_t effective,
                                            int32_t span)
{
    if(current!=UXL_MOD_AVAILABLE)return current;
    if(dst!=MD_SHP&&!MD_ENGINE(dst))return current;
    if(requested!=effective)return UXL_MOD_PENDING;
    if(dst==MD_SHP&&effective==ENGI_PHYS&&!(CARAVEL_PHYS_BBD&&TSEL->p[P_E0]>=4))return UXL_MOD_NO_SHAPE;
    if(MD_ENGINE(dst)&&span<=0)return UXL_MOD_NO_SPAN;
    return current;
}
static const char *uxl_mod_context(uint32_t dst)
{
    switch(dst){
    case MD_PITCH:case MD_CUT:case MD_SHP:return "VOICE OFFSET";
    case MD_AMP:return "VOICE GAIN";
    case MD_RATE:return "LFO1 RATE";
    case MD_VIB:return "LFO1 PITCH DEPTH";
    case MD_DEPTH:return "LFO1 DEPTH / SCALE";
    case MD_VEL:return "NOTE-ON VEL";
    case MD_TIME:return "SEQ x1 DELAY";
    case MD_MORPH:return "ANALOG MORPH";
    case MD_PD_FB:return "LEGACY PHASE FB";
#if FELUCCA_PAIR_MORPH
    case MD_PAIR:return "PAIR MIX";
#endif
#if CARAVEL_REVERB_MINIMAL
    case MD_STCAP:case MD_STSTR:case MD_STMOTN:
#if CARAVEL_STASIS_EXPAND
    case MD_STSCAN:
#endif
        return "SHARED STASIS BUS";
#elif CARAVEL_STASIS_EXPAND
    case MD_STSCAN:return "SHARED STASIS BUS";
#endif
    default:return MD_ENGINE(dst)?"ENGINE PARAMETER":"TRACK PARAMETER";
    }
}
/* Evaluation scope follows the consumer, not merely the stored source ID.
 * ENV at nonvoice consumers is the latest note's envelope, not the new
 * note's envelope. VEL/KEY/RAND use the event itself at VEL/TIME. */
static int uxl_mod_shared_endpoint(uint32_t dst)
{
#if FELUCCA_PAIR_MORPH
    if(dst==MD_PAIR)return 1;
#endif
#if CARAVEL_REVERB_MINIMAL
    if(dst==MD_STCAP||dst==MD_STSTR||dst==MD_STMOTN
#if CARAVEL_STASIS_EXPAND
       ||dst==MD_STSCAN
#endif
       )return 1;
#endif
    (void)dst;
    return 0;
}
static const char *uxl_mod_source_caption(uint32_t src,uint32_t dst,int bipolar)
{
    const char *plain=bipolar?"BI / +/-":"UNI / 0+";
    if(!src||src>=MS_N||!dst||dst>=MD_N||dst==MD_PD_FB)return plain;
#if FELUCCA_PAIR_MORPH
    if(dst==MD_PAIR&&src!=MS_LFO&&src!=MS_LFO2)return plain;
#endif
#if CARAVEL_STASIS_EXPAND && !CARAVEL_REVERB_MINIMAL
    if(dst==MD_STSCAN)return plain;
#endif
    if(MS_VOICE(src)){
        if(dst<=MD_AMP)return bipolar?"BI: VOICE":"UNI: VOICE";
        if(src==MS_ENV)return "UNI: LAST ENV";
        if(dst==MD_VEL)return bipolar?"BI: NOTE EVENT":"UNI: NOTE EVENT";
        if(dst==MD_TIME)return bipolar?"BI: STEP EVENT":"UNI: STEP EVENT";
        return bipolar?"BI: LAST NOTE":"UNI: LAST NOTE";
    }
    if(src==MS_LFO){
        /* mod_depth and mod_stasis_update take LFO1 before depth scaling;
         * mod_begin, mod_at_note and pair_mix_begin take it after scaling. */
        int pre=dst==MD_DEPTH;
#if CARAVEL_REVERB_MINIMAL
        if(dst==MD_STCAP||dst==MD_STSTR||dst==MD_STMOTN
#if CARAVEL_STASIS_EXPAND
           ||dst==MD_STSCAN
#endif
           )pre=1;
#endif
        if(pre)return bipolar?"BI: PRE DEPTH":"UNI: PRE DEPTH";
        return bipolar?"BI: POST DEPTH":"UNI: POST DEPTH";
    }
    return bipolar?"BI: TRACK":"UNI: TRACK";
}
static const char *uxl_mod_status(const uxl_mod_snap_t *v)
{
    switch(uxl_mod_route_state(v->src,v->dst,v->amt)){
    case UXL_MOD_NO_SRC:return "NO SOURCE";
    case UXL_MOD_NO_DST:return "NO DEST";
    case UXL_MOD_ZERO:return "AMOUNT ZERO / NO ROUTE";
    default:
        switch(v->availability){
        case UXL_MOD_RETIRED:return "UNAVAILABLE: RETIRED TARGET";
        case UXL_MOD_ENGINE:return "UNAVAILABLE: USE ANALOG";
        case UXL_MOD_WAVE:return "USE SAW/SQR/TRI/SIN";
        case UXL_MOD_PENDING:return "ENGINE CHANGE PENDING";
        case UXL_MOD_PAIR_SOURCE:return "PAIR: LFO1/LFO2 ONLY";
        case UXL_MOD_PAIR_OFF:return "PAIR OFF";
        case UXL_MOD_PAIR_TRACK:return "NOT A PAIR TRACK";
        case UXL_MOD_STASIS_MODE:return "SELECT STASIS MODE";
        case UXL_MOD_STASIS_UNSUPPORTED:return "STASIS UNAVAILABLE";
        case UXL_MOD_NO_SHAPE:return "NO SHP IN PHYS";
        case UXL_MOD_NO_SPAN:return "TARGET HAS NO RANGE";
        default:return "CONFIGURED ROUTE";
        }
    }
}
/* A compact graph of the four independent configured edges of this track.
 * Duplicate endpoints remain separate slots. E1..E8 are stable engine
 * parameter IDs; the selected route above shows the actual descriptor name.
 * Inactive context shows pause bars; unsupported shows a cross.
 * Neither is a connection; zero shows no edge. */
static void uxl_mod_overview(const uxl_mod_snap_t *v)
{
    static const char *const NUM[4]={"1","2","3","4"};
    for(uint32_t k=0;k<NMSLOT;k++){
        uint16_t route=uxl_mod_route_at(v,k);
        uint32_t src=route&15u,dst=(route>>4)&31u;
        int32_t x=4+UXL_I+(UXL_I?2:0)+(int32_t)(k%2u)*(118-UXL_I*2+(UXL_I?2:0)),y=168+(int32_t)(k/2u)*15;
        int configured=!!(v->mask&(1u<<k)),blocked=!!(v->blocked&(1u<<k));
        const char *sn=src==MS_LFO?"LFO1":N_MSRC[src<MS_N?src:0u];
        const char *dn=N_MDST[dst<MD_N?dst:0u];
        cv_text(x,y+1,&AF_S,NUM[k],T_TEXT);
        if(k==v->slot)cv_frame(x-2,y,11,14,T_TEXT);
        cv_free_text(x+12,y+1,&AF_S,sn,configured?T_TEXT:T_MID,T_BG,38);
        cv_free_text(x+70,y+1,&AF_S,dn,configured?T_TEXT:T_MID,T_BG,43-UXL_I);
        if(configured){
            cv_text(x+51,y+1,&AF_S,(route&512u)?"-":"+",T_TEXT);
            if(v->dormant&(1u<<k)){
                cv_rect(x+60,y+4,1,7,T_TEXT);
                cv_rect(x+64,y+4,1,7,T_TEXT);
            }else if(blocked){
                cv_line_t(x+59,y+4,x+65,y+10,T_TEXT,1);
                cv_line_t(x+65,y+4,x+59,y+10,T_TEXT,1);
            }else{
                cv_rect(x+59,y+7,8,1,T_ACCENT);
                if(uxl_mod_shared_endpoint(dst))cv_rect(x+59,y+9,6,1,T_ACCENT);
                cv_line_t(x+63,y+4,x+67,y+7,T_ACCENT,1);
                cv_line_t(x+63,y+10,x+67,y+7,T_ACCENT,1);
            }
        }else if(src&&dst)cv_text(x+51,y+1,&AF_S,"0",T_MID);
    }
}
static __attribute__((noinline)) void uxl_mod_paint(const uxl_mod_snap_t *v,const char *amount)
{
    static const char *const SLOT[4]={"1 OF 4","2 OF 4","3 OF 4","4 OF 4"};
    int ready=uxl_mod_route_state(v->src,v->dst,v->amt)==UXL_MOD_READY && v->availability==UXL_MOD_AVAILABLE;
    const char *src=v->src==MS_LFO?"LFO1":N_MSRC[v->src];
    uxl_control_head(4+UXL_I,31,232-2*UXL_I,0,"SLOT",SLOT[v->slot],T_ACCENT,v->hot,0,0);
    for(uint32_t k=0;k<4u;k++){
        int32_t x=127+(int32_t)k*26;
        if((v->mask&(1u<<k))&&!(v->blocked&(1u<<k)))cv_rect(x+3,36,14,10,T_ACCENT);
        else {
            cv_frame(x+3,36,14,10,T_MID);
            if(v->blocked&(1u<<k)){
                cv_line_t(x+4,37,x+15,44,T_TEXT,1);
                cv_line_t(x+15,37,x+4,44,T_TEXT,1);
            }
        }
        if(k==v->slot)cv_frame(x,33,20,16,T_TEXT);
    }
    uxl_control_head(4+UXL_I,67,114-UXL_I,1,"SOURCE",src,T_ACCENT,v->hot,v->marked,v->interact&&!!(v->eligible&2u));
    uxl_control_head(122,67,114-UXL_I,2,"DEST",v->dst_name,T_ACCENT,v->hot,v->marked,v->interact&&!!(v->eligible&4u));
    if(v->src)cv_free_text(4+UXL_I,91,&AF_S,uxl_mod_source_caption(v->src,v->dst,v->bipolar),T_MID,T_BG,114-UXL_I);
    if(v->dst)cv_free_text(122,91,&AF_S,uxl_mod_context(v->dst),T_TEXT,T_BG,114-UXL_I);
    /* The connector represents configuration, not an audio or live value. */
    if(ready){
        cv_rect(30,108,181,2,T_ACCENT);
        /* Double connector: the configured contribution joins a shared
         * PAIR or STASIS collector, not a local track parameter. */
        if(uxl_mod_shared_endpoint(v->dst))cv_rect(30,112,178,2,T_ACCENT);
        cv_line_t(204,103,211,109,T_ACCENT,2);
        cv_line_t(211,109,204,115,T_ACCENT,2);
    }
    cv_free_text(4+UXL_I,119,&AF_S,uxl_mod_status(v),ready?T_TEXT:T_MID,T_BG,232-2*UXL_I);
    uxl_control_head(4+UXL_I,140,232-2*UXL_I,3,"AMOUNT",amount,T_ACCENT,v->hot,v->marked,v->interact&&!!(v->eligible&8u));
    int32_t pos=180+(int32_t)v->amt*50/64;
    cv_rect(130,156,101,1,T_MID);
    if(pos!=180)cv_rect(pos<180?pos:180,155,(pos<180?180-pos:pos-180)+1,3,T_ACCENT);
    cv_rect(180,152,1,9,T_MID);
    cv_rect(pos-1,154,3,5,T_TEXT);
    /* Leave clearance for actual AF_S qualifier ink (including slash)
     * between the K1 bottom at y53 and SOURCE/DEST top at y66. */
    if(v->dst==MD_TIME)
        cv_free_text(4+UXL_I,52,&AF_S,"LATE ONLY / NON-RATCHET NOTE",T_MID,T_BG,232-2*UXL_I);
    if(ready&&(v->dst==MD_AMP||v->dst==MD_DEPTH))
        cv_free_text(4+UXL_I,52,&AF_S,v->amt>0?"LOW SOURCE: REDUCED GAIN":"HIGH SOURCE: REDUCED GAIN",T_MID,T_BG,232-2*UXL_I);
    uxl_mod_overview(v);
}
