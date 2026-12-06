/* SPDX-License-Identifier: GPL-3.0-only
 * WET / DRY (core.h P_FXM, P_WET, P_WMIX; wetdry.h; docs/WET_DRY_2026-12-06.md) on the real mix (fx.c mix_part):
 *  - PARALLEL (the default, FXM 0) is the historic mix bit for bit: hashes taken from the tree before the change (WD_BASE, below)
 *  - BALANCE at WET 0 with the historic defaults (DRY 127, no sends) is the same samples from the first block, whatever the inert DRY / DLY / REV / STASIS hold
 *  - the equal-power curves, the endpoints, never silent, the creative send to the ring under STASIS, the glide, the CC / modulation remap
 * Run on the tree before the change with -DWD_BASELINE it prints the PARALLEL hashes instead (no BALANCE code). */
#define main hostsim_main
#include "hostsim.c"
#undef main
#include <assert.h>
#include <math.h>
#include <unistd.h>
typedef struct {
 unsigned rtype, spread, level, pan, dry, chor, dly, rev, ss, fxm, wet, wmix;
} cfg_t;
typedef struct { uint64_t all, steady, dry, c, d, r, s; } res_t;
#define HASH(h,v) ((h)=((h)^(uint32_t)(v))*1099511628211ull)
static res_t run(cfg_t g)
{
 host_tracks_init();track_t*t=&trk[0];host_preset(t,0,0);
 song.g[G_RTYPE]=g.rtype;
 t->p[P_ATK]=0;t->p[P_SUS]=127;t->p[P_VOICE]=V_POLY;t->p[P_SPRD]=g.spread;t->p[P_LEVEL]=g.level;t->p[P_PAN]=g.pan;
 t->p[P_CHOR]=g.chor;t->p[P_DLY]=g.dly;t->p[P_REV]=g.rev;t->p[P_DRY]=g.dry;t->p[P_SSEND]=g.ss;
#ifdef P_FXM
 t->p[P_FXM]=g.fxm;t->p[P_WET]=g.wet;t->p[P_WMIX]=g.wmix;
#endif
 input_on(t,48,100);input_on(t,55,100);
 res_t s={1469598103934665603ull,1469598103934665603ull,0,0,0,0,0};
 for(unsigned b=0;b<400;b++){
  events_block(CTL);perf_begin(CTL);
  for(unsigned i=0;i<CTL;i++)mix_l[i]=mix_r[i]=send_c[i]=send_d[i]=send_r[i]=send_s[i]=0;
  mix_part(&trk[0],CTL SM_ARG(&mx[0]));
#if FELUCCA_CPU2
  track_lfo_end(&trk[0]);
#endif
  for(unsigned i=0;i<CTL;i++){
   int32_t v[6]={mix_l[i],mix_r[i],send_c[i],send_d[i],send_r[i],send_s[i]};
   for(unsigned k=0;k<6;k++){HASH(s.all,v[k]);if(b>=100)HASH(s.steady,v[k]);}
   if(b>=100){
    s.dry+=(uint64_t)abs(v[0])+(uint64_t)abs(v[1]);s.c+=(uint64_t)abs(v[2]);s.d+=(uint64_t)abs(v[3]);
    s.r+=(uint64_t)abs(v[4]);s.s+=(uint64_t)abs(v[5]);
   }
  }
 }
 return s;
}
static res_t child(cfg_t g)
{
 int fd[2];assert(!pipe(fd));pid_t p=fork();assert(p>=0);
 if(!p){res_t s=run(g);assert(write(fd[1],&s,sizeof s)==(ssize_t)sizeof s);_exit(0);}
 res_t s;assert(read(fd[0],&s,sizeof s)==(ssize_t)sizeof s);
 int st=0;assert(waitpid(p,&st,0)==p&&WIFEXITED(st)&&!WEXITSTATUS(st));
 close(fd[0]);close(fd[1]);return s;
}
/* PARALLEL configurations: the DRY / sends of the historic mix, both mix paths (spread 0 / 100), HALL and STASIS */
#define NLEG 14
static const cfg_t LEG[NLEG]={
 {2,0,100,0,127,0,0,0,0},{2,0,100,0,127,0,76,0,0},{2,0,100,0,127,30,76,50,0},{2,0,100,10,64,30,76,50,0},
 {2,0,100,-20,0,0,0,0,0},{2,0,127,0,127,127,127,127,0},{3,0,100,0,127,0,0,0,0},{3,0,100,0,127,0,76,40,60},
 {3,0,100,0,0,0,0,0,127},{2,100,100,0,127,0,0,0,0},{2,100,100,15,64,30,76,50,0},{3,100,100,0,100,20,40,40,90},
 {2,0,50,-30,100,127,0,127,0},{2,100,127,0,127,127,127,127,0},
};
#ifdef WD_BASELINE
int main(void){for(unsigned i=0;i<NLEG;i++){res_t s=child(LEG[i]);printf("0x%016llxull, /* %u */\n",(unsigned long long)s.all,i);}return 0;}
#else
#include "fx_wetdry_base.h"            /* WD_BASE[NLEG]: the all-blocks hashes of the tree before the change */
static void legacy_bit_exact(void)
{
 for(unsigned i=0;i<NLEG;i++){res_t s=child(LEG[i]);assert(s.all==WD_BASE[i]);}
 assert(WD_BASE[0]!=WD_BASE[9]);                                  /* (the SPREAD path really is another one) */
 puts("PARALLEL: 14 historic mixes (DRY, CHO, DLY, REV, STASIS; HALL and STASIS; mono and SPREAD; pan, level) identical to the tree before the change");
}
/* a bus energy against the curve: within 1 %, or within 0.2 % of the full bus (the Q15 gain of a tiny share is a few LSB) */
static int near(double a,double want,double full){return fabs(a-want)<=0.01*want||fabs(a-want)<=0.002*full;}
static void table_and_curves(void)
{
 for(int k=0;k<128;k++){
  double w=32768.0*sin(k*M_PI/254.0);
  assert(fabs((double)WD_SIN[k]-w)<=0.5+1e-9);
  assert(k==0||WD_SIN[k]>=WD_SIN[k-1]);
 }
 assert(WD_SIN[0]==0&&WD_SIN[127]==32768);
 double worst=0;
 for(int w=0;w<128;w++)for(int m=0;m<128;m++){
  wd_gain_t g=wd_target(w,m);
  double p=((double)g.dry*g.dry+(double)g.cre*g.cre+(double)g.rev*g.rev)/(32768.0*32768.0);
  assert(g.dry>=0&&g.cre>=0&&g.rev>=0&&g.dry<=32768&&g.cre<=32768&&g.rev<=32768);
  assert(g.dry+g.cre+g.rev>0);                                    /* never silent by chance */
  assert(fabs(p-1.0)<0.002);                                      /* equal power, table and rounding only */
  if(fabs(p-1)>worst)worst=fabs(p-1);
  if(w==0)assert(g.dry==32768&&g.cre==0&&g.rev==0);               /* WET 0: the direct sound, nothing else */
  if(w==127)assert(g.dry==0);
  if(w&&w<127&&m==0)assert(g.rev==0&&g.cre>0);                    /* MIX 0: no REV; MIX 127: no creative send */
  if(w&&w<127&&m==127)assert(g.cre==0&&g.rev>0);
 }
 for(int w=1;w<128;w++){wd_gain_t a=wd_target(w-1,40),b=wd_target(w,40);assert(b.dry<=a.dry&&b.cre+b.rev>=a.cre+a.rev);}
 /* the glide: from 32768 to 0 in steps of at most a quarter of what is left, ends on the target, no overshoot, both ways */
 int32_t x=32768;unsigned n=0;
 while(x!=0){int32_t y=wd_slew(x,0);assert(y<x&&x-y<=8192);x=y;assert(++n<60);}
 x=0;n=0;
 while(x!=32768){int32_t y=wd_slew(x,32768);assert(y>x&&y<=32768&&y-x<=8192);x=y;assert(++n<60);}
 assert(wd_slew(100,102)==102&&wd_slew(100,97)==97);
 /* the knob remap */
 int16_t p[P_COUNT]={0};
 assert(wd_remap(p,P_REV)==P_REV&&wd_remap(p,P_DLY)==P_DLY);
 p[P_FXM]=1;
 assert(wd_remap(p,P_REV)==P_WMIX&&wd_remap(p,P_DLY)==P_WET&&wd_remap(p,P_CHOR)==P_CHOR&&wd_remap(p,P_DRY)==P_DRY);
 assert(mod_param(&trk[0],MD_DLY)==P_DLY&&mod_param(&trk[0],MD_REV)==P_REV);
 trk[0].p[P_FXM]=1;
 assert(mod_param(&trk[0],MD_DLY)==P_WET&&mod_param(&trk[0],MD_REV)==P_WMIX&&mod_param(&trk[0],MD_CHO)==P_CHOR);
 trk[0].p[P_FXM]=0;
 /* descriptors: defaults 0 (the project bytes of an old store), FXM only 0 / 1, an old operator value is PARALLEL */
 assert(TP[P_FXM].def==0&&TP[P_FXM].min==0&&TP[P_FXM].max==1&&TP[P_WET].def==0&&TP[P_WMIX].def==0&&TP[P_WET].max==127);
 assert(param_fit(&TP[P_FXM],77)==0&&param_fit(&TP[P_FXM],-3)==0&&param_fit(&TP[P_FXM],1)==1&&param_fit(&TP[P_WET],200)==127);
 printf("curves: 128 x 128 points equal power (worst %.4f), never silent, endpoints exact, glide and remap ok\n",worst);
}
static void derive_and_convert(void)
{
 /* the WET and MIX that stand for a PARALLEL mix keep its proportions: the direction (dry, creative, REV) within 2 %, and the corners exactly */
 double worst=0;
 for(int d=0;d<=127;d+=3)for(int c=0;c<=127;c+=5)for(int r=0;r<=127;r+=7){
  int32_t w,m;wd_derive(d,c,r,&w,&m);
  assert(w>=0&&w<=127&&m>=0&&m<=127);
  double n=sqrt((double)d*d+(double)c*c+(double)r*r);
  if(n==0){assert(w==0);continue;}
  wd_gain_t g=wd_target(w,m);
  double e=sqrt(pow(g.dry/32768.0-d/n,2)+pow(g.cre/32768.0-c/n,2)+pow(g.rev/32768.0-r/n,2));
  if(e>worst)worst=e;
  assert(e<0.03);
 }
 int32_t w,m;
 wd_derive(127,0,0,&w,&m);assert(w==0);
 wd_derive(0,50,0,&w,&m);assert(w==127&&m==0);
 wd_derive(0,0,50,&w,&m);assert(w==127&&m==127);
 wd_derive(100,100,0,&w,&m);assert(w>=62&&w<=65&&m==0);          /* equal dry and creative: the middle of WET */
 wd_derive(0,0,0,&w,&m);assert(w==0);
 /* the page's first turn: the view of a PARALLEL track is what wd_convert stores; BALANCE shows its own values */
 host_tracks_init();track_t*t=&trk[0];
 t->p[P_DRY]=127;t->p[P_DLY]=76;t->p[P_REV]=40;t->p[P_FXM]=0;song.g[G_RTYPE]=2;
 int32_t vw,vm;wd_view(t,&vw,&vm);wd_derive(127,76,40,&w,&m);assert(vw==w&&vm==m&&vw>0);
 {int16_t before[P_COUNT];memcpy(before,t->p,sizeof before);wd_view(t,&vw,&vm);assert(!memcmp(before,t->p,sizeof before));}   /* showing never writes the track */
 t->p[P_DLY]=0;t->p[P_REV]=127;wd_view(t,&vw,&vm);wd_derive(127,0,127,&w,&m);assert(vw==w&&vm==m);    /* a sound load moves the shown values */
 song.g[G_RTYPE]=3;t->p[P_SSEND]=127;t->p[P_REV]=0;wd_view(t,&vw,&vm);wd_derive(127,127,0,&w,&m);assert(vw==w&&vm==m); /* STASIS: its send is the creative one */
 song.g[G_RTYPE]=2;t->p[P_DLY]=76;t->p[P_REV]=40;
 wd_convert(t);assert(t->p[P_FXM]==1);
 wd_derive(127,76,40,&w,&m);assert(t->p[P_FXM]==1&&t->p[P_WET]==w&&t->p[P_WMIX]==m);
 t->p[P_DLY]=5;wd_view(t,&vw,&vm);assert(vw==w&&vm==m);          /* BALANCE: the track's own values, the inert DLY does not move them */
 printf("derive: proportions kept within %.3f over a 43 x 26 x 19 grid, corners exact, view / convert as the SENDS page uses them\n",worst);
}
static void balance_on_the_mix(void)
{
 /* WET 0 with the historic defaults is the same samples from the first block, however the inert values lie (both paths, HALL and STASIS) */
 const unsigned rt[2]={2,3},sp[2]={0,100};
 for(unsigned a=0;a<2;a++)for(unsigned b=0;b<2;b++){
  cfg_t h={rt[a],sp[b],100,0,127,0,0,0,0,0,0,0};
  cfg_t bal=h;bal.fxm=1;bal.wmix=90;                              /* WET 0: MIX does not matter */
  res_t r0=child(h),r1=child(bal);assert(r0.all==r1.all);
  cfg_t inert=bal;inert.dry=0;inert.dly=100;inert.rev=80;inert.ss=60;   /* the inert historic values: steady state only (a glide from that mix) */
  res_t r2=child(inert);assert(r2.steady==r0.steady);
  assert(r0.c==0&&r0.d==0&&r0.r==0&&r0.s==0&&r0.dry>0);
 }
 puts("BALANCE at WET 0: the historic defaults' samples from block 0, steady state the same with any inert DRY / DLY / REV / STASIS");
 /* curves on the mix, HALL and STASIS, mono and SPREAD: bus energies follow cos / sin cos / sin sin */
 for(unsigned a=0;a<2;a++)for(unsigned b=0;b<2;b++){
  cfg_t base={rt[a],sp[b],100,0,127,0,0,0,0,1,0,0};
  cfg_t cm=base;cm.wet=127;cm.wmix=0;res_t creative=child(cm);   /* all creative */
  cfg_t rm=base;rm.wet=127;rm.wmix=127;res_t revonly=child(rm);  /* all REV */
  res_t dry0=child(base);
  uint64_t cre_full=rt[a]==3?creative.s:creative.d;
  assert(cre_full>0&&revonly.r>0&&dry0.dry>0);
  assert(creative.dry==0&&revonly.dry==0&&creative.r==0&&revonly.s==0&&revonly.d==0);
  if(rt[a]==3)assert(creative.d==0&&creative.s>0);                  /* STASIS: the ring's send, the delay bus stays empty */
  else assert(creative.s==0);
  assert(dry0.c==0&&dry0.d==0&&dry0.r==0&&dry0.s==0);
  const int pts[]={1,20,40,64,90,110,126};
  for(unsigned i=0;i<7;i++)for(unsigned j=0;j<7;j++){
   cfg_t g=base;g.wet=pts[i];g.wmix=pts[j];res_t s=child(g);
   double w=pts[i]*M_PI/254.0,m=pts[j]*M_PI/254.0;
   uint64_t cre=rt[a]==3?s.s:s.d;
   assert(near((double)s.dry,(double)dry0.dry*cos(w),(double)dry0.dry));
   assert(near((double)cre,(double)cre_full*sin(w)*cos(m),(double)cre_full));
   assert(near((double)s.r,(double)revonly.r*sin(w)*sin(m),(double)revonly.r));
   assert(s.dry+cre+s.r>0);                                        /* never silent */
   if(rt[a]==3)assert(s.d==0);else assert(s.s==0);
  }
 }
 puts("BALANCE on the mix: direct = cos w, creative = sin w cos m, REV = sin w sin m within 1 %, ring send under STASIS, none silent (HALL and STASIS, mono and SPREAD)");
}
typedef struct { double e0, eN, maxstep; } glide_t;
static glide_t glide_run(int bal)
{
 host_tracks_init();track_t*t=&trk[0];host_preset(t,0,0);
 t->p[P_ATK]=0;t->p[P_SUS]=127;t->p[P_LEVEL]=100;t->p[P_DRY]=127;t->p[P_DLY]=0;t->p[P_REV]=127;
 input_on(t,48,100);
 double prev=-1;glide_t g={0,0,0};
 for(unsigned b=0;b<160;b++){
  if(b==60&&bal){t->p[P_FXM]=1;t->p[P_WET]=64;t->p[P_WMIX]=127;}
  events_block(CTL);perf_begin(CTL);
  for(unsigned i=0;i<CTL;i++)mix_l[i]=mix_r[i]=send_c[i]=send_d[i]=send_r[i]=send_s[i]=0;
  mix_part(&trk[0],CTL SM_ARG(&mx[0]));
  double e=0;for(unsigned i=0;i<CTL;i++)e+=abs(mix_l[i]);
  if(b==59)g.e0=e;
  if(b>=60&&b<100&&prev>0&&e>0){double st=fabs(e-prev)/prev;if(st>g.maxstep)g.maxstep=st;}
  if(b==159)g.eN=e;
  prev=e;
 }
 return g;
}
static glide_t glide_child(int bal)
{
 int fd[2];assert(!pipe(fd));pid_t p=fork();assert(p>=0);
 if(!p){glide_t s=glide_run(bal);assert(write(fd[1],&s,sizeof s)==(ssize_t)sizeof s);_exit(0);}
 glide_t s;assert(read(fd[0],&s,sizeof s)==(ssize_t)sizeof s);
 int st=0;assert(waitpid(p,&st,0)==p&&WIFEXITED(st)&&!WEXITSTATUS(st));
 close(fd[0]);close(fd[1]);return s;
}
static void entering_and_glide(void)
{
 /* a track switched to BALANCE glides from the mix it had to the one WET asks for: no step, and it ends exactly on cos w (against the same track left in PARALLEL) */
 glide_t b=glide_child(1),c=glide_child(0);
 assert(b.e0==c.e0&&c.e0>0&&b.eN>0);
 double want=cos(64*M_PI/254.0);
 assert(fabs(b.eN/c.eN-want)<0.01);
 assert(b.maxstep<c.maxstep+0.30);          /* at most a quarter of the way per block, on top of the tone's own movement */
 puts("BALANCE entered from PARALLEL: gains glide from the historic mix (no step), settle on cos w");
}
int main(void)
{
 table_and_curves();
 derive_and_convert();
 legacy_bit_exact();
 balance_on_the_mix();
 entering_and_glide();
 puts("WET / DRY: all checks passed");
 return 0;
}
#endif
