/* fgng_host.h -- Native host-side FGNG (Swordpdf/ps5-fgng v1.0.0) runtime manager
 * for Kacpers ViceTuner (supports GTA VI 01.000-01.002 and 01.003.001).
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#ifndef FGNG_HOST_H
#define FGNG_HOST_H

#include <stddef.h>
#include <stdint.h>

#include "vt_config.h"

/* Contiguous 64B-aligned stub bundle offsets inside one PF_X cave (4352 B total). */
#define FGNG_OFF_REGSTUB    0x0000u /* max 1536 B (actual 1500 B) */
#define FGNG_OFF_STUB       0x0600u /* max 2048 B (actual 1992 B) */
#define FGNG_OFF_APPLYSTUB  0x0e00u /* max  640 B (actual  612 B) */
#define FGNG_OFF_PADSTUB    0x1080u /* max  128 B (actual   80 B) */
#define FGNG_BUNDLE_SIZE    0x1100u /* 4352 B (fits libc.prx 9216B & eboot 8368B) */

enum fgng_host_state {
    FGNG_ST_IDLE = 0,       /* not enabled or detached */
    FGNG_ST_WAIT_REG,       /* regstub installed; waiting for RegisterBuffers2 */
    FGNG_ST_WAIT_FLIP,      /* scan-out buffers registered; waiting for sceAgcDcbSetFlip GOT */
    FGNG_ST_WAIT_LOAD,      /* stub hooked; waiting for core.img load + kernel_mprotect */
    FGNG_ST_RUNNING,        /* core.img running & generating frames (resident) */
    FGNG_ST_ERROR           /* failed safely; game runs untouched */
};

struct fgng_telemetry {
    uint32_t state;         /* enum fgng_host_state */
    uint32_t core_state;    /* enum ng_state (1..6) */
    uint32_t copy_state;    /* enum ng_copy */
    uint32_t generator;     /* 0 = MOTION, 1 = FSR3 */
    uint32_t mode;          /* 0 = 30->60, 1 = 40->120, 2 = 60->120, 3 = Unlocked */
    uint32_t game_fps;      /* real game FPS reported by FGNG core */
    uint32_t gen_fps;       /* generated frames per second */
    uint32_t shown_fps;     /* total output FPS shown to display */
    uint32_t added_per_frame;
    uint32_t hdr_on;        /* 1 = 10-bit HDR path active */
    uint32_t ui_masks_on;   /* 1 = exact UI layer masks active */
    uint32_t al_state;      /* enum ng_al_state */
    uint32_t hz120_granted; /* 1 = regstub negotiated 120 Hz output */
    uint32_t upscaler_calls;
    uint32_t warp_frames;
    uint32_t fsr3_frames;
    uint32_t fsr3_state;
    uint32_t fail_code;
    char     status_msg[96];
};

/* Reset session state on game exit or new launch. */
void fgng_host_reset_session(void);

/* Boot-time launch hook installer: writes stub bundle into a clean PF_X cave,
 * hooks sceVideoOutRegisterBuffers2 -> regstub, and writes /data/ps5-fg-ng/core.img.
 * Returns 1 if armed/re-attached, 0 on failure (game continues safely). */
int  fgng_install_launch(uint32_t pid, uint64_t base, int *frozen, int *already,
                         const struct vt_config *cfg, int is_pro, int pool_cut_ok);

/* Non-blocking resident tick called alongside vt_bridge_poll() (~every 50 ms).
 * Advances WAIT_REG -> WAIT_FLIP -> WAIT_LOAD -> RUNNING, polls UI layer masks,
 * pushes live config/sensor updates, and refreshes telemetry. */
void fgng_host_tick(uint32_t pid, uint64_t base, const struct vt_config *cfg,
                    int cpu_temp_c, int soc_temp_c,
                    int *out_hz120_changed, int *out_hz120_val);

/* Request immediate push of updated live FGNG settings to the running core. */
void fgng_host_push_cfg(const struct vt_config *cfg);

/* Copy current FGNG live telemetry snapshot. */
void fgng_host_get_telemetry(struct fgng_telemetry *out);

/* Returns 1 if FGNG is active/armed for the current game session. */
int  fgng_host_is_active(void);

/* Pure testable helpers (also exercised under HOST_TEST). */
struct ng_cfg;
void fgng_fill_ng_cfg(struct ng_cfg *out, const struct vt_config *cfg);
const char *fgng_state_name(uint32_t state);
int fgng_patch_placeholder(uint8_t *buf, size_t len, uint64_t placeholder, uint64_t value);
int fgng_build_stub_bundle(uint8_t bundle[FGNG_BUNDLE_SIZE], uint64_t shared_at,
                           const uint8_t *regstub, size_t regstub_len,
                           const uint8_t *stub, size_t stub_len,
                           const uint8_t *applystub, size_t applystub_len,
                           const uint8_t *padstub, size_t padstub_len);
int fgng_region_ok(uint64_t at, uint64_t bytes, uint64_t want, uint64_t align,
                   uint64_t img_lo, uint64_t img_hi,
                   uint64_t blk_lo, uint64_t blk_hi);

#endif /* FGNG_HOST_H */
