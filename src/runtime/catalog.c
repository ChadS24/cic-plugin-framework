#include "runtime/catalog.h"

#include <dirent.h>
#include <fcntl.h>
#include <string.h>
#include <unistd.h>

static int join(char *dst, unsigned cap, const char *a, const char *b, const char *c)
{
    unsigned la = strlen(a), lb = strlen(b), lc = c ? strlen(c) : 0;
    if (la + 1 + lb + (c ? 1 + lc : 0) >= cap)
        return 0;
    memcpy(dst, a, la);
    dst[la] = '/';
    memcpy(dst + la + 1, b, lb);
    if (c) {
        dst[la + 1 + lb] = '/';
        memcpy(dst + la + 2 + lb, c, lc);
        dst[la + 2 + lb + lc] = 0;
    } else {
        dst[la + 1 + lb] = 0;
    }
    return 1;
}

/* Lee como mucho cap bytes; devuelve los leídos o -1. */
static int read_file(const char *path, char *buf, unsigned cap)
{
    int f = open(path, O_RDONLY), n, total = 0;
    if (f < 0)
        return -1;
    while ((unsigned)total < cap && (n = read(f, buf + total, cap - total)) > 0)
        total += n;
    close(f);
    return total;
}

static int load_ini(CfEntry *e)
{
    char path[CF_PATH_MAX + 16];
    char buf[CF_INI_MAX + 1];
    int n;
    if (!join(path, sizeof path, e->dir, "plugin.ini", 0))
        return CF_CAT_NO_INI;
    n = read_file(path, buf, sizeof buf);
    if (n < 0)
        return CF_CAT_NO_INI;
    if (n > CF_INI_MAX)
        return CF_INI_TOO_BIG;
    n = cf_ini_parse(buf, (unsigned)n, &e->p);
    if (n != CF_INI_OK)
        return n;
    if (strcmp(e->p.id, e->folder) != 0)
        return CF_CAT_ID_MISMATCH;
    return CF_INI_OK;
}

static int skip_name(const char *n)
{
    return n[0] == '.' || strlen(n) >= CF_ID_MAX;
}

int cf_scan_usb(const char *plugins_dir, CfEntry *out, int max)
{
    DIR *d = opendir(plugins_dir);
    struct dirent *de;
    int n = 0;
    if (!d)
        return -1;
    while (n < max && (de = readdir(d)) != 0) {
        CfEntry *e = &out[n];
        DIR *sub;
        if (skip_name(de->d_name))
            continue;
        memset(e, 0, sizeof *e);
        strcpy(e->folder, de->d_name);
        if (!join(e->dir, sizeof e->dir, plugins_dir, de->d_name, 0))
            continue;
        sub = opendir(e->dir);
        if (!sub)
            continue; /* no es carpeta */
        closedir(sub);
        e->err = load_ini(e);
        ++n;
    }
    closedir(d);
    return n;
}

/* Lee apps/<id>/active (una línea con la versión). */
static int read_active(const char *apps_root, const char *id, char *ver)
{
    char path[CF_PATH_MAX + 16];
    char buf[CF_VERSION_MAX + 2];
    int n, i;
    if (!join(path, sizeof path, apps_root, id, "active"))
        return 0;
    n = read_file(path, buf, sizeof buf - 1);
    if (n <= 0)
        return 0;
    for (i = 0; i < n && buf[i] != '\n' && buf[i] != '\r'; ++i)
        ;
    if (i == 0 || i >= CF_VERSION_MAX)
        return 0;
    memcpy(ver, buf, (unsigned)i);
    ver[i] = 0;
    return 1;
}

int cf_scan_installed(const char *apps_root, CfEntry *out, int max)
{
    DIR *d = opendir(apps_root);
    struct dirent *de;
    int n = 0;
    if (!d)
        return 0;
    while (n < max && (de = readdir(d)) != 0) {
        CfEntry *e = &out[n];
        char ver[CF_VERSION_MAX];
        char base[CF_PATH_MAX];
        if (skip_name(de->d_name) || !cf_id_valid(de->d_name))
            continue;
        if (!read_active(apps_root, de->d_name, ver))
            continue;
        memset(e, 0, sizeof *e);
        strcpy(e->folder, de->d_name);
        if (!join(base, sizeof base, apps_root, de->d_name, 0) ||
            !join(e->dir, sizeof e->dir, base, ver, 0))
            continue;
        e->err = load_ini(e);
        if (e->err != CF_INI_OK || strcmp(e->p.version, ver) != 0)
            continue; /* instalación incoherente: no se lista */
        ++n;
    }
    closedir(d);
    return n;
}

int cf_find(const CfEntry *list, int n, const char *id)
{
    int i;
    for (i = 0; i < n; ++i)
        if (strcmp(list[i].p.id, id) == 0)
            return i;
    return -1;
}

int cf_usb_state(const CfEntry *usb, const CfEntry *installed, int ninstalled,
                 unsigned framework_abi)
{
    int i;
    if (usb->err != CF_INI_OK)
        return CF_USB_INVALID;
    if (usb->p.min_framework > framework_abi)
        return CF_USB_NEEDS_FW;
    i = cf_find(installed, ninstalled, usb->p.id);
    if (i < 0)
        return CF_USB_NEW;
    return strcmp(installed[i].p.version, usb->p.version) == 0 ? CF_USB_SAME : CF_USB_UPDATE;
}
