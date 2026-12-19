/* SPDX-License-Identifier: GPL-3.0-only */
/* Real 240x240 Web firmware, LFO LIVE design variants (prototype generator, not a test): argv[1] = output directory.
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
/* Package 2 painters (ui_play_cols.h): every palette, every painter state. Checks that the rail lanes
 * (x0..7, x232..239) carry no ink, that each painter draws something, and that the BUILD tag and the HOLD
 * chip are told apart from the track and global colours (plain palettes: the text colour, black ink). */
static uint16_t px(unsigned x,unsigned y){return __builtin_bswap16(web_screen()[y*240u+x]);}
static unsigned ink_outside(uint16_t bg,unsigned y0,unsigned y1,unsigned *total)
{
    unsigned lanes=0,n=0;
    for(unsigned y=y0;y<y1;y++)for(unsigned x=0;x<240u;x++){
        if(px(x,y)==bg)continue;
        n++;if(x<8u||x>231u)lanes++;
    }
    *total=n;return lanes;
}
/* HOLD over the button's chip stands whole (2.3.0 cut its two lowest rows): the word drawn alone must be found, pixel
 * for pixel, above the chip of the key row (row y 68, chip from y 82) */
static int hold_whole(void)
{
    static uint16_t ref[AF_M_CAP_H][39];
    uint16_t word[14][39];
    for(unsigned y=0;y<14u;y++)for(unsigned x=0;x<39u;x++)word[y][x]=px(8u+x,68u+y);
    cv_begin(240,120,T_BG);cv_bg=T_BG;
    cv_text_on(28-(int)(text_w(&AF_M,"HOLD")+1)/2,40-AF_M_CAP_Y,&AF_M,"HOLD",T_TEXT,T_BG);
    cv_blit(0,0);lcd_sync();
    for(unsigned y=0;y<AF_M_CAP_H;y++)for(unsigned x=0;x<39u;x++)ref[y][x]=px(8u+x,40u+y);
    for(unsigned d=0;d+AF_M_CAP_H<=14u;d++)if(!memcmp(word[d],ref,sizeof ref))return 1;
    return 0;
}
typedef void (*paint_fn)(int variant);
static void pt_loop(int v)
{
    static const uint8_t pos[6]={10,60,130,200,240,250},row[6]={3,7,11,2,9,14};
    uxl_pc_loop_t l={v==2?"FULL":"2 BARS",6,2,v==1?255:100,v==2,pos,row};
    uxl_pc_head("SOUND",30,0,3);uxl_pc_loop(48,&l);
}
static void pt_rail(int v)
{
    for(int k=0;k<4;k++)uxl_pc_rail(36+k*56,60,52,(unsigned)(v==0?0:v==1?127:k*40),v==3?64:-1,T_THEME);
}
static void pt_hold(int v)
{
    static const char *const verb[5]={0,"PREV","NEXT","HOLD","RST"};
    uxl_pc_hold_kb(68,"SEL",5,verb,v>=1,v==0||v==3,v==2?1:-1);
}
static void pt_header(int v)
{
    static const char *const SET[4]={"ALL","LEAN","MY 1","MY 2*"};
    uxl_pc_mode_tag(v&1);
    uxl_pc_chip(104,5,44,"2 BARS",T_ACCENT,T_ACCENT,0);        /* the capture chip where the set pills were (UI rule 7) */
    uxl_pc_set_chip(3,200,40,SET[v>>1]);                         /* the set chip of the page strip */
}
static void pt_levels(int v){uxl_pc_levels_sets(108,v);}
static void pt_build(int v)
{
    uxl_pc_mode_tag(1);uxl_pc_in_play(72,30);uxl_pc_tab_badge(23,200);
}
/* lanes: the painter lives on a rails page (y68..196 must keep the lanes free); the header row (y<28) and the LEVELS
 * screen have no rails and, like today's, reach x4 */
static const struct{const char *n;paint_fn f;int nv,lanes;}PT[]={
    {"loop",pt_loop,3,0},{"rail",pt_rail,4,1},{"hold",pt_hold,4,1},{"header",pt_header,8,0},{"levels",pt_levels,4,0},{"build",pt_build,1,0}};
int main(int argc,char **argv)
{
    const char *dir=argc>1?argv[1]:0;
    web_nor_erase();web_boot();for(unsigned k=0;k<300;k++)web_render(44);
    unsigned checked=0;
    for(unsigned pal=0;pal<UI_NPALETTES;pal++){
        palette_set(pal);ux.style=ST_FLAT;
        /* the BUILD colour differs from the track and global colours, or the palette has no hue to spare */
        if(uxl_pc_plain()) assert(uxl_pc_build()==T_TEXT);
        else assert(uxl_pc_build()!=T_ACCENT&&uxl_pc_build()!=T_THEME&&uxl_pc_build()!=T_TEXT);
        assert(!strcmp(uxl_pc_word("FREEZE"),"FRZ")&&!strcmp(uxl_pc_word("NEXT"),"NEXT"));
        for(unsigned p=0;p<sizeof PT/sizeof PT[0];p++)for(int v=0;v<PT[p].nv;v++){
            for(int hp=0;hp<2;hp++){   /* the canvas is a 120 row strip: two passes, as the real pages */
                cv_begin(240,120,T_BG);cv_bg=T_BG;cv_oy=-120*hp;uxl_y0=120*hp;
                PT[p].f(v);
                cv_oy=0;cv_blit(0,120*hp);
            }
            lcd_sync();
            unsigned tot,lanes=ink_outside(T_BG,PT[p].lanes?68:0,PT[p].lanes?197:240,&tot);
            if(!PT[p].lanes)lanes=0;
            if(lanes||!tot){fprintf(stderr,"FAIL pal %u %s v%d: lanes %u ink %u\n",pal,PT[p].n,v,lanes,tot);return 1;}
            if(dir&&pal==2u){
                char f[300];snprintf(f,sizeof f,"%s/pc_%s_%d.ppm",dir,PT[p].n,v);
                FILE *o=fopen(f,"wb");assert(o);fputs("P6\n240 240\n255\n",o);
                for(int i=0;i<57600;i++){uint16_t c=__builtin_bswap16(web_screen()[i]);
                    fputc(((c>>11)&31)*255/31,o);fputc(((c>>5)&63)*255/63,o);fputc((c&31)*255/31,o);}
                fclose(o);
            }
            if(PT[p].f==pt_hold&&!hold_whole()){fprintf(stderr,"FAIL pal %u hold v%d: HOLD is cut\n",pal,v);return 1;}
            checked++;
        }
    }
    printf("uxl_play_cols: %u renders over %u palettes, no ink in the rail lanes\n",checked,UI_NPALETTES);
    return 0;
}
