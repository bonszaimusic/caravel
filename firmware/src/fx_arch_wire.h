/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef CARAVEL_FX_ARCH_WIRE_H
#define CARAVEL_FX_ARCH_WIRE_H
#include <stdint.h>
/* A7: AF's retired 22 bits + previously unused HARMONY high bits.
 * The existing STASIS TONE and REGION bits, low Harmony data, object
 * length and checksum are unchanged. Older readers reject marker A7. */
typedef struct {
    uint8_t shift_a,shift_b,bloom,tone,feed,intensity;
    uint8_t send[4],bus_mask,strength,st_feed,rev_return,legacy_hall;
} fx_arch_saved_t;
static inline fx_arch_saved_t fx_arch_defaults(void)
{
    return (fx_arch_saved_t){0,2,55,64,65,0,{0,0,0,0},0,90,64,64,0};
}
static inline int fx_arch_valid(fx_arch_saved_t c)
{
    if(c.shift_a>2||c.shift_b>2||c.bloom>100||c.tone>127||c.feed>127||
       c.intensity>6||c.bus_mask>15||c.strength>127||c.st_feed>127||
       c.rev_return>127||c.legacy_hall>1)return 0;
    for(unsigned i=0;i<4;i++)if(c.send[i]>127)return 0;
    return 1;
}
static inline unsigned fx_arch_harm_low(unsigned i)
{ return i==8||i>=17?1:i<=12?3:2; }
static inline int fx_arch_wire_pack(uint8_t hb[24],uint8_t *ext,fx_arch_saved_t c)
{
    if(!fx_arch_valid(c))return 0;
    uint64_t v=(uint64_t)c.bus_mask<<28|(uint64_t)c.shift_a<<32|
        (uint64_t)c.shift_b<<34|(uint64_t)c.bloom<<36|
        (uint64_t)c.tone<<43|(uint64_t)c.feed<<50|(uint64_t)c.intensity<<57;
    for(unsigned i=0;i<4;i++)v|=(uint64_t)c.send[i]<<(7*i);
    for(unsigned i=8;i<=20;i++){
        unsigned lo=fx_arch_harm_low(i),n=8-lo,mask=(1u<<lo)-1u;
        hb[i]=(uint8_t)((hb[i]&mask)|((v&((1u<<n)-1u))<<lo));v>>=n;
    }
    uint32_t st=(uint32_t)c.strength|((uint32_t)c.st_feed<<7)|
        ((uint32_t)c.rev_return<<14)|((uint32_t)c.legacy_hall<<21);
    *ext=(uint8_t)st;st>>=8;
    for(unsigned i=0;i<3;i++){
        unsigned n=i==2?2:6,mask=(1u<<n)-1u;
        hb[4+i]=(uint8_t)((hb[4+i]&~(mask<<2))|((st&mask)<<2));st>>=n;
    }
    return 1;
}
static inline int fx_arch_wire_unpack(uint8_t hb[24],uint8_t ext,fx_arch_saved_t *c)
{
    uint64_t v=0;
    for(unsigned i=20;i>=8;i--){
        unsigned lo=fx_arch_harm_low(i),n=8-lo;
        if(v>(UINT64_MAX>>n))return 0;
        v=(v<<n)|(hb[i]>>lo);hb[i]&=(uint8_t)((1u<<lo)-1u);
    }
    if(v>>60)return 0;
    *c=fx_arch_defaults();
    for(unsigned i=0;i<4;i++)c->send[i]=(uint8_t)((v>>(7*i))&127);
    c->bus_mask=(v>>28)&15;c->shift_a=(v>>32)&3;c->shift_b=(v>>34)&3;
    c->bloom=(v>>36)&127;c->tone=(v>>43)&127;c->feed=(v>>50)&127;c->intensity=(v>>57)&7;
    uint32_t st=ext,af=32u|(70u<<7);
    for(unsigned i=0;i<3;i++){
        unsigned n=i==2?2:6,mask=(1u<<n)-1u;
        st|=((uint32_t)(hb[4+i]>>2)&mask)<<(8+6*i);
        hb[4+i]=(uint8_t)((hb[4+i]&~(mask<<2))|((af&mask)<<2));af>>=n;
    }
    c->strength=st&127;c->st_feed=(st>>7)&127;c->rev_return=(st>>14)&127;c->legacy_hall=(st>>21)&1;
    return fx_arch_valid(*c);
}
#endif
