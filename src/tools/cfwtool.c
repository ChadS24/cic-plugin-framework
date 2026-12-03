/*
 * Ayudante del instalador USB (packaging/installer/copie_scr.plain.sh), igual que
 * dspload en el instalador de AA: el CIC no trae cmp ni una orden de reinicio limpio.
 *   cfwtool verify A B   -> 0 si A y B existen y son iguales byte a byte
 *   cfwtool sysreboot    -> sync + sysmgr_reboot() (reinicio limpio del CIC)
 * C89, sin dependencias fuera de libc.
 */
#include <stdio.h>
#include <string.h>
#ifdef __QNXNTO__
#include <unistd.h>
#include <sys/sysmgr.h>
#endif

static int verify(const char *a, const char *b)
{
    FILE *fa = fopen(a, "rb"), *fb = fopen(b, "rb");
    char ba[4096], bb[4096];
    int same = fa && fb;
    while (same) {
        size_t na = fread(ba, 1, sizeof ba, fa), nb = fread(bb, 1, sizeof bb, fb);
        if (na != nb || memcmp(ba, bb, na) != 0)
            same = 0;
        else if (na == 0)
            break;
    }
    if (fa)
        fclose(fa);
    if (fb)
        fclose(fb);
    return same ? 0 : 1;
}

int main(int argc, char **argv)
{
    if (argc == 4 && strcmp(argv[1], "verify") == 0)
        return verify(argv[2], argv[3]);
    if (argc == 2 && strcmp(argv[1], "sysreboot") == 0) {
#ifdef __QNXNTO__
        sync();
        sleep(1);
        sync();
        return sysmgr_reboot() == 0 ? 0 : 3;
#else
        printf("sysreboot (host: nada)\n");
        return 0;
#endif
    }
    fprintf(stderr, "uso: cfwtool verify A B | sysreboot\n");
    return 2;
}
