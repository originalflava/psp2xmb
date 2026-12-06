/* xmbshell.suprx (under *main): step 1 of the XMB home screen.
 *
 * Hides SceShell's bubble layer, keeping everything else (wave, status bar,
 * Quick Menu, LiveAreas, PS button). Map from xmbprobe, FW 3.65:
 *
 *   topmenu_plugin page 5E9535B3 (Scene)
 *   └ ScrollView 9CC405A3 (home <-> LiveAreas)
 *     └ ... Group 1EF20295 (home) └ Group 18411BF4
 *         ├ Group 37677DEF  folder view
 *         ├ Group CBD8EDA5  bubble pages        <- hidden
 *         └ Group 39BDA15F  page dots           <- hidden
 *
 * How: an import hook on SceShell's Plugin::PageOpen(id) notes the home
 * scene; a PAF main-thread call then finds the two groups by hash and hides
 * them, on SceShell's own UI thread. PAF's code is never patched.
 */
#include <psp2/kernel/modulemgr.h>
#include <psp2/kernel/threadmgr.h>
#include <psp2/kernel/processmgr.h>
#include <psp2/kernel/clib.h>
#include <psp2/io/fcntl.h>
#include <taihen.h>
#include <stdarg.h>
#include <stdint.h>

#define LOG_PATH "ux0:data/xmbshell.log"
#define GUARD_PATH "ux0:data/xmbshell.boot"

void *memset(void *d, int c, unsigned n) {
    unsigned char *p = d;
    while (n--) *p++ = (unsigned char)c;
    return d;
}
void *memcpy(void *d, const void *s, unsigned n) {
    unsigned char *p = d;
    const unsigned char *q = s;
    while (n--) *p++ = *q++;
    return d;
}

/* ---- ScePaf ---- */
#define PAF_MOD "ScePaf"
#define LIB_TOPLEVEL 0x4D9A9DD0
#define LIB_COMMON 0x3C1965CD
#define LIB_WIDGET 0x073F8C68
#define NID_PAGEOPEN_ID 0x30B442D9 /* Plugin::PageOpen(IDParam const&, PageOpenParam const&) */
#define NID_MTC_REGISTER 0x6735B503   /* common::MainThreadCallList::Register(void(*)(void*), void*) */
#define NID_MTC_UNREGISTER 0x4A8115D5 /* common::MainThreadCallList::Unregister(void(*)(void*), void*) */
#define NID_WIDGET_HIDE 0x4588699E    /* ui::Widget::Hide(Timer*, int, float, AnimCB) */

/* ui::Widget layout (32-bit): m_name.m_idhash @0x14C, m_children @0x170 */
#define W_HASH 0x14C
#define W_CHILDREN 0x170

#define HASH_HOME_PAGE 0x5E9535B3u
#define HASH_BUBBLES 0xCBD8EDA5u
#define HASH_PAGE_DOTS 0x39BDA15Fu

/* ---- log ---- */
static void lg(const char *fmt, ...) {
    char line[256];
    va_list ap;
    va_start(ap, fmt);
    int n = sceClibVsnprintf(line, sizeof line, fmt, ap);
    va_end(ap);
    if (n <= 0) return;
    if (n >= (int)sizeof line) n = sizeof line - 1;
    SceUID fd = sceIoOpen(LOG_PATH, SCE_O_WRONLY | SCE_O_CREAT | SCE_O_APPEND, 0666);
    if (fd >= 0) {
        sceIoWrite(fd, line, n);
        sceIoClose(fd);
    }
}

/* ---- PAF calls (resolved at runtime) ---- */
static int (*mtc_register)(void (*fn)(void *), void *arg);
static int (*mtc_unregister)(void (*fn)(void *), void *arg);
static int (*widget_hide)(void *w, void *timer, int opt, float delay, void *cb);

/* ---- home scene, noted by the hook ---- */
static void *volatile g_home;
static tai_hook_ref_t h_open;
static SceUID u_open = -1;

static void *open_hook(void *plugin, const void *id, const void *param) {
    void *scene = TAI_CONTINUE(void *, h_open, plugin, id, param);
    if (scene && id && *(const uint32_t *)((const char *)id + 12) == HASH_HOME_PAGE) g_home = scene;
    return scene;
}

/* Depth-first search by name hash, on the UI thread (tree is live here). */
static void *find(void *w, uint32_t hash, int depth) {
    if (!w || depth > 16) return 0;
    if (*(uint32_t *)((char *)w + W_HASH) == hash) return w;
    void *root = *(void **)((char *)w + W_CHILDREN);
    int count = *(int *)((char *)w + W_CHILDREN + 4);
    if (!root || count <= 0 || count > 500) return 0;
    void *node = *(void **)((char *)root + 4);
    for (int i = 0; i < count && node && node != root; i++) {
        void *r = find(*(void **)((char *)node + 8), hash, depth + 1);
        if (r) return r;
        node = *(void **)((char *)node + 4);
    }
    return 0;
}

