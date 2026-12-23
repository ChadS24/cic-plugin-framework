/*
 * Ayudante del instalador USB (packaging/installer/copie_scr.plain.sh), igual que
 * dspload en el instalador de AA: el CIC no trae cmp ni una orden de reinicio limpio.
 *   cfwtool verify A B   -> 0 si A y B existen y son iguales byte a byte
 *   cfwtool sysreboot    -> sync + sysmgr_reboot() (reinicio limpio del CIC)
 *   cfwtool tmpl IN OUT MENU TITLE NAME -> copia IN a OUT sustituyendo @MENU@,
 *                         @TITLE@ y @NAME@ (entradas por plugin; el CIC no trae sed)
 * C89, sin dependencias fuera de libc.
 */
#include <stdio.h>
#include <dirent.h>
#include <errno.h>
#include <sys/stat.h>
#include <string.h>
#include <unistd.h>
#ifdef __QNXNTO__
#include <sys/sysmgr.h>
#endif

static int verify(const char *a, const char *b)
{
    FILE *fa = fopen(a, "rb"), *fb = fopen(b, "rb");
    char ba[4096], bb[4096];
    int same = fa && fb;
    while (same) {
        size_t na = fread(ba, 1, sizeof ba, fa), nb = fread(bb, 1, sizeof bb, fb);
        if (ferror(fa) || ferror(fb) || na != nb || memcmp(ba, bb, na) != 0)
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

/* One process for the entire USB tree, including nested data files. */
static int verify_tree(const char *src, const char *dst, int depth)
{
    char a[512], b[512];
    DIR *dir;
    struct dirent *entry;
    struct stat st, copy;
    int bad = 0;
    if (depth > 24 || stat(src, &st) || stat(dst, &copy)) return 1;
    if (S_ISREG(st.st_mode))
        return !S_ISREG(copy.st_mode) || verify(src, dst);
    if (!S_ISDIR(st.st_mode) || !S_ISDIR(copy.st_mode)) return 1;
    dir = opendir(src);
    if (!dir) return 1;
    for (;;) {
        const char *name;
        errno = 0;
        entry = readdir(dir);
        if (!entry) { bad = errno != 0; break; }
        name = entry->d_name;
        if (!strcmp(name, ".") || !strcmp(name, "..")) continue;
        if (strlen(src)+strlen(name)+2 > sizeof a ||
            strlen(dst)+strlen(name)+2 > sizeof b) { bad = 1; break; }
        sprintf(a, "%s/%s", src, name);
        sprintf(b, "%s/%s", dst, name);
        if (verify_tree(a, b, depth+1)) {
            fprintf(stderr, "verify failed: %s\n", a);
            bad = 1;
            break;
        }
    }
    closedir(dir);
    return bad;
}

/* TITLE is escaped for an XML attribute; MENU and NAME are checked by the installer. */
static int tmpl(const char *in, const char *out, const char *menu, const char *title,
                const char *name)
{
    static char buf[16384];
    FILE *f = fopen(in, "rb");
    size_t n, i;
    if (!f)
        return 1;
    n = fread(buf, 1, sizeof buf - 1, f);
    fclose(f);
    if (n == sizeof buf - 1)
        return 1;
    buf[n] = 0;
    f = fopen(out, "wb");
    if (!f)
        return 1;
    for (i = 0; i < n; ++i) {
        const char *v = 0;
        size_t k = 0;
        if (!strncmp(buf + i, "@MENU@", 6)) { v = menu; k = 6; }
        else if (!strncmp(buf + i, "@NAME@", 6)) { v = name; k = 6; }
        else if (!strncmp(buf + i, "@TITLE@", 7)) {
            const char *t;
            for (t = title; *t; ++t) {
                if (*t == '&') fputs("&amp;", f);
                else if (*t == '<') fputs("&lt;", f);
                else if (*t == '>') fputs("&gt;", f);
                else if (*t == '"') fputs("&quot;", f);
                else fputc(*t, f);
            }
            i += 6;
            continue;
        }
        if (v) {
            fputs(v, f);
            i += k - 1;
        } else
            fputc(buf[i], f);
    }
    /* A failed write in the middle may leave nothing for fclose to report. */
    if (ferror(f)) {
        fclose(f);
        return 1;
    }
    return fclose(f) == 0 ? 0 : 1;
}

int main(int argc, char **argv)
{
    if (argc == 7 && strcmp(argv[1], "tmpl") == 0) {
        int a;
        for (a = 4; a < 7; ++a) { /* plugin.ini with CRLF or blanks before the line end */
            size_t n = strlen(argv[a]);
            while (n && (argv[a][n - 1] == '\r' || argv[a][n - 1] == ' ' || argv[a][n - 1] == '\t'))
                argv[a][--n] = 0;
        }
        return tmpl(argv[2], argv[3], argv[4], argv[5], argv[6]);
    }
    if (argc == 3 && !strcmp(argv[1], "rmdir")) {
        if (rmdir(argv[2]) == 0) return 0;
        perror(argv[2]);
        return 1;
    }
    if (argc == 4 && !strcmp(argv[1], "verify-tree"))
        return verify_tree(argv[2], argv[3], 0);
    if (argc == 2 && !strcmp(argv[1], "sync")) {
#ifdef __QNXNTO__
        sync();
#endif
        return 0;
    }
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
    fprintf(stderr, "uso: cfwtool rmdir DIR | verify A B | sysreboot | tmpl IN OUT MENU TITLE NAME\n");
    return 2;
}
