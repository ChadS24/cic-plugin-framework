/*
 * Módulo native de ejemplo (include/cicfw/module.h): contador en la lista Apps,
 * prueba de pantalla completa y las plantillas BMW (página, lista a ancho completo
 * con menú Opciones y ventana de confirmación). Sin la capacidad de una plantilla
 * muestra el mismo contenido en la lista normal del módulo.
 * Cualquier tecla del terminalUI vuelve a la lista. Sirve de plantilla para migrar AA.
 */
#include "cicfw/module.h"

#include <string.h>
#include <stddef.h>

/* What the module list shows. */
#define VIEW_MENU   0
#define VIEW_PAGE   1 /* toolbar page 30 */
#define VIEW_SCREEN 2 /* list screen 50 */
#define VIEW_LIST   3 /* same list content in the module menu (fallback) */

/* Pending confirmation. */
#define ASK_NONE  0
#define ASK_RESET 1 /* reset the counter */
#define ASK_CLEAR 2 /* empty the list */

/* Menu rows; the order of the visible ones depends on the capabilities. */
#define ROW_COUNT 0
#define ROW_ADD   1
#define ROW_FULL  2
#define ROW_KEYS  3
#define ROW_PAGE  4
#define ROW_LIST  5
#define ROW_RESET 6
#define ROW_YES   7 /* list fallback of the popup */
#define ROW_NO    8
#define ROW_ITEM  9
#define ROW_SORT  10
#define ROW_CLEAR 11
#define ROW_DETAILS 12
#define ROW_BACK  13 /* own back row of the list fallback */

#define ITEMS_MAX 5

typedef struct Demo {
    const CicFwHostV1 *host;
    unsigned count, view, playing, repeat, track;
    unsigned keys;               /* teclas recibidas en pantalla completa */
    unsigned items, details, reversed, ask, popup;
    unsigned char kind[CICFW_ROWS_MAX];
    int nrows;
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

/* Struct size, pointer and capability, in this order. */
#define HAS(h, member, cap) ((h)->struct_size >= offsetof(CicFwHostV1, member) + sizeof (h)->member && \
    (h)->member && ((h)->capabilities & (cap)))

static int demo_init(const CicFwHostV1 *host, void **self)
{
    if (host->abi_major != CICFW_MODULE_ABI_MAJOR)
        return -1;
    memset(&g_demo, 0, sizeof g_demo);
    g_demo.host = host;
    g_demo.items = 3;
    host->log(host->ctx, "init");
    *self = &g_demo;
    return 0;
}

static void demo_shutdown(void *self)
{
    Demo *d = (Demo *)self;
    d->host->log(d->host->ctx, "shutdown");
}

static int add(Demo *d, char rows[][CICFW_ROW_MAX], int max, unsigned kind, const char *text)
{
    if (d->nrows >= max)
        return 0;
    d->kind[d->nrows] = (unsigned char)kind;
    strcpy(rows[d->nrows++], text);
    return 1;
}

static void item_text(Demo *d, char *dst, unsigned i)
{
    put_num(dst, "Elemento ", d->reversed ? d->items - i : i + 1);
    if (d->details)
        strcat(dst, " - detalle");
}

static int demo_rows(void *self, char rows[][CICFW_ROW_MAX], int max)
{
    Demo *d = (Demo *)self;
    char line[CICFW_ROW_MAX];
    unsigned i;
    d->nrows = 0;
    if (d->ask && !d->popup) {
        /* Popup unavailable: the question becomes two rows. */
        add(d, rows, max, ROW_YES, d->ask == ASK_RESET ? "Restablecer: S\xc3\xad" : "Borrar todo: S\xc3\xad");
        add(d, rows, max, ROW_NO, "No");
        return d->nrows;
    }
    if (d->view == VIEW_PAGE) {
        for (i = 0; i < 3; ++i) {
            put_num(line, "Pista ", i + 1);
            add(d, rows, max, ROW_ITEM, line);
        }
        return d->nrows;
    }
    if (d->view == VIEW_SCREEN || d->view == VIEW_LIST) {
        for (i = 0; i < d->items; ++i) {
            item_text(d, line, i);
            add(d, rows, max, ROW_ITEM, line);
        }
        if (d->view == VIEW_LIST || !HAS(d->host, hmi_options, CICFW_HOST_CAP_HMI_OPTIONS)) {
            /* No Options menu: its entries become rows. */
            add(d, rows, max, ROW_SORT, "Invertir orden");
            add(d, rows, max, ROW_CLEAR, "Borrar todo");
            add(d, rows, max, ROW_DETAILS, d->details ? "Detalles: s\xc3\xad" : "Detalles: no");
        }
        if (d->view == VIEW_LIST)
            add(d, rows, max, ROW_BACK, "\xc2\xab Atr\xc3\xa1s"); /* CFW's "Volver" would leave the app */
        return d->nrows;
    }
    put_num(line, "Contador: ", d->count);
    add(d, rows, max, ROW_COUNT, line);
    add(d, rows, max, ROW_ADD, "Sumar 1");
    add(d, rows, max, ROW_FULL, "Pantalla completa");
    put_num(line, "Teclas recibidas: ", d->keys);
    add(d, rows, max, ROW_KEYS, line);
    if (HAS(d->host, hmi_page, CICFW_HOST_CAP_HMI_PAGE))
        add(d, rows, max, ROW_PAGE, "Probar HMI BMW");
    add(d, rows, max, ROW_LIST, "Lista BMW");
    add(d, rows, max, ROW_RESET, "Restablecer contador");
    return d->nrows;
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
    if (d->host->hmi_page(d->host->ctx, &p) == 0)
        d->view = VIEW_PAGE;
    d->host->log(d->host->ctx, d->view == VIEW_PAGE ? label : "HMI unavailable");
}

