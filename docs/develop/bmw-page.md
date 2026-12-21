# BMW HMI page (`hmi_page`)

A native module can publish one shared BMW screen: a title, a label, a button, a radio option, three tool
icons with help texts and a list. The firmware interprets a fixed XML structure (state 30 in `CFW.xml`); the
module only changes the values at runtime. Added in 0.8.5 without changing the ABI number.

## Which interface to choose

| Need | Use | Limit |
|---|---|---|
| A plugin menu | state 10: `rows` and `select` | one-column list and a status label |
| BMW screen with extra controls | state 30: `hmi_page` | fixed order, number of controls and icons |
| Own full-screen drawing | state 20: `enter_fullscreen` and a [renderer](graphics-input.md) | the renderer draws and recovers its overlay |
| One BMW entry per app | [per-plugin entries](menu-entries.md) | up to sixteen, generated from the installed apps |

The demo simulates a music player: it opens no audio stream and registers no media source. The page works without
CAN traffic.

<p align="center"><img src="../images/native-player.png" width="70%" alt="Native BMW player page built with CFW"></p>

*Native player page built with `hmi_page` (simulated tracks).*

## Calling it

`CicFwHmiPageV1` lends the strings for the duration of the call. `NULL` empties a field; passing `NULL` as the page
returns to the module list.

```c
#include <stddef.h>
#include "cicfw/module.h"

int show_track(const CicFwHostV1 *h, const char *title, int paused)
{
    CicFwHmiPageV1 p = {0};
    if (!h || h->struct_size < offsetof(CicFwHostV1, hmi_page) + sizeof h->hmi_page ||
        !h->hmi_page || !(h->capabilities & CICFW_HOST_CAP_HMI_PAGE))
        return -1;                                    /* fall back to the normal menu */
    p.title = "Music";
    p.label = title;
    p.button = paused ? "Play" : "Pause";
    p.radio = "Repeat";
    p.checked = 0;
    p.tooltip[0] = "Previous";
    p.tooltip[1] = p.button;
    p.tooltip[2] = "Next";
    return h->hmi_page(h->ctx, &p);
}
```

Rules:

- Call from `select` or from `event` of type `CICFW_MOD_EV_ACTION`, on the HMI thread, with the context received from the host.
  `init`, `rows`, timers and workers are outside the contract.
- Check `struct_size` with `offsetof`, then the pointer, then `CICFW_HOST_CAP_HMI_PAGE` (bit 4). Offer the normal menu when
  support is missing; the demo keeps `min_framework=2` this way. `min_framework=4` alone also accepts 0.8.4.
- Each publication replaces all fields. The first call opens page 30, later calls update the models without navigating again.
- Text limits: 95 UTF-16 units per text (96 with the terminator, BMP only, other characters replaced). List rows allow 64 bytes
  including the terminator, up to 32 rows. Always respect the maximum received.
- `0` means sent, `-1` is a local rejection: missing capability, wrong turn, inactive module, another screen busy, return without a
  page, or failure of the boolean adapter. `updateModel(unsigned, bool)` availability is checked on publish.
- When changing page return `CICFW_SEL_STAY` and adapt `rows`. The radio option needs the module to update `checked` itself. To go
  back from an action pass `NULL`. Do not request fullscreen at the same time.
- Slow work goes outside HmiMain. Do not keep a Parcel passed to a callback.

## Actions and ids

| Control | Id | Action constant |
|---|---:|---|
| Label / separator | 33 / 34 | none |
| Button | 35 | `CICFW_HMI_BUTTON` (113) |
| Radio option | 36 | `CICFW_HMI_RADIO` (114) |
| Page list | 37 | 111 to `select` |
| Tool 1 / 2 / 3 | 38 / 39 / 40 | `CICFW_HMI_TOOL1..3` (115, 116, 117) |
| Return | 10 | event 24 to action 22 |

Models: title 150, label 151, button 152, option text 153 and boolean 157, helps 154 to 156, tool icons 158 to 160 (PIM
references 56992, 57350, 56991). Models 230 to 243 are the data requests. Full table in
[`reserved.h`](../../src/bootstrap/reserved.h). The XML reserves the structure of `toolbarHmiState`, separator and controls.
`PluginApp` exposes `updateModel` for `BasicString`, `DataTableBase` and `bool` only; no public control constructor at runtime was
found. HmiMain also contains image, gauge, input, checkbox, chart and locationInput components; they are not exposed yet.

## Flow from a press to the page

1. A selection in the list arrives through action 111; the runtime extracts the row and calls `select`.
2. The module fills `CicFwHmiPageV1` and calls `hmi_page`. The adapter publishes the boolean and the seven texts.
3. On the first call the active module is reserved in the runtime, `g_native_page` is set and event 32 (navigate) is deferred until
   the mutex is released, so focus can re-enter.
4. An action 113 to 117 arrives at `event`. The module changes its state and republishes the full page.
5. `« Volver` in the list, or `hmi_page(ctx, NULL)`, requests event 24. When the CFW state regains focus the runtime sends
   visibility 0, releases the screen and delivers `CICFW_MOD_EV_FOCUS` with id 1 so the module returns to its menu.

Complete example: [`native_demo.c`](../../examples/native-demo/native_demo.c). Components and variants available in the firmware:
[cic-components](../research/cic-components.md) and the icon guide [cic-resources](../research/cic-resources.md).
