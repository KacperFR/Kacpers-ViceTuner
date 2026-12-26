/* fgng_host.c -- Kernel-hardened host-side FGNG (Swordpdf/ps5-fgng v1.0.0)
 * runtime manager for Kacpers ViceTuner (GTA VI 01.000-01.002 and 01.003.001).
 *
 * Kernel safety invariants (ported from ps5-fgng crash1 forensics + COW fixes):
 *   1. All RW .bss writes into shared_at use mdbg_copyin() FIRST (triggering
 *      proper kernel COW allocation on untouched trailing pages like 0x0e6e3000
 *      so DMAP can NEVER overwrite the kernel's global shared zero page).
 *      Any DMAP fallback strictly requires PTW_PTE_RW == 1 (ptwalk_write_rw_only).
 *   2. kernel_dynlib_* and kernel_mprotect() are NEVER called on a running game:
 *      they run ONLY inside a verified all-threads SSTOP hold (fgng_hold) with
 *      live ALLPROC verification (fgng_proc_held) against stale SDK proc_cache.
 *   3. Before calling kernel_mprotect(), both sysctl(KERN_PROC_VMMAP) and
 *      read-only kernel_get_vmem_protection() MUST confirm the exact range is
 *      PROT_READ|PROT_WRITE (0x03). Any mismatch aborts safely with zero kernel
 *      writes.
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "fgng_host.h"

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "build_profile.h"
#include "patch_data.h"
#include "proc_io.h"
#include "fg_host.h"

/* Exact FGNG v1.0.0 shared ABI & spare-data chain assertions */
#include "ng_abi.h"
#include "ng_spare.h"
#include "ng_game.h"
#include "uiscan.h"

#ifndef HOST_TEST
#include <signal.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <sys/sysctl.h>
#include <sys/types.h>
#include <sys/user.h>
#include <time.h>
#include <unistd.h>
#include <ps5/kernel.h>
#include <ps5/mdbg.h>
#include "ptwalk.h"
#include "fgng_blobs.h"

extern int64_t  sceKernelGetDirectMemorySize(void);
extern uint64_t sceKernelGetTscFrequency(void);
#endif

#define FGNG_DATA_DIR        "/data/ps5-fg-ng"
#define FGNG_CORE_IMG_PATH   "/data/ps5-fg-ng/core.img"
#define FGNG_UI_MEM_PATH     "/data/ps5-fg-ng/state/uimask-ok.txt"
#define FGNG_DISPLAY_BYTES   33423360u /* 3840 x 2176 x 4 */
#define FGNG_STOCK_STEP_BITS 0x3d088889u /* 1.0f / 30.0f */
#define FGNG_STOP_UNREAD     10

/* Internal state for the active game session */
static struct {
    enum fgng_host_state state;
    uint32_t  pid;
    long long pid_start;
    uint64_t  base;
    uint64_t  shared_at;
    uint64_t  cave_va;
    uint64_t  reg_slot_va;
    uint64_t  reg_orig;
    uint64_t  flip_slot_va;
    uint64_t  flip_orig;
    uint64_t  apply_slot_va;
    uint64_t  apply_orig;
    uint64_t  pad_slot_va;
    uint64_t  pad_orig;
    uint64_t  image_sum;
    uint64_t  region_bytes;
    uint32_t  held_pid;
    int       fenced;
    int       is_pro;
    int       apply_is_pssr;
    int       apply_hooked;
    int       apply_failover_tried;
    int       pad_hooked;
    int       ui_on;
    int       hz120_granted;
    int       hz120_notified;
    int       cfg_dirty;
    int       mprotect_hold_fails;
    uint32_t  active_mode;
    uint32_t  pending_mode;
    int       mode_change_pending;
    uint32_t  mode_change_seq;
    unsigned long state_t0_ms;
    unsigned long last_poll_ms;
    unsigned long last_ui_quick_ms;
    unsigned long last_stats_ms;
    unsigned long last_telem_log_ms;
    uint32_t  last_logged_copy;
    uint32_t  stats_seq;
    struct ng_cfg cfg_sent;
    struct fgng_telemetry telem;
} g_fgng;

/* ---- Pure helpers (shared between PS5 build and HOST_TEST) ---- */

static void fgng_ng_cfg_defaults(struct ng_cfg *cfg) {
#define NG_SWITCH(name, cls, def, min, max, shader, text) cfg->name = (def);
#include "abi/switches/switches.def"
#undef NG_SWITCH
}

void fgng_fill_ng_cfg(struct ng_cfg *out, const struct vt_config *cfg) {
    fgng_ng_cfg_defaults(out);
    if (!cfg)
        return;
    out->enabled     = cfg->fgng ? 1 : 0;
    out->generator   = (cfg->fgng_generator <= 1u) ? (int32_t)cfg->fgng_generator : 0;
    out->mode        = (cfg->fgng_mode <= 3u) ? (int32_t)cfg->fgng_mode : 0;
    out->sharpen     = (cfg->fgng_sharpen <= 100u) ? (int32_t)cfg->fgng_sharpen : 0;
    out->color       = (cfg->fgng_color <= 3u) ? (int32_t)cfg->fgng_color : 0;
    out->scenes      = (cfg->fgng_scenes <= 2u) ? (int32_t)cfg->fgng_scenes : 0;
    out->hud         = (cfg->fgng_hud <= 2u) ? (int32_t)cfg->fgng_hud : 0;
    out->ui_masks    = (cfg->fgng_ui_masks <= 2u) ? (int32_t)cfg->fgng_ui_masks : 1;
    out->anti_lag    = cfg->fgng_anti_lag ? 1 : 0;
    out->fps_counter = (cfg->fgng_fps_counter <= 3u) ? (int32_t)cfg->fgng_fps_counter : 0;
    out->hdr         = (cfg->fgng_hdr <= 2u) ? (int32_t)cfg->fgng_hdr : 0;
    out->queue       = (cfg->fgng_queue >= 1u && cfg->fgng_queue <= 4u) ? (int32_t)cfg->fgng_queue : 2;
    out->vrr_pace    = (cfg->fgng_vrr_pace <= 2u) ? (int32_t)cfg->fgng_vrr_pace : 1;
    /* Live FGNG anti-ghosting tuning (uses built-in core.img TUNE switches):
     *   0 = Stock FGNG defaults (pan_fix=10, same_place=0, hold_fix=9, snap_once=0)
     *   1 = Clean (default): dilation-ring fill_fix (pan_fix|=64) + same_place=1
     *       disocclusion crossfade + shading-box fix (hold_fix|=2) + snap_once=1
     *   2 = Strong: adds thin-object pass (pan_fix|=1) + contact-shadow fix
     *       (hold_fix|=16) + scope_cut=25 */
    if (cfg->fgng_anti_ghost == 1u) {
        out->pan_fix    = 74;  /* 2 | 8 | 64 */
        out->same_place = 1;
        out->hold_fix   = 11;  /* 1 | 2 | 8 (bit 4 stays OFF so character outline never doubles on foot) */
        out->snap_once  = 1;
    } else if (cfg->fgng_anti_ghost == 2u) {
        out->pan_fix    = 75;  /* 1 | 2 | 8 | 64 */
        out->same_place = 1;
        out->hold_fix   = 27;  /* 1 | 2 | 8 | 16 */
        out->snap_once  = 1;
        out->scope_cut  = 25;
    }
    /* ViceTuner manages the Web UI, game patches, and reports; keep FGNG focused purely on frame gen. */
    out->web         = 0;
    out->web_qr      = 0;
    out->game_menu   = 0;
    out->report      = 0;
    out->pause_mark  = 0;
    out->xml_patches = 0;
    out->preset      = 0;
}

const char *fgng_state_name(uint32_t state) {
    switch (state) {
        case FGNG_ST_IDLE:      return "OFF";
        case FGNG_ST_WAIT_REG:  return "Waiting for Display";
        case FGNG_ST_WAIT_FLIP: return "Waiting for 3D Render";
        case FGNG_ST_WAIT_LOAD: return "Loading FGNG Core";
        case FGNG_ST_RUNNING:   return "Running";
        case FGNG_ST_ERROR:     return "Error";
        default:                return "Unknown";
    }
}

int fgng_patch_placeholder(uint8_t *buf, size_t len, uint64_t placeholder, uint64_t value) {
    uint8_t pat[8], rep[8];
    size_t i;
    int patched = 0;

    if (!buf || len < 8u)
        return 0;
    memcpy(pat, &placeholder, 8u);
    memcpy(rep, &value, 8u);
    for (i = 0; i + 8u <= len; i++) {
        if (memcmp(buf + i, pat, 8u) == 0) {
            memcpy(buf + i, rep, 8u);
            patched++;
            i += 7u;
        }
    }
    return patched;
}

int fgng_build_stub_bundle(uint8_t bundle[FGNG_BUNDLE_SIZE], uint64_t shared_at,
                           const uint8_t *regstub, size_t regstub_len,
                           const uint8_t *stub, size_t stub_len,
                           const uint8_t *applystub, size_t applystub_len,
                           const uint8_t *padstub, size_t padstub_len) {
    if (!bundle || !shared_at || !regstub || !stub || !applystub || !padstub)
        return 0;
    if (regstub_len > (FGNG_OFF_STUB - FGNG_OFF_REGSTUB) ||
        stub_len > (FGNG_OFF_APPLYSTUB - FGNG_OFF_STUB) ||
        applystub_len > (FGNG_OFF_PADSTUB - FGNG_OFF_APPLYSTUB) ||
        padstub_len > (FGNG_BUNDLE_SIZE - FGNG_OFF_PADSTUB))
        return 0;

    memset(bundle, 0xcc, FGNG_BUNDLE_SIZE);
    memcpy(bundle + FGNG_OFF_REGSTUB,   regstub,   regstub_len);
    memcpy(bundle + FGNG_OFF_STUB,      stub,      stub_len);
    memcpy(bundle + FGNG_OFF_APPLYSTUB, applystub, applystub_len);
    memcpy(bundle + FGNG_OFF_PADSTUB,   padstub,   padstub_len);

    if (fgng_patch_placeholder(bundle + FGNG_OFF_REGSTUB, regstub_len,
                               NG_REGSTUB_PLACEHOLDER, shared_at + NG_LAUNCH_OFFSET) != 1)
        return 0;
    if (fgng_patch_placeholder(bundle + FGNG_OFF_STUB, stub_len,
                               NG_STUB_PLACEHOLDER, shared_at) != 1)
        return 0;
    if (fgng_patch_placeholder(bundle + FGNG_OFF_APPLYSTUB, applystub_len,
                               NG_APPLYSTUB_PLACEHOLDER, shared_at + NG_APPLY_OFFSET) != 1)
        return 0;
    if (fgng_patch_placeholder(bundle + FGNG_OFF_PADSTUB, padstub_len,
                               NG_PADSTUB_PLACEHOLDER, shared_at + NG_PAD_OFFSET) != 1)
        return 0;
    return 1;
}