/* List screen with its Options menu; the plain module list when unavailable. */
static void show_list(Demo *d)
{
    char label[32];
    CicFwHmiScreenV1 s;
    CicFwHmiOptionsV1 o;
    if (HAS(d->host, hmi_options, CICFW_HOST_CAP_HMI_OPTIONS)) {
        memset(&o, 0, sizeof o);
        o.struct_size = sizeof o;
        o.entry[0] = "Invertir orden";
        o.entry[1] = d->items ? "Borrar todo" : NULL;
        o.entry[2] = d->items < ITEMS_MAX ? "A\xc3\xb1" "adir elemento" : NULL;
        o.check = "Mostrar detalles";
        o.checked = d->details;
        (void)d->host->hmi_options(d->host->ctx, &o);
    }
    put_num(label, "Elementos: ", d->items);
    s.struct_size = sizeof s;
    s.title = "Lista BMW";
    s.label = label;
    if (HAS(d->host, hmi_screen, CICFW_HOST_CAP_HMI_SCREEN) && d->host->hmi_screen(d->host->ctx, &s) == 0)
        d->view = VIEW_SCREEN;
    else
        d->view = VIEW_LIST;
    d->host->log(d->host->ctx, d->view == VIEW_SCREEN ? "list screen" : "list fallback");
}

/* Popup when available, otherwise a question in the list. */
static void ask(Demo *d, unsigned what)
{
    CicFwHmiPopupV1 p;
    d->ask = what;
    p.struct_size = sizeof p;
    p.title = what == ASK_RESET ? "Contador" : "Lista BMW";
    p.text = what == ASK_RESET ? "\xc2\xbfRestablecer el contador a 0?" : "\xc2\xbf" "Borrar todos los elementos?";
    p.yes = "S\xc3\xad";
    p.no = "No";
    /* Without a popup the question becomes rows of the current list. */
    d->popup = HAS(d->host, hmi_popup, CICFW_HOST_CAP_HMI_POPUP) && d->host->hmi_popup(d->host->ctx, &p) == 0;
}

static void answer(Demo *d, int yes)
{
    unsigned what = d->ask;
    d->ask = ASK_NONE;
    d->popup = 0;
    if (yes && what == ASK_RESET)
        d->count = 0;
    if (yes && what == ASK_CLEAR)
        d->items = 0;
    if (d->view == VIEW_SCREEN && what == ASK_CLEAR)
        show_list(d); /* label and Options follow the new content */
}

static int demo_select(void *self, int row)
{
    Demo *d = (Demo *)self;
    if (row < 0 || row >= d->nrows)
        return CICFW_SEL_BACK;
    switch (d->kind[row]) {
    case ROW_ITEM:
        if (d->view == VIEW_PAGE) {
            d->track = (unsigned)row;
            show_page(d);
        }
        break;
    case ROW_ADD: ++d->count; break;
    case ROW_FULL: d->host->enter_fullscreen(d->host->ctx); break;
    case ROW_PAGE: show_page(d); break;
    case ROW_LIST: show_list(d); break;
    case ROW_RESET: ask(d, ASK_RESET); break;
    case ROW_YES: answer(d, 1); break;
    case ROW_NO: answer(d, 0); break;
    case ROW_SORT: d->reversed ^= 1; break;
    case ROW_CLEAR: ask(d, ASK_CLEAR); break;
    case ROW_DETAILS: d->details ^= 1; break;
    case ROW_BACK: d->view = VIEW_MENU; break;
    default: break;
    }
    return CICFW_SEL_STAY;
}

static int32_t demo_event(void *self, uint32_t kind, uint32_t id, const void *parcel)
{
    Demo *d = (Demo *)self;
    char line[32];
    if (kind == CICFW_MOD_EV_BACK_POLICY)
        /* The list fallback and a question in rows bring their own way back. */
        return d->view == VIEW_LIST || (d->ask && !d->popup) ? CICFW_BACK_PROVIDED : 1;
    if (kind == CICFW_MOD_EV_FOCUS) {
        d->view = VIEW_MENU; /* back from the page or screen */
        return 1;
    }
    if (kind != CICFW_MOD_EV_ACTION)
        return 0;
    put_num(line, "HMI action ", id);
    if (id == CICFW_HMI_POPUP_YES || id == CICFW_HMI_POPUP_NO) {
        if (!d->ask)
            return 0;
        d->host->log(d->host->ctx, line);
        answer(d, id == CICFW_HMI_POPUP_YES);
        return 1;
    }
    if (d->view == VIEW_SCREEN) {
        switch (id) {
        case CICFW_HMI_OPTION1: d->reversed ^= 1; break;
        case CICFW_HMI_OPTION2: ask(d, ASK_CLEAR); break;
        case CICFW_HMI_OPTION3: if (d->items < ITEMS_MAX) ++d->items; break;
        case CICFW_HMI_CHECK: d->details ^= 1; break;
        default: return 0;
        }
        d->host->log(d->host->ctx, line);
        if (id != CICFW_HMI_OPTION2)
            show_list(d);
        return 1;
    }
    if (d->view == VIEW_PAGE) {
        switch (id) {
        case CICFW_HMI_BUTTON:
        case CICFW_HMI_TOOL2: d->playing ^= 1; break;
        case CICFW_HMI_RADIO: d->repeat ^= 1; break;
        case CICFW_HMI_TOOL1: d->track = (d->track + 2) % 3; break;
        case CICFW_HMI_TOOL3: d->track = (d->track + 1) % 3; break;
        default: return 0;
        }
        d->host->log(d->host->ctx, line);
        show_page(d);
        return 1;
    }
    if (id == 112u) {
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
