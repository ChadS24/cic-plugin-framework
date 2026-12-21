# CIC Plugin Framework (CFW)

Standalone application framework for the BMW CIC HIGH head unit (QNX 6.3.x, SH4 little-endian). It adds a **Settings > CFW**
menu, installs apps from a USB stick onto the HDD and gives each app its own BMW menu entry. Apps are native modules or separate
processes with their own graphics. Nothing needs a phone, a PC or a server while driving.

<p align="center">
  <img src="docs/images/native-player.png" width="70%" alt="Native BMW HMI player page built with CFW (IDEmu emulator)">
</p>
<p align="center">
  <img src="docs/images/n57-drive.png" width="49%" alt="N57 Monitor: drive page">
  <img src="docs/images/n57-engine.png" width="49%" alt="N57 Monitor: engine page">
  <img src="docs/images/n57-dpf.png" width="49%" alt="N57 Monitor: DPF regeneration">
  <img src="docs/images/n57-charts.png" width="49%" alt="N57 Monitor: charts">
</p>

*Top: a native BMW HMI page built with CFW (IDEmu emulator, simulated tracks). Bottom:
[N57 Monitor](https://github.com/josemalm32/cic-n57-monitor), an LVGL app on CFW (host preview with demo data, not car readings).*

## How it fits together

<p align="center"><img src="docs/images/architecture.svg" width="95%" alt="CFW architecture"></p>

A small, stable **bootstrap** in flash (`CFW.so`, `CFW.xml`, a manifest, under 16 KiB) connects HmiMain to a **runtime on the
HDD** that can be updated without touching flash. The runtime owns the menu, the catalog, the installer driver and the native
modules. Graphical apps run in their own process and draw on the layer manager overlay.

| You want to | Read |
|---|---|
| Write an app | [Plugins](docs/plugins.md), [BMW page](docs/hmi-page.md), [Agent kit](docs/sdk/agent-sdk.md) |
| Draw your own UI | [Graphics and input](docs/sdk/gfx-input.md), [Shared LVGL](docs/sdk/lvgl.md), [Standalone demo](docs/gfx-lvgl.md) |
| Query ECUs from the CIC | **[MOIP diagnosis API](docs/moip-api.md)** |
| Install or recover | [Deployment](docs/deployment.md), [Menus](docs/menus.md) |
| Understand the design | [Architecture](docs/architecture.md), [SDK contracts](docs/sdk/contracts.md), [CIC SH4 ABI](docs/abi/cic-sh4.md) |
| Know what is proven | [Status and validation](docs/status.md), [Changelog](docs/changelog.md) |

[Native list navigation](docs/sdk/contracts.md#native-list-navigation) covers direct launch, installation,
iDrive BACK and the optional callback for modules with internal pages.

## Status (0.8.16)

**Nothing of the framework as a whole has passed a car gate yet.** Host tests and the SH4 build pass; parts have run in the IDEmu
emulator; the diagnosis transport has answered in an E90. [Status](docs/status.md) lists every component by evidence level.

| Part | State |
|---|---|
| CIC language on native module open | Model 238 replay, vehicle retest pending |
| Settings > CFW > Logging | Off by default, stored on HDD. Reopen running plugin processes after changing it. |
| TerminalUI visible before same-route open | Host regression test, vehicle pending |
| Menu cleanup without a shell rmdir command | CIC fix, vehicle retest pending |
| Direct native entries and optional module-owned Back row | host test, vehicle pending |
| Bootstrap, runtime, loader, native modules, BMW page | host and SH4 build; emulator for most; car pending |
| Package copy verification, sync and completion checks | host worker tests, vehicle pending |
| Installed-only BMW menu, refreshed by package operations | simulated HDD, flash and USB tested, vehicle pending |
| USB installer, per-app entries (`R00..R03`), uninstall, logs export | host (simulated mounts) and SH4 build; car pending |
| Graphics provider and installer splash (LVGL 8.3.11, MIT) | host, build, emulator; the AA splash path it reuses is car-proven |
| Language follows the CIC (Spanish for model 238 value 4, English otherwise) | host; car pending |
| **MOIP diagnosis (read-only), `moipq`** | host tests; **JBE, CAS, KOMBI and DDE answered in the car** |
| Agent kit (`out/CFW-sdk.zip`) | host and build; car pending |

## Diagnosis from inside the CIC

```c
#include "cicfw/diag.h"

CicFwMoip m; CicFwDiagFrame reply; unsigned nrc;
if (!cicfw_moip_open(&m, 0, cicfw_clock_ms() + 10000u)) {            /* tester 06/F7 */
    unsigned char req[] = { 0x1A, 0x80 };                             /* KWP identification */
    if (cicfw_diag_query(&m, 0x12 /* DDE */, req, sizeof req, &reply, &nrc, 3000, 5000) == 0)
        /* reply.bytes[0] == 0x5A */;
    cicfw_moip_close(&m);
}
```

Allowlist (reads and clear-all-DTC), blocking I/O off the HMI thread, no cable. Wire protocol, tester instances, results per ECU and the
`moipq` tool are in the [MOIP API](docs/moip-api.md).

## Build and test

Prerequisites: Python 3.10+, host GCC and, for the car build, the QNX 6.3 SH toolchain (`ntosh-*-3.3.5`; `QNX_HOST` and
`QNX_TARGET`, default `C:/QNX630/...`, same as `cic-aa-plugin`).

```powershell
python tools/build_lvgl.py --host
python tools/build_ui.py --host
python tools/run_host_tests.py
python tools/build_gfx.py
python tools/build.py
```

Outputs go to `out/` (ignored by Git): `out/pkg/flash/CFW/`, `out/pkg/hdd/cicfw/`, `out/pkg/usb/` (installer, `CFW/`, `LEEME.TXT`),
`out/CFW-<version>-usb.zip` to extract at the root of a FAT32 stick, `out/CFW-sdk.zip` and `out/receipt.txt` with sizes, SHA-256 and
check results. The build fails on any SH4/ELF/descriptor/flash-budget violation ([status](docs/status.md#reproducing-the-checks)).
**`build.py` never deploys anything to a car.** Link stubs are never packaged.

## Repository layout

```text
include/cicfw/            public C headers: runtime.h, module.h, gfx.h, ui.h, lvgl.h, diag.h
src/cic/cic_plugin_abi.h  private BMW/CIC declarations (bootstrap and adapter only)
src/bootstrap/            loader (portable, host-testable), bootstrap.cpp, reserved.h
src/runtime/              runtime.c, menu, catalog, plugin_ini, modules.c, cic_hmi.c (BMW adapter)
src/gfx/                  LVGL, framebuffer, private GF/layer-manager adapter
src/diag/                 MOIP diagnosis transport and the moipq tool
src/tools/cfwtool.c       installer helper: verify, template fill, sysreboot
packaging/                flash XML and manifest, installer script, hdd/pkg.sh
sdk/                      agent kit sources (exported to out/CFW-sdk.zip)
examples/                 native-demo (module) and hmi-lab (emulator labs)
tests/host/               host tests (C89/C99 and Python)
tools/                    build.py, build_gfx.py, run_host_tests.py, check_elf.py, encdec_sh.py ...
docs/                     documentation
```

## Documentation index

| Topic | Documents |
|---|---|
| Design | [architecture](docs/architecture.md), [SDK contracts](docs/sdk/contracts.md), [plugin comparison](docs/plugin-comparison.md), [references](docs/references.md) |
| Apps | [plugins](docs/plugins.md), [menus](docs/menus.md), [BMW page](docs/hmi-page.md), [agent kit](docs/sdk/agent-sdk.md) |
| Graphics | [gfx and input](docs/sdk/gfx-input.md), [shared LVGL](docs/sdk/lvgl.md), [standalone demo](docs/gfx-lvgl.md) |
| Diagnosis | [MOIP API](docs/moip-api.md) |
| Operation | [deployment](docs/deployment.md), [status](docs/status.md), [changelog](docs/changelog.md), [emulator labs](docs/lab.md) |
| Firmware research | [CIC SH4 ABI](docs/abi/cic-sh4.md), [per-plugin XML](docs/abi/hmi-plugin-resources.md), [components](docs/cic-components.md), [icons](docs/cic-resources.md) |

## Rules

See [AGENTS.md](AGENTS.md). In short: distinguish host, build and car evidence; never include firmware, PRG files or keys in Git;
HMI calls stay on the HMI thread and blocking I/O stays off it; the flash loader contains no diagnosis, graphics or catalog; and a
build never deploys to a vehicle. Android Auto (`cic-aa-plugin`) is not modified from here.

## License

The original software is available under the [PolyForm Noncommercial License 1.0.0](LICENSE.md).
You may use, modify and share it for noncommercial purposes under those terms.
For commercial use, including sales, paid installations and bundling with a paid product
or service, contact [josemalm32](https://github.com/josemalm32) for a separate license.

See [NOTICE.md](NOTICE.md) for the required attribution and third-party terms.
