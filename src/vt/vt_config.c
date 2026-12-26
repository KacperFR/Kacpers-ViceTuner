/* vt_config.c -- ViceTuner persistent configuration loader/saver & JSON. */
#include "vt_config.h"

#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

void vt_config_defaults(struct vt_config *cfg) {
    memset(cfg, 0, sizeof(*cfg));
    cfg->fps             = 60u;
    cfg->res_pct         = 50u;
    cfg->refresh_hz      = 0u; /* auto */
    cfg->output_res      = 0u;
    cfg->pro_highres     = 0u;
    cfg->base_highres    = 0u;
    cfg->pro_rt_half     = 0u;
    cfg->pro_taa2u       = 0u;
    cfg->low_shadows     = 0u;
    cfg->low_reflections = 0u;
    cfg->low_volumetric  = 0u;
    cfg->lod_scale       = 0u;
    cfg->low_bvh         = 0u;
    cfg->skip_intro      = 0u;
    cfg->motion_blur     = 1u;
    cfg->close_fix       = 0u;
    cfg->weather_fix     = 0u;
    cfg->fg              = 0u;
    cfg->fg_mode         = 1u; /* default: Smooth bidirectional N-1 <-> N */
    cfg->fg_target_fps   = 0u; /* default: OFF (full 2x/3x multiplier) */
    cfg->fg_min_fps      = 0u; /* default: OFF (no low-FPS auto-bypass) */
    cfg->fg_anti_ghost   = 0u; /* default: Balanced */
    cfg->fg_hud_guard    = 0u; /* default: Standard */
    cfg->fg_scene_cut    = 0u; /* default: OFF (1200 px) */
    cfg->fg_pacing       = 0u; /* default: Adaptive VRR */
    cfg->fg_debug        = 0u; /* default: OFF */
    cfg->fg_enhanced_hud = 0u;
    cfg->fg_sharpness    = 0u; /* default: OFF */
    cfg->fg_depth_fx     = 0u; /* default: OFF */
    cfg->fg_dof_focus    = 50u;
    cfg->reflex          = 0u;
    cfg->atw             = 1u;
    cfg->lfc             = 0u;
    cfg->shortcuts       = 1u;
    cfg->fgng            = 0u; /* mutually exclusive with fg */
    cfg->fgng_generator  = 0u; /* 0 = MOTION, 1 = FSR 3.1 */
    cfg->fgng_mode       = 0u; /* 0 = 30->60, 1 = 40->120, 2 = 60->120, 3 = Unlocked */
    cfg->fgng_sharpen    = 0u;
    cfg->fgng_color      = 0u;
    cfg->fgng_scenes     = 0u;
    cfg->fgng_hud        = 0u;
    cfg->fgng_ui_masks   = 1u; /* Exact UI Masks ON by default */
    cfg->fgng_anti_lag   = 0u;
    cfg->fgng_fps_counter = 1u; /* Clean FPS counter on by default */
    cfg->fgng_hdr        = 0u; /* Auto detect 8-bit/10-bit */
    cfg->fgng_queue      = 2u;
    cfg->fgng_vrr_pace   = 1u; /* Auto VRR even-flip pacing */
    cfg->fgng_anti_ghost = 1u; /* Clean anti-ghosting ON by default */
    cfg->web_port        = VT_DEFAULT_PORT;
    cfg->preset          = 0u;
    cfg->auto_fps        = 0u;
    cfg->drs             = 0u;
    cfg->lod_lock        = 0u;
    cfg->sky_fix         = 0u;
    cfg->quality_lock    = 0u;
    cfg->no_vignette     = 0u;
    cfg->no_grain        = 0u;
    cfg->no_ca           = 0u;
    cfg->no_lens_dist    = 0u;
    cfg->sliders_custom  = 0u;
    cfg->sl_saturation   = 1.00f;
    cfg->sl_contrast     = 1.00f;
    cfg->sl_exposure     = 0.00f;
    cfg->sl_bloom        = 1.00f;
    cfg->sl_neon_boost   = 1.00f;
    cfg->sl_black_level  = 1.00f;
    cfg->sl_hdr_white    = 1.00f;
    cfg->sl_color_temp   = 0.00f;
    cfg->sl_shadow_dist  = 1.00f;
    cfg->sl_lod_mult     = 1.00f;
}