int fgng_region_ok(uint64_t at, uint64_t bytes, uint64_t want, uint64_t align,
                   uint64_t img_lo, uint64_t img_hi,
                   uint64_t blk_lo, uint64_t blk_hi) {
    if (!at || !bytes || bytes != want || !align || (align & (align - 1ull)) != 0ull)
        return 0;
    if ((at & (align - 1ull)) != 0ull || at + bytes < at)
        return 0;
    if (!(at + bytes <= img_lo || at >= img_hi))
        return 0;
    if (!(at + bytes <= blk_lo || at >= blk_hi))
        return 0;
    return 1;
}

void fgng_host_reset_session(void) {
    memset(&g_fgng, 0, sizeof(g_fgng));
    g_fgng.state = FGNG_ST_IDLE;
    g_fgng.pid_start = -1;
    ng_ui_reset();
}

void fgng_host_push_cfg(const struct vt_config *cfg) {
    if (!cfg || g_fgng.state == FGNG_ST_IDLE || g_fgng.state == FGNG_ST_ERROR)
        return;
    g_fgng.cfg_dirty = 1;
    if (g_fgng.state == FGNG_ST_RUNNING && cfg->fgng_mode != g_fgng.active_mode &&
        cfg->fgng_mode <= 2u && g_fgng.active_mode <= 2u) {
        g_fgng.pending_mode = cfg->fgng_mode;
        g_fgng.mode_change_pending = 1;
    }
}

void fgng_host_get_telemetry(struct fgng_telemetry *out) {
    if (!out)
        return;
    *out = g_fgng.telem;
}

int fgng_host_is_active(void) {
    return g_fgng.state != FGNG_ST_IDLE && g_fgng.state != FGNG_ST_ERROR;
}

#ifdef HOST_TEST

int fgng_install_launch(uint32_t pid, uint64_t base, int *frozen, int *already,
                        const struct vt_config *cfg, int is_pro, int pool_cut_ok) {
    (void)pid; (void)base; (void)frozen; (void)already;
    (void)cfg; (void)is_pro; (void)pool_cut_ok;
    return 0;
}

void fgng_host_tick(uint32_t pid, uint64_t base, const struct vt_config *cfg,
                    int cpu_temp_c, int soc_temp_c,
                    int *out_hz120_changed, int *out_hz120_val) {
    (void)pid; (void)base; (void)cfg; (void)cpu_temp_c; (void)soc_temp_c;
    if (out_hz120_changed) *out_hz120_changed = 0;
    if (out_hz120_val) *out_hz120_val = 0;
}

#else /* PS5 implementation */

/* Minimal GTA VI UI-layer descriptor profile (identical hardware AGC RGBA8 4K
 * descriptor across GTA VI 01.000-01.002 and 01.003.001). */
static const struct ng_game g_fgng_ui_game = {
    .name     = "Grand Theft Auto VI",
    .title_id = "PPSA01547",
    .version  = "01.002/01.003",
    .ui_mask  = { 0u, 0xffffff00u, ~0u, ~0u, ~0u, ~0u, ~0u, 0u },
    .ui_value = { 0u, 0xc3800000u, 0x021bc3bfu, 0x91b00facu, 0u, 0x00700000u, 0x006b0000u, 0u },
    .ui_meta  = 0x1fe0000u,
    .ui_bytes = 0x1fe0000u,
};

static unsigned long fgng_now_ms(void) {
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (unsigned long)((uint64_t)t.tv_sec * 1000ull + (uint64_t)t.tv_nsec / 1000000ull);
}

static uint64_t fgng_fnv1a(const uint8_t *p, size_t n) {
    uint64_t sum = 1469598103934665603ull;
    size_t i;
    for (i = 0; i < n; i++)
        sum = (sum ^ (uint64_t)p[i]) * 1099511628211ull;
    return sum;
}

static void fgng_set_msg(const char *msg) {
    snprintf(g_fgng.telem.status_msg, sizeof(g_fgng.telem.status_msg), "%s", msg ? msg : "");
}

static void fgng_fail(const char *msg) {
    g_fgng.held_pid = 0;
    g_fgng.state = FGNG_ST_ERROR;
    g_fgng.telem.state = FGNG_ST_ERROR;
    fgng_set_msg(msg);
    logmsg("WARN", "fgng: %s", msg);
}

/* ---- Hardened process state, ALLPROC verification & all-thread SSTOP hold ---- */

static long long fgng_proc_start_stop(uint32_t pid, int *closing, int *is_stopped, int *is_traced) {
    int mib[4] = { CTL_KERN, KERN_PROC, KERN_PROC_PID, (int)pid };
    static unsigned char buf[8192];
    size_t len = sizeof(buf);
    const struct kinfo_proc *ki;

    if (closing) *closing = 1;
    if (is_stopped) *is_stopped = 0;
    if (is_traced) *is_traced = 0;
    if ((int32_t)pid <= 0)
        return -1;
    if (sysctl(mib, 4, buf, &len, NULL, 0) != 0 || len < sizeof(struct kinfo_proc))
        return -1;
    ki = (const struct kinfo_proc *)buf;
    if ((uint32_t)ki->ki_pid != pid)
        return -1;
    if (closing)
        *closing = (ki->ki_stat == SZOMB || (ki->ki_flag & P_WEXIT) != 0) ? 1 : 0;
    if (is_stopped)
        *is_stopped = (ki->ki_stat == SSTOP) ? 1 : 0;
    if (is_traced)
        *is_traced = ((ki->ki_flag & P_TRACED) != 0) ? 1 : 0;
    return (long long)ki->ki_start.tv_sec * 1000000ll + (long long)ki->ki_start.tv_usec;
}

static int fgng_proc_gone(uint32_t pid) {
    int closing = 1;
    long long st = fgng_proc_start_stop(pid, &closing, NULL, NULL);
    if (st < 0 || closing)
        return 1;
    if (g_fgng.pid == pid && g_fgng.pid_start >= 0 && st != g_fgng.pid_start)
        return 1;
    return 0;
}

/* Verify kernel_get_proc(pid) matches the live KERNEL_ADDRESS_ALLPROC list
 * (protects against stale 100-slot proc_cache entries after PID reuse). */
static int fgng_proc_check(uint32_t pid, int require_held) {
    static uint32_t ok_pid = 0;
    static long long ok_start = -1;
    static intptr_t ok_proc = 0;
    static uint32_t bad_pid = 0;
    static long long bad_start = -1;
    int closing = 1, is_stopped = 0;
    long long start = fgng_proc_start_stop(pid, &closing, &is_stopped, NULL);
    intptr_t cached, p = 0, found = 0;
    int i;

    if (start < 0 || closing)
        return 0;
    if (pid == bad_pid && start == bad_start)
        return 0;
    if (g_fgng.pid == pid && g_fgng.pid_start >= 0 && start != g_fgng.pid_start)
        return 0;
    if (require_held && (pid != g_fgng.held_pid || !is_stopped))
        return 0;

    cached = kernel_get_proc((pid_t)pid);
    if (!cached)
        return 0;
    if (pid == ok_pid && start == ok_start && cached == ok_proc)
        return 1;

    if (kernel_copyout(KERNEL_ADDRESS_ALLPROC, &p, sizeof(p)) != 0)
        return 0;
    for (i = 0; p && !found && i < 4096; i++) {
        int32_t at_pid = 0;
        if (kernel_copyout(p + KERNEL_OFFSET_PROC_P_PID, &at_pid, sizeof(at_pid)) != 0)
            break;
        if ((uint32_t)at_pid == pid)
            found = p;
        else if (kernel_copyout(p, &p, sizeof(p)) != 0)
            break;
    }
    if (found && found == cached) {
        ok_pid = pid;
        ok_start = start;
        ok_proc = cached;
        return 1;
    }
    if (found && found != cached) {
        bad_pid = pid;
        bad_start = start;
        logmsg("WARN", "fgng: stale SDK kernel_get_proc cache for pid %u (cached=0x%llx real=0x%llx); refusing kernel op",
               pid, (unsigned long long)cached, (unsigned long long)found);
    }
    return 0;
}

static int fgng_proc_ok(uint32_t pid) {
    return fgng_proc_check(pid, 0);
}

static int fgng_proc_held(uint32_t pid) {
    return fgng_proc_check(pid, 1);
}

/* Check all threads of pid via KERN_PROC_PID | KERN_PROC_INC_THREAD:
 *  1 = every thread SSTOP (none in uninterruptible sleep)
 *  2 = every thread SSTOP or sleeping in uninterruptible kernel wait
 *  0 = at least one thread still running
 * -1 = thread records unreadable */
static int fgng_threads_held(uint32_t pid) {
    int mib[4] = { CTL_KERN, KERN_PROC, KERN_PROC_PID | KERN_PROC_INC_THREAD, (int)pid };
    size_t len = 0;
    uint8_t *buf, *p;
    int held = 1, deep = 0;

    if (sysctl(mib, 4, NULL, &len, NULL, 0) != 0 || len < sizeof(struct kinfo_proc))
        return -1;
    len += len / 4u + 1024u;
    buf = (uint8_t *)malloc(len);
    if (!buf || sysctl(mib, 4, buf, &len, NULL, 0) != 0 || len < sizeof(struct kinfo_proc)) {
        free(buf);
        return -1;
    }
    for (p = buf; held && p + sizeof(struct kinfo_proc) <= buf + len;) {
        const struct kinfo_proc *ki = (const struct kinfo_proc *)p;
        if (ki->ki_structsize < (int)sizeof(struct kinfo_proc) || (uint32_t)ki->ki_pid != pid) {
            held = -1;
            break;
        }
        if (ki->ki_stat != SSTOP) {
            held = 0;
        } else if ((ki->ki_kiflag & KI_LOCKBLOCK) ||
                   (ki->ki_wmesg[0] && (!(ki->ki_tdflags & TDF_SINTR) || (ki->ki_tdflags & TDF_SBDRY)))) {
            deep++;
        }
        p += (size_t)ki->ki_structsize;
    }
    free(buf);
    return (held == 1 && deep > 0) ? 2 : held;
}

static void fgng_resume(uint32_t pid) {
    int i;
    if (g_fgng.held_pid == pid)
        g_fgng.held_pid = 0;
    for (i = 0; i < 10; i++) {
        int closing = 1, is_stopped = 0;
        kill((pid_t)pid, SIGCONT);
        usleep(4000);
        if (fgng_proc_start_stop(pid, &closing, &is_stopped, NULL) < 0 || closing || !is_stopped)
            break;
    }
}

