/* SPDX-License-Identifier: GPL-3.0-only */
#include "fx_arch_wire.h"
#include <assert.h>
#include <string.h>
#include <stdio.h>
static uint32_t rng=1234567;
static unsigned next(unsigned n){rng=rng*1664525u+1013904223u;return (rng>>8)%n;}
int main(void){
    for(unsigned k=0;k<100000;k++){
        uint8_t h[24],old[24],ext;
        for(unsigned i=0;i<24;i++)h[i]=(uint8_t)next(256);
        for(unsigned i=8;i<=20;i++)h[i]&=(1u<<fx_arch_harm_low(i))-1u;
        /* Arbitrary STASIS TONE/REGION + Harmony low bits, old AF defaults. */
        unsigned af=32u|(70u<<7);
        for(unsigned i=0;i<3;i++){unsigned n=i==2?2:6,m=(1u<<n)-1u;h[4+i]=(h[4+i]&~(m<<2))|((af&m)<<2);af>>=n;}
        memcpy(old,h,24);
        fx_arch_saved_t c=fx_arch_defaults(),d;
        c.shift_a=next(3);c.shift_b=next(3);c.bloom=next(101);c.tone=next(128);c.feed=next(128);c.intensity=next(7);
        for(unsigned i=0;i<4;i++)c.send[i]=next(128);
        c.bus_mask=next(16);c.strength=next(128);c.st_feed=next(128);c.rev_return=next(128);c.legacy_hall=next(2);
        assert(fx_arch_wire_pack(h,&ext,c));assert(fx_arch_wire_unpack(h,ext,&d));
        assert(!memcmp(&c,&d,sizeof c)&&!memcmp(h,old,24));
        c.shift_a=3;assert(!fx_arch_wire_pack(h,&ext,c));
        assert(fx_arch_wire_pack(h,&ext,d));h[20]|=128;assert(!fx_arch_wire_unpack(h,ext,&d));
    }
    puts("A7: 100000 roundtrips, reserved bits, invalid values, Harmony/REGION/TONE preservation PASS");
}
