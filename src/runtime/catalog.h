/*
 * Catálogo de plugins: instalados en HDD y disponibles en USB (docs/develop/plugins.md).
 * Solo lectura del sistema de archivos; nunca escribe.
 */
#ifndef CICFW_CATALOG_H
#define CICFW_CATALOG_H

#include "runtime/plugin_ini.h"

#define CF_MAX_ENTRIES 24
#define CF_PATH_MAX   160

/* Estado de un plugin del USB frente a lo instalado. */
#define CF_USB_NEW      0
#define CF_USB_UPDATE   1
#define CF_USB_SAME     2
#define CF_USB_NEEDS_FW 3
#define CF_USB_INVALID  4

typedef struct CfEntry {
    CfPlugin p;               /* válido solo si err == CF_INI_OK */
    int err;                  /* CF_INI_* o CF_CAT_* */
    char folder[CF_ID_MAX];   /* nombre de la carpeta (id si es válido) */
    char dir[CF_PATH_MAX];    /* ruta completa de la carpeta del plugin */
} CfEntry;

#define CF_CAT_NO_INI      -20 /* falta plugin.ini o no se puede leer */
#define CF_CAT_ID_MISMATCH -21 /* id distinto del nombre de la carpeta */
#define CF_CAT_NO_ACTIVE   -22 /* instalado sin archivo active válido */

/* apps_root = .../cicfw/apps. Devuelve el número de entradas (solo válidas). */
int cf_scan_installed(const char *apps_root, CfEntry *out, int max);

/* plugins_dir = <usb>/plugins. Incluye inválidas (err != 0). -1 si no existe. */
int cf_scan_usb(const char *plugins_dir, CfEntry *out, int max);

/* Índice del instalado con ese id, o -1. */
int cf_find(const CfEntry *list, int n, const char *id);

int cf_usb_state(const CfEntry *usb, const CfEntry *installed, int ninstalled,
                 unsigned framework_abi);

#endif
