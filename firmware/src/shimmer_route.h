/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef CARAVEL_SHIMMER_ROUTE_H
#define CARAVEL_SHIMMER_ROUTE_H
#include "shimmer_probe.h"
typedef struct {
    shm_pitch bank;
    shm_decimator down;
    int configured;
    float w,bloom,feed,prev_out,source_peak,makeup,intensity;
    float dark_low,dark_high;
    unsigned source_over,feed_knees,room_knees,ring_clips;
} shm_route;
static void shm_route_clear(shm_route*r){
    r->ring_clips+=r->bank.clips;
#if CARAVEL_FX_ARCH_V2
    int16_t *ring=r->bank.ring;
#endif
    memset(&r->bank,0,sizeof r->bank);memset(&r->down,0,sizeof r->down);
#if CARAVEL_FX_ARCH_V2
    r->bank.ring=ring;
#endif
    r->configured=0;r->w=r->bloom=r->feed=r->prev_out=r->source_peak=0;r->makeup=r->intensity=1;
    r->dark_low=r->dark_high=0;
}
static int32_t shm_route_sum(shm_route*r,int32_t rev,int32_t feed){
    int64_t room=feed>0?(int64_t)SHM_REV_LIMIT-rev:(int64_t)SHM_REV_LIMIT+rev;
    if(feed&&room<SHM_FEED_LIMIT&&shm_abs((float)feed)>.75f*(float)room)r->room_knees++;
    return shm_sum(rev,feed);
}
/* One block, mono sends at 44.1 kHz. The return is injected into the existing Hall. */
static const int32_t *shm_route_block(shm_route*r,const int32_t*rev,const int32_t*src,int32_t*out,unsigned n,int on,unsigned shift,unsigned tone,unsigned bloom,unsigned feed,float intensity){
    if(!r->configured){
        if(!on||!src)return rev;
        unsigned j=0;while(j<n&&!src[j])j++;
        if(j==n)return rev;
        shm_init(&r->bank,shift,tone);r->configured=1;r->makeup=1;r->intensity=intensity;
    }
    if(r->bank.tone!=tone)shm_set_tone(&r->bank,tone);
    unsigned i;
    for(i=0;i+1<n;i+=2){
        if(on&&r->w==0&&r->bank.shift!=shift){
            shm_retarget(&r->bank,shift,tone);
            r->dark_low=r->dark_high=0;
        }
        int match=on&&r->bank.shift==shift;
        /* Keep capturing during SHIFT fade; retarget may discard unsafe history. */
        float input=shm_down(&r->down,on&&src?src[i]:0,on&&src?src[i+1]:0);
        if(shm_abs(input)>1)r->source_over++;
        if(r->bank.silent>=SHM_TAIL&&shm_abs(input)>SHM_SILENCE){r->ring_clips+=r->bank.clips;shm_init(&r->bank,r->bank.shift,tone);}
        r->w=shm_bound(r->w+(match?.002f:-.002f),0,1);
        r->bloom+=shm_bound(bloom*.0078f-r->bloom,-.001f,.001f);
        r->feed+=shm_bound(feed/127.0f-r->feed,-.001f,.001f);
        /* Up to +6 dB for quiet sends. Leave the large-signal gain and
         * feedback unchanged; the pre-Hall knee still bounds the sum. */
        r->source_peak = shm_max(shm_abs(input), r->source_peak * .9999f);
        float makeup = 1 + shm_bound((.12f - r->source_peak) * (1.f / .09f), 0, 1);
        r->makeup += .002f * (makeup - r->makeup);
        /* Smooth the boost on the return; the regeneration loop is unchanged. */
        r->intensity += shm_bound(intensity - r->intensity, -.002f, .002f);
        float y=shm_step(&r->bank,input,r->bloom);
        if(r->bank.shift==2){
            /* Lift the lower mids of the octave-down return before Hall.
             * One-pole corners at 100 and 800 Hz, at 22.05 kHz. The band
             * difference leaves DC at unity and stays outside regeneration. */
            r->dark_low += .0280930f*(y-r->dark_low);
            r->dark_high += .2038450f*(y-r->dark_high);
            y += 2.0f*(r->dark_high-r->dark_low);
        }
        y = y*r->w*r->feed*r->makeup*r->intensity;
        int32_t q=shm_feed(y,&r->feed_knees);
        out[i]=shm_route_sum(r,rev[i],(int32_t)((r->prev_out+q)*.5f));
        out[i+1]=shm_route_sum(r,rev[i+1],q);
        r->prev_out=(float)q;
    }
    if(i<n)out[i]=rev[i];
    if(!on&&r->w==0)shm_route_clear(r);
    return out;
}
#endif
