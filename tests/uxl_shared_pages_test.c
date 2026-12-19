/* SPDX-License-Identifier: GPL-3.0-only */
/* Isolated shared navigation and momentary journal fixture; not firmware ABI,
 * LCD, DSP, codec, MIDI or a hardware gesture test. */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#define NELEM(a) (sizeof(a)/sizeof((a)[0]))
#define NTRK 4u
#define P_E0 106u
#define P_FILT 12u
#define G_RTYPE 0u
#define HP_TRACK 1u
#define HP_GLOBAL 2u
#define HP_LFO2 3u
#define GR_LFO2 3u
#define GR_LFO2SYNC 4u
#define NMSLOT 4u
static uint8_t mod_ui_slot;
static uint32_t lfo2_page_target(uint32_t graph,uint32_t k){return graph==GR_LFO2?400u+k:k<3u?404u+k:0u;}
#define UXL_KFILT 0xF0u
#define UXL_KTONE 0xF1u
#define UXL_KSTASIS 0xF4u
#define SC_TRACK 0u
#define SC_GLOBAL 1u
#define F_ENUM 1u
#define EN_K1 2u
#define B_LFO 0u
#define B_HOME 1u
#define GR_EVOLVE 1u
#define GR_PAIR 2u
#define UXL_EVN (CARAVEL_ELASTIC_P1 ? 4u : 3u)
#define UXL_EV_PAIR (UXL_EVN-1u)
enum {UXL_SPACE,UXL_HARM,UXL_SHAPE,UXL_MOVE,UXL_SOUND,UXL_MIX,UXL_ARP,UXL_N};
/* The view capacity is sized from the area table's group array (five groups). */
static const struct { uint8_t g[5]; } UXL_AREA[1];
enum {FAM_FX,FAM_SCL,FAM_ENV,FAM_LFO,FAM_EDIT,FAM_GLO,FAM_ARP};
enum {FX,CHORUS,REVERB,TEXTURE,REGION,INSERT,LFO,LFO_DEST,MOD,LFO_SYNC,LFO2,LFO2_SYNC,RANDOM,JOURNEY,SPRING,SPRINGS,PAIR,ENV,MACRO};
#include "../firmware/src/ui_page_id.h"
#if CARAVEL_UX_SHARED_PAGES
#include "../firmware/src/ui_layout_profile.h"
static pl_profile_t pl_committed={PL_FULL,{0}};
#include "../firmware/src/ui_play_sets.h"
static pls_t play_sets;   /* zero: every set shows its factory content */
#endif
typedef struct {const char *title;uint8_t fam,scope,graph,id[4];
#if CARAVEL_UX_SHARED_PAGES
 uint8_t shared_key;
#endif
} page_t;
typedef struct {uint8_t kind;uint16_t id;uint8_t trk;const char *lab;} uxl_tg_t;
typedef struct {uint8_t kind,track,engine,aux;uint16_t id,page;} hp_ref_t;
#if CARAVEL_ELASTIC_P1
static uint8_t hp_el_setup_page; /* synthetic: ELASTIC setup page, used by the EVOLVE excerpt */
static int uxl_el_page2(void){return hp_el_setup_page&1u;}
#endif
typedef struct {int32_t fmt,min,max;} param_desc_t;
static page_t PAGES[]={
 {"FX",FAM_FX,SC_TRACK,0,{1,2,3,4} UXL_PAGE_TAG(UXL_PAGE_NONE)},
 {"CHORUS",FAM_FX,SC_GLOBAL,0,{8,9,255,255} UXL_PAGE_TAG(UXL_PAGE_CHORUS)},
 {"REVERB",FAM_FX,SC_GLOBAL,0,{10,11,12,13} UXL_PAGE_TAG(UXL_PAGE_NONE)},
 {"TEXTURE",FAM_FX,SC_GLOBAL,0,{14,15,16,17} UXL_PAGE_TAG(UXL_PAGE_NONE)},
 {"REGION",FAM_FX,SC_GLOBAL,0,{18,19,20,21} UXL_PAGE_TAG(UXL_PAGE_NONE)},
 {"INSERT",FAM_FX,SC_TRACK,0,{22,23,255,255} UXL_PAGE_TAG(UXL_PAGE_NONE)},
 {"LFO",FAM_LFO,SC_TRACK,0,{30,31,32,33} UXL_PAGE_TAG(UXL_PAGE_LFO_SOURCE)},
 {"LFO DEST",FAM_LFO,SC_TRACK,0,{34,35,36,37} UXL_PAGE_TAG(UXL_PAGE_LFO_DEST)},
 {"MOD",FAM_LFO,SC_TRACK,0,{255,38,39,40} UXL_PAGE_TAG(UXL_PAGE_MOD)},
 {"LFO SYNC",FAM_LFO,SC_TRACK,0,{41,42,43,255} UXL_PAGE_TAG(UXL_PAGE_LFO_SYNC)},
 {"LFO2",FAM_LFO,SC_TRACK,GR_LFO2,{255,255,255,255} UXL_PAGE_TAG(UXL_PAGE_LFO2_SOURCE)},
 {"LFO2 SYNC",FAM_LFO,SC_TRACK,GR_LFO2SYNC,{255,255,255,255} UXL_PAGE_TAG(UXL_PAGE_LFO2_SYNC)},
 {"RANDOM",FAM_LFO,SC_TRACK,GR_EVOLVE,{255,255,255,255} UXL_PAGE_TAG(UXL_PAGE_NONE)},
 {"JOURNEY",FAM_LFO,SC_TRACK,GR_EVOLVE,{255,255,255,255} UXL_PAGE_TAG(UXL_PAGE_NONE)},
 {"SPRING",FAM_LFO,SC_TRACK,GR_EVOLVE,{255,255,255,255} UXL_PAGE_TAG(UXL_PAGE_NONE)},
 {"SPRINGS",FAM_LFO,SC_TRACK,GR_EVOLVE,{255,255,255,255} UXL_PAGE_TAG(UXL_PAGE_NONE)},
 {"PAIR",FAM_LFO,SC_TRACK,GR_PAIR,{255,255,255,255} UXL_PAGE_TAG(UXL_PAGE_NONE)},
 {"ENV",FAM_ENV,SC_TRACK,0,{50,51,52,53} UXL_PAGE_TAG(UXL_PAGE_ENV)},
 {"MACRO",FAM_ENV,SC_TRACK,0,{54,55,56,57} UXL_PAGE_TAG(UXL_PAGE_NONE)}
};
#define NPAGES NELEM(PAGES)
static uint32_t hidden,entries,writes,accel_calls,blocked;
static uint32_t fm1_ms;
static const char *msg;
static struct {uint32_t buttons,notes;} fm1_in;
static struct {uint8_t btn[2];} panel={{0,1}};
static struct {volatile uint8_t live_pending,live_notice;uint8_t live_full;} launch;
#define LAUNCH_STATE launch
static struct {uint8_t page,home,fam_last[UXL_N],force,msg_t,layer;} ui;
static struct {uint8_t play,area,grp[UXL_N],pl_area,pl_grp,hot_t,lvl,inter,ev_init,ev_a,ev_g,pv,cap_view,cap_auto,mom,start;
 uint16_t shared_id[UXL_N],pl_shared_id;uint32_t hint_until;hp_ref_t mom_r[4];int16_t mom_v[4];
#if CARAVEL_UX_SHARED_PAGES
 uint8_t return_hidden,return_page,return_home;
#endif
} uxl;
static struct {uint8_t eng_req;int16_t p[128];} trk[NTRK];
static int16_t globals[128],stasis_values[8],stasis_tone;
static struct {uint8_t g[1];} song={{CARAVEL_STASIS2 ? 3u : 2u}};
static int8_t perf_k[4];
static int str_eq(const char *a,const char *b){return !strcmp(a,b);}
static int page_visible(uint32_t i){assert(i<NPAGES);return !(hidden&(1u<<i));}
static uint32_t uxl_legacy_area_ng(uint32_t a){assert(a<UXL_N);return a==UXL_SPACE?(CARAVEL_STASIS2?5u:3u):a==UXL_MOVE?(CARAVEL_UX_EVOLVE?1u+UXL_EVN:1u):2u;}
static uint32_t uxl_legacy_group(uint32_t a,uint32_t g,uxl_tg_t out[4]){assert(g<uxl_legacy_area_ng(a));for(uint32_t k=0;k<4;k++)out[k]=(uxl_tg_t){HP_TRACK,(uint16_t)(10+g*4+k),255,0};return 4;}
static uint32_t hp_tid(hp_ref_t r){return r.aux?P_E0+r.id:r.id;}
static hp_ref_t hp_track_ref(uint32_t t,uint32_t id,uint32_t page){hp_ref_t r={.kind=HP_TRACK,.track=t,.engine=255,.id=id,.page=page};if(id>=P_E0){r.aux=1;r.id=id-P_E0;r.engine=trk[t].eng_req;}return r;}
static const param_desc_t *hp_desc(hp_ref_t r){static const param_desc_t d={0,0,127};if(r.kind==HP_GLOBAL)return r.id<128?&d:0;if(r.kind==HP_TRACK&&r.track<NTRK&&hp_tid(r)<128&&(r.engine==255||r.engine==trk[r.track].eng_req))return &d;return 0;}
static void hp_set(hp_ref_t r,int32_t v,int capture){assert(!capture);assert(hp_desc(r));writes++;if(r.kind==HP_GLOBAL)globals[r.id]=v;else trk[r.track].p[hp_tid(r)]=v;}
static int32_t clamp(int32_t v,int32_t lo,int32_t hi){return v<lo?lo:v>hi?hi:v;}
static int32_t uxl_clamp8(int32_t v){return clamp(v,-128,127);}
static void uxl_stasis_set(uint32_t id,int32_t v){assert(id<NELEM(stasis_values));stasis_values[id]=v;}
static int32_t accel(uint32_t role,int32_t s,int32_t range){assert(role>=EN_K1&&role<EN_K1+4);accel_calls++;return range>32?s*2:s;}
static int32_t param_turn(const param_desc_t *d,int32_t v,int32_t s){return clamp(v+s,d->min,d->max);}
static void ui_message(const char *m){msg=m;}
static int uxl_free(void){return !blocked;}
static const page_t *cur_page(void){assert(ui.page<NPAGES);return &PAGES[ui.page];}
static void page_entered(void){entries++;}
static void open_family(uint32_t fam){for(uint32_t i=0;i<NPAGES;i++)if(PAGES[i].fam==fam&&page_visible(i)){ui.page=i;ui.home=0;page_entered();return;}}
static uint32_t uxl_evp_idx(void){assert(ui.page>=RANDOM&&ui.page<=SPRINGS);return ui.page-RANDOM;}
#include "shared-candidate-excerpt.c"
static void reset(uint32_t page){memset(&uxl,0,sizeof uxl);memset(&ui,0,sizeof ui);ui.page=page;hidden=entries=writes=blocked=0;memset(&launch,0,sizeof launch);fm1_in.buttons=1u<<B_HOME;fm1_in.notes=0;msg=0;}
int main(void){
 uxl_tg_t tg[4];reset(FX);assert(uxl_group(UXL_SPACE,0,tg)==4);
#if CARAVEL_UX_SHARED_PAGES
 uint32_t ns=uxl_legacy_area_ng(UXL_SPACE),nm=uxl_legacy_area_ng(UXL_MOVE);
 assert(uxl_area_ng(UXL_SPACE)==ns+1&&uxl_area_ng(UXL_MOVE)==nm+6);
 /* Identity must survive display-title changes and reject duplicate keys. */
 const uxl_shared_t *ch=uxl_shared_by_id(UXL_SHARED_CHORUS);
 const uxl_shared_t *ld=uxl_shared_by_id(UXL_SHARED_LFO_DEST);
 assert(ch&&ld&&uxl_shared_page(ch)==CHORUS&&uxl_shared_page(ld)==LFO_DEST);
 /* A tagged page may not impersonate an untagged legacy page by title,
  * even when its own key is invalid. */
 PAGES[FX].title="RENAMED";PAGES[CHORUS].title="FX";
 assert(uxl_play_page_at(UXL_SPACE,0)==NPAGES);
 assert(uxl_play_page_find(&PAGES[CHORUS],0,0));
 PAGES[INSERT].shared_key=UXL_PAGE_CHORUS;
 assert(!uxl_play_page_find(&PAGES[CHORUS],0,0));
 PAGES[INSERT].shared_key=UXL_PAGE_NONE;PAGES[CHORUS].title="CHORUS";PAGES[FX].title="FX";
 assert(uxl_play_page_at(UXL_SPACE,0)==FX);
 PAGES[CHORUS].title="RENAMED";PAGES[INSERT].title="CHORUS";
 assert(uxl_shared_page(ch)==CHORUS&&uxl_shared_lookup_page(&PAGES[CHORUS])==ch);
 PAGES[INSERT].shared_key=UXL_PAGE_CHORUS;
 assert(uxl_shared_page(ch)==NPAGES&&!uxl_shared_available(ch));
 PAGES[INSERT].shared_key=UXL_PAGE_NONE;PAGES[INSERT].title="INSERT";PAGES[CHORUS].title="CHORUS";
 assert(uxl_shared_page(ch)==CHORUS);
 PAGES[CHORUS].fam=FAM_ENV;assert(uxl_shared_page(ch)==NPAGES);PAGES[CHORUS].fam=FAM_FX;
 assert(uxl_shared_page(ch)==CHORUS);
#if CARAVEL_STASIS2
 song.g[G_RTYPE]=2;assert(uxl_play_page_at(UXL_SPACE,4)==NPAGES);
 song.g[G_RTYPE]=3;assert(uxl_play_page_at(UXL_SPACE,4)==REVERB);
#endif
 reset(CHORUS);uxl_toggle();assert(uxl.play&&uxl_group_now()==ns&&uxl_effective_shared_id()==UXL_SHARED_CHORUS);
 assert(uxl_group(UXL_SPACE,ns,tg)==2&&tg[0].kind==HP_GLOBAL&&tg[0].id==8&&tg[1].id==9&&!tg[2].kind&&!tg[3].kind);
 uxl_select(1);assert(uxl_group_now()==ns);uxl_select(-3);assert(uxl_group_now()==ns-3);uxl_select(2);assert(uxl_group_now()==ns-1);uxl_toggle();assert(!uxl.play&&ui.page==REVERB&&entries==1&&!writes);
 uxl_toggle();assert(uxl_group_now()==ns-1);uxl_select(1);uxl_toggle();assert(ui.page==CHORUS&&!writes);
 reset(LFO_DEST);uxl_toggle();assert(uxl_effective_shared_id()==UXL_SHARED_LFO_DEST);
 assert(uxl_group(UXL_MOVE,nm,tg)==4&&tg[0].kind==HP_TRACK&&tg[3].id==37);
 for(uint32_t j=0;j<nm;j++)uxl_select(-1);
 uxl_toggle();assert(ui.page==LFO&&!writes);
 reset(FX);uxl_toggle();for(uint32_t j=0;j<ns;j++)uxl_select(1);uxl_select(-1);uxl_toggle();assert(ui.page==REVERB&&!writes);
 reset(INSERT);uxl_toggle();uxl_toggle();assert(ui.page==INSERT&&!entries&&!writes);
 reset(MOD);uxl_toggle();assert(uxl_effective_shared_id()==UXL_MOD_ID);
 for(unsigned slot=0;slot<NMSLOT;slot++){
   mod_ui_slot=slot;assert(uxl_group(UXL_MOVE,uxl_group_now(),tg)==4u&&!tg[0].kind);
   for(unsigned k=1;k<4u;k++)assert(tg[k].kind==HP_TRACK&&tg[k].id==37u+3u*slot+k);
 }
 uxl_toggle();assert(ui.page==MOD&&!entries&&!writes);
 reset(LFO);uxl_toggle();assert(uxl_effective_shared_id()==UXL_LFO_SOURCE_ID);
 assert(uxl_group(UXL_MOVE,uxl_group_now(),tg)==4u&&tg[1].id==31u);
 reset(LFO_SYNC);uxl_toggle();assert(uxl_effective_shared_id()==UXL_LFO_SYNC_ID);
 assert(uxl_group(UXL_MOVE,uxl_group_now(),tg)==3u&&tg[2].id==43u&&!tg[3].kind);
 reset(LFO2);uxl_toggle();assert(uxl_effective_shared_id()==UXL_LFO2_SOURCE_ID);
 assert(uxl_group(UXL_MOVE,uxl_group_now(),tg)==4u);
 for(unsigned k=0;k<4u;k++)assert(tg[k].kind==HP_LFO2&&tg[k].id==400u+k);
 reset(LFO2_SYNC);uxl_toggle();assert(uxl_effective_shared_id()==UXL_LFO2_SYNC_ID);
 assert(uxl_group(UXL_MOVE,uxl_group_now(),tg)==3u&&!tg[3].kind);
 for(unsigned k=0;k<3u;k++)assert(tg[k].kind==HP_LFO2&&tg[k].id==404u+k);
 uxl_toggle();assert(ui.page==LFO2_SYNC&&!writes);
 reset(CHORUS);uxl_toggle();uxl.pl_grp=0;assert(!uxl_context_changed());
 hidden=1u<<CHORUS;assert(uxl_group_now()==ns-1&&uxl.shared_id[UXL_SPACE]==UXL_SHARED_CHORUS&&uxl_context_changed());
 uxl_select(1);uxl_select(0);assert(uxl.shared_id[UXL_SPACE]==UXL_SHARED_CHORUS&&uxl_group_now()==ns-1);
 assert(uxl_shared_lookup_page(&PAGES[CHORUS])&&!uxl_shared_for_page(&PAGES[CHORUS],0));
 hidden=0;assert(uxl_group_now()==ns&&!uxl_context_changed());
 hidden=1u<<CHORUS;uxl_toggle();assert(ui.page<NPAGES&&page_visible(ui.page)&&ui.page!=CHORUS&&!writes);
 reset(FX);uxl_toggle();uxl.shared_id[UXL_SPACE]=UXL_SHARED_LFO_DEST;assert(!uxl_group_now());uxl.shared_id[UXL_SPACE]=0xFFFF;assert(!uxl_group_now());
 assert(!uxl_group(UXL_SPACE,999,tg)&&!tg[0].kind&&!tg[3].kind);
 PAGES[CHORUS].id[1]=255;PAGES[CHORUS].id[3]=9;assert(uxl_group(UXL_SPACE,ns,tg)==4&&!tg[1].kind&&!tg[2].kind&&tg[3].id==9);PAGES[CHORUS].id[1]=9;PAGES[CHORUS].id[3]=255;
 reset(CHORUS);uxl_toggle();uxl_area_tap(UXL_SPACE);assert(uxl_group_now()==0);uxl_select(-1);assert(!uxl_group_now());
 uxl_group_set(UXL_MOVE,nm);uxl_area_tap(UXL_MOVE);uxl_toggle();assert(ui.page==LFO_DEST&&!writes);
#if CARAVEL_UX_EVOLVE
 reset(LFO_DEST);uxl_toggle();uxl_group_set(UXL_MOVE,1);uxl_toggle();assert(ui.page==RANDOM);
 reset(LFO_DEST);uxl_toggle();uxl_group_set(UXL_MOVE,UXL_EVN);uxl_toggle();assert(ui.page==PAIR);
#endif
 reset(CHORUS);fm1_in.notes=1;uxl_toggle();assert(!uxl.play);fm1_in.notes=0;blocked=1;uxl_toggle();assert(!uxl.play);
 reset(LFO_DEST);uxl.play=1;fm1_in.buttons=1u<<B_LFO;
 hp_ref_t a={.kind=HP_TRACK,.track=0,.engine=255,.id=34},b=a,g={.kind=HP_GLOBAL,.track=0,.id=8};b.track=1;
 assert(uxl_mom_remember(a,10));trk[0].p[34]=20;assert(uxl_mom_remember(a,20));trk[0].p[34]=21;
 assert(uxl_mom_remember(b,30));trk[1].p[34]=31;assert(uxl_mom_remember(g,40));globals[8]=41;g.track=3;assert(uxl_mom_remember(g,41));globals[8]=42;
 hp_ref_t e=a;e.id=P_E0;trk[0].eng_req=2;assert(uxl_mom_remember(e,50));trk[0].p[P_E0]=51;
 e.id=P_E0+1;assert(!uxl_mom_remember(e,60)&&!strcmp(msg,"MOMENTARY FULL"));
 uxl_mom_poll();assert(uxl.mom==15&&trk[0].p[34]==21);fm1_in.buttons=0;uxl_mom_poll();assert(!uxl.mom&&trk[0].p[34]==10&&trk[1].p[34]==30&&globals[8]==40&&trk[0].p[P_E0]==50&&writes==4);
 reset(FX);uxl.play=1;e.id=P_E0;trk[0].eng_req=2;assert(uxl_mom_remember(e,7));trk[0].eng_req=3;trk[0].p[P_E0]=99;fm1_in.buttons=0;uxl_mom_poll();assert(trk[0].p[P_E0]==99&&!writes);
 reset(FX);uxl.play=1;a.id=P_FILT;a.track=0;assert(uxl_mom_remember(a,8));trk[0].p[P_FILT]=12;hp_ref_t fx={.kind=UXL_KFILT,.track=0};assert(uxl_mom_remember(fx,12));trk[0].p[P_FILT]=15;fx.id=1;assert(uxl_mom_remember(fx,22));fx.track=2;assert(uxl_mom_remember(fx,23));perf_k[1]=24;fm1_in.buttons=0;uxl_mom_poll();assert(trk[0].p[P_FILT]==8&&perf_k[1]==22);
#if CARAVEL_STASIS2
 reset(FX);uxl.play=1;hp_ref_t st={.kind=UXL_KSTASIS,.id=2};assert(uxl_mom_remember(st,3));stasis_values[2]=4;st.track=3;assert(uxl_mom_remember(st,4));stasis_values[2]=5;st.kind=UXL_KTONE;st.id=0;assert(uxl_mom_remember(st,33));stasis_tone=44;fm1_in.buttons=0;uxl_mom_poll();assert(stasis_values[2]==3&&stasis_tone==33);
#endif
 /* A synchronous load must settle before taking its new values. */
 reset(FX);uxl.play=1;fm1_in.buttons=1u<<B_LFO;a.id=34;a.track=0;
 assert(uxl_mom_remember(a,10));trk[0].p[34]=20;uxl_mom_back();assert(!uxl.mom&&trk[0].p[34]==10);
 trk[0].p[34]=55;fm1_in.buttons=0;uxl_mom_poll();assert(trk[0].p[34]==55);
 /* A FULL queue settles before publication, then refuses admission until notice consumed. */
 fm1_in.buttons=1u<<B_LFO;assert(uxl_mom_remember(a,55));trk[0].p[34]=60;uxl_mom_back();
 launch.live_full=1;launch.live_pending=1;assert(!uxl_mom_remember(a,55)&&!uxl.mom);
 trk[0].p[34]=77;launch.live_notice=1;launch.live_pending=0;assert(!uxl_mom_remember(a,77));
 launch.live_notice=0;fm1_in.buttons=0;uxl_mom_poll();assert(trk[0].p[34]==77);
 launch.live_pending=1;assert(!uxl_mom_remember(a,77));launch.live_pending=0;assert(uxl_mom_remember(a,77));trk[0].p[34]=99;uxl_mom_poll();assert(trk[0].p[34]==77);
 launch.live_full=0;launch.live_pending=1;assert(uxl_mom_remember(a,77));trk[0].p[34]=88;uxl_mom_poll();assert(trk[0].p[34]==77);
 param_desc_t d={0,-64,63};accel_calls=0;assert(uxl_shared_turn_value(&d,0,2,3)==6&&accel_calls==1);d.fmt=F_ENUM;assert(uxl_shared_turn_value(&d,0,2,3)==3&&accel_calls==2);
#else
 assert(uxl_area_ng(UXL_SPACE)==uxl_legacy_area_ng(UXL_SPACE));uxl_toggle();uxl_area_tap(UXL_SPACE);uxl_select(-1);uxl_toggle();uxl_mom_poll();assert(ui.page==FX&&!writes);
#endif
 printf("PASS shared=%d stasis2=%d evolve=%d elastic=%d\n",CARAVEL_UX_SHARED_PAGES,CARAVEL_STASIS2,CARAVEL_UX_EVOLVE,CARAVEL_ELASTIC_P1);return 0;
}
