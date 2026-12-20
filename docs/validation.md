# Validation matrix

> **Branch feature/native-hmi.** The [direct entries guide](hmi-routes.md) describes the variant without Apps. Mentions of Apps correspond to the standard package or to earlier tests. In the current lab CFS starts the load in the background and plugins are managed from Ajustes CFW (CFW Settings).

[Standalone XML lab in IDEmu](hmi-lab.md). Two BMW instances verified at startup. Hot registration pending.

[Receipt, test limits and acceptance protocol for 0.8.5](hmi-validation.md). The dates in the table identify earlier builds.

No car gate passed. Status column: evidence from build, host and the
tests expressly identified as emulated QNX (IDEmu).

| Gate | Required evidence | What it does not prove | Status |
|---|---|---|---|
| ABI/build | 32-bit SH4 LE ELF, exports, offsets 12/16, 20 B descriptor, dependencies | boot on other variants | build OK 2026-12-03 (receipt, check_elf); native load in emulator |
| Budget | stripped bytes and actual flash occupancy; current df | fitting on other CICs | 8753 B in build 2026-12-03 (with background load); actual df pending |
| Factory | valid native app and no premature updateModel | all HMI transitions in the vehicle | Apps (list + label, no buttons) in emulated QNX; runtime loaded by focus of the Apps state (emulated); car pending |
| HDD absent | cold boot, basic screen, rest of the HMI operational | persistence/latency of an HDD | emulated QNX: fallback and retry without rebooting after providing runtime via RAM; car pending |
| Wrong runtime | ABI rejection and fallback; no partial callbacks | isolation from malicious code | host tests; car pending |
| Native list | CIC DataTable/Parcel, selection and refresh in the car | arbitrary creation of states | emulated QNX 2026-12-03: 3 text rows from the runtime and selection (Parcel `u16 action + u32 row`) verified; refresh, empty list and car pending; see abi/cic-sh4.md |
| USB plugins | install, update, delete, `« Volver` (Back), label errors only | HDD durability | emulated QNX 2026-12-03: install lvgl-demo, repaint via `post`, open and delete (partial failure due to emulated NOR, fixed in `pkg.sh`); `« Volver`, robust deletion and update host only; car pending |
| Native modules | dlopen load in HmiMain, rows, selection, terminalUI 20 and keys 112, restart after new/updated native, autostart at power-on with failure counter | isolation (there is none) | host tests (`test_modules`, `test_loader` attach without open, `autostart` in plugin.ini, restart menu) and SH4 build; `post` from own thread, emulator and car pending |
| Lifecycle | open/close/MENU/back, service down, restart | hot unload | host; emulated QNX: single attach and repeated open; native close/vehicle pending |
| USB installer | install, update with copy of the previous flash, no changes = no restart, full flash, uninstall | real CIC ksh, mounts, df and rw remount of EFS_RO | host tests (`test_installer.py`, bash with fake paths, mount and df, fake splash; real splash render in `build_gfx.py --host-test`); car pending |
| Rollback | activate previous version and restart without changing flash | durability under power loss | not started |
| Trampolines/events | reserved action -> runtime dispatch; data updates with a profile that exports addDataUpdateHandler | semantics of each Parcel | action 110 (former Prueba button) and list 111 verified in emulated HMI; 112 (terminalUI) host only; sensors and car pending |
| Reserved XML | `Apps` visible with full XML; otherwise with safe XML | real use of each modelType | check_xml and full XML screen in emulated QNX with REMOTE_HMI=aktiv; car pending |
| Standalone LVGL | real in-memory demo, limits/stride/BGRA/RGB565, VFB alternation/failures, executable SH4 ELF | visibility, smoothness or recovery in the vehicle | host/build OK; emulated QNX 2026-12-03: RGB drawing, SID 66/67, normal exit rc=0, exclusion and SIGTERM with cleanup; car pending; see gfx-lvgl.md |
| External SDK3 | public provider, key/focus capabilities, output queue and persistent data | availability of WithMap in any profile or the physical sequence | C tests host and SH4; static field4 focus; emulator/car pending; see sdk/gfx-input.md |
| SDK4 logging | plugin identity, process output in the same log, repeatable copy of two plugins without installing or restarting | capture and export from the real HDD | host coverage of the contract and of the copy in the installer; car pending |

Host tests for validators and callback sequences with mocks; do not emulate BMW
classes by inventing layouts. ELF tests separate from host tests. Car receipts with
firmware/profile, artifact hashes, space before/after and exact observation.

2026-12-04: `test_modules` verifies the first capability negotiation before
autostart and that a later publication does not restart modules. It does not prove
the physical key/focus sequence in the vehicle.

Historical capture: `../04_analysis/usb_results/2026-11-03_trial_v3_hmi_identity_failure/space.txt`
line 15 EFS_RO: total 65024, used 63973, free 1050, usage 99%. Line 7 hbdebug:
total 337264, free 320586. Units interpreted as KiB; keep the original output.
It is historical evidence, not current free capacity nor a budget authorized to consume.

## Shared LVGL — CFW 0.7

