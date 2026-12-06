/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 bonszaimusic
 * SEL held layer in PLAY, driven through the web emulator's input path. A shared-key track (bus, EXT): OCT+ ALL does
 * nothing, OCT- puts the raw HARMONY key (mode, root, scale) back as it was when the layer opened. A track with its
 * own key keeps the ALL journal. Edits are made before and after the layer has opened. */
#define FELUCCA_HOME_PERF 1
#define FELUCCA_PERF_HW 1
#define FELUCCA_PAIR_MORPH 1
#define FELUCCA_CPU2 0
#define CARAVEL_ACTION_BANKS 1
#define FELUCCA_RANDOM_MORPH 1
#define CARAVEL_SLIM 1
#define CARAVEL_STASIS_EXPAND 1
#define CARAVEL_REVERB_MINIMAL 1
#define CARAVEL_FORMAT2 1
#define CARAVEL_UX_LAYERS 1
#define CARAVEL_UX_EVOLVE 1
#define CARAVEL_ELASTIC_P1 1
#define CARAVEL_ELASTIC_PLAYABLE 1
#define CARAVEL_UX_CAPTURE 1
#define CARAVEL_STASIS2 1
#define CARAVEL_STASIS_SCOPE_V6 1
#define CARAVEL_UX_BUILD_FX_PLAY_STYLE 1
#include "../web/emu/felucca_web.c"
#include <assert.h>
#include <stdio.h>
static uint32_t held,cases;
static void frame(void){web_render(705);}
static void frames(uint32_t n){while(n--)frame();}
static void down(uint32_t b){held|=1u<<b;web_buttons(held);}
static void up(uint32_t b){held&=~(1u<<b);web_buttons(held);}
static void press(uint32_t b){down(b);frame();up(b);frame();}
static void key(uint32_t k){web_keys(1u<<k);frame();web_keys(0);frame();}
static void turn(uint32_t r,int s){web_enc(r,s);frame();frames(20);}
static uint32_t gates(void){uint32_t n=0;for(uint32_t t=0;t<NTRK;t++)for(uint32_t v=0;v<NVOICE;v++)n+=trk[t].v[v].gate!=0;return n;}
static uint32_t page_of(uint32_t graph){for(uint32_t i=0;i<NPAGES;i++)if(PAGES[i].graph==graph&&PAGES[i].fam==FAM_SCL)return i;assert(0);return 0;}
static void reset(void){
    held=0;web_buttons(0);web_keys(0);frames(80);seq_stop();project_init_runtime();ml_off();
    ui.home=ui.menu=ui.confirm=ui.layer=ui.lock=0;ui.ly=0;ui.msg_t=0;uxl.play=1;song.sel=1;
    layer_seen|=(uint8_t)(1u<<LAYER_SCL);cases++;
}
static void set_role(uint32_t role){
    harm_choose_role(TSEL,HROLE_FOLLOW);
    if(role==1u)TSEL->p[P_CHRD]=CH_BUS;
    if(role==2u)harm_choose_role(TSEL,HROLE_EXT);
    assert(!harm_has_key(TSEL));
}
static void shared_case(uint32_t role,uint32_t mode,uint32_t context,uint32_t how){
    int16_t before[NTRK][3];
    reset();
    for(uint32_t t=0;t<NTRK;t++){before[t][0]=trk[t].p[P_ROOT]=(int16_t)(1u+t);before[t][1]=trk[t].p[P_SCALE]=(int16_t)(2u+t);before[t][2]=trk[t].p[P_QUANT]=(int16_t)(t&1u);}
    set_role(role);
    harmony_key_mode=(uint8_t)mode;harmony_key_root=9;harmony_key_scale=7;
    if(context==0u)ui.home=1;else{ui.home=0;ui.page=(uint8_t)(context==1u?0u:page_of(GR_HARMONY));}
    down(B_SCL);frame();
    /* how: 0 OCT+ first then edits , 1 key before HOLD, 2 K1 before HOLD, 3 K2 before HOLD, 4 map open then key */
    if(how==0u){press(B_OCTUP);assert(layer_open()==LAYER_SCL);}
    if(how==4u){frames(80);assert(layer_open()==LAYER_SCL);}
    if(how==0u){
        for(uint32_t t=0;t<NTRK;t++)assert(trk[t].p[P_ROOT]==before[t][0]&&trk[t].p[P_SCALE]==before[t][1]&&trk[t].p[P_QUANT]==before[t][2]);
        assert(harmony_key_mode==mode&&harmony_key_root==9&&harmony_key_scale==7);
    }
    uint32_t scale=harmony_key_scale_eff(),root=harmony_key_root_eff();
    if(how==0u||how==1u||how==4u){key(2);assert(harmony_key_mode==1&&harmony_key_root==7);}
    if(how==0u){turn(EN_K1,1);turn(EN_K2,1);assert(harmony_key_root==8&&harmony_key_scale==scale+1u);}
    if(how==2u){turn(EN_K1,1);assert(harmony_key_mode==1&&harmony_key_root==(root+1u)%12u);}
    if(how==3u){turn(EN_K2,1);assert(harmony_key_mode==1&&harmony_key_scale==scale+1u);}
    press(B_OCTDN);
    assert(harmony_key_mode==mode&&harmony_key_root==9&&harmony_key_scale==7);
    assert(!gates());
    harmony_key_root=10;press(B_OCTDN);assert(harmony_key_root==10);
    /* second gesture inside the same hold restores the opening value again */
    turn(EN_K1,1);press(B_OCTDN);assert(harmony_key_mode==mode&&harmony_key_root==9&&harmony_key_scale==7);
    up(B_SCL);frames(4);
}
static void local_case(void){
    reset();ui.home=1;harm_choose_role(TSEL,HROLE_NOTES);assert(harm_has_key(TSEL));
    for(uint32_t t=0;t<NTRK;t++)trk[t].p[P_ROOT]=(int16_t)(1u+t);
    harmony_key_mode=1;harmony_key_root=9;harmony_key_scale=7;
    down(B_SCL);frame();press(B_OCTUP);
    for(uint32_t t=0;t<NTRK;t++)assert(trk[t].p[P_ROOT]==2);
    press(B_OCTUP);harmony_key_root=10;press(B_OCTDN);
    for(uint32_t t=0;t<NTRK;t++)assert(trk[t].p[P_ROOT]==(int16_t)(1u+t));
    assert(harmony_key_root==10);up(B_SCL);frames(4);
}
static void no_edit_case(void){      /* opened, nothing edited: OCT- must leave a later external key alone */
    reset();ui.home=1;set_role(0);harmony_key_mode=0;harmony_key_root=9;
    down(B_SCL);frames(80);harmony_key_root=4;press(B_OCTDN);assert(harmony_key_root==4);up(B_SCL);frames(4);
}
/* F2: SEL, then OCT+ held, SEL let go, ALGO turned (the selection moves; the open gesture keeps the track it opened on), OCT+ let
 * go. ALL copies the OPENING track's key, so it has to be judged by the OPENING track's role as well as the selected one's:
 * a shared-key opener (its ROOT/SCALE/QUANT are hidden stored values) never copies them, whatever track is selected now. */
