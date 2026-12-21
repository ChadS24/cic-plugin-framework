# Plugins: format, types and lifecycle

## 0.8.16 native module language

CFW sends the last known CIC language as model 238 on native app open, reopen and autostart, before rendering rows. Read it through parcel_bytes. If the language is still unknown, the module keeps its default until a live update arrives.

## 0.8.15 logging

Settings > CFW > Logging toggles /mnt/hbdebug/cicfw/logs.on (absent by default). Framework and plugin messages follow the setting immediately. Child output and package traces follow it at launch, so reopen active plugins to switch their output. Existing files are retained. The USB installer report and pkg.status remain available for installation and recovery.

A plugin is a folder with a `plugin.ini` and either an executable or a native library. It lives on a USB
stick under `plugins/<id>/` and is installed from **Settings > CFW > Install and manage apps** onto the HDD.

## Design rules

- A minimal plugin declares id, name, version and, optionally, requirements.
- The runtime installs, updates and uninstalls from its own menu.
- Install when the id is new. Update when the version is **different** (versions are opaque, never ordered).
  The previous version is deleted once the new one is active.
- The CFW label only shows errors; progress is a menu row.
- Android Auto must be able to become a plugin with the menu it has today.

## `plugin.ini`

Single-section INI. INI was chosen over JSON because the runtime is dependency-free C inside HmiMain and a
small parser is easy to bound.

```ini
[plugin]
id=lvgl-demo          ; required. [a-z0-9-], 1..31, equal to the folder name
name=Demo LVGL        ; required. Entry text (ASCII/Latin-1), 1..31
version=1.0.0         ; required. Opaque text 1..15 [A-Za-z0-9._-], compared for equality only
type=exec             ; optional. exec (default) | native
exec=run.sh 15        ; type=exec: command relative to the plugin folder
lib=module.so         ; type=native: library relative to the plugin folder
min_framework=1       ; optional. Minimum framework ABI (integer)
autostart=1           ; optional, native only. Load at power-on (default 0)
menu=VehicleInformation ; optional. BMW section of the app's own entry (see below)
```

`menu` values: `Multimedia` (default, also for empty or `Apps`), `VehicleInformation`, `Settings`,
`Navigation`, `Radio`, `Phone`, `OnlineServices`, `Addressbook`. Unknown values fall back to Multimedia.
See [menus](menus.md).

Rules: `key=value` lines; `;` or `#` start a comment; whitespace around key and value is trimmed; unknown
keys are ignored (forward compatibility); a missing or invalid required key makes the plugin **invalid** and
not installable. Maximum file size 2 KiB. Only a local basename is accepted for `exec` and `lib`: absolute
paths, `..` and duplicates are rejected.

### Compatibility

- `min_framework` is a minimum: `min_framework=1` keeps working on runtime 2, 3, 4. If it is higher than the
  runtime's ABI the plugin is not offered from the USB, and when already installed it shows
  `Name (requiere CFW N)`, is not opened or autostarted, and the label asks to update CFW.
- Raise the framework ABI only for compatible additions. Updating CFW with the installer never touches `apps/`.
- An incompatible change to the native contract needs a new `CICFW_MODULE_ABI_MAJOR`: old natives stay in the list
  and say `requiere actualizar la app` when opened. `exec` plugins do not depend on that ABI.

## Types

| Type | Runs | Use | Risk |
|---|---|---|---|
| `exec` | own process launched by the runtime | LVGL apps, tools, services | isolated: if it dies HmiMain keeps going |
| `native` | `.so` loaded in HmiMain by the runtime | apps that need menu rows, fullscreen, events or car data | a bug can restart the CIC: trusted code only |

### Native module

The library exports `cicfw_module_query` and returns `CicFwModuleV1` (see [`module.h`](../include/cicfw/module.h)).
ABI 2 introduced V1, 3 added graphics and input, 4 centralised logs and child processes. Always check
`host->struct_size` and the capability bits before using an extension.

| Function | Called |
|---|---|
| `init(host, &self)` | autostart or first opening (also after deleting and reinstalling the same version) |
| `rows(self, rows, max)` | each repaint of its page. Return only the rows owned by the module |
| `select(self, row)` | return `CICFW_SEL_STAY` for internal navigation or `CICFW_SEL_BACK` to leave the module |
| `event(self, kind, id, parcel)` | actions 112 to 117, normalised keys and visibility, data 230..243, `FOCUS` on return from fullscreen |
| `shutdown(self)` | when the plugin is deleted or the runtime closes |

