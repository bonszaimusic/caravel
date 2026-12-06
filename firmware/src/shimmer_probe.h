/* SPDX-License-Identifier: GPL-3.0-only */
/* Host/WASM audition only. No target ISR budget claim. */
#ifndef CARAVEL_SHIMMER_PROBE_H
#define CARAVEL_SHIMMER_PROBE_H
#include <stdint.h>
#include <math.h>
#ifndef SHM_FIRMWARE_LIBC
#include <string.h>
#endif
#define SHM_RING 4096u
/* The costliest loops run from RAM on the target (tools/audio_ram_ir.py). */
#ifdef CARAVEL_AUDIO_HOT
#define SHM_HOT CARAVEL_AUDIO_HOT
#else
#define SHM_HOT
#endif
/* Inline: -fno-builtin would make these library calls in the sample loop. */
#define shm_abs(x) __builtin_fabsf(x)
static inline float shm_max(float a,float b){return a>b?a:b;}
#define SHM_HOP 1536u
#define SHM_FS 22050.0f
#define SHM_PI 3.14159265358979323846f
#define SHM_FEED_LIMIT 65536
#define SHM_REV_LIMIT 262143
#define SHM_TAIL (12u*22050u)
#define SHM_SEARCH 128u
#define SHM_REF 96u /* 576/6, the longest compare */
#define SHM_SILENCE (1.0f/524288.0f)
/* Four Q15 sends sum to at most 262144 in magnitude. FIR L1 < 2,
 * so this scale also covers worst-case filter overshoot. */
#define SHM_SOURCE_SCALE 524288.0f
typedef struct {float b0,b1,b2,a1,a2,s1,s2;} shm_biq;
typedef struct {float x[64]; unsigned wp;} shm_decimator;
typedef struct {
#if CARAVEL_FX_ARCH_V2
    int16_t *ring;
    unsigned valid; /* only PCM written by this owner is readable */
#else
    int16_t ring[SHM_RING];
#endif
    unsigned wp,pos,silent,shift,tone,search_count,search_max;
    float rd[2],ratio,step,prev,fb_hp,fb_prev,in_hp,in_prev;
    float tone_a,tone_target,tone_mix,tone_mix_target,tone_z[2];
    float search_old,search_center,search_best,search_score,search_seed;
    float ref[SHM_REF]; /* the old side of the running search, read once */
    unsigned ref_n;
    shm_biq lp[3];
    int ready;
    unsigned clips;
} shm_pitch;
static float shm_hann[513];
static int shm_lut_ready;
static inline float shm_bound(float x,float lo,float hi){return x<lo?lo:x>hi?hi:x;}
/* Symmetric 47-tap Kaiser lowpass, 8.5 kHz at 44.1 kHz; apply BEFORE decimation. */
static const float shm_fir[24]={2.105815552e-05f,0.0001403077852f,8.530571963e-05f,-0.0004113204527f,-0.0007317695476f,0.0002557841834f,0.001964123528f,0.001440013466f,-0.002525069577f,-0.005165263267f,-0.0002593714567f,0.008837243383f,0.008513447093f,-0.007019493218f,-0.02021397157f,-0.006711410085f,0.02652948445f,0.03468168571f,-0.01217683645f,-0.07093018169f,-0.04718034029f,0.1021468556f,0.2959687287f,0.3854819797f};
static SHM_HOT float shm_down(shm_decimator*d,int32_t a,int32_t b){
    unsigned w=d->wp;d->x[w&63u]=(float)a/SHM_SOURCE_SCALE;d->x[(w+1)&63u]=(float)b/SHM_SOURCE_SCALE;w++;d->wp=(w+1)&63u;
    float y=shm_fir[23]*d->x[(w-23)&63u];
    for(unsigned i=0;i<23;i++)y+=shm_fir[i]*(d->x[(w-i)&63u]+d->x[(w-46+i)&63u]);
    return y;
}
static void shm_lpconf(shm_biq *b,float fc,float q){
    float w=2*SHM_PI*fc/SHM_FS,c=cosf(w),a=sinf(w)/(2*q),v=1/(1+a);
    b->b0=(1-c)*.5f*v;b->b1=2*b->b0;b->b2=b->b0;b->a1=-2*c*v;b->a2=(1-a)*v;b->s1=b->s2=0;
}
static SHM_HOT float shm_filter(shm_biq *b,float x){float y=b->b0*x+b->s1;b->s1=b->b1*x-b->a1*y+b->s2;b->s2=b->b2*x-b->a2*y;return y;}
static float shm_cutoff(float ratio,unsigned tone){return 350*powf(7000/(350*fmaxf(1,ratio)),(tone>127?127:tone)/127.0f);}
static void shm_set_tone(shm_pitch*p,unsigned tone){
    p->tone=tone>127?127:tone;
    p->tone_target=1-expf(-2*SHM_PI*shm_cutoff(p->ratio,p->tone)/SHM_FS);
    p->tone_mix_target=1-p->tone/127.0f;
}
/* At zero return gain, retain history only when its bandwidth is safe.
 * An upward ratio change narrows the allowed input band; prime new history
 * while the shared Hall continues to ring. Preserve the write cursor. */
