/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef CARAVEL_UI_PAGE_ID_H
#define CARAVEL_UI_PAGE_ID_H
/* Backend tags are internal, not persistent PageIDs or legacy page hints.
 * The explicit mapping in UXL_SHARED keeps the existing stable IDs. */
enum {
    UXL_PAGE_NONE = 0,
    UXL_PAGE_CHORUS = 1,
    UXL_PAGE_DELAY = 2,
    UXL_PAGE_SHIMMER = 3,
    UXL_PAGE_SHM_ROUTE = 4,
    UXL_PAGE_HALL = 5,
    UXL_PAGE_LFO_DEST = 6,
    UXL_PAGE_ENV = 7,
    UXL_PAGE_LFO_SOURCE = 8,
    UXL_PAGE_LFO_SYNC = 9,
    UXL_PAGE_LFO2_SOURCE = 10,
    UXL_PAGE_LFO2_SYNC = 11,
    UXL_PAGE_MOD = 12,
    UXL_PAGE_SPRINGS = 13
};
/* Semantic identities, not a claim that LIVE and SOURCE have equal bindings. */
enum { UXL_LFO_LIVE_ID = 0x0202, UXL_LFO_SOURCE_ID = 0x0203,
       UXL_LFO_SYNC_ID = 0x0204, UXL_LFO2_SOURCE_ID = 0x0205,
       UXL_LFO2_SYNC_ID = 0x0206, UXL_MOD_ID = 0x0207, UXL_SPRINGS_ID = 0x0208 };
#if CARAVEL_UX_SHARED_PAGES
#define UXL_PAGE_TAG(key) , key
#else
#define UXL_PAGE_TAG(key)
#endif
#endif
