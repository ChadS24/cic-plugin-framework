/* Shared LVGL belongs in renderer processes, never in HmiMain.
 * Include <lvgl/lvgl.h> for widgets; this header is safe for the native adapter. */
#ifndef CICFW_LVGL_H
#define CICFW_LVGL_H
#include "cicfw/lvgl_config.h"
#ifndef CICFW_LVGL_LIBRARY
#define CICFW_LVGL_LIBRARY "/mnt/hbdebug/cicfw/libcicfw-lvgl8.so.1"
#endif
#ifdef __cplusplus
extern "C" {
#endif
const char *cicfw_lvgl_contract(void);
#ifdef __cplusplus
}
#endif
#endif