static void shm_retarget(shm_pitch*p,unsigned shift,unsigned tone){
    static const float ratios[]={2.0f,1.4983070769f,.5f};
    unsigned next=shift<3?shift:0;
    if(p->ratio>0 && ratios[next]>p->ratio && ratios[next]>1){
#if CARAVEL_FX_ARCH_V2
        p->valid=0;
#else
        memset(p->ring,0,sizeof p->ring);
#endif
        p->tone_z[0]=p->tone_z[1]=0;
    }
    p->shift=next;p->ratio=ratios[p->shift];p->step=1-p->ratio;
    float fc=7000/fmaxf(1,p->ratio);
    shm_lpconf(&p->lp[0],fc,.5176381f);shm_lpconf(&p->lp[1],fc,.7071068f);shm_lpconf(&p->lp[2],fc,1.9318517f);
    p->ready=0;p->pos=0;p->prev=p->fb_hp=p->fb_prev=0;
    shm_set_tone(p,tone);
    p->tone_a=p->tone_target;p->tone_mix=p->tone_mix_target;
    if(!shm_lut_ready){for(unsigned i=0;i<=512;i++)shm_hann[i]=.5f-.5f*cosf(SHM_PI*i/512);shm_lut_ready=1;}
}
static void shm_init(shm_pitch*p,unsigned shift,unsigned tone){
#if CARAVEL_FX_ARCH_V2
    int16_t *ring=p->ring;
#endif
    memset(p,0,sizeof *p);
#if CARAVEL_FX_ARCH_V2
    p->ring=ring;
#endif
    shm_retarget(p,shift,tone);
}
static inline __attribute__((always_inline)) float shm_read(const shm_pitch*p,float d){
    d=shm_bound(d,1,4094);unsigned di=(unsigned)d;float a=d-di;
    unsigned j=(p->wp-di)&(SHM_RING-1u);
#if CARAVEL_FX_ARCH_V2
    int16_t x=di<p->valid?p->ring[j]:0;
    int16_t y=di+1u<p->valid?p->ring[(j-1u)&(SHM_RING-1u)]:0;
    return (x*(1-a)+y*a)/32768.0f;
#else
    return (p->ring[j]*(1-a)+p->ring[(j-1u)&(SHM_RING-1u)]*a)/32768.0f;
#endif
}
/* 1/sqrt(v), v>0, relative error below 5e-6. The target's sqrtf is a software
 * library routine; this is a few FPU operations. */
static inline float shm_rsqrt(float v){
    union {float f;uint32_t u;} c={v};c.u=0x5f3759dfu-(c.u>>1);
    float h=.5f*v;c.f*=1.5f-h*c.f*c.f;c.f*=1.5f-h*c.f*c.f;return c.f;
}
/* Compare the same historical sample positions at the future hop boundary.
 * Start 128 samples early: one coarse/fine candidate per sample, never read future PCM.
 * The old side names the same ring positions for every candidate of a search
 * (wp+remain is constant), so each is interpolated once and kept in ref[]. */
