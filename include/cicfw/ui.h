/* Renderer-only API. All calls run on the renderer's LVGL thread.
 * Objects returned here are owned by the UI and destroyed with it. */
#ifndef CICFW_UI_H
#define CICFW_UI_H
#include "cicfw/module.h"
#include "cicfw/lvgl.h"
#include <lvgl/lvgl.h>
#define CICFW_UI_CONTRACT "cfw-ui-1:" CICFW_LVGL_CONTRACT
#ifdef __cplusplus
extern "C" {
#endif
typedef struct CicFwUi CicFwUi;
enum {
    CICFW_UI_NONE = 0, CICFW_UI_ACTIVATE = 1, CICFW_UI_TAB = 2,
    CICFW_UI_CONFIRM = 3, CICFW_UI_CANCEL = 4, CICFW_UI_EXIT = 5,
    CICFW_UI_BACK = 6
};
const char *cicfw_ui_contract(void);
/* Requires lv_init and a registered display. Returns NULL on contract mismatch
 * or unsupported geometry (800x480 and 1280x480). Does not load the screen. */
CicFwUi *cicfw_ui_create(int width, int height, const char *title);
void cicfw_ui_destroy(CicFwUi *ui);
lv_obj_t *cicfw_ui_screen(CicFwUi *ui);
lv_obj_t *cicfw_ui_content(CicFwUi *ui);
void cicfw_ui_status(CicFwUi *ui, const char *text);
/* Menu/tabs replace previous entries and reset selection. Strings are copied.
 * Return 0 on success, -1 for invalid arguments. Maximum 32 entries. */
int cicfw_ui_menu(CicFwUi *ui, const char * const *items, unsigned count);
unsigned cicfw_ui_selected(const CicFwUi *ui);
int cicfw_ui_tabs(CicFwUi *ui, const char * const *labels, unsigned count);
unsigned cicfw_ui_tab(const CicFwUi *ui);
lv_obj_t *cicfw_ui_card(CicFwUi *ui, const char *title, const char *value, const char *unit, int valid);
void cicfw_ui_card_set(lv_obj_t *card, const char *value, const char *unit, int valid);
lv_obj_t *cicfw_ui_gauge(CicFwUi *ui, const char *title, int minimum, int maximum);
void cicfw_ui_gauge_set(lv_obj_t *gauge, int value, int valid);
/* Replaces an existing modal, starts on Cancel. Returns 0 or -1. */
int cicfw_ui_confirm(CicFwUi *ui, const char *title, const char *message);
int cicfw_ui_dialog_open(const CicFwUi *ui);
void cicfw_ui_set_secondary(CicFwUi *ui, int active);
/* Releases/zero rotation are ignored. Rotation clamps to 32 steps and ends.
 * BACK: cancel modal, close secondary (BACK), then request EXIT. */
int cicfw_ui_key(CicFwUi *ui, const CicFwKeyEventV1 *key);
#ifdef __cplusplus
}
#endif
#endif
