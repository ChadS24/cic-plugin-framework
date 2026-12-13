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

#ifdef CF_ROUTE_LAB
#include "bootstrap/route_lab.h"
static CfRoute route = {0, CF_TARGET, 0};
#define CF_RUNTIME_PATH "/mnt/hbdebug/cicfw/routes.so"
#else
#define CF_RUNTIME_PATH "/mnt/hbdebug/cicfw/runtime.so"
#endif

static void *op_load(void *, const char *path) { return dlopen(path, 2 /* RTLD_NOW */); }
static void *op_sym(void *, void *lib, const char *name) { return dlsym(lib, name); }

static const CicFwLoaderOps g_ops = { &op_load, &op_sym, 0 };
static CicFwLoader g_loader;

/* Objeto del Delegate de cada trampolín: no nulo (Delegate::empty) y sin estado. */
struct Tramp {
    uint32_t kind;
    uint32_t id;
};
static Tramp g_tramps[CF_ACTION_COUNT + CF_DATA_COUNT];
static uint32_t g_input_caps;
static void input_capabilities(void)
{
    cicfw_loader_dispatch(&g_loader,CICFW_EV_CAPABILITIES,g_input_caps,0);
}

static const char *fallback_text(CicFwStatus rc)
{
    switch (rc) {
    case CICFW_UNAVAILABLE:  return "Runtime no disponible en HDD";
    case CICFW_INCOMPATIBLE: return "Runtime incompatible: reiniciar tras actualizar";
    case CICFW_INVALID:      return "Runtime inválido: reiniciar tras actualizar";
    default:                 return "Error al iniciar runtime";
    }
}

static bool on_open(void *obj, const bmw::Parcel &)
{
    bmw::PluginApp *app = static_cast<bmw::PluginApp *>(obj);
    CicFwStatus rc = cicfw_loader_open(&g_loader, CF_RUNTIME_PATH);
    if (rc == CICFW_OK) input_capabilities();
#ifdef CF_ROUTE_LAB
    if (rc != CICFW_OK)
        app->updateModel(CF_MODEL_STATUS, fallback_text(rc));
#else
    if (rc == CICFW_OK)
        app->updateModel(CF_MODEL_STATUS, "Runtime cargado");
    else if (g_loader.state != CICFW_LOADER_ATTACHED)
        app->updateModel(CF_MODEL_STATUS, fallback_text(rc));
#endif
    return true;
}

/* ---- Carga en segundo plano ---- */
#define CF_BG_FIRST_MS 10000u
#define CF_BG_RETRY_MS  5000u
#define CF_BG_TRIES       36u /* 10 s + 36 x 5 s = 3 min como máximo */

typedef void (*PostFn)(bmw::PluginApp *, void *runnable, unsigned ms);
static const char kPost[] = "_ZN3bmw9PluginApp4postEPNS_8RunnableEj";
static PostFn g_post;
static bmw::PluginApp *g_app;
static unsigned g_bg_tries;

/* bmw::Runnable falso (igual que runtime/cic_hmi.c): {vptr}; vtable {0, 0, D1, D0, run},
 * destructores vacíos; se rellena en tiempo de ejecución (sin constructores estáticos). */
static void *g_rn_vtable[5];
static void *g_rn_object[1];

static void bg_dtor(void *) {}
static void bg_run(void *)
{
    CicFwStatus rc = cicfw_loader_attach(&g_loader, CF_RUNTIME_PATH);
    if (rc == CICFW_OK) input_capabilities();
    if (rc == CICFW_UNAVAILABLE && g_loader.state == CICFW_LOADER_EMPTY &&
        g_bg_tries < CF_BG_TRIES) {
        ++g_bg_tries;
        g_post(g_app, g_rn_object, CF_BG_RETRY_MS); /* ya en el hilo HMI */
    }
}

static void *bg_thread(void *)
{
    struct timespec t;
    t.tv_sec = CF_BG_FIRST_MS / 1000u;
    t.tv_nsec = 0;
    nanosleep(&t, 0); /* el adaptador HMI ya está iniciado */
    if (g_loader.state == CICFW_LOADER_EMPTY)
        g_post(g_app, g_rn_object, 0);
    return 0;
}

static void start_background(bmw::PluginApp *app)
{
    void *self = dlopen(0, 2);
    void *sym = self ? dlsym(self, kPost) : 0;
    pthread_t tid;
    if (!sym)
        return; /* sin post: solo carga al entrar en Apps */
    __builtin_memcpy(&g_post, &sym, sizeof g_post);
    g_app = app;
    g_rn_vtable[2] = (void *)&bg_dtor;
    g_rn_vtable[3] = (void *)&bg_dtor;
    g_rn_vtable[4] = (void *)&bg_run;
    g_rn_object[0] = &g_rn_vtable[2];
    if (pthread_create(&tid, 0, &bg_thread, 0) == 0)
        pthread_detach(tid);
}

static bool on_tramp(void *obj, const bmw::Parcel &p)
{
    const Tramp *t = static_cast<const Tramp *>(obj);
    return cicfw_loader_dispatch(&g_loader, t->kind, t->id, &p) != 0;
}

/* Private native Map ABI: non-mutating lookup, node+12 holds Variant pointer.
 * Types 16/19 and data+4 are verified in the CIC factory TerminalUI consumer.
 * Resolve optionally: older C13 libraries do not export addHandlerWithMap. */
