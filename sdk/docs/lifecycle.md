# Lifecycle, iDrive and focus

The template supplies application infrastructure. Its process separation
is part of the behavior you must preserve when editing `app.c` and `app.h`.

| Owner | Permitted work | Limit |
|---|---|---|
| Native adapter in HmiMain | Module callbacks, normalized input, visibility and coordination | No UI/LVGL, blocking I/O or process waits |
| Renderer | Graphics context, LVGL, components and `app_*` callbacks | A single UI-owning thread; no calls from workers |
| Recoverer | Release/restore the overlay if the renderer dies | Must work without loading UI/LVGL |
| Specific data work | Authorized reads or computation outside HmiMain/UI | Deliver bounded copies; do not share LVGL objects or borrowed pointers |

## Startup and shutdown

The runtime starts the module and lends it services during its life. The adapter
coordinates renderer and recovery; the renderer creates the context and calls
`app_init`. During its execution it dispatches input and calls `app_tick`. On closing,
`app_shutdown` ends its own work and frees its resources before destroying the UI.
Keep the error paths for initialization and process death.

Do not retain `parcel` nor the pointer of an event after a module callback.
Copy the needed fields into a message of known size. Respect
`struct_size`, capabilities and optional functions in [module.h](../include/cicfw/module.h).
Do not reconstruct BMW structures nor transfer memory ownership between processes.

If you add a worker, define beforehand who starts it, how it receives the stop and who
waits for it outside the HMI thread. Revoke its calls to host services before
finishing shutdown. Do not unload libraries while live references exist.
A queue must have a limit and a saturation policy; for telemetry the latest valid
snapshot is preferable to a growing queue of stale readings.

## Common input

The public structure is `CicFwKeyEventV1`, with `struct_size`, `key`, `steps` and
`pressed`. Do not invent codes: use `CICFW_KEY_*` from the header.

- Releases (`pressed=0`) and zero-step rotations do not execute actions.
- The work per event is bounded: the component limits steps to 32.
- Rotation changes the selection; PUSH activates. An empty list activates no row;
  the ends neither overflow nor reset the selection.
- A modal has priority and starts on Cancelar. PUSH confirms or cancels the
  selected option. BACK cancels the modal.
- After the modal, BACK closes the secondary view and emits `CICFW_UI_BACK`.
  With nothing to close it emits `CICFW_UI_EXIT` to return to the app's BMW entry (Apps up to
  CFW 0.8.5).

The renderer allows `app_key` for specific keys before the common
navigation, but BACK always reaches the latter. Do not consume all keys to
implement your own navigation; you would lose these guarantees.

## Visibility and focus

Visibility comes from the adapter, not from an invented MENU key. Respect the
real hide/return notifications when switching to another screen, MENU or
PDC. The renderer must not repeatedly reclaim the overlay while hidden.
The app does not modify that contract from `app_key`.

Also verify focus loss/return during startup and shutdown; killing a
renderer cannot leave the overlay held. The recoverer must be able to clean up
without UI or LVGL available. Do not substitute those cases with a normal close.

## Data and evidence

The template uses local/demo data. For real data define source, permission,
frequency, timeout, validity/expiry and stop before implementing. A missing
reading is represented as invalid through the components API. Do not write
to ECUs nor add diagnostics as an implicit consequence of a screen.

Host tests verify logic and representation. The SH4 build verifies
the target and its links; no test proves focus, input, overlay or
diagnostics in a real vehicle. Record each verified environment separately.
