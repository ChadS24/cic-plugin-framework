# CIC Framework Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox syntax for tracking. No implementation is authorized merely by the existence of this document.

**Goal:** Minimal CIC loader and standalone applications loaded from HDD.

**Architecture:** Bootstrap in flash with a basic screen. Runtime and module SDK
on HDD; private CIC adapter and services outside the UI thread.

**Tech Stack:** QNX 6.3.x, SH4 little-endian, GCC 3.3.5, C/C++98, Python for host tools.

**Spec:** [Design](../specs/2026-12-02-cic-framework-design.md).

This plan describes gates in order. The exact binary contracts of the later
tasks are frozen after the feasibility tests of the first two;
do not implement the second phase assuming nonexistent car results.

## Global Constraints

- Total flash target: <= 16 KiB of stripped files, plus a measurement of real blocks.
- Each new application contributes zero files to EFS_RO.
- 32-bit pointers and unsigned int; SH4 little-endian.
- No BMW layout details are exposed to the apps.
- V1 does not offer hot unload.
- Do not modify or replace Android Auto in this work.

## Review Focus

- Missing or late HDD: base app and original HMI remain available.
- Runtime with wrong ABI: do not invoke callbacks or leave partial registrations.
- Shutdown with pending tasks: do not access destroyed app or instances.
- Wrong app metadata: reject without loading ELF or escaping its directory.
- Already loaded module replaced on HDD: session keeps the previous code until restart.

## Map of planned files (do not exist yet)

| Area | Files | Responsibility |
|---|---|---|
| Private ABI | `src/cic/cic_plugin_abi.h` | minimal CIC declarations, outside the public SDK |
| Bootstrap | `src/bootstrap/bootstrap.cpp`, `packaging/flash/CFW.*` | factory, fallback and runtime bridge |
| Build | `tools/build.py`, `tools/check_elf.py`, `tools/report_size.py` | reproducibility, ABI and budget |
| SDK | `include/cicfw/runtime.h`, `include/cicfw/module.h` | versioned C contracts |
| Adapter | `src/runtime/cic_ui.cpp`, `src/runtime/runtime.cpp` | HMI host and lifecycle |
| Catalog | `src/runtime/catalog.cpp` | HDD metadata/selection |
| Example | `examples/status/module.cpp`, `examples/status/module.ini` | minimal SDK consumer |
| Packaging | `tools/package.py`, `packaging/hdd/` | verifiable releases without automatic deployment |
| Tests | `tests/host/`, `tests/fixtures/`, `tests/elf/` | own ABI, validators, sequences and ELF |

## Phase 1: prove the foundations

### Task 1: CIC bootstrap and test runtime

Produces: measured flash package and test runtime, without catalog or diagnostics.
Consumes: descriptor/constructor/destructor documented in `docs/abi/cic-sh4.md`.

- [x] Fix `runtime.h`: C descriptor with major/size/capabilities/attach/shutdown;
  signatures without BMW types, rejection of unknown major and truncated descriptor.
- [x] Write and run host tests of the validator for those rejections, mandatory null
  pointers and failed attach; verify failure before implementing it.
  Done 2026-12-02: `include/cicfw/runtime.h`, `src/bootstrap/loader.{h,c}`
  (portable state machine with injected dlopen: retry if file missing,
  lock after rejected ELF, no dlclose), `tests/host/test_loader.c`,
  `tools/run_host_tests.py`. Host only; no cross-build or car.
- [x] Implement bootstrap with native app always built if possible,
  XML with Abrir (Open) button and fixed fallback; no HDD access or updateModel in factory.
- [x] Trampolines: register in factory one handler per reserved ID of CFW.xml
  (actions; comp/ev events and data update if the profile exports them), forwarding to
  the runtime's `dispatch` only when ATTACHED. Add `dispatch` to `CicFwRuntimeV1`,
  host tests for forwarding/ignored and ELF check of optional imports via dlsym.
  Done 2026-12-02: `src/bootstrap/reserved.h` (101 Abrir, 110-117 actions, 230
  optional data update), Prueba (Test) button (110) in CFW.xml; probe registers `disp k id`.
  build.py verifies XML == reserved.h. Flash 6399 B. Car pending.
- [ ] Load runtime from the open handler, validate/attach and call open explicitly;
  measure that it does not depend on an already-passed focus event. Test retry when
  the file is missing and retry lock when an incompatible ELF was already loaded.
- [ ] Test failed attach before the commitment and degraded errors after the
  first handler; do not depend on unregister. Keep all ELFs loaded.
- [x] Implement a test runtime that only registers the page event.
- [x] Add ELF checks: SH4/32/LE, pluginAppInfo 20 bytes, create+12/destroy+16,
  dependencies without packaged stubs and flash byte counter <= 16384.
  Done 2026-12-02: `src/bootstrap/bootstrap.cpp`, `src/cic/cic_plugin_abi.h`,
  `packaging/flash/CFW.{xml,manifest}`, `src/runtime/probe.c` (log in
  `/mnt/hbdebug/cicfw/probe.log`), `tools/build.py`, `tools/check_elf.py`.
  Build receipt: flash 5650 B (CFW.so stripped 4644 B). Build only: latency,
  cold boot and fallback in the car pending. MOST dependency of the manifest
  copied from AAP without verifying whether it is necessary.
