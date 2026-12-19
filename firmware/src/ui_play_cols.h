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
 * the BUILD tag and the action keys then use the text colour, black ink on it. */
static UXL_PC_UNUSED int uxl_pc_plain(void){return ux.mono||ux.key==ux.text;}
/* BUILD: violet, so no palette's track (cyan) or global (orange) colour is taken */
static UXL_PC_UNUSED uint16_t uxl_pc_build(void)
{
    return uxl_pc_plain()?T_TEXT:ux.light?uxl_pc_rgb(110,70,220):uxl_pc_rgb(160,120,255);
}

/* a small framed chip; framed=1 adds a 1 px frame in fg, fill==T_BG draws no fill */
static UXL_PC_UNUSED void uxl_pc_chip(int x,int y,int w,const char *t,uint16_t fg,uint16_t fill,int framed)
{
    /* (60 cm rule 2026-12-18: the chip's word in M, the chip 18 px high, as wide as the word needs) */
    int tw=text_w(&AF_M,t)+8;
    if(tw>w){x-=tw-w;w=tw;}
    y-=2;
    if(fill!=T_BG)cv_rrect(x,y,w,18,3,fill,T_BG);
    if(framed)cv_frame(x,y,w,18,fg);
    cv_text_on(x+(w-text_w(&AF_M,t))/2,y+CAP_IN(M,18),&AF_M,t,fg==fill?T_INK:fg,fill);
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

/* The action keys, one look on every page (owner 2026-12-07): left the chip with the key to hold (blinking while it is
 * up) over the right end of the keyboard (B..G, the case edge, the action keys lit); right one field per action: the word
 * in violet, the key's letter in the neon edge below, the black keys hinted at the top. nw white keys ending at the top G (4: D..G, 6: B..G); verb[i] names
 * the action on white key i (0: none; "": a free key shown in its place). held: the key is down; blink_on: the chip's phase while it is not; pressed: index
 * among the action keys that is down now, -1 none. Row y..y+32, x 8..231 (left: HOLD over the button's chip). GREY and MONO draw it in the text colour. */
/* verb i of the next uxl_pc_hold_kb drawn lit (as pressed) for a state that is on: ELASTIC A2 FREE while the track's
 * springs run in the background. The caller sets it before the row and clears it after. */
static UXL_PC_UNUSED uint8_t uxl_pc_lit;
static UXL_PC_UNUSED void uxl_pc_hold_kb(int y,const char *hold2,int nw,const char *const verb[],
    int held,int blink_on,int pressed)
{
    /* (round 5, 2026-12-18: the letters alone were read as D4..G4 and the chip as a page name; the key's name with
     * its octave, and HOLD over the button's chip, which sits where the mini keyboard was) */
    static const char *const LT[6]={"B4","C5","D5","E5","F5","G5"};
    const unsigned RB=1u<<1|1u<<2|1u<<4;                    /* a black key to the right of C, D, F (B..G = bits 0..5) */
    uint16_t black=uxl_pc_rgb(0,0,0);
    int plain=uxl_pc_plain(),a=0,i;
    const int pitch=46;                                     /* every action key at its own place, on every page (from x 49) */
    uint16_t ne=plain?T_TEXT:ux.light?uxl_pc_rgb(150,40,190):uxl_pc_rgb(224,90,255);
    uint16_t deep=plain?T_RAISE:uxl_pc_rgb(48,22,66);
    uint16_t fg=plain?T_TEXT:uxl_pc_rgb(255,255,255);
    uint16_t ink=plain?T_INK:ux.light?uxl_pc_rgb(255,255,255):uxl_pc_rgb(20,4,30);
    const aafont_t *face=&AF_M;
    cv_rect(8,y,224,33,T_BG);                              /* a picture under the row must not show in the gaps */
    cv_text_on(28-(int)(text_w(&AF_M,"HOLD")+1)/2,y+1-AF_M_CAP_Y,&AF_M,"HOLD",T_TEXT,T_BG);   /* (HOLD in M: 40 px, x 8..47; its ink rows y+1..y+11, clear of the chip at y+14) */
    cv_rrect(8,y+14,39,18,3,ne,T_BG);
    if(!(held||blink_on))cv_rrect(9,y+15,37,16,3,T_BG,ne);
    cv_text_on(8+(39-text_w(&AF_M,hold2))/2,y+14+CAP_IN(M,18),&AF_M,hold2,(held||blink_on)?ink:ne,(held||blink_on)?ne:T_BG);
    for(i=0;i<nw;i++)if(verb[i]&&text_w(&AF_M,verb[i])>pitch-4)face=&AF_S;
    for(i=0;i<nw;i++){
        int x,w,pr;
        if(!verb[i])continue;
        x=49+a*pitch;w=pitch-2;pr=(held&&pressed==a)||(uxl_pc_lit>>i&1u);a++;
        if(!verb[i][0]){                                    /* a free key: its place kept, dim, with its letter */
            cv_rrect(x,y,w,33,5,ux_mix(T_BG,T_TEXT,12),T_BG);
            cv_text_on(x+(w-text_w(&AF_M,LT[6-nw+i]))/2,y+30-AF_M_CAP_Y-AF_M_CAP_H,&AF_M,LT[6-nw+i],T_TEXT,ux_mix(T_BG,T_TEXT,12));
            continue;
        }
        cv_rrect(x,y,w,33,5,ne,T_BG);   /* (60 cm rule: 33 high, the letter in M) */
        if(!pr){cv_rrect(x,y,w,18,5,deep,T_BG);cv_rect(x,y+8,w,10,deep);}
        {   /* the black keys, hinted at the top edge where the keyboard has them (not above the top G) */
            int k=6-nw+i;
            if(k==0||(RB>>(k-1)&1u)){cv_rect(x,y,7,6,T_MID);cv_rect(x,y,6,5,black);}
            if(RB>>k&1u){cv_rect(x+w-7,y,7,6,T_MID);cv_rect(x+w-6,y,6,5,black);}
        }
        cv_text_on(x+(w-text_w(face,verb[i]))/2,y+(face==&AF_S?4:3),face,verb[i],pr?ink:fg,pr?ne:deep);
        cv_text_on(x+(w-text_w(&AF_M,LT[6-nw+i]))/2,y+30-AF_M_CAP_Y-AF_M_CAP_H,&AF_M,LT[6-nw+i],ink,ne);   /* (60 cm rule: the letter in M) */
    }
}
/* the word on a key: at most four letters */
static UXL_PC_UNUSED const char *uxl_pc_word(const char *s)
{
    static const char *const T[][2]={{"RANDOM","RAND"},{"FREEZE","FRZ"},{"RETURN","BACK"},{"EXCITE","KICK"},
        {"RESET","RST"},{"A 0%","A"},{"MID 50%","MID"},{"B 100%","B"},{"MOTION","MOVE"}};
    unsigned i;
    for(i=0;i<sizeof T/sizeof T[0];i++)if(str_eq(s,T[i][0]))return T[i][1];
    return s;
}

/* the set chip of the page strip: "<n> <NAME>", orange (global), filled, w wide at x,y (14 high). The set is global,
 * so no colour per set; MONO/GREY tell it from the track chips by the filled orange-or-text shape and the wording. */
static UXL_PC_UNUSED void uxl_pc_set_chip(int x,int y,int w,const char *t)
{
    /* 60 cm rule: the set's name in M, 18 high (y-2); an edited set ("*") gets a notch in the top right corner
     * instead of the star, which does not fit (the LEVELS card names it with the star) */
    char n[8];
    unsigned k=0;
    while(t[k] && t[k]!='*' && k<sizeof n-1u){n[k]=t[k];k++;}
    n[k]=0;
    cv_rrect(x,y-2,w,18,3,T_THEME,T_BG);
    cv_text_on(x+(w-text_w(&AF_M,n))/2,y-2+CAP_IN(M,18),&AF_M,n,T_INK,T_THEME);
    if(t[k]=='*')
        for(int i=0;i<6;i++)cv_rect(x+w-6+i,y-2,6-i,1,T_INK);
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

/* the "PAGES IN PLAY" card of the LEVELS screen: y..y+68, set pills with their names (ALL LEAN MY 1 MY 2, "*" an
 * edited set; guess test 2026-12-18: "1 2 3 4" did not say which set has fewer pages) and their K keys */
static UXL_PC_UNUSED void uxl_pc_levels_sets(int y,int active)
{
    cv_rrect(4,y,232,68,8,T_SURF,T_BG);
    cv_text(12,y+3,&AF_S,"PAGES IN PLAY",T_MID);
    for(int i=0;i<4;i++){
        int cx=36+i*56;
        char n[8];
        str_cpy(n,PLS_NAME[i],sizeof n-1u);
        if((play_sets.custom>>i)&1u)str_cpy(n+str_len(n),"*",2);
        if(i==active){
            cv_rrect(cx-25,y+23,50,24,5,T_THEME,T_SURF);
            cv_text_on(cx-text_w(&AF_M,n)/2,y+23+CAP_IN(M,24),&AF_M,n,T_INK,T_THEME);
        } else {
            cv_frame(cx-25,y+23,50,24,T_MID);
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
    else uxl_pc_chip(x,y,64,"OCT+ ADD",T_MID,T_BG,1);
}
/* the guarded reset of an edited set on the LEVELS card (rule 13: muted frame and dim text, OCT+ does it), right of the card title */
static UXL_PC_UNUSED void uxl_pc_levels_reset(int y)
{
    uxl_pc_chip(142,y+2,86,"OCT+ RESETS",T_MID,T_BG,1);
}