/* Stop pid (or verify an already-sent SIGSTOP when already_signaled=1) and
 * wait up to 500 ms until every thread reaches SSTOP. Refuses P_TRACED / dying
 * processes. Returns 1 if held safely, 0 if not (game left resumed unless
 * already_signaled). */
static int fgng_hold_ex(uint32_t pid, int already_signaled) {
    static int s_no_thread_records = 0;
    int closing = 1, is_stopped = 0, is_traced = 0;
    long long st0 = fgng_proc_start_stop(pid, &closing, &is_stopped, &is_traced);
    unsigned long t0;
    int tries = 0, unread = 0, last = 0;

    if (st0 < 0 || closing || is_traced)
        return 0;
    if (g_fgng.pid == pid && g_fgng.pid_start >= 0 && st0 != g_fgng.pid_start)
        return 0;

    if (!already_signaled) {
        if (kill((pid_t)pid, SIGSTOP) != 0)
            return 0;
    }

    t0 = fgng_now_ms();
    while (fgng_now_ms() - t0 < 500u) {
        int cl = 1, stp = 0;
        long long st = fgng_proc_start_stop(pid, &cl, &stp, NULL);
        if (st < 0 || cl || st != st0) {
            if (!already_signaled)
                fgng_resume(pid);
            return 0;
        }
        if (stp && s_no_thread_records) {
            g_fgng.held_pid = pid;
            return 1;
        }
        if (stp) {
            int th = fgng_threads_held(pid);
            last = th;
            tries++;
            if (th == -1)
                unread++;
            if (th == 1) {
                g_fgng.held_pid = pid;
                return 1;
            }
            if (th == -1 && unread == tries && tries >= FGNG_STOP_UNREAD) {
                s_no_thread_records = 1;
                g_fgng.held_pid = pid;
                return 1;
            }
        } else {
            last = 0;
        }
        usleep(2000);
    }

    if (last == 2 || (last == -1 && tries > 0 && unread == tries)) {
        if (last == -1)
            s_no_thread_records = 1;
        g_fgng.held_pid = pid;
        return 1;
    }

    if (!already_signaled)
        fgng_resume(pid);
    return 0;
}

static int fgng_hold(uint32_t pid) {
    return fgng_hold_ex(pid, 0);
}

/* ---- Zero-page / COW-safe RW .bss writes & fenced access ---- */

static int fgng_fence_ok(uint32_t pid) {
    uint64_t magic = 0ull;
    if (!g_fgng.fenced || !g_fgng.shared_at)
        return 1;
    if (proc_read(pid, g_fgng.shared_at + NG_LAUNCH_OFFSET, (uint8_t *)&magic, 8u) != 0)
        return 0;
    return (magic == NG_LAUNCH_MAGIC) ? 1 : 0;
}

/* Write to RW .bss (shared_at): ALWAYS tries mdbg_copyin() FIRST so the kernel
 * properly triggers Copy-on-Write on untouched demand-zero pages (never touching
 * the global shared zero page!), then verifies readback with inverted sentinel.
 * Falls back to ptwalk_write_rw_only() (STRICTLY requiring PTE_RW == 1) ONLY
 * if mdbg_copyin() itself returns an error. */
static int fgng_wr_rw(uint32_t pid, uint64_t at, const void *buf, size_t n) {
    const uint8_t *src = (const uint8_t *)buf;
    uint8_t back[0x1000];

    if (!buf || n == 0u)
        return 0;
    if (fgng_proc_gone(pid) || !fgng_proc_ok(pid) || !fgng_fence_ok(pid))
        return -1;

    while (n > 0u) {
        size_t k = 0x1000u - (size_t)(at & 0xfffu);
        size_t i;
        int ok = 0;
        if (k > n)
            k = n;

        int mdbg_rc = -1, ptw_rc = -1;
        /* 1. Safe kernel COW write via mdbg_copyin() + inverted-sentinel readback */
        mdbg_rc = mdbg_copyin((pid_t)pid, src, (intptr_t)at, k);
        if (mdbg_rc == 0) {
            for (i = 0; i < k; i++)
                back[i] = (uint8_t)~src[i];
            if (mdbg_copyout((pid_t)pid, (intptr_t)at, back, k) == 0 &&
                memcmp(back, src, k) == 0) {
                ok = 1;
            }
        }

        /* 2. Fallback ONLY if mdbg_copyin failed AND hardware PTE already has RW=1 */
        if (!ok) {
            if (!fgng_proc_gone(pid) && fgng_proc_ok(pid) && fgng_fence_ok(pid)) {
                ptw_rc = ptwalk_write_rw_only(pid, at, src, k);
                if (ptw_rc == PTWALK_OK) {
                    for (i = 0; i < k; i++)
                        back[i] = (uint8_t)~src[i];
                    if (mdbg_copyout((pid_t)pid, (intptr_t)at, back, k) == 0 &&
                        memcmp(back, src, k) == 0) {
                        ok = 1;
                    }
                }
            }
        }

        if (!ok) {
            logmsg("WARN", "fgng: rw_write failed at 0x%llx (%zu B): mdbg_rc=%d ptw_rc=%d pte_rw=%d",
                   (unsigned long long)at, k, mdbg_rc, ptw_rc, ptwalk_is_writable_pte(pid, at));
            return -1;
        }

        at += k;
        src += k;
        n -= k;
    }
    return 0;
}

/* Adapters for uiscan.c (uses pid_t & size_t) */
static int fgng_ui_rd(pid_t pid, uint64_t at, void *buf, size_t n) {
    uint8_t *dst = (uint8_t *)buf;
    if (fgng_proc_gone((uint32_t)pid))
        return -1;
    while (n > 0u) {
        uint32_t chunk = (n > 0x10000u) ? 0x10000u : (uint32_t)n;
        if (proc_read((uint32_t)pid, at, dst, chunk) != 0)
            return -1;
        at += chunk;
        dst += chunk;
        n -= chunk;
    }
    return 0;
}

static int fgng_ui_wr(pid_t pid, uint64_t at, const void *buf, size_t n) {
    return fgng_wr_rw((uint32_t)pid, at, buf, n);
}

/* Verify VMA covering [lo .. lo + len) is mapped RW and NOT executable via sysctl. */
static int fgng_vma_check_rw(uint32_t pid, uint64_t lo, uint64_t len, uint32_t *out_prot) {
    int mib[4] = { CTL_KERN, KERN_PROC, KERN_PROC_VMMAP, (int)pid };
    size_t vm_sz = 0;
    uint8_t *vm_buf, *ptr;
    uint64_t hi = lo + len;
    int ok = 0;

    if (out_prot) *out_prot = 0u;
    if (!lo || !len || hi < lo)
        return 0;
    if (sysctl(mib, 4, NULL, &vm_sz, NULL, 0) != 0 || vm_sz == 0u)
        return 0;
    vm_sz += vm_sz / 4u + 4096u;
    vm_buf = (uint8_t *)malloc(vm_sz);
    if (!vm_buf)
        return 0;
    if (sysctl(mib, 4, vm_buf, &vm_sz, NULL, 0) != 0) {
        free(vm_buf);
        return 0;
    }
    for (ptr = vm_buf; ptr + offsetof(struct kinfo_vmentry, kve_path) <= vm_buf + vm_sz;) {
        struct kinfo_vmentry *kv = (struct kinfo_vmentry *)ptr;
        if (kv->kve_structsize <= 0 || ptr + (size_t)kv->kve_structsize > vm_buf + vm_sz)
            break;
        ptr += (size_t)kv->kve_structsize;
        if (lo >= kv->kve_start && hi <= kv->kve_end) {
            uint32_t prot = (uint32_t)kv->kve_protection;
            if (out_prot) *out_prot = prot;
            ok = (((prot & (KVME_PROT_READ | KVME_PROT_WRITE)) == (KVME_PROT_READ | KVME_PROT_WRITE)) &&
                  !(prot & KVME_PROT_EXEC)) ? 1 : 0;
            break;
        }
    }
    free(vm_buf);
    return ok;
}

static int fgng_hook_slot64_held(uint32_t pid, uint64_t slot_va, uint64_t orig_fn, uint64_t hook_va) {
    uint64_t rb = 0ull;
    if (!fgng_proc_held(pid))
        return 0;
    if (proc_write(pid, slot_va, (const uint8_t *)&hook_va, 8u) == 0 &&
        proc_read(pid, slot_va, (uint8_t *)&rb, 8u) == 0 && rb == hook_va)
        return 1;
    proc_write(pid, slot_va, (const uint8_t *)&orig_fn, 8u);
    return 0;
}

/* Symbol lookup — STRICTLY called ONLY while game is held stopped (fgng_proc_held). */
static uint64_t fgng_sym_held(uint32_t pid, const char *const *libs, const char *name, const char *nid) {
    int i;
    for (i = 0; libs[i] != NULL; i++) {
        uint32_t h = 0u;
        intptr_t at = 0;
        if (!fgng_proc_held(pid))
            return 0ull;
        if (kernel_dynlib_handle((pid_t)pid, libs[i], &h) != 0 || h == 0u)
            continue;
        if (!fgng_proc_held(pid))
            return 0ull;
        if (name)
            at = kernel_dynlib_dlsym((pid_t)pid, h, name);
        if (!at && nid && fgng_proc_held(pid))
            at = kernel_dynlib_resolve((pid_t)pid, h, nid);
        if (at)
            return (uint64_t)at;
    }
    return 0ull;
}

static int fgng_find_got_slot(uint32_t pid, uint64_t base, uint64_t target_fn, uint64_t hook_va,
                              uint64_t *out_slot_va, int *out_already) {
    const struct vt_build_profile *prof = vt_profile_get();
    uint64_t page[512];
    uint32_t rva;

    if (out_slot_va) *out_slot_va = 0ull;
    if (out_already) *out_already = 0;
    if (!target_fn || !prof->got_start_rva || prof->got_end_rva <= prof->got_start_rva)
        return 0;

    for (rva = prof->got_start_rva; rva < prof->got_end_rva; rva += (uint32_t)sizeof(page)) {
        uint32_t chunk = (prof->got_end_rva - rva < (uint32_t)sizeof(page))
                         ? (prof->got_end_rva - rva) : (uint32_t)sizeof(page);
        uint32_t i, n = chunk / 8u;
        if (proc_read(pid, base + rva, (uint8_t *)page, chunk) != 0)
            continue;
        for (i = 0u; i < n; i++) {
            if (hook_va && page[i] == hook_va) {
                if (out_slot_va) *out_slot_va = base + rva + (uint64_t)i * 8u;
                if (out_already) *out_already = 1;
                return 1;
            }
            if (page[i] == target_fn) {
                if (out_slot_va) *out_slot_va = base + rva + (uint64_t)i * 8u;
                return 1;
            }
        }
    }
    return 0;
}

