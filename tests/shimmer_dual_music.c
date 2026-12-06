/* SPDX-License-Identifier: GPL-3.0-only */
/* Musical DUAL SHIMMER audition using the real Caravel emulator core. */
#include <assert.h>
#include "../web/emu/felucca_web.c"

typedef struct {
    unsigned engine, preset, level, rev, shm, spread, gap, gate;
    uint8_t a[4], b[4];
} part_t;

static const part_t songs[3][4] = {
    {
        {ENGI_ENSEMBLE,0,80,32,110,67,16,13,{54,61,64,69},{50,57,61,66}},
        {ENGI_SEM,0,71,23,107,0,16,9,{66,69,73,0},{64,66,69,0}},
        {ENGI_HADES,0,76,26,120,0,16,12,{42,54,0,0},{38,50,0,0}},
        {ENGI_DRONE,0,70,22,112,0,16,14,{54,0,0,0},{50,0,0,0}},
    },{
        {ENGI_ENSEMBLE,0,82,33,78,66,16,12,{48,55,60,64},{45,52,57,60}},
        {ENGI_SEM,0,76,30,78,32,16,10,{60,67,72,0},{57,64,69,0}},
        {ENGI_SEM,0,65,27,125,49,8,6,{67,72,0,0},{64,69,0,0}},
        {0,8,65,25,124,0,8,2,{72,0,0,0},{69,0,0,0}},
    },{
        {ENGI_SEM,0,65,32,121,45,16,10,{57,62,65,0},{56,59,64,0}},
        {0,8,63,22,122,0,8,2,{69,0,0,0},{67,0,0,0}},
        {ENGI_HADES,0,80,29,96,0,16,11,{38,50,0,0},{40,52,0,0}},
        {ENGI_DRONE,0,78,25,96,0,16,14,{50,0,0,0},{52,0,0,0}},
    }
};
static const uint8_t tones[]={100,112,77}, blooms[]={70,68,62}, feeds[]={115,111,116};
static const uint8_t shift_a[]={0,0,1,2}, shift_b[]={2,1,2,2};

static void sound(track_t *track, const part_t *d)
{
    host_preset(track,d->engine,d->preset);
    track->p[P_VOICE]=V_POLY;
    track->p[P_LEVEL]=d->level;
    track->p[P_REV]=d->rev;
    track->p[P_DRY]=127;
    track->p[P_SPRD]=d->spread;
    track->p[P_DLY]=track->p[P_CHOR]=track->p[P_SSEND]=track->p[P_DIST]=0;
    track->p[P_ITYPE]=0;
    track->p[P_MUTE]=0;
}
static void configure(unsigned arrangement, unsigned variant, unsigned bus)
{
    const unsigned scene=arrangement<3?arrangement:2;
    project_init_runtime();
    song.g[G_RTYPE]=2;
    song.g[G_BPM]=(int16_t[]){71,83,56}[scene];
    song.g[G_RSIZE]=112;
    song.g[G_RDAMP]=scene==2?77:54;
    song.g[G_DMIX]=0;
    shm_ctl.on=variant!=0&&bus!=2;
    shm_ctl.shift=shift_a[arrangement];
    shm_shift_b=shift_b[arrangement];
    shm_ctl.tone=tones[scene];
    shm_ctl.bloom=blooms[scene];
    shm_ctl.feed=feeds[scene];
    shm_ctl.intensity_db=3;

    for(unsigned p=0;p<NTRK;p++){
        track_t *t=&trk[p];
        const part_t *d=&songs[scene][p];
        shm_route_b[p]=variant>=2&&p>=2;
        sound(t,d);
        t->p[P_PAN]=(int16_t[]){0,24,-13,-31}[p];
        t->p[P_SLEN]=32;
        t->p[P_SDIV]=1;
        t->p[P_SGATE]=104;
        if(bus==1)t->p[P_DRY]=0;
        if(bus==2)t->p[P_REV]=0;
        shm_ctl.send[p]=(variant==3&&p>=2)||(variant==4&&p<2)?0:d->shm;
        memset(t->step,0,sizeof t->step);
        for(unsigned k=0;k<32;k++) {
            unsigned at=k%d->gap,offset=p==3?3:0;
            const uint8_t *notes=k<16?d->a:d->b;
            unsigned n=0;
            while(n<4&&notes[n])n++;
            put_step(t,k,at==offset?n:0,notes,
                at==offset?ST_NOTE:at>offset&&at<offset+d->gate?ST_TIE:ST_REST,0);
            if(at==offset)t->step[k].vel=p==3?78:88;
        }
    }
}

