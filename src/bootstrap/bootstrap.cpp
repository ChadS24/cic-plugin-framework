/*
 * Bootstrap CIC en flash (Tarea 1).
 *
 * factory: construye la app nativa y registra handlers para TODOS los IDs reservados
 *   (Abrir + trampolines). El runtime nunca llama a addHandler. Sin HDD ni
 *   updateModel (el adaptador aún no está iniciado).
 * foco:    entrar en el hmiState Apps (evento de foco) hace lo mismo que Abrir.
 * fondo:   un hilo creado en factory espera CF_BG_FIRST_MS y pide con PluginApp::post
 *   (resuelto con dlsym; opcional) una carga sin open en el hilo HMI, para que el
 *   runtime arranque los módulos native con autostart (p.ej. autoconexión de AA).
 *   Reintenta cada CF_BG_RETRY_MS mientras falte el HDD, hasta CF_BG_TRIES veces.
 * Abrir:   loader carga/valida/attach el runtime de HDD y llama open explícito.
 *   Si falla, muestra un texto fijo de fallback en la propia pantalla.
 * trampolín: reenvía (tipo, id, Parcel prestado) al runtime solo si está ATTACHED.
 * destroy: shutdown del runtime (si hubo attach) y destructor nativo.
 *
 * Sin constructores estáticos: el cargador de HmiMain no los ejecuta
 * (todo global aquí es POD inicializado a cero o constante).
 */
#include "cic/cic_plugin_abi.h"
#include "bootstrap/loader.h"
#include "bootstrap/reserved.h"
#include "runtime/input.h"
#include "bootstrap/input_map.h"

#include <pthread.h>
#include <time.h>

extern "C" {
void *dlopen(const char *, int);
void *dlsym(void *, const char *);
}

#ifdef CF_ROUTES
#include "bootstrap/routes.h"
#endif
#ifndef CF_RUNTIME_PATH
#define CF_RUNTIME_PATH "/mnt/hbdebug/cicfw/runtime.so"
#endif

static void *op_load(void *, const char *path) { return dlopen(path, 2 /* RTLD_NOW */); }
static void *op_sym(void *, void *lib, const char *name) { return dlsym(lib, name); }

static const CicFwLoaderOps g_ops = { &op_load, &op_sym, 0 };

/* ---- Per-instance state ----
 * Several manifests may name the same .so: HmiMain maps it once and calls cf_create once per
 * manifest (IDEmu 2026-12-21: two manifests, one .so, two PluginApp objects). Every entry
 * therefore owns its loader, route, trampolines and background runnable here. Allocated with
 * the native operator new and never freed: the runtime keeps the context pointer and ELF
 * images are never unloaded. */
struct Inst;

/* Delegate object of each trampoline: never null (Delegate::empty). */
struct Tramp {
    uint32_t kind;
    uint32_t id;
    Inst *inst;
};

/* Fake bmw::Runnable (same as runtime/cic_hmi.c): {vptr}; owner follows the vptr. */
struct Runnable {
    void *vptr;
    Inst *owner;
};

struct Inst {
    bmw::PluginApp *app;
    CicFwLoader loader;
#ifdef CF_ROUTES
    CfRoute route;
    char slot[16];
#endif
    Tramp tramps[CF_ACTION_COUNT + CF_DATA_COUNT];
    Runnable runnable;
    unsigned bg_tries;
};

#define CF_MAX_INST 32u
static Inst *g_insts[CF_MAX_INST]; /* app -> instance for cf_destroy */
static uint32_t g_input_caps;      /* same symbols for every instance */

static Inst *inst_of(void *app)
{
    unsigned i;
    for (i = 0; i < CF_MAX_INST; ++i)
        if (g_insts[i] && g_insts[i]->app == app)
            return g_insts[i];
    return 0;
}

static void input_capabilities(Inst *in)
{
    cicfw_loader_dispatch(&in->loader, CICFW_EV_CAPABILITIES, g_input_caps, 0);
}

static const char *fallback_text(CicFwStatus rc)
{
    switch (rc) {
    case CICFW_UNAVAILABLE:  return "Runtime unavailable on HDD";
    case CICFW_INCOMPATIBLE: return "Incompatible runtime: restart after updating";
    case CICFW_INVALID:      return "Invalid runtime: restart after updating";
    default:                 return "Runtime startup failed";
    }
}