static uint32_t deferred_cases;
static void role_local(uint32_t t,uint32_t local){
    harm_choose_role(&trk[t],HROLE_FOLLOW);
    if(local)harm_choose_role(&trk[t],HROLE_NOTES);
    assert(harm_has_key(&trk[t])==(int)local);
}
/* opener = T2 (song.sel 1), after ALGO the selected track is T3; sel_first: SEL let go before ALGO (1) or ALGO while SEL is held (0) */
static void deferred_case(uint32_t opener_local,uint32_t target_local,uint32_t sel_first,uint32_t context){
    int16_t before[NTRK][3];
    reset();
    for(uint32_t t=0;t<NTRK;t++){before[t][0]=trk[t].p[P_ROOT]=(int16_t)(1u+t);before[t][1]=trk[t].p[P_SCALE]=(int16_t)(2u+t);before[t][2]=trk[t].p[P_QUANT]=(int16_t)(t&1u);}
    role_local(1,opener_local);role_local(2,target_local);
    harmony_key_mode=1;harmony_key_root=9;harmony_key_scale=7;
    if(context==0u)ui.home=1;else{ui.home=0;ui.page=0;}
    down(B_SCL);frame();down(B_OCTUP);frame();
    assert(layer_open()==LAYER_SCL&&lys.trk==1u&&(lys.oct&2u));
    if(sel_first){up(B_SCL);frame();assert(!layer_held()&&(lys.oct&2u));}
    turn(EN_ALGO,1);
    const uint32_t moved=sel_first;   /* SEL still held: the knob is taken by the layer and the selection stays */
    assert(song.sel==(moved?2u:1u)&&lys.trk==1u);
    const uint32_t gates0=gates(),writes0=web_flash_writes;
    up(B_OCTUP);frame();frames(4);
    assert(!(lys.oct&2u)&&gates()==gates0&&web_flash_writes==writes0);
    const uint32_t cur_local=moved?target_local:opener_local;
    const uint32_t copies=opener_local&&cur_local;   /* ALL copies the opener only if the opener and the selected track are both local */
    for(uint32_t t=0;t<NTRK;t++){
        if(copies){assert(trk[t].p[P_ROOT]==before[1][0]&&trk[t].p[P_SCALE]==before[1][1]&&trk[t].p[P_QUANT]==before[1][2]);}
        else{assert(trk[t].p[P_ROOT]==before[t][0]&&trk[t].p[P_SCALE]==before[t][1]&&trk[t].p[P_QUANT]==before[t][2]);}
    }
    assert(harmony_key_mode==1&&harmony_key_root==9&&harmony_key_scale==7);
    if(!sel_first)up(B_SCL);
    frames(4);deferred_cases++;cases++;
}
int main(void){
    web_nor_erase();web_boot();for(uint32_t i=0;i<1200;i++)web_render(44);
    ui_prefs|=PREF_ANIM_OFF;
    for(uint32_t how=0;how<5u;how++)
        for(uint32_t role=0;role<3u;role++)for(uint32_t mode=0;mode<2u;mode++)for(uint32_t c=0;c<3u;c++)shared_case(role,mode,c,how);
    local_case();
    no_edit_case();
    assert(cases==92u);
    for(uint32_t o=0;o<2u;o++)for(uint32_t t=0;t<2u;t++)for(uint32_t f=0;f<2u;f++)for(uint32_t c=0;c<2u;c++)deferred_case(o,t,f,c);
    assert(deferred_cases==16u);
    printf("SEL shared-key ALL suppression, raw undo, local ALL journal, deferred SEL / ALGO: PASS (%u cases, %u deferred)\n",(unsigned)cases,(unsigned)deferred_cases);
    return 0;
}
