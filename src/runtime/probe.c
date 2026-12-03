/*
 * Runtime de prueba: registra attach/open/shutdown/dispatch en HDD y, en la primera
 * apertura, rellena la lista raListModel CF_MODEL_APPLIST con filas de texto.
 * Se instala en /mnt/hbdebug/cicfw/runtime.so.
 *
 * Lista (experimento, sin validar en CIC): DataTableBase(Map<unsigned,Variant>*, 1 col),
 * celda fila r = clave r; cada Variant apunta a un ObjectContainer<BasicString<ushort>>
 * (8 B: vptr = vtable HmiMain + 8, BasicString en +4; type() = 37, verificado en
 * HmiMain E9x). Todos los símbolos se resuelven con dlsym; si falta uno no se toca
 * el HMI. El dispatch vuelca el Parcel (Parcel::size / operator[]) para aprender el
 * formato de la fila elegida.
 */
#include "cicfw/runtime.h"
#include "bootstrap/reserved.h"

int open(const char *, int, ...);
int write(int, const void *, unsigned int);
int close(int);
void *dlopen(const char *, int);
void *dlsym(void *, const char *);

#define PROBE_LOG "/mnt/hbdebug/cicfw/probe.log"
#define P_O_WRONLY 0x0001
#define P_O_APPEND 0x0008
#define P_O_CREAT  0x0100

static void *g_app;
static int g_list_done;
static unsigned g_map[8];    /* Map<unsigned,Variant>: 24 B; nunca se destruye */
static unsigned g_table[4];  /* DataTableBase: 8 B usados */

static void plog(const char *s)
{
    unsigned int n = 0;
    int f = open(PROBE_LOG, P_O_WRONLY | P_O_CREAT | P_O_APPEND, 0644);
    if (f < 0)
        return;
    while (s[n])
        ++n;
    write(f, s, n);
    write(f, "\n", 1);
    close(f);
}

static unsigned put_str(char *b, unsigned n, const char *s)
{
    while (*s)
        b[n++] = *s++;
    return n;
}

static unsigned put_dec(char *b, unsigned n, unsigned v)
{
    char t[10];
    unsigned k = 0;
    do { t[k++] = (char)('0' + v % 10); v /= 10; } while (v);
    while (k)
        b[n++] = t[--k];
    return n;
}

static unsigned put_hex2(char *b, unsigned n, unsigned v)
{
    static const char h[] = "0123456789abcdef";
    b[n++] = h[(v >> 4) & 15];
    b[n++] = h[v & 15];
    return n;
}

static void *sym(void *self, const char *name)
{
    void *p = dlsym(self, name);
    if (!p) {
        char b[160];
        unsigned n = put_str(b, 0, "missing ");
        unsigned i = 0;
        while (name[i] && n < sizeof b - 1)
            b[n++] = name[i++];
        b[n] = 0;
        plog(b);
    }
    return p;
}

typedef void *(*FnNew)(unsigned);
typedef void *(*FnMapCtor)(void *, int);
typedef void **(*FnMapIdx)(void *, const unsigned *);
typedef void *(*FnWStrCtor)(void *, const unsigned short *);
typedef void *(*FnTableCtor)(void *, void *, unsigned);
typedef void (*FnUpdTable)(void *, unsigned, const void *);

static const char *const kRows[] = { "Demo LVGL", "Info", "Prueba lista" };
#define ROW_COUNT (sizeof kRows / sizeof kRows[0])

