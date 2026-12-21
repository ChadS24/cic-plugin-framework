# BMW menu entries

## 0.8.16 native module language

CFW sends the last known CIC language as model 238 on native app open, reopen and autostart, before rendering rows. Read it through parcel_bytes. If the language is still unknown, the module keeps its default until a live update arrives.

## 0.8.15 logging

Settings > CFW > Logging toggles /mnt/hbdebug/cicfw/logs.on (absent by default). Framework and plugin messages follow the setting immediately. Child output and package traces follow it at launch, so reopen active plugins to switch their output. Existing files are retained. The USB installer report and pkg.status remain available for installation and recovery.

## 0.8.14 terminalUI focus

During fullscreen entry, a visible notification can precede a repeated open on the same route. Ignore that first open within one second of entry. A key, hide, explicit exit or route change ends the guard. Vehicle retest pending.

## 0.8.13 menu cleanup

The CIC lacks the rmdir command. The USB installer and package worker use cfwtool to remove empty menu directories. USB menu sync failure exits with code 88 before success or reboot. Vehicle retest pending.

CFW has no "Apps" container. The flash `CFW` entry is **Settings > CFW** and each plugin gets its own entry in the BMW
section named by its `menu=` key, up to sixteen entries (`R00` to `R15`). Plugins are managed from Settings > CFW.

## Navigation

| Entry | BMW section | On focus |
|---|---|---|
| CFW | Settings | Install and manage apps. Offers a CIC reboot when menu entries or native modules change |
| `<plugin name>` (R00..R15) | the plugin's `menu=` | `Abrir <name>` for an `exec` app; a `native` app opens its page directly |

Inside **Instalar y gestionar apps**: USB plugins that are not installed carry a `+`; installed ones with another version on the USB
carry a dot. A new one starts installing when selected. An installed one opens Options (Open, Update, Delete, Back). `Borrar`
runs when pressed. Reboot asks for a second selection. `Abrir` also lets you use a new installation before its BMW entry exists
or if BMW disables its destination.

## Requirement: `REMOTE_HMI`

The plugin menus appear only when the HMI coding has `REMOTE_HMI=aktiv`. Check this before diagnosing a missing entry. The
`codingtool` of the analysed firmware advertises `set` but answers `Writing of Coding Values not allowed`, so CFW includes no
coding writer: activation in the car is done with the coding procedure suited to the CIC.

## How entries are generated

The CFW installer and the package worker share the following procedure:

1. reads `plugin.ini` of the apps installed on the HDD (`apps/<id>/active`) only,
2. maps `menu=` (empty or `Apps` means Multimedia),
3. fills the templates `slot.xml` and `slot.manifest` with `cfwtool tmpl` (the CIC has no `sed`), using the section from `menu=`
   and the title from `name=`,
4. writes only `Plugins/Rnn/Rnn.manifest` into flash and the alternate `hbuser` tree, the entry XML into
   `/mnt/hbdebug/cicfw/entries/Rnn.xml`, removes stale slots (and the `Rnn.so`/`Rnn.xml` flash files of releases before 0.9),
   and writes `routes.ini` (`Rnn=<plugin id>`) on the HDD.

Every entry manifest loads the flash `CFW.so`. HmiMain maps it once and calls its factory once per manifest; each call keeps its
own state, and the manifest name picks the route (`CFW` is Settings, `Rnn` a plugin). An entry whose XML is not on the HDD yet
when HmiMain starts is started later, on the HMI thread, once the file appears (same approach as the CarPlay shim of
bmw-cic-mmi). CFW keeps its own XML in flash so Settings works without HDD. The runtime reads `routes.ini` once per HMI
session, retrying if the HDD is unavailable.