void vt_config_clamp(struct vt_config *cfg) {
    if (cfg->fps < 30u) cfg->fps = 30u;
    if (cfg->fps > 120u) cfg->fps = 120u;

    if (cfg->res_pct != 0u) {
        if (cfg->res_pct < 25u) cfg->res_pct = 25u;
        if (cfg->res_pct > 100u) cfg->res_pct = 100u;
    }

    if (cfg->refresh_hz != 0u)
        cfg->refresh_hz = (cfg->refresh_hz >= 100u) ? 120u : 60u;

    if (cfg->output_res != 0u && cfg->output_res != 1080u && cfg->output_res != 1440u)
        cfg->output_res = 0u;

    cfg->pro_highres     = cfg->pro_highres ? 1u : 0u;
    cfg->base_highres    = cfg->base_highres ? 1u : 0u;
    cfg->pro_rt_half     = cfg->pro_rt_half ? 1u : 0u;
    cfg->pro_taa2u       = cfg->pro_taa2u ? 1u : 0u;
    if (cfg->low_shadows > 3u) cfg->low_shadows = 3u;
    cfg->low_reflections = cfg->low_reflections ? 1u : 0u;
    cfg->low_volumetric  = cfg->low_volumetric ? 1u : 0u;

    if (cfg->lod_scale != 0u) {
        if (cfg->lod_scale < 25u) cfg->lod_scale = 25u;
        if (cfg->lod_scale > 150u) cfg->lod_scale = 150u;
    }

    cfg->low_bvh     = cfg->low_bvh ? 1u : 0u;
    cfg->skip_intro  = cfg->skip_intro ? 1u : 0u;
    cfg->motion_blur = cfg->motion_blur ? 1u : 0u;
    cfg->close_fix   = cfg->close_fix ? 1u : 0u; /* opt-in for 01.000-01.002; skipped on 01.003+ */
    cfg->weather_fix = cfg->weather_fix ? 1u : 0u; /* 0 = OFF, 1 = Dynamic Weather (All 181 Cycles) */
    if (cfg->fg > 1u) { /* fg=2 was VRR LFC in v2.0.0: that is lfc=1 now */
        cfg->fg  = 0u;
        cfg->lfc = 1u;
    }
    if (cfg->fg_mode > 3u) cfg->fg_mode = 1u;
    if (cfg->fg_target_fps != 0u) {
        if (cfg->fg_target_fps < 40u) cfg->fg_target_fps = 40u;
        if (cfg->fg_target_fps > 120u) cfg->fg_target_fps = 120u;
    }
    if (cfg->fg_min_fps != 0u) {
        if (cfg->fg_min_fps < 20u) cfg->fg_min_fps = 20u;
        if (cfg->fg_min_fps > 50u) cfg->fg_min_fps = 50u;
    }
    if (cfg->fg_anti_ghost > 3u) cfg->fg_anti_ghost = 0u;
    if (cfg->fg_hud_guard > 3u)  cfg->fg_hud_guard = 0u;
    if (cfg->fg_scene_cut > 2u)  cfg->fg_scene_cut = 0u;
    if (cfg->fg_pacing > 2u)     cfg->fg_pacing = 0u;
    if (cfg->fg_debug > 2u)      cfg->fg_debug = 0u;
    cfg->fg_enhanced_hud = !!cfg->fg_enhanced_hud;
    if (cfg->fg_sharpness > 100u) cfg->fg_sharpness = 100u;
    if (cfg->fg_depth_fx > 2u)    cfg->fg_depth_fx = 0u;
    if (cfg->fg_dof_focus > 100u) cfg->fg_dof_focus = 100u;
    cfg->reflex = cfg->reflex ? 1u : 0u;
    cfg->atw = cfg->atw ? 1u : 0u;
    cfg->lfc = cfg->lfc ? 1u : 0u;
    cfg->shortcuts = cfg->shortcuts ? 1u : 0u;

    cfg->fgng = cfg->fgng ? 1u : 0u;
    if (cfg->fgng_generator > 1u) cfg->fgng_generator = 0u;
    if (cfg->fgng_mode > 3u) cfg->fgng_mode = 0u;
    if (cfg->fgng_sharpen > 100u) cfg->fgng_sharpen = 100u;
    if (cfg->fgng_color > 3u) cfg->fgng_color = 0u;
    if (cfg->fgng_scenes > 2u) cfg->fgng_scenes = 0u;
    if (cfg->fgng_hud > 2u) cfg->fgng_hud = 0u;
    if (cfg->fgng_ui_masks > 2u) cfg->fgng_ui_masks = 1u;
    cfg->fgng_anti_lag = cfg->fgng_anti_lag ? 1u : 0u;
    if (cfg->fgng_fps_counter > 3u) cfg->fgng_fps_counter = 1u;
    if (cfg->fgng_hdr > 2u) cfg->fgng_hdr = 0u;
    if (cfg->fgng_queue < 1u) cfg->fgng_queue = 1u;
    if (cfg->fgng_queue > 4u) cfg->fgng_queue = 4u;
    if (cfg->fgng_vrr_pace > 2u) cfg->fgng_vrr_pace = 1u;
    if (cfg->fgng_anti_ghost > 2u) cfg->fgng_anti_ghost = 1u;
    /* Strict 1-frame-gen-at-once mutual exclusion: if both are somehow set, FGNG wins */
    if (cfg->fg && cfg->fgng)
        cfg->fg = 0u;

    if (cfg->web_port < 1024u || cfg->web_port > 65535u)
        cfg->web_port = VT_DEFAULT_PORT;

    if (cfg->preset >= 16u) cfg->preset = 0u;
    if (cfg->auto_fps != 0u && cfg->auto_fps != 40u && cfg->auto_fps != 60u)
        cfg->auto_fps = 0u;
    if (cfg->drs != 0u && cfg->drs != 30u && cfg->drs != 40u && cfg->drs != 60u)
        cfg->drs = 0u;
    cfg->lod_lock     = cfg->lod_lock ? 1u : 0u;
    cfg->sky_fix      = cfg->sky_fix ? 1u : 0u;
    cfg->quality_lock = cfg->quality_lock ? 1u : 0u;
    cfg->no_vignette    = cfg->no_vignette ? 1u : 0u;
    cfg->no_grain       = cfg->no_grain ? 1u : 0u;
    cfg->no_ca          = cfg->no_ca ? 1u : 0u;
    cfg->no_lens_dist   = cfg->no_lens_dist ? 1u : 0u;
    cfg->sliders_custom = cfg->sliders_custom ? 1u : 0u;
}

