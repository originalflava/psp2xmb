/* xmbprobe.suprx: maps SceShell's UI so the XMB can take over the home screen.
 *
 * Install under *main. It changes nothing: it only hooks ScePaf (the UI
 * framework SceShell is built with) and writes what it sees to
 * ux0:data/xmbprobe.log:
 *   - every PAF plugin SceShell loads (name, resource file)
 *   - every plugin name SceShell looks up
 *   - every page SceShell opens or closes, with the full widget tree of the
 *     page as it is built (class, name, hash, position, size, children)
 *   - 30 s and 90 s after boot, the widget trees of all pages still open
 *
 * Every read of SceShell's memory goes through xmbprobe.skprx, which copies
 * it in the kernel and returns an error for a bad address instead of
 * crashing SceShell. The hooks themselves read nothing: they only note
 * pointers, and the trees are read later from the probe's own thread.
 *
 * Boot-loop guard: ux0:data/xmbprobe.boot exists from start until the first
 * dump. If it's still there at the next start, that boot crashed: the probe
 * then stays off and only logs that.
 *
 * Widget layout (offsets) and NIDs: from the ScePaf-RE project headers.
 */
#include <psp2/kernel/modulemgr.h>
#include <psp2/kernel/threadmgr.h>
#include <psp2/kernel/clib.h>
#include <psp2/kernel/processmgr.h>
#include <psp2/io/fcntl.h>
#include <taihen.h>
#include <stdarg.h>
#include <stdint.h>

#define LOG_PATH "ux0:data/xmbprobe.log"
#define GUARD_PATH "ux0:data/xmbprobe.boot"

/* No C runtime in a plugin: the compiler may still emit these for array and
 * struct initialisation. */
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

/* ---- ScePaf NIDs ---- */
#define PAF_MOD "ScePaf"
#define LIB_TOPLEVEL 0x4D9A9DD0 /* ScePafToplevel: paf::Plugin */
#define LIB_WIDGET 0x073F8C68   /* ScePafWidget: paf::ui::* */
#define NID_FIND 0x004D98CC           /* Plugin::Find(const char *) */
#define NID_LOADSYNC 0xBE479650       /* Plugin::LoadSync(InitParam const&, cb, int) */
#define NID_LOADASYNC 0xF702E40A      /* Plugin::LoadAsync(InitParam const&, cb, int) */
#define NID_PAGEOPEN_ID 0x30B442D9    /* Plugin::PageOpen(IDParam const&, PageOpenParam const&) */
#define NID_PAGEOPEN_EL 0x4B5FE871    /* Plugin::PageOpen(cxml::Element const&, PageOpenParam const&) */
#define NID_PAGECLOSE_ID 0x3FE812F6   /* Plugin::PageClose(IDParam const&, PageCloseParam const&) */
#define NID_PAGECLOSE_EL 0x7AA8DE18   /* Plugin::PageClose(cxml::Element const&, PageCloseParam const&) */
#define NID_PAGECLOSEALL 0xF9639E7F   /* Plugin::PageCloseAll() */

/* ---- object layouts (32-bit) ----
 * paf::string  { char *ptr; size_t count; alloc }            12 bytes
 * IDParam      { string m_id; uint32_t m_idhash; }            16 bytes
 * paf::list    { node *root; int32 count; allocs }            12 bytes
 * list node    { node *prev; node *next; T val; }
 * ui::Widget   m_pos @0x28, m_size @0x48, m_name @0x140,
 *              m_parent @0x168, m_children @0x170
 * InitParam    name @0x00, caller_name @0x0C, resource_file @0x2C */
#define W_POS 0x28
#define W_SIZE 0x48
#define W_NAME 0x140
#define W_PARENT 0x168
#define W_CHILDREN 0x170
#define IP_NAME 0x00
#define IP_CALLER 0x0C
#define IP_RESOURCE 0x2C

