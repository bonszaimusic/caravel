/* SPDX-License-Identifier: GPL-3.0-only */
/* Isolated control-flow regression; fixture descriptors, not firmware ABI or codec. */
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <assert.h>
#define NTRK 4u
#define UXL_N 7u
#define UXL_MOVE 3u
#define UXL_MIX 5u
#define HP_RM_ROW 0u
#define HP_TRACK 1u
#define HP_GLOBAL 2u
#define P_E0 49u
#define G_CDEPTH 40u
#define G_RTYPE 45u
typedef struct { uint8_t eng_req; } track_t;
static track_t trk[NTRK]={{0},{1},{2},{3}};
#define UXL_KSPECIAL(x) ((x)==3u)
typedef struct {uint32_t kind,id,track,engine,aux;} hp_ref_t;
typedef struct {uint32_t kind,id,trk;} uxl_tg_t;
typedef struct {uint32_t count,active;hp_ref_t cell[32][4];} hp_track_t;
typedef struct {hp_track_t track[NTRK];} hp_t;
typedef int param_desc_t;
static hp_t hp;
static struct {uint8_t sel;} song;
#define TSEL (&trk[song.sel])
static uint32_t selected_before, observe_selection;
static struct {uint32_t uset,ev_a,ev_g;} uxl;
static struct {uint32_t scope;} hp_rm;
static uint32_t view_filter, variant, view_calls;
static void check_selection(void){if(observe_selection)assert(song.sel==selected_before);}
static uint32_t uxl_legacy_area_ng_for(const track_t *t,uint32_t a){
 check_selection();return a==4u?1u+((uint32_t)(t-trk)+variant)%3u:2u;
}
static uint32_t uxl_legacy_group_for(const track_t *t,uint32_t a,uint32_t g,uxl_tg_t out[4]){
 check_selection();(void)t;
 for(uint32_t k=0;k<4;k++)out[k]=(uxl_tg_t){k==3?3u:k==2?0u:k==1?2u:1u, 1+a*12+g*4+k,255};
 return 4;
}
static uint32_t uxl_legacy_area_ng(uint32_t a){return uxl_legacy_area_ng_for(TSEL,a);}
static uint32_t uxl_legacy_group(uint32_t a,uint32_t g,uxl_tg_t out[4]){return uxl_legacy_group_for(TSEL,a,g,out);}
static uint32_t uxl_area_ng(uint32_t a){view_calls++;return view_filter?0:uxl_legacy_area_ng(a);}
static uint32_t uxl_group(uint32_t a,uint32_t g,uxl_tg_t out[4]){view_calls++;if(view_filter){memset(out,0,4*sizeof *out);return 0;}return uxl_legacy_group(a,g,out);}
static hp_ref_t uxl_ref(const uxl_tg_t *t){
 hp_ref_t r={t->kind,t->id,t->trk==255?song.sel:t->trk,255,0};
 if(r.kind==HP_TRACK&&r.id>=P_E0){r.aux=1;r.id-=P_E0;r.engine=trk[r.track].eng_req;}
 return r;
}
static int uxl_ref_same(hp_ref_t a,hp_ref_t b){return a.kind==b.kind&&a.id==b.id&&a.aux==b.aux&&a.engine==b.engine&&(a.kind==2||(a.track==255?song.sel:a.track)==(b.track==255?song.sel:b.track));}
static const param_desc_t *hp_desc(hp_ref_t r){static const int d=1;return r.kind&&r.id<100?&d:0;}
static int hp_rm_safe(hp_ref_t r,const param_desc_t *d){return *d&&r.id%7u!=0;}
static int hp_rm_fm6_patch(hp_ref_t r){return r.id%11u==0;}
static int uxl_set_find(uint32_t t,hp_ref_t r,uint32_t *row,uint32_t *col){for(uint32_t i=0;i<hp.track[t].count;i++)for(uint32_t k=0;k<4;k++)if(hp.track[t].cell[i][k].kind&&uxl_ref_same(hp.track[t].cell[i][k],r)){if(row)*row=i;if(col)*col=k;return 1;}return 0;}
#define uxl_default_target_ng baseline_default_target_ng
#define uxl_hp_sync baseline_sync
#define uxl_morph_has baseline_has
#include "baseline-excerpt.c"
#undef uxl_default_target_ng
#undef uxl_hp_sync
#undef uxl_morph_has
#include "candidate-excerpt.c"
int main(void){
 uint32_t syncs=0,marks=0,custom=0;
 for(variant=0;variant<3;variant++)for(uint32_t sel=0;sel<NTRK;sel++)for(uint32_t mask=0;mask<16;mask++)for(uint32_t a=0;a<UXL_N;a++)for(uint32_t g=0;g<3;g++){
  hp_t initial={0};for(uint32_t t=0;t<NTRK;t++){initial.track[t].count=2;initial.track[t].active=1;initial.track[t].cell[1][0]=(hp_ref_t){1,4,t,255,0};}
  uxl.uset=mask;uxl.ev_a=a;uxl.ev_g=g;song.sel=sel;hp=initial;view_filter=0;baseline_sync();assert(song.sel==sel);hp_t expected=hp;
  for(uint32_t mode=0;mode<2;mode++){
   view_filter=mode;hp=initial;view_calls=0;selected_before=sel;observe_selection=CARAVEL_UX_SHARED_PAGES;uxl_hp_sync();observe_selection=0;assert(!view_calls);assert(song.sel==sel);assert(!memcmp(&hp,&expected,sizeof hp));syncs++;
   for(uint32_t t=0;t<NTRK;t++)if(mask&(1u<<t)){assert(!memcmp(&hp.track[t],&initial.track[t],sizeof(hp_track_t)));custom++;}
   for(hp_rm.scope=0;hp_rm.scope<3;hp_rm.scope++)for(uint32_t id=1;id<=89;id++)for(uint32_t kind=1;kind<=2;kind++){
    hp_ref_t r={kind,id,sel,255,0};if(kind==HP_TRACK&&id>=P_E0){r.aux=1;r.id-=P_E0;r.engine=trk[sel].eng_req;}view_filter=0;int want=baseline_has(r);view_filter=mode;view_calls=0;assert(uxl_morph_has(r)==want);assert(!view_calls);marks++;
   }
  }
 }
 printf("PASS: %u sync comparisons, %u custom-track invariance checks, %u target-mark comparisons; no candidate view-adapter calls\n",syncs,custom,marks);
 return 0;
}
