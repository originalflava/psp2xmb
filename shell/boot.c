/* xmbshell entry and hooks (C: taiHEN's TAI_CONTINUE does not compile as C++).
 *
 * Bootstrap as in PSVshellPlus / Vita JP Overlay: SceShell calls
 * sceAVConfigRegisterCallback late in startup, when paf is running; our RCO
 * is loaded from that call, and SceShell's Plugin::PageOpen/PageClose(IDParam)
 * imports are hooked then to follow its pages.
 *
 * Only SceShell's own imports are hooked: nothing in ScePaf or any other
 * shared module (a ScePaf hook crashed every app that uses paf). */
#include <psp2/io/fcntl.h>
#include <psp2/kernel/modulemgr.h>
#include <psp2/kernel/processmgr.h>
#include <psp2/touch.h>
#include <taihen.h>
#include <stdint.h>

#define RCO_PATH "ur0:data/xmbshell/xmbshell.rco"
#define GUARD_PATH "ux0:data/xmbshell.boot"
#define CRASH_PATH "ux0:data/xmbshell.crash.txt"
#define HASH_HOME_PAGE 0x5E9535B3u
#define HASH_STATUS_BAR 0xFFD7E3F0u

void xs_log(const char *fmt, ...);
void xs_stage(const char *step);
void xs_plugin_load(void);
void xs_set_home(void *scene);
void xs_set_statusbar(void *scene);
void xs_page_event(uint32_t hash, int open);
void xs_page_closing(uint32_t hash);
void xs_set_shell_plugin(void *plugin);
void xs_set_close_plugin(void *plugin);
static void touch_hooks(void);

static tai_hook_ref_t s_av_ref, s_open_ref, s_close_ref;
static SceUID s_av_hook = -1, s_open_hook = -1, s_close_hook = -1;

/* ---- font probe (user: PS3 Latin font, step 1 of 2): log-only hooks on the
 * system font library, to see which fonts SceShell opens and how. Nothing is
 * changed: every call goes straight through. First 40 calls logged. */
#define PVF_LIB 0x68D59260
enum { PV_OPEN, PV_FILE, PV_FILE_SUB, PV_MEM, PV_MEM_SUB, PV_DEF_LTN, PV_DEF_JPN, PV_N };
static tai_hook_ref_t s_pv_ref[PV_N];
static SceUID s_pv_hook[PV_N] = {-1, -1, -1, -1, -1, -1, -1};
static int s_pv_logged;
#define PV_LOG(...) do { if (s_pv_logged < 40) s_pv_logged++, xs_log(__VA_ARGS__); } while (0)
/* ScePvfFontStyleInfo (psp2/pvf.h, 0xD8 bytes), local: no new include */
typedef struct {
    float weight;
    uint16_t familyCode, style, subStyle, languageCode, regionCode, countryCode;
    char fontName[64], styleName[64], fileName[64];
    uint32_t extraAttributes, expireDate;
} PvfStyle;
/* step 2: SceShell's Latin system font (scePvfOpen by index, language 2)
 * opens the PS3's SCE-PS3-RD-R-LATIN.TTF from the memory card instead, when
 * the user put it there; any failure opens Sony's own as before */
