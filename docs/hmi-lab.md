# Two BMW applications with independent XML

> **Branch feature/native-hmi.** The [direct entries guide](hmi-routes.md) describes the variant without Apps. Mentions of Apps correspond to the standard package or to earlier tests. In the current laboratory CFS starts loading in the background and plugins are managed from Ajustes CFW (CFW Settings).

IDEmu CIC HIGH result, 13 December 2026. **Two applications registered by the BMW manager at startup coexisted in CD/Multimedia**. One read an XML from outside the plugins directory. There was no need to merge the controls into CFW.xml. It is still necessary to test registration from CFW after HmiMain starts.

## Reproducing the experiment

Use a disposable copy of the emulator with REMOTE_HMI active. The test needs the [SH4 build](hmi-validation.md) toolchain. From the root:

```powershell
python tests/host/test_hmi_lab.py
python tools/build_hmi_lab.py
```

The [generator](../tools/build_hmi_lab.py) creates three ZIPs in `out/hmi-lab/`. Each contains `sha256.json` and a logical `rootfs` tree. They are not USB installers. The normal CFW build does not include them. The link stubs, firmware and captures are not distributed.

| File | XML HLA | XML HLB | Validation |
|---|---|---|---|
| control.zip | Next to the library | Next to the library | Structure, ELF and hashes |
| mixed.zip | Next to the library | External path | Structure, ELF, hashes and IDEmu interaction |
| hdd.zip | External path | External path | Structure, ELF and hashes |

1. Choose a single ZIP per clean boot. In IDEmu, copy the contents of `rootfs/usr/Hmi/data/ro/Plugins/` under `userfiles/Hmi/data/ro/Plugins/` of the test copy. Verify that there are no previous HLA or HLB folders. In the guest those folders are visible at `/usr/Hmi/data/ro/Plugins/`. Use short directory names.
2. Provide the external XMLs indicated by the manifest **before** the manager starts. In the mixed test the only HLB XML was prepared in RAM, at `/tmp/hlb.xml`, with a QNX alias from `/mnt/hbdebug/cicfw/hmi-lab/HLB/hmi.xml`. There was no HLB.xml next to the library. Check the alias resolution and the presence of both libraries with `pidin -p HmiMain mem`. Without HDD or alias, use control.zip first.
3. In CD/Multimedia open HLA, press Probar HLA (Test HLA) and go back to the list. Open HLB, press Probar HLB (Test HLB), then Restablecer (Reset). Go back to HLA without pressing any additional button. Wait for each focus transition to finish before the next step.

## Observed result

| Step | Evidence |
|---|---|
| QNX startup | Alias prepared, virtual coding active. HmiMain loaded HLA.so and HLB.so at different addresses |
| CD/Multimedia | HLA and HLB entries visible simultaneously |
| First instance | Static text HLA XML. Action 113 gave HLA OK |
| Second instance | Static text HLB XML. Action 113 gave HLB OK and 114 gave HLB RESET |
| Return to HLA | It still showed HLA OK |

Both descriptions use state 10, model 102 and actions 113 and 114. The [factory](../examples/hmi-lab/probe.cpp) binds each delegate to the object handed to that instance. The static text proves the description that was read. The response to the button proves the handler ran. The different state on return verifies that the second action did not overwrite the first one's model.

## What remains to be done

- The two manifests and libraries were discovered **at startup**. The manager supplied dispatcher, dependencies and parameters to each factory. The test does not reuse the CFW connector or call the registration from `runtime.so`.
- Both libraries are laboratory BMW plugins with `pluginAppInfo`. A CFW module with `cicfw_module_query` does not become a BMW plugin by adding an XML. The callback bridge still has to be designed and the per-instance lifecycle resolved.
- The alias confirms that an external absolute path is accepted. It does not measure HDD availability during cold boot, persistence or behavior with missing resources.
- Next discriminating test in emulation: observe the registration and removal of an application after startup, keeping Apps and its focus. If the manager only enumerates manifests at startup, evaluate a reserve of instances and measure what happens when the XML is missing. Avoid replacing descriptions of live instances without first checking reload.
- Not tested in a vehicle. [CFW state 30](hmi-native.md) remains a different test.
