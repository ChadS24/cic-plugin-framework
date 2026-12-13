# CFW plugins: format, catalog and installation from USB

> **CFW 0.8.6:** the Apps container is gone. Plugins are managed from **Ajustes > Ajustes CFW** and each plugin gets its own entry in the BMW section named by `menu=` (see [Menu](#menu-cfw-086) and [hmi-routes](hmi-routes.md#normal-usb-package-cfw-086)). Mentions of Apps below describe 0.8.5 and earlier.

Status: specification v1 (2026-12-03). None of this is tested in a car.

## User decisions (2026-12-03)

- A minimal plugin declares id, name, version and, optionally, requirements.
- The runtime installs, updates and uninstalls from its own menu.
- USB: `/plugins` folder, one subfolder per plugin.
- Install if it does not exist; update if the version is **different** (no version
  ordering); uninstall from the menu (choose app → "Desinstalar" (Uninstall)).
- On update the previous version is deleted once the new one is active.
- Android Auto must be able to be a plugin with the same menu it has today.

## `plugin.ini` descriptor

Single-section INI. INI was chosen over JSON: the runtime is C without dependencies and lives
inside HmiMain; the INI parser is small and easy to bound.

```ini
[plugin]
id=lvgl-demo          ; required. [a-z0-9-], 1..31, equal to the folder name
name=Demo LVGL        ; required. Row text (ASCII/Latin-1), 1..31
version=1.0.0         ; required. Opaque text 1..15 [A-Za-z0-9._-]; only compared for equality
type=exec             ; optional. exec (default) | native
exec=run.sh 15        ; type=exec: command relative to the plugin folder
lib=module.so         ; type=native: library relative to the plugin folder
min_framework=1       ; optional. Minimum ABI of the CFW runtime (integer)
autostart=1           ; optional, native only. Load at power-on (0 by default)
menu=VehicleInformation ; optional (0.8.6). BMW section of the app's entry: Multimedia (default,
                      ; also for empty or Apps), VehicleInformation, Settings, Navigation, Radio,
                      ; Phone, OnlineServices, Addressbook. Unknown values = Multimedia
```

Rules: `key=value` lines; `;` or `#` start a comment; spaces around
key and value are trimmed; unknown keys are ignored (forward
compatibility); a missing or invalid required key makes the plugin **invalid** and not
installable. Maximum file size 2 KiB.

Requirements: only `min_framework` in v1. It is a minimum: a plugin with
`min_framework=1` keeps working with runtime 2, 3... If it is greater than the runtime
ABI, installing it is not offered from the USB, and if it is already installed (e.g. after
downgrading the framework) the Apps row shows `Nombre (requiere CFW N)` (Name (requires CFW N)), it is not
opened or autostarted and the label asks to update CFW.

Compatibility between versions: raise the framework (ABI 1 -> 2 -> ...) only to
add compatible things; updating CFW with the installer does not touch `apps/`. An
incompatible change to the native contract requires raising `CICFW_MODULE_ABI_MAJOR`: the old
natives stay in the list, but when opened the label says `requiere actualizar la
app` (requires updating the app). `exec` plugins do not depend on that ABI. Other requirements (CIC variant, space)
will be added as new keys when a real case exists.

## Types

| Type | Where it runs | What for | Risk |
|---|---|---|---|
| `exec` | own process launched by the runtime | LVGL demos, tools, services | isolated: if it dies, HmiMain keeps going |
| `native` | `.so` loaded in HmiMain by the runtime | apps that need menu, terminalUI, events or car data (AA) | a failure may restart the CIC; trusted plugins only |

The `native` module exports `cicfw_module_query` and returns `CicFwModuleV1`.
The V1 contract appears in framework ABI 2. ABI 3 adds graphics and
input, 4 centralizes logs and child processes. The BMW page arrived in 0.8.5
without changing the ABI number. See [compatibility](history.md) and check
the size and capabilities of the host before using extensions.

| Function | When |
|---|---|
| `init(host, &self)` | autostart or first opening (or after deleting it and reinstalling the same version) |
| `rows(self, rows, max)` | each repaint of its page; the runtime adds `« Volver` (« Back) |
| `select(self, fila)` | row pressed; `CICFW_SEL_BACK` returns to Apps |
| `event(self, kind, id, parcel)` | actions 112–117, normalized keys and visibility, data 230..243, `FOCUS` on returning from fullscreen |
| `shutdown(self)` | on deleting the plugin or closing the runtime |

Runtime services (`CicFwHostV1`): `refresh` (any thread), `enter_fullscreen`
/ `leave_fullscreen` (fires events 23 / 24; only from callbacks), `set_message`
(label, errors only), `log`, `parcel_bytes`, `dir` and `native_app`
(`bmw::PluginApp*`, for modules such as AA that talk to the BMW framework).

Rules: all calls to the module arrive on the HMI thread, never at the same time. The `.so`
is never unloaded (no `dlclose` in HmiMain): updating an already loaded native gives
`reinicio pendiente` (restart pending) until HmiMain is restarted. Example: `examples/native-demo`
(counter, fullscreen, keys); the build leaves it in
`out/pkg/usb/plugins/native-demo`. This way AA will keep its menu (Connect, Disconnect,
Zoom Mode, Switch Audio, Logging, "Screen: …") as module rows and its video in the
reserved terminalUI. Migrating AA is a separate job; `cic-aa-plugin` is not modified
from here.

## Autostart (`autostart=1`)

For services that must run without opening the menu (AA autoconnect). The bootstrap
creates a thread in factory that waits 10 s and uses `PluginApp::post` to request a runtime
load without `open` on the HMI thread; if the HDD is missing it retries every 5 s (up to 36 retries). After the first capabilities notice
from the bootstrap, even if it is zero, the runtime tries to open the native modules
compatible with `autostart=1`. Opening one that has already started again reuses the instance.
Without `post` the load depends on entering the menu (Apps up to 0.8.5; Ajustes CFW starts it in the background since 0.8.6).

Safeguards against a restart loop caused by a broken module:

- Empty file `cicfw-noautostart` at the USB root: autostart is skipped if the file is visible at `/fs/usb0` or `/fs/usb1` during the check. Manual opening remains available.
- `cicfw/autostart.fail` counts autostart boots that did not reach 2 min
  stable. With 2 in a row it is disabled; the Apps label warns about it. Installing,
  updating or deleting any plugin (`pkg.sh`) clears the count.
- It is a global counter. It does not identify which module failed. If the timer cannot be scheduled, the counter is removed to avoid an artificial lockout. Search for `autostart` in `framework.log` and correlate the ID with the plugin log.

Pending emulator/car: that `post` from its own thread works before
entering Apps, and what `enter_fullscreen` does if requested outside the Apps screen.

## Flash reserve for `native`

The flash XML is only read when HmiMain starts. To avoid reflashing when migrating AA,
`CFW.xml` reserves from now on (IDs from `reserved.h`):

| Element | ID | Use |
|---|---|---|
| `terminalUI` | 20 | fullscreen with iDrive input (property 26 = `2,0,8`, like AA) |
| `raAction` of the terminalUI | 112 | keys/rotation to the runtime (trampoline already registered) |
| `hmiAction` → 20 / → 10 | 21 / 22 | enter terminalUI / return to Apps |
| `actionEvent` | 23 / 24 | the runtime fires them with `triggerEvent` for 21 / 22 |
| Bar state / navigation action / event | 30 / 31 / 32 | [Shared page from 0.8.5](hmi-native.md) |
| Page actions | 113–117 | button, option and three tools |
| Page models | 150–160 | texts, boolean and icons |

## HDD layout

```text
/mnt/hbdebug/cicfw/
  runtime.so
  pkg.sh                     # installer (separate process)
  pkg.status                 # status of the last operation (written by pkg.sh)
  apps/<id>/active           # one line: active version
  apps/<id>/<version>/       # literal copy of /plugins/<id> from the USB
```

## Operations

They are run by `pkg.sh` in a separate process launched by the runtime; the HMI thread never
copies or deletes. One operation at a time (lock `pkg.lock`).

- **Install / update** `<id>`:
  1. Copy `USB/plugins/<id>` to `apps/<id>/<version>.tmp`.
  2. Rename to `apps/<id>/<version>`.
  3. Write `active.tmp` and rename it to `active`.
  4. Delete the other version folders of `<id>`.
  A cut before 3 leaves the previous version active; `.tmp` leftovers are deleted on the
  next operation on that id.
- **Uninstall** `<id>`: if it is `exec` and running, it is terminated first; delete
  `apps/<id>`. A loaded `native` receives `shutdown` and is not unloaded until HmiMain
  restarts; reinstalling another version shows `reinicio pendiente` when opening it.

`pkg.status`: one line `ok|error <op> <id> <detail>`; the runtime shows it on the
next update of the list.

USB: first `/fs/usb0/plugins`, then `/fs/usb1/plugins` (pending confirmation of real
mounts in the car).

## Menu (CFW 0.8.6)

| Where | Rows | On press |
|---|---|---|
| Ajustes > Ajustes CFW | `Instalar y gestionar apps` (Install and manage apps); `Reiniciar CIC (aplicar cambios)` only if a native is new or updated since boot | go to Manage / Restart |
| Gestionar (Manage) | `+ Nombre` for USB plugins not installed, then the installed ones (`• ` if the USB brings another version), `« Volver` | `+`: install; installed: Options |
| Opciones (Options) | `Abrir <nombre>` (Open), `Actualizar a <versión>` (only with another USB version), `Borrar <nombre>`, `« Volver` | open, update, delete; back to Manage |
| App entry (R00..R03, in its `menu=` section) | `Abrir <nombre>`; if not installed, `Instalar <nombre>` (Install) when the USB carries it, else `No instalada. Ver Ajustes CFW` (Not installed. See CFW Settings); `Operación en curso...` while installing | open (a `native` opens directly on focus); install from the entry |

Entries are created by the USB installer, not by `pkg.sh`: after installing a new app from Ajustes CFW, insert the CFW USB again to create its entry (the CIC reboots). Max. 4 entries; further apps, or a full flash, are opened from Options > Abrir.

## Menu up to 0.8.5 (a single list, runtime pages)

User design (2026-12-03). The flash Apps screen only has the list
and a message label (empty except on error; progress goes in the row `Operación en curso...` (Operation in progress...)); no buttons.

| Page | Rows | On press |
|---|---|---|
| Apps | one per installed app; `Reiniciar CIC (aplicar cambios)` (Restart CIC (apply changes)) only if there is a native that is new or updated since boot; at the end `Gestionar apps` (Manage apps) | app: open; Restart: confirmation; `Gestionar apps`: go to Manage |
| Reiniciar (Restart) | `Reiniciar ahora` (Restart now), `« Volver` | `sync` + `sysmgr_reboot()` (same as AA's `dspload sysreboot`); Back: Apps |
| Gestionar (Manage) | first `+ Nombre` (Name) (only on the USB, installable); then the installed ones, with `• ` in front if the USB brings another version; at the end `« Volver` | `+`: install; installed: Options; Back: Apps |
| Opciones (Options) | `Actualizar a <versión>` (Update to <version>) (only if the USB brings another version), `Borrar <nombre>` (Delete <name>) and `« Volver` | executes (or not) and returns to Manage |

While `pkg.sh` works, Manage shows `Operación en curso...` at the top and does not
accept installing or deleting. The runtime polls `pkg.lock` with `PluginApp::post` and
repaints when it finishes (not validated in the emulator). Invalid USB plugins and
those that require a newer CFW are not listed. iDrive BACK leaves Apps
(returns to CD/Multimedia): that is why the inner pages have `« Volver`.
Validated in IDEmu 2026-12-03: install from USB, automatic repaint on finishing
(`poll done`), open the LVGL demo and delete. `« Volver` only in host tests.

## BMW HMI 0.8.5

Install bootstrap, XML and runtime together. Restart HmiMain after updating.
ABI 4 is additive. Before reading hmi_page check struct_size with offsetof
(see examples/native-demo/native_demo.c), pointer and CICFW_HOST_CAP_HMI_PAGE.
Only call from select or event of type CICFW_MOD_EV_ACTION of the module in the
foreground. The first call opens page 30, later ones replace the content.
Pass NULL to return. Return 0 means sent, -1 indicates local rejection.
Navigation is deferred until the callback exits. FOCUS 1 indicates return to the module.

CicFwHmiPageV1 lends title, label, button, option text and three UTF-8 helps
for the duration of the call. NULL empties the field. The adapter limits each text to 95 UTF-16
units and replaces characters outside the BMP. checked controls the radiobutton.
The list uses rows/select and Back. The BUTTON, RADIO and TOOL1..3 actions use
CICFW_HMI_* (113..117). The plugin decides the new value on receiving the action.
The three fixed icons come from PIM references, their appearance remains to be verified.

The XML reserves the structure of toolbarHmiState, separator and controls. PluginApp
exposes updateModel for BasicString, DataTableBase and bool in libAppFramework.A.so.
No public constructor of controls at runtime was identified. HmiMain also contains
image, gauge, input, checkbox, chart and locationInput. The PIM gauge is
Date. Types, image transport and schemas remain to be validated before exposing them.
The demo simulates tracks and state changes without playing audio.


To choose the location of a plugin in the laboratory see [menus and management from Settings](hmi-routes.md).

See [the native components and their variants](cic-components.md) and [the guide to preinstalled icons](cic-resources.md).
