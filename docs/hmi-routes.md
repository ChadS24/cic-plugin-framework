# Installations from Settings and per-plugin BMW entries

Lab variant of the [native HMI](hmi-native.md) for a disposable IDEmu copy. Since 0.8.6 the normal installer uses the same mode; see [Normal USB package](#normal-usb-package-cfw-086). The lab package replaces the CFW bootstrap of the test image. Do not mix it with another CFW version or copy it to the vehicle.

## Intended navigation

| Entry | BMW type | BMW list | What it does on receiving focus |
|---|---|---|---|
| Demo exec | Multimedia | 27003 | Offers Abrir Demo exec (Open Demo exec). The process writes /tmp/cfw-exec-demo.ok when it runs |
| Ajustes CFW (CFW Settings) | Settings | 21006 | Install and manage apps. It also shows the reboot when there are pending changes |
| Demo native | VehicleInformation | 23004 | Looks up native-demo by ID and opens its native page |

Each plugin sits directly at the root of its BMW section. The Apps container is not generated. The CIC main menu keeps its original categories. For a previous image, remove the old CFW manifest from the lab copy before booting or use a clean image. Overlaying the ZIP may leave Apps and a second runtime active.

Inside Ajustes CFW, choose **Instalar y gestionar apps** (Install and manage apps). New ones from the USB carry a +, those installed with another version available carry a dot. A new one starts installation when selected. An installed one opens options with Abrir (Open), update if applicable, delete and back. Borrar (Delete) runs the operation when the row is pressed. The Volver (Back) button of the management list returns to the root of Ajustes CFW. Reiniciar (Reboot) asks for a second selection. Abrir also makes it possible to use a new installation before its entry is generated or if BMW disables its destination.

The catalog keeps using `apps` on the HDD and `plugins` on usb0 or usb1. `pkg.sh` runs the operation outside the HMI thread. The runtime keeps the package lock and queries the result. Search for `route focus`, `settings install`, `settings remove` and `poll` in the CFW logs. A request message on its own does not prove a correct copy. Cross-check `pkg.status`, the files and the version rediscovered on the HDD.

## Normal USB package (CFW 0.8.6)

Since 0.8.6 the normal package (`tools/build.py` -> `CFW-<v>-usb.zip`) uses the same routes mode (`CF_ROUTES`) instead of Apps:

- The flash `CFW` entry becomes **Ajustes CFW** in Settings (target `@settings`) and loads `runtime.so`.
- The payload carries four generic slot bootstraps `R00.so`..`R03.so` (same code, distinct soname so each BMW instance has its own state) plus the templates `slot.xml` and `slot.manifest`.
- On every USB insertion the installer reads `plugin.ini` of the apps installed on the HDD and of `plugins/` on the USB (HDD first, duplicates ignored), maps `menu=` (empty or `Apps` = Multimedia) and writes `Plugins/Rnn/Rnn.{so,xml,manifest}` with `cfwtool tmpl` (the CIC has no sed). `routes.ini` on the HDD stores `Rnn=<plugin id>`; the runtime reads it on each focus, so the entry works as soon as the app is installed from Ajustes CFW.
- Stale slots are removed; a changed slot set reboots the CIC. Each slot costs about 12 KiB of flash; if `df` reports too little space the slots are skipped (`EFS_FULL_NO_SLOTS`) and the apps stay reachable from Ajustes CFW. More than four apps: `SLOT_LIMIT`, same fallback.
- A new app installed from Ajustes CFW gets its entry the next time the USB is inserted (the entry for a USB plugin is created before installing it and shows a warning until it is installed).
- Uninstall (`CFW/uninstall`) removes the slots, their hbuser copies and `routes.ini`.

Status: host installer tests (`tests/host/test_installer.py`) and SH4 build only. The multi-instance path was verified in IDEmu with the lab ZIP; the installer-generated slots are **not yet tested in IDEmu or the car**.

## Choosing a location

Add `menu` inside `[plugin]` in the descriptor received by [the generator](../tools/build_routes_lab.py). Full example in [test plugin.ini](../examples/hmi-lab/routes/plugin.ini).

```ini
[plugin]
id=native-demo
name=Demo native
version=1.1.0
type=native
lib=native_demo.so
min_framework=2
menu=VehicleInformation
```

Without `menu`, or with `menu=Apps`, the plugin appears directly in Multimedia. Destinations in `Multimedia`, `VehicleInformation`, `Settings`, `Navigation`, `Radio`, `Phone`, `OnlineServices` and `Addressbook` are supported. See the [BMW rules and their icons](cic-components.md). The entry graphic depends on the menu rule. The generator rejects unknown destinations and duplicate IDs.

The choice is materialized **when the lab image is generated**. The BMW manager enumerates the manifests at boot. Installing from USB updates the Ajustes CFW catalog. Creating, moving or removing the BMW entry requires regenerating the set and booting into a clean image without old aliases. An entry that loses its plugin shows a warning. It is not assigned to the next item in the list. For an executable, Abrir must be selected explicitly, to prevent regaining focus from creating a process.

## Building and checking

With the [SH4 validation](hmi-validation.md) toolchain, from the framework root

```powershell
python tools/build_routes_lab.py
python tools/build_routes_lab.py --control
python tests/host/test_routes_lab.py
python tools/run_host_tests.py
```

The first two commands generate `out/hmi-lab/routes.zip` and `routes-control.zip`. Without arguments they include two SH4 examples with their descriptors, a native module and an exec program. The control changes the destinations to Multimedia to exercise the same logic when the emulator blocks the menus. The ZIPs carry `routes.json` with BMW name, destination, title and ID, and `sha256.json` with the hash of each rootfs file.

To prepare other entries pass the files as arguments, for example `python tools/build_routes_lab.py path/one/plugin.ini path/two/plugin.ini`. This mode replaces the lab ZIP and assumes the plugins are installed separately. The ZIP tests use the demo set.

1. Prepare a clean IDEmu copy with REMOTE_HMI active, following the [lab](hmi-lab.md). Use only one ZIP per boot.
2. Map `rootfs/usr/Hmi/data/ro/Plugins` to `userfiles/Hmi/data/ro/Plugins` and the `rootfs/mnt/hbdebug/cicfw` tree to the test HDD. For navigation, a QNX alias to a copy of the tree in EFS_RO also works. A read-only tree prevents validating installations and persistent logs.
3. Check with `pidin -p HmiMain mem` the CFS, R00, R01 libraries and a single routes.so. Wait for boot and verify each entry separately, its focus and the response to presses.
4. On an image with a writable HDD and a test USB, check installation, update, deletion and re-enumeration. Do not confuse being able to see the row with having completed a write.

## How the runtime is shared

Each bootstrap has a private `CfRoute` context and the same contract of models, actions and states of CFW.xml. Only CFS (Ajustes CFW) schedules the background start when creating its BMW instance, even without entering Settings. The autostart=1 option remains exclusive to native plugins. It is not changed from the menu. All three load `routes.so` from the HDD. The first attach initializes the catalog and the module environment. The following ones share that state. When focus changes, `cf_hmi_bind` directs the models to the active BMW object and their capabilities are restored. The dispatcher ignores the actions of the other instances. The last close releases the modules. This path is enabled by `CF_ROUTES` (normal build and lab).

Navigation shares a single active page. The plugin ID is resolved at each opening and the minimum framework version is verified. No application is registered hot nor are the SDK's public BMW objects changed. Still to be validated: the focus change during a package operation, the return from full screen and the close with pending callbacks.

## Lab result

In the [validation log](validation.md) the target profile is distinguished from the control profile. In this image the Ajustes and Info vehículo (Vehicle info) main menus were left disabled. In the earlier control with Apps, from Multimedia the management list, the missing-USB warning, the options of the installed demo, the application switch and an action of the directly opened module were checked. The package manager's writes were tested on host.

In the version without Apps, the Multimedia control showed the two demos directly. After pressing Abrir on the exec one, the execution file was verified inside QNX. On switching to Demo native, the counter page appeared without going through another launcher. To repeat the check use a new image and confirm that the test file is missing before opening the executable.

## From a plugin to its BMW entry

To generate the same set without including the example binaries run from the repository root

```powershell
python tools/build_routes_lab.py examples/hmi-lab/routes/plugin.ini examples/hmi-lab/routes/exec-demo/plugin.ini
```

The argument order determines the aliases R00, R01 and so on. Keep the order if you are going to compare two images. This command replaces `routes.zip`. To recover the packaged demos run the generator again without arguments. Always check `routes.json` before copying a test.

| Field | Who uses it | Effect |
|---|---|---|
| `id` | Generator and catalog | Stable key of the folder, the entry and the registry. 1 to 31 ASCII lowercase letters, digits or hyphens |
| `name` | Generator and catalog | Entry title, up to 31 bytes. To change the BMW title the XML must be regenerated |
| `menu` | Generator | Determines `applicationType`. It is case-sensitive |
| `type`, `lib`, `exec` | Runtime | The type of the active version chooses between loading the module and offering process execution |
| `min_framework` | Runtime | Prevents opening a version that requires a higher ABI |
| `autostart` | Runtime | Developer option for native modules. Omit it for exec. It does not alter the menu destination |

The generator checks identity, name and destination. The full reading of the descriptor belongs to the [CFW parser](../src/runtime/plugin_ini.c). A correct build of the entry does not prove that the plugin is installed.

### Files that must match

In the example image, `R00.manifest` points to `R00.so` and `R00.xml` in `/usr/Hmi/data/ro/Plugins/R00/`. The bootstrap keeps the ID `native-demo`. The [catalog](../src/runtime/catalog.c) looks up the active version on the HDD.

```text
/mnt/hbdebug/cicfw/
    routes.so
    pkg.sh
    apps/
        native-demo/
            active                    contains 1.1.0
            1.1.0/
                plugin.ini
                native_demo.so
        exec-demo/
            active                    contains 1
            1/
                plugin.ini
                demo
```

The folder name has to match `id` and the version in `active` has to match `version`. The executable must have execute permission. If the catalog discards an inconsistent installation, the entry keeps its ID. Updating the same ID and adding a new destination are different operations.

### Startup and focus

The CFS [bootstrap](../src/bootstrap/bootstrap.cpp) waits 10 seconds to request loading on the HMI thread through `PluginApp::post`. If the loader is still empty and the runtime is not available, it schedules up to 36 retries separated by 5 seconds. Opening an entry can also start loading earlier. The first attach prepares the shared environment and the capability notification triggers the module start. The autostart recovery mechanism is described in [plugins](plugins.md).

The [runtime](../src/runtime/runtime.c) chooses the destination on receiving focus. State 10 and list action 111 are reused inside each instance. `cf_hmi_bind` and `cf_mod_bind_app` update the models' receiver and the modules' object. The [menu](../src/runtime/menu.c) resolves the ID against the current catalog. The exec process is requested when Abrir is pressed and it is checked whether it is already running. The request message confirms the launch of the shell. To confirm that the program actually ran, check an output of the process itself.

## Acceptance test and diagnosis

Use the control profile on a clean image. From the emulator console check before opening any entry

```sh
pidin -p HmiMain mem | grep -E "CFW|CFS|R00|R01|routes"
ls -l /mnt/hbdebug/cicfw/apps/exec-demo/1
ls /tmp/cfw-exec-demo.ok
```

1. Wait for boot. CFS, R00, R01 and a single routes.so must appear. The demo's confirmation file must be absent.
2. In CD/Multimedia locate Ajustes CFW, Demo native and Demo exec. Open Demo exec. If focus is on the bottom label, go up one position to Abrir Demo exec.
3. Press Abrir and run `cat /tmp/cfw-exec-demo.ok`. The expected result is `Demo exec OK`. This file belongs exclusively to the [example](../examples/hmi-lab/routes/exec-demo/demo.c).
4. Go back to the left column and choose Demo native. The counter and the actions must appear directly. Enter Ajustes CFW to review the installations. Check the row name before pressing, especially on earlier images where Borrar could take the first place.

| Symptom | What to check |
|---|---|
| Apps appears | Earlier image or preserved CFW manifest. Repeat with a clean copy |
| Ajustes and the demos appear together | Consult `routes.json`. The control profile groups them in Multimedia |
| Ajustes or Info vehículo are greyed out | Try the control and record separately the availability of the original menu |
| Runtime not available | Verify the mount, the path of `routes.so` and the mapped libraries. The normal USB package uses `runtime.so` |
| The app is not listed in management | Review folder, `active`, version name, descriptor and permissions |
| Lanzamiento solicitado (Launch requested) is shown with no effect | Review the executable, its dependencies, the plugin log and the process's observable effect |
| The USB does not appear | Check `plugins` on usb0 or usb1 and the format of each descriptor. A different version may be older than the installed one |

To return to the initial state, power off the test copy and restore the complete clean snapshot. Avoid mixing the manifests of one build with libraries or descriptions of another. Keep the receipts and the results of the [validation matrix](validation.md).