static char *trim_ws(char *s) {
    while (*s && isspace((unsigned char)*s)) s++;
    size_t n = strlen(s);
    while (n > 0 && isspace((unsigned char)s[n - 1])) s[--n] = '\0';
    return s;
}

static int parse_u32_strict(const char *val, uint32_t *out) {
    char *end = NULL;
    unsigned long v;
    if (!val || !*val || val[0] == '-') return 0;
    errno = 0;
    v = strtoul(val, &end, 10);
    if (errno != 0 || end == val || *end != '\0' || v > (unsigned long)UINT32_MAX)
        return 0;
    *out = (uint32_t)v;
    return 1;
}

static int parse_f32_strict(const char *val, float *out) {
    char *end = NULL;
    float v;
    uint32_t bits = 0u;
    if (!val || !*val) return 0;
    errno = 0;
    v = strtof(val, &end);
    memcpy(&bits, &v, sizeof(bits));
    if (errno != 0 || end == val || *end != '\0' || (bits & 0x7f800000u) == 0x7f800000u)
        return 0;
    *out = v;
    return 1;
}

int vt_config_set_kv(struct vt_config *cfg, const char *key, const char *val) {
    uint32_t v = 0u;
    float fv = 0.0f;
    if (!cfg || !key || !val || !*val) return -1;

    if (strcmp(key, "refresh_hz") == 0) {
        if (val[0] == 'a' || val[0] == 'A') {
            cfg->refresh_hz = 0u;
            vt_config_clamp(cfg);
            return 0;
        }
        if (!parse_u32_strict(val, &v)) return -1;
        cfg->refresh_hz = v;
        vt_config_clamp(cfg);
        return 0;
    }
    if (strcmp(key, "daemon") == 0)
        return 0; /* legacy no-op keys */

    if (strncmp(key, "sl_", 3) == 0) {
        if (!parse_f32_strict(val, &fv)) return -1;
        if      (strcmp(key, "sl_saturation") == 0)  cfg->sl_saturation  = fv;
        else if (strcmp(key, "sl_contrast") == 0)    cfg->sl_contrast    = fv;
        else if (strcmp(key, "sl_exposure") == 0)    cfg->sl_exposure    = fv;
        else if (strcmp(key, "sl_bloom") == 0)       cfg->sl_bloom       = fv;
        else if (strcmp(key, "sl_neon_boost") == 0)  cfg->sl_neon_boost  = fv;
        else if (strcmp(key, "sl_black_level") == 0) cfg->sl_black_level = fv;
        else if (strcmp(key, "sl_hdr_white") == 0)   cfg->sl_hdr_white   = fv;
        else if (strcmp(key, "sl_color_temp") == 0)  cfg->sl_color_temp  = fv;
        else if (strcmp(key, "sl_shadow_dist") == 0) cfg->sl_shadow_dist = fv;
        else if (strcmp(key, "sl_lod_mult") == 0)    cfg->sl_lod_mult    = fv;
        else return -1;
        cfg->sliders_custom = 1u;
        vt_config_clamp(cfg);
        return 0;
    }

    if (!parse_u32_strict(val, &v)) return -1;

    if      (strcmp(key, "fps") == 0)             cfg->fps = v;
    else if (strcmp(key, "res_pct") == 0)         cfg->res_pct = v;
    else if (strcmp(key, "output_res") == 0)      cfg->output_res = v;
    else if (strcmp(key, "pro_highres") == 0)     cfg->pro_highres = v;
    else if (strcmp(key, "base_highres") == 0)    cfg->base_highres = v;
    else if (strcmp(key, "pro_rt_half") == 0)     cfg->pro_rt_half = v;
    else if (strcmp(key, "pro_taa2u") == 0)       cfg->pro_taa2u = v;
    else if (strcmp(key, "low_shadows") == 0)     cfg->low_shadows = v;
    else if (strcmp(key, "low_reflections") == 0) cfg->low_reflections = v;
    else if (strcmp(key, "low_volumetric") == 0)  cfg->low_volumetric = v;
    else if (strcmp(key, "lod_scale") == 0)       cfg->lod_scale = v;
    else if (strcmp(key, "low_bvh") == 0)         cfg->low_bvh = v;
    else if (strcmp(key, "skip_intro") == 0)      cfg->skip_intro = v;
    else if (strcmp(key, "motion_blur") == 0)     cfg->motion_blur = v;
    else if (strcmp(key, "close_fix") == 0)       cfg->close_fix = v;
    else if (strcmp(key, "weather_fix") == 0)     cfg->weather_fix = v;
    else if (strcmp(key, "fg") == 0 || strcmp(key, "fg_probe") == 0) {
        cfg->fg = v;
        if (v == 1u) cfg->fgng = 0u; /* only 1 frame gen at once */
    }
    else if (strcmp(key, "fgng") == 0) {
        cfg->fgng = v ? 1u : 0u;
        if (cfg->fgng) cfg->fg = 0u; /* only 1 frame gen at once */
    }
    else if (strcmp(key, "fgng_generator") == 0)   cfg->fgng_generator = v;
    else if (strcmp(key, "fgng_mode") == 0)        cfg->fgng_mode = v;
    else if (strcmp(key, "fgng_sharpen") == 0)     cfg->fgng_sharpen = v;
    else if (strcmp(key, "fgng_color") == 0)       cfg->fgng_color = v;
    else if (strcmp(key, "fgng_scenes") == 0)      cfg->fgng_scenes = v;
    else if (strcmp(key, "fgng_hud") == 0)         cfg->fgng_hud = v;
    else if (strcmp(key, "fgng_ui_masks") == 0)    cfg->fgng_ui_masks = v;
    else if (strcmp(key, "fgng_anti_lag") == 0)    cfg->fgng_anti_lag = v;
    else if (strcmp(key, "fgng_fps_counter") == 0) cfg->fgng_fps_counter = v;
    else if (strcmp(key, "fgng_hdr") == 0)         cfg->fgng_hdr = v;
    else if (strcmp(key, "fgng_queue") == 0)       cfg->fgng_queue = v;
    else if (strcmp(key, "fgng_vrr_pace") == 0)    cfg->fgng_vrr_pace = v;
    else if (strcmp(key, "fgng_anti_ghost") == 0)  cfg->fgng_anti_ghost = v;
    else if (strcmp(key, "fg_mode") == 0)         cfg->fg_mode = v;
    else if (strcmp(key, "fg_target_fps") == 0)   cfg->fg_target_fps = v;
    else if (strcmp(key, "fg_min_fps") == 0)      cfg->fg_min_fps = v;
    else if (strcmp(key, "fg_anti_ghost") == 0)   cfg->fg_anti_ghost = v;
    else if (strcmp(key, "fg_hud_guard") == 0)    cfg->fg_hud_guard = v;
    else if (strcmp(key, "fg_scene_cut") == 0)    cfg->fg_scene_cut = v;
    else if (strcmp(key, "fg_pacing") == 0)       cfg->fg_pacing = v;
    else if (strcmp(key, "fg_debug") == 0)        cfg->fg_debug = v;
    else if (strcmp(key, "fg_enhanced_hud") == 0)  cfg->fg_enhanced_hud = v;
    else if (strcmp(key, "fg_sharpness") == 0)    cfg->fg_sharpness = v;
    else if (strcmp(key, "fg_depth_fx") == 0)     cfg->fg_depth_fx = v;
    else if (strcmp(key, "fg_dof_focus") == 0)    cfg->fg_dof_focus = v;
    else if (strcmp(key, "reflex") == 0)          cfg->reflex = v;
    else if (strcmp(key, "atw") == 0)             cfg->atw = v;
    else if (strcmp(key, "lfc") == 0)             cfg->lfc = v;
    else if (strcmp(key, "shortcuts") == 0)       cfg->shortcuts = v;
    else if (strcmp(key, "web_port") == 0)        cfg->web_port = v;
    else if (strcmp(key, "preset") == 0)          cfg->preset = v;
    else if (strcmp(key, "auto_fps") == 0)        cfg->auto_fps = v;
    else if (strcmp(key, "drs") == 0)             cfg->drs = v;
    else if (strcmp(key, "lod_lock") == 0)        cfg->lod_lock = v;
    else if (strcmp(key, "sky_fix") == 0)         cfg->sky_fix = v;
    else if (strcmp(key, "quality_lock") == 0)    cfg->quality_lock = v;
    else if (strcmp(key, "no_vignette") == 0)     cfg->no_vignette = v;
    else if (strcmp(key, "no_grain") == 0)        cfg->no_grain = v;
    else if (strcmp(key, "no_ca") == 0)           cfg->no_ca = v;
    else if (strcmp(key, "no_lens_dist") == 0)    cfg->no_lens_dist = v;
    else if (strcmp(key, "sliders_custom") == 0)  cfg->sliders_custom = v ? 1u : 0u;
    else return -1;

    vt_config_clamp(cfg);
    return 0;
}

