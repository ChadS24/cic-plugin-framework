/* Tests de host de modules.c con el módulo de ejemplo enlazado estáticamente. */
#include "runtime/modules.h"

#include <stdio.h>
#include <string.h>

const CicFwModuleV1 *cicfw_module_query(void);

static int fails;
#define CHECK(c) do { if (!(c)) { printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #c); ++fails; } } while (0)

static char g_loaded[256];
static int g_loads, g_enter, g_leave, g_refresh;
static int g_bad_abi;

static CicFwModuleV1 g_bad;

static const CicFwModuleV1 *fake_load(const char *path)
{
    strcpy(g_loaded, path);
    ++g_loads;
    if (g_bad_abi) {
        g_bad = *cicfw_module_query();
        g_bad.abi_major = 99;
        return &g_bad;
    }
    return strstr(path, "missing") ? 0 : cicfw_module_query();
}

static void f_enter(int s) { (void)s; ++g_enter; }
static void f_leave(int s) { (void)s; ++g_leave; }
static void f_refresh(int s) { (void)s; ++g_refresh; }
static void f_log(const char *a, const char *b) { (void)a; (void)b; }
static int f_parcel(const void *p, unsigned char *b, unsigned cap)
{
    (void)p;
    if (cap)
        b[0] = 0;
    return 6;
}

int main(void)
{
    char rows[CF_ROWS_MAX][CF_ROW_MAX];
    CfModEnv env;
    int s, n;

    memset(&env, 0, sizeof env);
    env.load = fake_load;
    env.enter_fullscreen = f_enter;
    env.leave_fullscreen = f_leave;
    env.refresh = f_refresh;
    env.log = f_log;
    env.parcel_bytes = f_parcel;
    cf_mod_set_env(&env);

    /* Carga fallida: no ocupa nada útil. */
    CHECK(cf_mod_open("x", "/apps/x/missing", "a.so") == CF_MOD_ERR_LOAD);

    s = cf_mod_open("native-demo", "/apps/native-demo/1.0.0", "native_demo.so");
    CHECK(s >= 0);
    CHECK(strcmp(g_loaded, "/apps/native-demo/1.0.0/native_demo.so") == 0);
    CHECK(cf_mod_find("native-demo") == s);

    n = cf_mod_rows(s, rows, CF_ROWS_MAX);
    CHECK(n == 5);
    CHECK(strcmp(rows[0], "Contador: 0") == 0);
    CHECK(strcmp(rows[4], CF_BACK_TEXT) == 0);

    CHECK(cf_mod_select(s, 1) == CICFW_SEL_STAY);
    cf_mod_rows(s, rows, CF_ROWS_MAX);
    CHECK(strcmp(rows[0], "Contador: 1") == 0);

    /* Pantalla completa y tecla del terminalUI. */
    CHECK(cf_mod_select(s, 2) == CICFW_SEL_STAY);
    CHECK(g_enter == 1);
    CHECK(cf_mod_event(s, CICFW_MOD_EV_ACTION, 112, "p") == 1);
    CHECK(g_leave == 1);
    CHECK(cf_mod_event(s, CICFW_MOD_EV_ACTION, 113, "p") == 0);
    cf_mod_rows(s, rows, CF_ROWS_MAX);
    CHECK(strcmp(rows[3], "Teclas recibidas: 1") == 0);

    /* "« Volver" y filas fuera de rango vuelven a Apps. */
    CHECK(cf_mod_select(s, 4) == CICFW_SEL_BACK);
    CHECK(cf_mod_select(s, -1) == CICFW_SEL_BACK);

    /* Reabrir no recarga ni reinicia el estado. */
    CHECK(cf_mod_open("native-demo", "/apps/native-demo/1.0.0", "native_demo.so") == s);
    CHECK(g_loads == 2);

    /* Borrado: sin llamadas; misma versión se reinicia sin recargar. */
    cf_mod_shutdown("native-demo");
    CHECK(cf_mod_event(s, CICFW_MOD_EV_ACTION, 112, "p") == 0);
    n = cf_mod_rows(s, rows, CF_ROWS_MAX);
    CHECK(n == 1 && strcmp(rows[0], CF_BACK_TEXT) == 0);
    CHECK(cf_mod_open("native-demo", "/apps/native-demo/1.0.0", "native_demo.so") == s);
    CHECK(g_loads == 2);
    cf_mod_rows(s, rows, CF_ROWS_MAX);
    CHECK(strcmp(rows[0], "Contador: 0") == 0);

    /* Otra versión con la vieja mapeada: reinicio pendiente. */
    cf_mod_shutdown("native-demo");
    CHECK(cf_mod_open("native-demo", "/apps/native-demo/2.0.0", "native_demo.so") == CF_MOD_ERR_RESTART);

    /* ABI incompatible. */
    g_bad_abi = 1;
    CHECK(cf_mod_open("bad", "/apps/bad/1", "b.so") == CF_MOD_ERR_ABI);
    CHECK(cf_mod_event(cf_mod_find("bad"), CICFW_MOD_EV_ACTION, 112, "p") == 0);

    cf_mod_shutdown_all();
    if (fails)
        return 1;
    printf("test_modules OK\n");
    return 0;
}