static SHM_HOT float shm_corr(shm_pitch*p,float old,float d,unsigned remain){
    float xy=0,xx=1e-9f,yy=1e-9f,ratio=p->ratio;
    unsigned len=ratio<1?SHM_REF:ratio<1.75f?72u:64u;
    for(unsigned n=0;n<len;n++){
        float back=(float)(6u*n)*ratio,a=old-back-remain,b=d-back-remain;
        if(a<1||b<1||a>4094||b>4094)break;
        if(n==p->ref_n)p->ref[p->ref_n++]=shm_read(p,a);
        float x=p->ref[n],y=shm_read(p,b);xy+=x*y;xx+=x*x;yy+=y*y;
    }return xy*shm_rsqrt(xx*yy);
}
static float shm_center(const shm_pitch*p){return fmaxf(1024,2*SHM_HOP*fmaxf(0,p->ratio-1)+448);}
static void shm_search(shm_pitch*p){
    if(p->pos<SHM_HOP-SHM_SEARCH)return;
    unsigned k=p->pos-(SHM_HOP-SHM_SEARCH),remain=SHM_HOP-p->pos;
    if(!k){p->search_old=p->rd[0]+p->step*remain;p->search_center=shm_center(p);p->search_best=p->search_center;p->search_score=-2;p->search_count=0;p->ref_n=0;}
    float d;
    if(k<97)d=p->search_center-384+8*(int)k;
    else if(k<112){if(k==97)p->search_seed=p->search_best;d=p->search_seed+(int)k-104;if(d<p->search_center-384||d>p->search_center+384)return;}
    else return;
    float z=shm_corr(p,p->search_old,d,remain)-.00003f*shm_abs(d-p->search_center);
    if(z>p->search_score){p->search_score=z;p->search_best=d;}
    p->search_count++;if(p->search_count>p->search_max)p->search_max=p->search_count;
}
static float shm_step(shm_pitch*p,float src,float bloom){
    src=shm_bound(src,-1,1);bloom=shm_bound(bloom,0,.78f);
    if(shm_abs(src)<=SHM_SILENCE){if(p->silent<SHM_TAIL)p->silent++;}else p->silent=0;
    if(p->silent>=SHM_TAIL)return 0;
    p->in_hp=.9957f*(p->in_hp+src-p->in_prev);p->in_prev=src;
    p->fb_hp=.9957f*(p->fb_hp+p->prev-p->fb_prev);p->fb_prev=p->prev;
    float x=.25f*p->in_hp+bloom*p->fb_hp;
    x=shm_filter(&p->lp[2],shm_filter(&p->lp[1],shm_filter(&p->lp[0],x)));
    /* TONE is independent of the fixed anti-alias filters. Convex one-pole
     * updates with slewed alpha/mix keep the recursive state through changes. */
    p->tone_a+=.002f*(p->tone_target-p->tone_a);p->tone_mix+=.002f*(p->tone_mix_target-p->tone_mix);
    p->tone_z[0]+=p->tone_a*(x-p->tone_z[0]);p->tone_z[1]+=p->tone_a*(p->tone_z[0]-p->tone_z[1]);
    x+=p->tone_mix*(p->tone_z[1]-x);
    if(x>0.99996948f||x< -1)p->clips++;
    p->ring[p->wp]=(int16_t)lrintf(shm_bound(x,-1,.99996948f)*32768);
#if CARAVEL_FX_ARCH_V2
    if(p->valid<SHM_RING)p->valid++;
#endif
    if(!p->ready){float c=shm_center(p);p->rd[0]=c;p->rd[1]=c+p->step*SHM_HOP;p->ready=1;}
    else if(!p->pos){p->rd[1]=p->rd[0];p->rd[0]=p->search_best;}
    shm_search(p);
    float w=p->pos*(512.0f/SHM_HOP);unsigned j=(unsigned)w;if(j>=512)j=511;
    float v=shm_hann[j]+(w-j)*(shm_hann[j+1]-shm_hann[j]);
    float y=v*shm_read(p,p->rd[0])+(1-v)*shm_read(p,p->rd[1]);
    p->rd[0]+=p->step;p->rd[1]+=p->step;p->wp=(p->wp+1)&(SHM_RING-1u);
    if(++p->pos==SHM_HOP)p->pos=0;
    if(p->silent>SHM_TAIL-22050u)y*=((float)(SHM_TAIL-p->silent))/22050.0f;
    p->prev=y;return y;
}
/* Smooth rational knee, unity slope up to 75% of the available limit. */
static float shm_soft(float x,float limit){
    if(limit<=0)return 0;
    float a=shm_abs(x),k=.75f*limit;
    if(a<=k)return x;
    float d=a-k,r=limit-k;return copysignf(k+r*d/(r+d),x);
}
static int32_t shm_feed(float y,unsigned *knees){
    /* Restore small-signal gain lost to four-track input headroom. */
    float x=y*393216.0f;
    if(shm_abs(x)>.75f*SHM_FEED_LIMIT)(*knees)++;
    return (int32_t)shm_soft(x,SHM_FEED_LIMIT);
}
/* Preserve REV exactly at zero feed. Limit only SHM contribution to the
 * available directional headroom; existing REV alone may exceed the limit. */
static int32_t shm_sum(int32_t rev,int32_t feed){
    if(!feed)return rev;
    int64_t room=feed>0?(int64_t)SHM_REV_LIMIT-rev:(int64_t)SHM_REV_LIMIT+rev;
    if(room<=0)return rev;
    if(room<SHM_FEED_LIMIT)feed=(int32_t)shm_soft((float)feed,(float)room);
    else if(feed>SHM_FEED_LIMIT)feed=SHM_FEED_LIMIT;
    else if(feed< -SHM_FEED_LIMIT)feed= -SHM_FEED_LIMIT;
    return (int32_t)((int64_t)rev+feed);
}
#endif
