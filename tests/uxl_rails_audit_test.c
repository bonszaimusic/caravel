/* SPDX-License-Identifier: GPL-3.0-only */
/* Real 240x240 Web firmware, PLAY page audit for the track rails: ink in x0..7 and x232..239, y68..196 per page.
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
#define CARAVEL_TRACK_RAILS 1
#include "../web/emu/felucca_web.c"
#include <assert.h>
#include <stdio.h>
static unsigned ink(unsigned x0,unsigned x1)
{
    unsigned n=0;
    for(unsigned y=UXL_B_RAIL_Y0;y<=UXL_B_RAIL_Y1;y++)for(unsigned x=x0;x<=x1;x++){
        uint16_t c=web_screen()[y*240u+x];
        n+=c!=__builtin_bswap16(T_BG)&&c!=__builtin_bswap16(T_LINE);
    }
    return n;
}
static void ctx(void)
{
    ui.home=ui.menu=ui.confirm=ui.layer=0;ui.msg_t=ui.help_t=0;
    uxl.play=1;uxl.inter=uxl.hot_t=uxl.pv=uxl.cap_view=uxl.lvl=0;
    fm1_in.buttons=0;fm1_in.notes=0;pl_committed.profile=PL_FULL;song.sel=0;
}
static void dumpf(const char *dir,const char *n){char f[300];snprintf(f,sizeof f,"%s/%s.ppm",dir,n);FILE*o=fopen(f,"wb");fputs("P6\n240 240\n255\n",o);const uint16_t*q=web_screen();for(int i=0;i<57600;i++){uint16_t c=__builtin_bswap16(q[i]);fputc(((c>>11)&31)*255/31,o);fputc(((c>>5)&63)*255/63,o);fputc((c&31)*255/31,o);}fclose(o);}
int main(int argc,char **argv)
{
    setvbuf(stdout,0,_IONBF,0);
    web_nor_erase();web_boot();for(unsigned k=0;k<1200;k++)web_render(44);
    seq_stop();project_init_runtime();memset(&uxl,0,sizeof uxl);hp_el1.on=0;
    static const char *const AN[]={"SPACE","HARM","SHAPE","MOVE","SOUND","MIX","ARP","SEQ","SAVE"};
    unsigned bad=0,total=0;
    for(unsigned mode=FX_DELAY;mode<=FX_STASIS;mode++)
    for(unsigned a=0;a<UXL_N;a++){
        for(unsigned pos=0;pos<uxl_view_ng(a);pos++){
            if(a!=UXL_SPACE&&mode==FX_STASIS)continue;
            ctx();song.g[G_RTYPE]=(int16_t)mode;uxl.area=(uint8_t)a;
            uint32_t g=uxl_view_at(a,pos);uxl_group_set(a,g);
            ui.force=1;uxl_draw_play();lcd_sync();ui.force=1;uxl_draw_play();lcd_sync();
            if(argc>1){char nm[40];snprintf(nm,sizeof nm,"%s_%s_g%u",AN[a],mode==FX_DELAY?"d":"s",(unsigned)g);dumpf(argv[1],nm);}
            unsigned l=ink(0,7),r=ink(232,239);total++;
            int vis=uxl_rails_page();
            if(!vis){printf("%-5s %-3s g%-2u %-12s frame %-2u hidden (shared compact body)\n",AN[a],mode==FX_DELAY?"DLY":"STS",(unsigned)g,uxl_strip_play_name(a,g,1),(unsigned)uxl_chorus_frame_on);continue;}
            if(l||r)bad++;
            printf("%-5s %-3s g%-2u %-12s frame %-2u L=%-4u R=%-4u%s\n",AN[a],mode==FX_DELAY?"DLY":"STS",(unsigned)g,uxl_strip_play_name(a,g,1),(unsigned)uxl_chorus_frame_on,l,r,(l||r)?"  <-- conflict":"");
        }
    }
    /* SOUND: every engine catalogue (1..3 pages), all four tracks */
    for(unsigned ti=0;ti<NTRK;ti++)for(unsigned e=0;e<NENGINES;e++){
        for(unsigned pos=0;;pos++){
            ctx();song.sel=(uint8_t)ti;trk[ti].eng_req=(uint8_t)e;uxl.area=UXL_SOUND;
            if(pos>=uxl_view_ng(UXL_SOUND))break;
            uint32_t g=uxl_view_at(UXL_SOUND,pos);uxl_group_set(UXL_SOUND,g);
            ui.force=1;uxl_draw_play();lcd_sync();ui.force=1;uxl_draw_play();lcd_sync();
            unsigned l=ink(0,7),r=ink(232,239);total++;
            if(uxl_rails_page()&&(l||r)){bad++;printf("SOUND track %u engine %u pos %u  L=%u R=%u  <-- conflict\n",ti,e,pos,l,r);}
        }
    }
    for(unsigned t=0;t<NTRK;t++)trk[t].eng_req=trk[t].engine;
    /* BUILD: the shared compact bodies are drawn with the same inset and lanes */
    {
        static const char *const BN[]={"ENV","LFO","LFO SYNC","LFO2","LFO2 SYNC","LFO DEST","LFO SOURCE","MOD"};
        for(unsigned i=0;i<sizeof BN/sizeof *BN;i++){
            unsigned pg=NPAGES;
            for(unsigned q=0;q<NPAGES;q++)if(str_eq(PAGES[q].title,BN[i])){pg=q;break;}
            if(pg==NPAGES){printf("BUILD %-10s page not found\n",BN[i]);continue;}
            ui.home=ui.menu=ui.confirm=ui.layer=0;ui.msg_t=ui.help_t=0;uxl.play=0;uxl.inter=0;uxl.lvl=uxl.cap_view=uxl.pv=0;
            fm1_in.buttons=0;fm1_in.notes=0;ui.page=(uint8_t)pg;
            if(!uxl_ring_page()){printf("BUILD %-10s not a ring/compact page here\n",BN[i]);continue;}
            ui.force=1;uxl_ring_build();lcd_sync();ui.force=1;uxl_ring_build();lcd_sync();
            unsigned l=ink(0,7),r=ink(232,239);total++;
            int vis=uxl_rails_page();
            printf("BUILD %-10s frame %-2u %s L=%u R=%u%s\n",BN[i],(unsigned)uxl_chorus_frame_on,vis?"rails":"NO RAILS",l,r,(vis&&(l||r))?"  <-- conflict":"");
            if(!vis||l||r)bad++;
        }
    }
    /* BUILD: every page through the normal draw path; a page that carries lanes must keep the columns free */
    {
        unsigned ringp=0,other=0,cl=0,co=0;
        for(unsigned q=0;q<NPAGES;q++){
            ui.home=ui.menu=ui.confirm=ui.layer=0;ui.msg_t=ui.help_t=0;uxl.play=0;uxl.inter=0;uxl.lvl=uxl.cap_view=uxl.pv=0;
            fm1_in.buttons=0;fm1_in.notes=0;ui.page=(uint8_t)q;
            int ring=uxl_ring_page();
            ui.force=1;ui_draw();lcd_sync();ui.force=1;ui_draw();lcd_sync();
            if(argc>1){char nm[40];snprintf(nm,sizeof nm,"BUILD_%02u",q);dumpf(argv[1],nm);}
            unsigned l=ink(0,7),r=ink(232,239);
            int lane=web_screen()[100*240+1]==__builtin_bswap16(T_LINE);
            printf("CENSUS page %-3u %-14s %s frame %-2u L=%-4u R=%-4u %s\n",q,PAGES[q].title,ring?"ring ":"other",(unsigned)uxl_chorus_frame_on,l,r,lane?"lanes":"-");
            if(ring)ringp++;else other++;
            if(l||r){if(ring)cl++;else co++;}
            if(lane&&(l||r)){bad++;printf("CONFLICT BUILD page %u %s\n",q,PAGES[q].title);}
        }
        printf("CENSUS pages %u: ring %u (%u with ink in rail columns), other %u (%u with ink)\n",NPAGES,ringp,cl,other,co);
    }
    printf("pages %u, with ink in the rail columns: %u\n",total,bad);
    return bad!=0;
    return 0;
}
