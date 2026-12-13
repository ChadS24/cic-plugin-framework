# Standalone LVGL / CIC SH4 demo

Status: local development, tested on emulated QNX (2026-12-03).
No vehicle test of the new executable.
No CFW menu, iDrive input, diagnostics or flash installation. Do not run at
the same time as the AA splash or another overlay. The first test requires a stopped CIC.

## Reproducible build

`python tools/build_gfx.py --host-test` builds the real LVGL against an in-memory
framebuffer and runs the drawing, animation and presentation error test.
`python tools/run_host_tests.py` checks pixel limits and the VFB lifecycle.
`python tools/build_gfx.py` generates the SH4 executable and `out/cicfw-gfx-demo.zip`.
The original build `python tools/build.py` still builds CFW separately.

LVGL **8.3.11** is downloaded, commit
`74d0a816a440eea53e030c4f1af842a94f7ce3d3`, pinned in `tools/lvgl.lock.json`.
SHA256 of the upstream tar:
`9a28236db180e5634c32acaef10ffaf242f2b52c71ad63db82f238b8b76a1936`.
The cache is in `out/deps`; its hash is checked before extracting on each build.
The QNX 6.3 SDK uses `uintfast32_t`; the port configuration adds the C99 alias
`uint_fast32_t` only on QNX, without modifying the upstream LVGL sources.
The MIT license and revision are packaged. No firmware or BMW libraries are distributed.
The link libraries are build-only stubs, never for execution.

## Run and exit (manual)

Unzip and copy its `CICFW_GFX` folder to USB or HDD. There is no autorun.
With an authorized CIC console and the HMI already loaded:

```sh
sh /fs/usb0/CICFW_GFX/run.sh 15
```

The demo shows a title, red/green/blue colors and an animated bar. Default
duration 15 s, range 1–60 s. Log: `/tmp/cicfw-gfx.log`. It does not recognize BACK/MENU;
it exits when the time elapses or on SIGINT/SIGTERM. The launcher waits for the renderer
and runs another `--restore` instance if the ownership receipt of that run remains
in `/tmp/cicfw-gfx.owner`. It is created only after successfully registering cid 301;
a normal shutdown removes it. A registration collision never authorizes removing the
layer of another process. The rescuer rejects invalid receipts and PIDs that are still alive.
If the launcher is killed with SIGKILL, the child keeps its timer and its shutdown,
but the exclusion file `/tmp/cicfw-gfx.lock` may remain. It is created with
noclobber (`set -C`); it needs neither directories in shmem nor the `dirname` utility.
If both are killed, use:

```sh
sh /fs/usb0/CICFW_GFX/restore.sh
```

The automatic rescue and `restore.sh` need that receipt; they do not force the removal
of a layer without demonstrated ownership. If the rescue fails, the receipt and
lock are kept. There is a small window between native registration and writing the receipt:
a death right there requires manual recovery of the CIC.

Only after confirming that no `cicfw-gfx` is active, remove a stale lock
with `rm /tmp/cicfw-gfx.lock`. Do not remove the lock of an active demo.
If `--restore` fails, keep the log and recover through the usual CIC
procedure. Native calls can block; the timer does not interrupt a blocked
GF/lmgr call. This behavior has not been measured in a vehicle.

## Private adapter and provenance

