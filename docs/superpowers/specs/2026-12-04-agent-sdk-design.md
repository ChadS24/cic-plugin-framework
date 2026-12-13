# CFW SDK for agents and common components

## Request and goal

The user requests a practical SDK, the common components proposed for CIC and,
above all, Markdown documentation for agents that develop the plugins.
The current binary SDK exists (`out/CFW-lvgl-sdk.zip`), but it does not yet provide
an initial graphical project, complete working commands or instructions for
agents. This work completes that path within CFW.

Expected result: an agent receives the SDK, reads `AGENTS.md`, generates a plugin,
builds an interface with CFW components, tests it on the host and delivers a ZIP
that can be installed from Apps. It does not need to consult CFW's private code, firmware,
BMW classes or the N57 repository.

## Approaches and proposal

1. **Complete kit and shared CFW components (proposed):** UI library, public
   headers, functional graphical template, CLI and documentation distributed
   together. More initial work; it concentrates the navigation and design rules in
   the framework and leaves the plugin with its specific behavior.
2. Headers, example and documents only: makes it easy to get started, but every plugin
   ends up copying widgets and navigation. Insufficient for the requested common
   components.
3. Declarative screen generator and visual editor: introduces another language
   and more tools. Out of scope; agents can already write C.

The first option is the technical recommendation; the user is not credited with
choosing implementation details they have not yet reviewed.

## Deliverables

### Distributable SDK and CLI

- Complete ZIP `out/CFW-sdk.zip`, usable when extracted outside the checkout, with
  headers, available SH4/host libraries, license, documentation, tools
  and template. Integrity manifest for the complete kit, in addition to the existing
  graphical contract. Do not distribute LVGL engine sources or BMW libraries.
- Python as the common entry point: `cfw.py new`, `check`, `build`, `preview` and `package`.
  Windows with the existing QNX toolchain; host GCC for preview/tests. Without introducing
  Node, CMake, mandatory Python packages or implicit downloads in plugins.
- `new` validates ID/name/directory and never overwrites an existing project.
- `check` verifies SDK/dependencies, plugin manifest and required tools;
  it distinguishes host from SH4. Messages include the action to resolve the error.
- `build` compiles only the plugin's sources against CFW libraries.
- `preview` runs the real interface on the host and produces screenshots at 800×480 and
  1280×480, with a reproducible sequence of iDrive events to test navigation.
  Adding a visual editor or an interactive window is not required in this phase.
- `package` verifies architecture/imports/contracts and emits a ZIP `plugins/<id>/`
  and a hash receipt. It never installs to the physical USB, vehicle or flash.

### UI components owned by CFW

- Library `libcicfw-ui.so.1` installed by CFW on the HDD. Public C API in
  `cicfw/ui.h`, linked with the already existing shared LVGL. Renderers only;
  bootstrap, runtime and HmiMain adapters do not acquire an LVGL/UI dependency.
- Common readable theme, scaled for 800×480 and 1280×480, using the SDK fonts.
  The plugin keeps the content and can customize supported colors/styles.
- First version: screen frame with title/status, selectable list/menu,
  tabs, confirmation dialog, value card and needle-type indicator.
  Missing values are represented explicitly, not as a zero measurement.
- Clearly visible selection/focus and common navigation with iDrive. Do not create a
  complete system of themes, animations or new widgets beyond these six types.
- Normalized input `CicFwKeyEventV1`: rotation changes the selection; press activates;
  left/right changes tab when applicable; BACK first closes the
  dialog or secondary view and returns an exit request when nothing is left
  to close. The application may consume events before the common handling
  for specific behaviors, without breaking the exit/focus contract.
- Ignore releases and zero-step rotations; limit work per event, respect
  list limits and define the behavior for empty lists and edges.
  MENU/PDC are governed by actual visibility; do not invent a MENU key.
- Do not transfer LVGL objects, UI state or C++ memory through the module ABI.

### Generated project and reference example

- Complete graphical template, no pseudocode or pending functions: minimal native
  adapter, separate renderer, input/visibility transport and a recoverer
  without LVGL. Reuse proven patterns, without including N57 diagnostics.
- Lifecycle infrastructure supplied with the template/SDK, clearly
  separated from the interface files the agent must edit. Do not extend the HmiMain
  ABI or create another global service in this phase.
- A compact example shows the six components, the iDrive interaction and the
  closing of a dialog. It is also the end-to-end test of the extracted SDK.
- Do not migrate N57 screens as an implicit part of this work. N57 0.2.0 must
  keep working with the existing LVGL; do not change its navigation.

### Agent-oriented Markdown (main deliverable)

- `AGENTS.md` at the SDK root: entry point, reading order, commands,
  editable files, architecture limits and definition of done.
- `AGENTS.md` in each generated plugin: self-contained instructions relative to
  its SDK/dependencies, without personal paths or mandatory references to the checkout.
- Linked guides: quick start, component API, lifecycle/iDrive/focus,
  build/preview/tests, packaging and diagnosis of common errors.
- Recipes and compilable examples: menu, tabs, confirmation, updating
  an indicator and handling missing data. Avoid pseudocode presented as API.
- A commission template `.md` for an agent: plugin goal, data supplied
  by the user, constraints, verifiable criteria and delivery commands.
- Concrete rules: pinned public SDK; do not redefine its structs, recompile LVGL,
  copy private backends or block the HMI thread; explicit diagnostic permissions;
  do not include credentials/firmware; distinguish host/SH4 tests from real vehicle tests.
- Actual signatures live in headers; the documentation links to them and shows
  uses compiled in tests. Verify that all documented paths/commands
  exist in the distributed ZIP.

## Compatibility and scope

- New CFW version for the UI library/kit; keep the SONAME and the existing LVGL
  contract if their parameters do not change. Native module ABI unchanged.
- Install framework and plugins separately through the existing mechanisms.
- The example uses local/demo data. No network catalog, visual editor,
  new diagnostic sources, general N57 refactor or Android Auto integration.
- Work on a CFW branch from an updated `origin/main`. Do not modify other
  projects to build the SDK; generated test projects in `out` are allowed.
- Do not copy to E:, push or merge as an implicit part of this design.

## Acceptance criteria

1. Extract the SDK outside the checkout, generate a new project and compile it without
   private sources or an LVGL cache in the generated project.
2. Run its host UI at both resolutions and test selection, tabs,
   confirmation/cancellation/BACK, releases, zero steps, edges and empty list.
3. Compile SH4 and verify NEEDED/RPATH of CFW libraries and the absence of LVGL/UI
   in HmiMain and in the recoverer.
4. Test focus loss/return and process death, with overlay recovery
   independent of UI/LVGL availability.
5. Plugin ZIP and CFW installer verified, including installation/uninstallation
   of the UI library. Incompatible contracts and dependencies give clear errors.
6. A tampered SDK and a generator output that overwrites files are rejected.
7. The agent can complete the example following only the SDK's `.md` files;
   documented paths, commands and examples are verified automatically.
8. Do not claim a vehicle test for passing the above checks.

## Status

Design approved by the user in chat on 2026-12-04; implemented and validated on host/SH4; vehicle pending.
