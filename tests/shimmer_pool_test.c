/* SPDX-License-Identifier: GPL-3.0-only */
#include "shimmer_route.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#define N 32
/* Two differently poisoned backing stores must be PCM-identical and never
 * read stale PCM after a new owner, upward retarget or silence wake-up. */
static int16_t pool[65536],ref_pool[65536];
int main(void){
    shm_route a={0},b={0},c={0},d={0};
    int32_t src[N],rev[N]={0},out[N],ref[N];
    for(unsigned k=0;k<65536;k++){pool[k]=(int16_t)(k*47u);ref_pool[k]=(int16_t)(~(k*13u));}
    a.bank.ring=pool;b.bank.ring=pool+SHM_RING;c.bank.ring=ref_pool;d.bank.ring=ref_pool+SHM_RING;
    for(unsigned k=0;k<12000;k++){
        if(k==3000||k==6000){
            shm_route_clear(&a);shm_route_clear(&c);
            for(unsigned j=0;j<SHM_RING;j++){pool[j]=(int16_t)(j*11u+k);ref_pool[j]=(int16_t)(j*73u-k);}
        }
        unsigned shift=k<2000?2:k<4000?0:k<8000?1:0;
        for(unsigned i=0;i<N;i++)src[i]=(int32_t)(24000*sin(2*SHM_PI*220*(k*N+i)/44100));
        const int32_t *p=shm_route_block(&a,rev,src,out,N,1,shift,100,70,127,1);
        const int32_t *q=shm_route_block(&c,rev,src,ref,N,1,shift,100,70,127,1);
        assert(!memcmp(p,q,sizeof out));
        assert(a.bank.ring==pool&&c.bank.ring==ref_pool);
        p=shm_route_block(&b,rev,src,out,N,1,2,100,70,127,1);
        q=shm_route_block(&d,rev,src,ref,N,1,2,100,70,127,1);
        assert(!memcmp(p,q,sizeof out));
        assert(b.bank.ring==pool+SHM_RING&&d.bank.ring==ref_pool+SHM_RING);
        assert(a.bank.valid<=SHM_RING&&b.bank.valid<=SHM_RING);
    }
    assert(!a.source_over&&!b.source_over&&!a.bank.clips&&!b.bank.clips);
    printf("pooled pitch: poisoned-history parity, retarget, reset, two banks PASS; route=%zu B, rings=%zu B\n",sizeof a,2u*SHM_RING*sizeof(int16_t));
    return 0;
}
