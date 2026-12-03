/*
 * Módulo native de ejemplo (include/cicfw/module.h): contador en la lista Apps y
 * prueba de pantalla completa. Cualquier tecla del terminalUI vuelve a la lista.
 * Sirve de plantilla para migrar AA.
 */
#include "cicfw/module.h"

#include <string.h>

typedef struct Demo {
    const CicFwHostV1 *host;
    unsigned count;
    unsigned keys;               /* teclas recibidas en pantalla completa */
} Demo;

static Demo g_demo;

static void put_num(char *dst, const char *text, unsigned v)
{
    char d[11];
    int n = 0;
    strcpy(dst, text);
    do {
        d[n++] = (char)('0' + v % 10);
        v /= 10;
    } while (v);
    dst += strlen(dst);
    while (n)
        *dst++ = d[--n];
    *dst = 0;
}

static int demo_init(const CicFwHostV1 *host, void **self)
{
    if (host->abi_major != CICFW_MODULE_ABI_MAJOR)
        return -1;
    memset(&g_demo, 0, sizeof g_demo);
    g_demo.host = host;
    host->log(host->ctx, "init");
    *self = &g_demo;
    return 0;
}

static void demo_shutdown(void *self)
{
    Demo *d = (Demo *)self;
    d->host->log(d->host->ctx, "shutdown");
}

static int demo_rows(void *self, char rows[][CICFW_ROW_MAX], int max)
{
    Demo *d = (Demo *)self;
    if (max < 4)
        return 0;
    put_num(rows[0], "Contador: ", d->count);
    strcpy(rows[1], "Sumar 1");
    strcpy(rows[2], "Pantalla completa");
    put_num(rows[3], "Teclas recibidas: ", d->keys);
    return 4;
}

static int demo_select(void *self, int row)
{
    Demo *d = (Demo *)self;
    if (row == 1)
        ++d->count;
    else if (row == 2)
        d->host->enter_fullscreen(d->host->ctx);
    return CICFW_SEL_STAY;
}

static int32_t demo_event(void *self, uint32_t kind, uint32_t id, const void *parcel)
{
    Demo *d = (Demo *)self;
    if (kind == CICFW_MOD_EV_ACTION && id == 112u) {
        unsigned char b[8];
        (void)d->host->parcel_bytes(d->host->ctx, parcel, b, sizeof b);
        ++d->keys;
        d->host->leave_fullscreen(d->host->ctx);
        return 1;
    }
    return 0;
}

static const CicFwModuleV1 g_module = {
    CICFW_MODULE_ABI_MAJOR, sizeof(CicFwModuleV1),
    demo_init, demo_shutdown, demo_rows, demo_select, demo_event
};

const CicFwModuleV1 *cicfw_module_query(void) { return &g_module; }
