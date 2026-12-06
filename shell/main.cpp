/* xmbshell.suprx (under *main): the XMB home screen, inside SceShell.
 *
 * 0.2: loads our RCO as a paf plugin, opens the XMB page (category bar for
 * now) and hides SceShell's bubble layer. Wave, status bar, Quick Menu,
 * LiveAreas and the PS button stay SceShell's own.
 *
 * Bootstrap as in PSVshellPlus / Vita JP Overlay: SceShell calls
 * sceAVConfigRegisterCallback late in startup, when paf is fully running;
 * our RCO is loaded from that call. All UI work runs on paf's main thread
 * (MainThreadCallList).
 *
 * SceShell home screen (from xmbprobe, FW 3.65):
 *   topmenu_plugin page 5E9535B3 ... Group 18411BF4
 *     ├ Group CBD8EDA5  bubble pages    <- hidden
 *     └ Group 39BDA15F  page dots       <- hidden
 */
#include <limits> /* before paf.h: its vector uses numeric_limits */
#include <paf.h>
#include <taihen.h>
#include <psp2/io/fcntl.h>
#include <psp2/kernel/clib.h>
#include <psp2/kernel/modulemgr.h>
#include <stdarg.h>

using namespace paf;

#define RCO_PATH "ur0:data/xmbshell/xmbshell.rco"
#define LOG_PATH "ux0:data/xmbshell.log"
#define GUARD_PATH "ux0:data/xmbshell.boot"

#define HASH_HOME_PAGE 0x5E9535B3u
#define HASH_BUBBLES 0xCBD8EDA5u
#define HASH_PAGE_DOTS 0x39BDA15Fu

/* paf text info classes have virtual destructors whose deleting variants
 * reference sized delete; no C++ runtime is linked. */
void operator delete(void *p, unsigned int) { sce_paf_free(p); }

/* ---------- log ---------- */

extern "C" void xs_log(const char *fmt, ...) {
    char line[256];
    va_list ap;
    va_start(ap, fmt);
    int n = sceClibVsnprintf(line, sizeof line - 1, fmt, ap);
    va_end(ap);
    if (n <= 0) return;
    if (n > (int)sizeof line - 2) n = sizeof line - 2;
    line[n++] = '\n';
    SceUID fd = sceIoOpen(LOG_PATH, SCE_O_WRONLY | SCE_O_CREAT | SCE_O_APPEND, 0666);
    if (fd >= 0) {
        sceIoWrite(fd, line, n);
        sceIoClose(fd);
    }
}

/* ---------- state ---------- */

static Plugin *s_plugin;
static ui::Scene *s_page;
static ui::Widget *s_cat[6];
static ui::Text *s_label;
static ui::Widget *volatile s_home; /* SceShell's home scene */
static int s_bubbles_hidden;
static int s_selected = 4; /* Game */

static const wchar_t *const k_cat_names[6] = {L"Settings", L"Photo", L"Music", L"Video", L"Game", L"Network"};

/* XMB geometry (paf coordinates: centre origin, y up) */
#define BAR_Y 150.0f
#define SEL_X -240.0f
#define STEP_X 150.0f

/* ---------- SceShell widget search ---------- */

static ui::Widget *find_hash(ui::Widget *w, uint32_t hash, int depth) {
    if (!w || depth > 16) return NULL;
    if (w->GetName().GetIDHash() == hash) return w;
    int n = w->GetChildrenNum();
    for (int i = 0; i < n; i++) {
        ui::Widget *r = find_hash(w->GetChild(i), hash, depth + 1);
        if (r) return r;
    }
    return NULL;
}

/* ---------- per frame, on paf's main thread ---------- */

static void layout_bar(void) {
    for (int i = 0; i < 6; i++)
        if (s_cat[i]) s_cat[i]->SetPos(SEL_X + (i - s_selected) * STEP_X, BAR_Y, 0.0f);
    if (s_label) {
        s_label->SetPos(SEL_X, BAR_Y - 64.0f, 0.0f);
        s_label->SetString(wstring(k_cat_names[s_selected]));
    }
}

