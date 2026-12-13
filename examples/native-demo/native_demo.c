/*
 * Módulo native de ejemplo (include/cicfw/module.h): contador en la lista Apps y
 * prueba de pantalla completa. Cualquier tecla del terminalUI vuelve a la lista.
 * Sirve de plantilla para migrar AA.
 */
#include "cicfw/module.h"

#include <string.h>
#include <stddef.h>

typedef struct Demo {
    const CicFwHostV1 *host;
    unsigned count, page, playing, repeat, track;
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
    if (d->page && max >= 3) {
        strcpy(rows[0], "Pista 1");
        strcpy(rows[1], "Pista 2");
        strcpy(rows[2], "Pista 3");
        return 3;
    }
    if (max < 4)
        return 0;
    put_num(rows[0], "Contador: ", d->count);
    strcpy(rows[1], "Sumar 1");
    strcpy(rows[2], "Pantalla completa");
    put_num(rows[3], "Teclas recibidas: ", d->keys);
    if (max >= 5 && d->host->struct_size >= offsetof(CicFwHostV1, hmi_page) +
        sizeof d->host->hmi_page && d->host->hmi_page &&
        (d->host->capabilities & CICFW_HOST_CAP_HMI_PAGE)) {
        strcpy(rows[4], "Probar HMI BMW");
        return 5;
    }
    return 4;
}

static void show_page(Demo *d)
{
    char label[32];
    CicFwHmiPageV1 p;
    put_num(label, "Pista ", d->track + 1);
    p.title = "Demo HMI";
    p.label = label;
    p.button = d->playing ? "Pausa" : "Reproducir";
    p.radio = "Repetir";
    p.checked = d->repeat;
    p.tooltip[0] = "Anterior";
    p.tooltip[1] = p.button;
    p.tooltip[2] = "Siguiente";
    d->page = d->host->hmi_page(d->host->ctx, &p) == 0;
    d->host->log(d->host->ctx, d->page ? label : "HMI unavailable");
}

static int demo_select(void *self, int row)
{
    Demo *d = (Demo *)self;
    if (d->page && row >= 0 && row < 3) {
        d->track = (unsigned)row;
        show_page(d);
    } else if (row == 4)
        show_page(d);
    else if (row == 1)
        ++d->count;
    else if (row == 2)
        d->host->enter_fullscreen(d->host->ctx);
    return CICFW_SEL_STAY;
}

static int32_t demo_event(void *self, uint32_t kind, uint32_t id, const void *parcel)
{
    Demo *d = (Demo *)self;
    if (kind == CICFW_MOD_EV_FOCUS)
        d->page = 0;
    if (d->page && kind == CICFW_MOD_EV_ACTION) {
        char line[32];
        switch (id) {
        case CICFW_HMI_BUTTON:
        case CICFW_HMI_TOOL2: d->playing ^= 1; break;
        case CICFW_HMI_RADIO: d->repeat ^= 1; break;
        case CICFW_HMI_TOOL1: d->track = (d->track + 2) % 3; break;
        case CICFW_HMI_TOOL3: d->track = (d->track + 1) % 3; break;
        default: return 0;
        }
        put_num(line, "HMI action ", id);
        d->host->log(d->host->ctx, line);
        show_page(d);
        return 1;
    }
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