- [x] Run tests and cross-build; issue size receipt without claiming a real test.
- [ ] In an authorized car: cold boot with runtime present, absent and
  incompatible. Check original navigation and fallback; note firmware/hashes.
- [ ] Measure synchronous latency of active/dlopen on first opening with cold HDD; if
  it harms navigation, review asynchronous loading before approving this gate.
- [ ] If budget or lifecycle fails, fix this task before continuing.

#### Emulator evidence, 2026-12-03 (does not replace the car gate)

- [x] Activate REMOTE_HMI in virtual EEPROM before starting HmiMain;
  Apps appears with the complete XML and its Abrir/Prueba buttons.
- [x] Test fallback for missing runtime and then provide the runtime through
  two path manager aliases backed by RAM, without restarting HmiMain.
- [x] Verify in the native log `attach`, `open`, `disp 1 0110`, `open`:
  callback of the real button and reopening without repeating attach.
- [x] Fix the bootstrap to replace the old fallback with
  `Runtime cargado` (Runtime loaded) when a later opening returns CICFW_OK.
- [ ] Confirm the corrected text with that bootstrap in emulated HmiMain.

The aliases are only test infrastructure: they do not prove HDD, durability,
car signing/coding or runtime shutdown during native destruction.
Corrected CFW.so 5168 B; flash package 7379 B. C contract unchanged.

### Task 2: native lists and CIC events gate

Produces: demonstration of a list with variable content and selection on the HMI thread.
Consumes: bootstrap and test runtime of task 1.

- [x] Contrast DataTable/updateModel/Parcel symbols and scheduling in CIC firmware;
  document actually observed layouts, separating inferences.
  Done 2026-12-03 (abi/cic-sh4.md): 3-row list and selection in emulated QNX;
  hmiState focus (addHandler type 1) loads the runtime on entering. Asynchronous
  scheduling not validated: calls are made in the HMI handler.
- [ ] Create fixtures for translation of app keys to reserved IDs and tests
  of empty selection, out-of-range selection and content update.
- [ ] Define generic `CFW.xml`: lists/detail, N raAction/raDataModel, one
  terminalUI with property 26, `vehicle.location` and actionEvent->hmiAction.
  Fix N and IDs with byte measurement (target +1-2 KiB). Validate in the car that the
  reserved terminalUI receives keys with no module loaded (no effects).
- [ ] Implement `cic_ui.cpp` for the fixed templates, without importing ARM vtable.
- [ ] Validate in the car lists with 0, 1 and several elements, selection, BACK/MENU,
  return to the app and repeated update. Do not run diagnostics.
- [ ] Document result and control limit. If the list capacity fails,
  review the design instead of adding buttons per app in flash.
- [ ] Freeze V1 C contracts and exact limits for phase 2 after passing
  both gates. Update contracts and this plan with verified signatures.

## Phase 2: multi-app runtime (detailed after the gates)

### Task 3: catalog and lifecycle

Produces: discovery of HDD modules and dispatcher with one instance per app.
Consumes: UI host and contracts frozen after task 2.

- [x] Add host tests: traversal, absolute path, oversized file,
  duplicate, incompatible ABI/capability and nonexistent module; no ELF load
  in catalog. Specify limits in contracts.md before the parser.
  Done 2026-12-03: `plugin.ini`, `catalog.c`, `test_plugins` (docs/plugins.md).
- [x] Implement limited parser and version selection; refresh of new apps.
  Done 2026-12-03: Apps/Gestionar/Opciones (Apps/Manage/Options) menu, USB installation with `pkg.sh`.
- [ ] Add tests for create/open/event/close/destroy order, reverted attach,
  invalidated task token and no callback on a destroyed native app.
- [x] Implement load on open, pinned libraries, closing of subscriptions and
  shutdown guard living until process end; forbid dlclose in V1.
  Done 2026-12-03 (host only): `module.h`, `modules.c`, `test_modules`; another
  version of an already loaded native -> "reinicio pendiente" (restart pending) and row "Reiniciar CIC" (Restart CIC).
- [x] Autostart of natives at power-on (`autostart=1`): background load
  from the bootstrap with `post`, `autostart.fail` counter and `cicfw-noautostart` on USB.
  Done 2026-12-03 (host and build only); for AA autoconnect.
- [ ] Run host tests and ELF checks; review imports against CIC capabilities.

### Task 4: example app, package and recovery

Produces: status app installed on HDD only, updatable with rollback.
Consumes: catalog and SDK of task 3; does not require EDIABAS.

- [x] Create example that publishes list and detail through the SDK, without BMW classes.
  Done 2026-12-03: `examples/native-demo` (rows, fullscreen, keys).
- [ ] Add package tests: only fixed CFW in flash, modules on HDD, absence of
  stubs/PRG/keys, readback hashes and valid/invalid active selection.
