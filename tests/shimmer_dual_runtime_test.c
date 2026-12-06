/* SPDX-License-Identifier: GPL-3.0-only */
/* Actual emulator mixer: exercise dual routes with the same runtime profile. */
#define SHIMMER_RUNTIME_HELPERS_ONLY
#include "shimmer_runtime_test.c"
int main(void)
{
    web_nor_erase();
    web_boot();
    for(unsigned i=0;i<550;i++)web_render(44);
    project_init_runtime();
    blocks(2);
    setup();
    host_preset(&trk[1],ENGI_HADES,0);
    trk[1].p[P_LEVEL]=100;trk[1].p[P_DLY]=trk[1].p[P_CHOR]=trk[1].p[P_REV]=0;
    trk[1].p[P_SSEND]=0;trk[1].p[P_DRY]=127;
    web_shimmer_set(6,110);web_shimmer_set(10,2);web_shimmer_set(12,1);
    trk_note_on(&trk[1],55,100);
    blocks(1000);
    assert(shm_live.configured&&shm_live_b.configured);
    assert(shm_live.bank.shift==0&&shm_live_b.bank.shift==2);
    assert(energy(send_s)>0&&energy(shm_send_b)>0&&web_shimmer_state()==1);
    unsigned wp=shm_live_b.bank.wp;
    web_shimmer_set(1,1);blocks(100);
    assert(shm_live.bank.shift==1&&shm_live_b.bank.shift==2);
    assert(shm_live_b.bank.wp==(wp+100*CTL/2)%SHM_RING);
    trk[0].p[P_MUTE]=1;blocks(64);
    assert(energy(send_s)==0&&energy(shm_send_b)>0);
    web_shimmer_set(12,0);blocks(64);
    assert(shm_weight_b[1]==0&&energy(shm_send_b)==0&&energy(send_s)>0);
    assert(shm_live_b.configured); /* old B history still decays */
    web_shimmer_set(12,1);blocks(64);
    assert(shm_weight_b[1]==32768&&energy(shm_send_b)>0);
    trk[0].p[P_MUTE]=0;
    trk[1].p[P_SPRD]=80;
    perf_solo=1;blocks(64);
    assert(energy(send_s)>0&&energy(shm_send_b)==0);
    perf_solo=2;blocks(64);
    assert(energy(send_s)==0&&energy(shm_send_b)>0);
    perf_solo=0;
    perf_latched=PF_BIT(PF_RTHR)|PF_BIT(PF_ETHR);blocks(64);
    assert(energy(shm_send_b)>0&&energy(send_r)>0&&energy(send_d)>0);
    perf_latched=0;
    web_shimmer_set(4,0);blocks(100);
    assert(!shm_live.configured&&!shm_live_b.configured&&shm_delay_w==32768);
    web_shimmer_set(4,104);blocks(100);
    assert(shm_live_b.configured);
    song.g[G_RTYPE]=3;blocks(80);
    assert(!shm_live.configured&&!shm_live_b.configured&&energy(shm_send_b)==0);
    song.g[G_RTYPE]=2;blocks(100);
    assert(shm_live_b.configured);
    assert(!project_save_as(0,"DUAL TEST"));
    assert(hp_project_load(0));blocks(1);
    assert(!shm_reset_pending&&shm_live.bank.wp<=CTL/2&&shm_live_b.bank.wp<=CTL/2);
    project_init_runtime();blocks(1);
    assert(!shm_reset_pending&&shm_live_b.bank.wp<=CTL/2);
    assert(!shm_live.source_over&&!shm_live_b.source_over);
    assert(!shm_live.ring_clips&&!shm_live_b.ring_clips&&!shm_live.bank.clips&&!shm_live_b.bank.clips);
    puts("DUAL runtime: A/B sends, independent SHIFT, reassignment, MUTE/SOLO, SPREAD, THROW, FEED, STASIS, LOAD and INIT pass");
}
