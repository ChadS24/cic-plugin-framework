#ifndef CF_GFX_DEMO_H
#define CF_GFX_DEMO_H
#include "lvgl.h"
#include "pixels.h"
typedef int (*CfGfxPresent)(void *, const unsigned char *, size_t);
typedef struct {
    CfGfxSurface canvas;
    lv_color_t *draw;
    lv_disp_draw_buf_t draw_buffer;
    lv_disp_drv_t driver;
    lv_disp_t *display;
    lv_obj_t *bar, *label;
    CfGfxPresent present;
    void *user;
    unsigned ticks, presentations;
    int error;
} CfGfxDemo;
int cf_gfx_demo_init(CfGfxDemo *, int, int, CfGfxPresent, void *);
int cf_gfx_demo_step(CfGfxDemo *, unsigned);
void cf_gfx_demo_finish(CfGfxDemo *);
#endif
