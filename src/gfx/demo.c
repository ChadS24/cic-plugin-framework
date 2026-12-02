#include "demo.h"
#include <stdlib.h>
#include <string.h>

static void flush_(lv_disp_drv_t *driver, const lv_area_t *area, lv_color_t *colors)
{
    CfGfxDemo *d = driver->user_data;
    int w = area->x2 - area->x1 + 1, h = area->y2 - area->y1 + 1;
    if (!d->error && cf_gfx_blit(&d->canvas, area->x1, area->y1, w, h,
            (const unsigned char *)colors, (size_t)w * (unsigned)h * 4u) != 0) d->error = 1;
    if (!d->error && lv_disp_flush_is_last(driver)) {
        if (d->present(d->user, d->canvas.pixels, d->canvas.capacity) != 0) d->error = 1;
        else ++d->presentations;
    }
    lv_disp_flush_ready(driver);
}

static lv_obj_t *label_(lv_obj_t *parent, const char *text, int y, const lv_font_t *font)
{
    lv_obj_t *label = lv_label_create(parent);
    lv_label_set_text(label, text);
    lv_obj_set_style_text_font(label, font, 0);
    lv_obj_set_style_text_color(label, lv_color_hex(0xe4e9ef), 0);
    lv_obj_align(label, LV_ALIGN_TOP_MID, 0, y);
    return label;
}

int cf_gfx_demo_init(CfGfxDemo *d, int w, int h, CfGfxPresent p, void *u)
{
    lv_obj_t *screen;
    unsigned i;
    static const unsigned colors[] = {0xff0000, 0x00ff00, 0x0000ff};
    memset(d, 0, sizeof *d);
    if (!p || w < 320 || h < 200 || w > CF_GFX_MAX_WIDTH || h > CF_GFX_MAX_HEIGHT ||
        sizeof(lv_color_t) != 4) return -1;
    d->canvas.width = w; d->canvas.height = h; d->canvas.stride = (unsigned)w * 4u;
    d->canvas.format = CF_GFX_BGRA8888;
    d->canvas.capacity = (size_t)d->canvas.stride * (unsigned)h;
    d->canvas.pixels = calloc(1, d->canvas.capacity);
    d->draw = malloc((size_t)w * 32u * sizeof(lv_color_t));
    if (!d->canvas.pixels || !d->draw) { cf_gfx_demo_finish(d); return -1; }
    d->present = p; d->user = u;
    lv_init();
    lv_disp_draw_buf_init(&d->draw_buffer, d->draw, 0, (unsigned)w * 32u);
    lv_disp_drv_init(&d->driver);
    d->driver.hor_res = w; d->driver.ver_res = h;
    d->driver.draw_buf = &d->draw_buffer;
    d->driver.flush_cb = flush_; d->driver.user_data = d;
    d->display = lv_disp_drv_register(&d->driver);
    if (!d->display) { cf_gfx_demo_finish(d); return -1; }
    screen = lv_disp_get_scr_act(d->display);
    lv_obj_set_style_bg_color(screen, lv_color_hex(0x101820), 0);
    lv_obj_set_style_bg_opa(screen, LV_OPA_COVER, 0);
    label_(screen, "CIC FRAMEWORK", h / 8, &lv_font_montserrat_28);
    label_(screen, "LVGL 8.3.11 / SH4", h / 8 + 44, &lv_font_montserrat_14);
    for (i = 0; i < 3; ++i) {
        lv_obj_t *patch = lv_obj_create(screen);
        lv_obj_remove_style_all(patch);
        lv_obj_set_size(patch, w / 6, h / 8);
        lv_obj_set_pos(patch, w / 6 + (int)i * w / 4, h / 3);
        lv_obj_set_style_bg_color(patch, lv_color_hex(colors[i]), 0);
        lv_obj_set_style_bg_opa(patch, LV_OPA_COVER, 0);
    }
    d->bar = lv_bar_create(screen);
    lv_obj_set_size(d->bar, w * 3 / 4, h / 16);
    lv_obj_align(d->bar, LV_ALIGN_TOP_MID, 0, h * 3 / 5);
    lv_obj_set_style_bg_color(d->bar, lv_color_hex(0x263542), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(d->bar, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_bg_color(d->bar, lv_color_hex(0x21c6ac), LV_PART_INDICATOR);
    lv_obj_set_style_bg_opa(d->bar, LV_OPA_COVER, LV_PART_INDICATOR);
    d->label = label_(screen, "RENDER 0", h * 3 / 5 + h / 12, &lv_font_montserrat_14);
    label_(screen, "Autonomous demo - timed return to HMI", h * 7 / 8, &lv_font_montserrat_14);
    return 0;
}
int cf_gfx_demo_step(CfGfxDemo *d, unsigned ms)
{
    unsigned previous = d->ticks;
    if (!d->display || d->error) return -1;
    d->ticks += ms;
    lv_tick_inc(ms);
    if (previous / 250u != d->ticks / 250u) {
        lv_bar_set_value(d->bar, (int)((d->ticks / 50u) % 101u), LV_ANIM_OFF);
        lv_label_set_text_fmt(d->label, "RENDER %u ms", d->ticks);
    }
    lv_timer_handler();
    return d->error ? -1 : 0;
}
void cf_gfx_demo_finish(CfGfxDemo *d)
{
    if (d->display) { lv_disp_remove(d->display); d->display = 0; }
    free(d->draw); d->draw = 0;
    free(d->canvas.pixels); d->canvas.pixels = 0;
}