static const struct {
    const char *name;
    uint32_t nid;
} k_types[] = {
    {"ButtonBase", 0x0C27E5ED}, {"ScrollView", 0xC1680F39}, {"AppIconBase", 0xCDA6ACBE},
    {"ImageButton", 0xBCDBE29A}, {"PlaneButton", 0x75D4C5F0}, {"ProgressBar", 0x064AF4AA},
    {"RadioButton", 0x9D26B32A}, {"ScrollBar2d", 0x00714ACB}, {"CornerButton", 0x8E8EA698},
    {"PageTurnBase", 0xB37108A7}, {"AppIconSimple", 0xAAECAF31}, {"BusyIndicator", 0xDBCC58BB},
    {"ImageSlideBar", 0xBEEE0DCA}, {"SlidingDrawer", 0x167D054C}, {"ScrollBarTouch", 0xF64A59EF},
    {"ScrollViewBase", 0x2CDBBC1B}, {"CompositeButton", 0xE3AFE3D2}, {"CompositeDrawer", 0x8A9DDAE6},
    {"StateButtonBase", 0x8B0C4F14}, {"ProgressBarTouch", 0xD3057352}, {"ScrollViewParent", 0xDA94A4AE},
    {"Box", 0x3A28435A}, {"Text", 0x45AA2058}, {"Group", 0x4923EE85}, {"Plane", 0xE3700EE7},
    {"Scene", 0x39C194E8}, {"Button", 0x240106D7}, {"Camera", 0x3E2D18C5}, {"Dialog", 0x644CA867},
    {"Widget", 0x6A74B572}, {"NumSpin", 0xE055FBA3}, {"TextBox", 0xBE985097}, {"CheckBox", 0x8EC2F0BF},
    {"FileList", 0x8A33FF2B}, {"ItemSpin", 0x9B72616F}, {"ListItem", 0xCB4AF8D4}, {"ListView", 0x32B98BD0},
    {"PageTurn", 0x2F886BFA}, {"RadioBox", 0xF7086918}, {"RichText", 0x7A10B2CE}, {"SlideBar", 0x63E55B87},
    {"SpinBase", 0xDD6D6411}, {"Supplier", 0x90C77CC5}, {"AppIcon2d", 0xB102817A},
    {"DirectBar", 0x15087DB7}, {"ScrollBar", 0xB3878D10},
};
#define NTYPES (sizeof k_types / sizeof k_types[0])
static uintptr_t g_type_addr[NTYPES];

/* ---------------- log ---------------- */

static SceUID g_lock = -1;
static char g_buf[16384];
static int g_len;
static int g_lines;
#define MAX_LINES 60000

static void flush_locked(void) {
    if (g_len <= 0) return;
    SceUID fd = sceIoOpen(LOG_PATH, SCE_O_WRONLY | SCE_O_CREAT | SCE_O_APPEND, 0666);
    if (fd >= 0) {
        sceIoWrite(fd, g_buf, g_len);
        sceIoClose(fd);
    }
    g_len = 0;
}

static void lg(const char *fmt, ...) {
    char line[320];
    va_list ap;
    va_start(ap, fmt);
    int n = sceClibVsnprintf(line, sizeof line, fmt, ap);
    va_end(ap);
    if (n <= 0) return;
    if (n >= (int)sizeof line) n = sizeof line - 1;
    if (g_lock >= 0) sceKernelLockMutex(g_lock, 1, NULL);
    if (g_lines < MAX_LINES) {
        g_lines++;
        if (g_len + n > (int)sizeof g_buf) flush_locked();
        sceClibMemcpy(g_buf + g_len, line, n);
        g_len += n;
    }
    if (g_lock >= 0) sceKernelUnlockMutex(g_lock, 1);
}

static void lg_flush(void) {
    if (g_lock >= 0) sceKernelLockMutex(g_lock, 1, NULL);
    flush_locked();
    if (g_lock >= 0) sceKernelUnlockMutex(g_lock, 1);
}

/* ---------------- safe reads (through xmbprobe.skprx) ---------------- */

int xmbpRead(const void *src, void *dst, unsigned len);