`test_lvgl_sdk.py`: altered SDK and paths outside the root rejected; another platform
is invalidated if the provider entries change. Installer tested with shared
LVGL: install, repeat without changes and uninstall keeping apps.
SH4 build includes the real library on HDD/USB and exportable SDK. Not validated in the car.

## Agent SDK — CFW 0.8

Component tests with shared LVGL and selection/modal/BACK at 800/1280.
Installer: shared UI installed/uninstalled together with the framework, without installing
apps automatically. Validation of the extracted kit generates a new app,
runs a real preview and compiles/packages SH4 outside the checkout.
The final receipts are recorded in the plan `2026-12-04-agent-sdk.md`.
None of this replaces QNX loader, physical controller or vehicle tests.

## HMI 0.8.5

build.py checks XML links and flash budget. test_modules simulates the host
and checks the demo with and without capability, track title, pause and selection.
On the CIC open Demo native > Probar HMI BMW (Test BMW HMI). Check the list, controls, help,
track change, pause, repeat and return via Volver and via Back. Reopen and check
that Pantalla completa (Full screen) keeps its keys. Compare actions 113..117 and track
in the plugin log. A sent call does not prove the visual result.

## Lab player

[Variants and results in IDEmu](player-lab.md). Host tests check XML references and PNG generation. Record separately appearance in the menu, image, position, button response and track change.

## CIC HIGH catalog on host

`python tests/host/test_cic_resources.py` with Pillow passed both decoding and integrity tests. Without Pillow the decoding is skipped. To repeat the [extraction](cic-resources.md) on the same firmware, compare both CSVs in out/cic-catalog with their counterparts in docs. The 2,821 IDs, 2,707 unique combinations, 60 explicit uses and 45 rules must match. No explicit ID was left without an image.

In local headless Chrome, search by ID, pagination, player filter and jump from rule to icon were verified. To review by hand search for 57025, confirm the play drawing and open the active Multimedia entry in the component table. It must resolve to 56974. This validation covers the local catalog. For HMI results see [Sonora](player-lab.md).

## Per-plugin menus and installation management (first variant with Apps)

Procedure in [HMI routes](hmi-routes.md). Both SH4 ZIPs passed the ELF checks. The host suite includes `test_routes.c` for selection by ID, minimum version, management isolation, operation locking, update, deletion and restart. `test_routes_lab.py` verifies destinations, XML attributes, manifests, hashes and the active module version. In a temporary directory on the PC it also runs the pkg.sh extracted from the ZIP with two consecutive versions and one removal. Content, the active pointer, removal of the old version, state and lock release were checked.

In IDEmu with REMOTE_HMI active, CFS.so, CFW.so and R00.so were mapped with a single routes.so. The BMW destinations Ajustes (Settings) and Info vehículo (Vehicle info) remained greyed out. The Multimedia control did show Ajustes CFW, Apps and Demo native. From Ajustes CFW, Instalar y gestionar apps (Install and manage apps) was opened and Demo native was selected until Borrar (Delete) and Volver were visible. Sin USB de aplicaciones (No apps USB) was shown. If focus lands on the status label, turn one position up to select the list. The test used read aliases over EFS_RO. Borrar was not pressed in the HMI nor was writing to QNX disk or vehicle validated.

When switching from Ajustes CFW to the independent Demo native entry in the Multimedia control, the module page appeared directly. The selector was turned to Sumar 1 (Add 1) and the counter went from 0 to 1. After the first interaction Probar HMI BMW also appeared. The availability of that action depends on the capabilities notified by the bootstrap after opening.

## Per-plugin menus without Apps

The control profile generated with `python tools/build_routes_lab.py --control` showed Ajustes CFW, Demo native and Demo exec as sibling entries in CD/Multimedia, without Apps. On IDEmu cold boot, CFS.so, R00.so, R01.so and a single routes.so were verified as loaded before entering Ajustes. The initial absence of `/tmp/cfw-exec-demo.ok` was confirmed. After selecting Demo exec, turning one position up and pressing Abrir Demo exec (Open Demo exec), Lanzamiento solicitado (Launch requested) appeared and `cat /tmp/cfw-exec-demo.ok` returned `Demo exec OK`. This last step demonstrates execution of the SH4 binary. The launch label alone only indicates that the shell accepted the request.

The host suite passed with the Abrir access in the options of the installed app, including minimum version validation. The four generator tests passed with both ZIPs, the mapping of Apps to Multimedia and the two plugin classes. This image does not prove the creation of new BMW entries on the fly nor the startup of a module with autostart=1.

## 0.8.7 language

Open Settings > CFW and N57 Monitor with the CIC set to Spanish, then English. Check mmi.language in the log (004 for Spanish) and verify Back, management, status and the native plugin page. Before RHMI is available, the installer displays both languages. Vehicle validation pending.

## 0.8.8 production packaging

The USB allowlist excludes example apps and shared LVGL/UI. Check both clean installation and upgrade with existing libraries. Verify N57 overlay startup, focus changes, Back and restoration of the native display on hardware. Host tests use simulated mounts and reboot.
