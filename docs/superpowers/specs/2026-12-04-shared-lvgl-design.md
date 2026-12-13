# LVGL provided by CFW

## Goal and scope

CFW provides a ready-to-use LVGL library and a coherent public SDK.
Plugins compile their interface, without downloading or compiling the LVGL code.
N57 is the first consumer. The installation of CFW and N57 remains separate.

## Approaches

- **Shared CFW library (chosen by the request):** one build of
  LVGL, with public headers and configuration. Each renderer uses that library;
  each process keeps its own LVGL state. Requires pinning its ABI/configuration.
- Static library in the SDK: avoids recompiling LVGL in each project, but
  embeds another copy of the engine in each plugin. It does not meet the requested split.
- Graphics service with remote widgets: requires another protocol and changes the
  interface programming model. Out of scope for this migration.

## Proposed contract

- Keep LVGL 8.3.11, the upstream revision already pinned by CFW and N57.
- CFW builds and distributes a shared library with versioned SONAME,
  `libcicfw-lvgl8.so.1`, in `/mnt/hbdebug/cicfw/` (HDD).
- Exportable SDK with LVGL headers, `lv_conf.h`, SH4 link library,
  license and version/configuration manifest with hashes. A consumer does not
  access private sources nor the dependency tree of the CFW build.
- Common BGRA/32-bit configuration, standard memory and Montserrat fonts
  14/20/28/40/48 required by the current interfaces. The application may
  define styles, choose fonts and adjust its timers at runtime.
- The renderer links with the shared library and an explicit search path
  to the CFW directory. Do not depend on the console environment.
- N57 checks the version/configuration contract before creating objects.
  If the library is missing or does not match the SDK, the session ends with an
  understandable error and returns control to CFW.
- LVGL and graphical objects are not loaded in HmiMain. The N57 native module
  remains the menu/event adapter; LVGL lives in its renderer process.
- `libcicfw-gfx.so` keeps the pixel presentation and overlay contract.
  CFW continues to support renderers that do not use LVGL.
- The standalone install demo/splash may keep its built-in LVGL:
  it must be able to show progress before installing the library on the HDD.
- Compatible update within the same SONAME; an incompatible change
  requires another SONAME/contract. Do not replace libraries mapped in live processes.

## Concrete changes

1. CFW: shared LVGL build and SDK, ELF validation, USB/HDD packaging,
   install/uninstall and documentation of the contract.
2. N57: consume the public LVGL SDK from CFW, remove its own LVGL download/compilation and
   configuration; update lock, check and package receipt.
3. Tests: absent/incompatible contract, SH4 dynamic dependency and absence of
   LVGL definitions in the N57 renderer; test the host UI against the equivalent
   shared library and the existing regressions.

## Acceptance and limits

- CFW packages the real library and a reusable SDK.
- N57 compiles only its own sources; its package does not contain the LVGL engine.
- N57 keeps the six screens and the existing iDrive control.
- Independent ZIPs for framework and plugin, receipts and dependencies verified.
- Host/build validation does not imply confirmed operation in the car.
- This task does not modify diagnostics, profile permissions nor install in the car.
- Do not update E: nor push as an implicit consequence of this design.

## Status

Design approved by the user in chat on 2026-12-04; implemented and validated on host/SH4; vehicle pending.
