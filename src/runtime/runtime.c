/*
 * Runtime CFW v1 (docs/plugins.md): catálogo de plugins en HDD, menú en la lista
 * nativa, lanzamiento de plugins exec e instalación/desinstalación desde USB
 * delegada a pkg.sh (proceso aparte: el hilo HMI nunca copia ni borra).
 * Se instala en /mnt/hbdebug/cicfw/runtime.so.
 */
#include "cicfw/runtime.h"
#include "bootstrap/reserved.h"
#include "runtime/cic_hmi.h"
#include "runtime/modules.h"

#include <dlfcn.h>
#include <sys/sysmgr.h>

#include <fcntl.h>
#include <pthread.h>
#include <signal.h>
#include <string.h>
#include <unistd.h>

int spawnl(int mode, const char *path, const char *arg0, ...);
#define CF_P_NOWAITO 3 /* QNX process.h: sin espera y sin zombie */

#define CF_ROOT   "/mnt/hbdebug/cicfw"
#define CF_APPS   CF_ROOT "/apps"
#define CF_PKG    CF_ROOT "/pkg.sh"
#define CF_STATUS CF_ROOT "/pkg.status"
#define CF_LOCK   CF_ROOT "/pkg.lock"
#define CF_LOG    CF_ROOT "/runtime.log"
#define CF_FRAMEWORK_ABI 2u /* 2: módulos native (cicfw/module.h) */
#define CF_VERSION_TEXT "CFW 0.3"

static const char *const kUsbRoots[] = { "/fs/usb0/plugins", "/fs/usb1/plugins" };

static CfEntry g_inst[CF_MAX_ENTRIES];
static CfEntry g_usb[CF_MAX_ENTRIES];
static char g_usb_root[CF_PATH_MAX];
static CfMenu g_menu;

/* Natives instalados al arrancar HmiMain (attach): id + versión. Uno nuevo o con otra
 * versión no puede sustituir al ya mapeado -> ofrecer reinicio. */
static struct { char id[CF_ID_MAX]; char ver[CF_VERSION_MAX]; } g_boot[CF_MAX_ENTRIES];
static int g_nboot;
static char g_rows[CF_ROWS_MAX][CF_ROW_MAX];
static char g_msg[96];

#define CF_MAX_RUNNING 8
static struct { char id[CF_ID_MAX]; int pid; } g_run[CF_MAX_RUNNING];

/* Acciones (hilo HMI) y sondeo (post: puede ser otro hilo) comparten el estado. */
static pthread_mutex_t g_mx = PTHREAD_MUTEX_INITIALIZER;
static pthread_t g_owner;     /* hilo que tiene g_mx (válido si g_locked) */
static int g_locked;
static unsigned g_poll_left;

/* Módulo native en pantalla (página o terminalUI) y dueño de la pantalla completa. */
static int g_cur = -1;
static int g_full = -1;
static unsigned g_pending_event; /* triggerEvent diferido hasta soltar g_mx */

static void rt_lock(void)
{
    pthread_mutex_lock(&g_mx);
    g_owner = pthread_self();
    g_locked = 1;
}

static void rt_unlock(void)
{
    unsigned ev = g_pending_event;
    g_pending_event = 0;
    g_locked = 0;
    pthread_mutex_unlock(&g_mx);
    /* triggerEvent puede reentrar (foco de Apps -> rt_open) en este mismo hilo. */
    if (ev)
        cf_hmi_trigger(ev);
}

static int held_by_me(void)
{
    return g_locked && pthread_equal(g_owner, pthread_self());
}
#define CF_POLL_MS    1000u
#define CF_POLL_LIMIT 600u /* 10 min */

static void rlog(const char *a, const char *b)
{
    /* Log desactivado por defecto: solo escribe si runtime.log ya existe. */
    int f = open(CF_LOG, O_WRONLY | O_APPEND);
    if (f < 0)
        return;
    write(f, a, strlen(a));
    if (b) {
        write(f, " ", 1);
        write(f, b, strlen(b));
    }
    write(f, "\n", 1);
    close(f);
}

static void msg(const char *a, const char *b)
{
    g_msg[0] = 0;
    strncat(g_msg, a, sizeof g_msg - 1);
    if (b)
        strncat(g_msg, b, sizeof g_msg - 1 - strlen(g_msg));
}

static int exists(const char *path)
{
    return access(path, F_OK) == 0;
}