static int fgng_write_core_img(void) {
    char tmp[128];
    FILE *f;
    size_t wrote;

    mkdir(FGNG_DATA_DIR, 0777);
    chmod(FGNG_DATA_DIR, 0777);
    mkdir(FGNG_DATA_DIR "/state", 0777);
    chmod(FGNG_DATA_DIR "/state", 0777);
    snprintf(tmp, sizeof(tmp), "%s.tmp", FGNG_CORE_IMG_PATH);
    f = fopen(tmp, "wb");
    if (!f)
        return -1;
    wrote = fwrite(FGNG_NG_CORE_IMG, 1u, FGNG_NG_CORE_IMG_LEN, f);
    if (fclose(f) != 0 || wrote != FGNG_NG_CORE_IMG_LEN) {
        unlink(tmp);
        return -1;
    }
    chmod(tmp, 0666);
    if (rename(tmp, FGNG_CORE_IMG_PATH) != 0) {
        unlink(tmp);
        return -1;
    }
    chmod(FGNG_CORE_IMG_PATH, 0666);
    return 0;
}

/* Ask stub.c to release s.region (stop=1), wait briefly for NG_ST_STOPPED, then
 * safely unhook flip/apply/pad slots so the game stays clean with zero leaked RAM. */
static void fgng_unhook_core_hooks(uint32_t pid) {
    if (g_fgng.shared_at && !fgng_proc_gone(pid)) {
        uint32_t stop_req = 1u;
        int w;
        if (fgng_wr_rw(pid, g_fgng.shared_at + offsetof(struct ng_shared, stop),
                       &stop_req, sizeof(stop_req)) == 0) {
            for (w = 0; w < 15 && !fgng_proc_gone(pid); w++) {
                uint32_t st = 0u;
                if (proc_read(pid, g_fgng.shared_at + offsetof(struct ng_shared, state),
                              (uint8_t *)&st, sizeof(st)) == 0 && st == NG_ST_STOPPED)
                    break;
                usleep(20000);
            }
        }
    }
    if (!g_fgng.flip_slot_va && !g_fgng.apply_hooked && !g_fgng.pad_hooked)
        return;
    if (!fgng_hold(pid))
        return;
    if (fgng_proc_held(pid)) {
        if (g_fgng.flip_slot_va && g_fgng.flip_orig)
            proc_write(pid, g_fgng.flip_slot_va, (const uint8_t *)&g_fgng.flip_orig, 8u);
        if (g_fgng.apply_hooked && g_fgng.apply_slot_va && g_fgng.apply_orig)
            proc_write(pid, g_fgng.apply_slot_va, (const uint8_t *)&g_fgng.apply_orig, 8u);
        if (g_fgng.pad_hooked && g_fgng.pad_slot_va && g_fgng.pad_orig)
            proc_write(pid, g_fgng.pad_slot_va, (const uint8_t *)&g_fgng.pad_orig, 8u);
    }
    fgng_resume(pid);
    g_fgng.flip_slot_va = 0ull;
    g_fgng.apply_hooked = 0;
    g_fgng.pad_hooked   = 0;
}

static const char *const k_kern_libs[]  = { "libkernel.sprx", "libkernel_sys.sprx", "libkernel_web.sprx", NULL };
static const char *const k_video_libs[] = { "libSceVideoOut.sprx", NULL };
static const char *const k_agc_libs[]   = { "libSceAgc.sprx", "libSceAgc.prx", NULL };
static const char *const k_pad_libs[]   = { "libScePad.sprx", NULL };

int fgng_install_launch(uint32_t pid, uint64_t base, int *frozen, int *already,
                        const struct vt_config *cfg, int is_pro, int pool_cut_ok) {
    const struct vt_build_profile *prof = vt_profile_get();
    uint8_t bundle[FGNG_BUNDLE_SIZE];
    uint8_t cur_bundle[FGNG_BUNDLE_SIZE];
    struct ng_launch l;
    uint64_t shared_at, launch_at, img_end, cave_va = 0ull, cur_reg = 0ull, fn_reg = 0ull;
    unsigned tries;
    int closing = 1;

    fgng_host_reset_session();
    if (already) *already = 0;

    if (!prof->has_fg_runtime || !prof->fgng_shared_rva || !prof->vo_reg_bufs2_got_rva) {
        fgng_fail("FGNG offsets unavailable for this game build");
        return 0;
    }

    shared_at = base + prof->fgng_shared_rva;
    launch_at = shared_at + NG_LAUNCH_OFFSET;
    img_end   = base + (prof->fgng_image_end_rva ? prof->fgng_image_end_rva : 0x0f000000ull);
    g_fgng.pid = pid;
    g_fgng.pid_start = fgng_proc_start_stop(pid, &closing, NULL, NULL);
    if (g_fgng.pid_start < 0 || closing) {
        fgng_fail("Game process exited before FGNG launch hook");
        return 0;
    }
    g_fgng.base = base;
    g_fgng.shared_at = shared_at;
    g_fgng.is_pro = is_pro ? 1 : 0;
    g_fgng.active_mode = (cfg && cfg->fgng_mode <= 3u) ? cfg->fgng_mode : 0u;
    g_fgng.telem.generator = cfg ? cfg->fgng_generator : 0u;
    g_fgng.telem.mode = g_fgng.active_mode;

    /* Wait for RegisterBuffers2 GOT slot to hold an external library address using
     * ONLY safe mdbg_copyout() (ZERO kernel_dynlib_* calls on a running game!). */
    for (tries = 0u; tries < FORCE120_SYM_TRIES; tries++) {
        if (proc_read(pid, base + prof->vo_reg_bufs2_got_rva, (uint8_t *)&cur_reg, 8u) == 0 &&
            cur_reg != 0ull) {
            struct ng_launch existing;
            if (proc_read(pid, launch_at, (uint8_t *)&existing, (uint32_t)sizeof(existing)) == 0 &&
                existing.magic == NG_LAUNCH_MAGIC) {
                break;
            }
            if (cur_reg < base || cur_reg >= img_end)
                break;
        }
        if (*frozen) {
            fgng_resume(pid);
            *frozen = 0;
        }
        if (fgng_proc_gone(pid))
            return 0;
        usleep(FORCE120_SYM_USEC);
    }

    if (!cur_reg) {
        fgng_fail("RegisterBuffers2 GOT slot not linked in time");
        return 0;
    }

    /* Ensure the game is truly held in all-thread SSTOP before ANY kernel_dynlib_*
     * or cave/GOT write. */
    if (!fgng_hold_ex(pid, *frozen ? 1 : 0)) {
        if (*frozen) {
            fgng_resume(pid);
            *frozen = 0;
        }
        fgng_fail("Could not hold game stopped safely for FGNG launch hook");
        return 0;
    }
    *frozen = 1;

    if (!fgng_proc_held(pid)) {
        fgng_fail("Stale/invalid kernel proc record; aborting FGNG safely");
        return 0;
    }

    /* Check for existing FGNG session (ViceTuner restarted while game stayed open) */
    {
        struct ng_launch existing;
        struct ng_shared sh_existing;
        if (proc_read(pid, launch_at, (uint8_t *)&existing, (uint32_t)sizeof(existing)) == 0 &&
            existing.magic == NG_LAUNCH_MAGIC) {
            if (proc_read(pid, base + prof->vo_reg_bufs2_got_rva, (uint8_t *)&cur_reg, 8u) == 0)
                g_fgng.cave_va = cur_reg - FGNG_OFF_REGSTUB;
            g_fgng.fenced = 1;
            g_fgng.hz120_granted = (ng_launch_120hz(&existing) == 1) ? 1 : 0;
            g_fgng.telem.hz120_granted = (uint32_t)g_fgng.hz120_granted;
            if (already) *already = 1;
            if (proc_read(pid, shared_at, (uint8_t *)&sh_existing, (uint32_t)sizeof(sh_existing)) == 0 &&
                sh_existing.magic == NG_SHARED_MAGIC && sh_existing.state == NG_ST_RUNNING) {
                g_fgng.state = FGNG_ST_RUNNING;
                g_fgng.telem.state = FGNG_ST_RUNNING;
                g_fgng.ui_on = 1;
                g_fgng.held_pid = 0;
                fgng_set_msg("Re-attached to active FGNG core");
                logmsg("OK", "fgng: re-attached to running FGNG session (base=0x%llx)",
                       (unsigned long long)shared_at);
                return 1;
            }
            if (existing.expanded) {
                g_fgng.held_pid = 0;
                g_fgng.state = FGNG_ST_WAIT_FLIP;
                g_fgng.telem.state = FGNG_ST_WAIT_FLIP;
                g_fgng.state_t0_ms = fgng_now_ms();
                fgng_set_msg("Re-attached; waiting for 3D render");
                logmsg("OK", "fgng: re-attached launch block (expanded=%u)", existing.expanded);
                return 1;
            }
        }
    }

    /* Resolve RegisterBuffers2 + direct-memory symbols STRICTLY inside SSTOP hold */
    fn_reg = fgng_sym_held(pid, k_video_libs, "sceVideoOutRegisterBuffers2", NULL);
    if (!fn_reg) {
        fgng_fail("libSceVideoOut RegisterBuffers2 symbol not found");
        return 0;
    }
    if (proc_read(pid, base + prof->vo_reg_bufs2_got_rva, (uint8_t *)&cur_reg, 8u) != 0 ||
        cur_reg != fn_reg) {
        fgng_fail("RegisterBuffers2 GOT already hooked or mismatch");
        return 0;
    }

    /* Check 4 KB trailing spare page is clean zeroed RW memory before writing */
    {
        uint8_t spare[0x1000];
        uint32_t i;
        if (proc_read(pid, shared_at, spare, (uint32_t)sizeof(spare)) != 0) {
            fgng_fail("Could not read FGNG spare page");
            return 0;
        }
        for (i = 0u; i < sizeof(spare); i++) {
            if (spare[i] != 0u) {
                fgng_fail("FGNG spare page already occupied (another mod active)");
                return 0;
            }
        }
    }

    /* Build combined 4-stub PIC bundle (regstub + stub + applystub + padstub) */
    if (!fgng_build_stub_bundle(bundle, shared_at,
                                FGNG_NG_REGSTUB_BIN,   FGNG_NG_REGSTUB_BIN_LEN,
                                FGNG_NG_STUB_BIN,      FGNG_NG_STUB_BIN_LEN,
                                FGNG_NG_APPLYSTUB_BIN, FGNG_NG_APPLYSTUB_BIN_LEN,
                                FGNG_NG_PADSTUB_BIN,   FGNG_NG_PADSTUB_BIN_LEN)) {
        fgng_fail("Failed to build FGNG stub bundle");
        return 0;
    }

    /* Find one clean PF_X cave (prefers private libc.prx tail, falls back to eboot tail) */
    if (!find_clean_exec_cave(pid, base, bundle, sizeof(bundle), (size_t)-1, &cave_va)) {
        fgng_fail("No clean PF_X cave found for FGNG stubs (4352 B)");
        return 0;
    }

    /* Resolve direct memory + VideoOut output symbols for regstub (under SSTOP hold) */
    memset(&l, 0, sizeof(l));
    l.magic               = NG_LAUNCH_MAGIC;
    l.fn_register         = fn_reg;
    l.fn_alloc_direct     = fgng_sym_held(pid, k_kern_libs, "sceKernelAllocateDirectMemory", NULL);
    l.fn_map_direct       = fgng_sym_held(pid, k_kern_libs, "sceKernelMapDirectMemory", NULL);
    l.fn_munmap           = fgng_sym_held(pid, k_kern_libs, "sceKernelMunmap", NULL);
    l.fn_release_direct   = fgng_sym_held(pid, k_kern_libs, "sceKernelReleaseDirectMemory", NULL);
    l.fn_output_supported = fgng_sym_held(pid, k_video_libs, "sceVideoOutIsOutputSupported", NULL);
    l.fn_configure_output = fgng_sym_held(pid, k_video_libs, "sceVideoOutConfigureOutput", NULL);
    l.direct_end          = (uint64_t)sceKernelGetDirectMemorySize();
    l.block_bytes         = FGNG_DISPLAY_BYTES;
    l.blocks_want         = pool_cut_ok ? NG_LAUNCH_BLOCKS : 0u;
    l.display_want        = NG_LAUNCH_SHOWN;
    l.hz_want             = (cfg && ng_mode_asks_120hz((int)cfg->fgng_mode) &&
                             cfg->refresh_hz != REFRESH_HZ_60) ? 1u : 0u;
    l.menu_bytes          = 0ull; /* Web UI managed by ViceTuner */

    if (!l.fn_alloc_direct || !l.fn_map_direct || !l.fn_munmap || !l.fn_release_direct) {
        fgng_fail("libkernel direct-memory symbols unavailable");
        return 0;
    }

    /* Stage /data/ps5-fg-ng/core.img for the in-game stub to read */
    if (fgng_write_core_img() != 0) {
        fgng_fail("Failed writing /data/ps5-fg-ng/core.img");
        return 0;
    }
    g_fgng.image_sum = fgng_fnv1a(FGNG_NG_CORE_IMG, FGNG_NG_CORE_IMG_LEN);

    /* Write launch block via COW-safe fgng_wr_rw() (mdbg_copyin FIRST — NEVER DMAP
     * onto a read-only shared zero page!), then write stub bundle, then commit GOT. */
    if (fgng_wr_rw(pid, launch_at, &l, sizeof(l)) != 0) {
        fgng_fail("COW-safe launch block write failed (page may be read-only)");
        return 0;
    }
    if (!fgng_proc_held(pid) ||
        proc_write(pid, cave_va, bundle, (uint32_t)sizeof(bundle)) != 0 ||
        proc_read(pid, cave_va, cur_bundle, (uint32_t)sizeof(cur_bundle)) != 0 ||
        memcmp(cur_bundle, bundle, sizeof(bundle)) != 0) {
        fgng_fail("Failed writing FGNG stub bundle to PF_X cave");
        return 0;
    }
    if (!fgng_hook_slot64_held(pid, base + prof->vo_reg_bufs2_got_rva, fn_reg, cave_va + FGNG_OFF_REGSTUB)) {
        fgng_fail("Failed hooking RegisterBuffers2 GOT for FGNG");
        return 0;
    }

    g_fgng.held_pid    = 0; /* caller (gtavi-unlockfps.c) resumes *frozen */
    g_fgng.cave_va     = cave_va;
    g_fgng.reg_slot_va = base + prof->vo_reg_bufs2_got_rva;
    g_fgng.reg_orig    = fn_reg;
    g_fgng.fenced      = 1;
    g_fgng.state       = FGNG_ST_WAIT_REG;
    g_fgng.telem.state = FGNG_ST_WAIT_REG;
    g_fgng.state_t0_ms = fgng_now_ms();
    fgng_set_msg("Launch hook armed; waiting for display buffers");
    logmsg("OK", "fgng: launch armed (profile=%s, shared=0x%llx, pte_rw=%d, cave=0x%llx, pool_cut=%d, hz_want=%u, reg=0x%llx)",
           prof->name, (unsigned long long)shared_at, ptwalk_is_writable_pte(pid, launch_at),
           (unsigned long long)cave_va, pool_cut_ok, l.hz_want, (unsigned long long)fn_reg);
    return 1;
}

