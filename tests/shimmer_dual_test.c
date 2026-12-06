/* SPDX-License-Identifier: GPL-3.0-only */
#include "shimmer_dual.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#define N 32
static double power(double re,double im){return re*re+im*im;}
static void all_shift_pairs(void)
{
    const double ratio[]={2.0,1.4983070769,.5};
    int32_t src_a[N],src_b[N],out[N],out_b[N],ref_a_pcm[N],ref_b_pcm[N],zero[N]={0};
    for(unsigned shift_a=0;shift_a<3;shift_a++)for(unsigned shift_b=0;shift_b<3;shift_b++){
        shm_route a={0},b={0},ref_a={0},ref_b={0};
        double re_a=0,im_a=0,re_b=0,im_b=0;
        unsigned knees=0;
        for(unsigned at=0;at<3*44100;at+=N){
            for(unsigned i=0;i<N;i++){
                double t=2*3.141592653589793*(at+i)/44100;
                src_a[i]=(int32_t)(5000*sin(t*220));
                src_b[i]=(int32_t)(2500*sin(t*317));
            }
            const int32_t *p=shm_dual_block(&a,&b,zero,src_a,src_b,out,out_b,zero,N,1,shift_a,shift_b,95,60,110,1,&knees);
            const int32_t *pa=shm_route_block(&ref_a,zero,src_a,ref_a_pcm,N,1,shift_a,95,60,110,1);
            const int32_t *pb=shm_route_block(&ref_b,zero,src_b,ref_b_pcm,N,1,shift_b,95,60,110,1);
            for(unsigned i=0;i<N;i++){
                assert(p[i]==pa[i]+pb[i]);
                if(at>=2*44100){
                    double t=2*3.141592653589793*(at+i)/44100;
                    re_a+=p[i]*cos(t*220*ratio[shift_a]);im_a+=p[i]*sin(t*220*ratio[shift_a]);
                    re_b+=p[i]*cos(t*317*ratio[shift_b]);im_b+=p[i]*sin(t*317*ratio[shift_b]);
                }
            }
        }
        assert(!knees&&hypot(re_a,im_a)>1e6&&hypot(re_b,im_b)>1e6);
        /* A spent B tail must stop its FIR and pitch processing even when A is hot. */
        b.bank.silent=SHM_TAIL;b.prev_out=0;
        unsigned cursor=b.down.wp;
        shm_dual_block(&a,&b,zero,src_a,zero,out,out_b,zero,N,1,shift_a,shift_b,95,60,110,1,&knees);
        assert(b.down.wp==cursor&&!shm_dual_has_tail(&b));
        shm_dual_block(&a,&b,zero,src_a,src_b,out,out_b,zero,N,1,shift_a,shift_b,95,60,110,1,&knees);
        assert(b.down.wp!=cursor&&shm_dual_has_tail(&b));
    }
    puts("All nine SHIFT pairs: pitch, independent linear sum, dormant bus and wake-up PASS");
}
int main(void){
    all_shift_pairs();
    /* All signed splits conserve the original integer send. */
    unsigned w=0;
    for(unsigned i=0;i<512;i++){w=shm_dual_slew(w,32768);int32_t x=(i&1)?-65536:65535,b=shm_dual_b_part(x,w);assert(x-b+b==x&&abs(b)<=abs(x));}
    assert(w==32768);for(unsigned i=0;i<512;i++)w=shm_dual_slew(w,0);assert(!w);
    unsigned knees=0;
    for(int a=-65536;a<=65536;a+=256)for(int b=-65536;b<=65536;b+=256){
        int32_t q=shm_dual_combine(a,b,&knees);assert(abs(q)<=SHM_FEED_LIMIT);assert(q==shm_dual_combine(b,a,&knees));
        if(!a||!b||(a<0)!=(b<0))assert(q==a+b);
    }
    shm_route a={0},b={0},ref={0},ref_b={0};
    int32_t rev[N],sa[N],sb[N],out[N],out_b[N],expected[N],zero[N]={0};
    /* A-only and B-only are individually bit exact to single route. */
    for(unsigned bus=0;bus<2;bus++){
        shm_route_clear(&a);shm_route_clear(&b);shm_route_clear(&ref);
        for(unsigned at=0;at<44100*2;at+=N){
            for(unsigned i=0;i<N;i++){rev[i]=(int32_t)(12000*cos(2*SHM_PI*311*(at+i)/44100));sa[i]=(int32_t)(28000*sin(2*SHM_PI*220*(at+i)/44100));}
            const int32_t *p=shm_dual_block(&a,&b,rev,bus?zero:sa,bus?sa:zero,out,out_b,zero,N,1,0,2,100,68,100,1,&knees);
            const int32_t *q=shm_route_block(&ref,rev,sa,expected,N,1,bus?2:0,100,68,100,1);
            assert(!memcmp(p,q,sizeof out));
        }
    }
    shm_route_clear(&a);shm_route_clear(&b);shm_route_clear(&ref);shm_route_clear(&ref_b);
    /* Distinct inputs and ratios. Compare B's entire state with its independent
     * reference while A is retargeted and both feed the common output. */
    double re[2]={0},im[2]={0};double hz[2]={440,165};
    for(unsigned at=0;at<44100*5;at+=N){
        for(unsigned i=0;i<N;i++){rev[i]=0;sa[i]=(int32_t)(24000*sin(2*SHM_PI*220*(at+i)/44100));sb[i]=(int32_t)(18000*sin(2*SHM_PI*330*(at+i)/44100));}
        unsigned shift=at<44100*4?0:1;
        const int32_t *p=shm_dual_block(&a,&b,rev,sa,sb,out,out_b,zero,N,1,shift,2,127,0,100,1,&knees);
        shm_route_block(&ref_b,zero,sb,expected,N,1,2,127,0,100,1);
        assert(!memcmp(&b.bank,&ref_b.bank,sizeof b.bank));
        for(unsigned i=0;i<N;i++){
            assert(abs(p[i])<=SHM_FEED_LIMIT);
            if(at>=44100*2&&at<44100*3)for(unsigned k=0;k<2;k++){double phase=2*3.141592653589793*hz[k]*(at+i)/44100;re[k]+=p[i]*cos(phase);im[k]+=p[i]*sin(phase);}
        }
    }
    assert(a.bank.shift==1&&b.bank.shift==2);
    double up=sqrt(power(re[0],im[0]))/(44100/2.0),down=sqrt(power(re[1],im[1]))/(44100/2.0);
    assert(up>1000&&down>1000);
    assert(!a.source_over&&!b.source_over&&!a.ring_clips&&!b.ring_clips&&!a.bank.clips&&!b.bank.clips);
    /* Stress combined headroom, independent tails, and OFF with high REV. */
    for(unsigned at=0;at<44100*3;at+=N){
        for(unsigned i=0;i<N;i++){rev[i]=(int32_t)(250000*sin(2*SHM_PI*311*(at+i)/44100));sa[i]=(int32_t)(131072*sin(2*SHM_PI*110*(at+i)/44100));sb[i]=(int32_t)(131072*sin(2*SHM_PI*147*(at+i)/44100));}
        const int32_t *p=shm_dual_block(&a,&b,rev,sa,sb,out,out_b,zero,N,1,0,2,127,100,127,1.995262f,&knees);
        for(unsigned i=0;i<N;i++){assert(abs(p[i])<=SHM_REV_LIMIT);assert(abs(p[i]-rev[i])<=SHM_FEED_LIMIT);}
    }
    assert(!a.source_over&&!b.source_over&&!a.ring_clips&&!b.ring_clips&&!a.bank.clips&&!b.bank.clips);
    for(unsigned k=0;k<100;k++)shm_dual_block(&a,&b,rev,zero,zero,out,out_b,zero,N,0,0,2,127,100,127,1,&knees);
    assert(!a.configured&&!b.configured);
    const int32_t *p=shm_dual_block(&a,&b,rev,zero,zero,out,out_b,zero,N,0,0,2,127,100,127,1,&knees);
    assert(!memcmp(p,rev,sizeof rev));
    printf("dual: A/B parity, isolation, headroom, off PASS; +12 %.1f, -12 %.1f, route bytes %zu, shared LUT %zu\n",up,down,2*sizeof(shm_route),sizeof shm_hann);
    return 0;
}