- [x] Implement packaging and release receipt. Do not deploy automatically.
  Done 2026-12-03: USB installer `copie_scr.sh` (like AA's), release zip,
  host tests; car pending.
- [ ] Validate in the car: new app via HDD/refresh, restart for an already loaded version,
  missing runtime and rollback of active without rewriting flash.
- [ ] Record final real size, firmware version, logs and pending tests.

## Later projects

### gfx LVGL (overlay via layermanager)

Design: section "Later project: gfx LVGL". On 2026-12-02 the user authorized
bringing forward the port/build with a standalone demo on HDD. Integration with CFW and
compatibility claims remain conditioned on the car gates.

- [x] Standalone local preparation: LVGL 8.3.11 pinned, C99 alias for QNX 6.3,
  `src/gfx/` with private GF/lmgr adapter, limit/VFB tests and real LVGL render
  on host; SH4 executable and manual package with recovery/receipt.
  See [demo plan](2026-12-02-lvgl-demo.md) and [usage/validation](../../gfx-lvgl.md).

- [x] Step 0: lmgr overlay in the car (installer's aapsplash from AA, cid 300, double-buffer
  VFB, restore {256}). Done in cic-aa-plugin PR #34, no flicker.
- [ ] Step 1: own `src/gfx/lmgr.c` (connect/register/getvfb/update/show/restore),
  reimplemented from what was learned in aapsplash, without depending on cic-aa-plugin.
  Implemented and tested on host/build; checkbox open due to car validation.
  Car test: rectangle with HMI in normal use for 60 s; record whether 256 comes back
  to the front and how often; restoration after SIGTERM/SIGKILL of the process.
- [ ] Step 2: LVGL 8.3.11 port with gnu99: flush to all VFB surfaces,
  pixel order verification, tick with clock_gettime. Local port compiled;
  checkbox open due to car/performance verification. Measure fps, CPU and RAM
  in the car with a demo screen; target smooth animation without affecting the HMI.
- [ ] Step 3: input: reserved terminalUI keys -> runtime -> shared
  memory -> LVGL encoder indev. Host tests of the key protocol.
- [ ] Step 4: CFW integration: native app "Gráficos" (Graphics) launches/watches `cicfw-gfx`;
  BACK/MENU/focus/process death restore {256}. Car test of the full cycle.
- [ ] Step 5: screen API for modules (clocks, gauges) on top of the gfx process;
  own design, does not extend V1.

Reduced C++ EDIABAS service, diagnostics IPC API, clock drawing and loading of
arbitrary UI descriptions require their own designs. They do not extend V1 just
because they appear in the long-term product objective.

## SDK3 extension for apps in independent repositories (2026-12-03)

- [x] Public `gfx.h` provider without LVGL dependency, packaged on HDD/USB,
  ownership/exclusion/recovery; facade tests and SH4 build.
- [x] Map keyboard normalization and explicit focus0/1, optional symbol
  resolution; capabilities per profile and min_framework3, without changing module major ABI.
- [x] Exit request from worker through private queue and periodic post;
  persistent data per id outside versioned directories.
- [x] Host tests of extraction/validity, concurrent queue, additive ABI and facade.
- [x] Autostart after negotiating capabilities; `init` with final SDK,
  later publications without repeating startup (host regression 2026-12-04).
- [ ] Emulated QNX: load public provider, keys and focus loss/recovery.
- [ ] Car: physical sequence and polarity, MENU/PDC, dead renderer and recovery.

The apps (N57 Monitor and later ones) are not part of the CFW repo. This block
publishes the generic capabilities; it does not incorporate diagnosis or engine parameters.

## Shared logging (CFW 0.8.4)

- [x] Framework file and one file per plugin on the HDD.
- [x] API for module messages and capture of stdout/stderr of their children.
- [x] Generic USB export with copy-only mode.
- [ ] Validate logging and export in a vehicle.

- [x] 0.8.5 Shared BMW page with text, list, radio and action models.
- [ ] Validate in the CIC the XML, focus, icons and return of the demo.

- [x] IDEmu. Two independent BMW applications, external XML in RAM, same IDs and isolated actions.
- [ ] Registration from runtime after startup, removal and reopening without restarting HmiMain.

- [x] Generator of media player variants for IDEmu.
- [ ] Validate the player with real audio and HDD.

- [x] Inventory ResDB.bitmap, cross-reference the XML uses and document the native component rules. See [catalog](../../cic-resources.md) and [components](../../cic-components.md).

- [x] Generate [BMW routes](../../hmi-routes.md) with Apps, installation manager in Settings and entries by ID sharing the runtime. Check navigation and commands on host.
- [x] Replace Apps in the laboratory with direct native and exec entries. Keep autostart through CFS and alternative access in management.
- [ ] Validate access from the enabled Settings and VehicleInformation destinations and write operations with a test HDD.

## 0.8.7 language

- [x] Activate model 238 for each opened route and localize menu rows and runtime status.
- [ ] Verify language updates and fallback on the CIC.

## 0.8.8 production packaging

- [x] Exclude demo plugins and shared UI libraries. Preserve previous libraries on upgrade.
- [x] Check the production inventory and installer in host tests.
- [ ] Verify a clean install and upgrade in the vehicle.