static void frame(void *arg) {
    (void)arg;
    if (!s_bubbles_hidden && s_home) {
        ui::Widget *bubbles = find_hash(s_home, HASH_BUBBLES, 0);
        if (bubbles) {
            bubbles->Hide();
            ui::Widget *dots = find_hash(s_home, HASH_PAGE_DOTS, 0);
            if (dots) dots->Hide();
            s_bubbles_hidden = 1;
            xs_log("bubbles hidden (dots %p)", dots);
            sceIoRemove(GUARD_PATH); /* home screen up and changed: clear the boot guard */
        }
    }
}

static void open_page(void) {
    Plugin::PageOpenParam param;
    s_page = s_plugin->PageOpen("xmb_page", param);
    if (!s_page) {
        xs_log("xmb_page failed to open");
        return;
    }
    static const char *const ids[6] = {"xmb_cat_0", "xmb_cat_1", "xmb_cat_2", "xmb_cat_3", "xmb_cat_4", "xmb_cat_5"};
    for (int i = 0; i < 6; i++) s_cat[i] = s_page->FindChild(ids[i]);
    s_label = (ui::Text *)s_page->FindChild("xmb_cat_label");
    layout_bar();
    xs_log("xmb_page open: cats %p..%p label %p", s_cat[0], s_cat[5], s_label);
}

static void plugin_start_cb(Plugin *plugin) {
    if (!plugin) {
        xs_log("plugin start: no plugin");
        return;
    }
    s_plugin = plugin;
    open_page();
    common::MainThreadCallList::Register(frame, NULL);
}

static void plugin_load(void) {
    Plugin::InitParam param;
    param.name = "xmbshell_plugin";
    param.resource_file = RCO_PATH;
    param.caller_name = "__main__";
    param.start_func = plugin_start_cb;
    Plugin::LoadSync(param);
}

/* ---------- hooks ---------- */

static tai_hook_ref_t s_av_ref, s_open_ref;
static SceUID s_av_hook = -1, s_open_hook = -1;

/* SceShell's Plugin::PageOpen(IDParam): note the home scene. */
static ui::Scene *page_open_patched(Plugin *plugin, const IDParam &id, const Plugin::PageOpenParam &param) {
    ui::Scene *scene = TAI_CONTINUE(ui::Scene *, s_open_ref, plugin, id, param);
    if (scene && id.GetIDHash() == HASH_HOME_PAGE) s_home = scene;
    return scene;
}

/* Late in SceShell's startup: paf runs, so load our plugin and hook PageOpen
 * (the home page opens after this). */
static SceInt32 av_register_patched(SceUID cbid, SceInt32 a2) {
    s_open_hook = taiHookFunctionImport(&s_open_ref, "SceShell", 0x4D9A9DD0, 0x30B442D9, (const void *)page_open_patched);
    xs_log("hook PageOpen 0x%08X", s_open_hook);
    plugin_load();
    SceInt32 ret = TAI_CONTINUE(SceInt32, s_av_ref, cbid, a2);
    taiHookRelease(s_av_hook, s_av_ref); /* one-shot */
    s_av_hook = -1;
    return ret;
}

extern "C" {
void _start() __attribute__((weak, alias("module_start")));

int module_start(SceSize args, const void *argp) {
    (void)args;
    (void)argp;
    xs_log("######## xmbshell 0.2 start ########");
    SceUID g = sceIoOpen(GUARD_PATH, SCE_O_RDONLY, 0);
    if (g >= 0) {
        sceIoClose(g);
        sceIoRemove(GUARD_PATH);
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
    /* SceShell import of SceAVConfig: sceAVConfigRegisterCallback */
    s_av_hook = taiHookFunctionImport(&s_av_ref, "SceShell", 0x79E0F03F, 0xFB5E3E74, (const void *)av_register_patched);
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
    return SCE_KERNEL_STOP_SUCCESS;
}
}
