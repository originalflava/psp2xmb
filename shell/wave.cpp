/* SceShell wave presets (Step 4).
 *
 * SceWaveParam layout and the ScePaf internal entry points come from psp2wpp
 * by Princess-of-Sleeping (MIT License, Copyright (c) 2022):
 * https://github.com/Princess-of-Sleeping/psp2wpp . No code or plugin of
 * psp2wpp is needed at run time; only the layout and the CEX offsets.
 *
 * How: a SceWaveParam is registered in paf's wave table under the wave the
 * user has selected, then that wave is shown again (scePafGraphicsCurrentWave
 * = 0x20, scePafGraphicsUpdateCurrentWave(index)) so it changes live.
 * In-memory only: nothing on flash changes; Stock = don't register (a reboot
 * brings Sony's values back). */
#include <psp2/kernel/clib.h>
#include <psp2/kernel/modulemgr.h>
#include <taihen.h>
#include <stdint.h>

extern "C" void xs_log(const char *fmt, ...);
/* ScePafGraphics (stub: paf_wave_stub.S; the paf component's stubs lack it) */
extern "C" int scePafGraphicsUpdateCurrentWave(unsigned index, float update_interval);
extern "C" unsigned scePafGraphicsCurrentWave;

struct Col { float r, g, b, a; };
struct V4 { float x, y, z, w; };

struct WaveParam { /* 0x2A0 bytes */
    uint32_t magic, version, color_index, unk_0x0C;
    Col selecter[2];
    struct {
        Col color;
        float diffuse_coeff, specular_coeff, specular_power, fresnel_front, fresnel_control, fresnel_coeff,
            refraction_coeff, refraction_amount, second_reflection;
    } Material;
    uint32_t pad_0x64[3];
    struct {
        float theta_phi[2];
        uint32_t pad[2];
        V4 attn; /* a b c d */
        Col ambient_color, diffuse_color;
        float distance, fade;
    } Light;
    uint32_t pad_0xB8[2];
    struct {
        Col color;
        V4 density; /* a b c d */
        Col light_color;
        float d_scale, d_offset;
        uint32_t pad[2];
    } Fog[2];
    struct {
        float theta_phi[2];
        uint32_t pad[2];
        Col sun_color, zenith_color, horizon_color;
        float distance, sun_power, sun_control, wave_fog_alpha, radius, xscale, side_angle, horizon_angle,
            horizon_blend_range, horizon_curvature, sky_blend_start, sky_blend_range, pos_distortion_scale,
            grad_distortion_scale, horizon_distortion_scale;
    } Sky;
    uint32_t pad_0x1BC;
    struct {
        float gravity, A, logA, patch_size, wind_speed, wind_dir, time_step;
    } FFT;
    uint32_t pad_0x1DC;
    struct {
        V4 translation, rotation, scale;
        Col center_color, edge_color;
        V4 cross_section, cross_section_flat;
        float distortion_scale, global_scale, uv_scale, uv_rotate, center_power, edge_power, decay, shadow_nor_blend;
    } Inst;
    struct {
        float edge_fog[2];
        uint32_t pad[2];
        float pitch_max, pitch_rest, pitch_min, pitch_debug, roll_max, roll_max_zone, zoom, camera_chase;
    } Renderer;
};
/* offsets as psp2wpp documents them */
static_assert(sizeof(WaveParam) == 0x2A0, "SceWaveParam size");
static_assert(__builtin_offsetof(WaveParam, pad_0x64) == 0x64, "Material");
static_assert(__builtin_offsetof(WaveParam, pad_0xB8) == 0xB8, "PointLightSphere");
static_assert(__builtin_offsetof(WaveParam, pad_0x1BC) == 0x1BC, "Sky");
static_assert(__builtin_offsetof(WaveParam, pad_0x1DC) == 0x1DC, "FFTWave");
#define WAVE_MAGIC 0x61776976 /* "viwa" */