static void metrics(const char *path,unsigned frames,unsigned peak,unsigned clip)
{
    printf("%s frames=%u peak=%u prelimit=%u lim=%llu/%llu clips=%u source=%u ring=%u feed_knee=%u room_knee=%u B_source=%u B_ring=%u B_feed_knee=%u B_room_knee=%u shared=%u\n",
        path,frames,peak,shm_prelim_peak,(unsigned long long)shm_lim_samples,(unsigned long long)shm_master_samples,
        clip,shm_live.source_over,shm_live.ring_clips+shm_live.bank.clips,shm_live.feed_knees,shm_live.room_knees, shm_live_b.source_over, shm_live_b.ring_clips+shm_live_b.bank.clips,shm_live_b.feed_knees,shm_live_b.room_knees,shm_sum_knees);
    assert(!clip&&!shm_live.source_over&&!shm_live.ring_clips&&!shm_live.bank.clips);
    assert(!shm_live_b.source_over&&!shm_live_b.ring_clips&&!shm_live_b.bank.clips);
}
static void render(const char *path)
{
    FILE *w=fopen(path,"wb");
    assert(w);
    unsigned frames=26u*44100u/128u*128u,peak=0,clip=0;
    wav_hdr(w,frames);
    seq_start();
    for(unsigned at=0;at<frames;at+=128){
        if(at==18u*44100u/128u*128u)seq_stop();
        web_render(128);
        for(unsigned i=0;i<128;i++){
            int32_t l=(int32_t)(out_l[i]*32768.0f),r=(int32_t)(out_r[i]*32768.0f);
            unsigned a=(unsigned)(abs(l)>abs(r)?abs(l):abs(r));
            if(a>peak)peak=a;
            clip+=l< -32768||l>32767||r< -32768||r>32767;
            wav_put(w,l,r);
        }
    }
    assert(!fclose(w));
    metrics(path,frames,peak,clip);
}

int main(int argc,char **argv)
{
    assert(argc==3||argc==5||argc==6);
    web_nor_erase();
    web_master(590);
    web_boot();
    for(unsigned i=0;i<600;i++) web_render(44);
    shm_lim_samples=shm_master_samples=shm_prelim_peak=0;
    if(argc==3){
        const char *const names[]={"ECLIPSE","CONSTELLATI","HADAL"};
        assert(!strcmp(argv[1],"projects"));
        for(unsigned i=0;i<3;i++){
            configure(i,2,0);
            assert(!project_save_as(i,names[i]));
        }
        FILE *f=fopen(argv[2],"wb");
        assert(f&&fwrite(nor,sizeof nor,1,f)==1&&!fclose(f));
        for(unsigned i=0;i<3;i++){
            assert(hp_project_load(i));
            assert(!strcmp(proj_name,names[i]));
        }
    }else{
        unsigned scene=(unsigned)atoi(argv[1]),mode=(unsigned)atoi(argv[2]),bus=(unsigned)atoi(argv[3]);
        assert(scene<=3&&mode<=4&&bus<=2);
        configure(scene,mode,bus);
        if(argc==6) {
            int db=atoi(argv[5]);
            assert(db>=0&&db<=SHM_INTENSITY_MAX_DB);
            shm_ctl.intensity_db=(uint8_t)db;
        }
        render(argv[4]);
    }
}