static int sread(const void *src, void *dst, unsigned len) {
    if (!src || len == 0) return -1;
    return xmbpRead(src, dst, len);
}

/* 0 if unreadable */
static uint32_t rd32(const void *base, uint32_t off) {
    uint32_t v = 0;
    if (!base || sread((const char *)base + off, &v, 4) < 0) return 0;
    return v;
}

static int ok_ptr(const void *p) {
    uintptr_t a = (uintptr_t)p;
    return a >= 0x10000u && !(a & 3);
}

/* Copies a paf::string at base+off into out (printable ASCII only). */
static void rd_str(const void *base, uint32_t off, char *out, int size) {
    out[0] = 0;
    const char *p = (const char *)rd32(base, off);
    uint32_t n = rd32(base, off + 4);
    if (!p || n == 0) return;
    if (n > 200) {
        sceClibSnprintf(out, size, "<str %p/%u>", p, (unsigned)n);
        return;
    }
    unsigned len = n < (unsigned)size - 1 ? n : (unsigned)size - 1;
    if (sread(p, out, len) < 0) {
        sceClibSnprintf(out, size, "<bad %p>", p);
        return;
    }
    for (unsigned i = 0; i < len; i++)
        if (out[i] < 32 || out[i] >= 127) out[i] = '?';
    out[len] = 0;
}

static int fl(const void *w, uint32_t off) { /* float field as int */
    float f = 0;
    if (sread((const char *)w + off, &f, 4) < 0) return -99998;
    if (!(f > -100000.0f && f < 100000.0f)) return -99999;
    return (int)f;
}

/* Class of a widget: find its GetTypeName implementation in its vtable. */
static const char *type_of(const void *w, uint32_t *vt_out) {
    const void *vt = (const void *)rd32(w, 0);
    *vt_out = (uint32_t)(uintptr_t)vt;
    if (!ok_ptr(vt)) return "?";
    static uintptr_t slots[64];
    for (int chunk = 0; chunk < 64; chunk += 16)
        if (sread((const char *)vt + chunk * 4, &slots[chunk], 64) < 0)
            for (int k = 0; k < 16; k++) slots[chunk + k] = 0;
    for (int s = 0; s < 64; s++) {
        uintptr_t f = slots[s] & ~(uintptr_t)1;
        if (!f) continue;
        for (unsigned t = 0; t < NTYPES; t++)
            if (g_type_addr[t] && f == (g_type_addr[t] & ~(uintptr_t)1)) return k_types[t].name;
    }
    return "?";
}

/* ---------------- widget tree ---------------- */

static int g_nodes;

static void walk(const void *w, int depth) {
    if (!ok_ptr(w) || depth > 24 || g_nodes > 20000) return;
    g_nodes++;
    char name[64];
    rd_str(w, W_NAME, name, sizeof name);
    uint32_t hash = rd32(w, W_NAME + 12);
    uint32_t vt;
    const char *type = type_of(w, &vt);
    const void *root = (const void *)rd32(w, W_CHILDREN);
    int count = (int)rd32(w, W_CHILDREN + 4);
    lg("%*s%s %p name='%s' hash=%08X pos=%d,%d size=%dx%d kids=%d vt=%08X\n", depth * 2, "", type, w,
       name, (unsigned)hash, fl(w, W_POS), fl(w, W_POS + 4), fl(w, W_SIZE), fl(w, W_SIZE + 4), count,
       (unsigned)vt);
    if (!ok_ptr(root) || count <= 0 || count > 2000) return;
    const void *node = (const void *)rd32(root, 4); /* root->next */
    for (int i = 0; i < count && ok_ptr(node) && node != root; i++) {
        walk((const void *)rd32(node, 8), depth + 1);
        node = (const void *)rd32(node, 4);
    }
}

/* ---------------- events recorded by the hooks ----------------
 * The hooks only fill this table: no I/O, no locks, no kernel calls. The
 * probe thread logs it. Single writer (SceShell's UI thread) in practice;
 * the thread only reads entries below g_nev. */

