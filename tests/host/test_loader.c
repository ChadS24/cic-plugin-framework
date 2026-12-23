/* Tests host del validador y la máquina de estados del loader. C89. */
#include <stdio.h>
#include <string.h>
#include "../../src/bootstrap/loader.h"

static int g_fail = 0;
#define CHECK(c) do { if (!(c)) { printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #c); g_fail++; } } while (0)

/* ---- runtime simulado ---- */
static int n_attach, n_open, n_shutdown;
static CicFwStatus attach_rc;
static void *seen_ctx, *seen_app;

static CicFwStatus rt_attach(void *c, void *a) { n_attach++; seen_ctx = c; seen_app = a; return attach_rc; }
static CicFwStatus rt_open(void *c) { (void)c; n_open++; return CICFW_OK; }
static void rt_shutdown(void *c) { (void)c; n_shutdown++; }
static int n_dispatch;
static uint32_t seen_kind, seen_id;
static const void *seen_parcel;
static int32_t rt_dispatch(void *c, uint32_t k, uint32_t id, const void *p)
{ (void)c; n_dispatch++; seen_kind = k; seen_id = id; seen_parcel = p; return 1; }

static CicFwRuntimeV1 g_rt;
static const CicFwRuntimeV1 *query_ok(void) { return &g_rt; }
static const CicFwRuntimeV1 *query_null(void) { return 0; }

/* ---- operaciones de carga simuladas ---- */
static int n_load;
static int lib_present;
static CicFwRuntimeQueryFn query_fn;
static int lib_token;

static void *op_load(void *u, const char *p) { (void)u; (void)p; n_load++; return lib_present ? &lib_token : 0; }
static void *op_sym(void *u, void *lib, const char *name)
{
    (void)u;
    if (lib != &lib_token || strcmp(name, CICFW_RUNTIME_QUERY_SYMBOL) != 0) return 0;
    {
        void *p = 0; /* dlsym devuelve void*: conversion via memcpy, como en SH4 */
        if (query_fn) memcpy(&p, &query_fn, sizeof p);
        return p;
    }
}
static const CicFwLoaderOps g_ops = { op_load, op_sym, 0 };

static int ctx_token, app_token;

static void reset(void)
{
    n_attach = n_open = n_shutdown = n_load = n_dispatch = 0;
    attach_rc = CICFW_OK;
    seen_ctx = seen_app = 0;
    lib_present = 1;
    query_fn = query_ok;
    g_rt.abi_major = CICFW_RUNTIME_ABI_MAJOR;
    g_rt.struct_size = sizeof(CicFwRuntimeV1);
    g_rt.capabilities = CICFW_CAP_NONE;
    g_rt.attach = rt_attach;
    g_rt.open = rt_open;
    g_rt.shutdown = rt_shutdown;
    g_rt.dispatch = rt_dispatch;
}

static void fresh(CicFwLoader *l) { cicfw_loader_init(l, &g_ops, &ctx_token, &app_token, CICFW_CAP_NONE); }

/* ---- validador ---- */
static void test_validate(void)
{
    reset();
    CHECK(cicfw_validate_runtime(&g_rt, 0) == CICFW_OK);
    CHECK(cicfw_validate_runtime(0, 0) == CICFW_INVALID);

    reset(); g_rt.abi_major = 2;
    CHECK(cicfw_validate_runtime(&g_rt, 0) == CICFW_INCOMPATIBLE);
    reset(); g_rt.abi_major = 0;
    CHECK(cicfw_validate_runtime(&g_rt, 0) == CICFW_INCOMPATIBLE);

    reset(); g_rt.struct_size = sizeof(CicFwRuntimeV1) - 4; /* truncado */
    CHECK(cicfw_validate_runtime(&g_rt, 0) == CICFW_INVALID);
    reset(); g_rt.struct_size = sizeof(CicFwRuntimeV1) + 16; /* ampliación menor: aceptada */
    CHECK(cicfw_validate_runtime(&g_rt, 0) == CICFW_OK);

    reset(); g_rt.attach = 0;   CHECK(cicfw_validate_runtime(&g_rt, 0) == CICFW_INVALID);
    reset(); g_rt.open = 0;     CHECK(cicfw_validate_runtime(&g_rt, 0) == CICFW_INVALID);
    reset(); g_rt.shutdown = 0; CHECK(cicfw_validate_runtime(&g_rt, 0) == CICFW_INVALID);
    reset(); g_rt.dispatch = 0; CHECK(cicfw_validate_runtime(&g_rt, 0) == CICFW_INVALID);

    reset(); g_rt.capabilities = 0x4;
    CHECK(cicfw_validate_runtime(&g_rt, 0) == CICFW_INCOMPATIBLE);
    CHECK(cicfw_validate_runtime(&g_rt, 0x4 | 0x1) == CICFW_OK);
    CHECK(n_attach == 0 && n_open == 0 && n_shutdown == 0);
}