typedef void (*ActivateData)(bmw::PluginApp *, unsigned, bool);
static ActivateData activate_data;
static bool on_open(void *obj, const bmw::Parcel &)
{
    Inst *in = static_cast<Inst *>(obj);
    CicFwStatus rc = cicfw_loader_open(&in->loader, CF_RUNTIME_PATH);
    if (rc == CICFW_OK) {
        input_capabilities(in);
        if (activate_data) activate_data(in->app, 238u, true);
    }
#ifdef CF_ROUTES
    if (rc != CICFW_OK)
        in->app->updateModel(CF_MODEL_STATUS, fallback_text(rc));
#else
    if (rc == CICFW_OK)
        in->app->updateModel(CF_MODEL_STATUS, "Runtime cargado");
    else if (in->loader.state != CICFW_LOADER_ATTACHED)
        in->app->updateModel(CF_MODEL_STATUS, fallback_text(rc));
#endif
    return true;
}

/* ---- Background load ---- */
#define CF_BG_FIRST_MS 10000u
#define CF_BG_RETRY_MS  5000u
#define CF_BG_TRIES       36u /* 10 s + 36 x 5 s = 3 min at most */

typedef void (*PostFn)(bmw::PluginApp *, void *runnable, unsigned ms);
static const char kPost[] = "_ZN3bmw9PluginApp4postEPNS_8RunnableEj";
static PostFn g_post;
/* vtable {0, 0, D1, D0, run}, empty destructors; filled at run time (no static ctors). */
static void *g_rn_vtable[5];

static void bg_dtor(void *) {}
static void bg_run(void *self)
{
    Inst *in = static_cast<Runnable *>(self)->owner;
    CicFwStatus rc = cicfw_loader_attach(&in->loader, CF_RUNTIME_PATH);
    if (rc == CICFW_OK) input_capabilities(in);
    if (rc == CICFW_UNAVAILABLE && in->loader.state == CICFW_LOADER_EMPTY &&
        in->bg_tries < CF_BG_TRIES) {
        ++in->bg_tries;
        g_post(in->app, &in->runnable, CF_BG_RETRY_MS); /* already on the HMI thread */
    }
}

static void *bg_thread(void *arg)
{
    Inst *in = static_cast<Inst *>(arg);
    struct timespec t;
    t.tv_sec = CF_BG_FIRST_MS / 1000u;
    t.tv_nsec = 0;
    nanosleep(&t, 0); /* the HMI adapter is started by now */
    if (in->loader.state == CICFW_LOADER_EMPTY)
        g_post(in->app, &in->runnable, 0);
    return 0;
}

static void start_background(Inst *in)
{
    void *self = dlopen(0, 2);
    void *sym = self ? dlsym(self, kPost) : 0;
    pthread_t tid;
    if (!sym)
        return; /* no post: load only when the entry opens */
    __builtin_memcpy(&g_post, &sym, sizeof g_post);
    g_rn_vtable[2] = (void *)&bg_dtor;
    g_rn_vtable[3] = (void *)&bg_dtor;
    g_rn_vtable[4] = (void *)&bg_run;
    in->runnable.vptr = &g_rn_vtable[2];
    in->runnable.owner = in;
    if (pthread_create(&tid, 0, &bg_thread, in) == 0)
        pthread_detach(tid);
}

static bool on_tramp(void *obj, const bmw::Parcel &p)
{
    const Tramp *t = static_cast<const Tramp *>(obj);
    return cicfw_loader_dispatch(&t->inst->loader, t->kind, t->id, &p) != 0;
}

/* Private native Map ABI: non-mutating lookup, node+12 holds Variant pointer.
 * Types 16/19 and data+4 are verified in the CIC factory TerminalUI consumer.
 * Resolve optionally: older C13 libraries do not export addHandlerWithMap. */