enum { EV_OPEN_ID = 1, EV_OPEN_EL, EV_CLOSE_ID, EV_CLOSE_EL, EV_CLOSE_ALL, EV_LOAD };
#define MAX_EV 512
static struct ev {
    int kind;
    void *plugin;
    const void *elem;
    uint32_t hash;
    void *scene;
    SceUInt32 ms;
    char name[40]; /* load: plugin name; open by id: page id */
} g_ev[MAX_EV];
static volatile int g_nev;
static SceUInt64 g_t0;

static void copy_pafstr(const void *str, char *out, int size) {
    /* str is a live paf::string handed to the hook: direct reads are safe */
    out[0] = 0;
    const char *p = *(const char *const *)str;
    unsigned n = *(const unsigned *)((const char *)str + 4);
    if (!p || n == 0) return;
    if (n > (unsigned)size - 1) n = size - 1;
    for (unsigned i = 0; i < n; i++) out[i] = (p[i] >= 32 && p[i] < 127) ? p[i] : '?';
    out[n] = 0;
}

static struct ev *ev_new(int kind) {
    int i = g_nev;
    if (i >= MAX_EV) return 0;
    struct ev *e = &g_ev[i];
    e->kind = kind;
    e->plugin = 0;
    e->elem = 0;
    e->hash = 0;
    e->scene = 0;
    e->name[0] = 0;
    e->ms = (SceUInt32)((sceKernelGetProcessTimeWide() - g_t0) / 1000);
    return e;
}
static void ev_commit(void) { g_nev++; }

/* ---------------- hooks ---------------- */

static tai_hook_ref_t h_loadsync, h_loadasync, h_open_id, h_open_el, h_close_id, h_close_el, h_closeall;
#define NHOOKS 7
static SceUID u_hooks[NHOOKS];

static void loadsync_hook(const void *ip, void *cb, int opt) {
    struct ev *e = ip ? ev_new(EV_LOAD) : 0;
    if (e) {
        copy_pafstr((const char *)ip + IP_NAME, e->name, sizeof e->name);
        ev_commit();
    }
    TAI_CONTINUE(void, h_loadsync, ip, cb, opt);
}

static void loadasync_hook(const void *ip, void *cb, int opt) {
    struct ev *e = ip ? ev_new(EV_LOAD) : 0;
    if (e) {
        copy_pafstr((const char *)ip + IP_NAME, e->name, sizeof e->name);
        e->hash = 1; /* async */
        ev_commit();
    }
    TAI_CONTINUE(void, h_loadasync, ip, cb, opt);
}

static void *open_id_hook(void *plugin, const void *id, const void *param) {
    void *scene = TAI_CONTINUE(void *, h_open_id, plugin, id, param);
    struct ev *e = ev_new(EV_OPEN_ID);
    if (e) {
        e->plugin = plugin;
        e->scene = scene;
        if (id) {
            copy_pafstr(id, e->name, sizeof e->name);
            e->hash = *(const uint32_t *)((const char *)id + 12);
        }
        ev_commit();
    }
    return scene;
}

static void *open_el_hook(void *plugin, const void *elem, const void *param) {
    void *scene = TAI_CONTINUE(void *, h_open_el, plugin, elem, param);
    struct ev *e = ev_new(EV_OPEN_EL);
    if (e) {
        e->plugin = plugin;
        e->elem = elem;
        e->scene = scene;
        ev_commit();
    }
    return scene;
}

static void close_id_hook(void *plugin, const void *id, const void *param) {
    struct ev *e = ev_new(EV_CLOSE_ID);
    if (e) {
        e->plugin = plugin;
        if (id) e->hash = *(const uint32_t *)((const char *)id + 12);
        ev_commit();
    }
    TAI_CONTINUE(void, h_close_id, plugin, id, param);
}

static void close_el_hook(void *plugin, const void *elem, const void *param) {
    struct ev *e = ev_new(EV_CLOSE_EL);
    if (e) {
        e->plugin = plugin;
        e->elem = elem;
        ev_commit();
    }
    TAI_CONTINUE(void, h_close_el, plugin, elem, param);
}

