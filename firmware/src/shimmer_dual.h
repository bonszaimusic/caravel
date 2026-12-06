/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef CARAVEL_SHIMMER_DUAL_H
#define CARAVEL_SHIMMER_DUAL_H
#include "shimmer_route.h"
/* Route weights sum to unity. Use the residual for A, preserving exact sum
 * even for negative PCM. 512 full-rate samples to crossfade A/B. */
static inline unsigned shm_dual_slew(unsigned w,unsigned target){
    return w<target?(target-w>64?w+64:target):(w-target>64?w-64:target);
}
static inline int32_t shm_dual_b_part(int32_t x,unsigned w){
    return (int32_t)((int64_t)x*w/32768);
}
static inline int shm_dual_has_input(const int32_t *x,unsigned n){
    if(x)for(unsigned i=0;i<n;i++)if(x[i])return 1;
    return 0;
}
static inline int shm_dual_has_tail(const shm_route *route){
    return route->configured && (route->bank.silent<SHM_TAIL || route->prev_out!=0);
}
/* Preserve either single route exactly. With constructive overlap apply a
 * smooth knee to the smaller signal using the larger one's remaining
 * headroom. Cancellation stays linear; the sum never exceeds one feed limit. */
static inline int32_t shm_dual_combine(int32_t a,int32_t b,unsigned *knees){
    if(!a||!b||(a<0)!=(b<0))return a+b;
    int32_t aa=a<0?-a:a,bb=b<0?-b:b;
    int32_t big=aa>bb?aa:bb,small=aa>bb?bb:aa;
    float room=(float)(SHM_FEED_LIMIT-big);
    if(small>.75f*room)(*knees)++;
    int32_t v=big+(int32_t)shm_soft((float)small,room);
    return a<0?-v:v;
}
/* Independent route history, common return. Scratch is supplied by the caller.
 * Keep exact single-path behavior when the other route is dormant. */
static inline const int32_t *shm_dual_block(shm_route *a,shm_route *b,
    const int32_t *rev,const int32_t *src_a,const int32_t *src_b,
    int32_t *out,int32_t *out_b,const int32_t *zero,unsigned n,int on,
    unsigned shift_a,unsigned shift_b,unsigned tone,unsigned bloom,unsigned feed,
    float intensity,unsigned *sum_knees)
{
    int active_a=shm_dual_has_tail(a)||(on&&shm_dual_has_input(src_a,n));
    int active_b=shm_dual_has_tail(b)||(on&&shm_dual_has_input(src_b,n));
    /* Dormant routes skip FIR, pitch and gain updates. Keep their histories
     * until actual input returns so the existing wake-up path can re-prime. */
    if(!on){
        if(!active_a&&a->configured)shm_route_clear(a);
        if(!active_b&&b->configured)shm_route_clear(b);
    }
    if(!active_a&&!active_b)return rev;
    if(!active_b)return shm_route_block(a,rev,src_a,out,n,on,shift_a,tone,bloom,feed,intensity);
    if(!active_a)return shm_route_block(b,rev,src_b,out,n,on,shift_b,tone,bloom,feed,intensity);
    const int32_t *pa=shm_route_block(a,zero,src_a,out,n,on,shift_a,tone,bloom,feed,intensity);
    const int32_t *pb=shm_route_block(b,zero,src_b,out_b,n,on,shift_b,tone,bloom,feed,intensity);
    for(unsigned i=0;i<n;i++){
        int32_t v=shm_dual_combine(pa[i],pb[i],sum_knees);
        out[i]=shm_route_sum(a,rev[i],v);
    }
    return out;
}
#endif