static volatile int g_done, g_calls;

/* Runs on SceShell's UI thread (once or every frame, depending on PAF). */
static void on_ui_thread(void *arg) {
    (void)arg;
    g_calls++;
    if (g_done || !g_home) return;
    void *bubbles = find(g_home, HASH_BUBBLES, 0);
    void *dots = find(g_home, HASH_PAGE_DOTS, 0);
    if (!bubbles) return;
    widget_hide(bubbles, 0, 0, 0.0f, 0);
    if (dots) widget_hide(dots, 0, 0, 0.0f, 0);
    g_done = 1;
}

static int setup_thread(SceSize args, void *argp) {
    (void)args;
    (void)argp;
    SceUInt64 t0 = sceKernelGetProcessTimeWide();
    while (sceKernelGetProcessTimeWide() - t0 < 60000000ull) {
        tai_module_info_t info;
        sceClibMemset(&info, 0, sizeof info);
        info.size = sizeof info;
        if (taiGetModuleInfo(PAF_MOD, &info) >= 0) break;
        sceKernelDelayThread(2000);
    }
    uintptr_t a = 0;
    if (taiGetModuleExportFunc(PAF_MOD, LIB_COMMON, NID_MTC_REGISTER, &a) >= 0) mtc_register = (void *)a;
    if (taiGetModuleExportFunc(PAF_MOD, LIB_COMMON, NID_MTC_UNREGISTER, &a) >= 0) mtc_unregister = (void *)a;
    if (taiGetModuleExportFunc(PAF_MOD, LIB_WIDGET, NID_WIDGET_HIDE, &a) >= 0) widget_hide = (void *)a;
    if (!mtc_register || !mtc_unregister || !widget_hide) {
        lg("PAF functions missing: %p %p %p\n", mtc_register, mtc_unregister, widget_hide);
        return 0;
    }
    /* SceShell's imports get linked shortly after ScePaf loads: retry. */
    while (sceKernelGetProcessTimeWide() - t0 < 60000000ull) {
        u_open = taiHookFunctionImport(&h_open, "SceShell", LIB_TOPLEVEL, NID_PAGEOPEN_ID, open_hook);
        if (u_open >= 0 || (unsigned)u_open != 0x9001000Au) break;
        sceKernelDelayThread(2000);
    }
    lg("hook PageOpen -> 0x%08X\n", (unsigned)u_open);
    if (u_open < 0) return 0;
    /* Wait for the home scene, then work on the UI thread. */
    while (!g_home && sceKernelGetProcessTimeWide() - t0 < 60000000ull) sceKernelDelayThread(10000);
    lg("home scene %p\n", g_home);
    if (!g_home) return 0;
    sceKernelDelayThread(3000000); /* let the home screen fill its bubble pages */
    for (int tries = 0; !g_done && tries < 30; tries++) {
        mtc_register(on_ui_thread, 0);
        sceKernelDelayThread(1000000);
        mtc_unregister(on_ui_thread, 0);
    }
    lg("bubbles hidden: %s (UI-thread calls: %d)\n", g_done ? "yes" : "NO", g_calls);
    sceIoRemove(GUARD_PATH); /* made it: clear the boot-loop guard */
    return 0;
}

void _start() __attribute__((weak, alias("module_start")));

int module_start(SceSize argc, const void *args) {
    (void)argc;
    (void)args;
    lg("\n######## xmbshell start ########\n");
    SceUID g = sceIoOpen(GUARD_PATH, SCE_O_RDONLY, 0);
    if (g >= 0) {
        sceIoClose(g);
        sceIoRemove(GUARD_PATH);
        lg("previous boot did not finish: staying off this boot\n");
        return SCE_KERNEL_START_SUCCESS;
    }
    g = sceIoOpen(GUARD_PATH, SCE_O_WRONLY | SCE_O_CREAT | SCE_O_TRUNC, 0666);
    if (g >= 0) sceIoClose(g);
    SceUID th = sceKernelCreateThread("xmbshell_setup", setup_thread, 64, 0x4000, 0, 0, NULL);
    if (th >= 0) sceKernelStartThread(th, 0, NULL);
    return SCE_KERNEL_START_SUCCESS;
}

int module_stop(SceSize argc, const void *args) {
    (void)argc;
    (void)args;
    if (u_open >= 0) taiHookRelease(u_open, h_open);
    return SCE_KERNEL_STOP_SUCCESS;
}
