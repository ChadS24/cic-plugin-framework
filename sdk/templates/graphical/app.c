#include "app.h"
#include <stdio.h>
static CicFwUi *screen;
static lv_obj_t *value_card, *speed_gauge;
static uint32_t clock_ms;
int app_init(CicFwUi *ui)
{
    static const char *items[] = {"Open detail", "Confirm action", "Unavailable value"};
    static const char *tabs[] = {"Overview", "Demo data"};
    screen = ui;
    cicfw_ui_status(ui, "Local demonstration data");
    if (cicfw_ui_menu(ui, items, 3) || cicfw_ui_tabs(ui, tabs, 2)) return -1;
    value_card = cicfw_ui_card(ui, "Demo value", "42", "units", 1);
    speed_gauge = cicfw_ui_gauge(ui, "Demo level", 0, 100);
    if (!value_card || !speed_gauge) return -1;
    cicfw_ui_gauge_set(speed_gauge, 42, 1);
    return 0;
}
int app_key(const CicFwKeyEventV1 *key)
{
    (void)key;
    return 0;
}
void app_action(int action)
{
    if (action == CICFW_UI_ACTIVATE) {
        unsigned selected = cicfw_ui_selected(screen);
        if (selected == 0) {
            cicfw_ui_set_secondary(screen, 1);
            cicfw_ui_status(screen, "Detail view; BACK returns");
        } else if (selected == 1) {
            cicfw_ui_confirm(screen, "Demo confirmation", "Apply this local demo action?");
        } else {
            cicfw_ui_card_set(value_card, "", "units", 0);
            cicfw_ui_gauge_set(speed_gauge, 0, 0);
        }
    } else if (action == CICFW_UI_CONFIRM) {
        cicfw_ui_status(screen, "Demo action confirmed");
    } else if (action == CICFW_UI_CANCEL || action == CICFW_UI_BACK) {
        cicfw_ui_status(screen, "Local demonstration data");
    } else if (action == CICFW_UI_TAB) {
        cicfw_ui_status(screen, cicfw_ui_tab(screen) ? "Second demo tab" : "Overview");
    }
}
void app_tick(uint32_t elapsed_ms)
{
    char value[16];
    clock_ms += elapsed_ms;
    if (clock_ms >= 1000) {
        clock_ms = 0;
        sprintf(value, "%u", 42u);
        if (cicfw_ui_selected(screen) != 2) cicfw_ui_card_set(value_card, value, "units", 1);
    }
}
void app_shutdown(void) { screen = 0; value_card = 0; speed_gauge = 0; }