/* Lee la primera línea de pkg.status: "ok|error <op> <id> [detalle]". */
static void read_status(void)
{
    char b[80];
    int f = open(CF_STATUS, O_RDONLY), n;
    if (f < 0)
        return;
    n = read(f, b, sizeof b - 1);
    close(f);
    if (n <= 0)
        return;
    b[n] = 0;
    for (n = 0; b[n] && b[n] != '\n'; ++n)
        ;
    b[n] = 0;
    /* "ok ..." -> sin mensaje; "error <resto>" -> "Error: <resto>" */
    if (b[0] == 'o' && b[1] == 'k' && b[2] == ' ')
        g_msg[0] = 0; /* OK: sin mensaje; solo se muestran errores */
    else if (strncmp(b, "error ", 6) == 0)
        msg("Error: ", b + 6);
    else
        msg(b, 0);
}

static int native_changed(void)
{
    int i, j;
    for (i = 0; i < g_menu.ninstalled; ++i) {
        const CfPlugin *p = &g_inst[i].p;
        if (p->type != CF_TYPE_NATIVE)
            continue;
        for (j = 0; j < g_nboot; ++j)
            if (strcmp(g_boot[j].id, p->id) == 0)
                break;
        if (j == g_nboot || strcmp(g_boot[j].ver, p->version) != 0)
            return 1;
    }
    return 0;
}

static void boot_snapshot(void)
{
    int i, n = cf_scan_installed(CF_APPS, g_inst, CF_MAX_ENTRIES);
    g_nboot = 0;
    for (i = 0; i < n; ++i)
        if (g_inst[i].p.type == CF_TYPE_NATIVE) {
            strcpy(g_boot[g_nboot].id, g_inst[i].p.id);
            strcpy(g_boot[g_nboot].ver, g_inst[i].p.version);
            ++g_nboot;
        }
}

/* Como el instalador de AA (dspload sysreboot): sync + reinicio limpio del CIC. */
static void restart_cic(void)
{
    rlog("restart", "sysmgr_reboot");
    sync();
    sync();
    sysmgr_reboot();
}

static void scan(void)
{
    unsigned i;
    g_menu.ninstalled = cf_scan_installed(CF_APPS, g_inst, CF_MAX_ENTRIES);
    g_menu.nusb = -1;
    g_usb_root[0] = 0;
    for (i = 0; i < sizeof kUsbRoots / sizeof kUsbRoots[0]; ++i) {
        int n = cf_scan_usb(kUsbRoots[i], g_usb, CF_MAX_ENTRIES);
        if (n >= 0) {
            g_menu.nusb = n;
            strcpy(g_usb_root, kUsbRoots[i]);
            break;
        }
    }
    g_menu.busy = exists(CF_LOCK);
    g_menu.restart = native_changed();
    cf_menu_fix(&g_menu);
}

static void render(void)
{
    char label[128];
    int n = g_menu.page == CF_PAGE_MODULE ? cf_mod_rows(g_cur, g_rows, CF_ROWS_MAX)
                                          : cf_menu_rows(&g_menu, g_rows, CF_ROWS_MAX);
    cf_hmi_set_rows(CF_MODEL_APPLIST, g_rows, n);
    /* Etiqueta vacía salvo mensaje de la última acción. */
    label[0] = 0;
    strncat(label, g_msg, sizeof label - 1);
    cf_hmi_set_text(CF_MODEL_STATUS, label);
}

static int running_slot(const char *id)
{
    int i;
    for (i = 0; i < CF_MAX_RUNNING; ++i)
        if (g_run[i].pid > 0 && strcmp(g_run[i].id, id) == 0) {
            if (kill(g_run[i].pid, 0) == 0)
                return i;
            g_run[i].pid = 0; /* terminó */
        }
    return -1;
}

static void open_native(const CfEntry *e)
{
    int s = cf_mod_open(e->p.id, e->dir, e->p.entry);
    if (s == CF_MOD_ERR_RESTART) {
        msg("reinicio pendiente: ", e->p.name);
    } else if (s < 0) {
        msg("no se pudo cargar: ", e->p.name);
        rlog("native error", e->p.id);
    } else {
        g_cur = s;
        g_menu.page = CF_PAGE_MODULE;
        g_msg[0] = 0;
        rlog("native", e->p.id);
    }
}

