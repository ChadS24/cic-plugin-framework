/*
 * Bootstrap CIC en flash (Tarea 1).
 *
 * factory: construye la app nativa y registra solo el handler "Abrir". Sin HDD,
 *   sin updateModel (el adaptador aún no está iniciado).
 * Abrir:   loader carga/valida/attach el runtime de HDD y llama open explícito.
 *   Si falla, muestra un texto fijo de fallback en la propia pantalla.
 * destroy: shutdown del runtime (si hubo attach) y destructor nativo.
 *
 * Sin constructores estáticos: el cargador de HmiMain no los ejecuta
 * (todo global aquí es POD inicializado a cero o constante).
 */
#include "cic/cic_plugin_abi.h"
#include "bootstrap/loader.h"

extern "C" {
void *dlopen(const char *, int);
void *dlsym(void *, const char *);
}

#define CF_RUNTIME_PATH "/mnt/hbdebug/cicfw/runtime.so"

/* IDs reservados de packaging/flash/CFW.xml */
enum { CF_ACTION_OPEN = 101, CF_MODEL_STATUS = 102 };

static void *op_load(void *, const char *path) { return dlopen(path, 2 /* RTLD_NOW */); }
static void *op_sym(void *, void *lib, const char *name) { return dlsym(lib, name); }

static const CicFwLoaderOps g_ops = { &op_load, &op_sym, 0 };
static CicFwLoader g_loader;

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
    if (rc != CICFW_OK && g_loader.state != CICFW_LOADER_ATTACHED)
        app->updateModel(CF_MODEL_STATUS, fallback_text(rc));
    return true;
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
