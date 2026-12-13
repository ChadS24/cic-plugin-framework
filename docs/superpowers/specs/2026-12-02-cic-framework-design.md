# CIC framework design

Date: 2026-12-02. Status: documented proposal for review; implementation pending.

## Intent and requirements

Create an independent repository, inspired by the NBT EVO SDK, with the CIC ABI already
used by Android Auto. An initial clocks/diagnostics application will motivate the
framework, but will not be part of its loader. Fully standalone operation.
The user confirms that a tested diagnostic server exists; this design treats it
as existing infrastructure. It does not equate that claim with coverage of all ECUs.

The EFS_RO flash was at 99% in the initial captures: 1050 free units out of
65024. There is no current measurement. The design avoids flash growth when adding apps.

## Approaches

1. One complete plugin per application in flash: simple but repeats integration and
   consumes the limited resource. Discarded due to the user's requirement.
2. Only manifest in flash, library and XML on HDD: lower footprint, but
   boot depends on the HDD and it offers no local recovery screen.
3. **Fixed loader and minimal screen in flash, runtime and modules on HDD:** recommended
   proposal. HDD availability does not prevent building the base application.
   It costs a few KiB more, but allows reporting a missing or incompatible runtime.

The user requested the framework with HDD modules; the detail of option 3 is
a decision proposed by the design, not a recovery option already tested.

## Parts and responsibilities

```text
HmiMain
  -> CFW.manifest + CFW.xml + CFW.so                 FLASH
       -> releases/<version>/libcicfw.so         HDD, inside HmiMain
            -> CIC adapter + catalog + UI
            -> apps/<id>/<version>/module.so     HDD, inside HmiMain
            -> IPC -> independent services  HDD, other processes
                       -> C++ diagnostics -> existing CIC server
```

The short directory `CFW` avoids repeating the historical problems of the CIC scanner with
long names. `CFW.so` exports `pluginAppInfo`, builds a native `bmw::PluginApp`,
registers trampolines for all reserved IDs (see "Trampolines"); the one for «Abrir aplicaciones» (Open applications) loads the runtime by absolute
path from HDD and hands it a borrowed context. It always
returns the native app if it could build it, even if the runtime fails. The fixed XML
contains the entry point and an initial screen with default unavailability text.
The XML includes an open button. The runtime replaces the state after opening.
It does not update models from the factory before the HMI adapter starts.

The bootstrap uses native constructor/destructor, addHandler/Delegate, updateModel
for state and errors, and the runtime link. The open handler belongs to the bootstrap. Localization of the basic text, if it needs additional logic, is postponed;
the complete Android Auto translation system is not imported.

The runtime implements all the extensible logic: module validation, selection,
event dispatch, model updates, services and CIC profiles. The apps
do not access HMI addresses or BMW classes. Diagnostics does not live in HmiMain.

## Menus and controls

V1 proposes a compact fixed XML with three states: application list, list of
items of an app and detail/status. Their models are filled dynamically from
HDD; native identifiers reserved for the host, logical keys per app. This allows
adding applications that use those templates without touching flash or restarting HmiMain,
if the list update is validated on the CIC.

**Technical gate:** the DataTable/list API and its ABI must first be verified on the CIC.
The ARM SDK is a reference, not proof of compatibility. If this gate fails,
a supposedly dynamic framework is not delivered: the design is revised before
implementing the catalog. The flash XML is not silently extended for each app.

### Reserved generic XML (no XML per app)

`PluginApp::start` reads DescFile during HmiMain's startup loop
(LIBAPPFRAMEWORK_ANALISIS §8.1), before hbdebug is guaranteed to be mounted:
the XML always lives in flash. To avoid adding an XML per app, `CFW.xml` declares a
fixed set of reserved elements that the runtime assigns to modules:

| Reserved | Use | Intended consumer |
|---|---|---|
| apps list state + items list + detail | SDK templates | SDK apps (Task 2) |
| N `raAction` + N `raDataModel` | buttons and texts with model | SDK and natives |
| 1 `terminalUI` with `property 26` | video/keys at fullscreen | native (e.g. AA) |
| 14 `raDataRequestModel` (230-243): `vehicle.*` location/speed/parkingbrake/speedlock/acceleration/mileage_in_km/tankrange/vin, `mmi.*` language/units/timezone, DateTime, `office.*` messagescount/tts | vehicle and HMI data | runtime, natives and services |
| `actionEvent` -> `hmiAction` | navigation from code (`triggerEvent`) | runtime |

