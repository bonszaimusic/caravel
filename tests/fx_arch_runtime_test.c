/* SPDX-License-Identifier: GPL-3.0-only */
/* Real mixer and HPM2/native codec smoke test. Run in isolated FX V2 build. */
#define SHIMMER_RUNTIME_HELPERS_ONLY
#include "shimmer_runtime_test.c"
static unsigned hall_nonzero(void){
    unsigned n=0;for(unsigned i=0;i<sizeof rev_comb/sizeof rev_comb[0];i++)n+=rev_comb[i]!=0;
    return n;
}
static void rehash_arch(project_store_t *p){
    uint32_t sum=proj_hash(p->raw,sizeof p->raw-4u);memcpy(p->raw+sizeof p->raw-4u,&sum,4);
}
int main(void){
    web_nor_erase();web_boot();
    for(unsigned i=0;i<550;i++)web_render(44);
    project_init_runtime();blocks(2);
    setup(); /* web field 0 selects SHIMMER in V2 */
    fx_arch_set(FXA_SEND,0,110);fx_arch_set(FXA_BUS,0,0);
    host_preset(&trk[1],ENGI_HADES,0);trk[1].p[P_LEVEL]=100;trk[1].p[P_DRY]=127;
    fx_arch_set(FXA_SEND,1,100);fx_arch_set(FXA_BUS,1,1);
    trk_note_on(&trk[1],55,100);blocks(1000);
    assert(fx.rtype==FX_SHIMMER&&shm_live.configured&&shm_live_b.configured);
    assert(shm_live.bank.ring==dly_buf&&shm_live_b.bank.ring==dly_buf+SHM_RING);
    assert(energy(send_s)>0&&energy(shm_send_b)>0);
    /* Test actual tank continuity: sentinel history cannot survive rev_clear. */
    const unsigned order[]={FX_DELAY,FX_STASIS,FX_SHIMMER,FX_STASIS,FX_DELAY,FX_SHIMMER};
    for(unsigned k=0;k<sizeof order/sizeof order[0];k++){
        for(unsigned i=0;i<sizeof rev_comb/sizeof rev_comb[0];i++)rev_comb[i]=100;
        fx_arch_set(FXA_MODE,0,order[k]);blocks(1);
        assert(fx.rtype==order[k]&&hall_nonzero()>1000);
        if(order[k]==FX_STASIS){assert(st.valid<=CTL&&!shm_live.configured&&!shm_live_b.configured);}
        if(order[k]==FX_DELAY){assert(st.delay_dirty&&st.delay_fill<=CTL&&!shm_live.configured&&!shm_live_b.configured);}
        if(order[k]==FX_SHIMMER){assert(shm_live.bank.valid<=CTL/2&&shm_live_b.bank.valid<=CTL/2);}
    }
    fx_arch_set(FXA_SHIFT_A,0,1);fx_arch_set(FXA_SHIFT_B,0,2);
    fx_arch_set(FXA_BLOOM,0,82);fx_arch_set(FXA_TONE,0,110);fx_arch_set(FXA_FEED,0,101);
    fx_arch_set(FXA_INTENSITY,0,3);fx_arch_set(FXA_HALL_SIZE,0,103);fx_arch_set(FXA_HALL_DAMP,0,72);
    fx_arch_set(FXA_STR,0,38);fx_arch_set(FXA_ST_FEED,0,91);fx_arch_set(FXA_REV_RETURN,0,79);
    st_expand.scan=23;
    fx_arch_saved_t saved=fx_arch_capture();
    {
        uint32_t sig=autosave_sig();
        fx_arch_set(FXA_SEND,0,109);assert(autosave_sig()!=sig);
        fx_arch_set(FXA_SEND,0,saved.send[0]);assert(autosave_sig()==sig);
        fx_arch_set(FXA_BUS,0,!((saved.bus_mask>>0)&1u));assert(autosave_sig()!=sig);
        fx_arch_set(FXA_BUS,0,(saved.bus_mask>>0)&1u);assert(autosave_sig()==sig);
        fx_arch_set(FXA_STR,0,39);assert(autosave_sig()!=sig);
        fx_arch_set(FXA_STR,0,saved.strength);assert(autosave_sig()==sig);
    }
    /* Native codec and marked legacy migration, followed by actual HPM2 save/load. */
    project_capture(&proj_scratch);
    assert(proj_pack(&proj_wire,&proj_scratch)&&proj_wire.raw[65]==PROJ_FX_ARCH_MARK);
    project_store_t legacy=proj_wire;
    assert(proj_import(&proj_scratch,proj_wire.raw,sizeof proj_wire));
    assert(!memcmp(&saved,&proj_scratch.fx_arch,sizeof saved)&&proj_scratch.g[G_RTYPE]==FX_SHIMMER);
    unsigned h=68u+NTRK*(P_COUNT+2u+NSTEP*PROJ_STEP_SIZE);
    fx_arch_saved_t decoded;
    assert(fx_arch_wire_unpack(legacy.raw+h,legacy.raw[67],&decoded));
    legacy.raw[65]=PROJ_STREG_MARK;legacy.raw[67]=30;
    int16_t type=3,str=42,damp=74;
    memcpy(legacy.raw+8+2*G_RTYPE,&type,2);memcpy(legacy.raw+8+2*G_RSIZE,&str,2);memcpy(legacy.raw+8+2*G_RDAMP,&damp,2);
    rehash_arch(&legacy);
    assert(proj_import(&proj_scratch,legacy.raw,sizeof legacy));
    assert(proj_scratch.g[G_RSIZE]==115&&proj_scratch.g[G_RDAMP]==50&&proj_scratch.fx_arch.strength==42&&proj_scratch.fx_arch.legacy_hall);
    assert(proj_scratch.st_region.pos==23);
    /* Legacy contextual target IDs cannot be allowed to write new Hall SIZE.
     * Preserve all reference bytes across both legacy native and A7 capsules. */
    {
        static hp_store_t capsule;
        hp_ref_t ambiguous={.kind=HP_GLOBAL,.track=255,.engine=255,.id=G_RSIZE,.page=0xFFFF};
        hp.track[0].cell[0][0]=ambiguous;
        hp.macro[0][0].route[0].ref=ambiguous;
        hp.macro[0][0].route[0].amount=20;
        assert(hp_ref_valid(ambiguous)&&hp_fx_has_ambiguous_size()&&!hp_desc(ambiguous));
        assert(hp_capture(&capsule));
        capsule.native=legacy;
        capsule.crc=hp_hash((const uint8_t*)&capsule+32,capsule.size-32);
        capsule.reserved[0]=hp_hash(&capsule,20);
        assert(hp_capsule_ok(&capsule)&&hp_restore(&capsule));
        assert(song.g[G_RSIZE]==115&&fx_arch_st_strength==42);
        assert(hp_fx_has_ambiguous_size()&&hp_ref_valid(hp.track[0].cell[0][0]));
        assert(hp_ref_pack(hp.track[0].cell[0][0])==hp_ref_pack(ambiguous));
        assert(hp_ref_pack(hp.macro[0][0].route[0].ref)==hp_ref_pack(ambiguous));
        hp_set(ambiguous,2,1);hp_turn(0,8,0);hp_turn(0,8,1);
        assert(song.g[G_RSIZE]==115&&fx_arch_st_strength==42);
        fx_arch_set(FXA_HALL_SIZE,0,103);assert(song.g[G_RSIZE]==103&&fx_arch_st_strength==42);
        assert(hp_capture(&capsule));
        capsule.crc=hp_hash((const uint8_t*)&capsule+32,capsule.size-32);
        capsule.reserved[0]=hp_hash(&capsule,20);
        assert(hp_capsule_ok(&capsule)&&hp_restore(&capsule));
        assert(hp_fx_has_ambiguous_size()&&!hp_desc(hp.track[0].cell[0][0]));
        /* Restore original test state before the existing save/load check. */
        fx_arch_apply(saved);song.g[G_RTYPE]=FX_SHIMMER;
        song.g[G_RSIZE]=103;song.g[G_RDAMP]=72;
    }
    assert(!project_save_as(0,"FX V2 TEST"));
    fx_arch_apply(fx_arch_defaults());song.g[G_RTYPE]=FX_DELAY;
    assert(hp_project_load(0));blocks(1);
    fx_arch_saved_t loaded=fx_arch_capture();
    assert(!memcmp(&saved,&loaded,sizeof saved)&&song.g[G_RTYPE]==FX_SHIMMER);
    assert(song.g[G_RSIZE]==103&&song.g[G_RDAMP]==72&&st_expand.scan==23);
    project_init_runtime();blocks(1);
    fx_arch_saved_t defaults=fx_arch_defaults(),init=fx_arch_capture();
    assert(!memcmp(&defaults,&init,sizeof init)&&!shm_live.configured&&!shm_live_b.configured);
    puts("FX V2 real mixer/HPM2: shared Hall continuity, exclusive ring ownership, A7 and legacy migration, INIT pass");
}
