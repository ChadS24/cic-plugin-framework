# Emulator labs (IDEmu)

Disposable test images for the IDEmu CIC HIGH emulator. They are **not** installers and are never part of the car package. Use a
clean copy of the emulator with `REMOTE_HMI` active and one ZIP per boot; do not mix them with a CFW production package.

| Generator | Output in `out/hmi-lab/` | What it exercises |
|---|---|---|
| `python tools/build_hmi_lab.py` | `control.zip`, `mixed.zip`, `hdd.zip` | two BMW applications (HLA, HLB) with independent XML, next to the library or at an external path. Two instances were registered by the BMW manager at boot and coexisted. Hot registration after HmiMain starts is **not** proven |
| `python tools/build_player_lab.py` | `player.zip` | a Sonora player screen: PNG cover, three text lines, progress and a three-action bar, simulated tracks, preinstalled icons |
| `python tools/build_routes_lab.py` (`--control`) | `routes.zip`, `routes-control.zip` | per-plugin BMW entries and the settings manager; `--control` puts everything in Multimedia to bypass menus the emulator blocks. Accepts `plugin.ini` paths to build other sets |

Sources: [`examples/hmi-lab`](../../examples/hmi-lab) (`player.cpp`, `probe.cpp`, `HLA.xml`, `HLB.xml`, `routes/`) and the native example in
[`examples/native-demo`](../../examples/native-demo). Each ZIP contains `sha256.json` and a logical `rootfs` tree; `routes.json` lists name,
destination, title and id. Link stubs, firmware and captures are not distributed.

## Typical routes run

1. Build with the SH4 toolchain: `python tools/build_routes_lab.py` (and `--control`), then `python tests/host/test_routes_lab.py`.
2. Map `rootfs/usr/Hmi/data/ro/Plugins` to the emulator's `userfiles/Hmi/data/ro/Plugins` and the `mnt/hbdebug/cicfw` tree to the test HDD.
3. Boot and check with `pidin -p HmiMain mem` that CFS, `R00`, `R01` and a single `routes.so` are mapped.
4. Open each entry and compare with the expected behaviour, then check the files and `pkg.status`, not only the label.

The emulator's coding tool refuses writes in the analysed firmware; labs that need `REMOTE_HMI` apply it to the virtual EEPROM of a temporary
boot image. That says nothing about writing coding in a car.

## What a lab result means

A lab pass shows that the XML, the manifests and the SH4 libraries are accepted by the emulated HmiMain and that actions reach the
runtime. It does not show behaviour on the real HDD, with the real BMW manager over time, or in the vehicle. See [status](../status.md).
