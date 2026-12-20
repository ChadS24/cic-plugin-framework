# SDK3: external graphical applications

Historical baseline of CFW 0.7, framework ABI 3 and module V1. See the [changelog](../changelog.md) for the extensions from 0.8.3 to 0.8.5.
Status: host tests and SH4 build; no emulator/vehicle test of these new features.

## Consumption and ownership

Apps live in their own repositories and distribute only their CFW plugin. They compile
against `include/cicfw/module.h` and `include/cicfw/gfx.h`, with the SDK revision pinned.
They do not copy the private backend nor link BMW classes. `plugin.ini` declares
`min_framework=3`; also check `host->struct_size` and actual capabilities.

`CicFwHostV1` adds at the end:

- `capabilities`: bits `CICFW_HOST_CAP_KEY` and `CICFW_HOST_CAP_VISIBILITY`.
- `gfx_library`: absolute path `/mnt/hbdebug/cicfw/libcicfw-gfx.so`.
- `request_leave_fullscreen(ctx)`: optional; thread-safe producer that only enqueues
  under a private mutex, without taking the runtime mutex or invoking the HMI. The consumer
  via `PluginApp::post` collects every 100 ms and requests the return from the HMI.
  It is NULL if that consumer could not be scheduled. The module revokes its
  borrowed callbacks before returning from shutdown; its workers never retain host afterwards.
- `data_dir`: `/mnt/hbdebug/cicfw/data/<id>`, stable across versions. The installer
  creates `data`; the app creates its subdirectory outside the HMI thread. Updating or deleting
  an app does not delete its data. The explicit uninstall of all of CFW with
  `uninstall_apps` does delete the whole tree, including data.

## Input and visibility

The bootstrap publishes the capabilities after attach/open. The runtime waits for that
first negotiation before autostarting modules, even if the capabilities
are zero. Their `init` thus receives the final SDK. Later publications
update capabilities without repeating the autostart.

`CICFW_MOD_EV_KEY=4`: `id=key`, borrowed argument `CicFwKeyEventV1`
(`struct_size`, `key`, `steps`, `pressed`). The argument is NOT a BMW Parcel;
do not call `parcel_bytes` for this event. Keys keep the CIC codes:
BACK2, PUSH8, UP9, DOWN10, LEFT11, RIGHT12, CW13, CCW14.

`CICFW_MOD_EV_VISIBILITY=5`: `id=0/1`, argument NULL. The real terminalUI focus
is forwarded, not a time-based inference. The app yields the overlay when losing focus;
it does not reassert the layer nor interpret each callback as a toggle. Besides the focus event the
bootstrap registers the page visibility event (11, field 23); only "visible" is forwarded, as `id=1`,
because the focus event may not come back after a phone call.

Camera and PDC: HmiMain sends no event for them. While a module owns the screen the runtime polls
the active application (views 11 to 13) every 250 ms, sends `id=0` when a view comes up and `id=1`
when it is gone, unless the user left meanwhile. A "visible" from the focus path inside or 2 s after
a view is held back. Only on HmiMain builds listed in `runtime/camguard.c`; elsewhere the module
gets just the focus events. The module needs no code for it.

If the focus event never comes back (phone call), the first key that reaches the terminalUI while the
overlay is hidden by focus loss gives the overlay back as `id=1` and is consumed, not delivered as a key.
It never applies after the camera guard hid the overlay or after the module asked to leave. On returning to Apps
the runtime also sends hidden and keeps the inherited FOCUS3 event.

The bootstrap optionally resolves the two `addHandlerWithMap`, const lookup and
Variant::type. They are missing in some C13/2010 profiles: they are not mandatory imports of the
loader. Without them KEY/VISIBILITY are not published; an app that needs them must
explain the incompatibility, not capture or guess a Parcel. Old modules
keep receiving the raw events; the normalized ones go only to the fullscreen owner.

Local static evidence HmiMain 9283417A:

- `CTerminalUIApp::onTUIFocusEvent` 0x08e2f250: key 4 at 0x08e2f270;
  obtains uint32 via 0x08e3213c -> 0x08e329a4 and reads a word at 0x08e2f28a.
  Variant16 uint32 or Variant19 bool are accepted, only value 0/1.
- Keys: fields 11 uint32, 12/13 bool. Code=field11&65535, steps=field11>>16.
  The factory consumer 0x08e301b4 inverts field12 for pressed (TST/MOVT).
  Steps are not invented for rotations with a zero counter. Long-release is discarded.
  The current AA path uses another polarity; it has not been modified nor is its
  comment taken as proof of the native consumer. Physical sequence pending.

## Graphics library, separate process

Resolve `CICFW_GFX_QUERY_SYMBOL` with dlopen(host->gfx_library) in the renderer.
Validate `abi_major=1`, `struct_size>=sizeof(CicFwGfxV1)` and non-NULL callbacks.
Never load the provider in HmiMain. It does not depend on LVGL: any renderer
that delivers BGRA8888 can use it. All its calls on a single thread.

- `open(&ctx,&w,&h)`: acquires `/tmp/cicfw-gfx.lock` exclusively and returns
  real dimensions. It does not show the layer until the first presentation.
- `present(ctx,bgra,stride)`: full BGRA8888 frame, stride>=w*4 and <=1 MiB.
  It copies borrowed memory before returning; GF manages buffers and conversion.
- `close(ctx)`: restores the HMI and frees resources; invalidates ctx even on failure.
  If cleanup is not confirmed, it keeps the lock/receipt for recovery.
- `restore()`: another process can only recover a dead owner with a valid
  receipt. It is serialized with `/tmp/cicfw-gfx.recovery`; it does not revoke a live PID.

CID301, lock and receipt are shared with the LVGL demo to avoid simultaneous
overlays. A failure without a valid receipt does not authorize removing another process's layer.
A window remains between taking the lock and registering/writing the receipt: a death there
requires manual inspection. Do not delete locks unless an active renderer has been ruled out.

## Verification

`python tools/run_host_tests.py`: Map normalization/extraction, focus 0/1, concurrent queue,
publication of fields/capabilities, stride copy, collision, recovery and errors.
`python tools/build.py`: SH4 bootstrap/runtime/provider, SDK on HDD and USB, ELF and
flash budget. It neither runs nor installs in the car. Validate focus loss/return,
real controller, renderer death and recovery in QNX/car before acceptance.

CFW shared LVGL: [contract and SDK](lvgl.md). The pixel provider remains independent of LVGL.
