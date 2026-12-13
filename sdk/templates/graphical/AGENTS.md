# Working on this CFW plugin

This project uses an external public SDK. Locate the folder that contains
`cfw.py`, `sdk.json` and `AGENTS.md`; `CFW_SDK_DIR` can identify that path in your
environment. Do not assume a personal path or a CFW checkout. The CLI obtains
its root from the script itself. This project's `sdk.lock.json` pins the SDK.

In that SDK, read in order: `AGENTS.md`, `docs/quickstart.md`, `docs/components.md`,
`docs/lifecycle.md`, `docs/build-preview.md` and `docs/packaging-recovery.md`.
The signatures are in `include/cicfw/ui.h` and `include/cicfw/module.h`. You do not need
private sources, firmware, PRG or the LVGL sources to develop here.

## Application-owned files

- `app.c`: screens, data, callbacks and specific actions.
- `app.h`: application declarations, keeping the callback signatures.
- `plugin.ini`: plugin identity and metadata according to its schema; `menu=` picks the
  BMW section of the app's entry (Multimedia by default; e.g. `VehicleInformation`).

`adapter.c`, `renderer.c`, `transport.h` and `recovery.c` are the native adapter,
renderer, transport and recoverer, respectively. That code is
infrastructure supplied by the SDK. Keep its behavior; do not copy it
into `app.c` nor change focus/exit to solve a content need.
Modifying it requires explicit scope and lifecycle tests.

## Contract you must keep

`app_init` receives the renderer's UI context. `app_key` returns 1 to consume
a specific key and 0 for common navigation; BACK always reaches that
navigation. `app_action` handles its actions. `app_tick` applies data without blocking.
`app_shutdown` stops work and releases own resources before destroying the UI.

UI/LVGL only in the renderer and its thread. Blocking data/I/O/diagnostics outside
HmiMain and UI; deliver bounded copies and explicit validity. Do not keep borrowed
pointers from callbacks nor share LVGL objects between processes/threads. Do not unload
libraries with active references. Visibility is managed by the adapter;
do not invent MENU events nor avoid overlay recovery.

Do not redefine public structs, use BMW objects by ABI, copy private backends
nor recompile LVGL. Diagnostic access requires explicit permission and scope;
demo/local data is the starting point. Do not include credentials, keys,
firmware or private data in the package. Do not deploy to USB, flash or vehicle.

## Check and deliver

In these commands `SDK` is the external folder of the pinned SDK and `PROJECT` this
project. Use quoted paths if they contain spaces.

```text
python SDK/cfw.py check --project PROJECT --target host
python SDK/cfw.py build --project PROJECT --target sh4
python SDK/cfw.py preview --project PROJECT
python SDK/cfw.py package --project PROJECT
```

To generate another project in a new folder:

```text
python SDK/cfw.py new --id demo --name Demo --output PROJECT
```

Do not overwrite this project nor alter `sdk.lock.json` to hide an
incompatibility. Keep the complete SDK: `sdk.json` covers its inventory and
`lvgl-sdk.json` the graphical inventory.

Verify preview at 800×480 and 1280×480, empty list/edges, releases/zero steps,
modal and BACK order. If you change infrastructure, also test focus and process
death with recovery without UI/LVGL. Deliver ZIP/receipt, screenshots and results;
separate host tests, SH4 build and real execution. A build does not prove the car.
