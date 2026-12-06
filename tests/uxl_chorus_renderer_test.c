/* Host-only renderer probe. Synthetic fonts/palette; not firmware or emulator. */
#include <assert.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
static const uint8_t UXL_SIN[91] = {0,4,9,13,18,22,27,31,36,40,44,49,53,58,62,66,71,75,79,83,88,92,96,100,104,108,112,116,120,124,128,132,136,139,143,147,150,154,158,161,165,168,171,175,178,181,184,187,190,193,196,199,202,204,207,210,212,215,217,219,222,224,226,228,230,232,234,236,237,239,241,242,243,245,246,247,248,249,250,251,252,253,254,254,255,255,255,255,255,255,255};
static int32_t uxl_sin(int32_t a) {
 a%=360;if(a<0)a+=360;
 if(a<=90)return UXL_SIN[a];
 if(a<=180)return UXL_SIN[180-a];
 if(a<=270)return -UXL_SIN[a-180];
 return -UXL_SIN[360-a];
}
enum {T_BG,T_SURF,T_TEXT,T_THEME,T_ACCENT,T_MID,T_DIM,T_LINE,T_INK};
static const int AF_S=12;
static FILE *out;
static unsigned draw_ops;
/* Layout record of one frame. AF_S ink of capitals and digits: rows y+3 .. y+11 of the text line. */
static struct { int x,y; char s[24]; } texts[32];
static struct { int x,y,w,h; } frames_[32];
static struct { int x,y,X; } hlines[64];
static unsigned ntexts,nframes,nhlines;
/* Record semantic draw calls only during the scope regression. */
static int scope_probe,arc_probe,shm_probe,shm_direct,shm_a,shm_b,shm_hall;
static uint16_t arc_pixels[16][31];
static unsigned scope_seen[9];
static int scope_wrong;
static void role(unsigned id,uint16_t got,uint16_t expected){
 if(!scope_probe)return;
 scope_seen[id]++;
 if(got!=expected){fprintf(stderr,"SCOPE FAIL role=%u got=%u expected=%u\n",id,got,expected);scope_wrong=1;}
}
#ifdef CHORUS_POLISH_RED
enum { UXL_TEST_BODY_END=196 };
#else
enum { UXL_TEST_BODY_END=198 };
#endif
static void point(int x,int y){assert(x>=0&&x<240&&y>=28&&y<=UXL_TEST_BODY_END);}
static void cv_rect(int x,int y,int w,int h,uint16_t c){assert(w>0&&h>0);point(x,y);point(x+w-1,y+h-1);draw_ops++;if(shm_probe&&c==T_ACCENT&&w==1&&h==1&&x>=57&&x<=65){shm_a+=y==55;shm_b+=y==68;}if(arc_probe){
 for(int yy=y;yy<y+h;yy++)for(int xx=x;xx<x+w;xx++){
  assert(xx>=85&&xx<=115&&yy>=89&&yy<=104);arc_pixels[yy-89][xx-85]=c;
 }
 }if(scope_probe){
 if(x==0&&y==159&&w==1&&h==3)role(0,c,T_ACCENT);
 if(x==0&&y==160&&w==1&&h==1)role(1,c,T_DIM);
 if(x==35&&y==156&&w==9&&h==1)role(2,c,T_THEME);
 if((x==4&&y==86&&w==24&&h==22)||(x==122&&y==86&&w==24&&h==22))role(3,c,T_THEME);
 if(c==T_THEME && h==1 && x>=86 && x<=116 && y>=89 && y<=104)role(6,c,T_THEME);
 }if(out)fprintf(out,"R\t%d\t%d\t%d\t%d\t%u\n",x,y,w,h,c);}
static void cv_line(int x,int y,int X,int Y,uint16_t c){point(x,y);point(X,Y);draw_ops++;if(shm_probe){
 if(X==230&&y==Y&&(y==60||y==62||y==54||y==56||y==67||y==69))shm_direct++;
 if(x==228&&X==230&&(y==75||y==77)&&y==Y&&c==T_MID)shm_hall++;
 }if(scope_probe){
 if((x==43&&X==56&&(y==158||y==162)&&y==Y)||(x==208&&X==239&&(y==158||y==162)&&y==Y))role(4,c,T_THEME);
 if(x>=63&&x<198&&X==x+1&&y>=130&&y<=193&&Y>=130&&Y<=193)role(5,c,T_THEME);
 }if(y==Y&&nhlines<64&&x==63){hlines[nhlines].x=x;hlines[nhlines].y=y;hlines[nhlines].X=X;nhlines++;}if(out)fprintf(out,"L\t%d\t%d\t%d\t%d\t%u\n",x,y,X,Y,c);}
