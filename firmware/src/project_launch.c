/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 bonszaimusic */
/* One pending live project launch, independent from the removed four-source
 * Song/Chain cache. Main loop fills it; the ISR sees only the published slot. */
typedef struct {
    step_t step[NTRK][NSTEP];
    int16_t timing[NTRK][4];
    uint8_t qnt[NTRK];                       /* each track's QUANTIZE (P_SQNT) as saved */
    motion_store_t motion;
} project_pattern_t;
static struct {
    int16_t p[NTRK][P_COUNT], g[G_COUNT];
    uint8_t preset[NTRK];
    lfo2_config_t lfo2[NTRK];
#if CARAVEL_FX_ARCH_V2
    fx_arch_saved_t fx_arch;
#endif
} live_sound __attribute__((section(".pool")));

static struct {
    project_pattern_t pattern;
    uint32_t carry;
    volatile uint8_t live_pending, live_notice;
    uint8_t live_applied, live_engine[NTRK], live_full;
} project_launch;
#define LAUNCH_STATE project_launch
/* the slot's CAPTURE loops and ELASTIC springs (home_store_hw.c): read into RAM as the launch is queued, the loops
 * taken over on its bar line in the audio interrupt, the springs by the main loop after it */
#if CARAVEL_LAUNCH_STORE                          /* set where home_store_hw.c is built in */
static void launch_stage(uint32_t slot);
static void launch_loops(void);
static void launch_springs(void);
#else                                             /* the host harnesses without the project store */
static void launch_stage(uint32_t slot) { (void)slot; }
static void launch_loops(void) {}
static void launch_springs(void) {}
#endif
#define LAUNCH_PATTERN project_launch.pattern
static const step_t *seq_steps(const track_t *t) { return t->step; }
static uint32_t step_samples(const track_t *t, uint32_t period, uint32_t idx);
