#include "splash.h"
#include <string.h>

int cf_splash_parse(const char *line, int *pct, char *text, unsigned cap)
{
    const char *p = line;
    unsigned n = 0;
    int v = 0, err = 0, digits = 0;
    if (!line || !cap)
        return -1;
    if (!strncmp(p, "ERR", 3) && (p[3] == ' ' || p[3] == 0 || p[3] == '\n')) {
        err = 1;
        p += 3;
    } else {
        while (*p >= '0' && *p <= '9' && digits < 3) {
            v = v * 10 + (*p++ - '0');
            ++digits;
        }
        if (!digits || (*p != ' ' && *p != 0 && *p != '\n'))
            return -1;
        if (v > 100)
            v = 100;
        *pct = v;
    }
    while (*p == ' ')
        ++p;
    for (; *p && *p != '\n' && *p != '\r' && n + 1 < cap; ++p)
        text[n++] = (*p >= 32 && *p < 127) ? *p : '?'; /* fuente solo ASCII */
    text[n] = 0;
    return err;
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

int cf_splash_init(CfSplash *s, int w, int h, CfGfxPresent present, void *user)
{
    lv_obj_t *screen;
    memset(s, 0, sizeof *s);
    /* Mismo lienzo y driver que la demo; se vacía su pantalla y se pinta la propia. */
    if (cf_gfx_demo_init(&s->base, w, h, present, user) != 0)
        return -1;
    screen = lv_disp_get_scr_act(s->base.display);
    lv_obj_clean(screen);
    s->base.bar = s->base.label = 0;
    s->title = label_(screen, "CIC PLUGIN FRAMEWORK", h / 5, &lv_font_montserrat_28);
    label_(screen, "No apagar el coche / Do not switch off the car", h / 5 + 44, &lv_font_montserrat_14);
    s->bar = lv_bar_create(screen);
    lv_obj_set_size(s->bar, w * 3 / 4, h / 16);
    lv_obj_align(s->bar, LV_ALIGN_TOP_MID, 0, h / 2);
    lv_obj_set_style_bg_color(s->bar, lv_color_hex(0x263542), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(s->bar, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_bg_color(s->bar, lv_color_hex(0x21c6ac), LV_PART_INDICATOR);
    lv_obj_set_style_bg_opa(s->bar, LV_OPA_COVER, LV_PART_INDICATOR);
    lv_bar_set_range(s->bar, 0, 100);
    s->label_y = h / 2 + h / 12;
    s->label = label_(screen, "INICIANDO / STARTING", s->label_y, &lv_font_montserrat_14);
    return 0;
}

void cf_splash_set(CfSplash *s, const char *line)
{
    char text[CF_SPLASH_TEXT_MAX];
    int pct = s->pct, err = cf_splash_parse(line, &pct, text, sizeof text);
    if (err < 0 || (err == s->error && pct == s->pct && !strcmp(text, s->text)))
        return;
    s->pct = pct;
    s->error = err;
    strcpy(s->text, text);
    lv_bar_set_value(s->bar, pct, LV_ANIM_OFF);
    lv_label_set_text(s->label, text[0] ? text : (err ? "ERROR" : ""));
    lv_obj_align(s->label, LV_ALIGN_TOP_MID, 0, s->label_y); /* recentrar: cambia el ancho */
    if (err)
        lv_obj_set_style_bg_color(s->bar, lv_color_hex(0xd33c3c), LV_PART_INDICATOR);
}

int cf_splash_step(CfSplash *s, unsigned ms)
{
    if (!s->base.display || s->base.error)
        return -1;
    lv_tick_inc(ms);
    lv_timer_handler();
    return s->base.error ? -1 : 0;
}

void cf_splash_finish(CfSplash *s)
{
    cf_gfx_demo_finish(&s->base);
}