#define PS3_LATIN_FONT "ur0:data/xmbshell/font/SCE-PS3-RD-R-LATIN.TTF"
static int pv_open(int lib, int index, unsigned mode, int *err) {
    static int (*info_fn)(int, PvfStyle *, int);
    static int (*file_fn)(int, const char *, unsigned, int *);
    if (!info_fn) taiGetModuleExportFunc("SceLibPvf", PVF_LIB, 0xF3E1E8BD, (uintptr_t *)&info_fn);
    if (!file_fn) taiGetModuleExportFunc("SceLibPvf", PVF_LIB, 0xD535520F, (uintptr_t *)&file_fn);
    PvfStyle st = {0};
    int ir = info_fn ? info_fn(lib, &st, index) : -1;
    st.fontName[63] = st.fileName[63] = 0;
    PV_LOG("font: index %d is \"%s\" file \"%s\" language %u (info %08X)", index, st.fontName, st.fileName, st.languageCode, ir);
    SceUID fd = ir >= 0 && st.languageCode == 2 && file_fn ? sceIoOpen(PS3_LATIN_FONT, SCE_O_RDONLY, 0) : -1;
    if (fd >= 0) {
        sceIoClose(fd);
        int e = 0;
        int f = file_fn(lib, PS3_LATIN_FONT, 0 /* file-based stream: read as needed */, &e);
        PV_LOG("font: index %d (Latin) -> PS3 Latin font %08X err %08X%s", index, f, e, f && !e ? "" : ", Sony's kept");
        if (f && !e) {
            if (err) *err = 0;
            return f;
        }
    }
    int r = TAI_CONTINUE(int, s_pv_ref[PV_OPEN], lib, index, mode, err);
    PV_LOG("font: scePvfOpen lib %08X index %d mode %u -> %08X err %08X", lib, index, mode, r, err ? *err : 0);
    return r;
}
static int pv_file(int lib, const char *file, unsigned mode, int *err) {
    int r = TAI_CONTINUE(int, s_pv_ref[PV_FILE], lib, file, mode, err);
    PV_LOG("font: scePvfOpenUserFile \"%.80s\" mode %u -> %08X err %08X", file ? file : "(null)", mode, r, err ? *err : 0);
    return r;
}
static int pv_file_sub(int lib, const char *file, unsigned mode, int sub, int *err) {
    int r = TAI_CONTINUE(int, s_pv_ref[PV_FILE_SUB], lib, file, mode, sub, err);
    PV_LOG("font: scePvfOpenUserFileWithSubfontIndex \"%.80s\" mode %u sub %d -> %08X", file ? file : "(null)", mode, sub, r);
    return r;
}
static int pv_mem(int lib, const void *addr, unsigned size, int *err) {
    int r = TAI_CONTINUE(int, s_pv_ref[PV_MEM], lib, addr, size, err);
    PV_LOG("font: scePvfOpenUserMemory %p size %u -> %08X err %08X", addr, size, r, err ? *err : 0);
    return r;
}
static int pv_mem_sub(int lib, const void *addr, unsigned size, int sub, int *err) {
    int r = TAI_CONTINUE(int, s_pv_ref[PV_MEM_SUB], lib, addr, size, sub, err);
    PV_LOG("font: scePvfOpenUserMemoryWithSubfontIndex %p size %u sub %d -> %08X", addr, size, sub, r);
    return r;
}
/* p26p/p27: the Latin text SceShell draws comes from this shared default font
 * (the two scePvfOpen by index are cn0 / kr0). The PS3 Latin font from the
 * memory card instead, when the user put it there; any error: Sony's. */
static int pv_def_ltn(int lib, int *err) {
    static int (*file_fn)(int, const char *, unsigned, int *);
    if (!file_fn) taiGetModuleExportFunc("SceLibPvf", PVF_LIB, 0xD535520F, (uintptr_t *)&file_fn);
    SceUID fd = file_fn ? sceIoOpen(PS3_LATIN_FONT, SCE_O_RDONLY, 0) : -1;
    if (fd >= 0) {
        sceIoClose(fd);
        int e = 0;
        int f = file_fn(lib, PS3_LATIN_FONT, 0 /* file-based stream: read as needed */, &e);
        xs_log("font: default Latin -> PS3 Latin font %08X err %08X%s", f, e, f && !e ? "" : ", Sony's kept");
        if (f && !e) {
            if (err) *err = 0;
            return f;
        }
    } else xs_log("font: no " PS3_LATIN_FONT ", Sony's Latin font");
    int r = TAI_CONTINUE(int, s_pv_ref[PV_DEF_LTN], lib, err);
    PV_LOG("font: scePvfOpenDefaultLatinFontOnSharedMemory -> %08X err %08X", r, err ? *err : 0);
    return r;
}
static int pv_def_jpn(int lib, int *err) {
    int r = TAI_CONTINUE(int, s_pv_ref[PV_DEF_JPN], lib, err);
    PV_LOG("font: scePvfOpenDefaultJapaneseFontOnSharedMemory -> %08X err %08X", r, err ? *err : 0);
    return r;
}
static void font_probe_hooks(void) {
    static const uint32_t nid[PV_N] = {0xE35434BB, 0xD535520F, 0x10452B86, 0x9E65E4ED, 0xA81570EB, 0x9CBC1A46, 0xFEEE373A};
    static const void *const fn[PV_N] = {pv_open, pv_file, pv_file_sub, pv_mem, pv_mem_sub, pv_def_ltn, pv_def_jpn};
    for (int i = 0; i < PV_N; i++) s_pv_hook[i] = taiHookFunctionExport(&s_pv_ref[i], "SceLibPvf", PVF_LIB, nid[i], fn[i]);
    xs_log("font probe: export hooks open %08X file %08X filesub %08X mem %08X memsub %08X defltn %08X defjpn %08X",
           s_pv_hook[0], s_pv_hook[1], s_pv_hook[2], s_pv_hook[3], s_pv_hook[4], s_pv_hook[5], s_pv_hook[6]);
}

