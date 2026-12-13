# CFW 0.7 shared LVGL

CFW builds LVGL 8.3.11 and installs it on the HDD as
`/mnt/hbdebug/cicfw/libcicfw-lvgl8.so.1`. Plugins compile their interface using
`out/sdk/include` and link against `out/sdk/lib/sh4/libcicfw-lvgl8.so.1` with RPATH
`/mnt/hbdebug/cicfw`. They do not build the LVGL engine.

Standalone SDK: `out/CFW-lvgl-sdk.zip`, with headers, the real SH4 library,
license and `lvgl-sdk.json` (CFW revision, contract, hashes). Generate host with
`python tools/build_lvgl.py --host`; generate SH4 and USB with `python tools/build.py`.
The SDK keeps already-generated host libraries in `lib/windows` or `lib/linux`.
The consumer's build validates the manifest and pins the CFW revision.

Include `<lvgl/lvgl.h>` and `<cicfw/lvgl.h>`, with `LV_CONF_INCLUDE_SIMPLE`.
Before `lv_init`, compare `cicfw_lvgl_contract()` with
`CICFW_LVGL_CONTRACT`. An incompatible change requires another SONAME. This version
pins the LVGL revision and the `lv_conf.h` hash in the contract; changing the configuration
also requires updating the SDK and the consumers.

Common configuration: 32-bit color, malloc/free/realloc, Montserrat fonts
14/20/28/40/48 and basic theme. The UI, styles and logic belong to the plugin.
Each renderer process has its own LVGL state and calls LVGL from a single thread.
Do not pass LVGL objects through the module ABI or load this library in HmiMain.

The `libcicfw-gfx.so` provider keeps access to GF/layermanager and the pixels;
it can also be used without LVGL. The demo and the standalone splash keep their
built-in engine so they work before the shared library is installed.

Host and SH4 tests do not prove the dynamic loader or the controller on the real CIC.

To create plugins with agents, use the complete kit `out/CFW-sdk.zip` and its
`AGENTS.md`. The LVGL ZIP is a low-level artifact; see
[SDK for agents](agent-sdk.md).
