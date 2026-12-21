/*
 * Menú del runtime: una sola lista con tres páginas (docs/develop/plugins.md, "Menú").
 *   Apps:      apps instaladas (abrir) + "Gestionar apps".
 *   Gestionar: "+ nombre" (solo en USB: instalar), luego instaladas ("• " si el USB
 *              trae otra versión).
 *   Opciones:  "Actualizar a <versión>" (si hay otra en USB) + "Borrar".
 * Apps muestra "Reiniciar CIC" antes de "Gestionar apps" si restart (native nuevo o
 * actualizado: un .so no se descarga de HmiMain); pide confirmación.
 * Gestionar y Opciones acaban en "« Volver" (BACK del iDrive sale de Apps).
 * Lógica pura: no toca HMI ni archivos.
 */
#ifndef CICFW_MENU_H
#define CICFW_MENU_H

#include "runtime/catalog.h"

#define CF_ROW_MAX   64 /* bytes UTF-8 por fila, con terminador */
#define CF_ROWS_MAX  (2 * CF_MAX_ENTRIES + 2)

#define CF_PAGE_APPS    0
#define CF_PAGE_MANAGE  1
#define CF_PAGE_OPTIONS 2
#define CF_PAGE_MODULE  3 /* página de un módulo native (la pinta el runtime) */
#define CF_PAGE_RESTART 4 /* confirmar reinicio del CIC */

#define CF_CMD_LOGGING 6
#define CF_CMD_NONE    0 /* solo volver a pintar */
#define CF_CMD_OPEN    1 /* index = instalado */
#define CF_CMD_INSTALL 2 /* index = entrada USB (instalar o actualizar) */
#define CF_CMD_REMOVE  3 /* index = instalado */
#define CF_CMD_RESTART 4 /* reiniciar el CIC */
#define CF_CMD_NEEDS_FW 5 /* index = instalado que pide un CFW más nuevo (no se abre) */

#define CF_RESTART_TEXT "Reiniciar CIC (aplicar cambios)"
#define CF_MARK_NEW    "+ "
#define CF_BACK_TEXT   "« Volver" /* « Volver */
#define CF_MARK_UPDATE "\xe2\x80\xa2 " /* • */

typedef struct CfMenu {
#ifdef CF_ROUTES
    const char *target;
#endif
    int page;
    int app;                   /* instalado elegido (Opciones) */
    const CfEntry *installed;
    int ninstalled;
    const CfEntry *usb;
    int nusb;                  /* -1: sin USB con /plugins */
    unsigned framework_abi;
    int busy;                  /* operación pkg en curso */
    int english;
    int logging;
    int restart;               /* native nuevo/actualizado desde el arranque */
} CfMenu;

typedef struct CfCmd {
    int kind;
    int index;
} CfCmd;

/* Filas de la página actual; devuelve cuántas (>= 1). */
int cf_menu_rows(const CfMenu *m, char rows[][CF_ROW_MAX], int max);

/* Aplica la fila elegida (puede cambiar de página) y devuelve el comando. */
CfCmd cf_menu_select(CfMenu *m, int row);

#ifdef CF_ROUTES
/* Resolve a dedicated installed native entry without invoking install or exec. */
CfCmd cf_menu_direct(const CfMenu *m);
#endif

/* Corrige la página si el catálogo cambió (p.ej. app borrada). */
void cf_menu_fix(CfMenu *m);

/* 1 si el instalado i pide un CFW más nuevo (min_framework > framework_abi). */
int cf_menu_needs_fw(const CfMenu *m, int installed_index);

/* Entrada USB instalable para el instalado i (versión distinta), o -1. */
int cf_menu_update_for(const CfMenu *m, int installed_index);

#endif