static void fill_list(void)
{
    void *self = dlopen(0, 2);
    FnNew nw;
    FnMapCtor map_ctor;
    FnMapIdx map_idx;
    FnWStrCtor wstr;
    FnTableCtor table_ctor;
    FnUpdTable upd;
    char *vt;
    unsigned r;

    if (!self || !g_app) {
        plog("list: no self/app");
        return;
    }
    nw = (FnNew)sym(self, "_Znwj");
    map_ctor = (FnMapCtor)sym(self, "_ZN3bmw3MapIjNS_7VariantEEC1Ei");
    map_idx = (FnMapIdx)sym(self, "_ZN3bmw3MapIjNS_7VariantEEixERKj");
    wstr = (FnWStrCtor)sym(self, "_ZN3bmw11BasicStringItEC1EPKt");
    table_ctor = (FnTableCtor)dlsym(self, "_ZN3bmw13DataTableBaseC1EPNS_3MapIjNS_7VariantEEEj");
    if (!table_ctor)
        table_ctor = (FnTableCtor)sym(self, "_ZN3bmw13DataTableBaseC2EPNS_3MapIjNS_7VariantEEEj");
    upd = (FnUpdTable)sym(self, "_ZN3bmw9PluginApp11updateModelEjRKNS_13DataTableBaseE");
    vt = (char *)sym(self, "_ZTVN3bmw7Variant15ObjectContainerINS_11BasicStringItEEEE");
    if (!nw || !map_ctor || !map_idx || !wstr || !table_ctor || !upd || !vt) {
        plog("list: symbols missing, HMI untouched");
        return;
    }

    map_ctor(g_map, 10);
    for (r = 0; r < ROW_COUNT; ++r) {
        unsigned short w[32];
        unsigned i = 0;
        unsigned *cont;
        void **cell;
        while (kRows[r][i] && i < 31) {
            w[i] = (unsigned char)kRows[r][i];
            ++i;
        }
        w[i] = 0;
        cont = (unsigned *)nw(8);
        if (!cont) {
            plog("list: new failed");
            return;
        }
        cont[0] = (unsigned)(vt + 8);
        wstr(&cont[1], w);
        cell = map_idx(g_map, &r);
        if (*cell) {
            plog("list: cell not empty");
            return;
        }
        *cell = cont; /* Variant = un puntero al contenedor */
    }
    table_ctor(g_table, g_map, 1);
    plog("list: updateModel");
    upd(g_app, CF_MODEL_APPLIST, g_table);
    plog("list: updated");
    g_list_done = 1;
}

static CicFwStatus probe_attach(void *context, void *native_app)
{
    (void)context;
    g_app = native_app;
    plog("attach");
    return CICFW_OK;
}

static CicFwStatus probe_open(void *context)
{
    (void)context;
    plog("open");
    if (!g_list_done)
        fill_list();
    return CICFW_OK;
}

static void probe_shutdown(void *context)
{
    (void)context;
    plog("shutdown");
}

typedef unsigned (*FnParcelSize)(const void *);
typedef unsigned char *(*FnParcelAt)(void *, unsigned);

static int32_t probe_dispatch(void *context, uint32_t kind, uint32_t id, const void *parcel)
{
    char b[160];
    unsigned n = 0;
    void *self;
    (void)context;
    n = put_str(b, n, "disp ");
    n = put_dec(b, n, kind);
    b[n++] = ' ';
    n = put_dec(b, n, id);
    self = dlopen(0, 2);
    if (self && parcel) {
        FnParcelSize size = (FnParcelSize)dlsym(self, "_ZNK3bmw6Parcel4sizeEv");
        FnParcelAt at = (FnParcelAt)dlsym(self, "_ZN3bmw6ParcelixEj");
        if (size && at) {
            unsigned len = size(parcel), i;
            n = put_str(b, n, " len=");
            n = put_dec(b, n, len);
            b[n++] = ' ';
            for (i = 0; i < len && i < 48; ++i)
                n = put_hex2(b, n, *at((void *)parcel, i));
        }
    }
    b[n] = 0;
    plog(b);
    return 1;
}

static const CicFwRuntimeV1 g_probe = {
    CICFW_RUNTIME_ABI_MAJOR, sizeof(CicFwRuntimeV1), CICFW_CAP_NONE,
    probe_attach, probe_open, probe_shutdown, probe_dispatch
};

const CicFwRuntimeV1 *cicfw_runtime_query(void) { return &g_probe; }
