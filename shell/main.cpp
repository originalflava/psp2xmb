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
#include <psp2/ctrl.h>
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
#define BAR_Y 140.0f
#define SEL_X -300.0f
#define STEP_X 140.0f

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

static ui::Text *s_label_shadow;
static float s_scroll = 4.0f; /* animated position of the bar, in icons */

static void set_label(void) {
    paf::wstring name(k_cat_names[s_selected]);
    if (s_label) s_label->SetString(name);
    if (s_label_shadow) s_label_shadow->SetString(name);
}

static float fabs_(float v) { return v < 0 ? -v : v; }

/* Called every frame: eases the bar toward the selected category. The
 * selected icon is full size and bright, the others smaller and dimmed, as
 * on the PSP. */
static void layout_bar(void) {
    static float drawn = -1.0f; /* position last applied to the widgets */
    s_scroll += (s_selected - s_scroll) * 0.25f;
    if (fabs_(s_selected - s_scroll) < 0.002f) s_scroll = (float)s_selected;
    if (s_scroll == drawn) return; /* nothing moved: leave the widgets alone */
    drawn = s_scroll;
    for (int i = 0; i < 6; i++) {
        if (!s_cat[i]) continue;
        float d = fabs_(i - s_scroll);
        if (d > 1.0f) d = 1.0f;
        float scale = 1.0f - 0.28f * d;
        float x = SEL_X + (i - s_scroll) * STEP_X;
        s_cat[i]->SetPos(x, BAR_Y, 0.0f);
        s_cat[i]->SetScale(scale, scale, 1.0f);
        s_cat[i]->SetColor(1.0f, 1.0f, 1.0f, 1.0f - 0.45f * d);
    }
    if (s_label) s_label->SetPos(SEL_X, BAR_Y - 78.0f, 0.0f);
    if (s_label_shadow) s_label_shadow->SetPos(SEL_X + 2.0f, BAR_Y - 80.0f, 0.0f);
}

/* D-pad left/right, with key repeat when held. */
static void handle_input(void) {
    static unsigned held;
    static int hold_frames;
    SceCtrlData pad;
    sce_paf_memset(&pad, 0, sizeof pad);
    sceCtrlPeekBufferPositive(0, &pad, 1);
    unsigned dir = pad.buttons & (SCE_CTRL_LEFT | SCE_CTRL_RIGHT);
    int move = 0;
    if (dir && dir != held) {
        move = 1;
        hold_frames = 0;
    } else if (dir && ++hold_frames > 18 && hold_frames % 5 == 0) {
        move = 1;
    }
    held = dir;
    if (!move) return;
    int sel = s_selected + ((dir & SCE_CTRL_RIGHT) ? 1 : -1);
    if (sel < 0 || sel > 5) return;
    s_selected = sel;
    set_label();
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
        xs_stage("theme done");
        sceIoRemove(GUARD_PATH); /* all steps passed: clear the boot guard */
    }
    if (s_page && s_home) {
        /* test: does SceShell mark the home scene invisible under a LiveArea? */
        static int last_vis = -1;
        int vis = s_home->IsVisible();
        if (vis != last_vis) {
            xs_log("home visible %d", vis);
            last_vis = vis;
        }
        handle_input();
        layout_bar();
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
    s_label_shadow = (ui::Text *)s_page->FindChild("xmb_cat_label_shadow");
    set_label();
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
