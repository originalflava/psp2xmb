/* xmbshell entry and hooks (C: taiHEN's TAI_CONTINUE does not compile as C++).
 *
 * Bootstrap as in PSVshellPlus / Vita JP Overlay: SceShell calls
 * sceAVConfigRegisterCallback late in startup, when paf is running; our RCO
 * is loaded from that call, and SceShell's Plugin::PageOpen(IDParam) import is
 * hooked then to catch the home page. */
#include <psp2/io/fcntl.h>
#include <psp2/kernel/modulemgr.h>
#include <taihen.h>
#include <psp2/ctrl.h>
#include <stdint.h>

#define RCO_PATH "ur0:data/xmbshell/xmbshell.rco"
#define GUARD_PATH "ux0:data/xmbshell.boot"
#define HASH_HOME_PAGE 0x5E9535B3u

void xs_log(const char *fmt, ...);
void xs_stage(const char *step);
#define CRASH_PATH "ux0:data/xmbshell.crash.txt"
void xs_plugin_load(void);
void xs_set_home(void *scene);
void xs_page_event(uint32_t hash, int open);
void xs_set_statusbar(void *scene);

/* ---------- buttons: while the XMB is in front, SceShell/paf don't get them ----------
 * Otherwise the D-pad also moves SceShell's own focus under the XMB (the
 * notification corner gets selected). Import hooks on the SceCtrl reads of
 * SceShell and ScePaf: our own reads (xmbshell's imports) are untouched. */
volatile int xs_input_owned;
#define XS_MASKED (SCE_CTRL_UP | SCE_CTRL_DOWN | SCE_CTRL_LEFT | SCE_CTRL_RIGHT | SCE_CTRL_CROSS | SCE_CTRL_CIRCLE | \
                   SCE_CTRL_TRIANGLE | SCE_CTRL_SQUARE | SCE_CTRL_LTRIGGER | SCE_CTRL_RTRIGGER | SCE_CTRL_L1 | SCE_CTRL_R1)

#define CTRL_FUNCS 8
static const uint32_t k_ctrl_nids[CTRL_FUNCS] = {0xA9C3CED6, 0x15F81E8C, 0xA59454D3, 0x860BF292,  /* Peek, Peek2, PeekExt, PeekExt2 */
                                                 0x67E7AB83, 0xC4226A3E, 0xE2D99296, 0xA7178860}; /* Read... */
static tai_hook_ref_t s_ctrl_ref[2][CTRL_FUNCS];
static SceUID s_ctrl_hook[2][CTRL_FUNCS];
static int s_ctrl_used[2][CTRL_FUNCS];

static int ctrl_filter(int m, int f, int port, SceCtrlData *d, int count) {
    int r = TAI_CONTINUE(int, s_ctrl_ref[m][f], port, d, count);
    if (!s_ctrl_used[m][f]) {
        s_ctrl_used[m][f] = 1;
        xs_log("ctrl hook %s #%d in use", m ? "ScePaf" : "SceShell", f);
    }
    if (xs_input_owned && r > 0 && d)
        for (int i = 0; i < r && i < count; i++) d[i].buttons &= ~XS_MASKED;
    return r;
}

#define CTRL_HOOK(m, f) \
    static int ctrl_##m##_##f(int port, SceCtrlData *d, int count) { return ctrl_filter(m, f, port, d, count); }
CTRL_HOOK(0, 0) CTRL_HOOK(0, 1) CTRL_HOOK(0, 2) CTRL_HOOK(0, 3) CTRL_HOOK(0, 4) CTRL_HOOK(0, 5) CTRL_HOOK(0, 6) CTRL_HOOK(0, 7)
CTRL_HOOK(1, 0) CTRL_HOOK(1, 1) CTRL_HOOK(1, 2) CTRL_HOOK(1, 3) CTRL_HOOK(1, 4) CTRL_HOOK(1, 5) CTRL_HOOK(1, 6) CTRL_HOOK(1, 7)
static void *const k_ctrl_patch[2][CTRL_FUNCS] = {
    {ctrl_0_0, ctrl_0_1, ctrl_0_2, ctrl_0_3, ctrl_0_4, ctrl_0_5, ctrl_0_6, ctrl_0_7},
    {ctrl_1_0, ctrl_1_1, ctrl_1_2, ctrl_1_3, ctrl_1_4, ctrl_1_5, ctrl_1_6, ctrl_1_7}};

static void hook_ctrl(void) {
    static const char *const mods[2] = {"SceShell", "ScePaf"};
    for (int m = 0; m < 2; m++) {
        int ok = 0;
        for (int f = 0; f < CTRL_FUNCS; f++) {
            s_ctrl_hook[m][f] = taiHookFunctionImport(&s_ctrl_ref[m][f], mods[m], 0xD197E3C7, k_ctrl_nids[f], k_ctrl_patch[m][f]);
            if (s_ctrl_hook[m][f] >= 0) ok++;
        }
        xs_log("ctrl hooks %s: %d of %d imports", mods[m], ok, CTRL_FUNCS);
    }
}

