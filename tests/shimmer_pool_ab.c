/* SPDX-License-Identifier: GPL-3.0-only */
#include "shimmer_route.h"
#include <stdio.h>
#include <stdlib.h>
#define N 32
int main(void){
  shm_route r={0};
#if CARAVEL_FX_ARCH_V2
  static int16_t pool[SHM_RING];
  for(unsigned i=0;i<SHM_RING;i++)pool[i]=(int16_t)(i*47u);
  r.bank.ring=pool;
#endif
  int32_t src[N],rev[N]={0},out[N];
  for(unsigned k=0;k<30000;k++){
    unsigned shift=k<2000?2:k<4000?0:k<8000?1:0;
    if(k==9000){shm_route_clear(&r);
#if CARAVEL_FX_ARCH_V2
      for(unsigned i=0;i<SHM_RING;i++)pool[i]=(int16_t)(i*113u);
#endif
    }
    for(unsigned i=0;i<N;i++)src[i]=(k>10000&&k<28000)?0:(int32_t)(40000*sin(2*SHM_PI*220*(k*N+i)/44100));
    const int32_t *p=shm_route_block(&r,rev,src,out,N,1,shift,100,70,127,1);
    if(fwrite(p,sizeof *p,N,stdout)!=N)return 1;
  }
  return 0;
}
