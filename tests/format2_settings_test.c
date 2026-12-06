/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 bonszaimusic */
#include <stdint.h>
#define CARAVEL_FORMAT2 1
static uint8_t ml_base[32];
#include "settings_harness.h"
int main(void) {
    persist_t p={0},q;
#if CARAVEL_UX_SHARED_PAGES
    /* No stored settings imported yet: .pool is zero, the layout is still FULL. */
    assert(pl_committed.profile==PL_FULL && pl_load_status==PL_ABSENT);
#endif
    p.magic=0x50455237u;p.panel=PANEL_DEFAULT;
    p.favorites.factory[14][0]=74;p.favorites.factory[14][1]=12;
    p.favorites.factory[0][0]=255;p.favorites.user=7;p.engine_favorites[0]=3;
    p.favorites.factory[15][13]=7;
    assert(settings_import(&p,PERSIST_OLD7_SIZE));
    assert(ml_base[0]==74 && ml_base[1]==12 && p.learn_base[0]==74);
    assert(!favorites.factory[0][0] && !favorites.user && !engine_favorites[0]);
    assert(favorites.factory[15][13]==7);
    assert(!favorites.factory[14][0]);
    q=p;settings_export(&q);assert(q.magic==PERSIST_MAGIC);
    memset(ml_base,0,sizeof ml_base);assert(settings_import(&q,sizeof q)==1);
    assert(ml_base[0]==74 && ml_base[1]==12);
#if CARAVEL_UX_SHARED_PAGES
    assert(pl_load_status==PL_ABSENT && pl_committed.profile==PL_FULL);
    settings_export(&q);
    pl_profile_t draft=pl_committed;pl_choose(&draft,PL_ESSENTIAL);
    assert(pl_pin(&draft,PL_DELAY,1));
    assert(pl_settings_apply(&draft) && !pl_settings_apply(&draft));
    persist_t before=q;
    settings_export(&q);
    memcpy(before.favorites.factory[14],q.favorites.factory[14],PL_WIRE_SIZE);
    assert(!memcmp(&before,&q,sizeof q)); /* only reserved row changed */
    assert(settings_import(&q,sizeof q)==1 && pl_equal(&draft,&pl_committed));
    assert(ml_base[0]==74 && ml_base[1]==12 && favorites.factory[15][13]==7);
    q.favorites.factory[14][5]^=0x80; /* invalid CRC; raw survives unrelated export */
    uint8_t bad[PL_WIRE_SIZE];memcpy(bad,q.favorites.factory[14],sizeof bad);
    assert(settings_import(&q,sizeof q)==1 && pl_load_status==PL_INVALID && pl_committed.profile==PL_FULL);
    settings_export(&q);assert(!memcmp(q.favorites.factory[14],bad,sizeof bad));
#endif
    q.magic=0x50455236u;assert(!settings_import(&q,PERSIST_PREENGINE_SIZE));
    puts("FORMAT 2 settings: explicit Learn round-trip, PER7 preference import and one-time favorites reset passed");
}
