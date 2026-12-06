/* SPDX-License-Identifier: GPL-3.0-only */
/* Real 240x240 Web firmware, before/after frames of the track rails (build with -DCARAVEL_TRACK_RAILS=0 or 1; argv[1] = output directory, argv[2] = file prefix).
 * Existing shared-body/BUILD and SHIMMER-on probes remain unchanged.
 * Optional argv[1]: directory (already exists) for unscaled PPM LCD frames. */
#define FELUCCA_HOME_PERF 1
#define FELUCCA_PERF_HW 1
#define FELUCCA_PAIR_MORPH 1
#define FELUCCA_CPU2 0
#define CARAVEL_ACTION_BANKS 1
#define FELUCCA_RANDOM_MORPH 1
#define CARAVEL_SLIM 1
#define CARAVEL_STASIS_EXPAND 1
#define CARAVEL_REVERB_MINIMAL 1
#define CARAVEL_STASIS2 1
#define CARAVEL_FORMAT2 1
#define CARAVEL_UX_CAPTURE 1
#define CARAVEL_STASIS_SCOPE_V6 1
#define CARAVEL_UX_BUILD_FX_PLAY_STYLE 1
#define CARAVEL_UX_LAYERS 1
#define CARAVEL_UX_EVOLVE 1
#define CARAVEL_ELASTIC_P1 1
#define CARAVEL_ELASTIC_PLAYABLE 1
#define CARAVEL_UX_SHARED_PAGES 1
#define CARAVEL_FX_ARCH_V2 1
#define CARAVEL_SHIMMER_OFF 1
#include "../web/emu/felucca_web.c"
#include <assert.h>
#include <stdio.h>
static void ctx(void)
{
    ui.home=ui.menu=ui.confirm=ui.layer=0;ui.msg_t=ui.help_t=0;
    uxl.play=1;uxl.inter=uxl.hot_t=uxl.pv=uxl.cap_view=uxl.lvl=0;
    fm1_in.buttons=0;fm1_in.notes=0;pl_committed.profile=PL_FULL;song.sel=0;
}
static void dumpf(const char *dir,const char *pre,const char *n)
{
    char f[400];snprintf(f,sizeof f,"%s/%s_%s.ppm",dir,pre,n);
    FILE *o=fopen(f,"wb");assert(o);fputs("P6\n240 240\n255\n",o);
    const uint16_t *q=web_screen();
    for(int i=0;i<57600;i++){uint16_t c=__builtin_bswap16(q[i]);fputc(((c>>11)&31)*255/31,o);fputc(((c>>5)&63)*255/63,o);fputc((c&31)*255/31,o);}
    assert(!fclose(o));
}
static void full(void){ui.force=1;uxl_draw_play();lcd_sync();ui.force=1;uxl_draw_play();lcd_sync();}
#if CARAVEL_TRACK_RAILS
static void tick(unsigned n){for(unsigned k=0;k<n;k++){fm1_ms+=64;ui.force=0;uxl_draw_play();lcd_sync();}}
#else
static void tick(unsigned n){(void)n;}
#endif
static void notes_off(void){for(unsigned t=0;t<NTRK;t++)for(unsigned n=0;n<128;n++)if(t==0||t==1||t==2||t==3)trk_note_off(&trk[t],n);}
int main(int argc,char **argv)
{
    const char *dir=argc>1?argv[1]:".",*pre=argc>2?argv[2]:"s";
    web_nor_erase();web_boot();for(unsigned k=0;k<1200;k++)web_render(44);
    seq_stop();project_init_runtime();memset(&uxl,0,sizeof uxl);hp_el1.on=0;
    if(argc>3&&!strcmp(argv[3],"palettes")){                      /* every palette and style: SPACE SENDS and a ring page, four tracks held */
        static const struct{const char *n;unsigned area;}PP[]={{"space-sends",UXL_SPACE},{"harm-ring",UXL_HARM}};
        for(unsigned st=ST_FLAT;st<=ST_LINE;st++)for(unsigned pal=0;pal<NPALETTES;pal++)for(unsigned q=0;q<2;q++){
            ux.style=(uint8_t)st;palette_set(pal);
            for(unsigned t=0;t<NTRK;t++){trk[t].p[P_MUTE]=0;trk[t].eng_req=trk[t].engine;}
            ctx();song.g[G_RTYPE]=FX_DELAY;uxl.area=(uint8_t)PP[q].area;uxl_group_set(PP[q].area,uxl_view_at(PP[q].area,0));
            notes_off();fm1_ms=1000;
#if CARAVEL_TRACK_RAILS
            memset(&uxl_rail,0,sizeof uxl_rail);memset((void*)trk_act_mark,0,sizeof trk_act_mark);uxl_rail.last_ms=1000;
#endif
            full();
            trk_note_on(&trk[0],36,100);trk_note_on(&trk[1],55,100);trk_note_on(&trk[2],72,100);trk_note_on(&trk[3],96,100);tick(5);
            char nm[64];snprintf(nm,sizeof nm,"s%u_p%u_%s_4tracks",st,pal,PP[q].n);dumpf(dir,pre,nm);
            notes_off();tick(8);
        }
        printf("palette frames written to %s (%s)\n",dir,pre);
        return 0;
    }
    palette_set(2);ux.style=ST_FLAT;               /* AMBER, FLAT */
    static const struct{const char *n;unsigned area,pos;}PG[]={{"space-sends",UXL_SPACE,0},{"harm-ring",UXL_HARM,0},{"sound-ring",UXL_SOUND,0}};
    for(unsigned p=0;p<3;p++){
        for(unsigned t=0;t<NTRK;t++){trk[t].p[P_MUTE]=0;trk[t].eng_req=trk[t].engine;}
        ctx();song.g[G_RTYPE]=FX_DELAY;uxl.area=(uint8_t)PG[p].area;
        uxl_group_set(PG[p].area,uxl_view_at(PG[p].area,PG[p].pos));
        char nm[64];
        notes_off();fm1_ms=1000;
#if CARAVEL_TRACK_RAILS
        memset(&uxl_rail,0,sizeof uxl_rail);memset((void*)trk_act_mark,0,sizeof trk_act_mark);uxl_rail.last_ms=1000;
#endif
        full();snprintf(nm,sizeof nm,"%s_1idle",PG[p].n);dumpf(dir,pre,nm);
        /* one note held on T1 (bright impulse first, then breathing) */
        trk_note_on(&trk[0],60,100);full();tick(2);snprintf(nm,sizeof nm,"%s_2note",PG[p].n);dumpf(dir,pre,nm);
        notes_off();tick(8);
        /* a chord on T1: the latest accepted pitch is shown, one point */
        trk_note_on(&trk[0],48,100);trk_note_on(&trk[0],52,100);trk_note_on(&trk[0],55,100);trk_note_on(&trk[0],64,100);tick(3);snprintf(nm,sizeof nm,"%s_3chord",PG[p].n);dumpf(dir,pre,nm);
        notes_off();tick(8);
        /* all four tracks at once, low to high, held */
        trk_note_on(&trk[0],36,100);trk_note_on(&trk[1],55,100);trk_note_on(&trk[2],72,100);trk_note_on(&trk[3],96,100);tick(5);snprintf(nm,sizeof nm,"%s_4tracks",PG[p].n);dumpf(dir,pre,nm);
        notes_off();tick(8);
    }
    printf("frames written to %s (%s)\n",dir,pre);
    return 0;
}