typedef bool (*MapStub)(void *,const void *);
struct MapHandler { void *object; MapStub stub; };
typedef void (*AddMap)(void *,unsigned,const MapHandler &);
typedef void (*AddMapEvent)(void *,unsigned,unsigned,const MapHandler &);
static CfInputMapOps g_input_ops;
static bool on_key_map(void *,const void *map)
{
    CicFwKeyEventV1 event;
    if (!cf_input_map_key(&g_input_ops,map,&event)) return false;
    return cicfw_loader_dispatch(&g_loader,CICFW_EV_KEY,event.key,&event)!=0;
}
static bool on_focus_map(void *,const void *map)
{
    unsigned visible;
    if (!cf_input_map_focus(&g_input_ops,map,&visible)) return false;
    return cicfw_loader_dispatch(&g_loader,CICFW_EV_VISIBILITY,visible,0)!=0;
}
static void register_input(bmw::PluginApp *app)
{
    void *self=dlopen(0,2),*a,*b,*l,*t;
    AddMap add;
    AddMapEvent focus;
    MapHandler h;
    g_input_caps=0;
    if (!self) return;
    a=dlsym(self,"_ZN3bmw9PluginApp17addHandlerWithMapEjRKNS_8DelegateIbRKNS_3MapIjNS_7VariantEEEvvvEE");
    b=dlsym(self,"_ZN3bmw9PluginApp17addHandlerWithMapEjjRKNS_8DelegateIbRKNS_3MapIjNS_7VariantEEEvvvEE");
    l=dlsym(self,"_ZNK3bmw3MapIjNS_7VariantEE10getAssocAtERKjRj");
    t=dlsym(self,"_ZNK3bmw7Variant4typeEv");
    if (!a || !b || !l || !t) return;
    __builtin_memcpy(&add,&a,sizeof add); __builtin_memcpy(&focus,&b,sizeof focus);
    __builtin_memcpy(&g_input_ops.lookup,&l,sizeof g_input_ops.lookup);
    __builtin_memcpy(&g_input_ops.type,&t,sizeof g_input_ops.type);
    h.object=app; h.stub=on_key_map; add(app,CF_ACTION_TERMINAL,h);
    h.stub=on_focus_map; focus(app,CF_STATE_TERMINAL,CF_EVENT_FOCUS,h);
    focus(app,CF_STATE_NATIVE,CF_EVENT_FOCUS,h);
    g_input_caps=CICFW_HOST_CAP_KEY|CICFW_HOST_CAP_VISIBILITY|CICFW_HOST_CAP_HMI_PAGE;
}

/* addDataUpdateHandler no existe en todos los perfiles: opcional vía dlsym. */
typedef void (*AddDataUpdateHandler)(bmw::PluginApp *, unsigned, const CicHandler &);
static const char kAddDataUpdate[] =
    "_ZN3bmw9PluginApp20addDataUpdateHandlerEjRKNS_8DelegateIbRKNS_6ParcelEvvvEE";

static void register_trampolines(bmw::PluginApp *app)
{
    CicHandler h;
    unsigned i;
    h.stub = &on_tramp;
    for (i = 0; i < CF_ACTION_COUNT; ++i) {
        g_tramps[i].kind = CICFW_EV_ACTION;
        g_tramps[i].id = CF_ACTION_FIRST + i;
        h.object = &g_tramps[i];
        app->addHandler(CF_ACTION_FIRST + i, h);
    }
    void *self = dlopen(0, 2);
    void *sym = self ? dlsym(self, kAddDataUpdate) : 0;
    if (!sym)
        return;
    AddDataUpdateHandler add;
    __builtin_memcpy(&add, &sym, sizeof add); /* gcc 3.3 prohíbe el cast directo */
    for (i = 0; i < CF_DATA_COUNT; ++i) {
        Tramp *t = &g_tramps[CF_ACTION_COUNT + i];
        t->kind = CICFW_EV_DATA_UPDATE;
        t->id = CF_DATA_FIRST + i;
        h.object = t;
        add(app, CF_DATA_FIRST + i, h);
    }
}

extern "C" void *cf_create(bmw::IDispatcher &dispatcher, const char *name,
                           const bmw::Bundle &dependencies, const bmw::Bundle &parameters)
{
    if (!name || !*name)
        return 0;
    bmw::PluginApp *app = new bmw::PluginApp(dispatcher, bmw::BasicString<char>(name),
                                             dependencies, parameters);
    if (!app)
        return 0;
#ifdef CF_ROUTE_LAB
    route.app = app;
    cicfw_loader_init(&g_loader, &g_ops, &route, app, CICFW_CAP_NONE);
#else
    cicfw_loader_init(&g_loader, &g_ops, &g_loader, app, CICFW_CAP_NONE);
#endif
    CicHandler h;
    h.object = app;
    h.stub = &on_open;
    app->addHandler(CF_ACTION_OPEN, h);
    app->addHandler(CF_STATE_APPS, CF_EVENT_FOCUS, h);
    register_trampolines(app);
    register_input(app);
#ifdef CF_ROUTE_LAB
    if (route.target[0] == '@')
#endif
    start_background(app);
    return app;
}

extern "C" void cf_destroy(void *app)
{
    if (!app)
        return;
    cicfw_loader_shutdown(&g_loader);
    typedef void (*DeletingDestructor)(void *);
    DeletingDestructor *vt = *reinterpret_cast<DeletingDestructor **>(app);
    vt[1](app); /* deleting destructor nativo: allocator del framework */
}

extern "C" {
CicPluginAppInfo pluginAppInfo = { { 0, 0, 0 }, &cf_create, &cf_destroy };
}