The `text=` of buttons is fixed; dynamic content goes in lists or labels with a model.
A native app does not get its own entry in the main menu: it is opened from the "Apps"
list and navigates to the reserved states. N and the exact IDs are fixed in Task 2
with a byte measurement; expected cost 1-2 KiB within the flash budget.
Extending the reserved set requires a new version of the flash package, not one per app.`nThe data types are all those found (extracted BMW XML + HmiMain strings);`nacceleration, mileage_in_km, tankrange and vin only appear in the binary. If an unknown`ntype makes HmiMain reject CFW.xml, remove it (car test Task 1).

### Handler trampolines in the bootstrap

`addHandler` only inserts into a map of `PluginApp` (+72) and `invokeCommand` looks it up
on each dispatch (static analysis), so a late registration probably
works, but there is no car proof and registering from inside a handler of the
same map could relocate it during dispatch. That is why the bootstrap registers in
the factory a trampoline for **every** reserved ID of `CFW.xml`: actions
(`addHandler`), component events (`addHandler(comp, ev)`, if it exists in the
profile) and data updates (`addDataUpdateHandler`, resolved by dlsym, optional).
Each trampoline forwards `(type, id, borrowed Parcel)` to the runtime if it is ATTACHED
and returns false with no effect otherwise. The runtime never calls addHandler; the reserved
IDs are the only event surface. Expected cost: hundreds of bytes.

Arbitrary creation of native states/controls, loading additional XMLs live
and reusing A4A remoting are later research, not V1 requirements.
A drawing SDK for custom clocks is a later extension on HDD;
no renderer is included and no gauge functionality is promised in V1.

### Later project: gfx LVGL (overlay via layermanager)

Own fullscreen graphics with LVGL (MIT, C) in a **separate process** on
HDD, `cicfw-gfx`, drawing on top of the HMI through the layermanager client.
A process failure does not bring down HmiMain. It is not part of V1.

Update 2026-12-02: the user authorizes bringing forward a standalone LVGL demo
on HDD before the framework's car gates. Local implementation in
`src/gfx/`, LVGL 8.3.11 pinned by commit and SHA256, private GF adapter and manual
recovery launcher. It does not change the V1 contract nor declare the
vehicle tests passed; [details and limits](../../gfx-lvgl.md).

Base already tested in the car (cic-aa-plugin, installer's aapsplash, PR #34, 2b79e8e):
`lmgrComponentConnect` -> `lmgrRegisterDisplayable(cid 300, w, h)` -> `lmgrGetVfb`
(double-buffer VFB: paint all surfaces, otherwise stripes/flicker) ->
`lmgrUpdateVfb` -> `lmgrShowDisplayables({300})`; on finishing restore `{256}`.
No flicker confirmed. Discarded: exclusive `gf_layer_attach` on layers 3-7
(GF_ERR_IODISPLAY, they are owned by layermanager). Consistent external reference: IDEmu
issue #5 (same lmgr* calls, LVGL on QNX 6.3 SH-4A, emulator only; PolyForm
Noncommercial license: do not copy code).

```text
CFW (flash) -- trampolines / reserved terminalUI -- iDrive keys
  runtime (HDD) -- native app "Gráficos" (Graphics): spawn + shared memory
    cicfw-gfx (HDD process) -- LVGL -- lmgr* -- screen