/* IDParam: paf::string (12 bytes) then the id hash */
static uint32_t id_hash(const void *id) { return *(const uint32_t *)((const char *)id + 12); }

/* Plugin::PageClose(IDParam const&, PageCloseParam const&).
 * Our pointers into the page are dropped BEFORE paf frees it. */
static int page_close_patched(void *plugin, const void *id, const void *param) {
    if (id) {
        uint32_t h = id_hash(id);
        xs_page_closing(h);
        xs_set_close_plugin(plugin);
        xs_page_event(h, 0);
    }
    return TAI_CONTINUE(int, s_close_ref, plugin, id, param);
}

/* Plugin::PageOpen(IDParam const&, PageOpenParam const&) */
static void *page_open_patched(void *plugin, const void *id, const void *param) {
    void *scene = TAI_CONTINUE(void *, s_open_ref, plugin, id, param);
    if (id) {
        uint32_t h = id_hash(id);
        xs_page_event(h, 1);
        if (scene && h == HASH_STATUS_BAR) xs_set_statusbar(scene);
        if (scene && h == HASH_HOME_PAGE) {
            xs_stage("home page opened");
            xs_set_shell_plugin(plugin); /* the plugin that owns the home page */
            xs_set_home(scene);
        }
    }
    return scene;
}

static SceInt32 av_register_patched(SceUID cbid, SceInt32 a2) {
    xs_stage("shell ready");
    s_open_hook = taiHookFunctionImport(&s_open_ref, "SceShell", 0x4D9A9DD0, 0x30B442D9, page_open_patched);
    xs_log("hook PageOpen 0x%08X", s_open_hook);
    s_close_hook = taiHookFunctionImport(&s_close_ref, "SceShell", 0x4D9A9DD0, 0x3FE812F6, page_close_patched);
    xs_log("hook PageClose 0x%08X", s_close_hook);
    touch_hooks();
    xs_plugin_load();
    SceInt32 ret = TAI_CONTINUE(SceInt32, s_av_ref, cbid, a2);
    taiHookRelease(s_av_hook, s_av_ref); /* one-shot */
    s_av_hook = -1;
    return ret;
}

/* LiveArea Start by a tap (user p35: DoButtonEvent on the gate started the
 * app with C2-12828-1 - Settings and Friends; a finger on the same gate
 * works). xs_touch_tap() makes SceShell's own touch reads see a finger on
 * x,y (screen pixels) for 120 ms, then no finger for 280 ms: a tap, through
 * SceShell's stock handler. Only SceShell's imports are hooked. */
