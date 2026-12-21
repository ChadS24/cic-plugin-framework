/* Núcleo portable del bootstrap. Ver loader.h y docs/develop/contracts.md. C89. */
#include <string.h>
#include "bootstrap/loader.h"

CicFwStatus cicfw_validate_runtime(const CicFwRuntimeV1 *rt, uint32_t host_caps)
{
    if (!rt)
        return CICFW_INVALID;
    /* abi_major y struct_size ocupan los primeros 8 bytes en toda versión. */
    if (rt->abi_major != CICFW_RUNTIME_ABI_MAJOR)
        return CICFW_INCOMPATIBLE;
    if (rt->struct_size < sizeof(CicFwRuntimeV1))
        return CICFW_INVALID;
    if (!rt->attach || !rt->open || !rt->shutdown || !rt->dispatch)
        return CICFW_INVALID;
    if (rt->capabilities & ~host_caps)
        return CICFW_INCOMPATIBLE;
    return CICFW_OK;
}

void cicfw_loader_init(CicFwLoader *l, const CicFwLoaderOps *ops,
                       void *context, void *native_app, uint32_t host_caps)
{
    memset(l, 0, sizeof *l);
    l->state = CICFW_LOADER_EMPTY;
    l->ops = ops;
    l->context = context;
    l->native_app = native_app;
    l->host_caps = host_caps;
}

static CicFwStatus reject(CicFwLoader *l, CicFwStatus why)
{
    /* El ELF queda cargado (sin dlclose); no se reintenta hasta reiniciar. */
    l->state = CICFW_LOADER_REJECTED;
    l->runtime = 0;
    l->last_error = why;
    return why;
}

static CicFwStatus load_and_attach(CicFwLoader *l, const char *path)
{
    void *sym;
    CicFwRuntimeQueryFn query;
    const CicFwRuntimeV1 *rt;
    CicFwStatus rc;

    l->lib = l->ops->load(l->ops->user, path);
    if (!l->lib) {
        l->last_error = CICFW_UNAVAILABLE;
        return CICFW_UNAVAILABLE; /* sigue EMPTY: HDD ausente o tardío */
    }

    sym = l->ops->sym(l->ops->user, l->lib, CICFW_RUNTIME_QUERY_SYMBOL);
    if (!sym)
        return reject(l, CICFW_INCOMPATIBLE);
    memcpy(&query, &sym, sizeof query);

    rt = query();
    rc = cicfw_validate_runtime(rt, l->host_caps);
    if (rc != CICFW_OK)
        return reject(l, rc);

    rc = rt->attach(l->context, l->native_app);
    if (rc != CICFW_OK)
        return reject(l, rc); /* fallo antes del compromiso: sin registros */

    l->runtime = rt;
    l->state = CICFW_LOADER_ATTACHED;
    return CICFW_OK;
}

CicFwStatus cicfw_loader_attach(CicFwLoader *l, const char *path)
{
    switch (l->state) {
    case CICFW_LOADER_EMPTY:
        return load_and_attach(l, path);
    case CICFW_LOADER_ATTACHED:
        return CICFW_OK;
    case CICFW_LOADER_REJECTED:
        return l->last_error;
    default:
        return CICFW_UNAVAILABLE;
    }
}

CicFwStatus cicfw_loader_open(CicFwLoader *l, const char *path)
{
    CicFwStatus rc;

    switch (l->state) {
    case CICFW_LOADER_EMPTY:
        rc = load_and_attach(l, path);
        if (rc != CICFW_OK)
            return rc;
        break;
    case CICFW_LOADER_ATTACHED:
        break;
    case CICFW_LOADER_REJECTED:
        return l->last_error;
    default:
        return CICFW_UNAVAILABLE;
    }
    return l->runtime->open(l->context);
}

int32_t cicfw_loader_dispatch(CicFwLoader *l, uint32_t kind, uint32_t id, const void *parcel)
{
    if (l->state != CICFW_LOADER_ATTACHED)
        return 0;
    return l->runtime->dispatch(l->context, kind, id, parcel);
}

void cicfw_loader_shutdown(CicFwLoader *l)
{
    if (l->state == CICFW_LOADER_ATTACHED)
        l->runtime->shutdown(l->context);
    l->state = CICFW_LOADER_SHUTDOWN;
    l->runtime = 0;
}
