/* SPDX-License-Identifier: GPL-3.0-only */
/* Include after fx_arch_get/set and param_desc_t in the V2 UI translation
 * unit. These are session-only typed IDs, never HP/MIDI/raw song indices. */
static const char *const UXL_SHM_SHIFT_NAMES[]={"+12","+7","-12"};
static const char *const UXL_SHM_BUS_NAMES[]={"A","B"};
static const param_desc_t UXL_SHM_DESC[]={
    {"SHIFT A",F_ENUM,0,2,0,UXL_SHM_SHIFT_NAMES,"st"},
    {"SHIFT B",F_ENUM,0,2,2,UXL_SHM_SHIFT_NAMES,"st"},
    {"BLOOM",F_PCT,0,100,55,0,""},
    {"TONE",F_INT,0,127,64,0,""},
    {"BUS",F_ENUM,0,1,0,UXL_SHM_BUS_NAMES,""},
    {"FEED",F_PCT,0,127,65,0,""},
    {"INTENS",F_INT,0,6,0,0,"dB"}
};
static const param_desc_t *uxl_shm_binding(unsigned route,unsigned slot,unsigned *id)
{
    static const uint8_t IDS[]={FXA_SHIFT_A,FXA_SHIFT_B,FXA_BLOOM,FXA_TONE,
                                FXA_BUS,FXA_FEED,FXA_INTENSITY};
    if(route>1u||slot>=4u||(route&&slot==3u))return 0;
    unsigned i=route?4u+slot:slot;
    *id=IDS[i];return &UXL_SHM_DESC[i];
}
