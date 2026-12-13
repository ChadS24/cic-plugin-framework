# CFW 0.8.5 BMW screens

> **Branch feature/native-hmi.** The [direct entries guide](hmi-routes.md) describes the variant without Apps. Mentions of Apps correspond to the standard package or to earlier tests. In the current lab CFS starts loading in the background and plugins are managed from Ajustes CFW (CFW Settings).

Version [1512d58](https://github.com/josemalm32/cic-plugin-framework/commit/1512d586138ce329c145ba8294c77f9f5fe0ea59) lets the active module publish a shared BMW screen. The firmware interprets a fixed XML structure. The modules change the values at runtime. The research into [an independent description per module](abi/hmi-plugin-resources.md) continues.

## Which interface to choose

| Need | Implementation | Limit |
|---|---|---|
| A plugin's menu | State 10, `rows` and `select` | One-column list and status label |
| BMW screen with additional controls | State 30, `hmi_page` | Fixed order, number of controls and icons |
| Own full-screen drawing | State 20, `enter_fullscreen` and [renderer](sdk/gfx-input.md) | The renderer handles drawing and overlay recovery |
| One BMW entry per application | Investigation of the local manager | No independent registration API in this build |

The demo simulates a player. It does not open an audio stream, control Spotify or register a media source. The page can be used without CAN traffic. The presence of reserved data models does not prove that the car delivers data.

## From loading to the first button

1. HmiMain reads the [manifest](../packaging/flash/CFW.manifest) and the [XML](../packaging/flash/CFW.xml). The `cf_create` factory in [bootstrap.cpp](../src/bootstrap/bootstrap.cpp) builds a single `bmw::PluginApp` with the dependencies and parameters received from BMW. It keeps the action and focus handlers.
2. The [loader](../src/bootstrap/loader.c) obtains `cicfw_runtime_query` from the HDD by opening or deferred loading. The runtime resolves the BMW symbols, prepares the catalog and receives the capabilities. Autostart waits for that negotiation. See [loading states](sdk/contracts.md).
3. [modules.c](../src/runtime/modules.c) loads the module, validates `cicfw_module_query` and gives it a host with per-module context. `init` prepares its state. `rows` generates the list and the runtime adds Volver (Back). The libraries stay loaded until the process ends.
4. A selection in the list arrives through 111. [runtime.c](../src/runtime/runtime.c) extracts the row and calls `select`. The module prepares `CicFwHmiPageV1` and calls `hmi_page`. The adapter publishes the boolean and the seven texts. On opening, the active module is reserved in `g_full`, `g_native_page` is set and event 32 is deferred until the mutex is released. This allows focus reentry.
5. An action 113–117 arrives at `event`. The module interprets the ID, modifies its state and republishes the complete page. Since it is already open, the models are updated without navigating again. `render` obtains the rows again. Model 103 is common to both lists.
6. Volver in the list or `hmi_page(ctx, NULL)` requests event 24. On regaining Apps focus, `rt_open` notifies visibility 0, releases the screen and delivers `CICFW_MOD_EV_FOCUS` with ID 1. The demo returns to its menu. The order of focus and physical Back in the CIC remains to be checked. `g_entering` allows ignoring a transient opening during entry.

## XML inventory

| State or component | ID | Model | Action or event |
|---|---:|---|---|
| Apps | 10 | fixed title | entry focus to the runtime |
| Apps list / label | 14 / 12 | 103 / 102 | 111 / no action |
| Terminal | 20 | property 26 with value `2,0,8` | 112, event 23 → action 21 |
| Page with bar | 30 | 150 title | event 32 → action 31 |
| Label / separator | 33 / 34 | 151 / none | no action |
| Button | 35 | 152 | 113 `CICFW_HMI_BUTTON` |
| Option | 36 | 157 boolean and 153 text | 114 `CICFW_HMI_RADIO` |
| Page list | 37 | 103 | 111 → `select` |
| Tool 1 | 38 | 158 icon 56992 and 154 help | 115 `CICFW_HMI_TOOL1` |
| Tool 2 | 39 | 159 icon 57350 and 155 help | 116 `CICFW_HMI_TOOL2` |
| Tool 3 | 40 | 160 icon 56991 and 156 help | 117 `CICFW_HMI_TOOL3` |
| Return to Apps | 10 | — | event 24 → action 22 |

101 and 110 remain reserved without a visible button in this version. Models 230–243 and their types are in [reserved.h](../src/bootstrap/reserved.h). The icons are preinstalled PIM references. The appearance and the visual correspondence with previous, pause and next are pending.

## A plugin's contract

Distinguish framework ABI 4, module ABI 1 and delivery version 0.8.5. `min_framework=4` on its own also accepts 0.8.4. The extension is at the end of [CicFwHostV1](../include/cicfw/module.h). Check the size first, then the pointer and the capability bit. Offer the normal menu if support is missing. The demo keeps `min_framework=2` thanks to this check.

```c
#include <stddef.h>
#include "cicfw/module.h"

int mostrar_pista(const CicFwHostV1 *h, const char *titulo, int pausa)
{
    CicFwHmiPageV1 p = {0};
    if (!h || h->struct_size < offsetof(CicFwHostV1, hmi_page)
                              + sizeof h->hmi_page ||
        !h->hmi_page || !(h->capabilities & CICFW_HOST_CAP_HMI_PAGE))
        return -1;
    p.title = "Musica";
    p.label = titulo;
    p.button = pausa ? "Reproducir" : "Pausa";
    p.radio = "Repetir";
    p.checked = 0;
    p.tooltip[0] = "Anterior";
    p.tooltip[1] = p.button;
    p.tooltip[2] = "Siguiente";
    return h->hmi_page(h->ctx, &p);
}
```

- Invoke from `select` or `event` of type `CICFW_MOD_EV_ACTION` on the HMI thread. The context is the one received from the host. `init`, `rows`, timers and workers are outside the contract. `refresh` repaints the list, without resending the page fields. An autonomous periodic progress would require additional work.
- The UTF-8 texts are borrowed during the call. Each publication replaces all the fields. `NULL` in a string empties it. [cic_hmi.c](../src/runtime/cic_hmi.c) uses a buffer of 96 UTF-16 units including the terminator and conversion limited to the BMP. Rows allow 64 bytes including the terminator, up to 32 module rows. Always respect the maximum received.
- `0` indicates request sent. `-1` can indicate missing capability, wrong turn, inactive module, another screen busy, return without a page or failure of the boolean adapter. Bit 4 is announced from the bootstrap when registering the entry through maps. The availability of `updateModel(unsigned,bool)` is checked separately on publishing.
- When changing page, return `CICFW_SEL_STAY` and adapt `rows` to the new context. The selection option requires the module to update `checked`. To go back through an action, pass `NULL` as the page. Avoid requesting full screen simultaneously.
- Slow operations go outside HmiMain. The contract for registration and child processes is in the [SDK](sdk/contracts.md). Do not keep a Parcel passed to a callback.

See the [complete demo](../examples/native-demo/native_demo.c), [test with simulated host](../tests/host/test_modules.c) and [validation procedure](hmi-validation.md).


See [the native components and their variants](cic-components.md) and [the guide to preinstalled icons](cic-resources.md).
