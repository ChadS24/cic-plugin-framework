/* Link this executable with ui.c and the real shared LVGL. Its local contract
 * symbol simulates a mismatched deployed engine before any UI allocation. */
#include "cicfw/ui.h"
#include <assert.h>
#include <stdio.h>
const char *cicfw_lvgl_contract(void) { return "incompatible-engine"; }
int main(void)
{
    /* No lv_init/display: mismatch must be rejected before LVGL object access. */
    assert(cicfw_ui_create(800, 480, "Mismatch") == NULL);
    puts("UI rejects incompatible LVGL before allocating objects");
    return 0;
}