/* Determine which upscaler vtable slot (PSSR vs TAA2U) to hook for FGNG applystub. */
static int fgng_pick_upscaler(uint32_t pid, uint64_t base, const struct vt_config *cfg,
                              int *out_is_pssr, uint64_t *out_slot_va, uint64_t *out_orig_va) {
    const struct vt_build_profile *prof = vt_profile_get();
    int want_pssr = (g_fgng.is_pro && (!cfg || !cfg->pro_taa2u)) ? 1 : 0;

    /* Exact active upscaler pointer check (mapped on both 01.000-01.002 and 01.003.001) */
    if (prof->fgng_upscaler_active_rva != 0u) {
        uint64_t obj = 0ull, tbl = 0ull;
        if (proc_read(pid, base + prof->fgng_upscaler_active_rva, (uint8_t *)&obj, 8u) == 0 &&
            obj > base && proc_read(pid, obj, (uint8_t *)&tbl, 8u) == 0 && tbl > base) {
            uint64_t slot13 = tbl + 13ull * 8ull;
            uint64_t cur = 0ull;
            if (proc_read(pid, slot13, (uint8_t *)&cur, 8u) == 0) {
                if (cur == base + prof->pssr_exec_rva) {
                    *out_is_pssr = 1;
                    *out_slot_va = slot13;
                    *out_orig_va = base + prof->pssr_exec_rva;
                    return 1;
                }
                if (cur == base + prof->taa2u_exec_rva) {
                    *out_is_pssr = 0;
                    *out_slot_va = slot13;
                    *out_orig_va = base + prof->taa2u_exec_rva;
                    return 1;
                }
            }
        }
    }

    /* Profile-driven fallback */
    {
        uint64_t slot_p = base + prof->pssr_exec_vtable_rva;
        uint64_t orig_p = base + prof->pssr_exec_rva;
        uint64_t slot_t = base + prof->taa2u_exec_vtable_rva;
        uint64_t orig_t = base + prof->taa2u_exec_rva;
        uint64_t cur_p = 0ull, cur_t = 0ull;
        int ok_p = prof->pssr_exec_vtable_rva &&
                   proc_read(pid, slot_p, (uint8_t *)&cur_p, 8u) == 0 && cur_p == orig_p;
        int ok_t = prof->taa2u_exec_vtable_rva &&
                   proc_read(pid, slot_t, (uint8_t *)&cur_t, 8u) == 0 && cur_t == orig_t;
        if (want_pssr && ok_p) {
            *out_is_pssr = 1; *out_slot_va = slot_p; *out_orig_va = orig_p;
            return 1;
        }
        if (!want_pssr && ok_t) {
            *out_is_pssr = 0; *out_slot_va = slot_t; *out_orig_va = orig_t;
            return 1;
        }
        if (ok_p) { *out_is_pssr = 1; *out_slot_va = slot_p; *out_orig_va = orig_p; return 1; }
        if (ok_t) { *out_is_pssr = 0; *out_slot_va = slot_t; *out_orig_va = orig_t; return 1; }
    }
    return 0;
}

