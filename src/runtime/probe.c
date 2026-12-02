/*
 * Runtime de prueba (Tarea 1): solo registra attach/open/shutdown en HDD.
 * No toca HMI ni objetos BMW. Se instala en /mnt/hbdebug/cicfw/runtime.so.
 */
#include "cicfw/runtime.h"

int open(const char *, int, ...);
int write(int, const void *, unsigned int);
int close(int);

#define PROBE_LOG "/mnt/hbdebug/cicfw/probe.log"
#define P_O_WRONLY 0x0001
#define P_O_APPEND 0x0008
#define P_O_CREAT  0x0100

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

static CicFwStatus probe_attach(void *context, void *native_app)
{
    (void)context;
    (void)native_app;
    plog("attach");
    return CICFW_OK;
}

static CicFwStatus probe_open(void *context)
{
    (void)context;
    plog("open");
    return CICFW_OK;
}

static void probe_shutdown(void *context)
{
    (void)context;
    plog("shutdown");
}

static int32_t probe_dispatch(void *context, uint32_t kind, uint32_t id, const void *parcel)
{
    char b[32];
    unsigned int n = 0, d = 1000;
    (void)context;
    (void)parcel;
    b[n++] = 'd'; b[n++] = 'i'; b[n++] = 's'; b[n++] = 'p'; b[n++] = ' ';
    b[n++] = (char)('0' + kind % 10);
    b[n++] = ' ';
    for (; d; d /= 10)
        b[n++] = (char)('0' + (id / d) % 10);
    b[n] = 0;
    plog(b);
    return 1;
}

static const CicFwRuntimeV1 g_probe = {
    CICFW_RUNTIME_ABI_MAJOR, sizeof(CicFwRuntimeV1), CICFW_CAP_NONE,
    probe_attach, probe_open, probe_shutdown, probe_dispatch
};

const CicFwRuntimeV1 *cicfw_runtime_query(void) { return &g_probe; }
