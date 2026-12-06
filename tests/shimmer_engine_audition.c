/* SPDX-License-Identifier: GPL-3.0-only */
/* Real native mixer and engines, one clean process per WAV. */
#define main hostsim_main
#include "hostsim.c"
#undef main
#include <assert.h>
int main(int argc,char **argv)
{
    static const unsigned engs[]={0,ENGI_SEM,ENGI_HADES,ENGI_DRONE,ENGI_ENSEMBLE};
    static const unsigned notes[]={48,55,58,51,60,55,62,58};
    if(argc!=4&&argc!=5){fprintf(stderr,"usage: %s OUT.wav ENGINE(0..4) MODE(0 reference,1 zero-send,2 up,3 fifth,4 dark,5 feed-zero,6 stress,7 matched stress reference,8 stress zero-send,9 stress feed-zero,10 music Hall,11 music A,12 music A/B) [STRESS TRACKS]\n",argv[0]);return 2;}
    unsigned e=(unsigned)atoi(argv[2]),m=(unsigned)atoi(argv[3]),stress=m>=6&&m<=9,music=m>=10,parts=stress?(argc==5?(unsigned)atoi(argv[4]):NTRK):music?NTRK:1;
    if(e>=5||m>12||parts<1||parts>NTRK)return 2;
#if !CARAVEL_SHIMMER_DUAL
    if(m==12)return 2;
#endif
#if !defined(CARAVEL_SHIMMER_PROBE) || !CARAVEL_SHIMMER_PROBE
    if(m&&m!=7&&m!=10)return 2;
#endif
    host_tracks_init();
    song.g[G_RTYPE]=2;
    song.master_q12=stress?4096:1200;
    for(unsigned p=0;p<parts;p++){
        track_t *t=&trk[p];
        host_preset(t,engs[(e+p)%5],0);
        t->p[P_VOICE]=V_POLY;
        t->p[P_LEVEL]=stress?110:music?65:80;
        t->p[P_DLY]=stress?70:0;t->p[P_CHOR]=0;t->p[P_REV]=stress?100:40;t->p[P_DIST]=0;
        if(stress||music)t->p[P_SPRD]=p&1?90:0;
#if CARAVEL_STASIS2
        t->p[P_SSEND]=stress?60:0;t->p[P_DRY]=127;
#endif
#if defined(CARAVEL_SHIMMER_PROBE) && CARAVEL_SHIMMER_PROBE
        shm_ctl.send[p]=m==7||m==8||m==10?0:stress?127:m>=2?100:0;
#if CARAVEL_SHIMMER_DUAL
        if(m==12)shm_route_b[p]=p&1;
#endif
#endif
    }
#if defined(CARAVEL_SHIMMER_PROBE) && CARAVEL_SHIMMER_PROBE
    shm_ctl.on=m!=0&&m!=7&&m!=10;shm_ctl.shift=m>=2&&m<=4?m-2:0;
    if(m==5||m==9)shm_ctl.feed=0;
    if(m==5||m==6||m==8||m==9)shm_ctl.intensity_db=SHM_INTENSITY_MAX_DB;
    if(m==6){shm_ctl.feed=127;shm_ctl.bloom=100;}
    if(music){shm_ctl.feed=100;shm_ctl.bloom=65;shm_ctl.tone=90;}
#if CARAVEL_SHIMMER_DUAL
    int dual_stress=m==6&&getenv("SHIMMER_TEST_DUAL")!=0;
    if(dual_stress)for(unsigned p=0;p<parts;p++)shm_route_b[p]=p&1;
    unsigned overlap_blocks=0;
    uint64_t overlap_time=0,overlap_max=0;
#endif
#endif
    FILE *w=fopen(argv[1],"wb");if(!w)return 2;
    uint32_t frames=(FS*20u/CTL)*CTL,peak=0,overs=0,voices_peak=0;
    uint64_t elapsed=0,maxblock=0;
    wav_hdr(w,frames);
    for(uint32_t at=0;at<frames;at+=CTL){
        int32_t o[2*CTL];
        unsigned sec=at/FS;
        if(stress){
            song.g[G_RTYPE]=sec>=5&&sec<7?3:2;
            trk[0].p[P_MUTE]=sec==3;
            perf_solo=sec==4?1:0;
            perf_latched=sec==8?PF_BIT(PF_RTHR)|PF_BIT(PF_ETHR):0;
        }
#if defined(CARAVEL_SHIMMER_PROBE) && CARAVEL_SHIMMER_PROBE
        if(m==6){
            shm_ctl.tone=(at/CTL)%128;
            shm_ctl.bloom=sec%4==3?65:100;
            if(sec>=13&&sec<15)shm_ctl.feed=0;
            else shm_ctl.feed=127;
            for(unsigned p=0;p<parts;p++) shm_ctl.send[p]=sec==16&&p==0?0:127;
            shm_ctl.shift=(sec/2)%3;
#if CARAVEL_SHIMMER_DUAL
            if(dual_stress){shm_shift_b=(sec/3+2)%3;shm_route_b[0]=(sec/2)&1;}
#endif
            shm_ctl.on=sec<9||sec>=11;
            if(at/CTL==(FS*12u)/CTL)shm_reset_pending=1;
        }
#endif
        unsigned events=stress?24:music?6:8;
        for(unsigned k=0;k<events;k++){
            uint32_t on=((FS/8u+k*(music?FS*2u:FS/2u))/CTL)*CTL;
            uint32_t off=((FS/8u+k*(music?FS*2u:FS/2u)+(music?FS*3u/2u:FS/3u))/CTL)*CTL;
            for(unsigned p=0;p<parts;p++){
                track_t*t=&trk[p];unsigned note=notes[(k+p)%8]+(p&1?12:0);
                if(at==on){trk_note_on(t,note,90);if((e+p)%5!=3)trk_note_on(t,note+7,75);}
                if(at==off){trk_note_off(t,note);if((e+p)%5!=3)trk_note_off(t,note+7);}
            }
        }
#if CARAVEL_SHIMMER_DUAL
        unsigned search_a=shm_live.bank.search_count,search_b=shm_live_b.bank.search_count;
#endif
        uint64_t start=now_ns();mix_block(o,CTL);uint64_t dt=now_ns()-start;
        elapsed+=dt;if(dt>maxblock)maxblock=dt;
#if CARAVEL_SHIMMER_DUAL
        if(shm_dual_has_tail(&shm_live)&&shm_dual_has_tail(&shm_live_b)&&
           search_a!=shm_live.bank.search_count&&search_b!=shm_live_b.bank.search_count){
            overlap_blocks++;
            overlap_time+=dt;
            if(dt>overlap_max)overlap_max=dt;
        }
#endif
        unsigned voices=busy_now();
        if(voices>voices_peak)voices_peak=voices;
#if defined(CARAVEL_SHIMMER_PROBE) && CARAVEL_SHIMMER_PROBE
        if(m==6){
            if(sec>=5&&sec<7)assert(!shm_live.configured);
            if(sec==10)assert(!shm_live.configured&&shm_delay_w==32768);
            assert(!shm_reset_pending);
#if CARAVEL_SHIMMER_DUAL
            if(sec>=5&&sec<7)assert(!shm_live_b.configured);
            if(sec==10)assert(!shm_live_b.configured);
#endif
        }
#endif
        for(unsigned i=0;i<2*CTL;i++){
            int64_t x=o[i];uint32_t a=(uint32_t)(x<0?-x:x);if(a>peak)peak=a;
            if(x>32767||x<-32768)overs++;
        }
        for(unsigned i=0;i<CTL;i++)wav_put(w,o[2*i],o[2*i+1]);
    }
    if(fclose(w))return 2;
    printf("engine=%s mode=%u tracks=%u voices_peak=%u peak=%u PCM_overs=%u mean_block_ns=%llu max_block_ns=%llu",ENGINES[engs[e]]->name,m,parts,voices_peak,peak,overs,(unsigned long long)(elapsed/(frames/CTL)),(unsigned long long)maxblock);
#if defined(CARAVEL_SHIMMER_PROBE) && CARAVEL_SHIMMER_PROBE
    unsigned clips=shm_live.ring_clips+shm_live.bank.clips;
    printf(" pre_limiter_peak=%u limiter_samples=%llu master_samples=%llu source_over=%u feed_knees=%u room_knees=%u ring_clips=%u",shm_prelim_peak,(unsigned long long)shm_lim_samples,(unsigned long long)shm_master_samples,shm_live.source_over,shm_live.feed_knees,shm_live.room_knees,clips);
    if(clips||shm_live.source_over){puts("");return 1;}
#if CARAVEL_SHIMMER_DUAL
    unsigned clips_b=shm_live_b.ring_clips+shm_live_b.bank.clips;
    printf(" B_source_over=%u B_feed_knees=%u B_room_knees=%u B_ring_clips=%u shared_knees=%u",shm_live_b.source_over,shm_live_b.feed_knees,shm_live_b.room_knees,clips_b,shm_sum_knees);
    printf(" search_overlap_blocks=%u overlap_mean_ns=%llu overlap_max_ns=%llu",overlap_blocks,
           (unsigned long long)(overlap_blocks?overlap_time/overlap_blocks:0),(unsigned long long)overlap_max);
    if(clips_b||shm_live_b.source_over){puts("");return 1;}
#endif
#endif
    puts("");
    if(overs||!peak){remove(argv[1]);return 1;}return 0;
}