static void closeall_hook(void *plugin) {
    struct ev *e = ev_new(EV_CLOSE_ALL);
    if (e) {
        e->plugin = plugin;
        ev_commit();
    }
    TAI_CONTINUE(void, h_closeall, plugin);
}

/* ---------------- probe thread ---------------- */

static void *(*paf_find)(const char *name);

static const char *plugin_of(const void *plugin, int upto) {
    /* name a plugin pointer: loaded names, looked up with Plugin::Find */
    static char out[40];
    if (!paf_find) return "?";
    for (int i = 0; i < upto; i++)
        if (g_ev[i].kind == EV_LOAD && g_ev[i].name[0] && paf_find(g_ev[i].name) == plugin) {
            sceClibStrncpy(out, g_ev[i].name, sizeof out - 1);
            out[sizeof out - 1] = 0;
            return out;
        }
    return "?";
}

static int g_logged;

static void log_events(void) {
    int n = g_nev;
    for (; g_logged < n; g_logged++) {
        struct ev *e = &g_ev[g_logged];
        switch (e->kind) {
        case EV_LOAD:
            lg("%6u ms load%s plugin='%s'\n", (unsigned)e->ms, e->hash ? "_async" : "", e->name);
            break;
        case EV_OPEN_ID:
            lg("%6u ms page_open plugin=%p id='%s' hash=%08X -> scene %p\n", (unsigned)e->ms, e->plugin,
               e->name, (unsigned)e->hash, e->scene);
            break;
        case EV_OPEN_EL:
            lg("%6u ms page_open plugin=%p element=%p -> scene %p\n", (unsigned)e->ms, e->plugin, e->elem,
               e->scene);
            break;
        case EV_CLOSE_ID:
            lg("%6u ms page_close plugin=%p hash=%08X\n", (unsigned)e->ms, e->plugin, (unsigned)e->hash);
            break;
        case EV_CLOSE_EL:
            lg("%6u ms page_close plugin=%p element=%p\n", (unsigned)e->ms, e->plugin, e->elem);
            break;
        case EV_CLOSE_ALL:
            lg("%6u ms page_close_all plugin=%p\n", (unsigned)e->ms, e->plugin);
            break;
        }
    }
    lg_flush();
}

static void dump_pages(const char *when) {
    log_events();
    int n = g_nev;
    lg("==== %s ====\n", when);
    /* plugin pointers -> names */
    for (int i = 0; i < n; i++) {
        struct ev *e = &g_ev[i];
        if ((e->kind != EV_OPEN_ID && e->kind != EV_OPEN_EL) || !e->scene) continue;
        /* still open? no later close of the same page */
        int open = 1;
        for (int j = i + 1; j < n; j++) {
            struct ev *c = &g_ev[j];
            if (c->plugin != e->plugin) continue;
            if (c->kind == EV_CLOSE_ALL || (c->kind == EV_CLOSE_ID && e->kind == EV_OPEN_ID && c->hash == e->hash) ||
                (c->kind == EV_CLOSE_EL && e->kind == EV_OPEN_EL && c->elem == e->elem))
                open = 0;
            if ((c->kind == EV_OPEN_ID || c->kind == EV_OPEN_EL) && c->scene == e->scene) open = 0; /* reopened later */
        }
        lg("-- page plugin=%p(%s) id='%s' hash=%08X scene=%p %s\n", e->plugin, plugin_of(e->plugin, n), e->name,
           (unsigned)e->hash, e->scene, open ? "OPEN" : "closed");
        if (!open) continue;
        g_nodes = 0;
        walk(e->scene, 1);
        lg_flush();
    }
    lg_flush();
}

static volatile int g_stop;

/* Import hooks: only SceShell's call entries are redirected; PAF's own code
 * stays untouched. (Export hooks rewrite the start of each PAF function, and
 * crashed SceShell ~1-2 s after the first plugin load.) */
