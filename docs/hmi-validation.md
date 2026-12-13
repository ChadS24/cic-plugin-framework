# Validation and operation of CFW 0.8.5

> Written for 0.8.5. From 0.8.6 replace "Apps" with the app's own entry (its `menu=` section) or **Ajustes > Ajustes CFW > Instalar y gestionar apps**, and use `out/CFW-0.8.6-usb.zip`. Entry checks: [hmi-routes](hmi-routes.md#normal-usb-package-cfw-086).

## What has been checked

| Evidence | Scope |
|---|---|
| CIC HIGH analysis | Firmware symbols and references described in [resources](abi/hmi-plugin-resources.md) |
| `test_modules` on host | With and without capability, entry from row 4, three tracks and Volver (Back), next action, pause, option and menu recovery with simulated focus |
| QNX SH4 build | ELF checks, budget and links of models, buttons and XML navigation from [build.py](../tools/build.py) |
| Exported SDK | Independent project generated, checked, compiled and packaged. Plugin hash validation and presence of `hmi_page` in the exported header |
| CIC and emulator | Loading this page in the real HmiMain, checking layout, interaction and return is missing. The earlier Apps and LVGL tests do not cover state 30 |

The host simulates the page function. It does not run the BMW adapter, symbol resolution on QNX or the HmiMain parser. The XML can pass the build and fail when integrated in the car.

## Reproduction from the checkout

Use Python 3.10+, host GCC and the QNX 6.3 SH4 toolchain with `QNX_HOST` and `QNX_TARGET`. See [SDK](sdk/agent-sdk.md) and [LVGL](sdk/lvgl.md). Run from the root and stop at any error.

```powershell
python tools/build_ui.py --host
python tools/build.py
python tools/run_host_tests.py
$destino = Join-Path (Split-Path (Get-Location) -Parent) ("sdk-hmi-" + [guid]::NewGuid())
python tools/validate_agent_sdk.py --sdk-zip out/CFW-sdk.zip --output $destino
Get-Content out/receipt.txt
Get-FileHash out/CFW-0.8.5-usb.zip -Algorithm SHA256
```

If `libcicfw-ui.dll.a` or `libcicfw-lvgl8.dll.a` are missing on Windows, check that the first step generated the Windows platform and repeat the build and tests. Do not replace libraries by hand. The ZIPs are local outputs ignored by Git. The SDK is for development and the USB ZIP for installation.

### Local reference receipt of 1512d58

| File | Bytes |
|---|---:|
| CFW.manifest | 522 |
| CFW.so | 7 984 |
| CFW.xml | 3 290 |
| Total in flash | 11 796 of 16 384 |
| runtime.so on HDD | 29 812 |
| native_demo.so on USB | 3 536 |

The build margin is 4 588 bytes. The CIC's actual free space and what is needed for temporaries are checked separately. Use the specific build's receipt for hashes and sizes. Line-ending formats can change the sizes.

## Installation and reboots

1. Keep the previous complete package and archive the logs already on the USB. Review the [integration requirements](deployment.md) and the [installer](../packaging/installer/copie_scr.plain.sh). The change from 0.8.4 affects flash and HDD. Updating only the runtime does not provide state 30.
2. To install, extract the USB ZIP to the FAT32 root. Verify `copie_scr.sh`, `CFW/` and `plugins/native-demo/plugin.ini` version 1.1.0. Check that there are no export or uninstall markers from another session.
3. Insert the USB with the CIC already booted. The installer uses `/fs/usb0` and leaves the report `CFWINSTALL.TXT` in the root. The installer exports previous logs, updates the HDD and compares the three flash files. If there is a previous installation and the flash changes, it tries to save a verified copy in `CFWBACKUP/<n>/` or reuse an identical one. This copy does not cover the HDD runtime.
4. If there were changes, `INSTALLED_REBOOTING` announces an **automatic CIC reboot**. `UP_TO_DATE_NO_REBOOT` indicates that no reboot is requested. Wait for the end of the installation before starting the test.
5. In Apps → Gestionar (Manage), install or update Demo native. The presence of the plugin on the USB does not prove its activation. Check the active version in the catalog or in `apps/native-demo/active`. If another version had been loaded in the same process, heed the pending-reboot warning. The loading of an already mapped module is not replaced hot.

## A test session

Carry out with the car parked. Record version, start time and result of each step. Photograph the screen on entering and after changing the track.

| Step | Operation | Expected result |
|---|---|---|
| 1 | Apps → Demo native → Probar HMI BMW (Test BMW HMI) | Title Demo HMI, Pista 1 (Track 1), Reproducir (Play), Repetir (Repeat), three tools and list |
| 2 | Select Pista 3 from the list | Label Pista 3 and track log entry |
| 3 | Next and previous tool | 3 → 1 → 3, actions 117 and 115 |
| 4 | Main button and center tool | Reproducir → Pausa (Pause) → Reproducir, actions 113 and 116 |
| 5 | Press Repetir twice | Visual change and return to the initial value, two actions 114 |
| 6 | Use Volver, reopen and use physical Back | Recover the demo's menu in both cases. Check that no inputs are lost |
| 7 | Try Pantalla completa (Full screen) and a key | Check return from terminalUI and the key counter. Return to Apps and open another module |

Do not expect sound. Note icons, texts, selection and real response separately. The demo keeps track, pause and repeat as long as the instance lives.

## Logs and diagnosis

The [logger](../src/runtime/log.c) writes under `/mnt/hbdebug/cicfw/logs/`. The runtime uses `framework.log` and the demo `native-demo/plugin.log`. `host->log` queues messages and `spawn_logged` connects the child's stdout and stderr to the module's file. The 64-entry queue may drop messages if it fills up. Sessions accumulate.

To collect the result after the test, use the installer with the empty file `CFW/logs_only`. This path ends after exporting, without installing or rebooting. Do it before powering off the CIC. Archive the complete `CFWLOGS/` before another export, which reuses the destinations. Do not publish dumps containing personal data.

| Symptom | What to check first |
|---|---|
| The row is missing | Version 1.1.0, host size, pointer and capability 4. Review bootstrap, map support and the version actually loaded |
| `HMI unavailable` | Rejection by `mod_page` or the boolean adapter. This message does not distinguish the cause |
| `native page` and `enter pending` without a screen | Navigation was requested. Verify installed XML, event 32, focus and BMW integration errors |
| `Pista N` without visual change | The host accepted the publication. Cross-check model 151 with the screen and look for HMI errors |
| `HMI action N` does not appear | Check whether the action is 113–117. The list uses 111 and records the track directly |
| It stays on returning | Note whether Volver or Back was used and search for `visibility` and `return from module page` in the framework log |
| Incomplete export | Review `LOG_COPY_FAIL` and `LOG_EXPORT_INCOMPLETE`. Keep the original files and repeat the collection |

## Update failure

Save the installer log and the previous copy. If `EFS_FULL_NO_CHANGE`, `BACKUP_FAILED_NO_CHANGE` or `REMOUNT_RW_FAIL_NO_CHANGE` appears, also verify the HDD version because its installation runs before the flash phase. With `PLUGIN_WRITE_FAILED` check the three files as a set. To return to a known version use its verified complete package and keep the applications and their data. There is no joint automatic rollback of flash and HDD. See [deployment](deployment.md) before any recovery intervention.
