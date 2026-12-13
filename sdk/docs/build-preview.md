# Build, tests and preview

Use the SDK pinned by the project. `SDK` and `PROJECT` represent the paths you
chose when [creating the project](quickstart.md); quote them if they have spaces.

```text
python SDK/cfw.py check --project PROJECT --target host
python SDK/cfw.py preview --project PROJECT
python SDK/cfw.py check --project PROJECT --target sh4
python SDK/cfw.py build --project PROJECT --target sh4
python SDK/cfw.py package --project PROJECT
```

`check` validates integrity, project and tools for the chosen target. The SDK is
located from the script; running it from another directory does not select another
SDK. Do not change `sdk.lock.json` nor regenerate hashes to hide a discrepancy.
Use an intact and compatible SDK, or explicitly agree on its update.

## Host and preview

`preview` runs the real interface against the host libraries and produces screenshots
at 800×480 and 1280×480 with a reproducible input sequence. It does not need an
interactive window. Inspect both screenshots: legible texts, values and units
without overlapping, visible selection/focus and the dialog within the screen. A correct
screenshot does not by itself prove the behavior of BACK or recovery.

Keep the results of this matrix and add app-specific cases:

| Case | Expected result |
|---|---|
| Rotation/PUSH | Visible selection; activation of the expected row |
| Empty list and ends | No fictitious activation nor out-of-range selection |
| Release and 0-step rotation | No action |
| Event with many steps | Bounded work, no blocking |
| Left/right | Correct tab or modal selection |
| Open confirmation | Initial focus on Cancelar |
| PUSH on each option | CONFIRM/CANCEL with different effects |
| BACK with modal | Cancels; does not exit the app |
| BACK with secondary view | Returns to the main content |
| BACK on main | Requests exit to the app's entry (Apps up to CFW 0.8.5) |
| Invalid/expired data | Explicit absence, without appearing as a measured zero |

The compiled example is in [app.c](../templates/graphical/app.c). Library cases
that your screen does not expose must be verified with a specific host
test; do not claim to have tested them just because a preview exists.

## SH4 and validation limits

Set `QNX_HOST` and `QNX_TARGET` for QNX 6.3 SH4. The build compiles the plugin
sources; it does not recompile LVGL nor require private sources. It must link
against the coherent set of SDK headers and libraries.

`package` verifies the binaries and contracts before issuing the delivery. Review
SH4 little-endian architecture, dependencies and RPATH `/mnt/hbdebug/cicfw`.
Only the renderer depends on UI/LVGL; module and recoverer keep their independence.
The UI SONAME is `libcicfw-ui.so.1`. On Linux the SDK contains the host shared
library; Windows uses `cicfw-ui.dll` and `libcicfw-ui.dll.a`.

Before declaring an infrastructure modification complete, also rehearse
focus loss/return during startup/shutdown and renderer death, including
recovery without UI/LVGL. Describe the environment and method used; if you cannot
run that test with the available SDK, record it as pending.

The delivery states commands run, result, paths of screenshots/ZIP/receipt and
limitations. Separate **host**, **SH4 build**, **emulator** and **vehicle**. Mark
a level only if you have evidence of that execution; building SH4 is not equivalent to
running the plugin on QNX or in the car.
