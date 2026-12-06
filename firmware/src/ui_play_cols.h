/* SPDX-License-Identifier: GPL-3.0-only */
/* Shared painters of the calm PLAY/BUILD column pages (package 2 of the redesign,
 * the 2026-12 PLAY / BUILD redesign plan). Drawn like the approved drafts of
 * tests/uxl_lfo_variants_test.c. Nothing here reads firmware state: every painter
 * takes what it shows, so the pages and the tests drive them the same way.
 * Included by ui_uxl.c after ui_space_play_b.h, so only where UXL_SPACE_PLAY_B is 1.
 * Rail lanes x0..7 and x232..239 get no ink; content is x8..231. */
#define UXL_PC_UNUSED __attribute__((unused))

/* RGB565 from 8 bit channels (canvas colours are plain RGB565) */
static UXL_PC_UNUSED uint16_t uxl_pc_rgb(unsigned r,unsigned g,unsigned b)
{
    return (uint16_t)(((r>>3)<<11)|((g>>2)<<5)|(b>>3));
}
/* GREY (ux.mono) and MONO (the key colour is the text colour) have no hue to spare:
 * the BUILD tag and the HOLD chip then use the text colour, black ink on it. */
static UXL_PC_UNUSED int uxl_pc_plain(void){return ux.mono||ux.key==ux.text;}
/* BUILD: violet, so no palette's track (cyan) or global (orange) colour is taken */
static UXL_PC_UNUSED uint16_t uxl_pc_build(void)
{
    return uxl_pc_plain()?T_TEXT:ux.light?uxl_pc_rgb(110,70,220):uxl_pc_rgb(160,120,255);
}
/* HOLD: yellow, the colour of "keep this key down" */
static UXL_PC_UNUSED uint16_t uxl_pc_hold(void)
{
    return uxl_pc_plain()?T_TEXT:ux.light?uxl_pc_rgb(170,140,0):uxl_pc_rgb(235,225,70);
}

/* a small framed chip; framed=1 adds a 1 px frame in fg, fill==T_BG draws no fill */
static UXL_PC_UNUSED void uxl_pc_chip(int x,int y,int w,const char *t,uint16_t fg,uint16_t fill,int framed)
{
    if(fill!=T_BG)cv_rrect(x,y,w,14,3,fill,T_BG);
    if(framed)cv_frame(x,y,w,14,fg);
    cv_text_on(x+(w-text_w(&AF_S,t))/2,y+CAP_IN(S,14),&AF_S,t,fg==fill?T_INK:fg,fill);
}

/* Value rail under a name: 11 px framed bar, w wide, v 0..127. neutral<0: fills from the
 * left; neutral>=0 (0..127): fills from that point, with a tick on it. */
static UXL_PC_UNUSED void uxl_pc_rail(int cx,int y,int w,unsigned v,int neutral,uint16_t c)
{
    int in=w-2,x0=cx-w/2;
    if(v>127u)v=127u;
    cv_frame(x0,y,w,11,T_MID);
    if(neutral<0){
        int f=(int)(v*(unsigned)in/127u);
        if(f)cv_rect(x0+1,y+1,f,9,c);
    } else {
        int p=(int)(v*(unsigned)in/127u),z=(int)((unsigned)neutral*(unsigned)in/127u);
        int a=p<z?p:z,b=p<z?z:p;
        if(b>a)cv_rect(x0+1+a,y+1,b-a,9,c);
        cv_rect(x0+1+z,y,1,11,T_TEXT);
    }
}

/* the page name at the left of the header row, page dots at the right (current: T_ACCENT) */
static UXL_PC_UNUSED void uxl_pc_head(const char *name,int y,unsigned page,unsigned npages)
{
    cv_text(12,y,&AF_M,name,T_TEXT);
    for(unsigned i=0;i<npages&&i<6u;i++)
        cv_rect((int)(228u-npages*10u+i*10u),y+5,5,5,i==page?T_ACCENT:T_LINE);
}

/* CAPTURE as a loop strip, y..y+22: chip "N BARS" at the left, the loop to its right.
 * pos[i] 0..255 along the loop, row[i] 0..15 (low..high). head 0..255, 255 = no playhead.
 * full: the loop is full (notes and head grey, the chip framed, not filled). */
typedef struct {
    const char *chip;
    uint8_t n,bars,head,full;
    const uint8_t *pos,*row;
} uxl_pc_loop_t;
static UXL_PC_UNUSED void uxl_pc_loop(int y,const uxl_pc_loop_t *l)
{
    uint16_t c=l->full?T_MID:T_ACCENT;
    unsigned b;
    uxl_pc_chip(12,y+4,44,l->chip,l->full?T_TEXT:T_ACCENT,l->full?T_BG:T_ACCENT,l->full);
    cv_rect(62,y,166,22,T_SURF);
    for(b=0;b<=l->bars;b++)cv_rect(62+(int)(b*165u/(l->bars?l->bars:1u)),y,1,22,T_LINE);
    for(unsigned i=0;i<l->n;i++)
        cv_rect(62+l->pos[i]*155/255,y+18-(int)(l->row[i]&15u)*14/15,10,3,c);
    if(l->head!=255u)cv_rect(62+l->head*164/255,y-2,2,26,l->full?T_MID:T_TEXT);
}

/* The mini keyboard of an action page: the HOLD chip flush left on the same row (blinking
 * while the key is not held), nw white keys (kw px pitch) from x=44. verb[i] names the
 * action on white key i (0: not an action key); black[i]: a black key between key i and i+1.
 * held: the key is down; blink_on: the chip's phase while not held; pressed: index among the
 * action keys that is down now, -1 none. Row y..y+28; hold2 is the chip's second line (the key). */
