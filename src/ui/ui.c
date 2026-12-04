#include "cicfw/ui.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

struct CicFwUi {
    lv_obj_t *screen, *previous_screen, *status, *menu, *tabs, *content, *modal;
    lv_obj_t *choices[2];
    unsigned selected, tab, count, tab_count, choice;
    int secondary, width;
};
typedef struct Gauge {
    lv_obj_t *meter, *label;
    lv_meter_indicator_t *needle;
    int minimum, maximum;
} Gauge;

static lv_color_t color(unsigned value) { return lv_color_hex(value); }
static void panel(lv_obj_t *obj)
{
    lv_obj_set_style_bg_color(obj, color(0x182430), 0);
    lv_obj_set_style_bg_opa(obj, LV_OPA_COVER, 0);
    lv_obj_set_style_text_color(obj, color(0xf4f7fb), 0);
    lv_obj_set_style_border_width(obj, 0, 0);
    lv_obj_set_style_radius(obj, 8, 0);
    lv_obj_set_style_pad_all(obj, 12, 0);
}
static lv_obj_t *label(lv_obj_t *parent, const char *text)
{
    lv_obj_t *obj = lv_label_create(parent);
    lv_label_set_text(obj, text ? text : "");
    return obj;
}
static void focus(lv_obj_t *obj, int active)
{
    lv_obj_set_style_border_color(obj, color(0x53c7ff), 0);
    lv_obj_set_style_border_width(obj, active ? 3 : 0, 0);
    lv_obj_set_style_bg_color(obj, color(active ? 0x245d81 : 0x182430), 0);
    if(active) lv_obj_add_state(obj, LV_STATE_FOCUSED);
    else lv_obj_clear_state(obj, LV_STATE_FOCUSED);
}
static void highlight(lv_obj_t *parent, unsigned index)
{
    unsigned i;
    for(i = 0; i < lv_obj_get_child_cnt(parent); ++i)
        focus(lv_obj_get_child(parent, i), i == index);
    if(lv_obj_get_child_cnt(parent))
        lv_obj_scroll_to_view(lv_obj_get_child(parent, index), LV_ANIM_OFF);
}
const char *cicfw_ui_contract(void) { return CICFW_UI_CONTRACT; }
CicFwUi *cicfw_ui_create(int width, int height, const char *title)
{
    CicFwUi *ui;
    lv_obj_t *heading;
    const char *contract = cicfw_lvgl_contract();
    if(!contract || strcmp(contract, CICFW_LVGL_CONTRACT) ||
       (width != 800 && width != 1280) || height != 480 || !lv_disp_get_default()) return NULL;
    ui = (CicFwUi *)calloc(1, sizeof(*ui));
    if(!ui) return NULL;
    ui->width = width;
    ui->previous_screen = lv_scr_act();
    ui->screen = lv_obj_create(NULL);
    panel(ui->screen);
    lv_obj_set_size(ui->screen, width, height);
    lv_obj_set_style_pad_all(ui->screen, 0, 0);
    lv_obj_clear_flag(ui->screen, LV_OBJ_FLAG_SCROLLABLE);
    heading = label(ui->screen, title);
    lv_obj_set_pos(heading, 18, 8);
    lv_obj_set_width(heading, width - 36);
    lv_label_set_long_mode(heading, LV_LABEL_LONG_DOT);
    lv_obj_set_style_text_font(heading, &lv_font_montserrat_28, 0);
    ui->tabs = lv_obj_create(ui->screen); panel(ui->tabs);
    lv_obj_set_pos(ui->tabs, 12, 46); lv_obj_set_size(ui->tabs, width - 24, 52);
    lv_obj_set_style_pad_all(ui->tabs, 2, 0);
    lv_obj_set_flex_flow(ui->tabs, LV_FLEX_FLOW_ROW);
    ui->menu = lv_obj_create(ui->screen); panel(ui->menu);
    lv_obj_set_pos(ui->menu, 12, 106); lv_obj_set_size(ui->menu, width * 28 / 100, 328);
    lv_obj_set_flex_flow(ui->menu, LV_FLEX_FLOW_COLUMN);
    ui->content = lv_obj_create(ui->screen); panel(ui->content);
    lv_obj_set_pos(ui->content, width * 28 / 100 + 24, 106);
    lv_obj_set_size(ui->content, width - (width * 28 / 100 + 36), 328);
    lv_obj_set_style_pad_all(ui->content, 4, 0);
    lv_obj_set_flex_flow(ui->content, LV_FLEX_FLOW_ROW_WRAP);
    ui->status = label(ui->screen, "");
    lv_obj_set_pos(ui->status, 18, 447); lv_obj_set_width(ui->status, width - 36);
    lv_label_set_long_mode(ui->status, LV_LABEL_LONG_DOT);
    return ui;
}
void cicfw_ui_destroy(CicFwUi *ui)
{
    if(!ui) return;
    /* A loaded screen cannot be deleted without leaving a valid active screen. */
    if(lv_scr_act() == ui->screen) {
        if(ui->previous_screen && lv_obj_is_valid(ui->previous_screen)) lv_scr_load(ui->previous_screen);
        else lv_scr_load(lv_obj_create(NULL));
    }
    lv_obj_del(ui->screen); free(ui);
}
lv_obj_t *cicfw_ui_screen(CicFwUi *ui) { return ui ? ui->screen : NULL; }
lv_obj_t *cicfw_ui_content(CicFwUi *ui) { return ui ? ui->content : NULL; }
void cicfw_ui_status(CicFwUi *ui, const char *text) { if(ui) lv_label_set_text(ui->status, text ? text : ""); }
static int entries(lv_obj_t *parent, const char * const *items, unsigned count, int tabs)
{
    unsigned i;
    lv_obj_t *obj, *text;
    if(count > 32 || (count && !items)) return -1;
    for(i = 0; i < count; ++i) if(!items[i]) return -1;
    lv_obj_clean(parent);
    for(i = 0; i < count; ++i) {
        obj = lv_obj_create(parent); panel(obj);
        lv_obj_set_size(obj, tabs ? LV_SIZE_CONTENT : LV_PCT(100), tabs ? 44 : 52);
        lv_obj_set_style_pad_all(obj, 8, 0);
        lv_obj_clear_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
        text = label(obj, items[i]);
        if(!tabs) { lv_obj_set_width(text, LV_PCT(100)); lv_label_set_long_mode(text, LV_LABEL_LONG_DOT); }
    }
    highlight(parent, 0); return 0;
}
int cicfw_ui_menu(CicFwUi *ui, const char * const *items, unsigned count)
{
    if(!ui || entries(ui->menu, items, count, 0)) return -1;
    ui->count = count; ui->selected = 0; return 0;
}
unsigned cicfw_ui_selected(const CicFwUi *ui) { return ui ? ui->selected : 0; }
int cicfw_ui_tabs(CicFwUi *ui, const char * const *labels, unsigned count)
{
    if(!ui || entries(ui->tabs, labels, count, 1)) return -1;
    ui->tab_count = count; ui->tab = 0; return 0;
}
unsigned cicfw_ui_tab(const CicFwUi *ui) { return ui ? ui->tab : 0; }
static lv_obj_t *tile(CicFwUi *ui, const char *title, int height)
{
    lv_obj_t *obj = lv_obj_create(ui->content), *heading;
    panel(obj);
    lv_obj_set_size(obj, ui->width == 800 ? 240 : 270, height);
    lv_obj_clear_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
    heading = label(obj, title);
    lv_obj_set_width(heading, LV_PCT(100)); lv_label_set_long_mode(heading, LV_LABEL_LONG_DOT);
    return obj;
}
lv_obj_t *cicfw_ui_card(CicFwUi *ui, const char *title, const char *value, const char *unit, int valid)
{
    lv_obj_t *obj, *value_label;
    if(!ui) return NULL;
    obj = tile(ui, title, 130);
    value_label = label(obj, ""); lv_obj_set_pos(value_label, 0, 40);
    lv_obj_set_width(value_label, LV_PCT(100));
    lv_label_set_long_mode(value_label, LV_LABEL_LONG_WRAP);
    lv_obj_set_style_text_font(value_label, &lv_font_montserrat_28, 0);
    cicfw_ui_card_set(obj, value, unit, valid); return obj;
}
void cicfw_ui_card_set(lv_obj_t *card, const char *value, const char *unit, int valid)
{
    lv_obj_t *text;
    if(!card || lv_obj_get_child_cnt(card) != 2) return;
    text = lv_obj_get_child(card, 1);
    if(!valid || !value) lv_label_set_text(text, "Unavailable");
    else lv_label_set_text_fmt(text, "%s%s%s", value, unit && *unit ? " " : "", unit ? unit : "");
}
static void gauge_deleted(lv_event_t *event) { free(lv_event_get_user_data(event)); }
lv_obj_t *cicfw_ui_gauge(CicFwUi *ui, const char *title, int minimum, int maximum)
{
    Gauge *g;
    lv_obj_t *obj;
    lv_meter_scale_t *scale;
    if(!ui || minimum >= maximum || (double)maximum - minimum > 2147483647.0) return NULL;
    g = (Gauge *)calloc(1, sizeof(*g)); if(!g) return NULL;
    obj = tile(ui, title, 300);
    g->minimum = minimum; g->maximum = maximum;
    g->meter = lv_meter_create(obj); panel(g->meter);
    lv_obj_set_size(g->meter, 190, 190); lv_obj_align(g->meter, LV_ALIGN_TOP_MID, 0, 30);
    scale = lv_meter_add_scale(g->meter);
    lv_meter_set_scale_ticks(g->meter, scale, 11, 2, 8, color(0xa6b6c8));
    /* LVGL 8 maps angles/ticks with signed 32-bit products. Keep its display
     * range small; logical values and labels retain the caller's full range. */
    lv_meter_set_scale_range(g->meter, scale, 0, 1000, 240, 150);
    g->needle = lv_meter_add_needle_line(g->meter, scale, 4, color(0x53c7ff), -8);
    g->label = label(obj, "Unavailable"); lv_obj_align(g->label, LV_ALIGN_BOTTOM_MID, 0, 0);
    lv_obj_set_user_data(obj, g);
    lv_obj_add_event_cb(obj, gauge_deleted, LV_EVENT_DELETE, g);
    cicfw_ui_gauge_set(obj, 0, 0); return obj;
}
void cicfw_ui_gauge_set(lv_obj_t *gauge, int value, int valid)
{
    Gauge *g;
    if(!gauge) return;
    g = (Gauge *)lv_obj_get_user_data(gauge); if(!g) return;
    if(!valid) { g->needle->opa = LV_OPA_TRANSP; lv_label_set_text(g->label, "Unavailable"); }
    else {
        if(value < g->minimum) value = g->minimum;
        if(value > g->maximum) value = g->maximum;
        g->needle->opa = LV_OPA_COVER;
        lv_meter_set_indicator_value(g->meter, g->needle,
            (int)(((double)value - g->minimum) * 1000.0 / ((double)g->maximum - g->minimum)));
        lv_label_set_text_fmt(g->label, "%d", value);
    }
    lv_obj_invalidate(g->meter);
}
int cicfw_ui_confirm(CicFwUi *ui, const char *title, const char *message)
{
    lv_obj_t *box, *text;
    if(!ui) return -1;
    if(ui->modal) lv_obj_del(ui->modal);
    ui->modal = lv_obj_create(ui->screen); panel(ui->modal);
    lv_obj_set_size(ui->modal, ui->width, 480);
    lv_obj_set_style_bg_color(ui->modal, color(0x050c14), 0);
    lv_obj_set_style_bg_opa(ui->modal, LV_OPA_80, 0);
    lv_obj_clear_flag(ui->modal, LV_OBJ_FLAG_SCROLLABLE);
    box = lv_obj_create(ui->modal); panel(box);
    lv_obj_set_size(box, 560, 300); lv_obj_center(box);
    text = label(box, title); lv_obj_set_width(text, 530);
    lv_obj_set_style_text_font(text, &lv_font_montserrat_28, 0);
    text = label(box, message); lv_obj_set_pos(text, 0, 50); lv_obj_set_size(text, 530, 135);
    lv_label_set_long_mode(text, LV_LABEL_LONG_DOT);
    ui->choices[0] = lv_obj_create(box); panel(ui->choices[0]);
    lv_obj_set_pos(ui->choices[0], 15, 210); lv_obj_set_size(ui->choices[0], 230, 52);
    lv_obj_center(label(ui->choices[0], "Confirm"));
    ui->choices[1] = lv_obj_create(box); panel(ui->choices[1]);
    lv_obj_set_pos(ui->choices[1], 285, 210); lv_obj_set_size(ui->choices[1], 230, 52);
    lv_obj_center(label(ui->choices[1], "Cancel"));
    ui->choice = 1; focus(ui->choices[0], 0); focus(ui->choices[1], 1); return 0;
}
int cicfw_ui_dialog_open(const CicFwUi *ui) { return ui && ui->modal; }
void cicfw_ui_set_secondary(CicFwUi *ui, int active) { if(ui) ui->secondary = !!active; }
static unsigned move(unsigned index, unsigned count, unsigned steps, int forward)
{
    if(!count) return 0;
    if(forward) return steps >= count - index ? count - 1 : index + steps;
    return steps > index ? 0 : index - steps;
}
int cicfw_ui_key(CicFwUi *ui, const CicFwKeyEventV1 *key)
{
    unsigned steps, before;
    int forward, rotation, action;
    if(!ui || !key || key->struct_size < sizeof(*key) || !key->pressed) return CICFW_UI_NONE;
    rotation = key->key == CICFW_KEY_CW || key->key == CICFW_KEY_CCW;
    steps = rotation ? key->steps : 1;
    if(!steps) return CICFW_UI_NONE;
    if(steps > 32) steps = 32;
    forward = key->key == CICFW_KEY_CW || key->key == CICFW_KEY_DOWN || key->key == CICFW_KEY_RIGHT;
    if(key->key == CICFW_KEY_BACK) {
        if(ui->modal) { lv_obj_del(ui->modal); ui->modal = NULL; return CICFW_UI_CANCEL; }
        if(ui->secondary) { ui->secondary = 0; return CICFW_UI_BACK; }
        return CICFW_UI_EXIT;
    }
    if(ui->modal) {
        if(key->key == CICFW_KEY_PUSH) {
            action = ui->choice ? CICFW_UI_CANCEL : CICFW_UI_CONFIRM;
            lv_obj_del(ui->modal); ui->modal = NULL; return action;
        }
        if(rotation || key->key == CICFW_KEY_LEFT || key->key == CICFW_KEY_RIGHT ||
           key->key == CICFW_KEY_UP || key->key == CICFW_KEY_DOWN) {
            ui->choice = move(ui->choice, 2, steps, forward);
            focus(ui->choices[0], ui->choice == 0); focus(ui->choices[1], ui->choice == 1);
        }
        return CICFW_UI_NONE;
    }
    if(key->key == CICFW_KEY_PUSH) return ui->count ? CICFW_UI_ACTIVATE : CICFW_UI_NONE;
    if(key->key == CICFW_KEY_LEFT || key->key == CICFW_KEY_RIGHT) {
        before = ui->tab; ui->tab = move(ui->tab, ui->tab_count, steps, forward);
        highlight(ui->tabs, ui->tab); return before != ui->tab ? CICFW_UI_TAB : CICFW_UI_NONE;
    }
    if(rotation || key->key == CICFW_KEY_UP || key->key == CICFW_KEY_DOWN) {
        ui->selected = move(ui->selected, ui->count, steps, forward); highlight(ui->menu, ui->selected);
    }
    return CICFW_UI_NONE;
}