/* sh -c "cd '<dir>' && exec ./<entry>": dir e id solo contienen [A-Za-z0-9._/-]. */
static void open_app(const CfEntry *e)
{
    char cmd[CF_PATH_MAX + CF_CMD_MAX + 32];
    int pid, i;
    if (e->p.type == CF_TYPE_NATIVE) {
        open_native(e);
        return;
    }
    if (running_slot(e->p.id) >= 0) {
        msg("ya en marcha: ", e->p.name);
        return;
    }
    cmd[0] = 0;
    strcat(cmd, "cd '");
    strcat(cmd, e->dir);
    strcat(cmd, "' && exec ./");
    strcat(cmd, e->p.entry);
    strcat(cmd, " </dev/null >/dev/null 2>&1");
    pid = spawnl(CF_P_NOWAITO, "/bin/sh", "sh", "-c", cmd, (char *)0);
    rlog("open", cmd);
    if (pid <= 0) {
        msg("no se pudo lanzar: ", e->p.name);
        return;
    }
    for (i = 0; i < CF_MAX_RUNNING; ++i)
        if (g_run[i].pid <= 0 || kill(g_run[i].pid, 0) != 0) {
            strcpy(g_run[i].id, e->p.id);
            g_run[i].pid = pid;
            break;
        }
    g_msg[0] = 0;
}

static void pkg(const char *op, const char *a, const char *b, const char *c)
{
    int pid;
    rlog(op, c ? b : a); /* install: id; remove: id */
    if (c)
        pid = spawnl(CF_P_NOWAITO, "/bin/sh", "sh", CF_PKG, op, a, b, c, (char *)0);
    else
        pid = spawnl(CF_P_NOWAITO, "/bin/sh", "sh", CF_PKG, op, a, (char *)0);
    if (pid <= 0)
        msg("no se pudo lanzar pkg.sh", 0);
}

static void run_cmd(CfCmd c)
{
    if (c.kind == CF_CMD_OPEN) {
        open_app(&g_inst[c.index]);
    } else if (c.kind == CF_CMD_INSTALL) {
        const CfEntry *u = &g_usb[c.index];
        pkg("install", u->dir, u->p.id, u->p.version);
        g_msg[0] = 0;
    } else if (c.kind == CF_CMD_RESTART) {
        restart_cic();
    } else if (c.kind == CF_CMD_REMOVE) {
        const CfEntry *e = &g_inst[c.index];
        int s = running_slot(e->p.id);
        if (s >= 0) {
            kill(g_run[s].pid, SIGTERM);
            g_run[s].pid = 0;
        }
        int m = cf_mod_find(e->p.id);
        if (m >= 0) {
            if (g_full == m)
                g_full = -1;
            if (g_cur == m)
                g_cur = -1;
            cf_mod_shutdown(e->p.id);
        }
        pkg("remove", e->p.id, 0, 0);
        g_msg[0] = 0;
    }
}

static void render(void);
static void scan(void);

/* Sondeo de pkg.lock mientras pkg.sh trabaja; al acabar repinta la lista. */
static void poll_pkg(void)
{
    rt_lock();
    if (exists(CF_LOCK) && g_poll_left > 0) {
        --g_poll_left;
        cf_hmi_post(poll_pkg, CF_POLL_MS);
    } else {
        rlog("poll", "done");
        read_status();
        scan();
        render();
    }
    rt_unlock();
}

static void start_poll(void)
{
    g_poll_left = CF_POLL_LIMIT;
    if (cf_hmi_post(poll_pkg, CF_POLL_MS) != 0)
        rlog("poll", "post unavailable");
}

/* --- Servicios para módulos native (modules.h) --- */

static const CicFwModuleV1 *mod_load(const char *path)
{
    void *h = dlopen(path, RTLD_NOW);
    CicFwModuleQueryFn q;
    if (!h) {
        rlog("dlopen", dlerror());
        return 0;
    }
    q = (CicFwModuleQueryFn)dlsym(h, CICFW_MODULE_QUERY_SYMBOL);
    if (!q) {
        rlog("dlsym", path);
        return 0; /* sin dlclose: nunca se descarga nada dentro de HmiMain */
    }
    return q();
}

/* Cualquier hilo. Dentro de un callback (g_mx ya es nuestro) el llamante repinta. */
static void mod_refresh(int slot)
{
    if (held_by_me())
        return;
    rt_lock();
    if (g_menu.page == CF_PAGE_MODULE && g_cur == slot)
        render();
    rt_unlock();
}

