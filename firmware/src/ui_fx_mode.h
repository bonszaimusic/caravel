/* SPDX-License-Identifier: GPL-3.0-only */
/* Logical view only: never changes a persisted page or parameter ID. */
/* With WET / MIX on SENDS the track DRY has no place on this page (it stays inert under BALANCE); the K3 slot is empty. */
#if CARAVEL_STASIS2 && !FELUCCA_FM4
#define FX_MODE_NO_DRY 1
#else
#define FX_MODE_NO_DRY 0
#endif
static unsigned fx_mode_slot(unsigned mode,unsigned slot)
{
    if(slot==0u)return 1u; /* MODE */
    if(slot==1u&&mode==FX_STASIS)return 2u; /* STASIS FEED */
    if(slot==2u&&!FX_MODE_NO_DRY)return 3u; /* existing track DRY (legacy builds) */
    return 0u;
}
static inline unsigned fx_mode_setup_slot(unsigned slot){return slot==1u||slot==2u;}