static void cv_line_t(int x,int y,int X,int Y,uint16_t c,int thick){for(int j=0;j<thick;j++)cv_line(x,y+j,X,Y+j,c);}
static void cv_frame(int x,int y,int w,int h,uint16_t c){if(nframes<32){frames_[nframes].x=x;frames_[nframes].y=y;frames_[nframes].w=w;frames_[nframes].h=h;nframes++;}cv_rect(x,y,w,1,c);cv_rect(x,y+h-1,w,1,c);cv_rect(x,y,1,h,c);cv_rect(x+w-1,y,1,h,c);}
static int text_w(const int *f,const char *s){(void)f;return (int)strlen(s)*7;}
static void cv_text_on(int x,int y,const int *f,const char *s,uint16_t c,uint16_t bg){if(scope_probe){
 if((y==28&&!strcmp(s,"DRY"))||(x==4&&y==143&&!strcmp(s,"CHO")))role(7,c,T_ACCENT);
 if(!strcmp(s,"GLOBAL")||!strcmp(s,"SUM")||!strcmp(s,"RATE")||!strcmp(s,"DEPTH")||!strcmp(s,"40.0 Hz")||!strcmp(s,"100%"))role(8,c,T_THEME);
 if(!strcmp(s,"K1")||!strcmp(s,"K2"))role(3,bg,T_THEME);
 }if(ntexts<32){texts[ntexts].x=x;texts[ntexts].y=y;snprintf(texts[ntexts].s,sizeof texts[0].s,"%s",s);ntexts++;}point(x,y+3);point(x+text_w(f,s)-1,y+11);draw_ops++;if(out)fprintf(out,"T\t%d\t%d\t%u\t%s\n",x,y,c,s);}
static void cv_text(int x,int y,const int *f,const char *s,uint16_t c){cv_text_on(x,y,f,s,c,T_BG);}
static __attribute__((unused)) void uxl_text_r(int x,int y,const int *f,const char *s,uint16_t c){cv_text(x-text_w(f,s),y,f,s,c);}
static __attribute__((unused)) void str_cpy(char *d,const char*s,size_t n){assert(n>0);snprintf(d,n,"%s",s);}
static __attribute__((unused)) void fmt_int(char *s,int32_t n){sprintf(s,"%d",n);}
static __attribute__((unused)) size_t str_len(const char*s){return strlen(s);}
static int str_eq(const char *a,const char *b){return strcmp(a,b)==0;}
#include "ui_shared_chorus.h"
#if !defined(CHORUS_RED_BASELINE) && !defined(CHORUS_POLISH_RED) && !defined(CHORUS_V2_RED)
/* The common primitive receives caller-owned semantic state, never an FX
 * snapshot. Verify draw counts across every supported K/value/focus/mark. */