int vt_config_load(struct vt_config *cfg, const char *path) {
    vt_config_defaults(cfg);
    FILE *f = fopen(path, "r");
    if (!f) return -1;

    char line[256];
    int saw_lfc = 0;
    uint32_t explicit_lfc = 0u;
    while (fgets(line, sizeof(line), f)) {
        char *hash = strchr(line, '#');
        if (hash) *hash = '\0';
        char *eq = strchr(line, '=');
        if (!eq) continue;
        *eq = '\0';
        char *k = trim_ws(line);
        char *v = trim_ws(eq + 1);
        if (*k && *v) {
            if (strcmp(k, "lfc") == 0) {
                uint32_t lv = 0u;
                if (parse_u32_strict(v, &lv)) {
                    saw_lfc = 1;
                    explicit_lfc = lv ? 1u : 0u;
                }
            }
            vt_config_set_kv(cfg, k, v);
        }
    }
    fclose(f);
    if (saw_lfc)
        cfg->lfc = explicit_lfc; /* explicit lfc= takes priority over legacy fg=2 */
    vt_config_clamp(cfg);
    return 0;
}

int vt_config_save(const struct vt_config *cfg, const char *path) {
    char tmp_path[256];
    if (!cfg || !path) return -1;
    mkdir(VT_DATA_DIR, 0777);
    if (snprintf(tmp_path, sizeof(tmp_path), "%s.tmp", path) >= (int)sizeof(tmp_path))
        return -1;
    FILE *f = fopen(tmp_path, "w");
    if (!f) return -1;

    const char *hz_s = (cfg->refresh_hz == 0u) ? "auto" :
                       (cfg->refresh_hz == 120u ? "120" : "60");
    fprintf(f,
        "fps=%u\n"
        "res_pct=%u\n"
        "refresh_hz=%s\n"
        "output_res=%u\n"
        "skip_intro=%u\n"
        "motion_blur=%u\n"
        "pro_highres=%u\n"
        "pro_rt_half=%u\n"
        "pro_taa2u=%u\n"
        "low_shadows=%u\n"
        "low_reflections=%u\n"
        "low_volumetric=%u\n"
        "lod_scale=%u\n"
        "low_bvh=%u\n"
        "base_highres=%u\n"
        "close_fix=%u\n"
        "weather_fix=%u\n"
        "fg=%u\n"
        "fg_mode=%u\n"
        "fg_target_fps=%u\n"
        "fg_min_fps=%u\n"
        "fg_anti_ghost=%u\n"
        "fg_hud_guard=%u\n"
        "fg_scene_cut=%u\n"
        "fg_pacing=%u\n"
        "fg_debug=%u\n"
        "fg_enhanced_hud=%u\n"
        "fg_sharpness=%u\n"
        "fg_depth_fx=%u\n"
        "fg_dof_focus=%u\n"
        "reflex=%u\n"
        "atw=%u\n"
        "lfc=%u\n"
        "shortcuts=%u\n"
        "fgng=%u\n"
        "fgng_generator=%u\n"
        "fgng_mode=%u\n"
        "fgng_sharpen=%u\n"
        "fgng_color=%u\n"
        "fgng_scenes=%u\n"
        "fgng_hud=%u\n"
        "fgng_ui_masks=%u\n"
        "fgng_anti_lag=%u\n"
        "fgng_fps_counter=%u\n"
        "fgng_hdr=%u\n"
        "fgng_queue=%u\n"
        "fgng_vrr_pace=%u\n"
        "fgng_anti_ghost=%u\n"
        "web_port=%u\n"
        "preset=%u\n"
        "auto_fps=%u\n"
        "drs=%u\n"
        "lod_lock=%u\n"
        "sky_fix=%u\n"
        "quality_lock=%u\n"
        "no_vignette=%u\n"
        "no_grain=%u\n"
        "no_ca=%u\n"
        "no_lens_dist=%u\n",
        cfg->fps, cfg->res_pct, hz_s, cfg->output_res,
        cfg->skip_intro, cfg->motion_blur, cfg->pro_highres, cfg->pro_rt_half, cfg->pro_taa2u,
        cfg->low_shadows, cfg->low_reflections, cfg->low_volumetric,
        cfg->lod_scale, cfg->low_bvh, cfg->base_highres,
        cfg->close_fix, cfg->weather_fix, cfg->fg, cfg->fg_mode, cfg->fg_target_fps,
        cfg->fg_min_fps, cfg->fg_anti_ghost, cfg->fg_hud_guard, cfg->fg_scene_cut,
        cfg->fg_pacing, cfg->fg_debug, cfg->fg_enhanced_hud,
        cfg->fg_sharpness, cfg->fg_depth_fx, cfg->fg_dof_focus, cfg->reflex, cfg->atw, cfg->lfc, cfg->shortcuts,
        cfg->fgng, cfg->fgng_generator, cfg->fgng_mode, cfg->fgng_sharpen, cfg->fgng_color,
        cfg->fgng_scenes, cfg->fgng_hud, cfg->fgng_ui_masks, cfg->fgng_anti_lag,
        cfg->fgng_fps_counter, cfg->fgng_hdr, cfg->fgng_queue, cfg->fgng_vrr_pace, cfg->fgng_anti_ghost,
        cfg->web_port, cfg->preset, cfg->auto_fps, cfg->drs,
        cfg->lod_lock, cfg->sky_fix, cfg->quality_lock,
        cfg->no_vignette, cfg->no_grain, cfg->no_ca, cfg->no_lens_dist);
    if (cfg->sliders_custom) {
        fprintf(f,
            "sl_saturation=%.2f\n"
            "sl_contrast=%.2f\n"
            "sl_exposure=%.2f\n"
            "sl_bloom=%.2f\n"
            "sl_neon_boost=%.2f\n"
            "sl_black_level=%.2f\n"
            "sl_hdr_white=%.2f\n"
            "sl_color_temp=%.2f\n"
            "sl_shadow_dist=%.2f\n"
            "sl_lod_mult=%.2f\n",
            (double)cfg->sl_saturation, (double)cfg->sl_contrast, (double)cfg->sl_exposure,
            (double)cfg->sl_bloom, (double)cfg->sl_neon_boost, (double)cfg->sl_black_level,
            (double)cfg->sl_hdr_white, (double)cfg->sl_color_temp, (double)cfg->sl_shadow_dist,
            (double)cfg->sl_lod_mult);
    }

    int err = ferror(f) || fflush(f) != 0;
    if (!err)
        fsync(fileno(f));
    if (fclose(f) != 0)
        err = 1;
    if (err || rename(tmp_path, path) != 0) {
        unlink(tmp_path);
        return -1;
    }
    return 0;
}

