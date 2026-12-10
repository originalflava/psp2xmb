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

/* PS3 Black, rewritten: Sony's own effects_black shape, motion and FFT
 * (stock 60 fps cost); every colour strictly R == G == B: a pitch-black sky,
 * fog, material and ambient, the ribbon white / silver / grey movement. */
static void preset_ps3_black(WaveParam *w) {
    w->selecter[0] = C(0.10f, 0.10f, 0.10f, 1.0f);
    w->selecter[1] = C(0.87f, 0.87f, 0.87f, 1.0f);

    w->Material.color = C(0.0f, 0.0f, 0.0f, 1.0f); /* black base */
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
    w->Light.ambient_color = C(0.0f, 0.0f, 0.0f, 0.2f);
    w->Light.diffuse_color = C(0.75f, 0.75f, 0.75f, 1.0f); /* soft grey from above */
    w->Light.distance = 1.504362f;
    w->Light.fade = 0.919642f;

    /* Fog0, Fog1: black, no light wash */
    w->Fog[0].color = C(0.0f, 0.0f, 0.0f, 1.0f);
    w->Fog[0].density = Q(0.085393f, 0.100541f, 0.248090f, 10.0f); /* half stock: no milky fog */
    w->Fog[0].light_color = C(0.0f, 0.0f, 0.0f, 1.0f);
    w->Fog[0].d_scale = 1.686795f, w->Fog[0].d_offset = 3.051757f;
    w->Fog[1].color = C(0.0f, 0.0f, 0.0f, 1.0f);
    w->Fog[1].density = Q(0.100541f, 0.106011f, 0.111701f, 10.0f); /* half stock: no milky fog */
    w->Fog[1].light_color = C(0.0f, 0.0f, 0.0f, 0.8f);
    w->Fog[1].d_scale = 1.985993f, w->Fog[1].d_offset = 3.051757f;

    w->Sky.theta_phi[0] = 2.440341f, w->Sky.theta_phi[1] = -0.336599f;
    w->Sky.sun_color = C(0.75f, 0.75f, 0.75f, 1.0f);
    w->Sky.zenith_color = C(0.0f, 0.0f, 0.0f, 1.0f);  /* black */
    w->Sky.horizon_color = C(0.0f, 0.0f, 0.0f, 1.0f); /* black */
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
    w->Inst.center_color = C(0.30f, 0.30f, 0.30f, 0.8f); /* grey translucent body */
    w->Inst.edge_color = C(0.75f, 0.75f, 0.75f, 0.8f);   /* silver contour */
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

/* Colorways, as the PS3 draws them: one shape (preset_ps3_black: Sony's
 * effects_black geometry and motion, stock cost) and
 *  - PS3 Black: near-black sky/fog, a muted silver-grey ribbon
 *  - the 12 months: the whole sky/fog IS the colour (deeper at the zenith,
 *    richer at the horizon), the ribbon translucent white with a hint of it.
 *    Colours: the PS3's own lines.qrc rgb-01..12.dds (64x32 gradients).
 *  - PS3 Auto: today's month colour by date, dark-tinted at night (by hour)
 *  - Original: Sony's Vita wave, untouched.
 * All colour fields are written, so nothing of Sony's wave shows through. */
struct Tint {
    const char *key, *name;
    float zen[3], hor[3]; /* sky and fog */
    float body[3], edge[3], light[3]; /* ribbon */
    float shine, glow, height, speed; /* Custom 1-3 only; others 1, 0, 1, 1 */
};
#define NMONTH 12
static const float k_month[NMONTH][3] = { /* lines.qrc rgb-MM.dds, mid row */
    {0.750f, 0.750f, 0.750f}, {0.821f, 0.689f, 0.081f}, {0.457f, 0.682f, 0.113f}, {0.877f, 0.499f, 0.598f},
    {0.084f, 0.518f, 0.084f}, {0.587f, 0.388f, 0.781f}, {0.011f, 0.799f, 0.759f}, {0.045f, 0.408f, 0.711f},
    {0.712f, 0.275f, 0.766f}, {0.885f, 0.651f, 0.033f}, {0.525f, 0.361f, 0.125f}, {0.881f, 0.256f, 0.172f}};
static const char *const k_month_key[NMONTH] = {"jan", "feb", "mar", "apr", "may", "jun", "jul", "aug", "sep", "oct", "nov", "dec"};
static const char *const k_month_name[NMONTH] = {"January (Silver)", "February (Gold)", "March (Lime)", "April (Pink)",
    "May (Green)", "June (Lavender)", "July (Turquoise)", "August (Blue)", "September (Purple)", "October (Amber)",
    "November (Brown)", "December (Red)"};
enum { P_STOCK, P_BLACK, P_MONTH0 }; /* PS3 Auto removed (user: muddy month blends) */
#define NCUSTOM 3
#define P_CUSTOM0 (P_MONTH0 + NMONTH)
#define NPRESETS (P_CUSTOM0 + NCUSTOM)
/* Custom 1-3 (XMB Settings > Colour > Custom N, X edits): per slot sky,
 * horizon and ribbon as 0-255 RGB, 9 bytes. main.cpp owns the block (paf
 * heap) and hands it over; NULL = the defaults below */
static const uint8_t *s_custom;
static const uint8_t k_custom_default[NCUSTOM][9] = {
    {20, 24, 30, 110, 118, 128, 225, 228, 232}, /* graphite */
    {6, 30, 34, 30, 120, 118, 200, 240, 236},   /* teal */
    {34, 8, 14, 140, 40, 56, 245, 214, 220}};   /* wine */
extern "C" void wave_custom_set(const uint8_t *rgb27) { s_custom = rgb27; }
extern "C" const uint8_t *wave_custom_default(int slot) { return k_custom_default[slot]; }

/* a month colour as a full tint; night 0..1 darkens the sky (deep colour, not black) */
static void month_tint(Tint *t, const float *c, float night) {
    float zk = 0.42f + (0.10f - 0.42f) * night, hk = 0.80f + (0.28f - 0.80f) * night;
    for (int i = 0; i < 3; i++) {
        t->zen[i] = c[i] * zk;
        t->hor[i] = c[i] * hk;
        t->body[i] = 0.30f + 0.15f * c[i]; /* translucent white, a hint of the colour (was .55: blown out) */
        t->edge[i] = 0.55f + 0.15f * c[i];
        t->light[i] = 0.50f + 0.10f * c[i];
    }
}
static void black_tint(Tint *t) {
    /* strictly monochrome (R == G == B): pitch-black sky/fog, grey-silver ribbon */
    for (int i = 0; i < 3; i++) t->zen[i] = 0.0f, t->hor[i] = 0.0f, t->body[i] = 0.085f, t->edge[i] = 0.22f, t->light[i] = 0.24f; /* user spec */
}

/* the clock no longer drives a colourway (PS3 Auto is gone); kept for main.cpp */
extern "C" void wave_set_clock(int month, int day, int hour, int minute) { (void)month, (void)day, (void)hour, (void)minute; }
/* a custom slot: the user's sky (zenith), horizon (fog) and ribbon */
static void custom_tint(Tint *t, int slot) {
    const uint8_t *v = s_custom ? s_custom + slot * 14 : k_custom_default[slot];
    /* Saturation (byte 13, 128 = as picked): each colour away from / towards
     * its own grey, 0 = black and white, 255 = about twice as vivid */
    float sat = s_custom ? v[13] / 128.0f : 1.0f, cs[9];
    for (int q = 0; q < 3; q++) {
        const uint8_t *c = v + q * 3;
        float l = (0.299f * c[0] + 0.587f * c[1] + 0.114f * c[2]) / 255.0f;
        for (int i = 0; i < 3; i++) {
            float x = l + (c[i] / 255.0f - l) * sat;
            cs[q * 3 + i] = x < 0.0f ? 0.0f : x > 1.0f ? 1.0f : x;
        }
    }
    for (int i = 0; i < 3; i++) {
        float sky = cs[i], hor = cs[3 + i], rib = cs[6 + i];
        t->zen[i] = sky;
        t->hor[i] = hor;
        t->body[i] = rib * 0.45f; /* translucent body, the edge in the full colour (as the months) */
        t->edge[i] = rib * 0.85f;
        t->light[i] = rib * 0.70f;
    }
    if (s_custom) { /* bytes 9-12: shine, glow, height, speed; 128 = the PS3 Black shape */
        t->shine = v[9] / 128.0f, t->glow = v[10] / 255.0f, t->height = v[11] / 128.0f, t->speed = v[12] / 128.0f;
    }
}
/* XMB Settings > Wave: Off (user): the sky and fog stay, the ribbon is fully
 * transparent (holding the current wave at "none" only swapped in Sony's
 * wave, p27). */
static int s_ribbon_off;
extern "C" void wave_set_ribbon_off(int off) { s_ribbon_off = off; }
/* the editor's swatches: a custom colour as the wave shows it (after Saturation) */
extern "C" void wave_custom_rgb(int slot, int part, float *rgb) {
    Tint t;
    t.shine = 1.0f;
    custom_tint(&t, slot);
    const float *c = part == 0 ? t.zen : part == 1 ? t.hor : t.edge; /* ribbon: its full colour (edge = x0.85) */
    for (int i = 0; i < 3; i++) rgb[i] = part == 2 ? c[i] / 0.85f : c[i];
}
static void preset_tint(int p, Tint *t) {
    t->shine = 1.0f, t->glow = 0.0f, t->height = 1.0f, t->speed = 1.0f;
    if (p == P_BLACK) black_tint(t);
    else if (p >= P_CUSTOM0) custom_tint(t, p - P_CUSTOM0);
    else if (p >= P_MONTH0) month_tint(t, k_month[p - P_MONTH0], 0.0f);
}

static inline Col T(const float *c, float k, float a) { return C(c[0] * k, c[1] * k, c[2] * k, a); }
static void fill_tint(WaveParam *w, const Tint *t, int p_black) {
    preset_ps3_black(w); /* shape, motion, light angles, densities */
    w->selecter[0] = T(t->hor, 1.0f, 1.0f);
    w->selecter[1] = T(t->edge, 1.0f, 1.0f);
    w->Material.color = p_black ? C(0.020f, 0.020f, 0.020f, 1.0f) : T(t->body, 1.0f, 1.0f);
    w->Light.ambient_color = p_black ? C(0.015f, 0.015f, 0.015f, 0.2f) : T(t->zen, 1.0f, 0.2f);
    w->Light.diffuse_color = T(t->light, 1.0f, 1.0f);
    w->Fog[0].color = T(t->hor, 1.0f, 1.0f);
    w->Fog[0].light_color = T(t->zen, 1.0f, 1.0f); /* no lit glow band along the bottom */
    w->Fog[1].color = T(t->zen, 1.0f, 1.0f);
    w->Fog[1].light_color = T(t->zen, 1.0f, 0.8f);
    w->Sky.sun_color = p_black ? C(0.0f, 0.0f, 0.0f, 1.0f) : T(t->zen, 1.0f, 1.0f); /* no sun glow: it was the haze low on the left in every colorway */
    w->Sky.zenith_color = T(t->zen, 1.0f, 1.0f);
    w->Sky.horizon_color = T(t->hor, 1.0f, 1.0f);
    w->Sky.wave_fog_alpha = 0.0f;
    w->Inst.center_color = T(t->body, 1.0f, 0.55f); /* translucent ribbon */
    w->Inst.edge_color = T(t->edge, 1.0f, 0.8f);
    /* the blue that stayed in every colorway: the ribbon's refraction and
     * second reflection sample Sony's own (blue) environment, which no colour
     * field reaches. Off: the ribbon shows only our colours (user, test) */
    w->Material.refraction_amount = 0.0f;
    w->Material.second_reflection = 0.0f;
    /* Custom 1-3 extras (user): shine = specular, glow = the sky's sun towards
     * white, height = the ribbon's distortion, speed = the FFT time step */
    w->Material.specular_coeff *= t->shine;
    if (t->glow > 0.0f)
        for (int i = 0; i < 3; i++) (&w->Sky.sun_color.r)[i] = t->zen[i] + (1.0f - t->zen[i]) * t->glow;
    w->Inst.distortion_scale *= t->height;
    w->FFT.time_step *= t->speed;
    if (s_ribbon_off) {
        w->Material.color.a = 0.0f;
        w->Material.diffuse_coeff = 0.0f, w->Material.specular_coeff = 0.0f;
        w->Inst.center_color.a = 0.0f, w->Inst.edge_color.a = 0.0f;
    }
}

extern "C" int wave_preset_count(void) { return NPRESETS; }
extern "C" const char *wave_preset_key(int i) {
    static const char *const k[P_MONTH0] = {"stock", "ps3black"};
    static const char *const kc[NCUSTOM] = {"custom1", "custom2", "custom3"};
    return i >= 0 && i < P_MONTH0 ? k[i] : i >= P_CUSTOM0 && i < NPRESETS ? kc[i - P_CUSTOM0] : i >= P_MONTH0 && i < P_CUSTOM0 ? k_month_key[i - P_MONTH0] : "";
}
extern "C" const char *wave_preset_name(int i) {
    static const char *const n[P_MONTH0] = {"Original (after restart)", "PS3 Black"};
    static const char *const nc[NCUSTOM] = {"Custom 1", "Custom 2", "Custom 3"};
    return i >= 0 && i < P_MONTH0 ? n[i] : i >= P_CUSTOM0 && i < NPRESETS ? nc[i - P_CUSTOM0] : i >= P_MONTH0 && i < P_CUSTOM0 ? k_month_name[i - P_MONTH0] : "";
}
extern "C" int wave_preset_stock(int i) { return i < 0 || i >= NPRESETS || i == P_STOCK; }
extern "C" int wave_preset_auto(int i) { (void)i; return 0; }
extern "C" int wave_preset_custom(int i) { return i >= P_CUSTOM0 && i < NPRESETS ? i - P_CUSTOM0 : -1; }
extern "C" void wave_preset_rgb(int i, float *rgb) { /* the swatch: the sky's colour */
    Tint tt;
    if (i == P_STOCK) {
        rgb[0] = 0.35f, rgb[1] = 0.55f, rgb[2] = 0.95f;
        return;
    }
    preset_tint(i, &tt);
    for (int c = 0; c < 3; c++) rgb[c] = i == P_BLACK ? tt.edge[c] : tt.hor[c];
}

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
/* SceShell's own per-wave colour table (psp2wpp select_wave_color): 31
 * entries of selecter[0] then 31 of selecter[1], in SceShell's data segment.
 * Left alone, the current wave keeps Sony's (blue) colours there. */
static Col *shell_wave_colors(void) {
    static Col *t;
    static int done;
    if (done) return t;
    done = 1;
    tai_module_info_t ti;
    ti.size = sizeof ti;
    if (taiGetModuleInfo("SceShell", &ti) < 0) return NULL;
    SceKernelModuleInfo mi;
    sceClibMemset(&mi, 0, sizeof mi);
    mi.size = sizeof mi;
    if (sceKernelGetModuleInfo(ti.modid, &mi) < 0) return NULL;
    uint32_t off = 0;
    switch (ti.module_nid) {
    case 0x0552F692: case 0x532155E5: case 0xBB4B0A3E: case 0xB96BCFC3: off = 0x12530; break; /* 3.60-3.63 */
    case 0x5549BF1F: case 0x34B4D82E: case 0x12DAC0F3: case 0x0703C828: case 0x2053B5A5:
    case 0xF476E785: case 0x939FFBE9: case 0x734D476A: case 0x51CB6207: off = 0x12540; break; /* 3.65-3.74 */
    case 0xB45216F4: off = 0x122B0; break;
    }
    if (off) t = (Col *)((char *)mi.segments[1].vaddr + off);
    xs_log("wave: SceShell colour table %s (nid %08X)", t ? "found" : "unknown fw", (unsigned)ti.module_nid);
    return t;
}

extern "C" int wave_apply(int p, float secs) {
    if (wave_preset_stock(p)) return -2;
    static int other = -1; /* psp2wpp loaded: its waveparam wins, ours stays off */
    if (other < 0) {
        tai_module_info_t ti;
        ti.size = sizeof ti;
        other = taiGetModuleInfo("psp2wpp", &ti) >= 0;
        if (other) xs_log("wave: psp2wpp is loaded, leaving the wave to it");
    }
    if (other) return -7;
    if (resolve() < 0) return -1;
    void *ctx = s_graphics_ctx();
    if (!ctx || !*(void **)ctx) return xs_log("wave: no graphics context"), -4;
    void *info = s_wave_info(*(void **)ctx, 0);
    if (!info || !*(void **)info) return xs_log("wave: no wave table"), -5;
    static WaveParam w; /* 672 B, .bss: paf may keep a pointer to it */
    Tint tt;
    preset_tint(p, &tt);
    int ok = 0, bad = 0;
    for (unsigned i = 0; i < 0x20; i++) {
        sceClibMemset(&w, 0, sizeof w);
        fill_tint(&w, &tt, p == P_BLACK);
        w.magic = WAVE_MAGIC, w.version = 1, w.color_index = 0x1F, /* psp2wpp: custom waves are 0x1F only; a Sony index (29) tints it */ w.unk_0x0C = 0;
        if (s_wave_set(*(void **)info, k_wave_names[i], &w) < 0) bad++; else ok++;
    }
    if (Col *sc = shell_wave_colors())
        for (int i = 0; i < 0x1F; i++) sc[i] = w.selecter[0], sc[0x1F + i] = w.selecter[1];
    unsigned cur = scePafGraphicsCurrentWave;
    if (cur < 0x20) { /* a wave is up already: show it again */
        scePafGraphicsCurrentWave = 0x20;
        scePafGraphicsUpdateCurrentWave(cur, secs);
    }
    xs_log("wave: %s on %d/32 slots (%d failed), current wave %u, %d ms, reflection off%s", wave_preset_key(p), ok, bad, cur, (int)(secs * 1000.0f), s_ribbon_off ? ", ribbon hidden" : "");
    return ok ? ok : -6;
}