typedef bool (*MapStub)(void *,const void *);
struct MapHandler { void *object; MapStub stub; };
typedef void (*AddMap)(void *,unsigned,const MapHandler &);
typedef void (*AddMapEvent)(void *,unsigned,unsigned,const MapHandler &);
static CfInputMapOps g_input_ops;
static bool on_key_map(void *obj,const void *map)
{
    Inst *in = static_cast<Inst *>(obj);
    CicFwKeyEventV1 event;
    if (!cf_input_map_key(&g_input_ops,map,&event)) return false;
    return cicfw_loader_dispatch(&in->loader,CICFW_EV_KEY,event.key,&event)!=0;
}
static bool on_focus_map(void *obj,const void *map)
{
    Inst *in = static_cast<Inst *>(obj);
    unsigned visible;
    if (!cf_input_map_focus(&g_input_ops,map,&visible)) return false;
    return cicfw_loader_dispatch(&in->loader,CICFW_EV_VISIBILITY,visible,0)!=0;
}
/* Page visibility (event 11, field 23). Only "visible" is forwarded: it recovers the overlay
 * when the focus event never comes back (phone call, B1107), while a hidden notice may
 * precede the real focus loss and must not close the overlay by itself. */
static bool on_visible_map(void *obj,const void *map)
{
    Inst *in = static_cast<Inst *>(obj);
    unsigned visible;
    if (!cf_input_map_visible(&g_input_ops,map,&visible) || !visible) return false;
    return cicfw_loader_dispatch(&in->loader,CICFW_EV_VISIBILITY,1,0)!=0;
}
static void register_input(Inst *in)
{
    void *self=dlopen(0,2),*a,*b,*l,*t;
    AddMap add;
    AddMapEvent focus;
    MapHandler h;
    if (!self) return;
    a=dlsym(self,"_ZN3bmw9PluginApp17addHandlerWithMapEjRKNS_8DelegateIbRKNS_3MapIjNS_7VariantEEEvvvEE");
    b=dlsym(self,"_ZN3bmw9PluginApp17addHandlerWithMapEjjRKNS_8DelegateIbRKNS_3MapIjNS_7VariantEEEvvvEE");
    l=dlsym(self,"_ZNK3bmw3MapIjNS_7VariantEE10getAssocAtERKjRj");
    t=dlsym(self,"_ZNK3bmw7Variant4typeEv");
    if (!a || !b || !l || !t) return;
    __builtin_memcpy(&add,&a,sizeof add); __builtin_memcpy(&focus,&b,sizeof focus);
    __builtin_memcpy(&g_input_ops.lookup,&l,sizeof g_input_ops.lookup);
    __builtin_memcpy(&g_input_ops.type,&t,sizeof g_input_ops.type);
    h.object=in; h.stub=on_key_map; add(in->app,CF_ACTION_TERMINAL,h);
    h.stub=on_focus_map; focus(in->app,CF_STATE_TERMINAL,CF_EVENT_FOCUS,h);
    focus(in->app,CF_STATE_NATIVE,CF_EVENT_FOCUS,h);
    h.stub=on_visible_map; focus(in->app,CF_STATE_TERMINAL,CF_EVENT_VISIBLE,h);
    focus(in->app,CF_STATE_NATIVE,CF_EVENT_VISIBLE,h);
    g_input_caps=CICFW_HOST_CAP_KEY|CICFW_HOST_CAP_VISIBILITY|CICFW_HOST_CAP_HMI_PAGE;
}

/* addDataUpdateHandler is not in every profile: optional through dlsym. */
typedef void (*AddDataUpdateHandler)(bmw::PluginApp *, unsigned, const CicHandler &);
static const char kAddDataUpdate[] =
    "_ZN3bmw9PluginApp20addDataUpdateHandlerEjRKNS_8DelegateIbRKNS_6ParcelEvvvEE";

static void register_trampolines(Inst *in)
{
    CicHandler h;
    unsigned i;
    h.stub = &on_tramp;
    for (i = 0; i < CF_ACTION_COUNT; ++i) {
        in->tramps[i].kind = CICFW_EV_ACTION;
        in->tramps[i].id = CF_ACTION_FIRST + i;
        in->tramps[i].inst = in;
        h.object = &in->tramps[i];
        in->app->addHandler(CF_ACTION_FIRST + i, h);
    }
    void *self = dlopen(0, 2);
    void *sym = self ? dlsym(self, kAddDataUpdate) : 0;
    if (!sym)
        return;
    void *activate = dlsym(self, "_ZN3bmw9PluginApp18activateDataUpdateEjb");
    __builtin_memcpy(&activate_data, &activate, sizeof activate_data);
    AddDataUpdateHandler add;
    __builtin_memcpy(&add, &sym, sizeof add); /* gcc 3.3 forbids the direct cast */
    for (i = 0; i < CF_DATA_COUNT; ++i) {
        Tramp *t = &in->tramps[CF_ACTION_COUNT + i];
        t->kind = CICFW_EV_DATA_UPDATE;
        t->id = CF_DATA_FIRST + i;
        t->inst = in;
        h.object = t;
        add(in->app, CF_DATA_FIRST + i, h);
    }
}