/* paf's wave names, by wave (color) index */
static const char *const k_wave_names[0x20] = {
    "effects_default_0512_01", "iboot", "effects_0406_ruby", "effects_0407_purple_01", "effects_0408_01_orange",
    "effects_0411_purple_02", "effects_0415_A5", "effects_0518_dalia", "effects_0518_gray_FLAT", "effects_0518_ruby",
    "effects_A1", "effects_black", "effects_blue_FLAT", "effects_blueTB_0513_01", "effects_bluewhite_05",
    "effects_casis", "effects_green_0512_01", "effects_koiao_0512_01", "effects_maintosh", "effects_marrygold",
    "effects_peach_0512_001", "effects_purple_01", "effects_purplered", "effects_yellow_0512_01",
    "effects_redTB_0513_01", "effects_limegreen_0513_02", "effects_turquoise_0513_01", "effects_color_vari_2g_01",
    "effects_color_vari_2g_02", "effects_color_vari_2g_03", "effects_color_vari_2g_04", "effects_original_01"};

static inline Col C(float r, float g, float b, float a) { Col c = {r, g, b, a}; return c; }
static inline V4 Q(float x, float y, float z, float w) { V4 v = {x, y, z, w}; return v; }

/* ---------- presets ---------- */

/* PS3 Black: Sony's own effects_black shape, motion and FFT (stock 60 fps
 * cost) with every colour and light replaced by a near-monochrome slate
 * palette (#05060A sky .. #343640 highlights): no saturated blue anywhere,
 * brightest value 0.25 (soft grey, never white). */
