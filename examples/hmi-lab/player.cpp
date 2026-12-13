/* Lab only. The image stays alive for the lifetime of the loaded library. */
#include "cic/cic_plugin_abi.h"
#include "cover.h"
namespace bmw {
class Image {
public:
    Image(const unsigned char *, unsigned);
private:
    unsigned storage[32];
};
}
static bmw::Image *cover;
#ifdef ART_KEYS
static bmw::Image *icons[4];
static void setIcon(bmw::PluginApp *app, unsigned id, unsigned index,
                    const unsigned char *data, unsigned length)
{
    if (!icons[index])
        icons[index] = new bmw::Image(data, length);
    if (icons[index])
        app->updateModel(id, *icons[index]);
}
#endif
static unsigned track, playing, position = 32;
static const char *titles[] = {"Horizonte", "Kilometro cero", "Luz de invierno"};
static const char *artists[] = {"Vega Norte", "Nadia Sol", "Atlas"};
static const char *albums[] = {"Costa azul", "Asfalto", "Orbita"};

static bool draw(void *o)
{
    bmw::PluginApp *app = static_cast<bmw::PluginApp *>(o);
#ifdef ART_KEYS
    setIcon(app, 120, 0, backIcon, sizeof backIcon);
    if (playing)
        setIcon(app, 121, 1, pauseIcon, sizeof pauseIcon);
    else
        setIcon(app, 121, 2, playIcon, sizeof playIcon);
    setIcon(app, 122, 3, nextIcon, sizeof nextIcon);
#endif
    app->updateModel(101, titles[track]);
    app->updateModel(102, artists[track]);
    app->updateModel(103, albums[track]);
    app->updateModel(104, playing ? "Pausa" : "Reproducir");
    app->updateModel(105, (int)position);
    if (!cover)
        cover = new bmw::Image(art, sizeof art);
    if (cover)
        app->updateModel(106, *cover);
    return true;
}
static bool focus(void *o, const bmw::Parcel &) { return draw(o); }
static bool play(void *o, const bmw::Parcel &)
{
    playing ^= 1;
    return draw(o);
}
static bool prev(void *o, const bmw::Parcel &)
{
    track = (track+2)%3;
    position = 0;
    return draw(o);
}
static bool next(void *o, const bmw::Parcel &)
{
    track = (track+1)%3;
    position = 0;
    return draw(o);
}
static bool seek(void *o, const bmw::Parcel &)
{
    position = (position+15)%101;
    return draw(o);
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
    h.stub = focus;
    app->addHandler(10, 1, h);
    h.stub = prev;
    app->addHandler(113, h);
    h.stub = play;
    app->addHandler(114, h);
    h.stub = next;
    app->addHandler(115, h);
    h.stub = play;
    app->addHandler(117, h);
    h.stub = seek;
    app->addHandler(116, h);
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