static const struct {
    tai_hook_ref_t *ref;
    uint32_t nid;
    const void *fn;
    const char *what;
} k_hooks[NHOOKS] = {
    {&h_loadsync, NID_LOADSYNC, loadsync_hook, "Plugin::LoadSync"},
    {&h_loadasync, NID_LOADASYNC, loadasync_hook, "Plugin::LoadAsync"},
    {&h_open_id, NID_PAGEOPEN_ID, open_id_hook, "Plugin::PageOpen(id)"},
    {&h_open_el, NID_PAGEOPEN_EL, open_el_hook, "Plugin::PageOpen(element)"},
    {&h_close_id, NID_PAGECLOSE_ID, close_id_hook, "Plugin::PageClose(id)"},
    {&h_close_el, NID_PAGECLOSE_EL, close_el_hook, "Plugin::PageClose(element)"},
    {&h_closeall, NID_PAGECLOSEALL, closeall_hook, "Plugin::PageCloseAll"},
};

/* Tries every hook not in yet. Returns how many are still missing. Hooks that
 * fail for another reason than "not linked yet" are given up (logged once). */
static int install(int final) {
    int missing = 0;
    for (int i = 0; i < NHOOKS; i++) {
        if (u_hooks[i] >= 0 || u_hooks[i] == -2) continue;
        SceUID r = taiHookFunctionImport(k_hooks[i].ref, "SceShell", LIB_TOPLEVEL, k_hooks[i].nid, k_hooks[i].fn);
        if (r >= 0) {
            u_hooks[i] = r;
            lg("%6u ms hook %s -> 0x%08X\n", (unsigned)((sceKernelGetProcessTimeWide() - g_t0) / 1000),
               k_hooks[i].what, (unsigned)r);
        } else if ((unsigned)r != 0x9001000Au || final) {
            u_hooks[i] = -2; /* given up */
            lg("hook %s failed 0x%08X\n", k_hooks[i].what, (unsigned)r);
        } else {
            missing++;
        }
    }
    return missing;
}

static void resolve_types(void) {
    for (unsigned t = 0; t < NTYPES; t++) {
        uintptr_t a = 0;
        if (taiGetModuleExportFunc(PAF_MOD, LIB_WIDGET, k_types[t].nid, &a) >= 0) g_type_addr[t] = a;
    }
    int found = 0;
    for (unsigned t = 0; t < NTYPES; t++) found += g_type_addr[t] != 0;
    uintptr_t f = 0;
    if (taiGetModuleExportFunc(PAF_MOD, LIB_TOPLEVEL, NID_FIND, &f) >= 0) paf_find = (void *(*)(const char *))f;
    lg("type names resolved: %d/%d, Plugin::Find %s\n", found, (int)NTYPES, paf_find ? "found" : "missing");
}

static void list_modules(void) {
    static SceUID ids[128];
    SceSize n = 128;
    int r = sceKernelGetModuleList(0xFF, ids, &n);
    lg("module list: 0x%08X, %d modules\n", (unsigned)r, (int)n);
    for (SceSize i = 0; r >= 0 && i < n && i < 128; i++) {
        static SceKernelModuleInfo mi;
        sceClibMemset(&mi, 0, sizeof mi);
        mi.size = sizeof mi;
        if (sceKernelGetModuleInfo(ids[i], &mi) >= 0) lg("  %s  %s\n", mi.module_name, mi.path);
    }
    lg_flush();
}

