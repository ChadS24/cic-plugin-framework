# Status and validation

## 0.8.16 native module language

CFW sends the last known CIC language as model 238 on native app open, reopen and autostart, before rendering rows. Read it through parcel_bytes. If the language is still unknown, the module keeps its default until a live update arrives.

## 0.8.15 logging

Settings > CFW > Logging toggles /mnt/hbdebug/cicfw/logs.on (absent by default). Framework and plugin messages follow the setting immediately. Child output and package traces follow it at launch, so reopen active plugins to switch their output. Existing files are retained. The USB installer report and pkg.status remain available for installation and recovery.

## 0.8.14 terminalUI focus

During fullscreen entry, a visible notification can precede a repeated open on the same route. Ignore that first open within one second of entry. A key, hide, explicit exit or route change ends the guard. Vehicle retest pending.

## 0.8.13 menu cleanup

The CIC lacks the rmdir command. The USB installer and package worker use cfwtool to remove empty menu directories. USB menu sync failure exits with code 88 before success or reboot. Vehicle retest pending.

## 0.8.12

BMW entries follow active HDD packages. Settings synchronizes entries after package changes, including removal without USB. Restart the CIC to reload labels. Host simulation passed. Vehicle validation pending.

Package installation compares the staged tree with USB before activation. Settings waits for worker exit, checks the result and rescans the installed version. USB log export includes package phases and menu details.

## 0.8.11

Dedicated native entries show the module on focus and after installation.
Nonempty direct lists omit the launcher exit and skip the Back policy callback.
Settings retains Open and the optional [Back policy](develop/contracts.md#native-list-navigation).
Host tests cover routing and rows. The SH4 package passed build checks. Vehicle validation pending.

## 0.8.10

Added `CICFW_MOD_EV_BACK_POLICY` and `CICFW_BACK_PROVIDED` for module-owned Back or Cancel rows. The V1 layout is unchanged.

Three levels of evidence are never mixed: **host** (PC tests with GCC and mocks), **build** (SH4 cross-build, ELF checks, receipt)
and **car**. Emulated QNX (IDEmu) is reported on its own line when it was used. **No car gate has passed for the framework as a
whole**; individual car results are listed where they exist. A passing build is not compatibility with a vehicle.

## Components (0.8.8)

| Part | Host | Build | Emulator (IDEmu) | Car |
|---|---|---|---|---|
| Bootstrap `CFW.so` + `CFW.xml` + manifest, ABI and flash budget | pass | pass | loaded | pending |
| Portable loader (retry, attach, reject, shutdown) | pass | n/a | retry and native load | pending |
| Runtime `runtime.so`: menu, catalog, install driver (framework ABI 4) | pass | pass | install, repaint, open, delete | pending |
| Per-app BMW entries (`R00..R03`, `routes.ini`) | pass (installer) | pass | multi-instance verified with the lab ZIP | pending |
| Native modules (`module.h`): rows, select, events, autostart, reboot row | pass | pass | native page and counter | pending |
| [BMW page](develop/bmw-page.md) (`hmi_page`) | pass | pass | player lab page | pending |
| Language (RHMI model 238: Spanish for 4, else English; bilingual installer) | pass | pass | n/a | pending |
| Graphics provider `libcicfw-gfx.so`: render, VFB alternation, input queue, recovery | pass | pass | render and exit | pending (the AA splash path is car-proven) |
| LVGL 8.3.11 (static in the installer splash and in N57's renderer) | pass | pass | splash and demo | pending |
| USB installer: install, update, no-change, full flash, backup, uninstall, logs-only | pass (fake paths) | n/a | n/a | pending |
| Shared logging (framework and per plugin, child output) | pass | pass | n/a | pending |
| Agent kit (`CFW-sdk.zip`, CLI, graphical template) | pass | pass | n/a | pending |
| [MOIP diagnosis](develop/moip-api.md) (`diag.h`, `moipq`) | pass (framing, allowlist, fake server) | pass | n/a | **JBE, CAS, KOMBI and DDE answer** (2026-12-20) |

Not exported yet: the diagnosis API is static source, not part of `runtime.so` or the SDK zip.

## Known open points

- Order of focus and physical Back in the car after fullscreen and after a package operation.
- Hot registration of an app entry without restart; today entries are created by the USB installer and need a reboot.
- Overlay behaviour with PDC and MENU, and recovery after a renderer crash, in the vehicle.
- Page visibility event (11/23) registered like the AA plugin's, to recover the overlay after a phone call; AA proved it in the car (2026-12-18), CFW has only a host test of the parser.
- Camera / PDC guard (`runtime/camguard.c`): active application of `CHmiApplicationManager` (views 11..13) polled every 250 ms while a module owns the screen. Host-tested state machine and SH4 build; the HmiMain build rows are the AA plugin's (car-tested there, not in CFW). On a build without a row the guard stays off and the log says so. Key fallback (`runtime/focus.c`): the first terminalUI key after a focus loss resumes the overlay instead of reaching the module; host-tested only. No close delay: beter AA has none either (its hide is only deferred to the next tick).
- Rollback of flash plus HDD together is not implemented.
- Real EFS and CIC shell behaviour of the installer (mounts, `df`, rw remount) is simulated on the host.
- Third-party plugins are not isolated when `native`.

## Car evidence that exists

| Area | Result |
|---|---|
| AA installer splash on the layer manager | works; the path CFW's splash reuses |
| MOIP diagnosis, E90 N57 | JBE, CAS, KOMBI (tester F4) and DDE (tester F7 or FA) answer; see [MOIP API](develop/moip-api.md#car-evidence) |
| Static LVGL (the CFW demo) | renders correctly; the shared LVGL rendered white for N57 |
| CFW 0.8.6 entries with N57 | `init` arrives with capabilities at 0 and they come later; modules must start when they arrive |

## Reproducing the checks

```powershell
python tools/build_lvgl.py --host
python tools/build_ui.py --host
python tools/run_host_tests.py
python tools/build_gfx.py --host-test
python tools/build_gfx.py
python tools/build.py
Get-Content out/receipt.txt
```

`build.py` fails if the ELF is not SH4 / ELF32 / little-endian / `ET_DYN`, if `pluginAppInfo` is not 20 bytes or offsets 12 and 16 do not
point to create and destroy, if there are dependencies other than libc and the BMW libraries linked through stubs, if
`addDataUpdateHandler` is imported directly, if there are static constructors, if the ids of `CFW.xml` do not match `reserved.h` or if flash
exceeds 16 384 bytes. Link stubs are never packaged. Python 3.10+, host GCC and the QNX 6.3 SH4 toolchain (`QNX_HOST` and `QNX_TARGET`,
default `C:/QNX630/...`) are required.

Receipts in the car should carry firmware or profile, artifact hashes, space before and after and the exact observation.

## Host-only checks worth knowing

- Host tests simulate callbacks with mocks and do not invent BMW class layouts. ELF checks are separate from host tests.
- `test_modules` checks the first capability negotiation before autostart and that a later publication does not restart modules.
- The HIGH resource catalog (2 821 image ids, 2 707 unique combinations, 60 explicit uses, 45 rules) is reproducible with
  `python tests/host/test_cic_resources.py` (needs Pillow for decoding); see [cic-resources](research/cic-resources.md).