int vt_config_to_json(const struct vt_config *cfg, char *buf, size_t cap) {
    return snprintf(buf, cap,
        "{\"fps\":%u,\"res_pct\":%u,\"refresh_hz\":%u,\"output_res\":%u,"
        "\"pro_highres\":%u,\"base_highres\":%u,\"pro_rt_half\":%u,\"pro_taa2u\":%u,"
        "\"low_shadows\":%u,\"low_reflections\":%u,\"low_volumetric\":%u,"
        "\"lod_scale\":%u,\"low_bvh\":%u,\"skip_intro\":%u,\"motion_blur\":%u,\"close_fix\":%u,"
        "\"weather_fix\":%u,\"fg\":%u,\"fg_mode\":%u,\"fg_enhanced_hud\":%u,\"fg_target_fps\":%u,"
        "\"fg_min_fps\":%u,\"fg_anti_ghost\":%u,\"fg_hud_guard\":%u,\"fg_scene_cut\":%u,\"fg_pacing\":%u,\"fg_debug\":%u,"
        "\"fg_sharpness\":%u,\"fg_depth_fx\":%u,\"fg_dof_focus\":%u,\"reflex\":%u,\"atw\":%u,\"lfc\":%u,\"shortcuts\":%u,"
        "\"fgng\":%u,\"fgng_generator\":%u,\"fgng_mode\":%u,\"fgng_sharpen\":%u,\"fgng_color\":%u,"
        "\"fgng_scenes\":%u,\"fgng_hud\":%u,\"fgng_ui_masks\":%u,\"fgng_anti_lag\":%u,"
        "\"fgng_fps_counter\":%u,\"fgng_hdr\":%u,\"fgng_queue\":%u,\"fgng_vrr_pace\":%u,\"fgng_anti_ghost\":%u,"
        "\"web_port\":%u,\"preset\":%u,\"auto_fps\":%u,\"drs\":%u,"
        "\"lod_lock\":%u,\"sky_fix\":%u,\"quality_lock\":%u,"
        "\"no_vignette\":%u,\"no_grain\":%u,\"no_ca\":%u,\"no_lens_dist\":%u}",
        cfg->fps, cfg->res_pct, cfg->refresh_hz, cfg->output_res,
        cfg->pro_highres, cfg->base_highres, cfg->pro_rt_half, cfg->pro_taa2u,
        cfg->low_shadows, cfg->low_reflections, cfg->low_volumetric,
        cfg->lod_scale, cfg->low_bvh, cfg->skip_intro, cfg->motion_blur, cfg->close_fix,
        cfg->weather_fix, cfg->fg, cfg->fg_mode, cfg->fg_enhanced_hud, cfg->fg_target_fps,
        cfg->fg_min_fps, cfg->fg_anti_ghost, cfg->fg_hud_guard, cfg->fg_scene_cut, cfg->fg_pacing, cfg->fg_debug,
        cfg->fg_sharpness, cfg->fg_depth_fx, cfg->fg_dof_focus, cfg->reflex, cfg->atw, cfg->lfc, cfg->shortcuts,
        cfg->fgng, cfg->fgng_generator, cfg->fgng_mode, cfg->fgng_sharpen, cfg->fgng_color,
        cfg->fgng_scenes, cfg->fgng_hud, cfg->fgng_ui_masks, cfg->fgng_anti_lag,
        cfg->fgng_fps_counter, cfg->fgng_hdr, cfg->fgng_queue, cfg->fgng_vrr_pace, cfg->fgng_anti_ghost,
        cfg->web_port, cfg->preset, cfg->auto_fps, cfg->drs,
        cfg->lod_lock, cfg->sky_fix, cfg->quality_lock,
        cfg->no_vignette, cfg->no_grain, cfg->no_ca, cfg->no_lens_dist);
}

