/* SPDX-License-Identifier: GPL-3.0-only */
#include "../firmware/src/ui_layout_profile.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static unsigned valid, rejected, nochange;
static void same(const pl_profile_t *a,const pl_profile_t *b)
{ assert(a->profile==b->profile && !memcmp(a->mask,b->mask,PL_MASK_SIZE)); }
static void rejected_decode(const uint8_t *raw,size_t n,int expected)
{
    pl_profile_t got={PL_CUSTOM,{0xa5,0x5a}}, before=got;
    uint8_t copy[PL_WIRE_SIZE];memcpy(copy,raw,sizeof copy);
    assert(pl_decode(&got,raw,n)==expected);
    same(&before,&got);assert(!memcmp(raw,copy,sizeof copy));rejected++;
}
static void reseal(uint8_t *raw)
{ uint16_t c=pl_crc16(raw,30u);raw[30]=(uint8_t)c;raw[31]=(uint8_t)(c>>8); }
int main(void)
{
    assert(pl_crc16((const uint8_t *)"123456789",9u)==0x29b1u);
    uint8_t raw[PL_WIRE_SIZE], wire[PL_WIRE_SIZE], bad[PL_WIRE_SIZE];
    memset(raw,0,sizeof raw);rejected_decode(raw,sizeof raw,PL_ABSENT);
    for(unsigned kind=0;kind<PL_PROFILE_COUNT;kind++) {
        for(unsigned slot=0;slot<PL_SLOT_COUNT;slot++) {
            pl_profile_t p={(uint8_t)kind,{0}}, got;
            assert(pl_set_slot(&p,slot,1));
            assert(pl_encode(raw,&p));assert(pl_decode(&got,raw,sizeof raw)==PL_VALID);same(&p,&got);
            assert(pl_encode(wire,&got));assert(!memcmp(raw,wire,sizeof raw));valid++;
            assert(pl_set_slot(&got,slot,0));assert(!got.mask[slot>>3]);
            pl_profile_t before=got;assert(!pl_set_slot(&got,PL_SLOT_COUNT,1));same(&before,&got);nochange++;
        }
        /* Full unknown/unassigned bit population survives every profile kind. */
        pl_profile_t p={(uint8_t)kind,{0}}, got;memset(p.mask,0xff,sizeof p.mask);
        assert(pl_encode(raw,&p));assert(pl_decode(&got,raw,sizeof raw)==PL_VALID);same(&p,&got);valid++;
        for(unsigned bit=0;bit<PL_WIRE_SIZE*8u;bit++) {
            memcpy(bad,raw,sizeof bad);bad[bit>>3]^=(uint8_t)(1u<<(bit&7u));
            rejected_decode(bad,sizeof bad,PL_INVALID);
        }
        for(unsigned version=0;version<256;version++)if(version!=1u){
            memcpy(bad,raw,sizeof bad);bad[4]=(uint8_t)version;reseal(bad);
            rejected_decode(bad,sizeof bad,PL_UNSUPPORTED);
        }
        for(unsigned code=PL_PROFILE_COUNT;code<256;code++){
            memcpy(bad,raw,sizeof bad);bad[5]=(uint8_t)code;reseal(bad);
            rejected_decode(bad,sizeof bad,PL_UNSUPPORTED);
        }
        for(unsigned len=0;len<=64;len++)if(len!=PL_WIRE_SIZE)
            rejected_decode(raw,len,PL_INVALID);
    }
    /* Invalid encode cannot alter previous wire bytes. */
    for(unsigned code=PL_PROFILE_COUNT;code<256;code++){
        pl_profile_t p={(uint8_t)code,{0}};memcpy(wire,raw,sizeof raw);
        assert(!pl_encode(wire,&p));assert(!memcmp(wire,raw,sizeof raw));nochange++;
    }
    /* Appended MOVE slots activate existing future bits without a new wire
     * format. Old slots retain their semantics, remaining unknown bits survive. */
    for(unsigned profile=0;profile<PL_PROFILE_COUNT;profile++)for(unsigned k=PL_LFO_SOURCE;k<=PL_MOD;k++){
        pl_profile_t p={(uint8_t)profile,{0}},q;
        pl_set_slot(&p,k,1);p.mask[23]=0x5a;
        assert(pl_encode(raw,&p)&&pl_decode(&q,raw,sizeof raw)==PL_VALID);
        same(&p,&q);assert(pl_member(&q,k)==(profile!=PL_ESSENTIAL));
        pl_choose(&q,PL_CUSTOM);assert(pl_member(&q,k)==(profile!=PL_ESSENTIAL)&&q.mask[23]==0x5a);
    }
    /* Actual profile transaction: factory immutable, draft/cancel harmless,
     * copy factory membership to CUSTOM on a real edit, preserve unknown bits. */
    pl_profile_t committed, draft;
    memset(raw,0,sizeof raw);
    assert(pl_load(&committed,raw)==PL_ABSENT && committed.profile==PL_FULL);
    draft=committed;assert(!pl_apply(&committed,raw,&draft));
    pl_set_slot(&draft,PL_ENV,1);assert(!pl_apply(&committed,raw,&draft));
    draft=committed;pl_choose(&draft,PL_CUSTOM);assert(pl_member(&draft,PL_ENV)&&pl_member(&draft,PL_DELAY));
    pl_choose(&draft,PL_FULL);assert(!pl_apply(&committed,raw,&draft));
    for(unsigned i=0;i<sizeof raw;i++) assert(!raw[i]);
    draft.profile=PL_ESSENTIAL;assert(pl_member(&draft,PL_CHORUS)&&!pl_member(&draft,PL_DELAY));
    assert(pl_member(&committed,PL_DELAY));
    assert(pl_apply(&committed,raw,&draft));assert(!pl_apply(&committed,raw,&draft));
    assert(pl_load(&draft,raw)==PL_VALID);same(&committed,&draft);
    draft.mask[23]=0xa5;assert(pl_pin(&draft,PL_DELAY,1));
    assert(draft.profile==PL_CUSTOM && pl_member(&draft,PL_DELAY));
    assert(pl_member(&draft,PL_ENV) && !pl_member(&draft,PL_SHIMMER) && draft.mask[23]==0xa5);
    assert(!pl_pin(&draft,PL_DELAY,1));assert(!pl_pin(&draft,PL_PILOT_N,1));
    memcpy(wire,raw,sizeof raw);assert(!pl_member(&committed,PL_DELAY));
    assert(!memcmp(wire,raw,sizeof raw));assert(pl_apply(&committed,raw,&draft));
    assert(pl_load(&draft,raw)==PL_VALID);same(&committed,&draft);
    raw[4]=2;reseal(raw);memcpy(wire,raw,sizeof raw);
    assert(pl_load(&committed,raw)==PL_UNSUPPORTED&&committed.profile==PL_FULL);
    assert(!memcmp(wire,raw,sizeof raw));draft=committed;
    assert(!pl_apply(&committed,raw,&draft)&&!memcmp(wire,raw,sizeof raw));
    draft.profile=PL_AMBIENT;assert(pl_apply(&committed,raw,&draft));
    assert(pl_load(&draft,raw)==PL_VALID&&draft.profile==PL_AMBIENT);
    printf("roundtrip=%u reject/absence=%u invalid-write/nochange=%u PASS\n",valid,rejected,nochange);
}
