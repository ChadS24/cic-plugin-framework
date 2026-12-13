# Shared LVGL Implementation Plan

**Goal:** CFW provides compiled LVGL and N57 only compiles its interface.
**Architecture:** Library shared by the renderer, public SDK with manifest
and configuration contract. Do not load LVGL in HmiMain.
**Tech Stack:** LVGL 8.3.11, C, Python, QNX 6.3 SH4 and host GCC.
**Spec:** ../specs/2026-12-04-shared-lvgl-design.md (approved in chat).

## Constraints and review focus

Keep packages separate, the existing module ABI and the standalone splash.
Check: tampered SDK, missing/incompatible library, ELF/path dependency,
update/uninstall and isolation of HmiMain.

## Tasks

- [x] CFW: RED test for manifest/SDK; implement shared build and exportable
  SDK. Validate host and SH4, symbols, SONAME and hashes.
- [x] CFW: RED regression for LVGL install/uninstall; integrate USB/HDD,
  version and documentation. Verify host suite and full build.
- [x] N57: RED regression for tampered SDK and build without LVGL sources;
  consume shared SDK, contract, link and receipt. Verify real host UI,
  SH4 ELF, packages and existing regressions.
- [x] Independent review of the complete change and verified fixes.

## Execution ledger

- CFW base: a5725cb; N57 base: bdb560f. Remote references updated.
- Clean checkouts are reused on feature/shared-lvgl branches; no new worktrees.
- Pre-flight: CFW produces include/lib/lvgl-sdk.json; N57 consumes exactly that
  SDK, its revision and contract. The final pin is set after the CFW commit.
- Ruling: keep the current autostart, diagnosis and restart policy outside
  this migration; change only graphics dependencies and their installation.

- Task 1/2: SDK/installer RED→GREEN; CFW host suite and SH4 build complete OK.
- Independent review: four important findings. Fixed with regressions:
  invalidation of other platforms; complete SDK inventory/pinned fingerprint;
  code 78 preserved; separate recovery without LVGL. Final Linux run in progress.
- Ruling: the old SH linker emits R_SH_COPY for small font descriptors
  even with PIC. Only symbols covered by that relocation are admitted;
  the verifier rejects the built-in engine and requires CFW's NEEDED/RPATH.
- Ruling: the existing full suite uses POSIX declarations without enabling macros
  under strict C99 in some host tests. The full Windows suite and the
  POSIX/Linux integration suite are kept, plus shared UI, without extending this
  task to fix the portability of tests unrelated to the migration.

- Final review: four important findings fixed. Regressions observed
  failing before and passing after; CFW host suite green, N57 Windows 29 PASS/8 POSIX
  skipped, Linux 8/8 PASS and 6/6 build PASS. UI 800/1280 with shared library.
- There are no deferred minor findings from the review. QNX loader/car pending.

- Task 3: final SH4 build (five binaries, including n57-restore) and dynamic
  ELF verification correct; pinning of final revision/receipts in progress N57.
