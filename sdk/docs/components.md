# CFW components and recipes

The authority is [cicfw/ui.h](../include/cicfw/ui.h). The compilable example is in
[templates/graphical/app.c](../templates/graphical/app.c), with its declarations in
[app.h](../templates/graphical/app.h). Generate a project and run preview to
test these recipes together. The following fragments run inside the
renderer callbacks; they are not another `main` nor do they create a second context.

## Context and frame

The infrastructure creates `CicFwUi` through `cicfw_ui_create(width, height, title)`
and hands it to `app_init(CicFwUi *ui)`. Do not create or destroy that context from
the application: the renderer controls its lifetime. Get the screen with
`cicfw_ui_screen(ui)` and the content container with `cicfw_ui_content(ui)` if
you need additional LVGL objects. Keep those objects inside the renderer.
The returned objects belong to the UI and are destroyed with it. The context
requires LVGL initialized and a registered display; the template takes care of that.

```c
cicfw_ui_status(ui, "Datos de demostracion");
```

## List and tabs

```c
static const char * const items[] = { "Resumen", "Detalle", "Salir" };
static const char * const tabs[] = { "Actual", "Historico" };
cicfw_ui_menu(ui, items, 3);
cicfw_ui_tabs(ui, tabs, 2);
```

Menu and tabs support up to 32 entries, copy the texts and reset their
selection when entries are replaced. They return 0 on success and -1 with invalid
arguments: check that result, as the compiled template does.
Use `cicfw_ui_selected(ui)` when receiving `CICFW_UI_ACTIVATE` and
`cicfw_ui_tab(ui)` when receiving `CICFW_UI_TAB`. The selection is clamped to the
ends, without wrapping. An empty list returns selection 0 and activates nothing.
Do not interpret that 0 as an existing row. Rotation moves the selection;
left/right allows the tab navigation defined by the library.

## Card and missing data

```c
lv_obj_t *card;
card = cicfw_ui_card(ui, "Temperatura", "82", "C", 1);
cicfw_ui_card_set(card, "83", "C", 1);
cicfw_ui_card_set(card, "", "C", 0);
```

`valid=0` expresses missing, expired or unavailable data. Do not turn an invalid
reading into zero. Keep the pointer only for the lifetime of the UI context.

## Gauge

```c
lv_obj_t *gauge;
gauge = cicfw_ui_gauge(ui, "Nivel", 0, 100);
cicfw_ui_gauge_set(gauge, 65, 1);
cicfw_ui_gauge_set(gauge, 0, 0);
```

Define a range with minimum less than maximum and use consistent units in the
data. Update the gauge from `app_tick`, when applying a new snapshot;
no worker should call this API.

## Confirmation and secondary view

```c
cicfw_ui_confirm(ui, "Confirmar", "Aplicar el cambio local?");
```

Creating the dialog returns 0 on success or -1 on failure, and replaces a previous
modal. Check the result before assuming it is open.
The dialog starts on Cancelar. Rotation/left/right choose and PUSH returns
`CICFW_UI_CONFIRM` or `CICFW_UI_CANCEL`. Run the action only after CONFIRM.
`cicfw_ui_dialog_open(ui)` queries its state. BACK cancels it before closing
a secondary view or requesting exit.

Mark a secondary view with `cicfw_ui_set_secondary(ui, 1)`. The common navigation
returns `CICFW_UI_BACK` on closing it; then restore the main content
in `app_action`. With no dialog or secondary view, BACK returns
`CICFW_UI_EXIT`, which the exit infrastructure handles.

## Application contract

```c
int app_init(CicFwUi *ui);
int app_key(const CicFwKeyEventV1 *key);
void app_action(int action);
void app_tick(uint32_t elapsed_ms);
void app_shutdown(void);
```

`app_key` returns 1 if it consumes a specific key and 0 for common navigation.
BACK always goes to the common navigation. Do not call `cicfw_ui_key` again
from `app_key`: the renderer already dispatches the event. `app_action` receives
common actions; `CICFW_UI_NONE` indicates there is no action. `app_tick` updates data without
blocking. Release your own resources in `app_shutdown` before the UI is destroyed.

The library publishes `cicfw_ui_contract()` and the contract
`CICFW_UI_CONTRACT` (`"cfw-ui-1:" CICFW_LVGL_CONTRACT`). Check LVGL before
creating objects. A contract failure requires a compatible SDK/runtime set;
it is not solved by removing the check.
