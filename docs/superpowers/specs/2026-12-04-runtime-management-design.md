# CFW: dependencies, updates, health and diagnostics

## Requested objective

Complete points 4, 5 and 6: understandable dependencies/versions, plugin updates
with rollback, protection against hung applications and a diagnostics screen
with export to USB. Base: SDK/components of CFW 0.8, commit
417f9d8 on feature/agent-sdk. Preserve its work; do not start from an older main.

## Approaches

1. **Management in CFW, supervision in the SDK and native tools outside the HMI
   (proposed):** the catalog checks compatibility, file operations
   run in an auxiliary process and the template supervises renderer/recovery.
   It reuses the current native menu and keeps the flash loader small.
2. Only scripts and documentation: it does not allow explaining incompatibilities or seeing
   health/versions from the car. Insufficient for the request.
3. Replace all native modules with a new external system: it would extend the
   task to another architecture and break existing consumers. Out of scope.

The first is the technical recommendation for approval. Full isolation is not promised
for native code that runs inside HmiMain.

## 4. Plugin dependencies and reversible updates

### Contracts and compatibility

- Keep `min_framework` as an ABI version, do not confuse it with the commercial
  CFW version. Add optional requirements for the CFW, LVGL and UI version, and a
  bounded list of dependencies on other installed plugins.
- Comparable numeric versions, with documented rules and tests: normalize
  two/three-component formats; do not sort lexicographically. Do not attribute an
  invented order to old versions with arbitrary labels.
- Old plugins remain supported with their current contract; new
  requirements are only demanded when they declare them. The new SDK generates all the real requirements
  of its libraries. Keep the existing LVGL contract if the ABI does not change.
- Check requirements on install, on open and on autostart. Explain the specific
  reason: missing library/version, dependency not installed or disabled,
  non-comparable version, cycle or limit exceeded. Do not partially load the module.
- Detect cycles and bound count/depth. Dependencies do not authorize
  sharing BMW/LVGL objects nor loading another app's private libraries in HmiMain.
- Warn/block a removal or rollback that leaves dependents incompatible;
  offer a consistent state and an explanation, without cascade uninstalling.

### Publishing and rollback

- Prepare a new version in staging, verify inventory/checksums/metadata
  and architecture when the package offers a receipt, and compare reading after copy.
  Publish `active` only after finishing all checks.
- SHA256 receipts of new packages verifiable on QNX by means of a native
  framework tool; no Python installed in the car. Do not depend on missing shell
  utilities. Old packages have an explicit compatibility path
  with less evidence, not a fictitious hash verification.
- Save the active and previous version through a single publication by rename
  within the same filesystem; preserve reading of active for old
  installations. Failures before publishing leave the previous version usable.
- Installed versions are immutable: do not overwrite the same id/version with
  different content nor modify libraries that are mapped. Reinstalling an identical
  package is idempotent. Do not dlclose to update a native.
- In **Gestionar apps → app** (Manage apps → app), show **Volver a <versión>** (Back to <version>) when there is
  a valid and compatible previous one. An already-loaded native needs a restart to use
  another library; indicate it. A first installation can be opened without restart.
- Keep the files needed for mapped versions until they can no longer
  have active callbacks/processes; do not delete previous versions as pkg.sh does
  today. Prioritize safe preservation over aggressive automatic cleanup.
- Test incomplete copy, failed write, interruption in each phase,
  repeated publication, update of a loaded native and repeated rollback.
  Rename/sync tested on host do not prove durability against power loss
  on the real HDD; that test remains identified.

The rollback of this phase is for **plugins**. The framework keeps its USB
installer and previous flash copies; no automatic flash rollback is added nor is
the bootstrap reorganized as part of this task.

## 5. Application health and protection

### Renderer supervision

- Add to the SDK template a real heartbeat from the renderer's UI loop and
  startup/execution deadlines. A live PID without progress no longer counts as healthy.
- The worker adapter detects a timeout, asks to terminate and applies SIGKILL after a bounded
  period if it does not respond. Recovery independent of UI/LVGL, including partial
  open, focus loss, normal exit and death of the supervisor.
- Do not wait or do blocking I/O in HmiMain callbacks. Revoke callbacks at
  shutdown before returning; clean up/reap processes outside the HMI thread.
- Also fix the known reopening window while the previous renderer
  is finishing: a new opening must not be lost nor receive an old EXIT.
