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
/* paf keeps the surface pools private; we only read them. */
#define private public
#define protected public
#include <paf.h>
#undef private
#undef protected
#include <psp2/io/fcntl.h>
#include <psp2/kernel/clib.h>
#include <stdarg.h>

using namespace paf;

#define RCO_PATH "ur0:data/xmbshell/xmbshell.rco"
/* Icons of a PSP theme, if the user put them here (file names as the theme's
 * own extracted textures, e.g. tex_game.32bit.png). Never shipped with
 * xmbshell: the user's own files. */
#define THEME_DIR "ux0:data/xmbshell/theme/"
#define THEME_DIR_UR0 "ur0:data/xmbshell/theme/"
#define LOG_PATH_UR0 "ur0:data/xmbshell/xmbshell.log"
#define LOG_PATH "ux0:data/xmbshell.log"
#define GUARD_PATH "ux0:data/xmbshell.boot"

#define HASH_HOME_PAGE 0x5E9535B3u
#define HASH_BUBBLES 0xCBD8EDA5u
#define HASH_PAGE_DOTS 0x39BDA15Fu

/* paf text info classes have virtual destructors whose deleting variants
 * reference sized delete; no C++ runtime is linked. */
void operator delete(void *p, unsigned int) { sce_paf_free(p); }

/* ---------- log ---------- */

/* Diagnostics shown on screen (the log may not be writable). */
static int g_log_rc[2] = {1, 1};
static int g_theme_found, g_theme_decoded;
static int g_theme_err;
static char g_theme_err_path[64];

extern "C" void xs_log(const char *fmt, ...) {
    char line[256];
    va_list ap;
    va_start(ap, fmt);
    int n = sceClibVsnprintf(line, sizeof line - 1, fmt, ap);
    va_end(ap);
    if (n <= 0) return;
    if (n > (int)sizeof line - 2) n = sizeof line - 2;
    line[n++] = '\n';
    /* both: next to the RCO (ur0, known readable) and on the memory card */
    static const char *const paths[2] = {LOG_PATH_UR0, LOG_PATH};
    for (int i = 0; i < 2; i++) {
        SceUID fd = sceIoOpen(paths[i], SCE_O_WRONLY | SCE_O_CREAT | SCE_O_APPEND, 0666);
        g_log_rc[i] = fd;
        if (fd >= 0) {
            sceIoWrite(fd, line, n);
            sceIoClose(fd);
        }
    }
}

/* Boot trail: each step is appended to the boot guard file. If the Vita
 * crashes, the next boot renames it to ux0:data/xmbshell.crash.txt, and its
 * last line is the step that crashed. */
extern "C" void xs_stage(const char *step) {
    SceUID fd = sceIoOpen(GUARD_PATH, SCE_O_WRONLY | SCE_O_CREAT | SCE_O_APPEND, 0666);
    if (fd < 0) return;
    int n = 0;
    while (step[n]) n++;
    sceIoWrite(fd, step, n);
    sceIoWrite(fd, "\n", 1);
    sceIoClose(fd);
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
        xs_stage("label pos");
        s_label->SetPos(SEL_X + 200.0f, BAR_Y - 110.0f, 0.0f);
        xs_stage("label size");
        s_label->SetSize(700.0f, 120.0f, 0.0f);
        /* test build: status on screen */
        char d[200];
        sceClibSnprintf(d, sizeof d, "Game\nlog ur0 %08X ux0 %08X\ntheme found %d decoded %d\n%s %08X",
                        (unsigned)g_log_rc[0], (unsigned)g_log_rc[1], g_theme_found, g_theme_decoded,
                        g_theme_err_path, (unsigned)g_theme_err);
        wchar_t w[200];
        int i = 0;
        for (; d[i] && i < 199; i++) w[i] = (wchar_t)(unsigned char)d[i];
        w[i] = 0;
        xs_stage("label text");
        s_label->SetString(paf::wstring(w));
        xs_stage("label done");
    }
}

static void load_theme_icons(void);

static void frame(void *arg) {
    (void)arg;
    if (!s_bubbles_hidden && s_home) {
        ui::Widget *bubbles = find_hash(s_home, HASH_BUBBLES, 0);
        if (bubbles) {
            xs_stage("hide bubbles");
            bubbles->Hide();
            ui::Widget *dots = find_hash(s_home, HASH_PAGE_DOTS, 0);
            if (dots) dots->Hide();
            s_bubbles_hidden = 1;
            xs_log("bubbles hidden (dots %p)", dots);
        }
    }
    /* theme icons a moment after the home screen is up */
    static int frames, theme_done;
    if (s_bubbles_hidden && !theme_done && ++frames >= 30) {
        theme_done = 1;
        load_theme_icons();
        layout_bar();
        xs_stage("theme done");
        sceIoRemove(GUARD_PATH); /* all steps passed: clear the boot guard */
    }
}

/* ---------- user theme icons ---------- */

static const char *const k_theme_icons[6] = {"tex_system", "tex_photo", "tex_music",
                                             "tex_video", "tex_game", "tex_network"};

/* Texture pool: our plugin has none of its own (NULL, which crashed the
 * decoder), so use paf's shared pool, as SceShell's own plugins do. */
