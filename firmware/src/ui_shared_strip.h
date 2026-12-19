/* SPDX-License-Identifier: GPL-3.0-only */
/* Page strip of the 240px LCD: the active set as an orange chip "<n> <NAME>" (UI rules 7, owner 2026-12-05), arrows for the
 * directions it can still turn (no wrap), and the pages it turns through; under the tabs a thin position bar: the window of
 * the shown tabs and the current page among all pages of the area (how many lie before and behind). The
 * current one is inverted and carries its full name (where the strip is shown
 * the header names no page); neighbours carry short names. As many tabs as fit,
 * at most three, around the current one (L2). Read-only. Names are the caller's:
 * name[UXL_STRIP_AT] is the current page, the slots before and after are its
 * neighbours ("" beyond either end). */
enum { UXL_STRIP_H = 19, UXL_STRIP_TH = 17, /* tab height; under it the position bar, inside the 19 + 2 px row */ UXL_STRIP_MAX = 3, UXL_STRIP_AT = 4, UXL_STRIP_NAMES = 9,
       UXL_STRIP_CHIP_W = 40,  /* x3..42: the set chip, a fixed slot so the tabs do not move when the set changes */
#if UXL_SPACE_PLAY_B
       UXL_STRIP_X = 52, UXL_STRIP_SPAN = 183,
#else
       UXL_STRIP_X = 23, UXL_STRIP_SPAN = 212,
#endif
       UXL_STRIP_Y = 199,      /* compact pages: under the shared body */
       UXL_STRIP_RING_Y = 221, /* BUILD ring pages: the row of the former foot tabs */
       /* PLAY ring pages: the status rows move up and the track list down */
       UXL_STRIP_PLAY_Y = 199, UXL_STRIP_STATUS_UP = 12, UXL_STRIP_TRACKS_DOWN = 7,
       /* the status row's text in S (HARM, W 1RND, RANDOM READY): its line ends over the set chip (one row above the tabs).
        * At the 198 of a page without the strip its ink stood on the chip: it read as cut on the device (2026-12-19) */
       UXL_STRIP_STATUS_S = 195 };
_Static_assert(UXL_STRIP_STATUS_S - UXL_STRIP_STATUS_UP + 15 /* AF_S.h */ <= UXL_STRIP_PLAY_Y - 1, "PLAY status row: clear of the strip");
#if UXL_SPACE_PLAY_B
static void uxl_pc_tab_badge(int x,int y);
static void uxl_pc_set_chip(int x,int y,int w,const char *t);
#define uxl_strip_paint(y,name,n,at) uxl_strip_paint_badges(y,name,n,at,0,0)
static __attribute__((noinline)) void uxl_strip_paint_badges(int32_t y,const char *const name[UXL_STRIP_NAMES],uint32_t n,uint32_t at,
                                                             uint32_t badges,int build);
#endif
#if UXL_SPACE_PLAY_B
#define UXL_STRIP_TABH UXL_STRIP_TH
#else
#define UXL_STRIP_TABH UXL_STRIP_H     /* the classic strip: no position bar, tabs as before */
#endif
static int32_t uxl_strip_w(const char *s) { return text_w(&AF_M,s)+8; }
#if UXL_SPACE_PLAY_B
static __attribute__((noinline)) void uxl_strip_paint_badges(int32_t y,const char *const name[UXL_STRIP_NAMES],uint32_t n,uint32_t at,
                                                             uint32_t badges,int build)
#else
static __attribute__((noinline)) void uxl_strip_paint(int32_t y,const char *const name[UXL_STRIP_NAMES],uint32_t n,uint32_t at)
#endif
{
#if UXL_SPACE_PLAY_B
    const int32_t inset=build?12:0;
    if(at>=n)return;
#else
    const int32_t inset=0;
    if(n<2u || at>=n)return;
#endif
    int32_t lo=UXL_STRIP_AT, hi=UXL_STRIP_AT, used=uxl_strip_w(name[UXL_STRIP_AT])+inset, mid=y+UXL_STRIP_TABH/2;
#if UXL_SPACE_PLAY_B
    {
        char chip[10];
        pls_chip_text(&play_sets,chip);
        uxl_pc_set_chip(3,mid-7,UXL_STRIP_CHIP_W,chip);
    }
#endif                                 /* one page: the set chip and the one tab, which names the page */
    /* the next page first, then the previous, alternately while they fit */
    for(uint32_t turn=0, stuck=0; hi-lo+1<(int32_t)UXL_STRIP_MAX && stuck<2u; turn^=1u) {
        int32_t i=turn?lo-1:hi+1;
        if(i<0 || i>=UXL_STRIP_NAMES || !name[i][0] || used+uxl_strip_w(name[i])+inset>UXL_STRIP_SPAN){stuck++;continue;}
        used+=uxl_strip_w(name[i])+inset;
        if(turn)lo=i;
        else hi=i;
        stuck=0;
    }
    for(int32_t i=0;i<5;i++) {
        if(at)cv_rect(UXL_STRIP_X-8+i,mid-i,1,2*i+1,T_TEXT);
        if(at+1u<n)cv_rect(238-i,mid-i,1,2*i+1,T_TEXT);
    }
    int32_t spare=(UXL_STRIP_SPAN-used)/(hi-lo+1), x=UXL_STRIP_X;
    if(spare<0)spare=0;
    for(int32_t i=lo;i<=hi;i++) {
        int32_t w=uxl_strip_w(name[i])+inset+spare, tx=x+inset+(w-inset-2-text_w(&AF_M,name[i]))/2;
        if(i==UXL_STRIP_AT) {
            cv_rect(x,y,w-2,UXL_STRIP_TABH,T_TEXT);
            cv_text_on(tx,y+CAP_IN(M,UXL_STRIP_TABH),&AF_M,name[i],T_BG,T_TEXT);
        } else {
            cv_frame(x,y,w-2,UXL_STRIP_TABH,T_MID);
            cv_text(tx,y+CAP_IN(M,UXL_STRIP_TABH),&AF_M,name[i],T_TEXT);
        }
#if UXL_SPACE_PLAY_B
        if((badges>>i)&1u)uxl_pc_tab_badge(x,y);
#endif
        x+=w;
    }
#if UXL_SPACE_PLAY_B
    if(n>1u){                                               /* the position bar: all n pages, the shown window, the current page */
        const int32_t bx=UXL_STRIP_X, bw=UXL_STRIP_SPAN-2, by=y+UXL_STRIP_TABH+1;
        int32_t first=(int32_t)((uint32_t)bw*(uint32_t)(at-(uint32_t)(UXL_STRIP_AT-lo))/n), last=(int32_t)((uint32_t)bw*(uint32_t)(at+(uint32_t)(hi-UXL_STRIP_AT)+1u)/n);
        int32_t cx0=(int32_t)((uint32_t)bw*at/n), cx1=(int32_t)((uint32_t)bw*(at+1u)/n);
        cv_rect(bx,by+1,bw,1,T_LINE);
        cv_rect(bx+first,by,last-first,3,T_MID);
        cv_rect(bx+cx0,by,cx1-cx0<2?2:cx1-cx0,3,T_TEXT);
    }
#endif
}