static void preset_ps3_black(WaveParam *w) {
    w->selecter[0] = C(0.10f, 0.10f, 0.10f, 1.0f);
    w->selecter[1] = C(0.87f, 0.87f, 0.87f, 1.0f);

    w->Material.color = C(0.043f, 0.051f, 0.082f, 1.0f); /* dark charcoal base */
    w->Material.diffuse_coeff = 0.12f; /* low: no flat grey wash */
    w->Material.specular_coeff = 0.60f; /* broad satin sheen */
    w->Material.specular_power = 8.0f;   /* soft, not mirror hotspots */
    w->Material.fresnel_front = 0.0f;
    w->Material.fresnel_control = 0.223180f;
    w->Material.fresnel_coeff = 0.60f;  /* grazing upper folds catch light */
    w->Material.refraction_coeff = 2.082463f;
    w->Material.refraction_amount = 0.10f; /* layered depth */
    w->Material.second_reflection = 0.10f;

    w->Light.theta_phi[0] = 1.430546f, w->Light.theta_phi[1] = 2.468394f;
    w->Light.attn = Q(1.0f, 0.0f, 0.0f, 0.0f);
    w->Light.ambient_color = C(0.020f, 0.024f, 0.039f, 0.2f);
    w->Light.diffuse_color = C(0.204f, 0.212f, 0.251f, 1.0f); /* soft grey from above */
    w->Light.distance = 1.504362f;
    w->Light.fade = 0.919642f;

    /* Fog0, Fog1: black, no light wash */
    w->Fog[0].color = C(0.020f, 0.024f, 0.039f, 1.0f);
    w->Fog[0].density = Q(0.085393f, 0.100541f, 0.248090f, 10.0f); /* half stock: no milky fog */
    w->Fog[0].light_color = C(0.043f, 0.051f, 0.082f, 1.0f);
    w->Fog[0].d_scale = 1.686795f, w->Fog[0].d_offset = 3.051757f;
    w->Fog[1].color = C(0.020f, 0.024f, 0.039f, 1.0f);
    w->Fog[1].density = Q(0.100541f, 0.106011f, 0.111701f, 10.0f); /* half stock: no milky fog */
    w->Fog[1].light_color = C(0.043f, 0.051f, 0.082f, 0.8f);
    w->Fog[1].d_scale = 1.985993f, w->Fog[1].d_offset = 3.051757f;

    w->Sky.theta_phi[0] = 2.440341f, w->Sky.theta_phi[1] = -0.336599f;
    w->Sky.sun_color = C(0.204f, 0.212f, 0.251f, 1.0f);
    w->Sky.zenith_color = C(0.020f, 0.024f, 0.039f, 1.0f);  /* #05060A */
    w->Sky.horizon_color = C(0.043f, 0.051f, 0.082f, 1.0f); /* #0B0D15 */
    w->Sky.distance = 40.216381f;
    w->Sky.sun_power = 6.0f; /* low */
    w->Sky.sun_control = 0.035714f;
    w->Sky.wave_fog_alpha = 0.0f;
    w->Sky.radius = 8.363738f;
    w->Sky.xscale = 0.821428f;
    w->Sky.side_angle = 0.766386f;
    w->Sky.horizon_angle = 0.205699f;
    w->Sky.horizon_blend_range = 0.152587f;
    w->Sky.horizon_curvature = 0.490873f;
    w->Sky.sky_blend_start = 0.0f;
    w->Sky.sky_blend_range = 0.211621f;
    w->Sky.pos_distortion_scale = 0.005146f;
    w->Sky.grad_distortion_scale = 0.005146f;
    w->Sky.horizon_distortion_scale = 0.002108f;

    w->FFT.gravity = 9.710714f;
    w->FFT.A = 0.0f;
    w->FFT.logA = -20.0f;
    w->FFT.patch_size = 98.214286f;
    w->FFT.wind_speed = 10.25f;
    w->FFT.wind_dir = -3.141592f;
    w->FFT.time_step = 0.005815f;

    w->Inst.translation = Q(0.000371f, -0.009445f, -2.550751f, 0.0f);
    w->Inst.rotation = Q(-0.439656f, 0.0f, 0.0f, 0.898165f);
    w->Inst.scale = Q(0.498530f, 0.450897f, 0.435805f, 0.0f);
    w->Inst.center_color = C(0.082f, 0.090f, 0.125f, 0.8f); /* #151720 translucent body */
    w->Inst.edge_color = C(0.204f, 0.212f, 0.251f, 0.8f);   /* #343640 soft grey contour */
    w->Inst.cross_section = Q(0.199972f, 0.253692f, -0.241464f, 2.056981f);
    w->Inst.cross_section_flat = Q(0.169096f, 0.109336f, -0.307033f, 1.053961f);
    w->Inst.distortion_scale = 0.120587f;
    w->Inst.global_scale = 4.922255f;
    w->Inst.uv_scale = 0.879928f;
    w->Inst.uv_rotate = 221.785720f;
    w->Inst.center_power = 0.002791f;
    w->Inst.edge_power = 1.504362f;
    w->Inst.decay = 0.464284f;
    w->Inst.shadow_nor_blend = 0.4f;

    w->Renderer.edge_fog[0] = 0.455357f, w->Renderer.edge_fog[1] = 0.723214f;
    w->Renderer.pitch_max = -1.458596f;
    w->Renderer.pitch_rest = -0.698131f;
    w->Renderer.pitch_min = -0.701248f;
    w->Renderer.pitch_debug = -0.701248f;
    w->Renderer.roll_max = 0.180766f;
    w->Renderer.roll_max_zone = 0.122173f;
    w->Renderer.zoom = 0.535714f;
    w->Renderer.camera_chase = 0.106621f;
}

/* Colorways: one shape (preset_ps3_black: Sony's effects_black geometry and
 * motion, stock cost), colours from this table. All colour fields of the
 * SceWaveParam are written, so nothing of Sony's wave shows through. */