static graph::SurfacePool *surface_pool(void) {
    graph::SurfacePool *pool = s_plugin ? s_plugin->surface_pool : NULL;
    if (!pool && Framework::Instance()) pool = Framework::Instance()->surface_pool;
    return pool;
}

/* First existing theme file for an icon; 0 if none. */
static int find_theme_file(const char *name, char *path, int size) {
    static const char *const dirs[2] = {THEME_DIR_UR0, THEME_DIR};
    static const char *const exts[2] = {".32bit.png", ".png"};
    for (int d = 0; d < 2; d++)
        for (int e = 0; e < 2; e++) {
            sceClibSnprintf(path, size, "%s%s%s", dirs[d], name, exts[e]);
            SceUID fd = sceIoOpen(path, SCE_O_RDONLY, 0);
            if (fd >= 0) {
                sceIoClose(fd);
                g_theme_found++;
                return 1;
            }
            if (!g_theme_err) {
                g_theme_err = fd;
                sceClibStrncpy(g_theme_err_path, path, sizeof g_theme_err_path - 1);
            }
        }
    return 0;
}

/* Decoding from a paf file, as QuickMenuReborn loads its textures (decoding
 * from a memory buffer crashed). Runs on paf's main thread once the home
 * screen is up, not during plugin start. */
static void load_theme_icons(void) {
    int loaded = 0;
    char st[96], path[96];
    for (int i = 0; i < 6; i++) {
        if (!s_cat[i]) continue;
        if (!find_theme_file(k_theme_icons[i], path, sizeof path)) continue;
        graph::SurfacePool *pool = surface_pool();
        if (!pool) {
            xs_log("theme: no surface pool, icons skipped");
            break;
        }
        sceClibSnprintf(st, sizeof st, "theme %d open %s", i, path);
        xs_stage(st);
        int32_t err = 0;
        common::SharedPtr<LocalFile> file = LocalFile::Open(path, SCE_O_RDONLY, 0, &err);
        if (err < 0 || !file.get()) {
            xs_log("theme %s: open failed 0x%08X", path, (unsigned)err);
            continue;
        }
        sceClibSnprintf(st, sizeof st, "theme %d decode (pool %p)", i, pool);
        xs_stage(st);
        /* No LoadOption, as QuickMenuReborn: ours made paf reject every file
         * with 0x80AF5500. */
        intrusive_ptr<graph::Surface> surf = graph::Surface::Load(pool, *reinterpret_cast<common::SharedPtr<File> *>(&file));
        /* our plugin's own pool only fits a few textures: then use paf's
         * shared pool (SceShell's) */
        graph::SurfacePool *shared = Framework::Instance() ? Framework::Instance()->surface_pool : NULL;
        if (!surf.get() && shared && shared != pool) {
            file = LocalFile::Open(path, SCE_O_RDONLY, 0, &err);
            if (err >= 0 && file.get())
                surf = graph::Surface::Load(shared, *reinterpret_cast<common::SharedPtr<File> *>(&file));
            xs_log("theme %s: own pool full, shared pool %s", path, surf.get() ? "ok" : "failed too");
        }
        if (!surf.get()) {
            xs_log("theme %s: decode failed", path);
            continue;
        }
        sceClibSnprintf(st, sizeof st, "theme %d set texture", i);
        xs_stage(st);
        int r = s_cat[i]->SetTexture(surf);
        g_theme_decoded++;
        loaded++;
        xs_log("theme %s: decoded, SetTexture %d", path, r);
    }
    xs_log("theme icons loaded: %d/6", loaded);
}

static void open_page(void) {
    Plugin::PageOpenParam param;
    xs_stage("page open");
    s_page = s_plugin->PageOpen("xmb_page", param);
    if (!s_page) {
        xs_log("xmb_page failed to open");
        return;
    }
    static const char *const ids[6] = {"xmb_cat_0", "xmb_cat_1", "xmb_cat_2", "xmb_cat_3", "xmb_cat_4", "xmb_cat_5"};
    for (int i = 0; i < 6; i++) s_cat[i] = s_page->FindChild(ids[i]);
    s_label = (ui::Text *)s_page->FindChild("xmb_cat_label");
    xs_stage("layout");
    layout_bar();
    xs_stage("page ready");
    xs_log("xmb_page open: cats %p..%p label %p", s_cat[0], s_cat[5], s_label);
}

static void plugin_start_cb(Plugin *plugin) {
    if (!plugin) {
        xs_log("plugin start: no plugin");
        return;
    }
    xs_stage("plugin started");
    s_plugin = plugin;
    open_page();
    xs_stage("register frame");
    common::MainThreadCallList::Register(frame, NULL);
}

static void plugin_load(void) {
    Plugin::InitParam param;
    param.name = "xmbshell_plugin";
    param.resource_file = RCO_PATH;
    param.caller_name = "__main__";
    param.start_func = plugin_start_cb;
    xs_stage("plugin load");
    Plugin::LoadSync(param);
    xs_stage("plugin load returned");
}

/* ---------- called from boot.c (hooks live in C: TAI_CONTINUE is C-only) ---------- */

extern "C" void xs_plugin_load(void) { plugin_load(); }

extern "C" void xs_set_home(void *scene) { s_home = (ui::Widget *)scene; }
