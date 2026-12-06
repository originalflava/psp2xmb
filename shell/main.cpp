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
#include <psp2/io/fcntl.h>
#include <psp2/kernel/clib.h>
#include <stdarg.h>

using namespace paf;

#define RCO_PATH "ur0:data/xmbshell/xmbshell.rco"
/* Icons of a PSP theme, if the user put them here (file names as the theme's
 * own extracted textures, e.g. tex_game.32bit.png). Never shipped with
 * xmbshell: the user's own files. */
#define THEME_DIR "ux0:data/xmbshell/theme/"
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
        s_label->SetString(paf::wstring(k_cat_names[s_selected]));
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

/* ---------- user theme icons ---------- */

static const char *const k_theme_icons[6] = {"tex_system", "tex_photo", "tex_music",
                                             "tex_video", "tex_game", "tex_network"};

/* Reads a whole file into paf's heap; NULL if missing. */
static void *read_file(const char *path, int *size_out) {
    SceUID fd = sceIoOpen(path, SCE_O_RDONLY, 0);
    if (fd < 0) return NULL;
    int size = (int)sceIoLseek(fd, 0, SCE_SEEK_END);
    sceIoLseek(fd, 0, SCE_SEEK_SET);
    void *buf = size > 0 && size < 4 * 1024 * 1024 ? sce_paf_malloc(size) : NULL;
    if (buf && sceIoRead(fd, buf, size) != size) {
        sce_paf_free(buf);
        buf = NULL;
    }
    sceIoClose(fd);
    *size_out = size;
    return buf;
}

/* Plugin::surface_pool is private in the headers; ScePaf-RE documents it at
 * offset 0xd4 of paf::Plugin. */
static graph::SurfacePool *plugin_surface_pool(void) {
    return *(graph::SurfacePool **)((char *)s_plugin + 0xd4);
}

static void load_theme_icons(void) {
    int loaded = 0;
    for (int i = 0; i < 6; i++) {
        if (!s_cat[i]) continue;
        char path[128];
        sceClibSnprintf(path, sizeof path, THEME_DIR "%s.32bit.png", k_theme_icons[i]);
        int size = 0;
        void *buf = read_file(path, &size);
        if (!buf) {
            sceClibSnprintf(path, sizeof path, THEME_DIR "%s.png", k_theme_icons[i]);
            buf = read_file(path, &size);
        }
        if (!buf) continue;
        graph::Surface::LoadOption opt;
        intrusive_ptr<graph::Surface> surf = graph::Surface::Load(plugin_surface_pool(), buf, size, &opt);
        sce_paf_free(buf);
        if (surf.get()) {
            s_cat[i]->SetTexture(surf);
            loaded++;
        } else {
            xs_log("theme icon %s: decode failed", k_theme_icons[i]);
        }
    }
    xs_log("theme icons loaded: %d/6", loaded);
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
    load_theme_icons();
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

/* ---------- called from boot.c (hooks live in C: TAI_CONTINUE is C-only) ---------- */

extern "C" void xs_plugin_load(void) { plugin_load(); }

extern "C" void xs_set_home(void *scene) { s_home = (ui::Widget *)scene; }
