# Changelog and compatibility

## 0.9.0 manifest-only entries

Plugin entries no longer copy the bootstrap. Each `R00..R15` entry is a flash manifest that loads `CFW.so`, with its XML on the
HDD in `/mnt/hbdebug/cicfw/entries/`. The limit grows from four to sixteen entries and each one costs about 0.5 KiB of flash
instead of about 12 KiB. The bootstrap keeps one state per entry and starts an entry late, on the HMI thread, when its XML
appears after HmiMain started. Installing 0.9 removes the `Rnn.so` and `Rnn.xml` flash files of earlier releases.
IDEmu: two entries on one `CFW.so`, and an entry whose XML appeared after boot, opened their routes. Vehicle test pending.

## 0.8.16 native module language

CFW sends the last known CIC language as model 238 on native app open, reopen and autostart, before rendering rows. Read it through parcel_bytes. If the language is still unknown, the module keeps its default until a live update arrives.

## 0.8.15 logging

Settings > CFW > Logging toggles /mnt/hbdebug/cicfw/logs.on (absent by default). Framework and plugin messages follow the setting immediately. Child output and package traces follow it at launch, so reopen active plugins to switch their output. Existing files are retained. The USB installer report and pkg.status remain available for installation and recovery.

## 0.8.14 terminalUI focus

During fullscreen entry, a visible notification can precede a repeated open on the same route. Ignore that first open within one second of entry. A key, hide, explicit exit or route change ends the guard. Vehicle retest pending.

## 0.8.13 menu cleanup

The CIC lacks the rmdir command. The USB installer and package worker use cfwtool to remove empty menu directories. USB menu sync failure exits with code 88 before success or reboot. Vehicle retest pending.

## 0.8.12

Native modules can [subscribe to HMI data](sdk/hmi-data.md) in the background. The runtime shares subscriptions across loaded modules.

BMW entries follow active HDD packages. Settings synchronizes entries after package changes, including removal without USB. Restart the CIC to reload labels. Host simulation passed. Vehicle validation pending.

Package installation compares the staged tree with USB before activation. Settings waits for worker exit, checks the result and rescans the installed version. USB log export includes package phases and menu details.

## 0.8.11

Dedicated native entries show the module on focus and after installation.
Nonempty direct lists omit the launcher exit and skip the Back policy callback.
Settings retains Open and the optional [Back policy](sdk/contracts.md#native-list-navigation).
Host tests cover routing and rows. The SH4 package passed build checks. Vehicle validation pending.

## 0.8.10

Added `CICFW_MOD_EV_BACK_POLICY` and `CICFW_BACK_PROVIDED` for module-owned Back or Cancel rows. The V1 layout is unchanged.

The version comes from `CF_VERSION_TEXT` in [runtime.c](../src/runtime/runtime.c). The minimum ABI in `plugin.ini` uses
`CF_FRAMEWORK_ABI`. They are independent from the major ABIs of the [runtime](../include/cicfw/runtime.h) and the
[module](../include/cicfw/module.h), both V1. Commits identify code changes; they do not prove a release or a car test.

| Version | Framework ABI | Commit | What changed |
|---|---:|---|---|
| Prototype | 0 | `d901dba`, `22a6cd0`, `e2d8de3` | portable loader, SH4 bootstrap, test runtime, rename CF to CFW |
| Initial integration | 0 | `0ede5de`, `2e9b81a`, `67fb116`, `cad9c46` | reserved events, data requests, LVGL trial, menu in IDEmu, loading by focus, native list |
| 0.2 | 1 | `9e0e09a`, `2564010`, `1ee9457` | catalog, USB installation, update, removal of the active version, error label |
| 0.3 | 2 | `e04366a`, `293e250` | native modules, demo, restart offer after install or update |
| 0.4 | 2 | `243683a`, `4f68c95` | deferred loading with autostart, first USB installer |
| 0.5 | 2 | `eed1947` | splash with progress, version check of installed plugins |
| 0.6 | 3 | `a5725cb` | public graphical interface, normalised input, visibility, lifecycle |
| 0.7 | 3 | `cd491f7`, `c3c3f55` | shared LVGL, exportable SDK, validation evidence |
| 0.8 | 3 | `417f9d8`, `0f0853e` | agent SDK, shared UI, space check fix with the installer shell |
| 0.8.3 | 3 | `5121f6f` | `present_rect` and one staging buffer per VFB |
| 0.8.4 | 4 | `00ee040` | centralised logging of framework, plugins and child processes |
| 0.8.5 | 4 | `1512d58`, `36d3f91` | shared BMW page (`hmi_page`), demo, resource analysis |
| 0.8.6 | 4 | | per-section entries: **Settings > CFW**, installer-generated `R00..R03` from `menu=`, `routes.ini`; no Apps container |
| 0.8.7 | 4 | | follows the CIC language (RHMI model 238); bilingual installer |
| 0.8.8 | 4 | `479dbb5` | lean production installer: no example apps, no shared LVGL/UI in the USB (existing copies preserved on upgrade) |
| Unreleased | 4 | | bootstrap also registers the page visibility event (event 11, field 23) on the terminal and native states; "visible" is forwarded as `CICFW_EV_VISIBILITY` 1 so the overlay comes back when the focus event is withheld (phone call); camera/PDC guard in the runtime (`camguard`): while a module owns the screen the active application is polled every 250 ms, views 11..13 hide the overlay and return it afterwards, "visible" events are held during and 2 s after the view. a key reaching the terminalUI while the overlay was hidden by a focus event (never by the camera guard or the module leaving) brings it back and is consumed (`focus`). Host tests and SH4 build only |

Versions 0.8.1 and 0.8.2 do not appear in the history of the constant. To reproduce the comparison:

```powershell
git log --reverse -p -G "CF_VERSION_TEXT|CF_FRAMEWORK_ABI " -- src/runtime/runtime.c
```

## Migrating a plugin

1. **Identify dependencies.** An executable app uses its own process. A native module needs framework ABI 2 or higher and loads
   in HmiMain ([plugins](plugins.md)). Change the app version when its content changes; the menu detects differences without ordering.
2. **Check extensions.** The 0.6 graphics API needs ABI 3; process registration (0.8.4) needs 4; for 0.8.5 also check
   `CICFW_HOST_CAP_HMI_PAGE`. Always check struct size and the optional function, and offer a path without the extension.
3. **Keep the graphics contracts.** See [input and graphics](sdk/gfx-input.md), [LVGL](sdk/lvgl.md) and the
   [agent SDK](sdk/agent-sdk.md). The plugin's ABI integer alone does not certify the graphics components.
4. **Preserve data.** The installer activates the new folder and removes the previous versions. Persistent storage goes in
   `data_dir`; the install directory is not one. Check the data format before going back to an older version.
5. **Check the result.** Keep the package receipt, the active version and the boot log. A change of `active` does not unload a
   mapped library ([deployment](deployment.md)).

### Production graphics (0.8.8)

CFW installs the graphics provider and the native runtime. A plugin that uses LVGL must carry a compatible **static** copy in its
own renderer and ship the licence: the shared LVGL and UI libraries are no longer in the production USB (existing copies stay on
upgrade). Never link LVGL into the native adapter or the recovery process. N57 Monitor 0.3.9 follows this layout after the white
screen seen with the shared LVGL. The agent kit's graphical template still links the shared UI libraries: it is for host
tests and older installations, not for a clean 0.8.8 car. Do not copy the SDK to a vehicle.