#define TOUCH_N 4
static SceUID s_touch_hook[TOUCH_N] = {-1, -1, -1, -1};
static tai_hook_ref_t s_touch_ref[TOUCH_N];
static volatile SceUInt64 s_tap_t;
static volatile int s_tap_x, s_tap_y, s_touch_calls, s_tap_seen;
void xs_touch_tap(int x, int y) {
    s_tap_x = x * 2, s_tap_y = y * 2; /* front panel 1920x1088 */
    s_tap_seen = 0;
    s_tap_t = sceKernelGetProcessTimeWide();
}
int xs_touch_calls(void) { return s_touch_calls; }
int xs_touch_tap_seen(void) { return s_tap_seen; }
void xs_touch_tap_reset(void) { s_tap_seen = 0; }
static void touch_inject(SceUInt32 port, SceTouchData *d, int r) {
    s_touch_calls++;
    if (port != SCE_TOUCH_PORT_FRONT || r <= 0 || !d || !s_tap_t) return;
    SceUInt64 dt = sceKernelGetProcessTimeWide() - s_tap_t;
    if (dt > 400000) {
        s_tap_t = 0;
        return;
    }
    for (int i = 0; i < r; i++) {
        if (dt > 120000) {
            d[i].reportNum = 0; /* finger up */
            continue;
        }
        d[i].reportNum = 1;
        d[i].report[0].id = 0x7E;
        d[i].report[0].force = 128;
        d[i].report[0].x = (SceInt16)s_tap_x;
        d[i].report[0].y = (SceInt16)s_tap_y;
        s_tap_seen++;
    }
}
static int touch_peek_p(SceUInt32 port, SceTouchData *d, SceUInt32 n) {
    int r = TAI_CONTINUE(int, s_touch_ref[0], port, d, n);
    touch_inject(port, d, r);
    return r;
}
static int touch_read_p(SceUInt32 port, SceTouchData *d, SceUInt32 n) {
    int r = TAI_CONTINUE(int, s_touch_ref[1], port, d, n);
    touch_inject(port, d, r);
    return r;
}
static int touch_peek2_p(SceUInt32 port, SceTouchData *d, SceUInt32 n) {
    int r = TAI_CONTINUE(int, s_touch_ref[2], port, d, n);
    touch_inject(port, d, r);
    return r;
}
static int touch_read2_p(SceUInt32 port, SceTouchData *d, SceUInt32 n) {
    int r = TAI_CONTINUE(int, s_touch_ref[3], port, d, n);
    touch_inject(port, d, r);
    return r;
}
static void touch_hooks(void) {
    static const uint32_t nid[TOUCH_N] = {0xFF082DF0, 0x169A1D58, 0x3AD3D0A1, 0x39401BEA};
    const void *fn[TOUCH_N] = {touch_peek_p, touch_read_p, touch_peek2_p, touch_read2_p};
    for (int i = 0; i < TOUCH_N; i++) s_touch_hook[i] = taiHookFunctionImport(&s_touch_ref[i], "SceShell", TAI_ANY_LIBRARY, nid[i], fn[i]);
    xs_log("hook SceShell touch: peek %08X read %08X peek2 %08X read2 %08X", s_touch_hook[0], s_touch_hook[1], s_touch_hook[2], s_touch_hook[3]);
}

void _start() __attribute__((weak, alias("module_start")));

int module_start(SceSize args, const void *argp) {
    (void)args;
    (void)argp;
    xs_log("######## xmbshell 0.3 start ########");
    SceUID g = sceIoOpen(GUARD_PATH, SCE_O_RDONLY, 0);
    if (g >= 0) {
        sceIoClose(g);
        /* keep the trail of the crashed boot for the user */
        sceIoRemove(CRASH_PATH);
        if (sceIoRename(GUARD_PATH, CRASH_PATH) < 0) sceIoRemove(GUARD_PATH);
        xs_log("previous boot did not finish: staying off this boot");
        return SCE_KERNEL_START_NO_RESIDENT;
    }
    SceUID fd = sceIoOpen(RCO_PATH, SCE_O_RDONLY, 0);
    if (fd < 0) {
        xs_log("RCO missing at " RCO_PATH " (0x%08X): not starting", fd);
        return SCE_KERNEL_START_NO_RESIDENT;
    }
    sceIoClose(fd);
    g = sceIoOpen(GUARD_PATH, SCE_O_WRONLY | SCE_O_CREAT | SCE_O_TRUNC, 0666);
    if (g >= 0) sceIoClose(g);
    xs_stage("module start");
    /* SceShell import of SceAVConfig: sceAVConfigRegisterCallback */
    s_av_hook = taiHookFunctionImport(&s_av_ref, "SceShell", 0x79E0F03F, 0xFB5E3E74, av_register_patched);
    xs_log("hook sceAVConfigRegisterCallback 0x%08X", s_av_hook);
    font_probe_hooks(); /* log-only (user OK'd this on the boot path) */
    if (s_av_hook < 0) {
        sceIoRemove(GUARD_PATH);
        return SCE_KERNEL_START_NO_RESIDENT;
    }
    return SCE_KERNEL_START_SUCCESS;
}

int module_stop(SceSize args, const void *argp) {
    (void)args;
    (void)argp;
    for (int i = 0; i < TOUCH_N; i++)
        if (s_touch_hook[i] >= 0) taiHookRelease(s_touch_hook[i], s_touch_ref[i]);
    for (int i = 0; i < PV_N; i++)
        if (s_pv_hook[i] >= 0) taiHookRelease(s_pv_hook[i], s_pv_ref[i]);
    if (s_close_hook >= 0) taiHookRelease(s_close_hook, s_close_ref);
    if (s_open_hook >= 0) taiHookRelease(s_open_hook, s_open_ref);
    if (s_av_hook >= 0) taiHookRelease(s_av_hook, s_av_ref);
    return SCE_KERNEL_STOP_SUCCESS;
}