/* ---- loader ---- */
static void test_happy_path(void)
{
    CicFwLoader l;
    reset(); fresh(&l);
    CHECK(l.state == CICFW_LOADER_EMPTY && n_load == 0); /* init no toca HDD */
    CHECK(cicfw_loader_open(&l, "/hdd/x.so") == CICFW_OK);
    CHECK(l.state == CICFW_LOADER_ATTACHED);
    CHECK(n_attach == 1 && n_open == 1);
    CHECK(seen_ctx == &ctx_token && seen_app == &app_token);
    /* segunda apertura: open sin repetir attach ni carga */
    CHECK(cicfw_loader_open(&l, "/hdd/x.so") == CICFW_OK);
    CHECK(n_attach == 1 && n_open == 2 && n_load == 1);
    cicfw_loader_shutdown(&l);
    cicfw_loader_shutdown(&l);
    CHECK(n_shutdown == 1 && l.state == CICFW_LOADER_SHUTDOWN);
    CHECK(cicfw_loader_open(&l, "/hdd/x.so") != CICFW_OK && n_open == 2);
}

static void test_background_attach(void)
{
    CicFwLoader l;
    reset();
    fresh(&l);
    lib_present = 0;
    CHECK(cicfw_loader_attach(&l, "/hdd/x.so") == CICFW_UNAVAILABLE);
    CHECK(l.state == CICFW_LOADER_EMPTY && n_attach == 0);
    lib_present = 1;
    CHECK(cicfw_loader_attach(&l, "/hdd/x.so") == CICFW_OK);
    CHECK(n_attach == 1 && n_open == 0);
    CHECK(cicfw_loader_attach(&l, "/hdd/x.so") == CICFW_OK && n_attach == 1);
    CHECK(cicfw_loader_open(&l, "/hdd/x.so") == CICFW_OK && n_attach == 1 && n_open == 1);
}

static void test_missing_file_retries(void)
{
    CicFwLoader l;
    reset(); lib_present = 0; fresh(&l);
    CHECK(cicfw_loader_open(&l, "/hdd/x.so") == CICFW_UNAVAILABLE);
    CHECK(l.state == CICFW_LOADER_EMPTY && n_attach == 0);
    lib_present = 1; /* HDD tardío */
    CHECK(cicfw_loader_open(&l, "/hdd/x.so") == CICFW_OK);
    CHECK(n_load == 2 && n_attach == 1 && n_open == 1);
}

static void expect_rejected(CicFwLoader *l, CicFwStatus want)
{
    CHECK(cicfw_loader_open(l, "/hdd/x.so") == want);
    CHECK(l->state == CICFW_LOADER_REJECTED);
    CHECK(l->lib == &lib_token); /* ELF conservado, nunca descargado */
    /* sin reintento: no recarga ni invoca callbacks */
    CHECK(cicfw_loader_open(l, "/hdd/x.so") == want);
    CHECK(n_load == 1 && n_open == 0);
    cicfw_loader_shutdown(l);
    CHECK(n_shutdown == 0);
}

static void test_rejections(void)
{
    CicFwLoader l;
    reset(); query_fn = 0; fresh(&l);
    expect_rejected(&l, CICFW_INCOMPATIBLE);
    CHECK(n_attach == 0);

    reset(); query_fn = query_null; fresh(&l);
    expect_rejected(&l, CICFW_INVALID);
    CHECK(n_attach == 0);

    reset(); g_rt.abi_major = 9; fresh(&l);
    expect_rejected(&l, CICFW_INCOMPATIBLE);
    CHECK(n_attach == 0);

    reset(); g_rt.struct_size = 8; fresh(&l);
    expect_rejected(&l, CICFW_INVALID);
    CHECK(n_attach == 0);

    reset(); g_rt.open = 0; fresh(&l);
    expect_rejected(&l, CICFW_INVALID);
    CHECK(n_attach == 0);
}

static void test_attach_failure(void)
{
    CicFwLoader l;
    reset(); attach_rc = CICFW_INTERNAL; fresh(&l);
    expect_rejected(&l, CICFW_INTERNAL);
    CHECK(n_attach == 1); /* attach fallido: ni open ni shutdown */
}

static void test_dispatch(void)
{
    CicFwLoader l;
    int parcel = 0;
    reset(); fresh(&l);
    /* antes de cargar: ignorado, sin tocar HDD */
    CHECK(cicfw_loader_dispatch(&l, CICFW_EV_ACTION, 110, &parcel) == 0);
    CHECK(n_dispatch == 0 && n_load == 0);
    CHECK(cicfw_loader_open(&l, "/hdd/x.so") == CICFW_OK);
    CHECK(cicfw_loader_dispatch(&l, CICFW_EV_DATA_UPDATE, 230, &parcel) == 1);
    CHECK(n_dispatch == 1 && seen_kind == CICFW_EV_DATA_UPDATE && seen_id == 230 && seen_parcel == &parcel);
    cicfw_loader_shutdown(&l);
    CHECK(cicfw_loader_dispatch(&l, CICFW_EV_ACTION, 110, &parcel) == 0 && n_dispatch == 1);

    /* rechazado: nunca reenvía */
    reset(); attach_rc = CICFW_INTERNAL; fresh(&l);
    cicfw_loader_open(&l, "/hdd/x.so");
    CHECK(cicfw_loader_dispatch(&l, CICFW_EV_ACTION, 110, &parcel) == 0 && n_dispatch == 0);
}

int main(void)
{
    test_dispatch();
    test_validate();
    test_happy_path();
    test_background_attach();
    test_missing_file_retries();
    test_rejections();
    test_attach_failure();
    if (g_fail) { printf("%d check(s) failed\n", g_fail); return 1; }
    printf("all host tests passed\n");
    return 0;
}