| Result line in `CFWINSTALL.TXT` | Meaning |
|---|---|
| `SLOT`, `SLOTS_INSTALLED`, `SLOTS_SAME` | entries written or unchanged |
| `SLOT_REMOVED` | an entry of a removed app was deleted |
| `SLOT_LIMIT` | more than sixteen apps; the rest are reachable from Settings > CFW > Options > Open |
| `EFS_FULL_NO_SLOTS` | `df` reported less than 64 KiB plus 2 KiB per entry; entries skipped, apps still reachable from CFW |

Each entry costs one manifest (about 0.5 KiB) of flash. A changed set of entries reboots the CIC. Entries are regenerated, never backed up.
Settings refreshes entries after installation, update and removal using tools cached in `cicfw/menu`.
Wait for completion and restart the CIC to reload BMW labels. The active HMI retains its original route mapping until restart.
If synchronization fails, inspect `cicfw/menu.log` and rerun the CFW installer. Uninstall (`CFW/uninstall`) removes the entries, their `hbuser`
copies and `routes.ini`.

## Choosing a section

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

Sections: `Multimedia`, `VehicleInformation`, `Settings`, `Navigation`, `Radio`, `Phone`, `OnlineServices`, `Addressbook`
(case-sensitive). The entry icon depends on the BMW rule for the section; see [cic-components](cic-components.md).

| Field | Used by | Effect |
|---|---|---|
| `id` | catalog and installer | stable key of the folder, the entry and `routes.ini` |
| `name` | catalog and installer | entry title, up to 31 bytes; updated when the package is updated |
| `menu` | installer | selects the BMW section |
| `type`, `lib`, `exec` | runtime | module load versus process launch |
| `min_framework` | runtime | refuse to open a version that needs a newer ABI |
| `autostart` | runtime | native only; does not change the menu destination |

## How the runtime is shared

Each bootstrap (`CFW.so`, `R00`..`R03`) has a private route context and the same models, actions and states of `CFW.xml`. Only
the CFW entry schedules the background start when its BMW instance is created. All of them load the same `runtime.so`: the first
attach initialises the catalog and the module environment, the following ones share it. When focus changes, `cf_hmi_bind`
points the models at the active BMW object and capabilities are restored; actions of the other instances are ignored; the last
close releases the modules. The routes mode is enabled by `CF_ROUTES`.

Dedicated installed native entries open directly on focus and after installation.
Use iDrive BACK to exit. The runtime does not append a row leading to the launcher.
Missing apps point to Settings > CFW. Load failures still allow manual retry.

Navigation shares a single active page. The plugin id is resolved at each opening and the minimum framework version is checked.
No application is registered hot and the public BMW objects of the SDK are unchanged. For an `exec` entry the process starts only
when **Abrir** is pressed, so regaining focus never spawns a process; the label `Lanzamiento solicitado` only means the shell
accepted the request, so check an effect of the program itself.

## Checking a dedicated entry

1. Open an installed native app from its BMW section. Check that its list appears without selecting Open.
2. Enter a child page. Its own Back action should return one level. Use iDrive BACK to leave the app.
3. Launch through Settings > CFW > Manage > Options > Open and check the management exit on the root page.
4. For an existing route with no installed app, check that only a hint appears even with the package on USB.
   After a successful installation on that entry the runtime attempts to open the native app.
5. Check an executable entry separately. It must still wait for Open.

## Troubleshooting

| Symptom | Check |
|---|---|
| No CFW entry at all | `REMOTE_HMI=aktiv` coding; flash files `CFW.so/xml/manifest` present |
| An "Apps" entry appears | an old CFW manifest remains from before 0.8.6; remove it and reinstall |
| App not in Manage | folder name, `active`, version, descriptor and permissions |
| Entry shows "No instalada" | the app is not installed; insert the USB or use Manage |
| Entry missing after installing an app | restart after installation and check the sixteen-entry limit and that `/mnt/hbdebug/cicfw/entries/Rnn.xml` exists |
| USB not listed | `plugins` folder on `usb0` or `usb1`; each descriptor valid; a different version may be older than the installed one |
| Runtime not available | HDD mount, path `/mnt/hbdebug/cicfw/runtime.so` and mapped libraries |