static void shared_control_check(void)
{
 for(unsigned k=0;k<4;k++)for(unsigned value=0;value<128;value++)
 for(unsigned hot=0;hot<5;hot++)for(unsigned marked=0;marked<16;marked++)
 for(unsigned interact=0;interact<2;interact++){
  uxl_chorus_view_t v={.hot=hot==4?255:hot,.marked=marked,.interact=interact};
  unsigned start=draw_ops;
  uxl_chorus_badge(4,86,114,k,value,"RATE","47%",&v);
  unsigned n=draw_ops-start;start=draw_ops;
  uxl_control_badge(4,86,114,k,value,"RATE","47%",v.hot,v.marked,v.interact);
  assert(draw_ops-start==n);
 }
 /* class-aware tile: nothing for EMPTY / invalid; no arc beyond UNIPOLAR */
 unsigned start=draw_ops;
 uxl_control_slot(4,86,114,0,UXL_CUE_EMPTY,64,0,255,"X","1",0,15,1);
 uxl_control_slot(4,86,114,4,UXL_CUE_BIPOLAR,64,64,255,"X","1",0,0,0);
 uxl_control_slot(4,86,114,0,99,64,64,255,"X","1",0,0,0);
 assert(draw_ops==start);
 for(unsigned value=0;value<128;value++){
  start=draw_ops;uxl_control_slot(4,86,114,0,UXL_CUE_DISCRETE,value,0,255,"ATK","1/8",255,0,0);
  assert(draw_ops-start==4);           /* keycap, K, label, value: no gauge */
  start=draw_ops;uxl_control_slot(4,86,114,0,UXL_CUE_BLOCKED,value,0,255,"X","OFF",255,0,0);
  assert(draw_ops-start==4);
  start=draw_ops;uxl_control_slot(4,86,114,0,UXL_CUE_BIPOLAR,value,64,255,"PIT","+1",0,1,0);
  unsigned bip=draw_ops-start;assert(bip>4);
  start=draw_ops;uxl_control_slot(4,86,114,0,UXL_CUE_BIPOLAR,value,64,value^64u,"PIT","+1",0,1,0);
  assert(draw_ops-start>bip);
 }
 start=draw_ops;
 uxl_control_badge(4,86,114,4,127,"RATE","47%",255,0,0);
 assert(draw_ops==start);
 puts("PASS common unipolar control adapter: 81920 cases, invalid K ignored");
}
#endif
static int scope_check(void)
{
 uxl_chorus_view_t v={.rate=127,.depth=127,.send=127,.track=0,.hot=255,.marked=3};
 scope_probe=1;
 uxl_chorus_paint(&v,"40.0 Hz","100%");
 v.send=0;uxl_chorus_paint(&v,"40.0 Hz","100%");
 v.send=127;v.gate=1;uxl_chorus_paint(&v,"40.0 Hz","100%");
 scope_probe=0;
 for(unsigned i=0;i<9;i++)if(!scope_seen[i]){fprintf(stderr,"SCOPE FAIL missing role %u\n",i);return 1;}
 if(scope_wrong)return 1;
 puts("PASS scope roles: active/muted/zero send, global nodes, rails, curves, tiles, arcs and labels");
 return 0;
}
static int text_y(const char *s,int miny){for(unsigned i=0;i<ntexts;i++)if(!strcmp(texts[i].s,s)&&texts[i].y>=miny)return texts[i].y;fprintf(stderr,"text missing: %s\n",s);abort();}
#define NEED(c,what) do{ if(!(c)){fprintf(stderr,"LAYOUT FAIL hot=%u: %s\n",(unsigned)v.hot,what);return 1;} }while(0)
static int layout_check(uxl_chorus_view_t v)
{
 ntexts=nframes=nhlines=0;uxl_chorus_paint(&v,"40.0 Hz","100%");
 int rl=text_y("RATE",0), rv=text_y("40.0 Hz",0), dl=text_y("DEPTH",0), dv=text_y("100%",0), title=text_y("GLOBAL",100), sum=text_y("SUM",100);   /* the detail's, not the box in the top strip */
 /* label and value of a tile: at least two clear rows between their ink */
 NEED(rv+3-(rl+11)-1>=2,"RATE label and value");
 NEED(dv+3-(dl+11)-1>=2,"DEPTH label and value");
 /* Both tiles share one row above the unchanged-size graph. */
 NEED(rl+3>=86&&rv+11<=106,"K1 tile zone");
 NEED(dl+3>=86&&dv+11<=106,"K2 tile zone");
 if(v.hot<2u){
  unsigned found=0;
  for(unsigned i=0;i<nframes;i++){int top=frames_[i].y,bot=frames_[i].y+frames_[i].h-1;
   if(frames_[i].h>=28||frames_[i].h<22)continue;
   int l=v.hot?dl:rl,val=v.hot?dv:rv;found++;
   NEED(l+3>=top+2,"focus frame top crowds the label");
   NEED(val+11<=bot-2,"focus frame bottom crowds the value");
   NEED(top>=85&&bot<=108,"focus frame leaves its zone");
  }
  NEED(found==1u,"one focus frame");
 }
 /* RATE bracket stays clear of GLOBAL. */
 for(unsigned i=0;i<nhlines;i++)if(hlines[i].y>=114&&hlines[i].y<=126)NEED(hlines[i].y>=title+11+3,"RATE bracket against the CHORUS title");
 /* SUM of the detail stays clear of the return rail. */
 NEED(158-(sum+11)-1>=2,"SUM against the return rail");
 return 0;
}
static void draw_case(const char *name,uxl_chorus_view_t v,const char*rate,const char*depth){
 char p[128];snprintf(p,sizeof p,"%s.tsv",name);out=fopen(p,"w");assert(out);uxl_chorus_paint(&v,rate,depth);fclose(out);out=0;
}
static int has_text(const char *s){for(unsigned i=0;i<ntexts;i++)if(!strcmp(texts[i].s,s))return 1;return 0;}
static int map_check(void){
 uxl_chorus_view_t v={.rate=40,.depth=60,.send=64,.track=0,.hot=255};
 ntexts=0;uxl_chorus_paint(&v,"0.41 Hz","47%");
 if(!has_text("DRY")||!has_text("DLY")||!has_text("REV")||has_text("OTHER CHO 0")||!has_text("GLOBAL")||has_text("ALL"))return 1;
#ifndef CHORUS_RED_BASELINE
 v.stasis=1;v.rev_type=3;v.strength=v.feed=v.hall=64;
 ntexts=0;uxl_chorus_paint(&v,"0.41 Hz","47%");
 if(!has_text("STS")||!has_text("REC")||!has_text("GRN")||!has_text("FEED")||!has_text("HALL")||has_text("DLY"))return 1;
 v.stasis=2;ntexts=0;uxl_chorus_paint(&v,"0.41 Hz","47%");
 if(!has_text("STS")||has_text("FEED"))return 1;
#endif
 puts("PASS minimap lane identity and mode availability");return 0;
}
static int v2_map_check(void){
 uxl_chorus_view_t v={.rate=40,.depth=60,.send=64,.dry=127,.rev=64,.aux=127,.hot=255};
#ifndef CHORUS_V2_RED
 v.arch_v2=1;
#endif
 for(unsigned mode=2;mode<=4;mode++)for(unsigned bus=0;bus<2;bus++)for(unsigned feed=0;feed<2;feed++)for(unsigned hall=0;hall<2;hall++)for(unsigned gate=0;gate<2;gate++){
  v.rev_type=mode;v.stasis=mode==3;v.feed=feed?64:0;v.hall=hall?64:0;v.strength=64;v.dly_mix=64;v.gate=gate;
#ifndef CHORUS_V2_RED
  v.shm_bus=bus;
#endif
  ntexts=nframes=0;shm_direct=shm_a=shm_b=shm_hall=0;shm_probe=1;
  uxl_chorus_minimap(&v);shm_probe=0;
  if(!has_text("HALL")||shm_hall!=(hall?0:2)){puts("FAIL V2 common Hall return");return 1;}
  if(mode==4){
   if(!has_text("SHM")||!has_text("A")||!has_text("B")||!has_text("FEED")||has_text("DLY")||has_text("STS")||shm_direct){puts("FAIL SHIMMER route");return 1;}
   int top[2]={-1,-1},bottom[2]={-1,-1},n=0;
   for(unsigned i=0;i<nframes;i++)if(frames_[i].x==125&&frames_[i].w==25&&n<2){top[n]=frames_[i].y;bottom[n]=top[n]+frames_[i].h-1;n++;}
   if(n!=2||top[1]-bottom[0]-1<2){puts("FAIL A/B frame clearance");return 1;}
   for(unsigned i=0;i<ntexts;i++)if(!strcmp(texts[i].s,"A")||!strcmp(texts[i].s,"B")){
    int bank=texts[i].s[0]=='B';
    assert(texts[i].y+3>top[bank]&&texts[i].y+11<bottom[bank]);
   }
   if((!gate&&feed)?(bus?(!shm_b||shm_a):(!shm_a||shm_b)):(shm_a||shm_b)){puts("FAIL selected bank routing");return 1;}
  }else if(!has_text(mode==2?"DLY":"STS")||has_text("SHM")){puts("FAIL V2 creative mode");return 1;}
 }
 puts("PASS 48 V2 mode/bus/feed/return/gate map cases");return 0;
}
static int arc_check(void){
 unsigned prev=0;
 for(unsigned v=0;v<128;v++){
  memset(arc_pixels,0,sizeof arc_pixels);arc_probe=1;
  uxl_chorus_value_arc(100,104,v);arc_probe=0;
  unsigned n=0;
  for(int y=0;y<16;y++)for(int x=0;x<31;x++){
   int dx=x-15,dy=y-15,d=dx*dx+dy*dy;uint16_t c=arc_pixels[y][x];
   if(c==T_THEME){assert(d<=225&&d>121);n++;}
   if(c==T_MID)assert(d<=225&&d>169);
   if(d<=225&&d>169)assert(c==T_THEME||c==T_MID);
  }
  assert(n>=prev);prev=n;
  if(v==0||v==127){unsigned radial=0;for(int y=0;y<16;y++)radial+=arc_pixels[y][15]==(v?T_THEME:T_MID);
   if(radial!=(v?4u:2u)){printf("FAIL arc radial thickness %u\n",radial);return 1;}
  }
 }
 puts("PASS 128 arc values, monotone fill, intact scale, radial thickness 4/2px");return 0;
}
static int polish_check(void){
 uxl_chorus_view_t v={.rate=40,.depth=60,.send=64,.track=0,.hot=255};
 v.stasis=1;v.rev_type=3;v.strength=v.feed=v.hall=64;
 ntexts=nframes=0;uxl_chorus_paint(&v,"0.41 Hz","47%");
 if(text_y("RATE",0)!=text_y("DEPTH",0)){puts("FAIL knobs not on same row");return 1;}
 int cho=-1,rec=-1,feed=-1,rev=-1;
 for(unsigned i=0;i<ntexts;i++){
   if(!strcmp(texts[i].s,"CHO")&&texts[i].x>75)cho=texts[i].y;
   if(!strcmp(texts[i].s,"REC"))rec=texts[i].y;
   if(!strcmp(texts[i].s,"FEED"))feed=texts[i].y;
   if(!strcmp(texts[i].s,"REV"))rev=texts[i].y;
 }
 if(cho<0||rec-cho<14||feed-rec<8||rev-feed<7){puts("FAIL minimap lane/FEED clearance");return 1;}
#ifndef CHORUS_POLISH_RED
 const char *banks[][4]={{"1 RANDOM","2 FREEZE","3 RETURN","4 SNAP"},{"1 PLAY","2 DIR","3 NEXT","4 WAIT"},{"1 ARM","2 SPR BG","3 HOLD","4 RESET"},{"1 ARM","2 SPR ON","3 HOLD","4 RESET"},{"1 A 0%","2 50%","3 B 100%","4 MOTION"}};
 for(unsigned b=0;b<sizeof banks/sizeof banks[0];b++){
  int32_t x[4];assert(uxl_chorus_action_positions(banks[b],x));assert(x[0]==4);
  for(unsigned i=1;i<4;i++)assert(x[i]>=x[i-1]+text_w(&AF_S,banks[b][i-1])+4);
  assert(x[3]+text_w(&AF_S,banks[b][3])<=236);
 }
 assert(!uxl_chorus_notice("SAVED"));
 assert(!uxl_chorus_notice("SAVED: SOUND+HOME+PAIR"));
 assert(uxl_chorus_notice("SAVED / STOP TO COMMIT"));
 assert(uxl_chorus_notice("TOO LARGE: NOT SAVED"));
 assert(!uxl_chorus_capture_visible(0,0,0,0,0));
 for(int i=0;i<5;i++)assert(uxl_chorus_capture_visible(i==0,i==1,i==2,i==3,i==4));
 assert(UXL_CHO_BODY_END<UXL_CHO_ACTION_Y);
 assert(UXL_CHO_ACTION_Y+11<UXL_CHO_CAPTURE_Y);
 assert(UXL_CHO_CAPTURE_Y+10<UXL_CHO_MESSAGE_Y+3);
 assert(UXL_CHO_MESSAGE_Y+11<240);
#endif
 puts("PASS minimap lane spacing, aligned knobs, action widths and contextual notice/CAPTURE policy");return 0;
}
int main(int argc,char **argv){
 if(argc>1&&!strcmp(argv[1],"--v2"))return v2_map_check();
 if(v2_map_check())return 1;
 if(argc>1&&!strcmp(argv[1],"--polish"))return polish_check();
 if(polish_check())return 1;
 if(argc>1&&!strcmp(argv[1],"--arc"))return arc_check();
 if(argc>1&&!strcmp(argv[1],"--map"))return map_check();
 if(arc_check())return 1;
 if(map_check()){puts("FAIL minimap lane identity and mode availability");return 1;}
 if(scope_check())return 1;
#if !defined(CHORUS_RED_BASELINE) && !defined(CHORUS_POLISH_RED) && !defined(CHORUS_V2_RED)
 shared_control_check();
#endif
 double maxerr=0, maxperiod=0;unsigned long count=0;int prev=0;
 for(unsigned rate=0;rate<128;rate++){
  double period=135.0/(1+rate/127.0*5.0);
  int q=uxl_chorus_period_q8(rate);assert(q>0);if(rate)assert(q<prev);prev=q;
  double e=fabs(q/256.0-period);if(e>maxperiod)maxperiod=e;
  for(unsigned dep=0;dep<128;dep++)for(int x=0;x<=135;x++)for(unsigned j=0;j<2;j++){
   int y=uxl_chorus_wave_y(rate,dep,x,j);assert(y>=107&&y<=167);if(!dep)assert(y==137);
   double ref=137+sin(x*6.283185307179586/period+j*.8)*dep*30.0/127;
   double err=fabs(y-ref);if(err>maxerr)maxerr=err;assert(err<1.1);count++;
  }
 }
 assert(maxperiod<1.0/256);
 /* Exercise full drawing bounds over endpoints, all gain tiers, gates, focus, marks. */
 static const uint8_t vals[]={0,1,43,64,86,126,127};unsigned cases=0;
 for(unsigned r=0;r<7;r++)for(unsigned d=0;d<7;d++)for(unsigned send=0;send<7;send++)for(unsigned gate=0;gate<2;gate++)for(unsigned hot=0;hot<3;hot++)for(unsigned mode=0;mode<2;mode++){
  uxl_chorus_view_t v={.rate=vals[r],.depth=vals[d],.send=vals[send],.track=3,.gate=gate,.others=3,.hot=hot==2?255:hot,.marked=3,.interact=mode};
  uxl_chorus_paint(&v,"40.0 Hz","100%");cases++;
#ifndef CHORUS_RED_BASELINE
  v.stasis=1;v.rev_type=3;v.dry=vals[send];v.aux=vals[r];v.rev=vals[d];v.strength=vals[d];v.feed=vals[r];v.hall=vals[send];v.record_gate=gate;v.grain_gate=mode;
  uxl_chorus_paint(&v,"40.0 Hz","100%");cases++;
#endif
 }
 for(unsigned hot=0;hot<3;hot++)for(unsigned r=0;r<7;r++){
  uxl_chorus_view_t v={.rate=vals[r],.depth=127,.send=64,.track=0,.others=2,.hot=hot==2?255:hot};
  if(layout_check(v))return 1;
 }
 if(argc>1 && !strcmp(argv[1],"--dump")){
 uxl_chorus_view_t v={.rate=40,.depth=60,.send=64,.track=0,.others=2,.hot=255};
#ifndef CHORUS_RED_BASELINE
 v.stasis=1;v.rev_type=3;v.dry=127;v.aux=64;v.rev=42;v.feed=64;v.hall=64;v.strength=64;
#endif
 draw_case("play",v,"0.41 Hz","47%");draw_case("build",v,"0.41 Hz","47%");
 v.rate=0;v.depth=0;v.send=0;v.others=0;v.hot=0;draw_case("minimum",v,"0.05 Hz","0%");
 v.rate=127;v.depth=127;v.send=127;v.others=3;v.hot=1;draw_case("maximum",v,"40.0 Hz","100%");
 v.rate=40;v.depth=60;v.gate=1;v.hot=255;draw_case("muted",v,"0.41 Hz","47%");
 }
 /* RATE: one to six cycles; DEPTH: zero is one flat line, full is +-30; focus differs */
 assert(uxl_chorus_period_q8(0)==135*256&&uxl_chorus_period_q8(127)==135*256/6);
 for(int x=0;x<=135;x++){assert(uxl_chorus_wave_y(64,0,x,0)==137&&uxl_chorus_wave_y(64,0,x,1)==137);}
 {int lo=999,hi=0;for(int x=0;x<=135;x++){int y=uxl_chorus_wave_y(127,127,x,0);if(y<lo)lo=y;if(y>hi)hi=y;}assert(lo==107&&hi==167);}
 {unsigned n[3];for(unsigned hot=0;hot<3;hot++){uxl_chorus_view_t v={.rate=64,.depth=64,.send=64,.hot=hot==2?255:hot};unsigned start=draw_ops;uxl_chorus_paint(&v,"1 Hz","50%");n[hot]=draw_ops-start;}
  assert(n[0]>n[2]+20&&n[1]>n[2]+20);}
 puts("PASS CHORUS rate span, zero-depth flat, full excursion, HOT focus geometry");
 printf("PASS geometry %lu points, max period error %.6f px, max trace error %.4f px; %u draw cases, %u draw operations\n",count,maxperiod,maxerr,cases,draw_ops);
 return 0;
}
