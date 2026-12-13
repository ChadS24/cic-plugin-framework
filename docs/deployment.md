# CFW installation and recovery

See the [0.8.5 operations guide](hmi-validation.md) and the [history](historial.md) before using an old package.

## Coding for the HMI integration

Check `REMOTE_HMI=aktiv` before diagnosing the absence of `Apps`.
The user identifies this requirement. The native reader makes it possible to verify it with
`codingtool get gHMI fREMOTE_HMI`; the emulator's initial configuration returned
`vNICHT_AKTIV`. Do not confuse the standalone LVGL demo with loading the native plugin:
the former works independently of this integration.

The `codingtool` of the analyzed firmware advertises `set`, but it returns
`Writing of Coding Values not allowed` and code 3 when trying to write. The
framework does not include a coding writer. Activation in the vehicle is
done through the coding procedure appropriate to the CIC.

The 2026-12-03 test is limited to IDEmu's virtual EEPROM: full copy
of the coding (3072 B) and of the HMI block (120 B), change of a single field and a later
read `vAKTIV`. It was applied before starting HmiMain by means of a temporary
boot image; afterwards the emulator's original image was restored. This does not
demonstrate valid writing, signing, persistence or recovery of coding in a car.

## Flash and loading

`CFW.so`, `CFW.xml` and `CFW.manifest` are installed in `/mnt/EFS_RO/Hmi/data/ro/Plugins/CFW/`.
The manifest uses the view `/usr/Hmi/data/ro/Plugins/CFW/`.
The manager provides a [local connector](abi/hmi-plugin-resources.md) to the application.
The 0.8.5 receipt totals 11 796 bytes. Check the actual space separately.

The bootstrap opens `/mnt/hbdebug/cicfw/runtime.so` on receiving Apps focus
or requests its deferred loading. See [autostart](plugins.md#autostart-autostart1).
The runtime version selector remained a proposal. The current `active` selector
belongs to each plugin.

## Historical loading evidence

History in IDEmu: the runtime was loaded without restarting HmiMain after supplying the paths,
`attach` once and `open` repeated; the runtime fills the `raListModel` 103 list and
receives the chosen row (Parcel `u16 action + u32 row`). Paths backed in RAM or
in `/mnt/HBpersistence` (the latter breaks the emulated NOR with large files): it does not
validate an HDD or its persistence. Recipes in `out/prepare_*_test_boot.py` (temporary
coding hook; restore `ifs.bin` afterwards).

The reduced XML mentioned in the initial plans is not distributed.
The current version includes a shared description with 14 data-request
models. The historical list loading does not validate the new state 30.

## USB installer

Same mechanism as AAPlugin's: the CIC runs `/fs/usb0/copie_scr.sh`
(encoded with `tools/encdec_sh.py`) when the USB is inserted with the CIC already booted.
Source: `packaging/installer/copie_scr.plain.sh`; `build.py` generates `out/pkg/usb/` and
`out/CFW-<version>-usb.zip` (extract to the root of a FAT32).

```text
copie_scr.sh        encoded installer
LEEME.TXT
CFW/                CFW.so CFW.xml CFW.manifest runtime.so pkg.sh cfwtool and optional splash
                    libcicfw-gfx.so libcicfw-lvgl8.so.1 libcicfw-ui.so.1 LVGL-LICENCE.txt
plugins/            lvgl-demo, native-demo (installed later from Apps)
```

When the USB is inserted, the logs are exported and, if they exist, `pkg.status` and
`autostart.fail`. With `CFW/logs_only` the process ends here. The installation
compares the files with `cfwtool verify`, copies and verifies the changes on the HDD
(including the shared libraries and license listed below) and places `CFW.*`
in `/mnt/EFS_RO/Hmi/data/ro/Plugins/CFW` (remounting the flash rw and then ro again) and
`CFW.xml`/`.manifest` in `/mnt/hbuser/*/ro/Plugins/CFW` if it exists. Before changing
the flash it checks `df -k` (minimum 64 KiB free; if df is unreadable it continues with a warning) and
saves the previous version in `CFWBACKUP/<n>/`. It reboots (`cfwtool sysreboot`) only
if something changed. Report: `CFWINSTALL.TXT` on the USB. It does not touch AAP or other plugins.

To remove CFW, the marker `CFW/uninstall` requests a copy of the previous flash
and removal of the flash, the alternate copy and the runtime. By default it keeps apps,
data and logs. **Also adding `CFW/uninstall_apps` deletes the whole directory
`/mnt/hbdebug/cicfw/`**, including persistent data and logs. The flash
copy does not recover them. Review `CFWINSTALL.TXT` and the error indicators
even if a reboot occurs.

Progress screen: `CFW/cfwsplash` is the LVGL binary (`cicfw-gfx`) in
`--progress /tmp/cfw_progress --owner /tmp/cfwsplash.owner` mode, on the layermanager
like `aapsplash`. The installer writes `"<pct> <TEXT>"` or `"ERR <text>"`; the splash
exits on its own 4 s after 100 or ERR (or 30 s without a file, 20 min at most). Before
rebooting or on exit, the installer waits for the splash and, if it left its owner file,
returns the screen to the HMI with `cfwsplash --restore`. Without a prior `build_gfx.py` the
package comes out without a splash (warning in the build). Tested only on host (real LVGL render
of the splash and script with a fake splash).

## HDD

```
/mnt/hbdebug/cicfw/
  runtime.so
  libcicfw-gfx.so
  libcicfw-lvgl8.so.1
  libcicfw-ui.so.1
  LVGL-LICENCE.txt
  pkg.sh
  pkg.status, pkg.lock            operation state and lock
  autostart.fail                  temporary boot counter
  apps/<id>/active                selected version
  apps/<id>/<version>/plugin.ini  next to the plugin's executable or library
  data/<id>/                      version-independent storage
  logs/framework.log
  logs/<id>/plugin.log
```

The runtime starts the logger on attach. The files accumulate sessions.
The installer exports `CFWLOGS/framework.log` and `CFWLOGS/<id>/plugin.log`.
Only if the framework's modern log is missing does it look for the old `runtime.log`.
The destinations are reused. Archive each collection before repeating it.

## Recovering an installation

If a module prevents boot, use the [autostart lock](plugins.md#autostart-autostart1).
If an update fails, keep the report and the flash copy. Verify
HDD, flash and alternate copy separately. The installer may have updated
the HDD before the flash failure. Follow the [recovery procedure](hmi-validation.md#update-failure).
Do not mix one version's XML with another version's bootstrap.