struct Tint {
    const char *key, *name; /* settings.txt "wave <key>", XMB Settings label */
    float bg[3];            /* sky and fog: the screen behind the wave */
    float body[3];          /* ribbon centre and material base */
    float edge[3];          /* contour lines along the folds */
    float light[3];         /* highlight / sheen */
};
static const Tint k_tints[] = {
    {"stock", "Original", {0}, {0}, {0.35f, 0.55f, 0.95f}, {0}}, /* Sony's wave; edge = swatch only */
    {"silver", "Silver", {0.00f, 0.00f, 0.00f}, {0.16f, 0.16f, 0.16f}, {0.90f, 0.90f, 0.90f}, {0.75f, 0.75f, 0.75f}},
    {"pearl", "Pearl", {0.09f, 0.09f, 0.09f}, {0.32f, 0.32f, 0.32f}, {1.00f, 1.00f, 1.00f}, {0.90f, 0.90f, 0.90f}},
    {"gold", "Gold", {0.00f, 0.00f, 0.00f}, {0.16f, 0.12f, 0.04f}, {0.98f, 0.82f, 0.45f}, {0.85f, 0.70f, 0.40f}},
    {"crimson", "Crimson", {0.00f, 0.00f, 0.00f}, {0.20f, 0.02f, 0.03f}, {0.98f, 0.45f, 0.45f}, {0.85f, 0.35f, 0.35f}},
    {"emerald", "Emerald", {0.00f, 0.00f, 0.00f}, {0.02f, 0.15f, 0.07f}, {0.55f, 0.95f, 0.65f}, {0.45f, 0.85f, 0.55f}},
    {"violet", "Violet", {0.00f, 0.00f, 0.00f}, {0.11f, 0.04f, 0.19f}, {0.78f, 0.62f, 0.98f}, {0.65f, 0.50f, 0.90f}},
    {"ocean", "Ocean", {0.00f, 0.00f, 0.00f}, {0.02f, 0.07f, 0.19f}, {0.55f, 0.78f, 1.00f}, {0.45f, 0.65f, 0.95f}},
};
#define NPRESETS (int)(sizeof k_tints / sizeof k_tints[0])
#define STOCK(p) (k_tints[p].key[0] == 's' && k_tints[p].key[1] == 't')

static inline Col T(const float *c, float k, float a) { return C(c[0] * k, c[1] * k, c[2] * k, a); }
static void fill_tint(WaveParam *w, const Tint *t) {
    preset_ps3_black(w); /* shape, motion, light angles, densities */
    w->selecter[0] = T(t->body, 1.0f, 1.0f);
    w->selecter[1] = T(t->edge, 1.0f, 1.0f);
    w->Material.color = T(t->body, 1.0f, 1.0f);
    w->Light.ambient_color = T(t->body, 0.5f, 0.2f);
    w->Light.diffuse_color = T(t->light, 1.0f, 1.0f);
    for (int i = 0; i < 2; i++) {
        w->Fog[i].color = T(t->bg, 1.0f, 1.0f);
        w->Fog[i].light_color = T(t->bg, 1.0f, i ? 0.8f : 1.0f);
    }
    w->Sky.sun_color = T(t->light, 1.0f, 1.0f);
    w->Sky.zenith_color = T(t->bg, 1.0f, 1.0f);
    w->Sky.horizon_color = T(t->bg, 1.0f, 1.0f);
    w->Sky.wave_fog_alpha = 0.0f;
    w->Inst.center_color = T(t->body, 1.0f, 0.8f);
    w->Inst.edge_color = T(t->edge, 1.0f, 0.8f);
}

extern "C" int wave_preset_count(void) { return NPRESETS; }
extern "C" const char *wave_preset_key(int i) { return i >= 0 && i < NPRESETS ? k_tints[i].key : ""; }
extern "C" const char *wave_preset_name(int i) { return i >= 0 && i < NPRESETS ? k_tints[i].name : ""; }
extern "C" void wave_preset_rgb(int i, float *rgb) { /* the swatch colour */
    for (int c = 0; c < 3; c++) rgb[c] = i >= 0 && i < NPRESETS ? k_tints[i].edge[c] : 1.0f;
}
extern "C" int wave_preset_stock(int i) { return i < 0 || i >= NPRESETS || STOCK(i); }