static UXL_PC_UNUSED void uxl_pc_hold_kb(int y,const char *hold2,int nw,const char *const verb[],
    const uint8_t black[],int kw,int held,int blink_on,int pressed)
{
    int lit=held||blink_on,ai=0;
    uint16_t hc=uxl_pc_hold();
    cv_rrect(8,y,32,28,4,lit?hc:T_BG,T_BG);
    if(!lit)uxl_dc_outline(8,y,32,28,hc,T_BG);
    cv_text_on(8+(32-text_w(&AF_S,"HOLD"))/2,y+2,&AF_S,"HOLD",lit?T_INK:T_TEXT,lit?hc:T_BG);
    cv_text_on(8+(32-text_w(&AF_S,hold2))/2,y+14,&AF_S,hold2,lit?T_INK:T_TEXT,lit?hc:T_BG);
    for(int i=0;i<nw;i++){
        int x=44+i*kw,w=kw-1,act=verb[i]!=0,pr=act&&held&&pressed==ai;
        uint16_t kf=act&&held?(pr?T_ACCENT:T_KEY):T_RAISE;
        cv_rrect(x,y+(pr?1:0),w,28-(pr?1:0),UXL_DC_R,kf,T_BG);
        cv_rect(x+2,y+26,w-4,2,pr?T_ACCENT:(act&&held?T_MID:T_LINE));
        if(act){
            cv_text_on(x+(w-text_w(&AF_S,verb[i]))/2,y+14+CAP_IN(S,12)+(pr?1:0),&AF_S,verb[i],
                held?T_INK:T_TEXT,kf);
            ai++;
        }
    }
    for(int i=0;i<nw-1;i++)
        if(black&&black[i]){
            int bx=44+(i+1)*kw;
            cv_rrect(bx-8,y,16,15,2,held?T_INK:T_SURF,T_BG);
            cv_frame(bx-8,y,16,15,held?T_MID:T_LINE);
        }
}

/* the set chip of the page strip: "<n> <NAME>", orange (global), filled, w wide at x,y (14 high). The set is global,
 * so no colour per set; MONO/GREY tell it from the track chips by the filled orange-or-text shape and the wording. */
static UXL_PC_UNUSED void uxl_pc_set_chip(int x,int y,int w,const char *t)
{
    cv_rrect(x,y,w,14,3,T_THEME,T_BG);
    cv_text_on(x+(w-text_w(&AF_S,t))/2,y+CAP_IN(S,14),&AF_S,t,T_INK,T_THEME);
}

/* the mode tag of the header row: PLAY (track colour) or BUILD (thick, violet) */
static UXL_PC_UNUSED void uxl_pc_mode_tag(int build)
{
    if(build){
        uint16_t bc=uxl_pc_build();
        cv_rrect(3,2,74,24,6,bc,T_BG);
        cv_frame(3,2,74,24,bc);
        cv_rect(5,4,70,1,T_TEXT);
        cv_text_on(10,2+CAP_IN(M,24),&AF_M,"BUILD",T_INK,bc);
    } else {
        cv_rrect(4,3,52,22,6,T_ACCENT,T_BG);
        cv_text_on(10,3+CAP_IN(M,22),&AF_M,"PLAY",T_INK,T_ACCENT);
    }
}

/* the "PAGES IN PLAY" card of the LEVELS screen: y..y+68, set pills 1-4 with their K keys */
static UXL_PC_UNUSED void uxl_pc_levels_sets(int y,int active)
{
    cv_rrect(4,y,232,68,8,T_SURF,T_BG);
    cv_text(12,y+3,&AF_S,"PAGES IN PLAY",T_MID);
    for(int i=0;i<4;i++){
        int cx=36+i*56;
        char n[2]={(char)('1'+i),0};
        if(i==active){
            cv_rrect(cx-23,y+23,46,24,5,T_THEME,T_SURF);
            cv_text_on(cx-text_w(&AF_M,n)/2,y+23+CAP_IN(M,24),&AF_M,n,T_INK,T_THEME);
        } else {
            cv_frame(cx-23,y+23,46,24,T_MID);
            cv_text_on(cx-text_w(&AF_M,n)/2,y+23+CAP_IN(M,24),&AF_M,n,T_TEXT,T_SURF);
        }
        uxl_b_key(cx,y+52,(unsigned)i,1);
    }
}

/* the membership marks of BUILD: the page tab's badge (x,y = tab's top left) and the chip */
static UXL_PC_UNUSED void uxl_pc_tab_badge(int x,int y)
{
    cv_rect(x,y,10,10,T_THEME);
    cv_rect(x+3,y+2,3,6,T_INK);
}
static UXL_PC_UNUSED void uxl_pc_in_play(int x,int y)
{
    uxl_pc_chip(x,y,64,"IN PLAY",T_THEME,T_BG,1);
}
/* the same chip as a button (BUILD, an editable set): filled = the page is in the set, a muted frame = it is not (OCT+ switches) */
static UXL_PC_UNUSED void uxl_pc_in_play_btn(int x,int y,int in)
{
    if(in)uxl_pc_chip(x,y,64,"IN PLAY",T_THEME,T_THEME,0);
    else uxl_pc_chip(x,y,64,"NOT IN",T_MID,T_BG,1);
}
/* the guarded reset of an edited set on the LEVELS card (rule 13: muted frame and dim text, OCT+ does it), right of the card title */
static UXL_PC_UNUSED void uxl_pc_levels_reset(int y)
{
    uxl_pc_chip(142,y+2,86,"OCT+ RESETS",T_MID,T_BG,1);
}
