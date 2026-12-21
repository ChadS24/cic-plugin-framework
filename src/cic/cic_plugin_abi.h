/*
 * Declaraciones mínimas privadas del framework de plugins CIC (SH4 LE, 32 bits).
 * Fuente: ../cic-aa-plugin src/plugin/AAPlugin.cpp (ver docs/research/cic-sh4-abi.md).
 * Solo bootstrap y adaptador runtime incluyen este archivo; nunca el SDK público.
 */
#ifndef CICFW_CIC_PLUGIN_ABI_H
#define CICFW_CIC_PLUGIN_ABI_H

namespace bmw {
class IDispatcher;
class Bundle;
class Parcel;
class Image;

template <class T> class BasicString {
public:
    explicit BasicString(const T *);
    BasicString(const BasicString &);
    ~BasicString();
private:
    T *data;
};

/* Layout verificado en coche: operator() == stub(object, parcel). */
template <class R, class A1, class A2, class A3, class A4> class Delegate {
public:
    void *object;
    R (*stub)(void *, A1);
};

class PluginApp {
public:
    PluginApp(IDispatcher &, BasicString<char>, const Bundle &dependencies,
              const Bundle &parameters);
    void addHandler(unsigned, const Delegate<bool, const Parcel &, void, void, void> &);
    /* (componente/hmiState, tipo de evento): tipo 1 = foco del estado (ref. NBT). */
    void addHandler(unsigned, unsigned, const Delegate<bool, const Parcel &, void, void, void> &);
    void updateModel(unsigned, const char *);
    void updateModel(unsigned, int);
    void updateModel(unsigned, const Image &);
private:
    /* Sobredimensionado a propósito: NO es el tamaño real de la clase nativa. */
    unsigned int reserved[128];
};
}

typedef bmw::Delegate<bool, const bmw::Parcel &, void, void, void> CicHandler;

extern "C" {
struct CicPluginAppInfo {
    unsigned int opaque[3]; /* conservar ceros */
    void *(*create)(bmw::IDispatcher &, const char *, const bmw::Bundle &, const bmw::Bundle &);
    void (*destroy)(void *);
};
}

typedef char cicabi_ptr32[sizeof(void *) == 4 ? 1 : -1];
typedef char cicabi_delegate8[sizeof(CicHandler) == 8 ? 1 : -1];
typedef char cicabi_info20[sizeof(CicPluginAppInfo) == 20 ? 1 : -1];

#endif