static int probe_thread(SceSize args, void *argp) {
    (void)args;
    (void)argp;
    /* Wait for ScePaf to load in SceShell, then hook it. */
    int hooked = 0;
    while (!g_stop && sceKernelGetProcessTimeWide() - g_t0 < 60000000ull) {
        tai_module_info_t info;
        sceClibMemset(&info, 0, sizeof info);
        info.size = sizeof info;
        if (taiGetModuleInfo(PAF_MOD, &info) >= 0) {
            lg("ScePaf loaded after %u ms\n", (unsigned)((sceKernelGetProcessTimeWide() - g_t0) / 1000));
            /* SceShell's imports get linked shortly after: retry until in. */
            while (!g_stop && install(0) > 0 && sceKernelGetProcessTimeWide() - g_t0 < 60000000ull)
                sceKernelDelayThread(2000);
            install(1);
            lg_flush();
            hooked = 1;
            break;
        }
        sceKernelDelayThread(2000);
    }
    if (!hooked) lg("ScePaf not found within 60 s\n");
    lg_flush();
    for (int s = 0; s < 10 && !g_stop; s++) {
        sceKernelDelayThread(1000000);
        log_events();
    }
    resolve_types();
    list_modules();
    for (int s = 10; s < 30 && !g_stop; s++) {
        sceKernelDelayThread(1000000);
        log_events();
    }
    if (!g_stop) dump_pages("30 s after boot");
    sceIoRemove(GUARD_PATH); /* this boot made it: clear the boot-loop guard */
    lg("boot guard cleared\n");
    lg_flush();
    for (int s = 30; s < 90 && !g_stop; s++) {
        sceKernelDelayThread(1000000);
        log_events();
    }
    if (!g_stop) dump_pages("90 s after boot");
    lg("probe done\n");
    lg_flush();
    return 0;
}

void _start() __attribute__((weak, alias("module_start")));

int module_start(SceSize argc, const void *args) {
    (void)argc;
    (void)args;
    g_t0 = sceKernelGetProcessTimeWide();
    for (int i = 0; i < NHOOKS; i++) u_hooks[i] = -1;
    {
        /* The log is kept across boots (a crashed boot must leave its lines);
         * only an oversized one is started over. */
        SceUID fd = sceIoOpen(LOG_PATH, SCE_O_RDONLY, 0);
        if (fd >= 0) {
            SceOff size = sceIoLseek(fd, 0, SCE_SEEK_END);
            sceIoClose(fd);
            if (size > 1024 * 1024) sceIoRemove(LOG_PATH);
        }
        fd = sceIoOpen(LOG_PATH, SCE_O_WRONLY | SCE_O_CREAT | SCE_O_APPEND, 0666);
        if (fd >= 0) {
            sceIoWrite(fd, "\n######## xmbprobe start ########\n", 34);
            sceIoClose(fd);
        }
    }
    g_lock = sceKernelCreateMutex("xmbprobe_log", 0, 0, NULL);

    /* Boot-loop guard: the marker is still here if the last boot crashed. */
    {
        SceUID g = sceIoOpen(GUARD_PATH, SCE_O_RDONLY, 0);
        if (g >= 0) {
            sceIoClose(g);
            sceIoRemove(GUARD_PATH);
            lg("previous boot did not finish: probe stays off this boot\n");
            lg_flush();
            return SCE_KERNEL_START_SUCCESS;
        }
        g = sceIoOpen(GUARD_PATH, SCE_O_WRONLY | SCE_O_CREAT | SCE_O_TRUNC, 0666);
        if (g >= 0) sceIoClose(g);
    }
    {
        uint32_t test = 0x12345678, out = 0;
        int r = xmbpRead(&test, &out, 4);
        lg("kernel read test: %d %08X\n", r, (unsigned)out);
    }
    lg_flush();

    SceUID th = sceKernelCreateThread("xmbprobe", probe_thread, 64, 0x4000, 0, 0, NULL);
    if (th >= 0) sceKernelStartThread(th, 0, NULL);
    return SCE_KERNEL_START_SUCCESS;
}

int module_stop(SceSize argc, const void *args) {
    (void)argc;
    (void)args;
    g_stop = 1;
    tai_hook_ref_t *refs[NHOOKS] = {&h_loadsync, &h_loadasync, &h_open_id, &h_open_el,
                                    &h_close_id, &h_close_el, &h_closeall};
    for (int i = 0; i < NHOOKS; i++)
        if (u_hooks[i] >= 0) taiHookRelease(u_hooks[i], *refs[i]);
    lg_flush();
    return SCE_KERNEL_STOP_SUCCESS;
}
