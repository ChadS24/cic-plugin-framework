# CFW history and compatibility

The version comes from `CF_VERSION_TEXT` in [runtime.c](../src/runtime/runtime.c). The minimum ABI in `plugin.ini` uses `CF_FRAMEWORK_ABI`. They are independent from the major ABIs of the [runtime](../include/cicfw/runtime.h) and the [module](../include/cicfw/module.h), both V1 in 0.8.5. Commits identify code changes and do not prove releases, installation or tests in a vehicle.

## Experimental evolution of the BMW menus

These changes in `feature/native-hmi` do not change the USB package version or the public ABI. The order makes it possible to tell apart the results of different test images.

| Commit | Scope |
|---|---|
| [83259b0](https://github.com/josemalm32/cic-plugin-framework/commit/83259b0) | [Sonora player](player-lab.md) with simulated data and BMW controls |
| [653bf5a](https://github.com/josemalm32/cic-plugin-framework/commit/653bf5a) | [Image index](cic-resources.md) and [component rules](cic-components.md) |
| [fdabed6](https://github.com/josemalm32/cic-plugin-framework/commit/fdabed6) | First CFS manager with Apps and shared runtime |
| [72da0a4](https://github.com/josemalm32/cic-plugin-framework/commit/72da0a4) | [Direct entries](hmi-routes.md), startup moved to CFS and exec example |

## Verified chronology

| Version | Framework ABI | Commit | What changed |
|---|---:|---|---|
| Prototype | — | `d901dba`, `22a6cd0`, `e2d8de3` | Portable loader, SH4 bootstrap, test runtime and rename from CF to CFW |
| Initial integration | — | `0ede5de`, `2e9b81a`, `67fb116`, `cad9c46` | Reserved events, data requests, LVGL trial and menu in IDEmu, loading by focus and native list |
| 0.2 | 1 | `9e0e09a`, `2564010`, `1ee9457` | Catalog, USB installation, update, removal of the active version and error label |
| 0.3 | 2 | `e04366a`, `293e250` | Native modules, demo and restart offer after installing or updating |
| 0.4 | 2 | `243683a`, `4f68c95` | Deferred loading with autostart and first USB installer of the framework |
| 0.5 | 2 | `eed1947` | Splash with progress and version check of installed plugins |
| 0.6 | 3 | `a5725cb` | Public graphical interface, normalized input, visibility and lifecycle |
| 0.7 | 3 | `cd491f7`, `c3c3f55` | Shared LVGL, exportable SDK and validation evidence |
| 0.8 | 3 | `417f9d8`, `0f0853e` | SDK for agents, shared UI and fix of the space check with the installer shell |
| 0.8.3 | 3 | `5121f6f` | Rectangle presentation and reuse of the preparation buffer per VFB |
| 0.8.4 | 4 | `00ee040` | Centralized logging of the framework, plugins and child processes |
| 0.8.5 | 4 | `1512d58`, `36d3f91` | Shared BMW page, demo and analysis of local and remote resources |
| 0.8.6 | 4 | (this change) | Per-section entries in the normal USB package: Ajustes CFW in Settings, installer-generated R00..R03 slots from `menu=`, `routes.ini` |

Intermediate values 0.8.1 or 0.8.2 do not appear in the consulted history of the constant. To reproduce the comparison from the root use `git log --reverse -p -G "CF_VERSION_TEXT|CF_FRAMEWORK_ABI " -- src/runtime/runtime.c` and `git show <commit>`.

## Migrating a plugin

1. **Identify dependencies.** An executable app uses its own process. A native module depends on framework ABI 2 or higher and is loaded in HmiMain. See [format and lifecycle](plugins.md). Update the app version when the content changes. The menu detects version differences without semantically ordering the numbers.
2. **Check extensions.** An application that requires the 0.6 graphics API declares at least 3. For the process registration functions of 0.8.4 it requires 4. Always check size and the optional function. For 0.8.5 also verify `CICFW_HOST_CAP_HMI_PAGE`. If an earlier version is allowed, offer a usage path without that extension.
3. **Keep the graphics contracts.** See [input and graphics](sdk/gfx-input.md), [LVGL](sdk/lvgl.md) and [agent SDK](sdk/agent-sdk.md). Validate the SDK pinned by the project. The plugin's ABI integer alone does not certify the version of the graphics components.
4. **Preserve data.** The plugin installer activates the new folder and cleans up previous versions. Use `data_dir` for persistent storage. The installation directory is not a persistent store. Before going back to an earlier version also check the compatibility of the data format.
5. **Check the result.** Keep the package receipt, the active version and the boot log. A change of `active` does not unload a mapped library. See [operation and recovery](deployment.md) and the [0.8.5 test](hmi-validation.md).

## Evidence and limits

| Subsystem | Where to cross-check it | What remains open |
|---|---|---|
| SH4 loading and ABI | [ABI analysis](abi/cic-sh4.md), [loader](../tests/host/test_loader.c) | The emulator with files in RAM does not reproduce the real HDD mount |
| Catalog and callbacks | [Plugins](../tests/host/test_plugins.c), [modules](../tests/host/test_modules.c) | The host does not run the real BMW integration |
| Installer and recovery | [Script tests](../tests/host/test_installer.py), [historical matrix](validation.md) | Simulated paths, real EFS behavior and CIC shell |
| Graphics | [Historical LVGL tests](gfx-lvgl.md), [graphics SDK](../tests/host/test_gfx_sdk.c) | The standalone demo in IDEmu does not validate all renderers nor their physical recovery |
| iDrive and focus | [Input](../tests/host/test_input.c), [maps](../tests/host/test_input_map.c), [requests](../tests/host/test_requests.c) | Focus order and keys in the vehicle |
| Kit and UI | [Export](../tests/host/test_sdk_export.py), [lifecycle](../tests/host/test_agent_sdk_lifecycle.py), [UI](../tests/host/test_ui.c) | A packaged project may still require testing on QNX |
| Registering an app per plugin | [Local connector analysis](abi/hmi-plugin-resources.md) | [Two instances in IDEmu](hmi-lab.md). Pending: physical HDD, registration and removal without restart |

The documents in `docs/superpowers/` keep proposals and tasks from their time. To determine what is implemented, check the public headers, the XML and the installer of the chosen revision. Flash sizes, tests and historical results only correspond to their build.