static int fgng_attach_core(uint32_t pid, uint64_t base, const struct vt_config *cfg) {
    const struct vt_build_profile *prof = vt_profile_get();
    const struct ng_core_head *head = (const struct ng_core_head *)(const void *)FGNG_NG_CORE_IMG;
    struct ng_shared s;
    struct ng_pace pace;
    struct ng_text txt;
    struct ng_apply app;
    struct ng_pad pad;
    uint64_t img_end = base + (prof->fgng_image_end_rva ? prof->fgng_image_end_rva : 0x0f000000ull);
    uint64_t fn_dcb_flip = 0ull, flip_slot = 0ull, cur_flip = 0ull;
    uint64_t fn_pad_read = 0ull, pad_slot = 0ull, cur_pad = 0ull;
    uint64_t apply_slot = 0ull, apply_orig = 0ull;
    int flip_already = 0, pad_already = 0, is_pssr = 0, have_upscaler = 0;

    if (FGNG_NG_CORE_IMG_LEN < sizeof(*head) ||
        head->magic != NG_CORE_MAGIC || head->image_bytes != FGNG_NG_CORE_IMG_LEN) {
        fgng_fail("Embedded FGNG core.img header invalid");
        return -1;
    }

    /* Fast non-invasive check using ONLY safe mdbg_copyout on known flip GOT slot
     * (ZERO kernel_dynlib_* calls on the running process!). */
    if (prof->fgng_flip_got_rva != 0u) {
        flip_slot = base + prof->fgng_flip_got_rva;
        if (proc_read(pid, flip_slot, (uint8_t *)&cur_flip, 8u) != 0 || !cur_flip)
            return 0;
        if (cur_flip >= base && cur_flip < img_end)
            return 0; /* PLT lazy-unlinked; wait until first 3D frame draws */
    }

    /* Acquire verified all-thread SSTOP hold before ANY kernel_dynlib_* or writes */
    if (!fgng_hold(pid))
        return 0; /* retry next poll */

    if (!fgng_proc_held(pid)) {
        fgng_resume(pid);
        return 0;
    }

    fn_dcb_flip = fgng_sym_held(pid, k_agc_libs, "sceAgcDcbSetFlip", NULL);
    if (!fn_dcb_flip)
        fn_dcb_flip = fgng_sym_held(pid, k_agc_libs, "sceAgcAcbSetFlip", NULL);
    if (!fn_dcb_flip) {
        fgng_resume(pid);
        return 0;
    }

    if (flip_slot != 0ull) {
        if (proc_read(pid, flip_slot, (uint8_t *)&cur_flip, 8u) != 0) {
            fgng_resume(pid);
            return 0;
        }
        if (cur_flip == g_fgng.cave_va + FGNG_OFF_STUB) {
            flip_already = 1;
        } else if (cur_flip != fn_dcb_flip) {
            /* Fall back to GOT scan in case build shifted */
            flip_slot = 0ull;
            fgng_find_got_slot(pid, base, fn_dcb_flip, g_fgng.cave_va + FGNG_OFF_STUB,
                               &flip_slot, &flip_already);
        }
    } else {
        fgng_find_got_slot(pid, base, fn_dcb_flip, g_fgng.cave_va + FGNG_OFF_STUB,
                           &flip_slot, &flip_already);
    }

    if (!flip_slot) {
        fgng_resume(pid);
        return 0;
    }

    memset(&s, 0, sizeof(s));
    memset(&pace, 0, sizeof(pace));
    memset(&txt, 0, sizeof(txt));
    memset(&app, 0, sizeof(app));
    memset(&pad, 0, sizeof(pad));

    s.magic             = NG_SHARED_MAGIC;
    s.abi               = NG_ABI_VERSION;
    s.state             = NG_ST_ARMED;
    s.fn_flip           = fn_dcb_flip;
    s.fn_alloc_direct   = fgng_sym_held(pid, k_kern_libs, "sceKernelAllocateDirectMemory", NULL);
    s.fn_map_direct     = fgng_sym_held(pid, k_kern_libs, "sceKernelMapDirectMemory", NULL);
    s.fn_avail_direct   = fgng_sym_held(pid, k_kern_libs, "sceKernelAvailableDirectMemorySize", NULL);
    s.fn_munmap         = fgng_sym_held(pid, k_kern_libs, "sceKernelMunmap", NULL);
    s.fn_release_direct = fgng_sym_held(pid, k_kern_libs, "sceKernelReleaseDirectMemory", NULL);
    s.fn_open           = fgng_sym_held(pid, k_kern_libs, "open", NULL);
    s.fn_read           = fgng_sym_held(pid, k_kern_libs, "read", NULL);
    s.fn_close          = fgng_sym_held(pid, k_kern_libs, "close", NULL);
    s.fn_usleep         = fgng_sym_held(pid, k_kern_libs, "sceKernelUsleep", NULL);
    s.fn_cb_nop         = fgng_sym_held(pid, k_agc_libs,  "sceAgcCbNop", "LtTouSCZjHM");
    s.fn_flip_status    = fgng_sym_held(pid, k_video_libs, "sceVideoOutGetFlipStatus", NULL);
    s.fn_set_flip_rate  = fgng_sym_held(pid, k_video_libs, "sceVideoOutSetFlipRate", NULL);
    s.fn_wait_vblank    = fgng_sym_held(pid, k_video_libs, "sceVideoOutWaitVblank", NULL);

    if (!s.fn_alloc_direct || !s.fn_map_direct || !s.fn_munmap || !s.fn_release_direct ||
        !s.fn_open || !s.fn_read || !s.fn_close || !s.fn_cb_nop || !s.fn_wait_vblank) {
        fgng_resume(pid);
        logmsg("WARN", "fgng: missing symbols alloc=%d map=%d mun=%d rel=%d open=%d read=%d close=%d nop=%d vbl=%d",
               !!s.fn_alloc_direct, !!s.fn_map_direct, !!s.fn_munmap, !!s.fn_release_direct,
               !!s.fn_open, !!s.fn_read, !!s.fn_close, !!s.fn_cb_nop, !!s.fn_wait_vblank);
        fgng_fail("Required PS5 symbols (libkernel / libSceAgc / VideoOut) missing");
        return -1;
    }

    s.launch_at      = g_fgng.shared_at + NG_LAUNCH_OFFSET;
    s.stay           = 1u;
    s.fg_hold        = 0u;
    s.tsc_hz         = sceKernelGetTscFrequency();
    fgng_fill_ng_cfg((struct ng_cfg *)&s.cfg, cfg);
    s.cfg_set        = 1u;
    s.run_mode       = (int32_t)g_fgng.active_mode;
    s.run_force      = 1;
    s.run_limit_back = 0;
    s.run_flip_wide  = 0;
    s.direct_end     = (uint64_t)sceKernelGetDirectMemorySize();
    s.region_bytes   = (head->memory_bytes + 0x1ffffull) & ~0x1ffffull;
    s.image_bytes    = head->image_bytes;
    s.entry_offset   = head->entry_offset;
    s.hdr_test       = NG_HDR_TEST_NONE;
    if (prof->g_target_frame_sec_rva != 0u) {
        s.step_at    = base + prof->g_target_frame_sec_rva;
        s.step_stock = FGNG_STOCK_STEP_BITS;
    }
    if (prof->g_applied_framelock_rva != 0u)
        s.rate_own_at = base + prof->g_applied_framelock_rva;
    snprintf(s.image_path, sizeof(s.image_path), "%s", FGNG_CORE_IMG_PATH);

    g_fgng.region_bytes = s.region_bytes;
    memcpy(&g_fgng.cfg_sent, (const void *)&s.cfg, sizeof(g_fgng.cfg_sent));

    /* VRR even-flip pacer block */
    pace.magic            = NG_PACE_MAGIC;
    pace.fn_submit_flip   = fgng_sym_held(pid, k_video_libs, "sceVideoOutSubmitFlip", NULL);
    pace.fn_thread_create = fgng_sym_held(pid, k_kern_libs, "scePthreadCreate", NULL);
    pace.fn_thread_join   = fgng_sym_held(pid, k_kern_libs, "scePthreadJoin", NULL);

    /* Text/overlay info block */
    txt.magic = NG_TEXT_MAGIC;
    snprintf(txt.version, sizeof(txt.version), "VT-FGNG 1.0.0");

    /* Write auxiliary blocks first via COW-safe fgng_wr_rw() */
    fgng_wr_rw(pid, g_fgng.shared_at + NG_TEXT_OFFSET, &txt, sizeof(txt));
    fgng_wr_rw(pid, g_fgng.shared_at + NG_PACE_OFFSET, &pace, sizeof(pace));

    /* Hook active upscaler vtable slot 13 -> applystub */
    have_upscaler = fgng_pick_upscaler(pid, base, cfg, &is_pssr, &apply_slot, &apply_orig);
    if (have_upscaler) {
        app.magic       = NG_APPLY_MAGIC;
        app.fn_original = apply_orig;
        if (!is_pssr && prof->fgng_taa2u_obj_rva != 0u) {
            app.fov_object = base + prof->fgng_taa2u_obj_rva;
            app.fov_last   = 0xa0u;
        }
        if (fgng_wr_rw(pid, g_fgng.shared_at + NG_APPLY_OFFSET, &app, sizeof(app)) == 0 &&
            fgng_hook_slot64_held(pid, apply_slot, apply_orig, g_fgng.cave_va + FGNG_OFF_APPLYSTUB)) {
            g_fgng.apply_hooked  = 1;
            g_fgng.apply_is_pssr = is_pssr;
            g_fgng.apply_slot_va = apply_slot;
            g_fgng.apply_orig    = apply_orig;
            g_fgng.ui_on         = ng_ui_begin(&g_fgng_ui_game, (pid_t)pid,
                                               g_fgng.shared_at + NG_UI_OFFSET, fgng_ui_wr);
            logmsg("OK", "fgng: hooked %s::Execute vtable 0x%llx -> applystub",
                   is_pssr ? "PSSR" : "TAA2U", (unsigned long long)apply_slot);
        }
    } else {
        logmsg("WARN", "fgng: upscaler vtable not matched yet (will run mix fallback or retry)");
    }

    /* Hook scePadReadState GOT -> padstub (for Anti-Lag) using known slot first */
    fn_pad_read = fgng_sym_held(pid, k_pad_libs, "scePadReadState", "YndgXqQVV7c");
    if (fn_pad_read) {
        if (prof->fgng_pad_got_rva != 0u &&
            proc_read(pid, base + prof->fgng_pad_got_rva, (uint8_t *)&cur_pad, 8u) == 0) {
            if (cur_pad == g_fgng.cave_va + FGNG_OFF_PADSTUB) {
                pad_slot = base + prof->fgng_pad_got_rva;
                pad_already = 1;
            } else if (cur_pad == fn_pad_read) {
                pad_slot = base + prof->fgng_pad_got_rva;
            }
        }
        if (!pad_slot)
            fgng_find_got_slot(pid, base, fn_pad_read, g_fgng.cave_va + FGNG_OFF_PADSTUB,
                               &pad_slot, &pad_already);
        if (pad_slot) {
            pad.magic       = NG_PAD_MAGIC;
            pad.fn_original = fn_pad_read;
            if (fgng_wr_rw(pid, g_fgng.shared_at + NG_PAD_OFFSET, &pad, sizeof(pad)) == 0 &&
                (pad_already || fgng_hook_slot64_held(pid, pad_slot, fn_pad_read, g_fgng.cave_va + FGNG_OFF_PADSTUB))) {
                g_fgng.pad_hooked  = 1;
                g_fgng.pad_slot_va = pad_slot;
                g_fgng.pad_orig    = fn_pad_read;
                logmsg("OK", "fgng: hooked scePadReadState GOT 0x%llx -> padstub (Anti-Lag ready)",
                       (unsigned long long)pad_slot);
            }
        }
    }

    /* Write shared block via fgng_wr_rw() and commit sceAgcDcbSetFlip GOT -> stub */
    if (fgng_wr_rw(pid, g_fgng.shared_at, &s, sizeof(s)) != 0 ||
        (!flip_already &&
         !fgng_hook_slot64_held(pid, flip_slot, fn_dcb_flip, g_fgng.cave_va + FGNG_OFF_STUB))) {
        if (g_fgng.apply_hooked && g_fgng.apply_slot_va && g_fgng.apply_orig)
            proc_write(pid, g_fgng.apply_slot_va, (const uint8_t *)&g_fgng.apply_orig, 8u);
        if (g_fgng.pad_hooked && g_fgng.pad_slot_va && g_fgng.pad_orig)
            proc_write(pid, g_fgng.pad_slot_va, (const uint8_t *)&g_fgng.pad_orig, 8u);
        g_fgng.apply_hooked = 0;
        g_fgng.pad_hooked   = 0;
        fgng_resume(pid);
        fgng_fail("Failed committing sceAgcDcbSetFlip GOT hook");
        return -1;
    }

    g_fgng.flip_slot_va = flip_slot;
    g_fgng.flip_orig    = fn_dcb_flip;
    fgng_resume(pid);

    g_fgng.state = FGNG_ST_WAIT_LOAD;
    g_fgng.telem.state = FGNG_ST_WAIT_LOAD;
    g_fgng.state_t0_ms = fgng_now_ms();
    g_fgng.mprotect_hold_fails = 0;
    fgng_set_msg("Flip hook active; loading FGNG core.img");
    logmsg("OK", "fgng: hooked sceAgcDcbSetFlip GOT 0x%llx -> stub; waiting for core load",
           (unsigned long long)flip_slot);
    return 1;
}