/* ---------- test: how SceShell itself starts apps (LiveArea Start) ---------- */
static tai_hook_ref_t s_l1_ref, s_l2_ref;
static SceUID s_l1_hook = -1, s_l2_hook = -1;

static void log_launch(const char *which, const char *name, const char *param, const void *opt, int r) {
    char hex[200];
    int n = 0;
    hex[0] = 0;
    if (opt)
        for (int i = 0; i < 16 && n < 190; i++) {
            unsigned v = ((const unsigned *)opt)[i];
            static const char *d = "0123456789ABCDEF";
            for (int k = 7; k >= 0; k--) hex[n++] = d[(v >> (k * 4)) & 15];
            hex[n++] = ' ';
        }
    hex[n] = 0;
    xs_log("%s name=%s param=%s opt=%p [%s] -> 0x%08X", which, name ? name : "(null)", param ? param : "(null)", opt, hex, r);
}

/* SceAppMgrUser: sceAppMgrLaunchAppByName2ForShell(name, param, opt) */
static int l1_patched(const char *name, const char *param, void *opt) {
    int r = TAI_CONTINUE(int, s_l1_ref, name, param, opt);
    log_launch("shell ByName2ForShell", name, param, opt, r);
    return r;
}

/* SceAppMgr: _sceAppMgrLaunchAppByName2ForShell(name, param, opt) */
static int l2_patched(const char *name, const char *param, void *opt) {
    int r = TAI_CONTINUE(int, s_l2_ref, name, param, opt);
    log_launch("shell _ByName2ForShell", name, param, opt, r);
    return r;
}

static tai_hook_ref_t s_av_ref, s_open_ref, s_close_ref;
static SceUID s_av_hook = -1, s_open_hook = -1, s_close_hook = -1;

/* Plugin::PageClose(IDParam const&, PageCloseParam const&) */
static int page_close_patched(void *plugin, const void *id, const void *param) {
    if (id) xs_page_event(*(const uint32_t *)((const char *)id + 12), 0);
    return TAI_CONTINUE(int, s_close_ref, plugin, id, param);
}

/* SceShell's Plugin::PageOpen(IDParam const&, PageOpenParam const&).
 * IDParam: paf::string (12 bytes) then the id hash. */
static void *page_open_patched(void *plugin, const void *id, const void *param) {
    void *scene = TAI_CONTINUE(void *, s_open_ref, plugin, id, param);
    if (id) xs_page_event(*(const uint32_t *)((const char *)id + 12), 1);
    if (scene && id && *(const uint32_t *)((const char *)id + 12) == 0xFFD7E3F0u) xs_set_statusbar(scene);
    if (scene && id && *(const uint32_t *)((const char *)id + 12) == HASH_HOME_PAGE) {
        xs_stage("home page opened");
        xs_set_home(scene);
    }
    return scene;
}

static SceInt32 av_register_patched(SceUID cbid, SceInt32 a2) {
    xs_stage("shell ready");
    s_open_hook = taiHookFunctionImport(&s_open_ref, "SceShell", 0x4D9A9DD0, 0x30B442D9, page_open_patched);
    xs_log("hook PageOpen 0x%08X", s_open_hook);
    s_close_hook = taiHookFunctionImport(&s_close_ref, "SceShell", 0x4D9A9DD0, 0x3FE812F6, page_close_patched);
    xs_log("hook PageClose 0x%08X", s_close_hook);
    /* no SceCtrl hooks: ScePaf's code is shared with every app that uses paf
     * (retail games, Settings, the keyboard of VitaShell...), and a hook there
     * jumps into SceShell's memory from those apps: they crashed. */
    xs_plugin_load();
    SceInt32 ret = TAI_CONTINUE(SceInt32, s_av_ref, cbid, a2);
    taiHookRelease(s_av_hook, s_av_ref); /* one-shot */
    s_av_hook = -1;
    return ret;
}

void _start() __attribute__((weak, alias("module_start")));

int module_start(SceSize args, const void *argp) {
    (void)args;
    (void)argp;
    xs_log("######## xmbshell 0.2 start ########");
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
    if (s_av_hook < 0) {
        sceIoRemove(GUARD_PATH);
        return SCE_KERNEL_START_NO_RESIDENT;
    }
    return SCE_KERNEL_START_SUCCESS;
}

int module_stop(SceSize args, const void *argp) {
    (void)args;
    (void)argp;
    if (s_av_hook >= 0) taiHookRelease(s_av_hook, s_av_ref);
    if (s_open_hook >= 0) taiHookRelease(s_open_hook, s_open_ref);
    if (s_close_hook >= 0) taiHookRelease(s_close_hook, s_close_ref);
    if (s_l1_hook >= 0) taiHookRelease(s_l1_hook, s_l1_ref);
    if (s_l2_hook >= 0) taiHookRelease(s_l2_hook, s_l2_ref);
    for (int m = 0; m < 2; m++)
        for (int f = 0; f < CTRL_FUNCS; f++)
            if (s_ctrl_hook[m][f] >= 0) taiHookRelease(s_ctrl_hook[m][f], s_ctrl_ref[m][f]);
    return SCE_KERNEL_STOP_SUCCESS;
}
