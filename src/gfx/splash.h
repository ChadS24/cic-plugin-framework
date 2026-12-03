/*
 * Pantalla de progreso del instalador USB (como aapsplash de AA, pero con LVGL).
 * El instalador escribe una línea "<porcentaje> <TEXTO>" en un archivo; el splash la
 * vuelve a leer y la pinta. "ERR <texto>" marca error. Ver main.c (--progress).
 */
#ifndef CF_GFX_SPLASH_H
#define CF_GFX_SPLASH_H
#include "demo.h"

#define CF_SPLASH_TEXT_MAX 64

typedef struct {
    CfGfxDemo base;            /* lienzo, driver y present compartidos con la demo */
    lv_obj_t *bar, *label, *title;
    int pct, error, label_y;
    char text[CF_SPLASH_TEXT_MAX];
} CfSplash;

/* Línea de progreso -> porcentaje (0..100) y texto ASCII imprimible.
 * Devuelve 1 si es "ERR ...", 0 si es "<n> ...", -1 si no se entiende. */
int cf_splash_parse(const char *line, int *pct, char *text, unsigned cap);

int cf_splash_init(CfSplash *, int w, int h, CfGfxPresent, void *);
/* Aplica una línea (sin cambios si es igual a la anterior o no se entiende). */
void cf_splash_set(CfSplash *, const char *line);
int cf_splash_step(CfSplash *, unsigned ms);
void cf_splash_finish(CfSplash *);
#endif