/* Re-check the game's live upscaler_active pointer (PS5 Pro only) and switch
 * applystub ONLY if the game itself actually activated the other upscaler.
 * Base PS5 (is_pro == 0) has no PSSR hardware and must NEVER leave TAA2U. */
static void fgng_check_upscaler_switch(uint32_t pid, uint64_t base) {
    const struct vt_build_profile *prof = vt_profile_get();
    uint64_t obj = 0ull, tbl = 0ull, slot13 = 0ull, cur = 0ull;
    uint64_t new_slot = 0ull, new_orig = 0ull;
    int new_is_pssr = -1;
    struct ng_apply app;

    if (!g_fgng.is_pro || !prof->fgng_upscaler_active_rva)
        return;
    if (proc_read(pid, base + prof->fgng_upscaler_active_rva, (uint8_t *)&obj, 8u) != 0 ||
        obj <= base || proc_read(pid, obj, (uint8_t *)&tbl, 8u) != 0 || tbl <= base)
        return;
    slot13 = tbl + 13ull * 8ull;
    if (proc_read(pid, slot13, (uint8_t *)&cur, 8u) != 0)
        return;
    if (cur == base + prof->pssr_exec_rva && !g_fgng.apply_is_pssr) {
        new_is_pssr = 1;
        new_slot = slot13;
        new_orig = base + prof->pssr_exec_rva;
    } else if (cur == base + prof->taa2u_exec_rva && g_fgng.apply_is_pssr) {
        new_is_pssr = 0;
        new_slot = slot13;
        new_orig = base + prof->taa2u_exec_rva;
    } else {
        return;
    }

    g_fgng.apply_failover_tried = 1;
    if (!fgng_hold(pid))
        return;

    if (fgng_proc_held(pid)) {
        if (g_fgng.apply_hooked && g_fgng.apply_slot_va && g_fgng.apply_orig)
            proc_write(pid, g_fgng.apply_slot_va, (const uint8_t *)&g_fgng.apply_orig, 8u);

        memset(&app, 0, sizeof(app));
        app.magic       = NG_APPLY_MAGIC;
        app.fn_original = new_orig;
        if (!new_is_pssr && prof->fgng_taa2u_obj_rva != 0u) {
            app.fov_object = base + prof->fgng_taa2u_obj_rva;
            app.fov_last   = 0xa0u;
        }
        if (fgng_wr_rw(pid, g_fgng.shared_at + NG_APPLY_OFFSET, &app, sizeof(app)) == 0 &&
            fgng_hook_slot64_held(pid, new_slot, new_orig, g_fgng.cave_va + FGNG_OFF_APPLYSTUB)) {
            g_fgng.apply_hooked  = 1;
            g_fgng.apply_is_pssr = new_is_pssr;
            g_fgng.apply_slot_va = new_slot;
            g_fgng.apply_orig    = new_orig;
            logmsg("OK", "fgng: switched upscaler hook to live %s::Execute (0x%llx)",
                   new_is_pssr ? "PSSR" : "TAA2U", (unsigned long long)new_slot);
        }
    }
    fgng_resume(pid);
}

