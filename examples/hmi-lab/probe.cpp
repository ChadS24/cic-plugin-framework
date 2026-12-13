/* Emulator only. Each factory call owns its handler state through the
 * PluginApp object passed back by BMW. No retained dispatcher or global app. */
#include "cic/cic_plugin_abi.h"

#define STRINGIFY_ID(x) #x
#define EXPAND_ID(x) STRINGIFY_ID(x)
#define PROBE_NAME EXPAND_ID(PROBE_ID)

static bool press(void *object, const bmw::Parcel &)
{
    bmw::PluginApp *app = static_cast<bmw::PluginApp *>(object);
    app->updateModel(102, PROBE_NAME " OK");
    return true;
}

static bool reset(void *object, const bmw::Parcel &)
{
    bmw::PluginApp *app = static_cast<bmw::PluginApp *>(object);
    app->updateModel(102, PROBE_NAME " RESET");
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
    CicHandler h;
    h.object = app;
    h.stub = press;
    app->addHandler(113, h);
    h.stub = reset;
    app->addHandler(114, h);
    return app;
}

extern "C" void cf_destroy(void *app)
{
    if (!app)
        return;
    typedef void (*DeletingDestructor)(void *);
    DeletingDestructor *vt = *reinterpret_cast<DeletingDestructor **>(app);
    vt[1](app);
}

extern "C" {
CicPluginAppInfo pluginAppInfo = { { 0, 0, 0 }, &cf_create, &cf_destroy };
}