uint32_t vt_check_compat(const struct vt_config *cfg, int is_pro,
                         char *warn_buf, size_t warn_cap) {
    uint32_t flags = 0u;
    size_t pos = 0u;
    if (!cfg)
        return 0u;
    if (warn_buf && warn_cap > 0u)
        warn_buf[0] = '\0';

#define APPEND_WARN(msg) do { \
    if (warn_buf && pos + 2u < warn_cap) { \
        int _n = snprintf(warn_buf + pos, warn_cap - pos, "%s%s", pos ? "; " : "", (msg)); \
        if (_n > 0) pos += ((size_t)_n < warn_cap - pos) ? (size_t)_n : (warn_cap - pos - 1u); \
    } \
} while (0)

    if (!is_pro && cfg->fg && cfg->base_highres) {
        flags |= VT_COMPAT_FG_BASE_HIGHRES;
        APPEND_WARN("base_highres=1 skipped while fg=1 on Base PS5");
    }
    if (cfg->fg && cfg->fg_depth_fx == 1u && cfg->fg_sharpness == 0u) {
        flags |= VT_COMPAT_DEPTH_FX_NO_SHARP;
        APPEND_WARN("fg_depth_fx=1 (FG RCAS) requires fg_sharpness > 0");
    }
    if (cfg->drs > 0u && cfg->fps > 0u && cfg->drs > cfg->fps) {
        flags |= VT_COMPAT_DRS_EXCEEDS_FPS;
        APPEND_WARN("drs target clamped to <= fps");
    }
    if (cfg->drs > 0u && cfg->res_pct == 0u) {
        flags |= VT_COMPAT_DRS_NO_RES;
        APPEND_WARN("drs requires res_pct > 0");
    }
    if (cfg->lfc && (cfg->fg || cfg->fgng)) {
        flags |= VT_COMPAT_LFC_WITH_FG;
        APPEND_WARN(cfg->fgng ? "lfc steps aside while fgng=1" : "lfc steps aside while fg=1");
    }
    if (cfg->fgng && cfg->output_res != 0u) {
        flags |= VT_COMPAT_FGNG_OUT_RES;
        APPEND_WARN("FGNG requires 4K output (set Output Resolution to 4K)");
    }
    if (cfg->fgng && (cfg->base_highres || cfg->pro_highres)) {
        flags |= VT_COMPAT_FGNG_HIGHRES;
        APPEND_WARN("HighRes Heap is not recommended with FGNG (1 GiB pool cut)");
    }
    if (cfg->lod_lock) {
        flags |= VT_COMPAT_LOD_LOCK_WARN;
        APPEND_WARN("lod_lock=1 may cause driving rubberbanding");
    }
    if (cfg->pro_highres && cfg->res_pct > 90u && cfg->output_res == 0u) {
        flags |= VT_COMPAT_PRO_100_OOM;
        APPEND_WARN("res_pct>90 with pro_highres leaves minimal main pool (OOM risk; <=90% recommended)");
    }
    if (cfg->fg && cfg->fg_min_fps > 0u && cfg->fg_target_fps > 0u && cfg->fg_min_fps >= cfg->fg_target_fps) {
        flags |= VT_COMPAT_FG_MIN_EXCEEDS;
        APPEND_WARN("fg_min_fps >= fg_target_fps disables FG below target; lower fg_min_fps");
    }
#undef APPEND_WARN
    return flags;
}