- No infinite automatic restarts. Distinguish voluntary close, focus
  loss and failures; hiding an app due to PDC does not increase its failures.

### Common framework policy

- Introduce public health reporting additively, with struct_size and ABI/capability
  versioned as appropriate. Bounded/thread-safe queueing; the callback does not write
  to disk nor call the HMI synchronously. States identified by id and version.
- Record failures and automatically block the problematic version after **3 failures
  in 10 minutes**. Opening is rejected with a clear reason and autostart skips it.
  Keep the block across boots; a new version has its own count.
- **Gestionar apps** allows manually disabling/enabling and reactivating a blocked
  version. A rollback must not mistakenly apply failures of another version.
- Old plugins without a health protocol are listed as **sin supervisión de progreso** (no progress supervision);
  they are not declared healthy nor blocked for lacking a heartbeat they never
  promised to emit. Keep the already-existing global autostart protection.
- Keep bounded structured snapshots/events, persisted outside the HMI thread.
  If it cannot be persisted, show the failure; do not claim persistent protection.
- Do not add a watchdog that kills HmiMain nor forces CIC restarts. Native
  modules remain trusted: a blocked native callback or a failure inside
  that process cannot be isolated like an external renderer by this change.

## 6. Diagnostics accessible from Apps

- Add **Apps → Diagnóstico CFW** (CFW Diagnostics), using the existing native list so that it remains
  available if the graphics library or a renderer does not work.
- Show: CFW/ABI version, library versions/contracts, real key/focus
  capabilities and service/supervision status. Unknown data is indicated
  as such; do not confuse available build with observed capability.
- Per-app state: active/previous version, compatibility, enabled/blocked,
  reason, last failure and presence/absence of progress supervision.
- Short list of latest structured events/errors, with stable codes and
  useful messages. Mark the snapshot as stale if the worker does not update it.
- **Exportar informe al USB** (Export report to USB) button: an auxiliary process creates a new folder,
  confirms success/error and returns its path. Do not overwrite existing reports;
  reject unsafe paths and partial failures. No network nor report upload.
- Export only CFW metadata, versions/capabilities, states and structured
  events of this function. Do not freely traverse plugin data/, firmware,
  keys, PRG, credentials nor arbitrary logs written by third parties.
- Disk, hashing, USB exploration and export outside HmiMain. The panel
  consumes a prepared snapshot; do not load the graphics provider inside the HMI.
- Unify framework/library versions for SDK, installer and diagnostics,
  avoiding divergent texts maintained by hand in several files.

## Tools, documentation and compatibility

- Extend the SDK/CLI and its `.md`: new requirements, health/heartbeat, failures and
  reactivation, rollback and report format. Update example and templates.
- Include the new native tools and metadata on HDD/USB; do not put management,
  diagnostics or hashes in the small flash loader.
- Same C89/C99 environment, QNX 6.3 SH4 and host Python stdlib. No downloads/Python
  runtime in the car nor mandatory external packages to use the SDK.
- Work on a branch that preserves the SDK of 417f9d8. Do not migrate N57 or AA nor
  promise that they receive supervision without explicitly adapting their consumers.
- Do not push/merge nor copy to the physical USB or vehicle as an implicit consequence.

## Acceptance

1. Host tests of comparison/versions/dependencies/cycles, legacy compatibility
   and blocking of operations that would break dependents.
2. Transaction tests with injected failures: consistent active/previous and loaded
   versions preserved; rollback published, idempotent update and tampered
   file rejected according to the evidence declared by the package.
3. Native UI tests: rows/selections/capabilities/states, enable/disable,
   rollback and export without changing another app's selection when refreshing the catalog.
4. Linux: blocked live renderer, startup timeout, ignored SIGTERM, crash,
   focus/PDC, saturated queue, reopening during close, guardian and revoked host lease.
5. Block after failures, persistence/restart, voluntary events not penalized,
   version separation and explicit reset; USB export without overwrites.
6. SH4/ELF build, CFW package and new SDK; generate an app outside the checkout,
   preview 800/1280, compile and package with the new health contract.
7. Existing tests preserved. Distinguish host/SH4, emulation and vehicle;
   persistence/HDD limits and non-isolatable native callbacks are documented.

## Status

Concrete design prepared for review; implementation pending approval.
