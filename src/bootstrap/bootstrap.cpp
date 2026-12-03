/*
 * Bootstrap CIC en flash (Tarea 1).
 *
 * factory: construye la app nativa y registra handlers para TODOS los IDs reservados
 *   (Abrir + trampolines). El runtime nunca llama a addHandler. Sin HDD ni
 *   updateModel (el adaptador aún no está iniciado).
 * foco:    entrar en el hmiState Apps (evento de foco) hace lo mismo que Abrir.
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

extern "C" {
void *dlopen(const char *, int);
void *dlsym(void *, const char *);
}

#define CF_RUNTIME_PATH "/mnt/hbdebug/cicfw/runtime.so"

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
    if (rc == CICFW_OK)
        app->updateModel(CF_MODEL_STATUS, "Runtime cargado");
    else if (g_loader.state != CICFW_LOADER_ATTACHED)
        app->updateModel(CF_MODEL_STATUS, fallback_text(rc));
    return true;
}

static bool on_tramp(void *obj, const bmw::Parcel &p)
{
    const Tramp *t = static_cast<const Tramp *>(obj);
    return cicfw_loader_dispatch(&g_loader, t->kind, t->id, &p) != 0;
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
    cicfw_loader_init(&g_loader, &g_ops, &g_loader, app, CICFW_CAP_NONE);
    CicHandler h;
    h.object = app;
    h.stub = &on_open;
    app->addHandler(CF_ACTION_OPEN, h);
    app->addHandler(CF_STATE_APPS, CF_EVENT_FOCUS, h);
    register_trampolines(app);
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