Separate process, displayable **301** (avoids using the splash's cid 300). Connection,
registration, GetVfb, full GF blit to all known buffers, UpdateVfb, new
VFB query and presentation. A new buffer receives the full image before
the next update. Up to four buffers; rejected if the limit is exceeded.
The **first field** of the VFB is the main SID. The native implementation of
`lmgrGetVfb` VA 0x1f2c copies the response and checks that first field against -1
(0x1fc2–0x1fd4). The emulator returned `{66, -1, 10}`: SID 66 was 1280×480,
while 10 corresponded to another small surface. The other two fields are not
interpreted as color buffers. Queries after UpdateVfb discover the other
color buffers. A current SID that is not accessible aborts even if there are old buffers
in cache. Unsupported formats abort without showing the demo. The real alternation
and the effective ownership of surfaces must be confirmed in the car.

Our own minimal GF declarations, cross-checked against the local CIC library:
`01_extracted/HIGH_ECE_USA/usr/lib/libgf.so.1`, SHA256
`d963af0f80995cded6a050275b9df06bd1e0f77c56f26bbe177bf7b37a10294a`.
`gf_surface_get_info` VA 0x12d40: sid +0, width +4, height +8, format +12,
stride +16, vaddr +20, paddr +24/+28, palette +32/+36 and flags +40.
The layout from later QNX documentation is not copied. Compile-time assertions
require 32-bit SH4 pointers and correct vaddr/flags offsets.

`_gf_get_format` VA 0xce80: driver 0x20000005 -> GF BGRA8888 **0x1420**;
driver 0x10000003 -> GF RGB565 LE **0x1310**. Those targets are accepted; other
formats are discarded. Its `vaddr` is not written to nor is a supposed CPU
flag interpreted: the observed surface returned `flags=0x1028079`, without the bit previously required.
Each target has a BGRA8888 staging image in its own memory, wrapped by means of
`gf_surface_attach` and transferred with `gf_context_set_surface`, `gf_draw_begin`,
`gf_draw_blit2`, `gf_draw_flush` and `gf_draw_end`. GF manages access to the target
and the format conversion; its mapping is not presumed to be CPU-writable.
SID, format and dimensions are validated; the core requires the exact screen size.
The context, source surface and own memory are released when the target is removed.
Additional cost: one BGRA8888 image per known buffer (up to four).
LVGL canvas BGRA8888, partial drawing buffer of 32 rows and monotonic clock.
All LVGL calls are made on a single thread. There are no BMW APIs in the public SDK.

The lmgr sequence takes as technical reference the local splash
`cic-aa-sensors/src/aapsplash/aapsplash.c`; the adapter is implemented in this repo,
with no link or execution dependency on Android Auto. No IDEmu code is copied.

## Pending in the car

- Confirm ABI on the installed firmware, dimensions, formats, stride and flags.
- Pattern colors, CPU/GF coherence and absence of stripes when alternating VFB.
- Observe coexistence with the HMI for 60 s; do not periodically reassert the layer on assumption.
- Normal exit, SIGTERM and SIGKILL of the child with the launcher alive; verify HMI return.
- Record FPS, CPU, RSS, logs and hashes. No performance is guaranteed by the build.
- Future integration: terminalUI/iDrive, focus, BACK/MENU, runtime supervisor and modules.

## Emulated QNX evidence (2026-12-03)

IDEmu, QNX 6.3.2 / SH little-endian, 1280×480 screen and GF 0x1420.
The corrected binary (406844 B, SHA256
`8f10a7bc522172773ab4da6804a0e5dd429b87cb24a6c956ce75decbaa8de241`) was run in RAM.
Title, red/green/blue patterns and an animated progress bar were observed. The backend
attached the main SIDs 66 and 67, both 1280×480, stride 5120,
flags 0x1028079, and transferred the image through GF without writing their vaddr.

The three-second run recorded 12 presentations and `elapsed_ms=2994`;
it is not a measure of car performance nor of the emulation's wall-clock time.
A foreground run ended with code 0 and with no lock/owner files.
With another demo active, the second launcher exited with code 1. SIGTERM to the launcher
caused the child to shut down, return to the HMI and removal of both files.
The local capture of the demo is in `out/emulator-lvgl-fixed.png`; the command log
and results in `out/emulator-session.log` (local artifacts ignored by Git).

The native CFW menu, the runtime on HDD, native SIGKILL recovery and
in-vehicle compatibility are not validated by this graphics test.

The host also verifies that the decoy secondary fields remain intact, that an inaccessible
current SID fails, and that the launcher recovers after SIGKILL of the child, respects a
collision, keeps the lock after a failed rescue and handles TERM between spawn and `$!`.
One regression reproduces `{SID, -1, metadata}` and another exercises the real GF backend
with mocks of its native calls: copy through blit, no direct write to the
target, error propagation and resource release. The launcher is tested without
`dirname`, `mkdir` or `rmdir` available.
Upstream LVGL emits a warning when removing its active screen during shutdown;
it is not proof of an error in the HMI and upstream was not modified to hide it.

References: [LVGL 8.3](https://docs.lvgl.io/8.3/intro/index.html),
[release 8.3.11](https://github.com/lvgl/lvgl/releases/tag/v8.3.11),
[QNX surface info](https://www.qnx.com/developers/docs/6.4.1/gf/dev_guide/api/gf_surface_get_info.html).
[QNX surface attach](https://www.qnx.com/developers/docs/6.4.0/gf/dev_guide/api/gf_surface_attach.html),
[QNX blit2](https://qnx.com/developers/docs/6.4.1/gf/dev_guide/api/gf_draw_blit2.html).
The QNX reference documents CPU access precautions, it does not prove the CIC layout.

## Installer splash mode (`--progress`)

`cicfw-gfx --progress <file> [--owner <path>]` paints the progress screen of the
USB installer (title, bar and text; red bar with `ERR`). It rereads the first line
of the file every 100 ms (`"<0..100> <TEXT>"` or `"ERR <text>"`, ASCII only), exits 4 s
after 100/ERR, after 30 s without a file or at 20 min, and returns the screen to the
HMI on exit. The installer copies it as `CFW/cfwsplash`. Code: `src/gfx/splash.c`.
