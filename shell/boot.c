/* psp2xmb entry and hooks (C: taiHEN's TAI_CONTINUE does not compile as C++).
 *
 * Bootstrap as in PSVshellPlus / Vita JP Overlay: SceShell calls
 * sceAVConfigRegisterCallback late in startup, when paf is running; our RCO
 * is loaded from that call, and SceShell's Plugin::PageOpen/PageClose(IDParam)
 * imports are hooked then to follow its pages.
 *
 * Only SceShell's own imports are hooked: nothing in ScePaf or any other
 * shared module (a ScePaf hook crashed every app that uses paf; the
 * SceLibPvf font hooks crashed Settings and Friends, C2-12828-1). */
#include <psp2/io/fcntl.h>
#include <psp2/kernel/modulemgr.h>
#include <taihen.h>
#include <stdint.h>

#define RCO_PATH "ur0:data/psp2xmb/psp2xmb.rco"
#define GUARD_PATH "ux0:data/psp2xmb.boot"
#define CRASH_PATH "ux0:data/psp2xmb.crash.txt"
#define HASH_HOME_PAGE 0x5E9535B3u
#define HASH_STATUS_BAR 0xFFD7E3F0u

void xs_log(const char *fmt, ...);
void xs_log_new_session(void);
void xs_stage(const char *step);
void xs_plugin_load(void);
void xs_set_home(void *scene);
void xs_set_statusbar(void *scene);
void xs_page_event(uint32_t hash, int open);
void xs_page_closing(uint32_t hash);
void xs_set_shell_plugin(void *plugin);
void xs_set_close_plugin(void *plugin);

static tai_hook_ref_t s_av_ref, s_open_ref, s_close_ref;
static SceUID s_av_hook = -1, s_open_hook = -1, s_close_hook = -1;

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
    if (s_open_hook < 0) xs_log("boot: hook PageOpen failed 0x%08X", s_open_hook);
    s_close_hook = taiHookFunctionImport(&s_close_ref, "SceShell", 0x4D9A9DD0, 0x3FE812F6, page_close_patched);
    if (s_close_hook < 0) xs_log("boot: hook PageClose failed 0x%08X", s_close_hook);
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
    xs_log_new_session();
    xs_log("######## psp2xmb 0.1 start ########");
    SceUID g = sceIoOpen(GUARD_PATH, SCE_O_RDONLY, 0);
    if (g >= 0) {
        sceIoClose(g);
        /* keep the trail of the crashed boot for the user */
        sceIoRemove(CRASH_PATH);
        if (sceIoRename(GUARD_PATH, CRASH_PATH) < 0) sceIoRemove(GUARD_PATH);
        xs_log("crash: previous boot did not finish, psp2xmb stays off this boot (log of it: psp2xmb.old.log)");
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
    if (s_av_hook < 0) xs_log("boot: hook sceAVConfigRegisterCallback failed 0x%08X", s_av_hook);
    else xs_log("boot: success, hooks set");
    if (s_av_hook < 0) {
        sceIoRemove(GUARD_PATH);
        return SCE_KERNEL_START_NO_RESIDENT;
    }
    return SCE_KERNEL_START_SUCCESS;
}

int module_stop(SceSize args, const void *argp) {
    (void)args;
    (void)argp;
    if (s_close_hook >= 0) taiHookRelease(s_close_hook, s_close_ref);
    if (s_open_hook >= 0) taiHookRelease(s_open_hook, s_open_ref);
    if (s_av_hook >= 0) taiHookRelease(s_av_hook, s_av_ref);
    return SCE_KERNEL_STOP_SUCCESS;
}