On a dedicated native entry, CFW 0.8.11 skips the launcher exit for nonempty lists.
Use iDrive BACK to exit. When opened through management, the module can suppress
the runtime exit using `CICFW_MOD_EV_BACK_POLICY` (0.8.10+).
See the [callback example and compatibility rules](sdk/contracts.md#native-list-navigation).

Host services (`CicFwHostV1`): `refresh` (any thread), `enter_fullscreen` / `leave_fullscreen` (only from callbacks),
`set_message` (label, errors only), `log`, `parcel_bytes`, `dir`, `native_app` (`bmw::PluginApp *`, for modules such as AA
that talk to the BMW framework), and the extensions `capabilities`, `gfx_library`, `request_leave_fullscreen`, `data_dir`,
`spawn_logged` and `hmi_page` (the [BMW page](hmi-page.md)).

Rules:

- All module calls arrive on the HMI thread, never concurrently. Only `refresh` may come from another thread.
- The `.so` is never unloaded (no `dlclose` in HmiMain). Updating an already loaded native shows
  `reinicio pendiente` until HmiMain restarts.
- One instance per app. Rows go into the reserved list 103; fullscreen is the reserved terminalUI 20. The module
  never receives arbitrary BMW ids.

Example: [`examples/native-demo`](../examples/native-demo/native_demo.c) (counter, fullscreen, keys, BMW page). The build
leaves it in `out/pkg/usb/plugins/native-demo`.

## Autostart (`autostart=1`)

For services that must run without opening the menu (Android Auto autoconnect). The bootstrap creates a thread in the
factory that waits 10 s and uses `PluginApp::post` to request a runtime load on the HMI thread without `open`. If the HDD
is missing it retries every 5 s, up to 36 times. After the first capability notice from the bootstrap (even if zero),
the runtime opens native modules with `autostart=1`; opening one that is already started reuses the instance.

Safeguards against a restart loop from a broken module:

- An empty file `cicfw-noautostart` at the USB root disables autostart while the USB is visible at `/fs/usb0` or `/fs/usb1`.
  Manual opening stays available.
- `cicfw/autostart.fail` counts autostart boots that did not stay up for 2 min. After 2 in a row autostart is disabled
  and the CFW label warns. Installing, updating or deleting any plugin (`pkg.sh`) clears the counter.
- It is one global counter and does not identify which module failed. Search `autostart` in `framework.log` and match the id
  with the plugin log. If the timer cannot be scheduled the counter is removed so the system is not locked out.

## HDD layout

```text
/mnt/hbdebug/cicfw/
  runtime.so
  libcicfw-gfx.so  libcicfw-lvgl8.so.1  libcicfw-ui.so.1  LVGL-LICENCE.txt
  pkg.sh                      installer driver (separate process)
  routes.ini                  Rnn=<plugin id>, written by the USB installer
  pkg.status  pkg.lock        last operation state and lock
  autostart.fail              boot counter
  apps/<id>/active            one line: active version
  apps/<id>/<version>/        literal copy of /plugins/<id> from the USB (plugin.ini + payload)
  data/<id>/                  persistent storage, independent of versions
  logs/framework.log
  logs/<id>/plugin.log
```

The folder name must equal `id` and `active` must equal `version`; an inconsistent installation is discarded by the catalog.
An `exec` binary needs the execute permission. Store persistent data in `data_dir`, never in the install directory.

## Operations

Done by `pkg.sh` in a separate process launched by the runtime. The HMI thread never copies or deletes. One operation at a
time (`pkg.lock`).

- **Install / update `<id>`:** copy `USB/plugins/<id>` to `apps/<id>/<version>.tmp`, rename to `apps/<id>/<version>`, write
  `active.tmp` and rename to `active`, delete the other version folders. A cut before the `active` rename leaves the previous
  version active; `.tmp` leftovers are removed on the next operation on that id.
- **Uninstall `<id>`:** a running `exec` is terminated first, then `apps/<id>` is deleted. A loaded `native` receives
  `shutdown` and stays mapped until HmiMain restarts.
- **Status:** `pkg.status` holds one line `ok|error <op> <id> <detail>`, checked against the requested operation and the installed catalog when the worker exits. The worker verifies staged files against USB before activation, synchronizes changes and releases the lock. Wait for the confirmation before rebooting. The USB installer exports `pkg.log` (phases), `pkg.err` (copy and verification errors) and `menu.log` (BMW menu synchronization).
- **USB lookup:** `/fs/usb0/plugins`, then `/fs/usb1/plugins`.

## Menu rows

| Where | Rows | On press |
|---|---|---|
| Settings > CFW | `Instalar y gestionar apps`; `Reiniciar CIC (aplicar cambios)` only if a native is new or updated since boot | go to Manage; restart (asks a second selection) |
| Manage | `+ Name` for USB plugins not installed, then the installed ones (`• ` when the USB carries another version), `« Volver` | `+`: install; installed: Options |
| Options | `Abrir <name>`, `Actualizar a <version>` (only with another USB version), `Borrar <name>`, `« Volver` | open, update, delete, back |
| App entry (R00..R03) | Native list directly or `Abrir <name>` for exec. If not installed `Instalar <name>` (USB present) or `No instalada. Ver Ajustes CFW`; `Operación en curso...` while installing | open (a `native` opens directly on focus); install |

Invalid USB plugins and those that need a newer CFW are not listed. While `pkg.sh` works, Manage shows
`Operación en curso...` and refuses new operations; the runtime polls `pkg.lock` with `PluginApp::post` and repaints when it ends.
The entry for a new app is created the next time the CFW USB is inserted ([menus](menus.md)).

## Flash reserve for native modules

The flash XML is read only when HmiMain starts, so `CFW.xml` reserves ids up front (`src/bootstrap/reserved.h`):

| Element | Id | Use |
|---|---|---|
| `terminalUI` | 20 | fullscreen with iDrive input (property 26 = `2,0,8`, like AA) |
| `raAction` of the terminalUI | 112 | keys and rotation to the runtime |
| `hmiAction` to 20 / to 10 | 21 / 22 | enter terminalUI / return |
| `actionEvent` | 23 / 24 | fired by the runtime with `triggerEvent` for 21 / 22 |
| Bar state, navigation action, event | 30 / 31 / 32 | [BMW page](hmi-page.md) |
| Page actions | 113 to 117 | button, option and three tools |
| Page models | 150 to 160 | texts, boolean and icons |

Details of the contract in [architecture](architecture.md) and [SDK contracts](sdk/contracts.md). See also
[version history](changelog.md) for the ABI each extension arrived with.