/* ---------- ScePaf internals (psp2wpp's CEX offsets) ---------- */

static void *(*s_graphics_ctx)(void);            /* ScePafGraphics_4E038C05 */
static void *(*s_wave_info)(void *, int);        /* FUN_8109defe */
static int (*s_wave_set)(void *, const char *, const WaveParam *); /* FUN_810a8080 */
static int s_resolved; /* 0 not yet, 1 ok, -1 unknown firmware */

static int resolve(void) {
    if (s_resolved) return s_resolved;
    s_resolved = -1;
    tai_module_info_t ti;
    ti.size = sizeof ti;
    if (taiGetModuleInfo("ScePaf", &ti) < 0) return xs_log("wave: ScePaf not found"), -1;
    switch (ti.module_nid) {
    case 0xCD679177: case 0x0305714C: case 0xE15A86ED: case 0x73F90499: /* CEX 3.60, 3.61, 3.63, 3.65 */
    case 0xE7A89CA9: case 0x66EC0C5D: case 0x52A49770: case 0x78DF8738: /* 3.67 - 3.70 */
    case 0x09111E96: case 0xD5A425AF: case 0x9CE470B4: case 0x0DBFBA9B: /* 3.71 - 3.74 */
        break;
    default:
        xs_log("wave: unknown ScePaf 0x%08X, presets off", ti.module_nid);
        return -1;
    }
    SceKernelModuleInfo mi;
    sceClibMemset(&mi, 0, sizeof mi);
    mi.size = sizeof mi;
    if (sceKernelGetModuleInfo(ti.modid, &mi) < 0) return xs_log("wave: module info failed"), -1;
    char *text = (char *)mi.segments[0].vaddr;
    s_graphics_ctx = (void *(*)(void))(text + (0x7f7b8 | 1));
    s_wave_info = (void *(*)(void *, int))(text + (0x9d40e | 1));
    s_wave_set = (int (*)(void *, const char *, const WaveParam *))(text + (0xa7590 | 1));
    s_resolved = 1;
    return 1;
}

/* Registers preset p under all 32 wave slots, so whichever wave colour
 * SceShell selects (at boot from the registry, or later in Settings) is the
 * preset. If a wave is already showing, it is shown again (secs: blend).
 * Returns the number of slots set, or < 0. Main thread only. */
extern "C" int wave_apply(int p, float secs) {
    if (wave_preset_stock(p)) return -2;
    if (resolve() < 0) return -1;
    void *ctx = s_graphics_ctx();
    if (!ctx || !*(void **)ctx) return xs_log("wave: no graphics context"), -4;
    void *info = s_wave_info(*(void **)ctx, 0);
    if (!info || !*(void **)info) return xs_log("wave: no wave table"), -5;
    static WaveParam w; /* 672 B, .bss: paf may keep a pointer to it */
    int ok = 0, bad = 0;
    for (unsigned i = 0; i < 0x20; i++) {
        sceClibMemset(&w, 0, sizeof w);
        fill_tint(&w, &k_tints[p]);
        w.magic = WAVE_MAGIC, w.version = 1, w.color_index = i, w.unk_0x0C = 0;
        if (s_wave_set(*(void **)info, k_wave_names[i], &w) < 0) bad++; else ok++;
    }
    unsigned cur = scePafGraphicsCurrentWave;
    if (cur < 0x20) { /* a wave is up already: show it again */
        scePafGraphicsCurrentWave = 0x20;
        scePafGraphicsUpdateCurrentWave(cur, secs);
    }
    xs_log("wave: %s on %d/32 slots (%d failed), current wave %u, %d ms", k_tints[p].key, ok, bad, cur, (int)(secs * 1000.0f));
    return ok ? ok : -6;
}
