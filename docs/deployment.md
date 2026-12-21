# Installation, logs and recovery

## The USB installer

Same mechanism as Android Auto's: the CIC runs `/fs/usb0/copie_scr.sh` when the stick is inserted with the CIC already booted.
`packaging/installer/copie_scr.plain.sh` is encoded with `tools/encdec_sh.py` at package time. `tools/build.py` generates
`out/pkg/usb/` and `out/CFW-<version>-usb.zip`; extract it at the root of a FAT32 stick. **The build never deploys to a car.**

```text
copie_scr.sh        encoded installer
LEEME.TXT
CFW/                CFW.so CFW.xml CFW.manifest runtime.so pkg.sh cfwtool cfwsplash
                    libcicfw-gfx.so libcicfw-lvgl8.so.1 libcicfw-ui.so.1 LVGL-LICENCE.txt
                    R00.so..R03.so slot.xml slot.manifest      (app entry templates)
plugins/<id>/       plugins to install later from Settings > CFW (production USB ships none)
```

### What it does

1. Exports previous logs and, when present, `pkg.status` and `autostart.fail` to `CFWLOGS/` on the stick. With an empty file
   `CFW/logs_only` the run ends here: nothing is installed and the CIC does not reboot.
2. Compares files with `cfwtool verify` and copies and verifies the changed ones to the HDD, including the shared libraries and the
   licence.
3. Places `CFW.*` in `/mnt/EFS_RO/Hmi/data/ro/Plugins/CFW` (remounting the flash rw, then ro) and the XML and manifest in
   `/mnt/hbuser/*/ro/Plugins/CFW` if that tree exists. Before touching flash it checks `df -k` (at least 64 KiB free; an unreadable `df`
   continues with a warning) and saves the previous version in `CFWBACKUP/<n>/` on the stick, reusing an identical copy if there is one.
4. Builds the per-app entries ([menus](menus.md)): at most four, HDD apps first, templates filled with `cfwtool tmpl`.
5. Reboots (`cfwtool sysreboot`) **only if something changed**: `INSTALLED_REBOOTING` announces a reboot,
   `UP_TO_DATE_NO_REBOOT` does not. Wait for it to finish before testing.

The report is `CFWINSTALL.TXT` on the stick. The installer does not touch AAP or other plugins.

<p align="center"><img src="images/install-flow.svg" width="95%" alt="USB installer flow"></p>

### Progress screen

`CFW/cfwsplash` is the LVGL binary (`cicfw-gfx`) in `--progress /tmp/cfw_progress --owner /tmp/cfwsplash.owner` mode on the layer
manager, like `aapsplash`. The installer writes `"<pct> <TEXT>"` or `"ERR <text>"`; the splash exits on its own 4 s after 100 or ERR (or
30 s without a file, 20 min at most). Before rebooting or exiting the installer waits for it and, if it left its owner file, returns the
screen to the HMI with `cfwsplash --restore`. Without a prior `build_gfx.py` the package is built without splash (a warning).

### Uninstall

`CFW/uninstall` copies the previous flash and removes the flash entries (`CFW` and `R00`..`R03`), alternate copies, the runtime and
`routes.ini`. By default it **keeps apps, data and logs**. Adding `CFW/uninstall_apps` also deletes the whole `/mnt/hbdebug/cicfw/`
directory, including persistent data and logs, and the flash copy does not recover them.

## Flash and loading

`CFW.so`, `CFW.xml` and `CFW.manifest` go to `/mnt/EFS_RO/Hmi/data/ro/Plugins/CFW/`; the manifest uses the view
`/usr/Hmi/data/ro/Plugins/CFW/`. The entry is **Settings > CFW**. Each app gets an extra flash entry `Plugins/R00..R15`: only a manifest
(about 0.5 KiB) that loads `CFW.so`; its XML lives in `/mnt/hbdebug/cicfw/entries/`. Check `out/receipt.txt` for the current sizes; flash use must stay under 16 384 bytes for the bootstrap.

The bootstrap opens `/mnt/hbdebug/cicfw/runtime.so` on first focus (CFW or an app entry) or through the deferred load of the CFW entry
([autostart](plugins.md#autostart-autostart1)). The HDD layout is in [plugins](plugins.md#hdd-layout).

## Logs

The runtime logger writes under `/mnt/hbdebug/cicfw/logs/`: `framework.log` for the framework and `<id>/plugin.log` per plugin.
`host->log` queues messages (queue of 64, may drop when full) and `spawn_logged` connects a child's stdout and stderr to the module's
file. Files accumulate sessions. The installer exports them to `CFWLOGS/framework.log` and `CFWLOGS/<id>/plugin.log` (old
`runtime.log` only if the modern log is missing).

To collect logs after a test, use `CFW/logs_only` before powering the CIC off. Archive the whole `CFWLOGS/` before a second export,
which reuses the destinations. Do not publish dumps that contain personal data.

## Troubleshooting

| Symptom | First check |
|---|---|
| Entry row missing | module version, framework ABI, `routes.ini`, `REMOTE_HMI=aktiv` |
| `HMI unavailable` | rejection by `hmi_page` or the boolean adapter; the message does not say which |
| `native page` and `enter pending`, no screen | navigation requested: check the installed XML, event 32, focus and BMW errors in `framework.log` |
| Page text changes but not the screen | the host accepted the publish; compare model values and look for HMI errors |
| Stays on the page after returning | note whether `Volver` or Back was used; search `visibility` and `return from module page` |
| Incomplete export | `LOG_COPY_FAIL` or `LOG_EXPORT_INCOMPLETE`; keep the originals and repeat |
| Reboot loop after installing a module | [autostart lock](plugins.md#autostart-autostart1): `cicfw-noautostart` on the stick |
| `EFS_FULL_NO_CHANGE`, `BACKUP_FAILED_NO_CHANGE`, `REMOUNT_RW_FAIL_NO_CHANGE` | flash untouched; also check the HDD version because its step runs first |
| `PLUGIN_WRITE_FAILED` | check the three flash files as a set |

## Recovering an installation

1. Keep the installer report, `pkg.status` and the flash copy in `CFWBACKUP/`.
2. Verify HDD, flash and alternate (`hbuser`) copies **separately**: the installer may have updated the HDD before a flash failure.
3. To go back to a known version, install its verified complete package; apps and their data are kept.
4. Never mix the XML of one version with the bootstrap of another.

There is no joint automatic rollback of flash and HDD. Updating only `runtime.so` does not provide features that need a new bootstrap
or XML; install the three flash files and the runtime together and reboot HmiMain after updating. If a module prevents boot, use the
autostart lock above.
