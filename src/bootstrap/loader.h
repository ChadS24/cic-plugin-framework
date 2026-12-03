/*
 * Núcleo portable del bootstrap: carga diferida del runtime desde HDD.
 * Sin BMW ni dlfcn directos: las operaciones de carga se inyectan para poder
 * probar la máquina de estados en host. Nunca se descarga un ELF (no hay dlclose).
 */
#ifndef CICFW_BOOTSTRAP_LOADER_H
#define CICFW_BOOTSTRAP_LOADER_H

#include "cicfw/runtime.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct CicFwLoaderOps {
    /* dlopen: NULL si falta archivo o falla la carga (se admite reintento). */
    void *(*load)(void *user, const char *path);
    /* dlsym: NULL si no existe el símbolo. */
    void *(*sym)(void *user, void *lib, const char *name);
    void *user;
} CicFwLoaderOps;

typedef enum CicFwLoaderState {
    CICFW_LOADER_EMPTY = 0,   /* sin runtime; apertura reintenta la carga */
    CICFW_LOADER_REJECTED,    /* ELF cargado pero rechazado: requiere reinicio */
    CICFW_LOADER_ATTACHED,    /* attach comprometido; open delega en runtime */
    CICFW_LOADER_SHUTDOWN     /* shutdown ya ejecutado; nada más se invoca */
} CicFwLoaderState;

typedef struct CicFwLoader {
    CicFwLoaderState state;
    const CicFwLoaderOps *ops;
    void *lib;                     /* se conserva hasta fin de proceso */
    const CicFwRuntimeV1 *runtime; /* solo válido en ATTACHED */
    void *context;
    void *native_app;
    uint32_t host_caps;
    CicFwStatus last_error;
} CicFwLoader;

/* Validación sin invocar callbacks. */
CicFwStatus cicfw_validate_runtime(const CicFwRuntimeV1 *rt, uint32_t host_caps);

void cicfw_loader_init(CicFwLoader *l, const CicFwLoaderOps *ops,
                       void *context, void *native_app, uint32_t host_caps);

/* Carga en segundo plano (hilo HMI, sin open): carga/valida/attach si hace falta.
 * CICFW_OK si queda ATTACHED; CICFW_UNAVAILABLE si falta el archivo (reintentar). */
CicFwStatus cicfw_loader_attach(CicFwLoader *l, const char *path);

/* Handler de apertura (hilo HMI). Primera vez: carga/valida/attach y open. */
CicFwStatus cicfw_loader_open(CicFwLoader *l, const char *path);

/* Trampolines (hilo HMI): reenvía a runtime->dispatch solo en ATTACHED; si no, 0. */
int32_t cicfw_loader_dispatch(CicFwLoader *l, uint32_t kind, uint32_t id, const void *parcel);

/* Hilo HMI. Solo llama runtime->shutdown si hubo attach; idempotente. */
void cicfw_loader_shutdown(CicFwLoader *l);

#ifdef __cplusplus
}
#endif

#endif