```

- Input: the app opens the reserved terminalUI (captures keys, like AA) and the runtime
  forwards keys through shared memory; LVGL consumes them as an **encoder** indev
  (rotation, press) + direction/BACK keys.
- Exit: BACK/MENU, loss of focus or end of the process -> `ShowDisplayables({256})`
  and `UnregisterDisplayable`; the runtime watches the process and restores if it dies.
- Open risks: HMI reasserting cid 256 under normal use (AA reasserts every
  500 ms); LVGL fps/CPU at 1280x480 on SH4; LVGL v9 requires C99 (gcc 3.3.5 with
  gnu99, otherwise v8.3); VFB pixel order (IDEmu indicates A,B,G,R: verify).

## ABI limits

Two different contracts: private BMW/CIC ABI (bootstrap/adapter) and own C ABI
(bootstrap-runtime and runtime-app). Both own contracts have a major version,
structure size and capabilities. Unknown major versions are rejected
before invoking callbacks. BMW layout details are not exposed to the apps.
See the ABI and contract documents for ownership and lifecycle.

### Module levels and trust model

Runtime and modules are loaded with dlopen inside HmiMain: same process, permissions
and memory as the HMI. There is no isolation; any loaded module can technically
call private symbols or addresses, just like Android Auto. A failure brings down
HmiMain. The policy limits what the framework supports, not what the code can do:

1. **SDK** (default): only `CicFwHostV1`. No BMW types or firmware profile;
   portable across CIC variants supported by the runtime.
2. **Native** (trust): declares `CICFW_CAP_NATIVE` and an exact HmiMain profile.
   The runtime only loads it if the detected profile matches; otherwise it appears as
   unavailable without invoking callbacks. It may use private ABI (hooks, video, keys,
   vehicle data) at its own responsibility: signature checks before
   each patch, restoration on close/destroy and execution on the correct thread.

Only own reviewed modules at both levels; third-party modules are not loaded.
What several native modules repeat is promoted to an SDK capability with its profile
checks centralized in the adapter. V1 implements only the SDK level;
the native level is designed after the Task 2 gates.

## Lifecycle and failures

1. HMI creates the native app and registers the open handler. It does not read the HDD or load the
   runtime in the factory. It returns the native app without a premature updateModel, like
   the create of the functional plugin before its onConnect loads libcicaa.
2. On pressing «Abrir aplicaciones», it reads active and loads the runtime with dlopen mode 2,
   like the plugin. It validates the descriptor and runs attach. The read and dlopen are synchronous
   I/O in the handler: measure latency and review asynchronous loading if it harms
   navigation. The cost at boot is avoided; non-blocking loading is not guaranteed.
   attach prepares and validates everything before registering handlers. The first registration is
   the commitment point: after it, it cannot return failure or free its context;
   any later failure is represented as a degraded state with valid callbacks.
   No CIC API to remove handlers is presumed. Even a runtime rejected
   after dlopen stays loaded until the process ends; query and constructors
   cannot register tasks or handlers.
3. After a successful attach the runtime's open is invoked explicitly: it does not depend
   on another focus event that may have already happened. Scanning and processes are prepared
   off the UI thread and their results use validated CIC dispatch, not NBT post.
4. Discovering a module reads metadata; it does not dlopen all the apps. Opening an
   app validates and loads its ELF. ELF constructors must also be trivial.
5. Switching apps closes its view and subscriptions. It does no dlclose. The libraries
   stay pinned until HmiMain restarts to avoid dangling references.
6. Destruction stops forwarding, invalidates task and subscription tokens,
   runs the runtime shutdown and finally uses the native destructor. No code is
   unloaded in the shutdown sequence; deferred tasks must detect the shutdown
   without accessing the destroyed app. Guard state lives until the process ends.

Failure on open: readable state from the bootstrap. A missing file or failed dlopen
allows retry with another press after restoring the HDD. A loaded incompatible ELF
stays pinned and requires a restart: do not accumulate loads or replace it in session. Runtime and modules are not
updated in memory: a new version of an already loaded module requires a restart.
New apps can be discovered with a refresh action.

A failure of a UI module can bring down HmiMain: dlopen is not isolation. V1
admits own trusted modules. Intensive or blocking-prone services
go in other processes, with bounded IPC and explicit unavailability states.

## Storage and update

Total flash target: <= 16 KiB of stripped files, plus a measurement of real blocks.
If exceeded, review symbols, dependencies and separation before deploying.
It is not a guarantee that a specific CIC has that space available.
Each new application contributes zero files to EFS_RO.

HDD root `/mnt/hbdebug/cicfw`. A file `active` contains a validated release identifier
(no slashes or traversal dots); the bootstrap composes an absolute path.
Symlinks are not relied upon. Versions are published in new directories and
`active` is switched with rename within the same filesystem. The previous one is kept.
During a session no loaded ELF is overwritten. See deployment.

## Scope and order

V1 delivers minimal bootstrap, runtime, templates, HDD catalog and a status
example app. It does not deliver an EDIABAS interpreter, control unit control, AA engine, hot unload,
store, scripting, external networking or universal CIC compatibility.

First demonstrate budget/boot and native lists with our ABI; then
freeze the V1 contracts and implement the catalog and example. EDIABAS is a later
consumer of the framework and will be planned separately.

## Acceptance criteria

- SH4 build with existing tools and verified CIC descriptor.
- Flash package measured and within budget; installation conditioned on the
  actual observed space, including margin for filesystem operations.
- A missing/incompatible runtime does not prevent navigating the original HMI.
- An example app is added by HDD only and appears on refresh.
- Opening, closing, leaving with MENU and returning leaves no callbacks on destroyed objects.
- A dead service marks the data as unavailable; it does not freeze HmiMain.
- HDD rollback restores the previous version after restart without rewriting flash.

Host/build tests and car tests are recorded separately.