#ifdef CF_ROUTES
/* Route target. CF_TARGET pins one (legacy CFW.so build). Otherwise the manifest name decides,
 * so one binary serves every entry: CF_SETTINGS_NAME is package management (@settings), any
 * other name is a slot that routes.ini on the HDD maps to a plugin ID. */
#ifndef CF_SETTINGS_NAME
#define CF_SETTINGS_NAME "CFW"
#endif
static void route_target(Inst *in, const char *name)
{
    static const char settings[] = "@settings";
    static const char own[] = CF_SETTINGS_NAME;
    unsigned i;
#ifdef CF_TARGET
    (void)name;
    for (i = 0; CF_TARGET[i] && i < sizeof in->slot - 1; ++i)
        in->slot[i] = CF_TARGET[i];
    in->slot[i] = 0;
    return;
#endif
    for (i = 0; own[i] && name[i] == own[i]; ++i) {}
    const char *src = (!own[i] && !name[i]) ? settings : name;
    for (i = 0; src[i] && i < sizeof in->slot - 1; ++i)
        in->slot[i] = src[i];
    in->slot[i] = 0;
}
#endif

extern "C" void *cf_create(bmw::IDispatcher &dispatcher, const char *name,
                           const bmw::Bundle &dependencies, const bmw::Bundle &parameters)
{
    unsigned i;
    if (!name || !*name)
        return 0;
    for (i = 0; i < CF_MAX_INST && g_insts[i]; ++i) {}
    if (i == CF_MAX_INST)
        return 0; /* entry table full: the manifest is ignored, HmiMain keeps running */
    Inst *in = static_cast<Inst *>(::operator new(sizeof(Inst)));
    if (!in)
        return 0;
    __builtin_memset(in, 0, sizeof *in);
    bmw::PluginApp *app = new bmw::PluginApp(dispatcher, bmw::BasicString<char>(name),
                                             dependencies, parameters);
    if (!app)
        return 0; /* in is leaked: allocation already failed, nothing else to undo */
    in->app = app;
    g_insts[i] = in;
#ifdef CF_ROUTES
    route_target(in, name);
    in->route.magic = CF_ROUTE_MAGIC;
    in->route.app = app;
    in->route.target = in->slot;
    cicfw_loader_init(&in->loader, &g_ops, &in->route, app, CICFW_CAP_NONE);
#else
    cicfw_loader_init(&in->loader, &g_ops, &in->loader, app, CICFW_CAP_NONE);
#endif
    CicHandler h;
    h.object = in;
    h.stub = &on_open;
    app->addHandler(CF_ACTION_OPEN, h);
    app->addHandler(CF_STATE_APPS, CF_EVENT_FOCUS, h);
    register_trampolines(in);
    register_input(in);
#ifdef CF_ROUTES
    if (in->slot[0] == '@')
#endif
    start_background(in);
    return app;
}

extern "C" void cf_destroy(void *app)
{
    unsigned i;
    if (!app)
        return;
    Inst *in = inst_of(app);
    if (in) {
        cicfw_loader_shutdown(&in->loader);
        for (i = 0; i < CF_MAX_INST; ++i)
            if (g_insts[i] == in)
                g_insts[i] = 0;
    }
    typedef void (*DeletingDestructor)(void *);
    DeletingDestructor *vt = *reinterpret_cast<DeletingDestructor **>(app);
    vt[1](app); /* native deleting destructor: framework allocator */
}

extern "C" {
CicPluginAppInfo pluginAppInfo = { { 0, 0, 0 }, &cf_create, &cf_destroy };
}
