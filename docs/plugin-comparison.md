# Comparison with the working CIC plugin

Local code review: 2026-12-02. The user confirms the plugin works.
This review does not repeat car tests nor extend that confirmation to capabilities
the plugin does not use. Provenance and hashes: [ABI](abi/cic-sh4.md).

## Result

The proposed flash/HDD split and ABI fit. The initial design needed
corrections for factory loading, later opening and the description of threading/build.
They are already corrected in the specification, contracts and plan. Android Auto was not modified.

| Topic | Plugin evidence | Result for framework |
|---|---|---|
| Descriptor | AAPlugin.cpp: CicPluginAppInfo, assert 20 bytes, create+12/destroy+16 | keep exactly the CIC pattern |
| Creation | aap_create builds a native PluginApp and registers handlers | bootstrap does the same; no NBT subclass/vtable |
| HDD loading | onConnect does dlopen(AAP_LIB, 2), then dlsym of C functions | corrected: load on entering Apps (state focus) or on pressing Open, not in factory |
| Initial UI | create avoids updateModel before the adapter starts | preserve XML text and update on open |
| Runtime opening | AA onConnect acts immediately after loading the library | added explicit open after attach; do not wait for another focus |
| Library errors | onConnect reports missing file/failed load/incompatibility | bootstrap needs updateModel and its own handler; it is not just constructor/dlopen |
| Code persistence | AA library stays loaded | consistent: no hot unload in V1 |
| Destruction | aap_destroy invokes native deleting destructor vtable[1] | keep; stop the runtime beforehand |
| UI from workers | ui/UiGuard uses a mutex, not a universal dispatch | framework UI-only is a new policy; dispatcher to be validated |
| Private HMI calls | IBA executor captures/verifies ProcUnit and profile | do not copy addresses nor export details to apps |
| Build | GCC 3.3.5, SH4 LE, no RTTI/exceptions, ld -z defs | adopt the proven method, no foreign libstdc++ |
| ELF size | build_plugin does not run strip on AAPlugin.so | 81 KiB is not a minimum nor a demonstrated stripped size |
| Installation | .so/XML/manifest in EFS; library/executables on HDD | keep the split, zero flash growth per app |
| ro variant | installer replicates XML/manifest under hbuser when it exists | check effective ro; do not assume EFS is the only discovery point |
| Menus | fixed XML with buttons/label/terminalUI | dynamic list with DataTable tested in emulator (abi/cic-sh4.md); car pending |

## Supported capabilities and new work

Backed by the working pattern: minimal native plugin, actions, text models,
SH4 loading from HDD and calls between libraries through C symbols.

New: generic versioned loader, HDD catalog, native lists, ID assignment,
module contract, runtime recovery and service protocol. They require
their own implementation/tests; AA working does not prove them.

## Limit of the size target

16 KiB is a proposed target, not a result obtained from the plugin. The cost of ELF,
constructor, imports, handler and XML must be measured with the real build. The historical
flash capture at 99% does not replace the current df nor the margin for temporary writes.
