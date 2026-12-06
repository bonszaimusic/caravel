/* SPDX-License-Identifier: GPL-3.0-only */
#include "shimmer_route.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
static float energy(const float*x,unsigned n){float e=0;for(unsigned i=0;i<n;i++)e+=x[i]*x[i];return e/n;}
/* R9/R10: test the actual full-rate route, not just bounded kernel samples. */
static void render_route(int32_t *out,unsigned n,float hz,float amp,unsigned first,unsigned second,unsigned change,unsigned bloom,float intensity){
    shm_route r={0};int32_t src[64],rev[64]={0};
    for(unsigned at=0;at<n;at+=64){
        for(unsigned i=0;i<64;i++)src[i]=(int32_t)lrint(131072.0*amp*sin(2*3.14159265358979323846*hz*(at+i)/44100));
        const int32_t *p=shm_route_block(&r,rev,src,out+at,64,1,at<change?first:second,127,bloom,127,intensity);
        if(p==rev)memset(out+at,0,64*sizeof *out);
    }
    assert(!r.source_over&&!r.ring_clips&&!r.bank.clips);
}
static double tone_amp(const int32_t*x,unsigned n,double hz){
    double re=0,im=0,wtotal=0;
    for(unsigned i=0;i<n;i++){
        double w=.5-.5*cos(2*3.14159265358979323846*i/n),a=2*3.14159265358979323846*hz*i/44100;
        re+=w*x[i]*cos(a);im+=w*x[i]*sin(a);wtotal+=w;
    }
    return 2*hypot(re,im)/wtotal;
}
static double band_peak(const int32_t*x,unsigned n,double lo,double hi){
    double peak=0;
    for(unsigned k=(unsigned)ceil(lo*n/44100);k<=hi*n/44100;k++){
        double a=tone_amp(x,n,k*44100.0/n);if(a>peak)peak=a;
    }return peak;
}
static void route_regressions(void){
    const unsigned n=5*44100/64*64,change=2*44100/64*64;
    int32_t *x=malloc(n*sizeof *x),*ref=malloc(n*sizeof *ref);assert(x&&ref);
    double l1=fabs(shm_fir[23]);for(unsigned i=0;i<23;i++)l1+=2*fabs(shm_fir[i]);
    assert(l1*262144<SHM_SOURCE_SCALE);
    /* Actual FIR worst-case sign-aligned input at the legal four-send bound. */
    shm_decimator d={0};float worst=0;
    for(unsigned i=0;i<24;i++){
        unsigned a=47-2*i,b=a-1;
        int32_t va=a<47?(shm_fir[a<=23?a:46-a]>=0?262144:-262144):0;
        int32_t vb=shm_fir[b<=23?b:46-b]>=0?262144:-262144;
        worst=shm_down(&d,va,vb);
    }
    assert(fabsf(worst)<=1);
    for(unsigned k=0;k<3;k++){
        float amp=k==0?.9f:k==1?1.5f:1.99f;
        render_route(x,n,220,amp,0,0,0,0,1.0f);
        double fundamental=tone_amp(x+n-44100,44100,440),third=tone_amp(x+n-44100,44100,1320);
        assert(fundamental>10000&&third/fundamental<.01); /* -40 dBc */
        printf("aggregate %.2f fundamental %.2f third_dBc %.2f\n",amp,fundamental,20*log10(fmax(third,1e-12)/fundamental));
    }
    render_route(x,n,220,.08f,0,0,0,0,1.0f);
    render_route(ref,n,220,.9f,0,0,0,0,1.0f);
    double quiet=tone_amp(x+n-44100,44100,440);
    double loud=tone_amp(ref+n-44100,44100,440);
    double makeup=quiet/loud*(.9/.08);
    assert(makeup>1.8&&makeup<2.2);
    printf("quiet send makeup %.2f dB\n",20*log10(makeup));
    render_route(ref,n,220,.08f,0,0,0,0,1.995262f);
    double boosted=tone_amp(ref+n-44100,44100,440);
    double boost_db=20*log10(boosted/quiet);
    assert(boost_db>5.9&&boost_db<6.1);
    printf("intensity gain %.2f dB\n",boost_db);
    /* Excite the same 440 Hz Hall input through the upward and downward
     * shifters. With BLOOM at zero the difference is the dark voicing. */
    render_route(ref,n,880,.08f,2,2,0,0,1.0f);
    double dark_db=20*log10(tone_amp(ref+n-44100,44100,440)/quiet);
    assert(dark_db>6.0&&dark_db<9.0);
    printf("octave-down return at 440 Hz %.2f dB vs octave-up\n",dark_db);
    for(unsigned s=0;s<3;s++)render_route(x,n,220,2,s,s,0,100,1.0f);
    /* Upward transitions must not replay the wider-band old history. */
    for(unsigned k=0;k<3;k++){
        unsigned from=k==2?1:2,to=k==1?1:0;
        float hz=to==1?8000:6000;
        render_route(x,n,hz,.7f,from,to,change,0,1.0f);
        render_route(ref,n,hz,.7f,to,to,0,0,1.0f);
        double worst_alias=0;
        for(unsigned j=0;j<4;j++){
            unsigned start=change+(25+j*50)*44100/1000,len=50*44100/1000;
            double a=band_peak(x+start,len,9500,10500),b=band_peak(ref+start,len,9500,10500);
            assert(a<2*b+200);if(a>worst_alias)worst_alias=a;
        }
        printf("shift %u->%u alias_peak %.2f\n",from,to,worst_alias);
    }
    free(x);free(ref);
}
int main(void){
    route_regressions();
    unsigned count=0,clips=0;float max=0;
    for(unsigned s=0;s<3;s++)for(unsigned t=0;t<=127;t+=31)for(unsigned b=0;b<=3;b++){
        shm_pitch p;shm_init(&p,s,t);unsigned rng=1;
        for(unsigned i=0;i<18*22050u;i++){
            rng=rng*1664525u+1013904223u;float x=i<2*22050u?.9f*sinf(2*SHM_PI*220*i/SHM_FS):i<4*22050u?((rng>>8)/8388608.0f-1):i<6*22050u?1:0;
            float y=shm_step(&p,x,b*.26f);assert(isfinite(y)&&fabsf(y)<=1.0001f);if(fabsf(y)>max)max=fabsf(y);
        }clips+=p.clips;count++;assert(p.silent==SHM_TAIL&&shm_step(&p,0,0)==0);assert(p.search_max<=112);
    }
    assert(!clips);
    for(unsigned s=0;s<3;s++){shm_pitch p;shm_init(&p,s,0);float prev=p.tone_target;for(unsigned t=1;t<=127;t++){shm_set_tone(&p,t);assert(p.tone_target>prev);prev=p.tone_target;}}
    assert(shm_sum(123456,0)==123456);assert(shm_sum(250000,65536)<262143);assert(shm_sum(-250000,-65536)>-262143);assert(shm_sum(INT32_MAX,65536)==INT32_MAX);
    unsigned knees=0;for(int i=-1000;i<=1000;i++)assert(abs(shm_feed(i/1000.0f,&knees))<SHM_FEED_LIMIT);
    shm_decimator d={0};float alias[1024],low[1024];
    for(unsigned k=0;k<2;k++){memset(&d,0,sizeof d);float f=k?18000:1000;for(unsigned i=0;i<2048;i++){float w=2*SHM_PI*f/44100;float y=shm_down(&d,(int32_t)(65536*sinf(w*(2*i))),(int32_t)(65536*sinf(w*(2*i+1))));if(i>=1024)(k?alias:low)[i-1024]=y;}}
    assert(energy(alias,1024)<energy(low,1024)*1e-6f);
    shm_route r={0};int32_t rev[64],src[64],out[64],last=0;unsigned n=64;float maxjump=0;
    for(unsigned i=0;i<n;i++){rev[i]=1234;src[i]=0;}
    assert(shm_route_block(&r,rev,src,out,n,1,0,64,55,65,1.0f)==rev);
    for(unsigned b=0;b<1800;b++){
        for(unsigned i=0;i<n;i++)src[i]=(int32_t)(65536*sinf(2*SHM_PI*220*(b*n+i)/44100));
        unsigned shift=b<600?0:b<1200?1:2,tone=(b/2)%128;
        unsigned wp=r.bank.wp;
        const int32_t*p=shm_route_block(&r,rev,src,out,n,1,shift,tone,78,127,b%20<10?1.0f:1.995262f);
        if(b)assert(r.bank.wp==((wp+n/2)&(SHM_RING-1u)));
        for(unsigned i=0;i<n;i++){int32_t y=p[i]-rev[i];assert(abs(y)<SHM_FEED_LIMIT);float j=fabsf((float)y-last);if(j>maxjump)maxjump=j;last=y;}
    }
    assert(r.bank.shift==2&&r.configured&&r.w==1&&r.bank.clips==0&&r.bank.search_max<=112);
    for(unsigned b=0;b<40;b++)shm_route_block(&r,rev,src,out,n,0,2,64,78,127,1.995262f);
    assert(!r.configured&&shm_route_block(&r,rev,src,out,n,0,2,64,78,127,1.995262f)==rev);
    shm_route_clear(&r);assert(!r.configured&&!r.prev_out&&!r.down.wp);
    printf("cases=%u, state=%zu bytes, peak=%f, ring_clips=%u, anti_alias_db=%f, transition_max_step=%f\n",count,sizeof(shm_pitch),max,clips,10*log10f(energy(alias,1024)/energy(low,1024)),maxjump);return 0;
}