void fgng_host_tick(uint32_t pid, uint64_t base, const struct vt_config *cfg,
                    int cpu_temp_c, int soc_temp_c,
                    int *out_hz120_changed, int *out_hz120_val) {
    unsigned long now = fgng_now_ms();
    const struct vt_build_profile *prof = vt_profile_get();

    if (out_hz120_changed) *out_hz120_changed = 0;
    if (out_hz120_val) *out_hz120_val = 0;

    if (g_fgng.state == FGNG_ST_IDLE || g_fgng.state == FGNG_ST_ERROR ||
        pid == 0u || pid != g_fgng.pid || base != g_fgng.base)
        return;

    /* Abort immediately if the game process is exiting or replaced */
    if (fgng_proc_gone(pid))
        return;

    /* ---- State 1: Waiting for RegisterBuffers2 (regstub) ---- */
    if (g_fgng.state == FGNG_ST_WAIT_REG) {
        struct ng_launch l;
        if (proc_read(pid, g_fgng.shared_at + NG_LAUNCH_OFFSET,
                      (uint8_t *)&l, (uint32_t)sizeof(l)) != 0)
            return;
        if (l.magic != NG_LAUNCH_MAGIC || l.fn_register == 0ull) {
            if (g_fgng.reg_slot_va && g_fgng.reg_orig && fgng_hold(pid)) {
                if (fgng_proc_held(pid))
                    proc_write(pid, g_fgng.reg_slot_va, (const uint8_t *)&g_fgng.reg_orig, 8u);
                fgng_resume(pid);
            }
            fgng_fail("FGNG launch block overwritten before RegisterBuffers2; unhooked safely");
            return;
        }
        if (l.calls > 0u && (l.expanded || l.fallback)) {
            int hz = (ng_launch_120hz(&l) == 1) ? 1 : 0;
            g_fgng.hz120_granted = hz;
            g_fgng.telem.hz120_granted = (uint32_t)hz;
            if (!g_fgng.hz120_notified) {
                g_fgng.hz120_notified = 1;
                if (out_hz120_changed) *out_hz120_changed = 1;
                if (out_hz120_val) *out_hz120_val = hz;
            }
            logmsg("OK", "fgng: register seen (calls=%u blocks=%u expanded=%u fallback=%u hz120=%d sup=%d rc=%d)",
                   l.calls, l.blocks, l.expanded, l.fallback, hz, l.hz_supported, l.hz_rc);
            if (!l.expanded) {
                fgng_fail("Scan-out buffer expansion refused (need 4K output & launch before game)");
                return;
            }
            g_fgng.state = FGNG_ST_WAIT_FLIP;
            g_fgng.telem.state = FGNG_ST_WAIT_FLIP;
            g_fgng.state_t0_ms = now;
            fgng_set_msg("Buffers registered; waiting for first 3D frame");
        } else if (now - g_fgng.state_t0_ms > 45000u) {
            fgng_fail("Timed out waiting for RegisterBuffers2 (start game after ViceTuner)");
        }
        return;
    }

    /* ---- State 2: Waiting for sceAgcDcbSetFlip GOT to resolve ---- */
    if (g_fgng.state == FGNG_ST_WAIT_FLIP) {
        /* Give game 2 s after buffer registration so upscaler vtables & AGC are settled */
        if (now - g_fgng.state_t0_ms < 2000u)
            return;
        if (now - g_fgng.last_poll_ms < 250u)
            return;
        g_fgng.last_poll_ms = now;
        int rc = fgng_attach_core(pid, base, cfg);
        if (rc == 0 && now - g_fgng.state_t0_ms > 60000u)
            fgng_fail("Timed out waiting for sceAgcDcbSetFlip GOT link");
        return;
    }

    /* ---- State 3: Waiting for stub to load core.img -> safe kernel_mprotect -> go=1 ---- */
    if (g_fgng.state == FGNG_ST_WAIT_LOAD) {
        struct ng_shared s;
        if (proc_read(pid, g_fgng.shared_at, (uint8_t *)&s, (uint32_t)sizeof(s)) != 0)
            return;
        g_fgng.telem.core_state = s.state;
        g_fgng.telem.fail_code = s.fail;

        if (s.state == NG_ST_LOADED && !s.go) {
            uint64_t img_end = base + (prof->fgng_image_end_rva ? prof->fgng_image_end_rva : 0x0f000000ull);
            uint64_t first = 0ull;
            uint32_t go = 1u;
            int cur_prot = -1, new_prot = -1, made = 0, seen = 0, told = 0;

            if (s.image_sum != g_fgng.image_sum) {
                fgng_unhook_core_hooks(pid);
                fgng_fail("FGNG core.img checksum mismatch after load");
                return;
            }
            if (!fgng_region_ok(s.region, s.region_bytes, g_fgng.region_bytes, 0x20000ull,
                                base, img_end, g_fgng.shared_at, g_fgng.shared_at + 0x1000ull)) {
                fgng_unhook_core_hooks(pid);
                fgng_fail("FGNG core region sanity check failed");
                return;
            }
            {
                uint32_t vma_prot = 0u;
                if (!fgng_vma_check_rw(pid, s.region, g_fgng.region_bytes, &vma_prot)) {
                    char msg[96];
                    snprintf(msg, sizeof(msg),
                             "FGNG core VMA not RW (prot=0x%x); refusing kernel_mprotect", vma_prot);
                    fgng_unhook_core_hooks(pid);
                    fgng_fail(msg);
                    return;
                }
            }
            if (!fgng_hold(pid)) {
                if (++g_fgng.mprotect_hold_fails >= 3) {
                    fgng_unhook_core_hooks(pid);
                    fgng_fail("Could not hold game stopped for kernel_mprotect (3 tries)");
                }
                return;
            }

            /* Read-only pre-flight check on vm_entry->protection BEFORE touching kernel memory! */
            if (fgng_proc_held(pid)) {
                cur_prot = kernel_get_vmem_protection((pid_t)pid, (intptr_t)s.region,
                                                      (size_t)g_fgng.region_bytes);
                if (cur_prot == (PROT_READ | PROT_WRITE) && fgng_proc_held(pid)) {
                    made = (kernel_mprotect((pid_t)pid, (intptr_t)s.region,
                                            (size_t)g_fgng.region_bytes,
                                            PROT_READ | PROT_WRITE | PROT_EXEC) == 0);
                    if (made && fgng_proc_held(pid)) {
                        new_prot = kernel_get_vmem_protection((pid_t)pid, (intptr_t)s.region,
                                                              (size_t)g_fgng.region_bytes);
                        if (new_prot != (PROT_READ | PROT_WRITE | PROT_EXEC))
                            made = 0;
                    }
                    seen = made &&
                           proc_read(pid, s.region, (uint8_t *)&first, 8u) == 0 &&
                           first == NG_CORE_MAGIC;
                    told = seen &&
                           fgng_wr_rw(pid, g_fgng.shared_at + offsetof(struct ng_shared, go),
                                      &go, sizeof(go)) == 0;
                }
            }
            fgng_resume(pid);

            if (cur_prot != (PROT_READ | PROT_WRITE)) {
                char msg[96];
                snprintf(msg, sizeof(msg),
                         "Refused kernel_mprotect (vm_entry prot=0x%x, expected 0x3)", cur_prot);
                fgng_unhook_core_hooks(pid);
                fgng_fail(msg);
                return;
            }
            if (!made || !seen || !told) {
                fgng_unhook_core_hooks(pid);
                fgng_fail(!made ? "kernel_mprotect RWX failed or did not verify (0x7)"
                                : "FGNG core hand-over failed");
                return;
            }
            g_fgng.state = FGNG_ST_RUNNING;
            g_fgng.telem.state = FGNG_ST_RUNNING;
            g_fgng.state_t0_ms = now;
            g_fgng.last_poll_ms = 0;
            fgng_set_msg("FGNG core running");
            logmsg("OK", "fgng: core executable at 0x%llx (%llu B, prot 0x%x->0x%x); hand-over complete!",
                   (unsigned long long)s.region, (unsigned long long)g_fgng.region_bytes,
                   cur_prot, new_prot);
            return;
        }
        if (s.state == NG_ST_RUNNING) {
            g_fgng.state = FGNG_ST_RUNNING;
            g_fgng.telem.state = FGNG_ST_RUNNING;
            g_fgng.state_t0_ms = now;
            fgng_set_msg("FGNG core running");
            return;
        }
        if (s.state == NG_ST_FAILED) {
            char msg[96];
            fgng_unhook_core_hooks(pid);
            if (s.fail == NG_FAIL_OPEN) {
                snprintf(msg, sizeof(msg),
                         "Game cannot open /data/ps5-fg-ng/core.img (enable ShadowMountPlus / kraken-mount)");
            } else {
                snprintf(msg, sizeof(msg), "FGNG core load failed (code=%u detail=%lld)",
                         s.fail, (long long)s.detail);
            }
            fgng_fail(msg);
            return;
        }
        if (now - g_fgng.state_t0_ms > 30000u) {
            fgng_unhook_core_hooks(pid);
            fgng_fail("Timed out waiting for FGNG core.img load");
        }
        return;
    }

    /* ---- State 4: FGNG Core Running (resident telemetry, UI masks, live config) ---- */
    /* Fast UI-mask drop recovery (~60 ms) */
    if (g_fgng.ui_on && now - g_fgng.last_ui_quick_ms >= 60u) {
        g_fgng.last_ui_quick_ms = now;
        if (ng_ui_quick((pid_t)pid, g_fgng.shared_at + NG_UI_OFFSET, fgng_ui_rd)) {
            struct ng_ui u;
            ng_ui_poll(&g_fgng_ui_game, (pid_t)pid, g_fgng.shared_at + NG_UI_OFFSET,
                       fgng_ui_rd, fgng_ui_wr, FGNG_UI_MEM_PATH, &u);
            g_fgng.telem.ui_masks_on = u.on ? 1u : 0u;
        }
    }

    /* Push pending live config immediately via COW-safe fenced fgng_wr_rw() */
    if (g_fgng.cfg_dirty && cfg) {
        struct ng_cfg next;
        fgng_fill_ng_cfg(&next, cfg);
        if (memcmp(&next, &g_fgng.cfg_sent, sizeof(next)) != 0) {
            if (fgng_wr_rw(pid, g_fgng.shared_at + offsetof(struct ng_shared, cfg),
                           &next, sizeof(next)) == 0) {
                g_fgng.cfg_sent = next;
                g_fgng.cfg_dirty = 0;
                logmsg("INFO", "fgng: pushed live config (en=%d gen=%s mode=%d ag=%u pf=%d sp=%d hf=%d ui_masks=%d hud=%d scenes=%d al=%d sharp=%d col=%d fps_ovl=%d)",
                       next.enabled, next.generator ? "FSR3" : "MOTION", next.mode,
                       cfg->fgng_anti_ghost, next.pan_fix, next.same_place, next.hold_fix,
                       next.ui_masks, next.hud, next.scenes, next.anti_lag,
                       next.sharpen, next.color, next.fps_counter);
            }
        } else {
            g_fgng.cfg_dirty = 0;
        }
    }

    /* Periodic 500 ms telemetry + UI poll + live mode switch + upscaler check */
    if (now - g_fgng.last_poll_ms < 500u)
        return;
    g_fgng.last_poll_ms = now;

    {
        struct ng_shared s;
        if (proc_read(pid, g_fgng.shared_at, (uint8_t *)&s, (uint32_t)sizeof(s)) != 0)
            return;

        g_fgng.telem.core_state      = s.state;
        g_fgng.telem.copy_state      = s.copy;
        g_fgng.telem.generator       = (uint32_t)s.cfg.generator;
        g_fgng.telem.mode            = (s.mode_live > 0u) ? (s.mode_live - 1u) : g_fgng.active_mode;
        g_fgng.telem.game_fps        = s.fps[0];
        g_fgng.telem.gen_fps         = s.fps[1];
        g_fgng.telem.shown_fps       = s.fps[2];
        g_fgng.telem.added_per_frame = s.added_per_frame;
        g_fgng.telem.hdr_on          = s.hdr_on;
        g_fgng.telem.al_state        = s.al_state;
        g_fgng.telem.warp_frames     = s.warp_frames;
        g_fgng.telem.fsr3_frames     = s.fsr3_generated;
        g_fgng.telem.fsr3_state      = s.fsr3_state;
        g_fgng.telem.fail_code       = s.fail;

        if (s.state == NG_ST_FAILED) {
            char msg[96];
            snprintf(msg, sizeof(msg), "FGNG core stopped (fail=%u detail=%lld)",
                     s.fail, (long long)s.detail);
            fgng_fail(msg);
            return;
        }

        if (s.copy == NG_COPY_SHOWING) {
            snprintf(g_fgng.telem.status_msg, sizeof(g_fgng.telem.status_msg),
                     "Active (%s%s · %u->%u FPS)",
                     s.cfg.generator ? "FSR 3.1" : "MOTION",
                     s.hdr_on ? " HDR" : "",
                     s.fps[0], s.fps[2]);
        } else if (s.copy == NG_COPY_PAUSED) {
            fgng_set_msg("Paused (Frame Generation Off)");
        } else if (s.copy == NG_COPY_MEASURE || s.copy == NG_COPY_TEST_SENT || s.copy == NG_COPY_TILE_SENT) {
            fgng_set_msg("Calibrating GPU & display timing...");
        } else if (s.copy == NG_COPY_REFUSED || s.copy == NG_COPY_STALLED || s.copy == NG_COPY_UNFIT) {
            snprintf(g_fgng.telem.status_msg, sizeof(g_fgng.telem.status_msg),
                     "Inactive (copy=%u detail=%d)", s.copy, s.copy_detail);
        }

        /* Live Frame Rates mode switch (30->60 / 40->120 / 60->120) */
        if (g_fgng.mode_change_seq && s.change_done == g_fgng.mode_change_seq) {
            g_fgng.mode_change_seq = 0u;
            g_fgng.mode_change_pending = 0;
            if (s.change_why == NG_CHANGE_APPLIED) {
                g_fgng.active_mode = (uint32_t)s.run_mode;
                logmsg("OK", "fgng: live mode switch applied -> mode %u", g_fgng.active_mode);
            } else {
                logmsg("WARN", "fgng: live mode switch refused (why=%d)", s.change_why);
            }
        } else if (g_fgng.mode_change_pending && !g_fgng.mode_change_seq &&
                   s.change_seq == s.change_done &&
                   (s.copy == NG_COPY_SHOWING || s.copy == NG_COPY_PAUSED)) {
            int32_t cmode = (int32_t)g_fgng.pending_mode;
            int32_t cback = 0;
            uint32_t chz  = ng_mode_asks_120hz(cmode) ? 1u : 0u;
            uint32_t cseq = s.change_done + 1u;
            if (fgng_wr_rw(pid, g_fgng.shared_at + offsetof(struct ng_shared, change_mode),
                           &cmode, 4u) == 0 &&
                fgng_wr_rw(pid, g_fgng.shared_at + offsetof(struct ng_shared, change_back_on),
                           &cback, 4u) == 0 &&
                fgng_wr_rw(pid, g_fgng.shared_at + offsetof(struct ng_shared, change_hz),
                           &chz, 4u) == 0 &&
                fgng_wr_rw(pid, g_fgng.shared_at + offsetof(struct ng_shared, change_seq),
                           &cseq, 4u) == 0) {
                g_fgng.mode_change_seq = cseq;
            }
        }

        /* Regular UI layer mask poll (every 500 ms while running) */
        if (g_fgng.ui_on && (s.copy == NG_COPY_SHOWING || s.copy == NG_COPY_PAUSED)) {
            struct ng_ui u;
            ng_ui_poll(&g_fgng_ui_game, (pid_t)pid, g_fgng.shared_at + NG_UI_OFFSET,
                       fgng_ui_rd, fgng_ui_wr, FGNG_UI_MEM_PATH, &u);
            g_fgng.telem.ui_masks_on = u.on ? 1u : 0u;
        }

        /* Check upscaler calls & verify live upscaler on PS5 Pro (never switch Base PS5 to PSSR!) */
        if (g_fgng.apply_hooked) {
            struct ng_apply a;
            if (proc_read(pid, g_fgng.shared_at + NG_APPLY_OFFSET,
                          (uint8_t *)&a, (uint32_t)sizeof(a)) == 0) {
                g_fgng.telem.upscaler_calls = (uint32_t)a.calls;
                if (a.calls == 0ull && !g_fgng.apply_failover_tried && g_fgng.is_pro)
                    fgng_check_upscaler_switch(pid, base);
            }
        }

        /* Log FGNG live telemetry on copy-state transition and every 15 s while running */
        if (s.copy != g_fgng.last_logged_copy ||
            (now - g_fgng.last_telem_log_ms >= 15000u && s.copy == NG_COPY_SHOWING)) {
            g_fgng.last_logged_copy = s.copy;
            g_fgng.last_telem_log_ms = now;
            logmsg("INFO", "fgng: live (copy=%u gen=%s mode=%u real=%u gen_fps=%u shown=%u warp=%u fsr3=%u apply_calls=%u ui_masks=%u hdr=%u)",
                   s.copy, s.cfg.generator ? "FSR3" : "MOTION", g_fgng.telem.mode,
                   s.fps[0], s.fps[1], s.fps[2], s.warp_frames, s.fsr3_generated,
                   g_fgng.telem.upscaler_calls, g_fgng.telem.ui_masks_on, s.hdr_on);
        }
    }

    /* Update console temps inside FGNG's in-game overlay stats block once per second */
    if (now - g_fgng.last_stats_ms >= 1000u) {
        struct ng_stats st;
        g_fgng.last_stats_ms = now;
        memset(&st, 0, sizeof(st));
        st.seq     = ++g_fgng.stats_seq;
        st.cpu_c   = cpu_temp_c > 0 ? cpu_temp_c : -1;
        st.soc_c   = soc_temp_c > 0 ? soc_temp_c : -1;
        st.fan_pct = -1;
        st.cpu_pct = -1;
        st.gpu_mhz = -1;
        st.power_w = -1;
        fgng_wr_rw(pid, g_fgng.shared_at + NG_TEXT_OFFSET + offsetof(struct ng_text, stats),
                   &st, sizeof(st));
    }
}

#endif /* HOST_TEST */
