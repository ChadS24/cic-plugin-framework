#include "cicfw/ui.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static int send_key(CicFwUi *ui, unsigned key, unsigned steps, unsigned pressed)
{
    CicFwKeyEventV1 e;
    e.struct_size = sizeof(e); e.key = key; e.steps = steps; e.pressed = pressed;
    return cicfw_ui_key(ui, &e);
}
static int contains(lv_obj_t *obj, const char *text)
{
    unsigned i;
    if(lv_obj_check_type(obj, &lv_label_class) && strstr(lv_label_get_text(obj), text)) return 1;
    for(i = 0; i < lv_obj_get_child_cnt(obj); ++i)
        if(contains(lv_obj_get_child(obj, i), text)) return 1;
    return 0;
}
static void check_size(int width)
{
    CicFwUi *ui;
    const char *items[] = {"First", "Second", "Third"};
    const char *tabs[] = {"Overview", "Details"};
    lv_obj_t *card, *gauge, *content;
    lv_obj_t *previous = lv_scr_act(), *menu;
    CicFwKeyEventV1 malformed;
    lv_disp_drv_t *driver = lv_disp_get_default()->driver;
    driver->hor_res = width;
    lv_disp_drv_update(lv_disp_get_default(), driver);
    ui = cicfw_ui_create(width, 480, "Demo");
    assert(ui);
    assert(!strcmp(cicfw_ui_contract(), CICFW_UI_CONTRACT));
    assert(cicfw_ui_menu(ui, items, 3) == 0);
    assert(cicfw_ui_tabs(ui, tabs, 2) == 0);
    memset(&malformed, 0, sizeof(malformed));
    malformed.key = CICFW_KEY_BACK; malformed.pressed = 1;
    assert(cicfw_ui_key(ui, &malformed) == CICFW_UI_NONE);
    assert(cicfw_ui_key(ui, NULL) == CICFW_UI_NONE);
    assert(send_key(ui, CICFW_KEY_CW, 0, 1) == CICFW_UI_NONE);
    send_key(ui, CICFW_KEY_CW, 2, 0);
    assert(cicfw_ui_selected(ui) == 0);
    send_key(ui, CICFW_KEY_CW, 1, 1);
    assert(cicfw_ui_selected(ui) == 1);
    menu = lv_obj_get_child(cicfw_ui_screen(ui), 2);
    assert(lv_obj_has_state(lv_obj_get_child(menu, 1), LV_STATE_FOCUSED));
    assert(lv_obj_get_style_border_width(lv_obj_get_child(menu, 1), LV_PART_MAIN) == 3);
    assert(!lv_obj_has_state(lv_obj_get_child(menu, 0), LV_STATE_FOCUSED));
    assert(cicfw_ui_menu(ui, NULL, 3) == -1);
    assert(cicfw_ui_menu(ui, items, 33) == -1);
    assert(cicfw_ui_selected(ui) == 1);
    send_key(ui, CICFW_KEY_CW, 0xffffffffu, 1);
    assert(cicfw_ui_selected(ui) == 2);
    send_key(ui, CICFW_KEY_CCW, 0xffffffffu, 1);
    assert(cicfw_ui_selected(ui) == 0);
    assert(send_key(ui, CICFW_KEY_PUSH, 1, 1) == CICFW_UI_ACTIVATE);
    assert(send_key(ui, CICFW_KEY_RIGHT, 1, 1) == CICFW_UI_TAB);
    assert(cicfw_ui_tab(ui) == 1);
    send_key(ui, CICFW_KEY_RIGHT, 1, 1);
    assert(cicfw_ui_tab(ui) == 1);
    assert(cicfw_ui_confirm(ui, "Confirm", "Continue?") == 0);
    assert(cicfw_ui_dialog_open(ui));
    send_key(ui, CICFW_KEY_CCW, 0, 1);
    send_key(ui, CICFW_KEY_LEFT, 1, 0);
    assert(send_key(ui, CICFW_KEY_PUSH, 1, 1) == CICFW_UI_CANCEL);
    assert(!cicfw_ui_dialog_open(ui));
    cicfw_ui_confirm(ui, "Confirm", "Continue?");
    send_key(ui, CICFW_KEY_LEFT, 1, 1);
    assert(send_key(ui, CICFW_KEY_PUSH, 1, 1) == CICFW_UI_CONFIRM);
    cicfw_ui_set_secondary(ui, 1);
    cicfw_ui_confirm(ui, "Confirm", "Continue?");
    assert(send_key(ui, CICFW_KEY_BACK, 1, 1) == CICFW_UI_CANCEL);
    assert(send_key(ui, CICFW_KEY_BACK, 1, 1) == CICFW_UI_BACK);
    assert(send_key(ui, CICFW_KEY_BACK, 1, 1) == CICFW_UI_EXIT);
    assert(cicfw_ui_menu(ui, NULL, 0) == 0);
    assert(cicfw_ui_selected(ui) == 0);
    assert(send_key(ui, CICFW_KEY_PUSH, 1, 1) == CICFW_UI_NONE);
    card = cicfw_ui_card(ui, "Speed", "88", "km/h", 0);
    assert(card && contains(card, "Unavailable") && !contains(card, "88"));
    cicfw_ui_card_set(card, "99", "km/h", 1);
    assert(contains(card, "99"));
    gauge = cicfw_ui_gauge(ui, "Pressure", 0, 100);
    assert(gauge && contains(gauge, "Unavailable"));
    assert(cicfw_ui_gauge(ui, "Invalid", 100, 100) == NULL);
    assert(cicfw_ui_gauge(ui, "Invalid", 100, 0) == NULL);
    {
        lv_obj_t *wide = cicfw_ui_gauge(ui, "Wide range", 0, 1000000000);
        lv_meter_t *meter;
        lv_meter_indicator_t *needle;
        assert(wide);
        cicfw_ui_gauge_set(wide, 500000000, 1);
        assert(contains(wide, "500000000"));
        meter = (lv_meter_t *)lv_obj_get_child(wide, 1);
        needle = (lv_meter_indicator_t *)_lv_ll_get_head(&meter->indicator_ll);
        assert(lv_map(needle->end_value, needle->scale->min, needle->scale->max, 150, 390) == 270);
        lv_obj_del(wide);
    }
    cicfw_ui_gauge_set(gauge, 42, 1);
    assert(contains(gauge, "42"));
    cicfw_ui_gauge_set(gauge, 999, 1);
    assert(contains(gauge, "100"));
    cicfw_ui_gauge_set(gauge, 0, 0);
    assert(contains(gauge, "Unavailable"));
    cicfw_ui_status(ui, "Ready");
    assert(contains(cicfw_ui_screen(ui), "Ready"));
    lv_obj_update_layout(cicfw_ui_screen(ui));
    content = cicfw_ui_content(ui);
    assert(lv_obj_get_width(cicfw_ui_screen(ui)) == width);
    assert(lv_obj_get_width(content) > width / 2);
    assert(lv_obj_get_height(content) > 250);
    lv_scr_load(cicfw_ui_screen(ui));
    cicfw_ui_destroy(ui);
    assert(lv_scr_act() == previous);
}
int main(void)
{
    lv_disp_draw_buf_t draw;
    lv_disp_drv_t driver;
    static lv_color_t pixels[1280 * 8];
    lv_init();
    lv_disp_draw_buf_init(&draw, pixels, NULL, 1280 * 8);
    lv_disp_drv_init(&driver);
    driver.hor_res = 1280; driver.ver_res = 480; driver.draw_buf = &draw;
    lv_disp_drv_register(&driver);
    check_size(800); check_size(1280);
    puts("UI navigation, components and layout OK");
    return 0;
}
