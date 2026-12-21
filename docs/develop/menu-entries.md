# BMW menu entries

How CFW puts **Settings > CFW** and one entry per app into the BMW menus. For what the user sees, read
[using CFW](../user/using-cfw.md).

## Choosing the section

An app picks its BMW section with `menu=` in its [`plugin.ini`](plugins.md#pluginini):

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

Sections (case-sensitive): `Multimedia` (default, also for empty or `Apps`), `VehicleInformation`, `Settings`, `Navigation`,
`Radio`, `Phone`, `OnlineServices`, `Addressbook`. The entry icon is the one BMW uses for that section
([components](../research/cic-components.md)).

| Field | Effect on the entry |
|---|---|
| `id` | stable key of the app folder, the entry and `routes.ini` |
| `name` | entry title, up to 31 bytes |
| `menu` | BMW section |
| `type`, `lib`, `exec` | a native app opens directly; an exec app shows `Open <name>` |
| `min_framework` | the entry refuses to open an app that needs a newer CFW |

## What is on the CIC

```text
/mnt/EFS_RO/Hmi/data/ro/Plugins/          (flash)
  CFW/CFW.so  CFW/CFW.xml  CFW/CFW.manifest     Settings > CFW, and the bootstrap of every entry
  R00/R00.manifest                               app entry 0: loads CFW/CFW.so
  ...
  R15/R15.manifest                               app entry 15

/mnt/hbdebug/cicfw/                       (HDD)
  entries/R00.xml ... R15.xml                    XML of each app entry
  routes.ini                                     R00=<app id>, R01=<app id>, ...
```

- **One binary.** Every manifest loads the same `CFW.so`. HmiMain maps it once and calls its factory once per manifest. Each call
  keeps its own state, and the manifest name chooses the route: `CFW` is Settings, `Rnn` is the app listed for it in `routes.ini`.
- **Small flash footprint.** An app entry is one manifest of about 0.5 KiB. The flash budget of `CFW.*` is 16 KiB.
- **XML on the HDD.** The XML of `CFW` stays in flash, so Settings works even without the HDD. The XML of an app entry is on the HDD.
  If HmiMain starts before the HDD is mounted, the entry starts later, on the HMI thread, as soon as its XML is there (the same
  technique as the CarPlay plugin of bmw-cic-mmi: `PluginApp::start` and `activate` are wrapped per entry).
- **Up to sixteen entries** (`R00`..`R15`). More apps are still reachable from Settings > CFW > Manage > Options > Open.

## How entries are generated

The USB installer and the package worker (`pkg.sh`, run by Settings after install, update or removal) share
[`slots.sh`](../../packaging/hdd/slots.sh):

1. Read `plugin.ini` of every app installed on the HDD (`apps/<id>/active`).
2. Map `menu=` to a section.
3. Fill the templates `slot.xml` and `slot.manifest` with `cfwtool tmpl` (the CIC has no `sed`) using the section and `name=`.
4. Write `Plugins/Rnn/Rnn.manifest` to flash and to the alternate `hbuser` tree, `entries/Rnn.xml` and `routes.ini` to the HDD.
   Remove the entries of removed apps.

Entries are regenerated from the installed apps every time; they are never backed up. A changed set of entries reboots the CIC
(installer) or asks for a restart (Settings). Installing 0.9 or later also removes the `Rnn.so` and `Rnn.xml` flash files of
earlier versions.

| Line in `CFWINSTALL.TXT` or `menu.log` | Meaning |
|---|---|
| `SLOT`, `SLOTS_INSTALLED`, `SLOTS_SAME` | entries written or unchanged |
| `SLOT_REMOVED`, `ENTRY_XML_REMOVED` | the entry of a removed app was deleted |
| `SLOT_LIMIT` | more than sixteen apps |
| `EFS_FULL_NO_SLOTS` | less than 64 KiB plus 2 KiB per entry free in flash; entries skipped |

## How the runtime is shared

All entries load the same `runtime.so`. The first attach prepares the catalog and the module environment, the following ones
share it. When the focus moves to another entry, `cf_hmi_bind` points the models at that entry's BMW object; actions of the other
entries are ignored. Only the `CFW` entry runs the background start used by [autostart](plugins.md#autostart-autostart1).

- A native app opens on focus, also right after installation. iDrive BACK leaves it; no extra launcher row is added.
- An exec app starts only when **Open** is pressed, so returning to the entry never spawns a second process.
- The app id is resolved and the minimum framework version is checked every time the entry opens.