/* Solo hilo HMI (callbacks del módulo). */
static void mod_enter(int slot)
{
    g_full = slot;
    g_cur = slot;
    g_menu.page = CF_PAGE_MODULE;
    if (held_by_me())
        g_pending_event = CF_EVENT_TO_TERMINAL;
    else
        cf_hmi_trigger(CF_EVENT_TO_TERMINAL);
}

static void mod_leave(int slot)
{
    if (g_full != slot)
        return;
    /* g_full sigue puesto: el foco de Apps (rt_open) vuelve a la página del módulo. */
    if (held_by_me())
        g_pending_event = CF_EVENT_TO_APPS;
    else
        cf_hmi_trigger(CF_EVENT_TO_APPS);
}

static void mod_message(int slot, const char *utf8)
{
    (void)slot;
    if (utf8)
        msg(utf8, 0);
    else
        g_msg[0] = 0;
}

static void mod_log(const char *a, const char *b)
{
    rlog(a, b);
}

static CicFwStatus rt_attach(void *context, void *native_app)
{
    (void)context;
    memset(&g_menu, 0, sizeof g_menu);
    g_menu.installed = g_inst;
    g_menu.usb = g_usb;
    g_menu.framework_abi = CF_FRAMEWORK_ABI;
    if (cf_hmi_init(native_app) != 0) {
        rlog("attach", "HMI symbols missing");
        return CICFW_INCOMPATIBLE;
    }
    {
        CfModEnv env;
        memset(&env, 0, sizeof env);
        env.load = mod_load;
        env.refresh = mod_refresh;
        env.enter_fullscreen = mod_enter;
        env.leave_fullscreen = mod_leave;
        env.set_message = mod_message;
        env.log = mod_log;
        env.parcel_bytes = cf_hmi_parcel_bytes;
        env.native_app = native_app;
        cf_mod_set_env(&env);
    }
    boot_snapshot();
    rlog("attach", CF_VERSION_TEXT);
    return CICFW_OK;
}

static CicFwStatus rt_open(void *context)
{
    (void)context;
    rt_lock();
    g_msg[0] = 0;
    if (g_full >= 0) {
        /* Vuelta desde la pantalla completa: seguir en la página del módulo. */
        int s = g_full;
        g_full = -1;
        g_cur = s;
        g_menu.page = CF_PAGE_MODULE;
        cf_mod_event(s, CICFW_MOD_EV_FOCUS, 1, 0);
    } else {
        g_menu.page = CF_PAGE_APPS;
        g_cur = -1;
    }
    read_status();
    scan();
    render();
    rt_unlock();
    return CICFW_OK;
}

static void rt_shutdown(void *context)
{
    (void)context;
    cf_mod_shutdown_all();
    rlog("shutdown", 0);
}

static int32_t rt_dispatch(void *context, uint32_t kind, uint32_t id, const void *parcel)
{
    (void)context;
    if (kind != CICFW_EV_ACTION || id != CF_ACTION_LIST) {
        /* Teclas del terminalUI (112) y demás IDs reservados: al módulo en pantalla. */
        int32_t r;
        rt_lock();
        r = cf_mod_event(g_full >= 0 ? g_full : g_cur, kind, id, parcel);
        if (g_menu.page == CF_PAGE_MODULE)
            render();
        rt_unlock();
        return r;
    }
    rt_lock();
    if (g_menu.page == CF_PAGE_MODULE) {
        if (cf_mod_select(g_cur, cf_hmi_parcel_row(parcel)) == CICFW_SEL_BACK) {
            g_menu.page = CF_PAGE_APPS;
            g_cur = -1;
            scan();
        }
        render();
        rt_unlock();
        return 1;
    }
    {
        /* Seleccionar contra el estado que se pintó; después volver a leer. */
        int was_busy = g_menu.busy;
        CfCmd c = cf_menu_select(&g_menu, cf_hmi_parcel_row(parcel));
        run_cmd(c);
        scan();
        if (c.kind == CF_CMD_INSTALL || c.kind == CF_CMD_REMOVE) {
            g_menu.busy = 1;
            start_poll();
        }
        else if (was_busy && !g_menu.busy)
            read_status();
        render();
    }
    rt_unlock();
    return 1;
}

static const CicFwRuntimeV1 g_runtime = {
    CICFW_RUNTIME_ABI_MAJOR, sizeof(CicFwRuntimeV1), CICFW_CAP_NONE,
    rt_attach, rt_open, rt_shutdown, rt_dispatch
};

const CicFwRuntimeV1 *cicfw_runtime_query(void) { return &g_runtime; }
