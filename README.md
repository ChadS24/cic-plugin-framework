# CIC Plugin Framework (CFW)

Standalone application framework for BMW CIC HIGH, QNX 6.3.x / SH4 little-endian.

<p align="center">
  <img src="docs/images/native-player.png" width="70%" alt="Native BMW HMI player page with cover art">
</p>
<p align="center">
  <img src="docs/images/n57-drive.png" width="49%" alt="N57 Monitor: drive">
  <img src="docs/images/n57-engine.png" width="49%" alt="N57 Monitor: engine">
  <img src="docs/images/n57-dpf.png" width="49%" alt="N57 Monitor: DPF regeneration">
  <img src="docs/images/n57-charts.png" width="49%" alt="N57 Monitor: charts">
</p>

*Top: native BMW HMI player page built with CFW (IDEmu emulator).
Bottom: [N57 Monitor](https://github.com/josemalm32/cic-n57-monitor), an LVGL app on CFW
(host preview with demo data, not car readings).*

A small, stable installation in flash (`CFW`) connects the original HMI with a
runtime updatable from the HDD. Applications and services reside on the HDD.
It requires no phone, PC or external server during operation.

## BMW menus

[Guide to the variant without Apps](docs/hmi-routes.md) · [Tests and limits](docs/validation.md) · [History](docs/history.md)

Each plugin has an entry in its BMW section and management lives in Settings > CFW. In IDEmu, both plugin classes were verified with the lab ZIP (`tools/build_routes_lab.py`). Since 0.8.6 the normal USB package works the same way: the installer creates the entries from `menu=` in each `plugin.ini` (max. 4). Not yet tested in IDEmu or the car.

## Guides

[Lab of independent XMLs in IDEmu](docs/hmi-lab.md). Two BMW instances verified at boot. Hot registration pending.

[Version history, migration and tests per subsystem](docs/history.md)

- [Architecture, walkthrough of an action, API, example and compatibility](docs/hmi-native.md)
- [SH4 evidence and plan for an independent XML per plugin](docs/abi/hmi-plugin-resources.md)
- [Build, installation, testing, logs and recovery](docs/hmi-validation.md)

## Status (0.8.8)

| Part | Status |
|---|---|
| Language | RHMI model 238 (mmi.language) on open. Spanish for 4, English otherwise. Bilingual installer before RHMI starts. Host tested, vehicle pending. |
| [Menu layout](docs/hmi-routes.md) | 0.8.8 production USB: Settings > CFW; the USB installer creates up to 4 entries (R00..R03) in each plugin's BMW section (`menu=`). Host installer tests and SH4 build; IDEmu and car **pending** |
| [Icons](docs/cic-resources.md) and [BMW components](docs/cic-components.md) | Local gallery, 2,821 IDs and 45 generation rules |
| [Lab player](docs/player-lab.md) | Separate build for IDEmu. BMW controls and simulated tracks |
| HLA and HLB lab | Independent loading and actions in IDEmu with external XML in RAM. Separate build only |
| Design, contracts, plan | written; see "Reading" |
| Bootstrap -> runtime contract (`include/cicfw/runtime.h`) | implemented, not frozen |
| Portable loader (`src/bootstrap/loader.c`) | host tests and retry/native loading in emulated QNX OK; car pending |
| Bootstrap `CFW.so` + `CFW.xml` + `CFW.manifest` | ELF/XML checks OK; 0.8.8: CFW in Settings plus generic app entries `R00`..`R03.so` (target from manifest name); up to 0.8.5 the Apps screen loaded the runtime on focus in emulator |
| Trampolines of reserved IDs (actions 110-117, data 230-243) | compiles; no car test |
| Runtime `runtime.so` (CFW 0.8.8, framework ABI 4) | CFW / Gestionar (Manage) / Opciones (Options) menu and one entry per app (`routes.ini`); SDK4 centralizes the framework's and each plugin's log |
| Plugins from USB (`plugin.ini`, `pkg.sh`) | install, repaint when finished and open the LVGL demo in emulator; robust deletion and `« Volver` host only; see [plugins](docs/plugins.md) |
| [Shared BMW page](docs/plugins.md#bmw-hmi-085) | 0.8.5 experimental, API and SH4 demo, host simulation, CIC pending |
| Native modules (`include/cicfw/module.h`) | V1 contract, `examples/native-demo`, "Reiniciar CIC" (Reboot CIC) row, autostart at power-on (`autostart=1`, bootstrap background loading); host tests and build only |
| LVGL gfx via layermanager | render, buffer alternation and output tested in emulated QNX; standalone lab demo only; car pending |
| Kit for agents and UI components | `out/CFW-sdk.zip`, CLI, graphical template and `.md` guides; shared UI for host and legacy development only; see [SDK for agents](docs/sdk/agent-sdk.md); vehicle pending |
| LVGL 8.3.11 | Static in the installer splash and N57 renderer. Shared LVGL and UI are excluded from the production USB. Existing libraries are preserved on upgrade. |
| Public graphical SDK `include/cicfw/gfx.h` | `libcicfw-gfx.so` without LVGL, exclusive per process, overlay ownership/recovery; 0.8.3: additive `present_rect` and a single staging per VFB; host tests and SH4 build; emulator/car pending |
| USB installer (`copie_scr.sh`, like AA's) | generic export to `CFWLOGS/`; `CFW/logs_only` exports without installing or rebooting; car **pending** |
| [MOIP diagnosis](docs/diag-moip.md) (`include/cicfw/diag.h`, `src/diag/moip.c`, `moipq`) | read-only allowlist; host framing tests with JBE bytes from the car and a fake MOIP server; SH4 build. Car 1.8: K-CAN ECUs answer (JBE, CAS, KOMBI); PT-CAN only with tester F7/FA (default F7): DDE answers KWP; not yet exported in runtime/SDK |
| Car test | **pending** |
| Android Auto as a native module | pending (`cic-aa-plugin` is not touched) |

See [validation](docs/validation.md) for the distinction between host checks and vehicle tests. Consult `out/receipt.txt` for current sizes and hashes. An app from another repository consumes the public headers and
`/mnt/hbdebug/cicfw/libcicfw-gfx.so`; it does not copy `src/gfx` nor need to link BMW.
Autostart waits for the bootstrap's first capability negotiation;
modules receive the final capabilities during `init` (host regression).
See [SDK3 graphics/input](docs/sdk/gfx-input.md). N57 Monitor lives in its repository,
it is not part of the framework. Without `addHandlerWithMap` the menu remains available,
but the capabilities of normalized keys/focus are published as zero.

## Structure

```text
include/cicfw/runtime.h        C contract bootstrap -> runtime (public)
include/cicfw/module.h         C contract runtime -> native module (public)
src/cic/cic_plugin_abi.h       private BMW/CIC declarations (bootstrap/adapter only)
src/bootstrap/loader.{h,c}     loading state machine, portable, host-testable
src/bootstrap/bootstrap.cpp    native plugin: factory, Apps focus, background loading, trampolines, destroy
src/bootstrap/reserved.h       reserved IDs of CFW.xml (+ id -> modelType table)
src/runtime/runtime.c          runtime: menu, open apps, install/delete, reboot
src/runtime/{menu,catalog,plugin_ini}.c  pure logic of the menu, catalog and plugin.ini
src/runtime/modules.c          loading and calls of native modules
src/runtime/cic_hmi.c          HMI adapter (dlsym of BMW classes)
packaging/hdd/pkg.sh           installer/uninstaller (separate process)
packaging/plugins/lvgl-demo/   plugin.ini of the LVGL demo
examples/native-demo/          example native module
packaging/flash/CFW.*          XML and manifest installed in flash
tests/host/                    C89 host tests (loader, plugins, modules, gfx)
tools/build.py                 SH4 cross-build, strip, checks and receipt
tools/check_elf.py             ELF checks without toolchain
tools/run_host_tests.py        compiles and runs host tests
packaging/installer/           USB installer (copie_scr.plain.sh, encoded when packaging)
src/tools/cfwtool.c            installer helper: verify and sysreboot
tools/encdec_sh.py             copie_scr.sh encoder (copy of the one in cic-aa-plugin)
src/gfx/                      LVGL, framebuffer and private GF/lmgr adapter
tools/build_gfx.py             standalone HDD demo; --host-test for in-memory render
docs/                          design, ABI, contracts, deployment, validation, plan
```

## Usage

Host tests with GCC. Prepare the UI libraries before the full suite.

```powershell
python tools/build_lvgl.py --host
python tools/build_ui.py --host
python tools/run_host_tests.py
```

Cross-build (QNX 6.3 SH toolchain `ntosh-*-3.3.5`; `QNX_HOST`/`QNX_TARGET`,
default `C:/QNX630/...`, same as cic-aa-plugin):

```powershell
python tools/build_gfx.py
python tools/build.py
```

Output in `out/` (ignored by git): `out/pkg/flash/CFW/`, `out/pkg/hdd/cicfw/`,
`out/pkg/usb/` (installation USB with `copie_scr.sh`, `CFW/` and `LEEME.TXT`; also
`out/CFW-<version>-usb.zip` to extract at the root of a FAT32) and
`out/receipt.txt` with sizes, SHA256 and check results. The build fails if:
the ELF is not SH4/ELF32/LE/ET_DYN; `pluginAppInfo` is not 20 B or +12/+16 do not
point to create/destroy; there are dependencies other than libc and the BMW
libraries linked via stubs; `addDataUpdateHandler` is imported directly; there are
static constructors; the IDs of `CFW.xml` do not match `reserved.h`; or flash > 16384 B.
Link stubs are never packaged. **build.py does not deploy anything to the car.**

Standalone graphical demo (LVGL 8.3.11 pinned by commit/SHA256, MIT license):

```powershell
python tools/build_gfx.py --host-test
python tools/build_gfx.py
```

Generates `out/cicfw-gfx-demo.zip`: HDD executable, manual launcher with recovery,
license and receipt. The production USB uses only the installer splash from this build.
See [usage, graphical ABI and real pending items](docs/gfx-lvgl.md).

## Reading

- [Design and decisions](docs/superpowers/specs/2026-12-02-cic-framework-design.md)
- [CIC ABI and provenance](docs/abi/cic-sh4.md)
- [Comparison with the working plugin](docs/plugin-comparison.md)
- [Framework contracts](docs/sdk/contracts.md)
- [Deployment and recovery](docs/deployment.md)
- [Validation and limits](docs/validation.md)
- [References and reuse limits](docs/references.md)
- [Implementation order](docs/superpowers/plans/2026-12-02-cic-framework.md)
- [Standalone LVGL port](docs/gfx-lvgl.md)
- [MOIP diagnosis (read-only)](docs/diag-moip.md)
- [Rules for agents](AGENTS.md)

## Main decisions

- Name `CFW` (3 letters, like `AAP`/`CMD`, the only names proven in the car).
- The XML (`DescFile`) is read when HmiMain starts, before the HDD is guaranteed: it lives in
  flash as a reserved **generic** XML, never one per app.
- The bootstrap registers all the handlers (trampolines) in the factory; the runtime
  never calls `addHandler`.
- `exec` runs in a separate process. `native` shares HmiMain and requires
  trust. The two levels of native access in the initial design remained
  as a proposal. See [contracts](docs/sdk/contracts.md).
- Own graphics: separate process with LVGL on the layermanager (path already proven in
  the car by the AA installer's splash).
- Android Auto (`cic-aa-plugin`) is not modified in this work; its port will be a
  native module with the same menu (module rows + reserved terminalUI 20).
- Plugins (user decision): minimal `plugin.ini`; install, update if the
  version differs and delete from the menu; the label only shows errors.

The public SDK is a versioned C API; implementations can be written in
C++ compatible with the SH4 compiler (no STL, exceptions or RTTI at the boundary).
EDIABAS will be an optional independent service. Distribution, licenses and
attributions will be fixed before incorporating code from other projects (e.g. LVGL).

## Production graphics

CFW 0.8.8 installs the graphics provider and native runtime. Plugins that use LVGL must include a compatible static copy in their own renderer and ship its license. Keep LVGL out of the native adapter and recovery process. N57 Monitor 0.3.9 uses this layout after the white screen observed with shared LVGL.

The production USB has no example apps. Supply each plugin separately under `plugins/<id>/`. Existing copies of the previous shared UI libraries are preserved during upgrades. Check third-party plugins before installing on a clean system.

## Development and compatibility

The [agent kit](docs/sdk/agent-sdk.md) and [shared LVGL contract](docs/sdk/lvgl.md) remain available for host tests and previous installations. The current graphical template links shared UI libraries. Its SH4 output requires those legacy libraries and is unsuitable for a clean 0.8.8 installation. Do not copy the SDK to the vehicle.
