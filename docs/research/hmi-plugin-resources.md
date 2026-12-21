# Per-plugin XML on CIC HIGH

Static analysis of the local firmware (13 December 2026), done before the [IDEmu lab](emulator-labs.md) in which two independent BMW instances were
registered at startup. Hot registration after HmiMain starts is still pending. The addresses correspond to this SH4 little-endian extraction.

## Local path

- In lib/dll/libAppFramework.A.so the bmw::PluginApp C1 constructor
  (library-relative VA 0x9f74, 968 bytes) references pluginAppConnector, DescFile,
  TextDBFile and ImageDBFile. The literals at 0xa1e8, 0xa21c, 0xa254 and
  0xa28c added to DT_PLTGOT 0x10858 point to the four keys.
- getResourceFile at 0xac5c distinguishes three resources (0, 1, 2). The constructor
  receives two Bundles. libCoreFramework.A.so exports a mutable Bundle::operator[].
  Still to verify: Variant types, object ownership and the registration cycle.
- HmiMain contains CLocalPluginAppConnector, CLocalCommAdapter and the messages
  RegisterPluginApplicationRequest, AddResourceToPluginApplicationRequest,
  IsRegisteredPluginApplicationRequest and UnregisterPluginApplicationRequest.
  Their diagnostics distinguish a missing description from failures of the text
  and image databases per instance. This does not prove that the connector supports two clients.
- src/bootstrap/bootstrap.cpp cf_create receives the dispatcher, name, dependencies
  and BMW loader parameters and returns a single application. The HDD module
  receives CFW services after that creation. Adding an XML to its folder
  does not modify the parameters of the already registered instance.

## Remote path

HmiMain, file offsets 0x10f9d6c and 0x10f9ebc. The CRHMIApplication diagnostics
indicate that setResource precedes initialize, a description is required, and new
resources are rejected after initialization. _desc.xml, _textdb.zip and _imagedb.zip
appear. Do not assume the same format as the local one.

## Pending discriminating test

In the emulator with HMI and HDD mounted, first validate a test BMW instance
with DescFile on HDD and an exclusive title. Check reading and button action.
Then check two instances with different names, action isolation,
removal and reopening without losing Apps. If only one is supported, evaluate generating at
install time a common XML from per-plugin fragments, with ID remapping
and recovery if the HDD is missing. That alternative requires an HMI reload.

## CFW connector identity

The main manager already hands CLocalPluginAppConnector to CFW. According to the local disassembly
local_plugin_execution_vs_most.disasm.txt and the reconstruction
PLUGIN_SYSTEM_RECONSTRUCTION.md, CSpecialAppsHelper (0x0828c940) builds it
at 0x0828c99c, with ID 5 for PIM and 0 for the rest. ID 0 requests automatic
local assignment (0x082a4874..0x082a4888). MOST in the manifest does not identify
a remote transport on this path. The shared class must be distinguished
from a specific instance. Investigate independent registration per module before
attempting to share the main application's connector.

## Provenance and scope of the analysis

Local extraction HIGH_ECE_USA. The SHA-256 fingerprints are kept to compare variants without redistributing firmware. The disassembly notes cited above belong to the research space outside the repository.

| File | SHA-256 |
|---|---|
| `usr/Hmi/bin/HmiMain` | `DBEEF804385E0441190DDAA15BE84A99B068E82B6D3337FD287259A4CB1921AD` |
| `lib/dll/libAppFramework.A.so` | `2DB40CD2CDE171D9FB1DF78585C0FE363BCAE8DDDC80A05E2EA075CA0F879EA1` |

The constructor references are library-relative. The manager addresses are HmiMain virtual addresses. The RHMI strings are cited by position within the file. Do not mix these three systems or carry offsets over to another version.

### Evidence that distinguishes the paths

| Observation point | Finding | Open question |
|---|---|---|
| `ManagedPluginApp` and main manager | The connector is requested before loading the library. There are separate diagnostics for missing descriptor, connector and `pluginAppInfo`. The manager uses `dlopen` for a dynamic library | Is there a public interface to ask the manager for another registration once started? |
| `CLocalPluginAppConnector` | Constructor at 0x08e5b90c. The local adapter handles communication with HmiGen. Registration with ID zero allows automatic assignment | Is the lifecycle of each adapter independent, and how is a partial registration cancelled? |
| `PluginApp::getResourceFile` | Selector 0, 1 or 2 returns references at +56, +60 or +64 in this variant. The key names are visible in the constructor | Confirm the association of each selector to a resource with a test application |
| `CLocalCommAdapter` | Diagnostics for missing description, per-instance text and image requests, and integration errors | Verify supported paths, formats and response order |
| `CRHMIApplication` and `CA4ARHMIAdapter` | The remote interface exposes create, checkResource, setResource, initialize, setData, setProperty, setState and dispose. The firmware mentions caching by size and hash | The transport and serialization symbols do not establish a local C API callable from the module |

The MOST declaration with ID 0 in the [CFW manifest](../../packaging/flash/CFW.manifest) is interpreted in the context of that manager. The A4AApp manifest indicates a static library and its own initial XML. This does not imply that CFW inherits the remote BMW Apps session.

### Candidate components

| Resource or control | Current evidence | What is missing before offering it |
|---|---|---|
| `toolbarHmiState`, `button`, `radiobutton`, `separator`, `list`, `label` | PIM examples and [CFW XML](../../packaging/flash/CFW.xml) | Test of the set on the CIC |
| `imageIdModel` | References to preinstalled icons | [Local catalog and XML uses](cic-resources.md). Verify appearance with focus |
| `image`, `raImageModel` | Labels and class `CRemoteAppImageModel` | 160 × 160 and 40 × 40 PNG in [IDEmu](emulator-labs.md). Limits and destruction pending |
| `gauge`, `raGaugeModel` | PIM defines a model of type Date | Progress 0 to 100 with simulated advance in Sonora. Periodic update still to validate |
| `input`, `checkbox`, `chart`, `locationInput` | Parser vocabulary | Find out schema, models, properties and events per control |
| `popupHmiState`, `doubleHmiState`, `toolbarGauge` | Names present in HmiMain | Check which description profiles support them |
| `multimediaConnectionEvent`, `multimediaInfoEvent` | Events described by the firmware | Identify provider and subscription. Their presence does not imply audio or source integration |
| `setProperty`, `setPropertyWithMap`, `invalidateComponent` | PluginApp symbols | Determine supported property IDs and types, invalidation and when it is applied |

### Criteria for a per-plugin design

1. **Independent reading.** Verify whether the loader opens the HDD description before the factory and whether the path is available on cold boot. Record the result with the resource present, absent and invalid.
2. **Identity.** Confirm two independent registrations with automatic IDs, different titles and the same internal button ID. Each action must reach its owner exactly once.
3. **Lifecycle.** Return focus to Apps after exiting, remove the second instance without late callbacks and reopen it. Keep the ELF mapped while references may exist.
4. **Distribution.** Only after passing the tests, define resource names and version in the SDK, relative-path validation, size limits and update policy. Today `plugin.ini` has no HMI registration key. Copying an `hmi.xml` into the plugin directory does not activate it.
5. **Compatibility.** Keep the menu and the [shared page](../develop/bmw-page.md) available when an optional resource fails. Test in emulation first before changing the flash integration.

The composite XML path mentioned above is a design alternative. It is not implemented either. It has not been shown that flash must be modified for each app, nor that this step can be avoided in all variants.
